#include "savefile.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#ifdef _WIN32
#include <io.h>
#define fsync _commit
#else
#include <unistd.h>
#endif

namespace savefile {
namespace {
constexpr char kMagic[8] = {'W', 'W', '2', 'S', 'A', 'V', 'E', '\n'};           // the line end shows a file mangled as text
constexpr uint64_t kMost = 1ull << 32;                                          // no part is anywhere near this

struct Out {
    std::vector<uint8_t> b;
    template <class T> void number(T v) { auto* p = reinterpret_cast<const uint8_t*>(&v); b.insert(b.end(), p, p + sizeof v); }
    void text(const std::string& s) { number(uint32_t(s.size())), b.insert(b.end(), s.begin(), s.end()); }
};
struct In {
    const uint8_t *p, *end;
    bool ok = true;
    template <class T> T number() { T v{}; if (size_t(end - p) < sizeof v) { ok = false; return v; } std::memcpy(&v, p, sizeof v), p += sizeof v; return v; }
    std::string text() { auto n = number<uint32_t>(); if (!ok || n > size_t(end - p)) { ok = false; return {}; } std::string s(reinterpret_cast<const char*>(p), n); p += n; return s; }
};

// Magic, length of the header, header, its hash. Then for each part its bytes and their hash.
bool header(const uint8_t* p, size_t n, Header& h, size_t& used, std::string& error) {
    if (n < 16 || std::memcmp(p, kMagic, 8)) return error = "not a saved game", false;
    In in{p + 8, p + n};
    auto version = in.number<uint32_t>(), size = in.number<uint32_t>();
    if (version > kVersion) return error = "written by a newer version of the game", false;
    if (size > size_t(in.end - in.p) || size_t(in.end - in.p) - size < 8) return error = "the file is cut short", false;
    const uint8_t* body = in.p;
    uint64_t check;
    std::memcpy(&check, body + size, 8);
    if (check != hash(body, size)) return error = "the file is damaged", false;
    In q{body, body + size};
    Header r;
    r.version = version, r.commit = q.text(), r.minutes = q.number<int64_t>(), r.written = q.number<int64_t>(), r.line = q.text();
    for (auto k = q.number<uint32_t>(); q.ok && k; --k) { auto name = q.text(); auto bytes = q.number<uint64_t>(); r.parts.push_back({name, bytes}); q.ok &= bytes < kMost; }
    if (!q.ok || q.p != q.end) return error = "the file is damaged", false;
    h = std::move(r), used = size_t(body - p) + size + 8;
    return true;
}
bool slurp(const std::string& path, size_t most, std::vector<uint8_t>& b, std::string& error) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return error = "cannot open " + path, false;
    uint8_t part[65536];
    for (size_t n; b.size() < most && (n = std::fread(part, 1, sizeof part, f)) > 0;) b.insert(b.end(), part, part + n);
    const bool ok = !std::ferror(f);
    std::fclose(f);
    return ok || (error = "cannot read " + path, false);
}
}  // namespace

uint64_t hash(const uint8_t* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
const Part* File::find(const std::string& name) const {
    for (auto& p : parts) if (p.name == name) return &p;
    return nullptr;
}

std::vector<uint8_t> pack(const File& f) {
    Out h, o;
    h.text(f.head.commit), h.number(f.head.minutes), h.number(f.head.written), h.text(f.head.line), h.number(uint32_t(f.parts.size()));
    for (auto& p : f.parts) h.text(p.name), h.number(uint64_t(p.bytes.size()));
    o.b.insert(o.b.end(), kMagic, kMagic + 8), o.number(kVersion), o.number(uint32_t(h.b.size()));
    o.b.insert(o.b.end(), h.b.begin(), h.b.end()), o.number(hash(h.b.data(), h.b.size()));
    for (auto& p : f.parts) o.b.insert(o.b.end(), p.bytes.begin(), p.bytes.end()), o.number(hash(p.bytes.data(), p.bytes.size()));
    return std::move(o.b);
}
bool unpack(const std::vector<uint8_t>& b, File& f, std::string& error) {
    File r;
    size_t at = 0;
    if (!header(b.data(), b.size(), r.head, at, error)) return false;
    for (auto& [name, size] : r.head.parts) {
        if (b.size() - at < 8 || size > b.size() - at - 8) return error = "the file is cut short", false;
        uint64_t check;
        std::memcpy(&check, &b[at + size], 8);
        if (check != hash(&b[at], size)) return error = "the file is damaged (" + name + ")", false;
        r.parts.push_back({name, {b.begin() + ptrdiff_t(at), b.begin() + ptrdiff_t(at + size)}}), at += size + 8;
    }
    if (at != b.size()) return error = "the file is damaged", false;
    f = std::move(r);
    return true;
}

bool write(const std::string& path, const File& f, std::string& error) {
    const std::vector<uint8_t> b = pack(f);
    const std::string fresh = path + ".new";
    FILE* o = std::fopen(fresh.c_str(), "wb");
    if (!o) return error = "cannot write " + fresh, false;
    bool ok = std::fwrite(b.data(), 1, b.size(), o) == b.size();
    ok &= std::fflush(o) == 0 && fsync(fileno(o)) == 0;
    ok &= std::fclose(o) == 0;
    std::error_code e;
    if (ok) std::filesystem::rename(fresh, path, e);            // over the older one, on every system
    if (ok && !e) return true;
    std::remove(fresh.c_str());
    return error = "cannot write " + path, false;
}
bool read(const std::string& path, File& f, std::string& error) {
    std::vector<uint8_t> b;
    return slurp(path, size_t(-1), b, error) && unpack(b, f, error);
}
bool peek(const std::string& path, Header& h, std::string& error) {
    std::vector<uint8_t> b;
    size_t used;
    return slurp(path, 65536, b, error) && header(b.data(), b.size(), h, used, error);
}
}  // namespace savefile
