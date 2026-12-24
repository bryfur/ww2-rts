// The big map files in a browser: pieces fetched by HTTP ranges, in blocks, with the newest kept in memory; the browser's own cache keeps
// more on disk. The game runs in a worker and its helpers in more of them, and a worker may wait.
#include "map/less.hpp"
#include "map/source.hpp"
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <emscripten.h>
#include <emscripten/threading.h>
#include <filesystem>
#include <list>
#include <mutex>
#include <unordered_map>

// Bytes `from` up to `to` of a file into memory at `into`. The page's own thread fetches, since the game leaves it free: a worker that waits
// for the network itself never comes back to its browser's loop, and the answers it has read are never let go. Then `done` is 1 and `all` the
// size of the whole file; -1: it did not come, ask again; -2: there is no such file. The files lie beside the page, wherever on its server that is: /map/x is asked for as map/x.
// A request that hangs, on a line that has gone or changed, would hold its worker for ever, and with six of them no more land would come: after 20 seconds without a byte it has failed.
EM_JS(void, ww2_ask_piece, (const char* name, double from, double to, uint8_t* at, std::atomic<int>* flag, double* size), {
        const path = UTF8ToString(name), into = at >>> 0, done = flag >>> 2, all = size >>> 3;
        const end = n => { HEAPF64[all] = n; Atomics.store(HEAP32, done, 1); Atomics.notify(HEAP32, done); };
        if (typeof process == "object" && process.versions && process.versions.node) {         // a test without a browser
            try {
                const fs = require("fs"), f = fs.openSync(path, "r"), n = fs.readSync(f, HEAPU8, into, to - from, from), whole = fs.fstatSync(f).size;
                fs.closeSync(f);
                end(n < 0 ? -1 : whole);
            } catch (e) { end(e.code == "ENOENT" ? -2 : -1); }
            return;
        }
        const stop = new AbortController();
        let clock = 0;
        const alive = () => { clearTimeout(clock); clock = setTimeout(() => stop.abort(), 20000); };
        const over = n => { clearTimeout(clock); end(n); };
        alive();
        fetch(path[0] == "/" ? path.slice(1) : path, { headers: { Range: "bytes=" + from + "-" + (to - 1) }, signal: stop.signal }).then(async r => {
            if (r.status != 206) { if (r.body) r.body.cancel(); return over(r.status == 404 ? -2 : -1); }
            const body = r.body.getReader();
            let n = 0;
            for (;;) {
                alive();
                const { done: last, value: b } = await body.read();
                if (last) break;
                if (n + b.length > to - from) { body.cancel(); return over(-1); }
                HEAPU8.set(b, into + n);
                n += b.length;
            }
            const whole = Number(r.headers.get("Content-Range").split("/")[1]);
            over(n == Math.min(to, whole) - from ? whole : -1);
        }).catch(() => over(-1));
})
static double fetched(const std::string& path, uint64_t from, uint64_t to, uint8_t* into) {
    std::atomic<int> done = 0;
    double all = -1;
    MAIN_THREAD_ASYNC_EM_ASM({ ww2_ask_piece($0, $1, $2, $3, $4, $5); }, path.c_str(), double(from), double(to), into, &done, &all);
    while (!done) emscripten_futex_wait(&done, 0, INFINITY);
    return all;
}

namespace map {
namespace {
constexpr uint64_t kBlock = 256 << 10;                  // four or five tiles, neighbours mostly
constexpr size_t kKeep = 256;                           // blocks in memory: 64 MB

void lost(const std::string& path) {                    // the page says so, and the game is over
    MAIN_THREAD_EM_ASM({ if (Module.ww2Lost) Module.ww2Lost(UTF8ToString($0)); }, path.c_str());
    emscripten_force_exit(1);
}

struct Fetched : Source {
    bool far() const override { return true; }
    std::string path;
    struct Block { std::vector<uint8_t> bytes; bool ready = false; std::list<uint64_t>::iterator place; };
    mutable std::mutex mutex;
    mutable std::condition_variable came;
    mutable std::unordered_map<uint64_t, std::shared_ptr<Block>> blocks;
    mutable std::list<uint64_t> order;                  // newest first

