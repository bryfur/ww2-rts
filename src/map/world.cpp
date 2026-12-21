#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fcntl.h>
#include <fstream>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace map {
namespace {

constexpr int64_t floorDiv(int64_t a, int64_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
uint32_t hash(int32_t x, int32_t y, uint32_t s) {
    uint32_t h = uint32_t(x) * 0x8da6b343u ^ uint32_t(y) * 0xd8163841u ^ s * 0xcb1ab31fu;
    h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u;
    return h ^ h >> 15;
}
float unit(uint32_t h) { return float(h >> 8) * (1.0f / 16777216.0f); }
// Smooth noise, -1..1, one knot per unit; x and y are global so tiles agree.
float noise(double x, double y, uint32_t s) {
    double fx = std::floor(x), fy = std::floor(y);
    int32_t ix = int32_t(fx), iy = int32_t(fy);
    float u = float(x - fx), v = float(y - fy);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    float a = unit(hash(ix, iy, s)), b = unit(hash(ix + 1, iy, s));
    float c = unit(hash(ix, iy + 1, s)), d = unit(hash(ix + 1, iy + 1, s));
    return 2 * (a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v) - 1;
}
uint16_t toHeight(float m) { return uint16_t(std::clamp((m - kHeightBase) / kHeightScale + 0.5f, 0.0f, 65535.0f)); }
float metres(uint16_t v) { return v * kHeightScale + kHeightBase; }

struct Reader {
    const uint8_t *p, *end;
    template <class T> T get() {
        T v{};
        if (p + sizeof v > end) { p = end + 1; return v; }
        std::memcpy(&v, p, sizeof v), p += sizeof v;
        return v;
    }
    std::string str() {
        auto n = get<uint16_t>();
        if (p + n > end) { p = end + 1; return {}; }
        std::string s(reinterpret_cast<const char*>(p), n);
        p += n;
        return s;
    }
    bool ok() const { return p <= end; }
};

}  // namespace

// Lambert azimuthal equal-area on WGS84, centred on 52 N 20 E.
namespace {
constexpr double A = 6378137.0, F = 1 / 298.257223563, E2 = F * (2 - F), DEG = 3.14159265358979323846 / 180;
const double E1 = std::sqrt(E2);
double q(double s) { return (1 - E2) * (s / (1 - E2 * s * s) - std::log((1 - E1 * s) / (1 + E1 * s)) / (2 * E1)); }
struct Laea {
    double qp = q(1), s0 = std::sin(52 * DEG), b0 = std::asin(q(s0) / qp), rq = A * std::sqrt(qp / 2);
    double d = A * std::cos(52 * DEG) / std::sqrt(1 - E2 * s0 * s0) / (rq * std::cos(b0));
} const P;
}  // namespace
void project(double lon, double lat, double& x, double& y) {
    double b = std::asin(q(std::sin(lat * DEG)) / P.qp), l = (lon - 20) * DEG;
    double B = P.rq * std::sqrt(2 / (1 + std::sin(P.b0) * std::sin(b) + std::cos(P.b0) * std::cos(b) * std::cos(l)));
    x = B * P.d * std::cos(b) * std::sin(l);
    y = B / P.d * (std::cos(P.b0) * std::sin(b) - std::sin(P.b0) * std::cos(b) * std::cos(l));
}
void unproject(double x, double y, double& lon, double& lat) {
    double u = x / P.d, v = y * P.d, r = std::hypot(u, v);
    if (r < 1e-6) { lon = 20, lat = 52; return; }
    double c = 2 * std::asin(std::min(1.0, r / (2 * P.rq)));
    double b = std::asin(std::cos(c) * std::sin(P.b0) + v * std::sin(c) * std::cos(P.b0) / r);
    lon = 20 + std::atan2(u * std::sin(c), r * std::cos(P.b0) * std::cos(c) - v * std::sin(P.b0) * std::sin(c)) / DEG;
    double t = b;                                         // authalic to geographic latitude
    for (int i = 0; i < 6; ++i) {
        double s = std::sin(t), k = 1 - E2 * s * s;
        t += k * k / (2 * std::cos(t)) * (P.qp * std::sin(b) / (1 - E2) - s / k + std::log((1 - E1 * s) / (1 + E1 * s)) / (2 * E1));
    }
    lat = t / DEG;
}

World::~World() {
    if (file_) munmap(const_cast<uint8_t*>(file_), size_);
}

bool World::open(const std::string& terrain, const std::string& vectors, std::string& error) {
    int fd = ::open(terrain.c_str(), O_RDONLY);
    struct stat st{};
    if (fd < 0 || fstat(fd, &st) || size_t(st.st_size) < sizeof(Header)) { error = "cannot read " + terrain; if (fd >= 0) close(fd); return false; }
    size_ = size_t(st.st_size);
    void* m = mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (m == MAP_FAILED) { error = "cannot map " + terrain; return false; }
    file_ = static_cast<const uint8_t*>(m);
    auto* h = reinterpret_cast<const Header*>(file_);
    if (std::memcmp(h->magic, "WW2MAP1", 8) || h->index + h->count * sizeof(Entry) > size_) { error = terrain + " is not a terrain file"; return false; }
    leaf_ = int(h->leaf), count_ = h->count;
    // The index follows data of any length, so it may be unaligned; every supported CPU reads it fine.
    entries_ = reinterpret_cast<const Entry*>(file_ + h->index);
    madvise(m, size_, MADV_RANDOM);
    return readVectors(vectors, error);
}

bool World::readVectors(const std::string& path, std::string& error) {
    std::ifstream f(path, std::ios::binary);
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    if (b.size() < 12 || std::memcmp(b.data(), "WW2VEC1", 8)) { error = "cannot read " + path; return false; }
    Reader r{b.data() + 8, b.data() + b.size()};
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        Country c;
        c.id = r.get<uint8_t>(), c.r = r.get<uint8_t>(), c.g = r.get<uint8_t>(), c.b = r.get<uint8_t>();
        c.x = r.get<float>(), c.y = r.get<float>(), c.reach = r.get<float>(), c.name = r.str();
        countries.push_back(std::move(c));
    }
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        Place p;
        p.x = r.get<float>(), p.y = r.get<float>(), p.people = r.get<uint32_t>();
        p.rank = r.get<uint8_t>(), p.capital = r.get<uint8_t>(), p.owner = r.get<uint8_t>(), p.name = r.str();
        places.push_back(std::move(p));
    }
    std::stable_sort(places.begin(), places.end(), [](const Place& a, const Place& b) {
        int ra = a.capital ? -1 : a.rank, rb = b.capital ? -1 : b.rank;
        return ra != rb ? ra < rb : a.people > b.people;
    });
    for (auto& d : detail_) d.squares.resize(size_t(1) << (2 * d.level));
    std::vector<int32_t> pts;
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        auto kind = r.get<uint8_t>(), rank = r.get<uint8_t>();
        auto m = r.get<uint32_t>();
        if (r.p + size_t(m) * 8 > r.end) { r.p = r.end + 1; break; }
        pts.resize(size_t(m) * 2);
        std::memcpy(pts.data(), r.p, size_t(m) * 8), r.p += size_t(m) * 8;
        for (auto& d : detail_) {
            double side = tileSize(d.level) * 10;
            for (uint32_t i = 0, j = 1; j < m; ++j) {
                double dx = double(pts[2 * j]) - pts[2 * i], dy = double(pts[2 * j + 1]) - pts[2 * i + 1];
                if (j + 1 < m && dx * dx + dy * dy < d.thin * d.thin * 100) continue;
                Segment s{pts[2 * i], pts[2 * i + 1], pts[2 * j], pts[2 * j + 1], kind, rank};
                auto at = [&](double v, double o) { return std::clamp(int((v - o * 10) / side), 0, (1 << d.level) - 1); };
                int x0 = at(std::min(s.x0, s.x1), kX0), x1 = at(std::max(s.x0, s.x1), kX0);
                int y0 = at(std::min(s.y0, s.y1), kY0), y1 = at(std::max(s.y0, s.y1), kY0);
                for (int y = y0; y <= y1; ++y)
                    for (int x = x0; x <= x1; ++x) d.squares[size_t(y) << d.level | size_t(x)].push_back(s);
                i = j;
            }
        }
    }
    ownerSide = r.get<uint32_t>();
    auto z = r.get<uint32_t>();
    if (!r.ok() || r.p + z > r.end) { error = path + " is cut short"; return false; }
    owner.resize(size_t(ownerSide) * ownerSide);
    if (ZSTD_decompress(owner.data(), owner.size(), r.p, z) != owner.size()) { error = path + ": bad ownership grid"; return false; }
    return true;
}

