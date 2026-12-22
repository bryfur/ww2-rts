#include "less.hpp"
#include "codec.hpp"
#include "net.hpp"

namespace map::less {
namespace {
enum Kind : uint32_t { Index = 1, Vectors };
struct Head { char magic[8]; uint32_t kind, words, sizes, before; uint64_t at, whole, full, middle; };      // full: of what comes out; middle: of what zstd holds; before: bytes ahead of the lines
constexpr char kMagic[8] = {'W', 'W', '2', 'L', 'E', 'S', 'S', '1'};
template <class T> T get(const uint8_t* p) { T v; std::memcpy(&v, p, sizeof v); return v; }
template <class T> void add(Bytes& b, T v) { const size_t n = b.size(); b.resize(n + sizeof v), std::memcpy(b.data() + n, &v, sizeof v); }

Bytes wrap(Head h, const Bytes& middle) {
    std::memcpy(h.magic, kMagic, 8), h.middle = middle.size();
    Bytes out(sizeof h + ZSTD_compressBound(middle.size()));
    std::memcpy(out.data(), &h, sizeof h);
    out.resize(sizeof h + ZSTD_compress(out.data() + sizeof h, out.size() - sizeof h, middle.data(), middle.size(), 19));
    return out;
}
uint64_t follows(const uint8_t* row, uint32_t words, uint32_t sizes) {
    uint64_t at = get<uint64_t>(row + 8);
    for (uint32_t w = 4; w < words; ++w) if (sizes >> w & 1) at += get<uint32_t>(row + w * 4);
    return at;
}
}  // namespace

// What each row differs from the one before, then the first byte of all rows, the second, and so on.
Bytes packIndex(const uint8_t* rows, size_t bytes, uint32_t words, uint32_t sizes, uint64_t at, uint64_t whole) {
    const size_t step = words * 4, n = bytes / step;
    Bytes middle(n * step), row(step);
    const Bytes none(step);
    for (size_t i = 0; i < n; ++i) {
        const uint8_t *r = rows + i * step, *p = i ? r - step : none.data();
        const uint64_t key = get<uint64_t>(r) - get<uint64_t>(p), place = get<uint64_t>(r + 8) - (i ? follows(p, words, sizes) : 0);
        std::memcpy(row.data(), &key, 8), std::memcpy(row.data() + 8, &place, 8);
        for (uint32_t w = 4; w < words; ++w) { const uint32_t d = get<uint32_t>(r + w * 4) - get<uint32_t>(p + w * 4), z = d << 1 ^ (0u - (d >> 31)); std::memcpy(row.data() + w * 4, &z, 4); }
        for (size_t c = 0; c < step; ++c) middle[c * n + i] = row[c];
    }
    return wrap({{}, Index, words, sizes, 0, at, whole, n * step, 0}, middle);
}

// All before the lines; the heads of the lines; the ways from point to point; and what follows the lines.
Bytes packVectors(const Bytes& f) {
    const uint8_t *p = f.data() + 8, *e = f.data() + f.size();
    auto text = [&] { p += 2 + get<uint16_t>(p); };
    if (f.size() < 16 || std::memcmp(f.data(), "WW2VEC1", 8)) return {};
    uint32_t n = get<uint32_t>(p);
    for (p += 4; n-- && p + 18 < e;) p += 16, text();
    n = get<uint32_t>(p);
    for (p += 4; n-- && p + 17 < e;) p += 15, text();
    const uint32_t lines = get<uint32_t>(p), before = uint32_t(p + 4 - f.data());
    Bytes middle(f.data(), p + 4), heads, ways;
    p += 4;
    int64_t x = 0, y = 0;
    for (uint32_t i = 0; i < lines; ++i) {
        if (p + 6 > e || size_t(e - p - 6) / 8 < get<uint32_t>(p + 2)) return {};
        const uint32_t m = get<uint32_t>(p + 2);
        heads.insert(heads.end(), p, p + 6), p += 6;
        for (uint32_t k = 0; k < m; ++k, p += 8) {
            const int32_t a = get<int32_t>(p), b = get<int32_t>(p + 4);
            netio::sig(ways, a - x), netio::sig(ways, b - y), x = a, y = b;
        }
    }
    add(middle, uint64_t(ways.size()));
    middle.insert(middle.end(), heads.begin(), heads.end()), middle.insert(middle.end(), ways.begin(), ways.end()), middle.insert(middle.end(), p, e);
    return wrap({{}, Vectors, 0, 0, before, 0, 0, f.size(), 0}, middle);
}

bool restore(const Bytes& packed, Bytes& out, uint64_t at, uint64_t whole) {
    Head h;
    if (packed.size() < sizeof h) return false;
    std::memcpy(&h, packed.data(), sizeof h);
    if (std::memcmp(h.magic, kMagic, 8) || h.at != at || h.whole != whole || h.full > 1u << 30 || h.middle > 1u << 30) return false;
    Bytes middle(size_t(h.middle));
    if (ZSTD_decompress(middle.data(), middle.size(), packed.data() + sizeof h, packed.size() - sizeof h) != middle.size()) return false;
    out.clear();
    if (h.kind == Index) {
        const size_t step = h.words * 4;
        if (h.words < 4 || h.words > 32 || h.full != h.middle || h.full % step) return false;
        const size_t n = size_t(h.full) / step;
        out.resize(size_t(h.full));
        const Bytes none(step);
        for (size_t i = 0; i < n; ++i) {
            uint8_t* r = out.data() + i * step;
            const uint8_t* p = i ? r - step : none.data();
            for (size_t c = 0; c < step; ++c) r[c] = middle[c * n + i];
            const uint64_t key = get<uint64_t>(r) + get<uint64_t>(p), place = get<uint64_t>(r + 8) + (i ? follows(p, h.words, h.sizes) : 0);
            std::memcpy(r, &key, 8), std::memcpy(r + 8, &place, 8);
            for (uint32_t w = 4; w < h.words; ++w) { const uint32_t z = get<uint32_t>(r + w * 4), d = (z >> 1 ^ (0u - (z & 1))) + get<uint32_t>(p + w * 4); std::memcpy(r + w * 4, &d, 4); }
        }
        return true;
    }
    if (h.kind != Vectors || h.before < 12 || uint64_t(h.before) + 8 > middle.size()) return false;
    const uint8_t *p = middle.data() + h.before, *e = middle.data() + middle.size();
    const uint32_t lines = get<uint32_t>(p - 4);
    const uint64_t ways = get<uint64_t>(p);
    p += 8;
    if (uint64_t(lines) * 6 > uint64_t(e - p) || ways > uint64_t(e - p) - uint64_t(lines) * 6) return false;
    out.reserve(size_t(h.full));
    out.insert(out.end(), middle.data(), middle.data() + h.before);
    const uint8_t *w = p + size_t(lines) * 6, *end = w + ways;
    int64_t x = 0, y = 0;
    for (uint32_t i = 0; i < lines; ++i, p += 6) {
        out.insert(out.end(), p, p + 6);
        for (uint32_t m = get<uint32_t>(p + 2); m-- && w < end;) {
            const uint64_t a = netio::var(w, end), b = netio::var(w, end);
            x += int64_t(a >> 1) ^ -int64_t(a & 1), y += int64_t(b >> 1) ^ -int64_t(b & 1), add(out, int32_t(x)), add(out, int32_t(y));
        }
    }
    out.insert(out.end(), end, e);
    return out.size() == h.full;
}
}  // namespace map::less