    // The war is worked out from the same map everywhere, so a piece that does not come may not be left out: ask again, then give up aloud.
    double fetch(uint64_t from, uint64_t to, uint8_t* into) const {
        static std::atomic<int> urgent = 0, wished = 0;
        if (!later) { ++urgent; const double n = whole(from, to, into); --urgent; return n; }
        if (soon) ++wished;
        double n = 0;
        for (constexpr uint64_t kStep = 1 << 20; from < to; into += std::min(kStep, to - from), from += std::min(kStep, to - from)) {
            for (int k = 0; (urgent || (!soon && wished)) && k < (soon ? 30 : 1000); ++k) emscripten_thread_sleep(10);     // but never for good: while a war reads its fields there is always somebody waiting
            n = whole(from, std::min(to, from + kStep), into);
        }
        if (soon) --wished;
        return n;
    }
    double whole(uint64_t from, uint64_t to, uint8_t* into) const {
        for (int k = 0;; ++k) {
            const double n = fetched(path, from, to, into);
            if (n >= 0) return n;
            if (k == 8) lost(path);
            emscripten_thread_sleep(100 << k);
        }
    }
    std::shared_ptr<Block> block(uint64_t k) const {
        std::unique_lock lock(mutex);
        if (auto it = blocks.find(k); it != blocks.end()) {
            auto b = it->second;
            order.splice(order.begin(), order, b->place);
            came.wait(lock, [&] { return b->ready; });
            return b;
        }
        auto b = std::make_shared<Block>();
        order.push_front(k), b->place = order.begin(), blocks[k] = b;
        lock.unlock();
        std::vector<uint8_t> bytes(size_t(std::min(kBlock, size_ - k * kBlock)));
        fetch(k * kBlock, k * kBlock + bytes.size(), bytes.data());
        lock.lock();
        b->bytes = std::move(bytes), b->ready = true;
        while (blocks.size() > kKeep && blocks[order.back()]->ready) blocks.erase(order.back()), order.pop_back();
        came.notify_all();
        return b;
    }
    const uint8_t* read(uint64_t at, size_t n, std::vector<uint8_t>& room) const override {
        if (at > size_ || n > size_ - at) return nullptr;
        room.resize(n);
        if (n > 4 * kBlock) {                                                               // an index, or all the models: once, and not through the blocks
            const auto ends = [&](const char* with) { const std::string w = with; return path.size() > w.size() && !path.compare(path.size() - w.size(), w.size(), w); };
            if (const auto less = ends(".map") || ends(".net") ? map::readFar(path + ".index.less") : std::vector<uint8_t>(); !less.empty()) if (std::vector<uint8_t> all; less::restore(less, all, at, size_) && all.size() == n) return room = std::move(all), room.data();
            fetch(at, at + n, room.data());
            return room.data();
        }
        for (uint64_t done = 0; done < n;) {
            const uint64_t k = (at + done) / kBlock, in = (at + done) % kBlock, m = std::min<uint64_t>(n - done, kBlock - in);
            const auto b = block(k);
            std::memcpy(room.data() + done, b->bytes.data() + in, size_t(m)), done += m;
        }
        return room.data();
    }
};
}  // namespace

std::unique_ptr<Source> openSource(const std::string& path) {
    auto f = std::make_unique<Fetched>();
    f->path = path;
    uint8_t first[16];
    double n = -1;
    for (int k = 0; (n = fetched(path, 0, sizeof first, first)) == -1; ++k) {      // it may be there and the line have failed: asked once only, a whole war went without roads and nobody was told
        if (k == 8) lost(path);
        emscripten_thread_sleep(100 << k);
    }
    if (n < double(sizeof first)) return nullptr;
    f->size_ = uint64_t(n);
    return f;
}
std::vector<uint8_t> readFar(const std::string& path) {
    std::vector<uint8_t> b = readWhole(path), out;
    if (!b.empty()) return b;
    for (const char* end : {"", ".less"}) if (const auto f = *end && path.ends_with(".less") ? nullptr : openSource(path + end)) {
        std::vector<uint8_t> room;
        for (uint64_t at = 0; at < f->size(); at += 1 << 20) {                            // by the megabyte: what the camera asks for goes in between
            const auto* p = f->read(at, size_t(std::min<uint64_t>(1 << 20, f->size() - at)), room);
            if (!p) return {};
            b.insert(b.end(), p, p + std::min<uint64_t>(1 << 20, f->size() - at));
        }
        return *end ? less::restore(b, out) ? out : std::vector<uint8_t>() : b;
    }
    return {};
}
std::vector<uint8_t> readAside(const std::string& path) {          // the game goes on without it: no reason to stop
    std::vector<uint8_t> b(1 << 20);
    double n = -1;
    for (int k = 0; k < 3 && n == -1; ++k) n = fetched(std::filesystem::path(path).lexically_normal().string(), 0, b.size(), b.data());
    return n < 0 || n > double(b.size()) ? std::vector<uint8_t>() : (b.resize(size_t(n)), b);
}
}  // namespace map