const Entry* World::find(int level, int64_t x, int64_t y) const {
    if (x < 0 || y < 0 || x >= (1 << level) || y >= (1 << level)) return nullptr;
    uint64_t k = key(level, uint32_t(x), uint32_t(y));
    auto* e = std::lower_bound(entries_, entries_ + count_, k, [](const Entry& a, uint64_t v) { return a.key < v; });
    return e != entries_ + count_ && e->key == k ? e : nullptr;
}

void World::decode(const Entry* e, Leaf& o) const {
    decodeHeights(file_ + e->offset, e->heightSize, o.height, kHeightN);
    o.n = e->coverN - 2;
    size_t cells = size_t(e->coverN) * e->coverN;
    thread_local std::vector<uint8_t> raw;
    raw.resize(cells * 2);
    ZSTD_decompress(raw.data(), raw.size(), file_ + e->offset + e->heightSize, e->coverSize);
    o.pair.assign(raw.begin(), raw.begin() + ptrdiff_t(cells));
    o.frac.assign(raw.begin() + ptrdiff_t(cells), raw.end());
}

std::shared_ptr<const World::Leaf> World::leafAt(int64_t x, int64_t y) {
    auto* e = find(leaf_, x, y);
    if (!e) return nullptr;
    {
        std::lock_guard lock(mutex_);
        if (auto it = cache_.find(e->key); it != cache_.end()) {
            order_.splice(order_.begin(), order_, it->second.second);
            return it->second.first;
        }
    }
    auto leaf = std::make_shared<Leaf>();
    decode(e, *leaf);
    std::lock_guard lock(mutex_);
    if (!cache_.count(e->key)) {
        order_.push_front(e->key);
        cache_[e->key] = {leaf, order_.begin()};
        if (cache_.size() > 96) cache_.erase(order_.back()), order_.pop_back();
    }
    return leaf;
}

