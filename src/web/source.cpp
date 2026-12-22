// The big map files in a browser: pieces fetched by HTTP ranges, in blocks, with the newest kept in memory; the browser's own cache keeps
// more on disk. The game runs in a worker and its helpers in more of them, and a worker may wait for the network.
#include "map/source.hpp"
#include <algorithm>
#include <condition_variable>
#include <cstring>
#include <emscripten.h>
#include <emscripten/threading.h>
#include <list>
#include <mutex>
#include <unordered_map>

// Bytes `from` up to `to` of a file into memory at `into`; returns the size of the whole file, or -1.
EM_JS(double, ww2_fetch, (const char* path, double from, double to, uint8_t* into), {
    if (typeof process == 'object' && process.versions && process.versions.node) {         // a test without a browser
        try {
            const fs = require('fs'), f = fs.openSync(UTF8ToString(path), 'r');
            const n = fs.readSync(f, HEAPU8, into >>> 0, to - from, from), all = fs.fstatSync(f).size;
            fs.closeSync(f);
            return n < 0 ? -1 : all;
        } catch (e) { return -1; }
    }
    try {
        const x = new XMLHttpRequest();
        x.open('GET', UTF8ToString(path), false);
        x.responseType = 'arraybuffer';
        x.setRequestHeader('Range', 'bytes=' + from + '-' + (to - 1));
        x.send();
        if (x.status != 206) return -1;
        const b = new Uint8Array(x.response);
        if (b.length > to - from) return -1;
        HEAPU8.set(b, into >>> 0);
        return Number(x.getResponseHeader('Content-Range').split('/')[1]);
    } catch (e) { return -1; }
});

namespace map {
namespace {
constexpr uint64_t kBlock = 256 << 10;                  // four or five tiles, neighbours mostly
constexpr size_t kKeep = 256;                           // blocks in memory: 64 MB

struct Fetched : Source {
    std::string path;
    struct Block { std::vector<uint8_t> bytes; bool ready = false; std::list<uint64_t>::iterator place; };
    mutable std::mutex mutex;
    mutable std::condition_variable came;
    mutable std::unordered_map<uint64_t, std::shared_ptr<Block>> blocks;
    mutable std::list<uint64_t> order;                  // newest first

    // The war is worked out from the same map everywhere, so a piece that does not come may not be left out: ask again, then give up aloud.
    double fetch(uint64_t from, uint64_t to, uint8_t* into) const {
        for (int k = 0;; ++k) {
            const double n = ww2_fetch(path.c_str(), double(from), double(to), into);
            if (n >= 0) return n;
            if (k == 8) {
                MAIN_THREAD_EM_ASM({ if (Module.ww2Lost) Module.ww2Lost(UTF8ToString($0)); }, path.c_str());
                emscripten_force_exit(1);
            }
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
        if (n > 4 * kBlock) { fetch(at, at + n, room.data()); return room.data(); }        // an index: once, and not through the blocks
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
    const double n = ww2_fetch(path.c_str(), 0, sizeof first, first);
    if (n < double(sizeof first)) return nullptr;
    f->size_ = uint64_t(n);
    return f;
}
}  // namespace map