// A stored tile. Leaf tiles keep cover twice as fine as their heights; four cells are merged into one here, and the
// border needs a second ring of fine cells, which only the neighbours have.
void World::stored(const Entry* e, int level, uint32_t tx, uint32_t ty, Tile& t) {
    if (level != leaf_) {
        thread_local Leaf l;
        decode(e, l);
        std::memcpy(t.height, l.height, sizeof t.height);
        for (size_t i = 0; i < l.pair.size() && i < size_t(kCoverN) * kCoverN; ++i) t.cover[2 * i] = l.pair[i], t.cover[2 * i + 1] = l.frac[i];
        return;
    }
    std::shared_ptr<const Leaf> near[3][3];
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) near[j][i] = leafAt(int64_t(tx) + i - 1, int64_t(ty) + j - 1);
    const Leaf& l = *near[1][1];
    std::memcpy(t.height, l.height, sizeof t.height);
    const int n = l.n, step = n / kCells, N = n + 2;
    for (int y = 0; y < kCoverN; ++y)
        for (int x = 0; x < kCoverN; ++x) {
            int w[16] = {};
            for (int j = 0; j < step; ++j) for (int i = 0; i < step; ++i) {
                int fx = (x - 1) * step + i, fy = (y - 1) * step + j;
                int a = fx < 0 ? 0 : fx >= n ? 2 : 1, b = fy < 0 ? 0 : fy >= n ? 2 : 1;
                auto& q = near[b][a];
                if (!q) { w[Water] += 510; continue; }
                size_t k = size_t(fy - (b - 1) * n + 1) * size_t(N) + size_t(fx - (a - 1) * n + 1);
                w[q->pair[k] & 15] += 510 - q->frac[k], w[q->pair[k] >> 4] += q->frac[k];
            }
            int a = int(std::max_element(w, w + 16) - w), b = a ? 0 : 1;
            for (int c = 0; c < 16; ++c) if (c != a && w[c] > w[b]) b = c;
            if (!w[b]) b = a;
            uint8_t* o = &t.cover[(size_t(y) * kCoverN + size_t(x)) * 2];
            o[0] = uint8_t(a | b << 4), o[1] = a == b ? 0 : uint8_t(std::min(255, w[b] * 510 / (w[a] + w[b])));
        }
}

// A tile finer than the stored ones: smooth interpolation plus small relief, and cover edges broken up by noise.
void World::generated(int level, uint32_t tx, uint32_t ty, Tile& t) {
    const int up = level - leaf_, s = 1 << up;
    const double cell = tileSize(level) / kCells, coarse = tileSize(leaf_) / kCells;
    std::shared_ptr<const Leaf> near[3][3];
    const int64_t lx = tx >> up, ly = ty >> up;
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) near[j][i] = leafAt(lx + i - 1, ly + j - 1);

    // Heights of the stored grid around this tile.
    const int64_t gx = int64_t(tx) * kCells, gy = int64_t(ty) * kCells;       // in cells of this level
    const int W = kCells / s + 6;
    const int64_t wx = floorDiv(gx, s) - 2, wy = floorDiv(gy, s) - 2;
    thread_local std::vector<float> win, mid;
    win.resize(size_t(W) * W), mid.resize(size_t(W) * kHeightN);
    for (int j = 0; j < W; ++j)
        for (int i = 0; i < W; ++i) {
            int64_t a = floorDiv(wx + i, kCells), b = floorDiv(wy + j, kCells);
            auto& l = near[b - ly + 1][a - lx + 1];
            win[size_t(j) * W + i] = l ? metres(l->height[size_t(wy + j - b * kCells + 1) * kHeightN + size_t(wx + i - a * kCells + 1)]) : 0.0f;
        }
    auto weights = [&](int64_t g, int64_t w0, int& i0, float w[4]) {
        int64_t c = floorDiv(g, s);
        float f = float(g - c * s) / float(s), f2 = f * f, f3 = f2 * f;
        i0 = int(c - w0) - 1;
        w[0] = 0.5f * (-f3 + 2 * f2 - f), w[1] = 0.5f * (3 * f3 - 5 * f2 + 2), w[2] = 0.5f * (-3 * f3 + 4 * f2 + f), w[3] = 0.5f * (f3 - f2);
    };
    for (int x = 0; x < kHeightN; ++x) {
        int i; float w[4];
        weights(gx + x - 1, wx, i, w);
        for (int j = 0; j < W; ++j) {
            const float* r = &win[size_t(j) * W + i];
            mid[size_t(j) * kHeightN + x] = r[0] * w[0] + r[1] * w[1] + r[2] * w[2] + r[3] * w[3];
        }
    }

    // Cover: look up the stored cell a little to one side, by noise, so edges wander instead of stepping.
    int n = 2 * kCells;
    for (auto& r : near) for (auto& l : r) if (l) n = l->n;
    const double fine = tileSize(leaf_) / n;
    for (int y = 0; y < kCoverN; ++y)
        for (int x = 0; x < kCoverN; ++x) {
            double px = (double(gx) + x - 0.5) * cell, py = (double(gy) + y - 0.5) * cell;
            double k = fine * 0.55;
            double qx = px + k * (noise(px / 23, py / 23, 1) + 0.5 * noise(px / 7, py / 7, 2));
            double qy = py + k * (noise(px / 23, py / 23, 3) + 0.5 * noise(px / 7, py / 7, 4));
            int64_t cx = int64_t(std::floor(qx / fine)), cy = int64_t(std::floor(qy / fine));
            int64_t a = floorDiv(cx, n), b = floorDiv(cy, n);
            uint8_t* o = &t.cover[(size_t(y) * kCoverN + x) * 2];
            auto& l = near[std::clamp<int64_t>(b - ly + 1, 0, 2)][std::clamp<int64_t>(a - lx + 1, 0, 2)];
            if (!l) { o[0] = o[1] = 0; continue; }
            size_t i = size_t(cy - b * n + 1) * size_t(n + 2) + size_t(cx - a * n + 1);
            // A mixed cell becomes one class or the other, in patches.
            uint8_t p = l->pair[i];
            float f = l->frac[i] / 510.0f;
            uint8_t c = f > 0 && 0.5f + 0.75f * noise(px / 31, py / 31, 5) < f ? p >> 4 : p & 15;
            o[0] = uint8_t(c | c << 4), o[1] = 0;
        }

    for (int y = 0; y < kHeightN; ++y) {
        int j; float w[4];
        weights(gy + y - 1, wy, j, w);
        const float* r = &mid[size_t(j) * kHeightN];
        for (int x = 0; x < kHeightN; ++x) {
            float h = r[x] * w[0] + r[x + kHeightN] * w[1] + r[x + 2 * kHeightN] * w[2] + r[x + 3 * kHeightN] * w[3];
            int x1 = std::min(x + 1, kHeightN - 1);
            float slope = std::fabs(r[x1 + kHeightN] - r[x + kHeightN]) + std::fabs(r[x + 2 * kHeightN] - r[x + kHeightN]) / float(s);
            float rough = 0.25f + 5.0f * std::min(1.0f, slope / float(cell));
            const uint8_t* c = &t.cover[(size_t(std::min(y, kCoverN - 1)) * kCoverN + std::min(x, kCoverN - 1)) * 2];
            if ((c[0] & 15) == Water) rough = 0;
            double px = double(gx + x - 1) * cell, py = double(gy + y - 1) * cell;
            for (int o = 1; rough > 0 && o <= up; ++o) {
                double knot = 2 * coarse / double(1 << (o - 1));
                h += rough * float(knot) * 0.009f * noise(px / knot, py / knot, uint32_t(10 + o));
            }
            t.height[size_t(y) * kHeightN + x] = toHeight(h);
        }
    }
}

// Seen from afar, woods stand above the ground. (Up close the trees themselves are drawn instead.)
void World::raiseWoods(int level, uint32_t tx, uint32_t ty, Tile& t) const {
    if (level < 8 || level >= kThings) return;
    const double cell = tileSize(level) / kCells;
    auto wood = [&](int x, int y) {
        x = std::clamp(x, 0, kCoverN - 1), y = std::clamp(y, 0, kCoverN - 1);
        const uint8_t* c = &t.cover[(size_t(y) * kCoverN + x) * 2];
        int f = c[1];
        return float(((c[0] & 15) == Tree ? 510 - f : 0) + ((c[0] >> 4) == Tree ? f : 0)) / 510.0f;
    };
    for (int y = 0; y < kHeightN; ++y)
        for (int x = 0; x < kHeightN; ++x) {
            float w = 0.25f * (wood(x - 1, y - 1) + wood(x, y - 1) + wood(x - 1, y) + wood(x, y));
            if (w <= 0) continue;
            double px = (double(tx) * kCells + x) * cell, py = (double(ty) * kCells + y) * cell;
            float h = 12.0f + (level >= 11 ? 3.5f * noise(px / 19, py / 19, 30) : 0.0f);
            auto& v = t.height[size_t(y) * kHeightN + x];
            v = uint16_t(std::min(65535.0f, v + w * h / kHeightScale));
        }
}

void World::drawLines(int level, uint32_t tx, uint32_t ty, Tile& t) const {
    std::memset(t.lines, 255, sizeof t.lines);
    const Detail* d = &detail_[2];
    for (auto& c : detail_) if (level >= c.level) { d = &c; break; }
    const double size = tileSize(level) * 10, cell = size / kCells;                         // decimetres
    const double ox = (kX0 * 10 + tx * size), oy = (kY0 * 10 + ty * size), side = tileSize(d->level) * 10;
    const double reach = kLineReach * cell;
    auto at = [&](double v, double o) { return std::clamp(int(std::floor((v - o * 10) / side)), 0, (1 << d->level) - 1); };
    for (int by = at(oy - reach, kY0); by <= at(oy + size + reach, kY0); ++by)
        for (int bx = at(ox - reach, kX0); bx <= at(ox + size + reach, kX0); ++bx)
            for (auto& s : d->squares[size_t(by) << d->level | size_t(bx)]) {
                if (s.kind == River && (level > 9 || s.rank > level + 2)) continue;       // close up, the land cover has the water
                if (s.kind == Rail && (level < 5 || (s.rank && level < 8))) continue;
                float x0 = float((s.x0 - ox) / cell) + 0.5f, y0 = float((s.y0 - oy) / cell) + 0.5f;  // border cell, then centres
                float x1 = float((s.x1 - ox) / cell) + 0.5f, y1 = float((s.y1 - oy) / cell) + 0.5f;
                int ax = std::max(0, int(std::floor(std::min(x0, x1))) - kLineReach), bxx = std::min(kCoverN - 1, int(std::ceil(std::max(x0, x1))) + kLineReach);
                int ay = std::max(0, int(std::floor(std::min(y0, y1))) - kLineReach), byy = std::min(kCoverN - 1, int(std::ceil(std::max(y0, y1))) + kLineReach);
                float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, inv = l2 > 0 ? 1 / l2 : 0;
                for (int y = ay; y <= byy; ++y)
                    for (int x = ax; x <= bxx; ++x) {
                        float px = float(x) - x0, py = float(y) - y0;
                        float k = std::clamp((px * dx + py * dy) * inv, 0.0f, 1.0f);
                        float ex = px - k * dx, ey = py - k * dy, e2 = ex * ex + ey * ey;
                        if (e2 >= float(kLineReach * kLineReach)) continue;
                        auto v = uint8_t(std::sqrt(e2) * (255.0f / kLineReach));
                        uint8_t& o = t.lines[(size_t(y) * kCoverN + x) * 4 + s.kind];
                        o = std::min(o, v);
                    }
            }
}

// Trees in woods, a few in the fields, houses in towns: one candidate per square of a grid, jittered.
void World::placeThings(int level, uint32_t tx, uint32_t ty, Tile& t) const {
    const double size = tileSize(level);
    const double ox = tx * size, oy = ty * size;
    std::vector<Thing> kinds[kThingKinds];
    auto coverAt = [&](float u, float v) {
        int x = std::clamp(int(u * kCells) + 1, 0, kCoverN - 1), y = std::clamp(int(v * kCells) + 1, 0, kCoverN - 1);
        return t.cover[(size_t(y) * kCoverN + x) * 2] & 15;
    };
    auto put = [&](ThingKind k, float u, float v, uint32_t h, float scale, uint8_t turn) {
        float fx = u * kCells + 1, fy = v * kCells + 1;
        int x = std::clamp(int(fx), 0, kHeightN - 2), y = std::clamp(int(fy), 0, kHeightN - 2);
        fx -= float(x), fy -= float(y);
        const uint16_t* p = &t.height[size_t(y) * kHeightN + x];
        float a = p[0] + (p[1] - p[0]) * fx, b = p[kHeightN] + (p[kHeightN + 1] - p[kHeightN]) * fx;
        kinds[k].push_back({uint16_t(u * 65535), uint16_t(v * 65535), (a + (b - a) * fy) * kHeightScale + kHeightBase,
                            uint8_t(std::clamp(scale * 128, 1.0f, 255.0f)), turn, uint8_t(h >> 24), k});
    };
    const auto rail = [&](float u, float v) {
        int x = std::clamp(int(u * kCells) + 1, 0, kCoverN - 1), y = std::clamp(int(v * kCells) + 1, 0, kCoverN - 1);
        return t.lines[(size_t(y) * kCoverN + x) * 4 + Rail] * (float(kLineReach) / 255.0f) * float(size / kCells);
    };
    const int G = 136;                                                                      // about 7.5 m apart
    for (int j = 0; j < G; ++j)
        for (int i = 0; i < G; ++i) {
            uint32_t h = hash(int32_t(tx * G + i), int32_t(ty * G + j), 40), g = hash(int32_t(h), i, 41);
            float u = (i + unit(h)) / G, v = (j + unit(g)) / G;
            int c = coverAt(u, v);
            float p = c == Tree ? 0.92f : c == Shrub ? 0.12f : c == Crop ? 0.0025f : c == Grass ? 0.012f : c == Built ? 0.05f : c == Wetland ? 0.03f : 0.0f;
            if (unit(hash(int32_t(g), j, 42)) >= p || rail(u, v) < 9) continue;
            double wx = ox + u * size, wy = oy + v * size;
            float conifer = 0.5f + 0.9f * noise(wx / 900, wy / 900, 43) + float((oy + kY0) / 2.5e6);     // more pine and spruce to the north
            float s = (0.75f + 0.5f * unit(g ^ h)) * (c == Tree ? 1.0f : 0.7f);
            put(unit(h * 31 + g) < conifer ? Conifer : Broadleaf, u, v, g, s, uint8_t(h >> 16));
        }
    const int H = 38;                                                                       // about 27 m apart
    for (int j = 0; j < H; ++j)
        for (int i = 0; i < H; ++i) {
            uint32_t h = hash(int32_t(tx * H + i), int32_t(ty * H + j), 50), g = hash(int32_t(h), j, 51);
            float u = (i + 0.3f + 0.4f * unit(h)) / H, v = (j + 0.3f + 0.4f * unit(g)) / H;
            if (coverAt(u, v) != Built || unit(g * 7) > 0.72f || rail(u, v) < 14) continue;
            double wx = ox + u * size, wy = oy + v * size;
            float turn = noise(wx / 380, wy / 380, 52) * 128 + (g & 1 ? 64 : 0) + 6 * unit(h);
            put(House, u, v, h, 0.8f + 0.55f * unit(g * 13), uint8_t(int(turn) & 255));
        }
    t.things.clear();
    for (int k = 0; k < kThingKinds; ++k) {
        t.count[k] = uint32_t(kinds[k].size());
        t.things.insert(t.things.end(), kinds[k].begin(), kinds[k].end());
    }
}

void World::bare(int level, uint32_t x, uint32_t y, Tile& t) {
    t.things.clear();
    std::fill(std::begin(t.count), std::end(t.count), 0u);
    int up = std::max(0, level - leaf_);
    const Entry* e = find(level - up, x >> up, y >> up);
    t.sea = !e;
    std::memset(t.lines, 255, sizeof t.lines);
    if (!e) {
        std::fill(std::begin(t.height), std::end(t.height), kSea);
        std::memset(t.cover, 0, sizeof t.cover);
    } else if (up) generated(level, x, y, t);
    else stored(e, level, x, y, t);
}

std::vector<double> World::rail(double x0, double y0, double x1, double y1) const {
    std::vector<double> out;
    const Detail& d = detail_[0];
    const double side = tileSize(d.level);
    auto at = [&](double v, double o) { return std::clamp(int((v - o) / side), 0, (1 << d.level) - 1); };
    std::vector<std::array<int32_t, 4>> seen;                   // a segment is listed in every square it touches
    for (int y = at(y0, kY0); y <= at(y1, kY0); ++y) for (int x = at(x0, kX0); x <= at(x1, kX0); ++x)
        for (auto& s : d.squares[size_t(y) << d.level | size_t(x)])
            if (s.kind == Rail && std::max(s.x0, s.x1) >= x0 * 10 && std::min(s.x0, s.x1) <= x1 * 10 && std::max(s.y0, s.y1) >= y0 * 10 && std::min(s.y0, s.y1) <= y1 * 10)
                seen.push_back({s.x0, s.y0, s.x1, s.y1});
    std::sort(seen.begin(), seen.end());
    seen.erase(std::unique(seen.begin(), seen.end()), seen.end());
    for (auto& s : seen) for (int32_t v : s) out.push_back(v / 10.0);
    return out;
}

void World::load(int level, uint32_t x, uint32_t y, Tile& t) {
    bare(level, x, y, t);
    if (!t.sea) {
        drawLines(level, x, y, t);
        if (level == kThings) placeThings(level, x, y, t);
        raiseWoods(level, x, y, t);
    }
    auto [a, b] = std::minmax_element(std::begin(t.height), std::end(t.height));
    t.lo = metres(*a), t.hi = metres(*b);
}

}  // namespace map
