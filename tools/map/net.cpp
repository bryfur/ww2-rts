// Turn today's OpenStreetMap network into the roads and rivers of 1939, as far as a program can.
//     g++ -O2 -std=c++20 net.cpp ../../src/map/world.cpp -lzstd -o net
//     [WW2_CHART=asia] net PICKED europe.map europe.vec MOTORWAYS.txt OUT.net THREADS TOWNS.tsv BRIDGES.tsv
//
// 1. Motorways, slip roads and dated later roads go; the Autobahn and autostrade of 1939 come from OpenHistoricalMap.
// 2. Roundabouts become plain junctions, and dual carriageways one road.
// 3. By-passes: where a main road runs round a place and an old road runs through it at little extra length, the
//    signs of a modern road are counted (see `evidence`). Enough of them, and the main road goes back through the place.
// 4. Bridges over the great rivers that were built later go, where we have a list of those of 1939.
// 5. Streets outside the place as it was in 1939 go.
// 6. Every town is joined to its neighbours along the shortest good road, and those roads become main roads. Express
//    roads that no such route needs go.
// 7. Rivers get a width: a tag, the land cover, or the length of all streams above.
// Numbers marked "tuned" were set by eye on Poland, Germany, France and England; they have no other source.
#include "../../src/map/net.hpp"
#include "../../src/map/world.hpp"
#include "osm.hpp"
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <mutex>
#include <numeric>
#include <queue>
#include <sstream>
#include <string_view>
#include <thread>
#include <unordered_map>
using sv = std::string_view;
using osm::Way_;

struct Pt { int32_t x, y; };                                    // map decimetres
struct Vec { double x, y; };
double dist(Pt a, Pt b) { return std::hypot(double(a.x) - b.x, double(a.y) - b.y) / 10; }

int threads = 5;
template <class F> void parallel(size_t n, size_t step, F f) {
    std::atomic<size_t> next = 0;
    std::vector<std::thread> t;
    for (int k = 0; k < threads; ++k) t.emplace_back([&, k] { for (size_t i; (i = next.fetch_add(step)) < n;) for (size_t j = i; j < std::min(n, i + step); ++j) f(j, k); });
    for (auto& x : t) x.join();
}
uint32_t hashOf(sv s) { uint32_t h = 2166136261u; for (char c : s) h = (h ^ uint8_t(c)) * 16777619u; return s.empty() ? 0 : h | 1; }

enum State : uint8_t { Kept, Dropped };
struct W {
    size_t ref;                                                 // into refs
    uint32_t n, flags, refName, name;
    uint16_t width;
    uint8_t kind, cls, state, hint;
};
enum Hint : uint8_t { Separated = 1, ByName = 2, Dual = 4, Fast = 8,         // signs of a road built after the war
                      Later = 16 };                                             // surely later: out from the start, but may mend a gap
// Gives the memory back. (`v = {}` does not: it empties a vector and keeps its room.)
template <class... V> void let(V&... v) { ((void)V().swap(v), ...); }
std::string scratch = ".";
// A great array that is filled, changed a little, and from then on only read. freeze() puts it into a nameless file, so that a build host short
// of memory can let go of the parts nobody looks at. (Not before: every change in a mapped file is written to the disk again and again.)
template <class T> class Held {
    std::vector<T> own_;
    T* p_ = nullptr;
    size_t n_ = 0;
    bool frozen_ = false;
public:
    void reserve(size_t n) { own_.reserve(n), p_ = own_.data(); }
    void resize(size_t n) { own_.resize(n), p_ = own_.data(), n_ = n; }
    size_t size() const { return n_; }
    T& operator[](size_t i) { return p_[i]; }
    const T& operator[](size_t i) const { return p_[i]; }
    void freeze() {
        const int fd = ::open(scratch.c_str(), O_TMPFILE | O_RDWR, 0600);
        const size_t bytes = n_ * sizeof(T);
        for (size_t at = 0; at < bytes;) { const auto k = fd < 0 ? -1 : ::write(fd, reinterpret_cast<const char*>(p_) + at, std::min<size_t>(bytes - at, 64u << 20)); if (k <= 0) { perror(scratch.c_str()); exit(1); } at += size_t(k); }
        let(own_);
        p_ = static_cast<T*>(mmap(nullptr, bytes, PROT_READ, MAP_SHARED, fd, 0));
        if (p_ == MAP_FAILED) { perror(scratch.c_str()); exit(1); }
        ::close(fd), frozen_ = true;
    }
    void drop() { if (frozen_) munmap(p_, n_ * sizeof(T)); let(own_), p_ = nullptr, n_ = 0, frozen_ = false; }
};
Held<Pt> pos;
Held<uint32_t> refs;
std::vector<W> ways;
std::vector<std::pair<uint32_t, uint32_t>> joins;               // nodes that became one place
std::vector<uint8_t> roundabout;                                // bit per node
map::World world;
// Everything here is in the chart's own metres, whichever it is; the game has its charts side by side on one table.
void project(double lon, double lat, double& x, double& y) { map::project(map::chart(), lon, lat, x, y), x -= map::east(map::chart()); }
void unproject(double x, double y, double& lon, double& lat) { map::unproject(x + map::east(map::chart()), y, lon, lat); }
float height(double x, double y) { return world.height(x + map::east(map::chart()), y); }
map::Cover cover(double x, double y) { return world.cover(x + map::east(map::chart()), y); }
std::vector<map::Line> rails() {
    auto all = world.rails();
    for (auto& l : all) for (size_t i = 0; i < l.xy.size(); i += 2) l.xy[i] -= map::east(map::chart());
    return all;
}
auto t0 = std::chrono::steady_clock::now();
void say(const char* f, auto... a) {
    long pages = 0, held = 0, shared = 0;                       // what is ours alone, not the files we have open
    if (FILE* m = fopen("/proc/self/statm", "r")) { if (fscanf(m, "%ld %ld %ld", &pages, &held, &shared) != 3) held = shared = 0; fclose(m); }
    printf("[%6.1f s, %4.1f GB] ", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), double(held - shared) * 4096 / 1e9);
    printf(f, a...), puts(""), fflush(stdout);
}

bool soundsLikeBypass(sv n) {
    for (sv k : {"mgehung", "mfahrung", "bwodnic", "ypass", "y-pass", "ocade", "ontournement", "angenzial", "Variante ", "bchvat", "lkerülő", "olitoare", "entura", "bilaznica",
                 "бъезд", "бход", "б'їзд", "бхід", "плинк", "plinkkel", "pvedce", "mbersõit", "hikulku", "mkørsel", "mfartsvej", "örbifart", "mkjøring", "ircunvalaci",
                 "ircumvala", "ondweg", "andweg", "ériphérique", "xpressway", "chnellstra", "колово", "αρακαμ", "estring", "esttangente", "elief road", "вкружна"})
        if (n.find(k) != sv::npos) return true;
    return false;
}

void load(const std::string& dir) {
    osm::Mapped nodes(dir + "/nodes.bin"), file(dir + "/ways.bin");
    size_t n = nodes.n / sizeof(osm::Node);
    pos.resize(n), roundabout.assign(n / 8 + 1, 0);
    auto* q = reinterpret_cast<const osm::Node*>(nodes.p);
    parallel(n, 65536, [&](size_t i, int) {
        double x = 0, y = 0;
        if (q[i].lon != INT32_MAX) project(q[i].lon / 1e7, q[i].lat / 1e7, x, y);
        pos[i] = {int32_t(std::lround(x * 10)), int32_t(std::lround(y * 10))};
    });
    size_t km[osm::kClasses] = {}, late = 0;
    const bool water = getenv("WW2_WATER");                    // rivers alone, to try them out
    // WW2_BOX="west south east north": only the ways that begin there, to try something out in a minute.
    double box[4] = {-999, -999, 999, 999};
    if (const char* t = getenv("WW2_BOX")) sscanf(t, "%lf %lf %lf %lf", box, box + 1, box + 2, box + 3);
    size_t all = 0, total = 0;
    for (const uint8_t *p = file.p, *e = p + file.n; p < e; ++all) { Way_ w; std::memcpy(&w, p, sizeof w), p += sizeof w + w.n * 4ull + w.text, total += w.n; }
    if (box[0] <= -999) ways.reserve(all), refs.reserve(total);
    for (const uint8_t *p = file.p, *e = p + file.n; p < e;) {
        Way_ w;
        std::memcpy(&w, p, sizeof w), p += sizeof w;
        if (box[0] > -999 && w.n) {
            uint32_t k;
            std::memcpy(&k, p, 4);
            if (q[k].lon < box[0] * 1e7 || q[k].lat < box[1] * 1e7 || q[k].lon > box[2] * 1e7 || q[k].lat > box[3] * 1e7) { p += w.n * 4ull + w.text; continue; }
        }
        W o{refs.size(), w.n, w.flags, 0, 0, w.width, w.kind, w.cls, Kept, 0};
        refs.resize(refs.size() + w.n);
        std::memcpy(&refs[o.ref], p, w.n * 4ull), p += w.n * 4ull;
        sv name(reinterpret_cast<const char*>(p)), ref(name.data() + name.size() + 1);
        p += w.text;
        o.name = hashOf(name), o.refName = hashOf(ref);
        if (w.kind == osm::Way) {
            // Drop what cannot be of 1939.
            if (w.year > 1939 && w.year < 2100 && w.cls <= osm::Secondary && !(w.flags & osm::Bridge)) o.hint |= Later, ++late;    // (bridges get rebuilt)
            if (w.flags & osm::Link) o.hint |= Later;
            if (w.cls == osm::Motorway) o.state = Dropped;
            if (soundsLikeBypass(name)) o.hint |= ByName;
            if (w.flags & osm::MotorRoad) o.hint |= ByName;
            if (w.flags & osm::Fast) o.hint |= Fast;
        }
        if (w.kind == osm::Water && (w.flags & osm::Tunnel)) o.state = Dropped;                 // piped streams
        if (o.n < 2 || (water && w.kind != osm::Water)) o.state = Dropped;
        ways.push_back(o);
        if (o.kind == osm::Way && o.state == Kept && !(o.hint & Later)) { double l = 0; for (uint32_t i = 1; i < o.n; ++i) l += dist(pos[refs[o.ref + i - 1]], pos[refs[o.ref + i]]); km[o.cls] += size_t(l); }
    }
    munmap(const_cast<uint8_t*>(nodes.p), nodes.n), munmap(const_cast<uint8_t*>(file.p), file.n);
    say("%zu ways, %zu points, %zu dated later than 1939", ways.size(), refs.size(), late);
    const char* names[] = {"motorway", "trunk", "primary", "secondary", "tertiary", "minor", "street", "track"};
    for (int i = 0; i < osm::kClasses; ++i) printf("    %-10s %8zu km\n", names[i], km[i] / 1000);
}
bool road(const W& w) { return w.kind == osm::Way && w.state == Kept; }

struct Sets {
    std::vector<uint32_t> up;
    explicit Sets(size_t n) : up(n) { std::iota(up.begin(), up.end(), 0u); }
    uint32_t find(uint32_t a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; }
    void join(uint32_t a, uint32_t b) { up[find(a)] = find(b); }
};

void roundabouts() {
    std::vector<uint32_t> list;
    for (uint32_t i = 0; i < ways.size(); ++i) if (road(ways[i]) && (ways[i].flags & osm::Roundabout)) list.push_back(i);
    std::vector<std::pair<uint32_t, uint32_t>> at;              // node, index in list
    for (uint32_t k = 0; k < list.size(); ++k) for (uint32_t i = 0; i < ways[list[k]].n; ++i) at.push_back({refs[ways[list[k]].ref + i], k});
    std::sort(at.begin(), at.end());
    Sets s(list.size());
    for (size_t i = 1; i < at.size(); ++i) if (at[i].first == at[i - 1].first) s.join(at[i].second, at[i - 1].second);
    std::unordered_map<uint32_t, std::vector<uint32_t>> groups;
    for (uint32_t k = 0; k < list.size(); ++k) groups[s.find(k)].push_back(list[k]);
    size_t n = 0;
    for (auto& [_, g] : groups) {
        double x = 0, y = 0, c = 0, r = 0;
        for (auto w : g) for (uint32_t i = 0; i < ways[w].n; ++i) { Pt p = pos[refs[ways[w].ref + i]]; x += p.x, y += p.y, ++c; }
        Pt m{int32_t(x / c), int32_t(y / c)};
        for (auto w : g) for (uint32_t i = 0; i < ways[w].n; ++i) r = std::max(r, dist(m, pos[refs[ways[w].ref + i]]));
        if (r > 60) { for (auto w : g) ways[w].flags &= ~uint32_t(osm::OneWay | osm::Roundabout); continue; }     // a real square
        uint32_t first = refs[ways[g[0]].ref];
        for (auto w : g) {
            ways[w].state = Dropped;
            for (uint32_t i = 0; i < ways[w].n; ++i) {
                uint32_t v = refs[ways[w].ref + i];
                pos[v] = m, roundabout[v / 8] |= uint8_t(1 << (v & 7));
                if (v != first) joins.push_back({first, v});
            }
        }
        ++n;
    }
    say("%zu roundabouts made plain junctions", n);
}

// Pieces of ways by square, for finding neighbours.
struct Grid {
    struct Item { uint32_t way, seg; };
    std::vector<Item> items;
    std::vector<uint32_t> start;                                        // hash of the cell -> first item
    int32_t side;
    uint64_t mask = 0;
    struct Span { int x0, y0, x1, y1; };
    uint64_t hash(int32_t x, int32_t y) const { uint64_t v = (uint64_t(uint32_t(x)) << 32 | uint32_t(y)) * 0x9E3779B97F4A7C15ull; return (v ^ v >> 31) & mask; }
    Span span(uint32_t w, uint32_t i) const { const Pt a = pos[refs[ways[w].ref + i]], b = pos[refs[ways[w].ref + i + 1]]; return {cell(std::min(a.x, b.x)), cell(std::min(a.y, b.y)), cell(std::max(a.x, b.x)), cell(std::max(a.y, b.y))}; }
    template <class F> static void each(const Span& s, F f) { if (int64_t(s.x1 - s.x0) * (s.y1 - s.y0) <= 4000) for (int y = s.y0; y <= s.y1; ++y) for (int x = s.x0; x <= s.x1; ++x) f(x, y); }
    Grid(int32_t metres, const std::function<bool(const W&)>& want) : side(metres * 10) {
        size_t segs = 0, n = 16;
        for (auto& w : ways) if (want(w) && w.n) segs += w.n - 1;
        while (n < segs / 2) n *= 2;
        mask = n - 1, start.assign(n + 1, 0);
        for (uint32_t w = 0; w < ways.size(); ++w) if (want(ways[w])) for (uint32_t i = 0; i + 1 < ways[w].n; ++i) each(span(w, i), [&](int x, int y) { ++start[hash(x, y)]; });
        uint64_t sum = 0;
        for (auto& v : start) sum += v, v = uint32_t(sum);      // the end of each; filled backwards it becomes the start
        if (sum > 0xffffffffull) { puts("too many pieces for a grid"); exit(1); }
        items.resize(sum);
        for (uint32_t w = uint32_t(ways.size()); w--;) if (want(ways[w])) for (uint32_t i = ways[w].n; i-- > 1;) each(span(w, i - 1), [&](int x, int y) { items[--start[hash(x, y)]] = {w, i - 1}; });
    }
    int cell(int32_t v) const { return v >= 0 ? v / side : -((-v + side - 1) / side); }
    template <class F> void near(double x, double y, double reach, F f) const {
        for (int j = cell(int32_t(y - reach)); j <= cell(int32_t(y + reach)); ++j)
            for (int i = cell(int32_t(x - reach)); i <= cell(int32_t(x + reach)); ++i) {
                const uint64_t h = hash(i, j);
                for (uint32_t k = start[h]; k < start[h + 1]; ++k) {        // other squares may share the hash
                    const Span s = span(items[k].way, items[k].seg);
                    if (i >= s.x0 && i <= s.x1 && j >= s.y0 && j <= s.y1) f(items[k].way, items[k].seg);
                }
            }
    }
};
Pt P(uint32_t w, uint32_t i) { return pos[refs[ways[w].ref + i]]; }
// Nearest point of a piece to (x, y); all in decimetres.
double nearest(double x, double y, Pt a, Pt b, double& u, double& v) {
    double dx = double(b.x) - a.x, dy = double(b.y) - a.y, l = dx * dx + dy * dy, k = l > 0 ? std::clamp(((x - a.x) * dx + (y - a.y) * dy) / l, 0.0, 1.0) : 0;
    u = a.x + k * dx, v = a.y + k * dy;
    return std::hypot(x - u, y - v);
}

void carriageways() {
    auto want = [](const W& w) { return road(w) && (w.flags & osm::OneWay) && w.cls <= osm::Street; };
    Grid g(60, want);
    struct Match { float share = 0; std::array<uint32_t, 6> with{~0u, ~0u, ~0u, ~0u, ~0u, ~0u}; std::array<float, 6> part{}; };
    std::vector<Match> match(ways.size());
    parallel(ways.size(), 256, [&](size_t w, int) {
        const W& a = ways[w];
        if (!want(a)) return;
        std::vector<std::pair<uint32_t, int>> hits;
        int samples = 0, found = 0;
        for (uint32_t i = 0; i + 1 < a.n; ++i) {
            Pt p = P(uint32_t(w), i), q = P(uint32_t(w), i + 1);
            double l = dist(p, q);
            int n = std::max(1, int(l / 15));
            double ux = (q.x - p.x) / (l * 10 + 1e-6), uy = (q.y - p.y) / (l * 10 + 1e-6);
            for (int k = 0; k < n; ++k) {
                double x = p.x + (q.x - p.x) * (k + 0.5) / n, y = p.y + (q.y - p.y) * (k + 0.5) / n, best = 1e9;
                uint32_t who = ~0u;
                g.near(x, y, 450, [&](uint32_t v, uint32_t s) {
                    if (v == w) return;
                    const W& b = ways[v];
                    if (b.cls != a.cls) return;
                    Pt c = P(v, s), d = P(v, s + 1);
                    double m = dist(c, d) * 10 + 1e-6, dot = ((d.x - c.x) * ux + (d.y - c.y) * uy) / m;
                    if (dot > -0.85) return;
                    double u1, v1, e = nearest(x, y, c, d, u1, v1);
                    bool same = (a.refName && a.refName == b.refName) || (a.name && a.name == b.name);
                    if (e < (same ? 450 : 200) && e < best) best = e, who = v;
                });
                ++samples;
                if (who == ~0u) continue;
                ++found;
                auto it = std::find_if(hits.begin(), hits.end(), [&](auto& h) { return h.first == who; });
                if (it == hits.end()) hits.push_back({who, 1}); else ++it->second;
            }
        }
        std::sort(hits.begin(), hits.end(), [](auto& x, auto& y) { return x.second > y.second; });
        match[w].share = float(found) / float(std::max(1, samples));
        for (size_t k = 0; k < std::min<size_t>(6, hits.size()); ++k) match[w].with[k] = hits[k].first, match[w].part[k] = float(hits[k].second) / float(samples);
    });
    auto dual = [&](uint32_t w) { return match[w].share >= 0.5f; };
    std::vector<std::pair<uint32_t, uint32_t>> starts;
    for (uint32_t w = 0; w < ways.size(); ++w) if (dual(w)) starts.push_back({refs[ways[w].ref], w});
    std::sort(starts.begin(), starts.end());
    Sets chain(ways.size());
    for (auto& [_, w] : starts) {
        uint32_t end = refs[ways[w].ref + ways[w].n - 1];
        for (auto it = std::lower_bound(starts.begin(), starts.end(), std::pair{end, 0u}); it != starts.end() && it->first == end; ++it)
            if (ways[it->second].cls == ways[w].cls) chain.join(w, it->second);
    }
    std::unordered_map<uint32_t, double> length;
    auto len = [&](uint32_t w) { double l = 0; for (uint32_t i = 1; i < ways[w].n; ++i) l += dist(P(w, i - 1), P(w, i)); return l; };
    for (auto& [_, w] : starts) length[chain.find(w)] += len(w);
    std::vector<std::pair<double, uint32_t>> order;
    for (auto& [_, w] : starts) order.push_back({-length[chain.find(w)], w});
    std::sort(order.begin(), order.end(), [&](auto& a, auto& b) { uint32_t x = chain.find(a.second), y = chain.find(b.second); return std::tie(a.first, x, a.second) < std::tie(b.first, y, b.second); });
    std::vector<uint8_t> chosen(ways.size(), 0);
    std::vector<uint32_t> gone;
    for (auto& [_, w] : order) {
        if (chosen[w]) continue;
        chosen[w] = 1, ways[w].hint |= Dual;
        for (uint32_t v : match[w].with) {
            if (v == ~0u || chosen[v] || !dual(v)) continue;
            float beside = 0;                                   // how much of it runs beside what stays
            for (size_t k = 0; k < 6; ++k) if (uint32_t o = match[v].with[k]; o != ~0u && chosen[o] == 1) beside += match[v].part[k];
            if (beside >= 0.55f) chosen[v] = 2, gone.push_back(v);
        }
    }
    double km = 0;
    for (uint32_t w : gone) ways[w].state = Dropped, km += len(w) / 1000;
    // Move the ends of side roads over to the carriageway that stays.
    std::vector<uint8_t> used(pos.size(), 0);                   // roads leaving each node, up to 3
    for (auto& w : ways) if (road(w)) for (uint32_t i = 0; i < w.n; ++i) { uint8_t& u = used[refs[w.ref + i]]; u = uint8_t(std::min(3, u + (i == 0 || i + 1 == w.n ? 1 : 2))); }
    std::vector<std::pair<uint32_t, Pt>> moved;
    for (uint32_t w : gone) for (uint32_t i = 0; i < ways[w].n; ++i) {
        uint32_t n = refs[ways[w].ref + i];
        if (!used[n]) continue;
        double best = 700, bx = 0, by = 0;
        uint32_t to = ~0u;
        g.near(pos[n].x, pos[n].y, 700, [&](uint32_t v, uint32_t s) {
            if (chosen[v] != 1) return;
            // Where the choice changes from one side to the other, the end of the one is led over to the other.
            if (used[n] == 1) for (uint32_t k = 0; k < ways[v].n; ++k) if (refs[ways[v].ref + k] == n) return;
            double x, y, e = nearest(pos[n].x, pos[n].y, P(v, s), P(v, s + 1), x, y);
            if (e < best) best = e, bx = x, by = y, to = dist({int32_t(x), int32_t(y)}, P(v, s)) < dist({int32_t(x), int32_t(y)}, P(v, s + 1)) ? refs[ways[v].ref + s] : refs[ways[v].ref + s + 1];
        });
        if (to != ~0u && to != n) moved.push_back({n, {int32_t(bx), int32_t(by)}}), joins.push_back({n, to});
    }
    for (auto& [n, p] : moved) pos[n] = p;
    for (auto& w : ways) if (w.state == Kept) w.flags &= ~uint32_t(osm::OneWay);
    say("%.0f km of second carriageways removed", km);
}

// Roads that pass over or under other roads.
void separations() {
    Grid g(80, [](const W& w) { return road(w) && (w.flags & (osm::Bridge | osm::Tunnel)); });
    std::vector<std::vector<std::array<uint32_t, 4>>> found(static_cast<size_t>(threads));
    parallel(ways.size(), 1024, [&](size_t w, int t) {
        const W& a = ways[w];
        if (!road(a)) return;
        for (uint32_t i = 0; i + 1 < a.n; ++i) {
            Pt p = P(uint32_t(w), i), q = P(uint32_t(w), i + 1);
            double l = dist(p, q) * 5 + 1;
            if (l > 20000) continue;
            g.near((p.x + double(q.x)) / 2, (p.y + double(q.y)) / 2, l, [&](uint32_t v, uint32_t s) {
                if (v == w) return;
                Pt c = P(v, s), d = P(v, s + 1);
                double rx = double(q.x) - p.x, ry = double(q.y) - p.y, sx = double(d.x) - c.x, sy = double(d.y) - c.y, z = rx * sy - ry * sx;
                if (std::fabs(z) < 1) return;
                double k = ((c.x - double(p.x)) * sy - (c.y - double(p.y)) * sx) / z, m = ((c.x - double(p.x)) * ry - (c.y - double(p.y)) * rx) / z;
                if (k <= 0.001 || k >= 0.999 || m <= 0.001 || m >= 0.999) return;
                found[size_t(t)].push_back({uint32_t(w), i + (k > 0.5), v, s + (m > 0.5)});
            });
        }
    });
    size_t n = 0;
    for (auto& f : found) for (auto& [w, i, v, s] : f) {
        if (ways[w].cls == osm::Track && ways[v].cls == osm::Track) continue;
        ways[w].hint |= Separated, ways[v].hint |= Separated;
        joins.push_back({refs[ways[w].ref + i], refs[ways[v].ref + s]});      // in 1939 the two met
        ++n;
    }
    say("%zu places where one road passes over another", n);
}

// ---- The network as a graph. A vertex is a node where roads meet or end; an edge the stretch between two.
struct Edge { uint32_t a, b, way, from, to; float len; };
std::vector<Edge> edges;
std::vector<uint8_t> cls, off, quiet;                           // per edge: class now; removed; no town needs it
std::vector<uint32_t> nodeOf, first, adj;                       // vertex -> node; adjacency (edge numbers)
// Node -> vertex + 1, or 0. Vertices are numbered in the order of the nodes, so a bit for each node and a running count do.
struct Vert {
    std::vector<uint64_t> bits;
    std::vector<uint32_t> before;
    uint32_t operator[](size_t i) const { const uint64_t b = bits[i / 64], m = 1ull << (i % 64); return b & m ? before[i / 64] + uint32_t(std::popcount(b & (m - 1))) + 1 : 0; }
} vert;
uint32_t vertices = 0;
constexpr uint32_t kJoin = ~0u;                                 // Edge::way of a join

void graph(uint8_t kind) {
    let(edges, adj, first, nodeOf);
    std::vector<uint8_t> count(pos.size(), 0);
    auto want = [&](const W& w) { return w.kind == kind && w.state == Kept; };
    for (auto& w : ways) if (want(w)) for (uint32_t i = 0; i < w.n; ++i) { uint8_t& c = count[refs[w.ref + i]]; c = uint8_t(std::min(2, c + (i == 0 || i + 1 == w.n ? 2 : 1))); }
    if (kind == osm::Way) for (auto& [a, b] : joins) if (count[a] && count[b]) count[a] = count[b] = 2;
    vert.bits.assign(pos.size() / 64 + 1, 0), vert.before.assign(pos.size() / 64 + 1, 0), nodeOf.clear();
    for (uint32_t i = 0; i < pos.size(); ++i) {
        if (i % 64 == 0) vert.before[i / 64] = uint32_t(nodeOf.size());
        if (count[i] == 2) nodeOf.push_back(i), vert.bits[i / 64] |= 1ull << (i % 64);
    }
    vertices = uint32_t(nodeOf.size());
    size_t most = joins.size();
    for (auto& w : ways) if (want(w)) for (uint32_t i = 1; i < w.n; ++i) most += count[refs[w.ref + i]] == 2;
    edges.shrink_to_fit(), edges.reserve(most);
    for (uint32_t k = 0; k < ways.size(); ++k) {
        const W& w = ways[k];
        if (!want(w)) continue;
        uint32_t from = 0;
        float l = 0;
        for (uint32_t i = 1; i < w.n; ++i) {
            l += float(dist(P(k, i - 1), P(k, i)));
            if (count[refs[w.ref + i]] == 2) edges.push_back({vert[refs[w.ref + from]] - 1, vert[refs[w.ref + i]] - 1, k, from, i, std::max(l, 0.1f)}), from = i, l = 0;
        }
    }
    size_t real = edges.size();
    if (kind == osm::Way) for (auto& [a, b] : joins) if (count[a] == 2 && count[b] == 2 && a != b) edges.push_back({vert[a] - 1, vert[b] - 1, kJoin, 0, 0, float(dist(pos[a], pos[b])) + 0.1f});
    first.assign(vertices + 1, 0);
    for (auto& e : edges) ++first[e.a], ++first[e.b];
    for (uint32_t i = 0, s = 0; i <= vertices; ++i) { uint32_t c = first[i]; first[i] = s, s += c; }
    adj.resize(edges.size() * 2);
    std::vector<uint32_t> at(first.begin(), first.end());
    for (uint32_t i = 0; i < edges.size(); ++i) adj[at[edges[i].a]++] = i, adj[at[edges[i].b]++] = i;
    cls.resize(edges.size()), off.assign(edges.size(), 0);
    for (size_t i = 0; i < edges.size(); ++i) cls[i] = edges[i].way == kJoin ? uint8_t(osm::Minor) : ways[edges[i].way].cls, off[i] = edges[i].way != kJoin && ways[edges[i].way].hint & Later ? 1 : 0;
    say("%u junctions and ends, %zu stretches", vertices, real);
}

struct Spot { double x, y; uint32_t people; uint8_t cls; double r; };    // metres; r: how far the place reached in 1939
std::vector<Spot> spots;

void places(const std::string& dir, const char* towns) {
    // People in 1939 for towns where a source has them: name-free, matched by position (tools/map/towns.py).
    std::vector<std::array<double, 3>> known;
    if (towns) {
        std::ifstream f(towns);
        for (std::string l; std::getline(f, l);) {
            if (l.empty() || l[0] == '#' || l[0] == 'l') continue;
            std::istringstream s(l);
            double lon, lat, n, x, y;
            if (s >> lon >> lat >> n) project(lon, lat, x, y), known.push_back({x, y, n});
        }
        say("%zu towns with their people in 1939", known.size());
    }
    std::unordered_map<uint64_t, std::vector<uint32_t>> cell;
    auto key = [](double x, double y) { return uint64_t(uint32_t(int32_t(std::floor(x / 5000)))) << 32 | uint32_t(int32_t(std::floor(y / 5000))); };
    for (uint32_t i = 0; i < known.size(); ++i) cell[key(known[i][0], known[i][1])].push_back(i);
    osm::Mapped f(dir + "/spots.bin");
    auto* s = reinterpret_cast<const osm::SpotRec*>(f.p);
    size_t matched = 0;
    for (size_t i = 0; i < f.n / sizeof *s; ++i) {
        if (s[i].cls > osm::Castle) continue;
        Spot o{0, 0, s[i].people, s[i].cls, 0};
        project(s[i].lon / 1e7, s[i].lat / 1e7, o.x, o.y);
        if (o.cls <= osm::Hamlet) {
            double p = o.people ? o.people * 0.9 : 0, best = o.cls <= osm::Town ? 4000 : 1500;
            bool later = false;                                     // founded after the war: not on the map
            for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b)
                if (auto it = cell.find(key(o.x + a * 5000, o.y + b * 5000)); it != cell.end()) for (uint32_t k : it->second)
                    if (double d = std::hypot(known[k][0] - o.x, known[k][1] - o.y); d < best && (o.cls <= osm::Town || (known[k][2] < 15000 && (known[k][2] || d < 600)))) best = d, p = known[k][2], later = !known[k][2], ++matched;
            if (later) continue;
            if (!p) p = o.cls == osm::City ? 60000 : o.cls == osm::Town ? 6000 : o.cls == osm::Village ? 500 : 60;     // guesses
            // People to the hectare, from village to old city: 20 to 150 (our estimate).
            double hectares = p / std::clamp(20 + 25 * std::log10(std::max(p, 1000.0) / 1000), 20.0, 110.0);
            o.people = uint32_t(p), o.r = std::max(o.cls == osm::Hamlet ? 180.0 : 330.0, std::sqrt(hectares * 1e4 / 3.1416) * 1.15);
        }
        spots.push_back(o);
    }
    say("%zu places and landmarks, %zu matched with people in 1939", spots.size(), matched);
}

// Places by square. Large towns have a list of their own, so that looking far for them does not mean every hamlet.
struct SpotGrid {
    static constexpr double S = 2500, FAR = 1500;               // square; towns reaching further than FAR are kept apart
    std::unordered_map<uint64_t, std::vector<uint32_t>> small, large;
    static uint64_t key(int x, int y) { return uint64_t(uint32_t(x)) << 32 | uint32_t(y); }
    SpotGrid() {
        for (uint32_t i = 0; i < spots.size(); ++i) {
            const Spot& s = spots[i];
            if (s.cls > osm::Hamlet) continue;
            if (s.r <= FAR) { small[key(int(std::floor(s.x / S)), int(std::floor(s.y / S)))].push_back(i); continue; }
            const int n = int(2 * s.r / S) + 1, cx = int(std::floor(s.x / S)), cy = int(std::floor(s.y / S));      // in every square within twice its reach
            for (int y = -n; y <= n; ++y) for (int x = -n; x <= n; ++x) large[key(cx + x, cy + y)].push_back(i);
        }
    }
    // Every place the point may be inside of, to at least 1.6 times its reach.
    template <class F> void near(double x, double y, F f) const {
        const int i = int(std::floor(x / S)), j = int(std::floor(y / S));
        for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (auto it = small.find(key(i + a, j + b)); it != small.end()) for (uint32_t k : it->second) f(spots[k]);
        if (auto it = large.find(key(i, j)); it != large.end()) for (uint32_t k : it->second) f(spots[k]);
    }
};
std::unique_ptr<SpotGrid> spotGrid;
// How far inside a place of 1939: below 1 inside, above outside.
double inPlace(double x, double y) {
    double best = 99;
    spotGrid->near(x, y, [&](const Spot& s) { best = std::min(best, std::hypot(x - s.x, y - s.y) / s.r); });
    return best;
}

// A value for each vertex a search has come to; a searcher only ever sees a small part of the map.
struct Reached {
    struct Slot { uint32_t v = ~0u, from = ~0u; float d = 1e30f; };
    std::vector<Slot> slots = std::vector<Slot>(1024);
    size_t used = 0;
    size_t at(uint32_t v) const { size_t k = (v * 2654435769u >> 7) & (slots.size() - 1); while (slots[k].v != v && slots[k].v != ~0u) k = (k + 1) & (slots.size() - 1); return k; }
    Slot& make(uint32_t v) {
        if (used * 2 > slots.size()) { std::vector<Slot> old(slots.size() * 2); old.swap(slots); for (auto& s : old) if (s.v != ~0u) slots[at(s.v)] = s; }
        Slot& s = slots[at(v)];
        if (s.v == ~0u) s.v = v, ++used;
        return s;
    }
    void clear() { if (used) { if (slots.size() > 1 << 16 && used * 16 < slots.size()) slots = std::vector<Slot>(1024); else std::fill(slots.begin(), slots.end(), Slot{}); used = 0; } }
};
std::vector<uint8_t> ferry;                                     // by edge: 1 a bridge over a great river that came after 1939, and is gone; 2 the stretch of it over the water. Where today's bridge is, a ferry was near
struct Search {                                                 // one thread's shortest paths
    bool ferries = false;                                       // it may go over there
    Reached all;
    float d(uint32_t v) const { return all.slots[all.at(v)].d; }
    uint32_t from(uint32_t v) const { return all.slots[all.at(v)].from; }
    std::priority_queue<std::pair<float, uint32_t>, std::vector<std::pair<float, uint32_t>>, std::greater<>> q;
    void clear() { all.clear(), q = {}; }
    void add(uint32_t v, float c, uint32_t e) { if (c < d(v)) { auto& s = all.make(v); s.d = c, s.from = e, q.push({c, v}); } }
    // cost(edge) < 0: not that way. stop(vertex, cost): true ends the search there; done: true ends it all.
    template <class C, class S> void run(C cost, S stop) {
        while (!q.empty()) {
            auto [c, v] = q.top();
            q.pop();
            if (c > d(v)) continue;
            int s = stop(v, c);
            if (s == 2) return;
            if (s) continue;
            for (uint32_t k = first[v]; k < first[v + 1]; ++k) {
                uint32_t e = adj[k];
                if (off[e] && !(ferries && e < ferry.size() && ferry[e])) continue;
                float w = cost(e);
                if (w >= 0) add(edges[e].a == v ? edges[e].b : edges[e].a, c + w, e);
            }
        }
    }
};
Vec heading(uint32_t e, uint32_t v) {                           // direction in which edge e leaves vertex v, over its first 60 m or so
    const Edge& d = edges[e];
    if (d.way == kJoin) return {0, 0};
    bool fwd = d.a == v;
    Pt p = P(d.way, fwd ? d.from : d.to), q = p;
    double l = 0;
    for (uint32_t i = 1; i <= d.to - d.from && l < 60; ++i) { Pt n = P(d.way, fwd ? d.from + i : d.to - i); l += dist(q, n), q = n; }
    double dx = double(q.x) - p.x, dy = double(q.y) - p.y, m = std::hypot(dx, dy) + 1e-9;
    return {dx / m, dy / m};
}
bool wasRoundabout(uint32_t v) { uint32_t n = nodeOf[v]; return roundabout[n / 8] >> (n & 7) & 1; }

void bypasses(const char* log) {
    std::vector<uint32_t> order;
    for (uint32_t i = 0; i < spots.size(); ++i) if (spots[i].cls <= osm::Hamlet && (spots[i].cls <= osm::Village || spots[i].people >= 100)) order.push_back(i);
    std::sort(order.begin(), order.end(), [](uint32_t a, uint32_t b) { return spots[a].people > spots[b].people; });
    Grid g(400, [](const W& w) { return road(w) && w.cls <= osm::Street; });
    // vertex lookup: the ends of the stretch of way w that holds piece s
    std::vector<uint32_t> firstEdge(ways.size() + 1, 0);
    for (auto& e : edges) if (e.way != kJoin) ++firstEdge[e.way + 1];
    for (size_t i = 0; i < ways.size(); ++i) firstEdge[i + 1] += firstEdge[i];
    auto edgeAt = [&](uint32_t w, uint32_t s) { uint32_t e = firstEdge[w]; while (e + 1 < firstEdge[w + 1] && edges[e].to <= s) ++e; return e; };
    std::vector<Search> S(static_cast<size_t>(threads)), T(static_cast<size_t>(threads));
    std::vector<uint8_t> up(edges.size(), 255);
    std::vector<std::ostringstream> logs(static_cast<size_t>(threads));
    size_t found = 0;
    double metres = 0;
    // In rounds, largest places first: all of a round looks at the same roads, then its finds are applied in order.
    struct Find { std::vector<uint32_t> round, through; uint8_t cls; double length; };
    std::vector<std::vector<Find>> finds(order.size());
    size_t rounds[] = {0, 0, 0, 0, order.size()};
    for (size_t i = 0; i < order.size(); ++i) { uint32_t p = spots[order[i]].people; rounds[1] += p >= 20000, rounds[2] += p >= 2500, rounds[3] += p >= 300; }
    for (int turn = 0; turn < 4; ++turn) {
    parallel(rounds[turn + 1] - rounds[turn], 16, [&](size_t k0, int t) {
        const size_t k = rounds[turn] + k0;
        const Spot& s = spots[order[k]];
        const double cx = s.x * 10, cy = s.y * 10, inner = std::max(120.0, std::min(700.0, s.r * 0.45)), reach = std::clamp(s.r * 2 + 1500, 1800.0, 9000.0);
        // Roads near the middle, and the main roads around it with how near each comes.
        struct Group { uint32_t id; uint8_t cls; double near; };
        std::vector<Group> groups;
        double best = 4500;
        uint32_t at = ~0u;
        auto group = [&](uint32_t w) { return ways[w].refName ? ways[w].refName : 0x80000000u | ways[w].cls; };
        g.near(cx, cy, reach * 10, [&](uint32_t w, uint32_t i) {
            double u, v, e = nearest(cx, cy, P(w, i), P(w, i + 1), u, v) / 10;
            if (ways[w].cls <= osm::Secondary) {
                uint32_t id = group(w);
                auto it = std::find_if(groups.begin(), groups.end(), [&](auto& q) { return q.id == id; });
                if (it == groups.end()) groups.push_back({id, ways[w].cls, e}); else it->near = std::min(it->near, e), it->cls = std::min(it->cls, ways[w].cls);
            }
            if (e * 10 < best) { uint32_t d = edgeAt(w, i); if (!off[d]) best = e * 10, at = edges[d].a; }
        });
        if (at == ~0u) return;
        std::sort(groups.begin(), groups.end(), [](auto& a, auto& b) { return a.cls != b.cls ? a.cls < b.cls : a.near < b.near; });
        Search &q = S[size_t(t)], &r = T[size_t(t)];
        bool national = false;                                  // trunk and primary roads that stay outside count as one: numbers change at junctions
        for (auto& gr : groups) {
            if (gr.near < inner || gr.near > reach) continue;
            if (gr.cls <= osm::Primary) { if (national) continue; national = true; }
            auto on = [&](uint32_t e) {
                if (edges[e].way == kJoin || cls[e] > osm::Secondary) return false;
                uint32_t id = group(edges[e].way);
                if (gr.cls > osm::Primary) return id == gr.id;
                for (auto& o : groups) if (o.id == id) return o.cls <= osm::Primary && o.near >= inner;
                return false;
            };
            q.clear();
            q.add(at, 0, ~0u);
            std::vector<std::pair<float, uint32_t>> entry;
            q.run([&](uint32_t e) { return on(e) ? -1.0f : edges[e].len * (cls[e] == osm::Track ? 2.5f : 1.0f); },
                  [&](uint32_t v, float c) {
                      if (c > reach * 1.3) return 2;
                      for (uint32_t i = first[v]; i < first[v + 1]; ++i) if (!off[adj[i]] && on(adj[i])) { if (entry.size() < 14) entry.push_back({c, v}); return 1; }
                      return 0;
                  });
            if (entry.size() < 2) continue;
            // The pair of entries where going through the place costs least against going round.
            double ratio = 1.6, length = 0;
            uint32_t A = ~0u, B = ~0u;
            for (size_t i = 0; i < entry.size(); ++i) {
                r.clear(), r.add(entry[i].second, 0, ~0u);
                r.run([&](uint32_t e) { return on(e) || edges[e].way == kJoin ? edges[e].len : -1.0f; }, [&](uint32_t, float c) { return c > reach * 3 ? 2 : 0; });
                for (size_t j = 0; j < entry.size(); ++j) {
                    double l = r.d(entry[j].second);
                    if (i == j || l > 1e29 || l < 350) continue;
                    double x = (entry[i].first + entry[j].first) / l;
                    // Longer stretches win unless clearly worse, so a by-pass goes as a whole.
                    if (x < 1.6 && x - std::min(l, 6000.0) / 20000 < ratio - std::min(length, 6000.0) / 20000) ratio = x, length = l, A = entry[i].second, B = entry[j].second;
                }
            }
            if (A == ~0u) continue;
            r.clear(), r.add(A, 0, ~0u);
            r.run([&](uint32_t e) { return on(e) || edges[e].way == kJoin ? edges[e].len : -1.0f; }, [&](uint32_t v, float) { return v == B ? 2 : 0; });
            std::vector<uint32_t> round, through;
            for (uint32_t v = B; v != A && r.from(v) != ~0u;) { uint32_t e = r.from(v); round.push_back(e), v = edges[e].a == v ? edges[e].b : edges[e].a; }
            for (uint32_t end : {A, B}) for (uint32_t v = end; v != at && q.from(v) != ~0u;) { uint32_t e = q.from(v); through.push_back(e), v = edges[e].a == v ? edges[e].b : edges[e].a; }
            // Evidence that the way round is the newer road. Tuned.
            double sep = 0, fast = 0, named = 0, dual = 0, lit = 0, built = 0, straight = 0, byName = 0;
            int circles = wasRoundabout(A) + wasRoundabout(B);
            for (uint32_t e : round) {
                if (edges[e].way == kJoin) continue;
                const W& w = ways[edges[e].way];
                double l = edges[e].len / length;
                if (w.hint & Separated) ++sep;
                if (w.hint & Fast) fast += l;
                if (w.hint & Dual) dual += l;
                if (w.hint & ByName) byName += l;
                if (w.name) named += l;
                if (w.flags & (osm::Lit | osm::Sidewalk)) lit += l;
                Pt m = P(edges[e].way, (edges[e].from + edges[e].to) / 2);
                built += l * (inPlace(m.x / 10.0, m.y / 10.0) < 0.8);
            }
            for (uint32_t end : {A, B}) {                       // which one carries straight on?
                Vec in{0, 0}, a{0, 0}, b{0, 0};
                for (uint32_t i = first[end]; i < first[end + 1]; ++i) {
                    uint32_t e = adj[i];
                    if (off[e] || edges[e].way == kJoin) continue;
                    Vec h = heading(e, end);
                    if (std::find(round.begin(), round.end(), e) != round.end()) b = h;
                    else if (std::find(through.begin(), through.end(), e) != through.end()) a = h;
                    else if (cls[e] <= osm::Secondary) in = h;
                }
                if ((in.x || in.y) && (a.x || a.y) && (b.x || b.y)) straight += (a.x * in.x + a.y * in.y) + 0.03 < (b.x * in.x + b.y * in.y);
            }
            double evidence = (sep > 0 ? 1.5 : 0) + (sep > 2 ? 1 : 0) + (fast > 0.3) + (dual > 0.3) + (byName > 0.3 ? 2 : 0) + 0.8 * circles + 0.9 * straight + (ratio < 1.12) + 0.5 * (ratio < 1.3) +
                              (named < 0.3 ? 0.8 : 0) - (lit > 0.5) - (built > 0.4 ? 1.2 : 0) + (gr.cls <= osm::Primary ? 0.4 : 0) - (length < 700 ? 0.7 : 0);
            bool yes = evidence >= 2.6;
            if (log) {
                double lon, lat;
                unproject(s.x, s.y, lon, lat);
                logs[size_t(t)] << (yes ? "gone\t" : "kept\t") << lon << '\t' << lat << '\t' << s.people << '\t' << int(length) << '\t' << ratio << '\t' << evidence << '\t' << sep << '\t' << fast << '\t'
                    << dual << '\t' << byName << '\t' << named << '\t' << lit << '\t' << built << '\t' << circles << '\t' << straight << '\t' << int(gr.cls) << '\n';
            }
            if (!yes) continue;
            finds[k].push_back({std::move(round), std::move(through), gr.cls, length});
        }
    });
    for (size_t k = rounds[turn]; k < rounds[turn + 1]; ++k) for (auto& f : finds[k]) {
        ++found, metres += f.length;
        for (uint32_t e : f.round) if (edges[e].way != kJoin) off[e] = 1;
        for (uint32_t e : f.through) up[e] = std::min(up[e], f.cls);
    }
    for (size_t e = 0; e < edges.size(); ++e) if (up[e] < cls[e]) cls[e] = up[e], off[e] = 0;       // a way through a place is never itself a by-pass
    }
    if (log) { std::ofstream f(log); f << "what\tlon\tlat\tpeople\tround_m\tratio\tevidence\tseparated\tfast\tdual\tby_name\tnamed\tlit\tbuilt\troundabouts\tstraight\tclass\n"; for (auto& l : logs) f << l.str(); }
    say("%zu by-passes removed, %.0f km", found, metres / 1000);
}

// Streets built since: outside the place of 1939, or short dead ends in it.
void streets() {
    std::atomic<uint64_t> gone = 0, all = 0;
    std::vector<uint8_t> kill(edges.size(), 0);
    std::vector<float> whole(ways.size(), 0);
    for (auto& e : edges) if (e.way != kJoin) whole[e.way] += e.len;
    parallel(edges.size(), 4096, [&](size_t e, int) {
        if (edges[e].way == kJoin || off[e] || (cls[e] != osm::Street && cls[e] != osm::Minor)) return;
        const Edge& d = edges[e];
        Pt m = P(d.way, (d.from + d.to) / 2);
        double in = inPlace(m.x / 10.0, m.y / 10.0);
        if (cls[e] == osm::Minor) {                             // country lanes stay; the feeder roads of new estates end nowhere
            auto degree = [&](uint32_t v) { int n = 0; for (uint32_t i = first[v]; i < first[v + 1]; ++i) n += !off[adj[i]]; return n; };
            if (!(degree(d.a) < 2 || degree(d.b) < 2) || d.len > 250 || in < 0.8) return;
        } else {
            all += uint64_t(d.len);
            auto degree = [&](uint32_t v) { int n = 0; for (uint32_t i = first[v]; i < first[v + 1]; ++i) n += !off[adj[i]]; return n; };
            bool end = degree(d.a) < 2 || degree(d.b) < 2;
            if (in < (end ? 0.45 : 1.0)) return;
            // Long ones are the streets of villages strung out along a road, not of a new estate.
            if (whole[d.way] > (in < 6 ? 550 : 700)) return;
        }
        kill[e] = 1, gone += uint64_t(d.len);
    });
    for (size_t e = 0; e < edges.size(); ++e) off[e] |= kill[e];
    say("%.0f of %.0f km of streets are later than 1939", double(gone) / 1000, double(all) / 1000);
}

// Slip roads and dated roads are gone, which can cut a road that ran on. Put back the shortest way across such a gap.
void mend() {
    auto degree = [&](uint32_t v) { int n = 0; for (uint32_t i = first[v]; i < first[v + 1]; ++i) n += !off[adj[i]] && edges[adj[i]].way != kJoin; return n; };
    Search s;
    size_t n = 0;
    for (uint32_t v = 0; v < vertices; ++v) {
        uint32_t own = ~0u;
        bool lost = false;
        for (uint32_t i = first[v]; i < first[v + 1]; ++i) { uint32_t e = adj[i]; if (!off[e]) own = e; else lost = true; }
        if (own == ~0u || !lost || degree(v) != 1 || cls[own] > osm::Tertiary) continue;
        s.clear();
        for (uint32_t i = first[v]; i < first[v + 1]; ++i) if (uint32_t e = adj[i]; off[e]) s.add(edges[e].a == v ? edges[e].b : edges[e].a, edges[e].len, e);
        // Along removed roads only, so with the `off` marks the other way round.
        uint32_t goal = ~0u;
        while (!s.q.empty() && goal == ~0u) {
            auto [c, u] = s.q.top();
            s.q.pop();
            if (c > s.d(u) || u == v) continue;
            if (c > 1200) break;
            if (degree(u) > 0) { goal = u; break; }
            for (uint32_t k = first[u]; k < first[u + 1]; ++k) if (uint32_t e = adj[k]; off[e] || edges[e].way == kJoin) s.add(edges[e].a == u ? edges[e].b : edges[e].a, c + edges[e].len, e);
        }
        if (goal == ~0u) continue;
        for (uint32_t u = goal; u != v && s.from(u) != ~0u;) { uint32_t e = s.from(u); if (edges[e].way != kJoin) off[e] = 0, cls[e] = cls[own]; u = edges[e].a == u ? edges[e].b : edges[e].a; }
        ++n;
    }
    say("%zu gaps mended", n);
}

// Farm tracks and paths on the bed of a railway that was still running.
void railTrails() {
    struct Seg { float x0, y0, x1, y1; };
    std::unordered_map<uint64_t, std::vector<Seg>> cells;
    auto key = [](double x, double y) { return uint64_t(uint32_t(int(std::floor(x / 200)))) << 32 | uint32_t(int(std::floor(y / 200))); };
    for (auto& l : rails()) for (size_t i = 0; i + 1 < l.size(); ++i) {
        double x = l.xy[2 * i], y = l.xy[2 * i + 1], u = l.xy[2 * i + 2], v = l.xy[2 * i + 3];
        int n = int(std::hypot(u - x, v - y) / 90) + 1;
        uint64_t last = 0;
        for (int k = 0; k <= n; ++k) if (uint64_t c = key(x + (u - x) * k / n, y + (v - y) * k / n); c != last) cells[c].push_back({float(x), float(y), float(u), float(v)}), last = c;
    }
    std::vector<uint8_t> kill(edges.size(), 0);
    parallel(edges.size(), 4096, [&](size_t e, int) {
        if (off[e] || edges[e].way == kJoin || cls[e] < osm::Minor) return;
        int n = 0, on = 0;
        for (uint32_t i = edges[e].from; i < edges[e].to; ++i) {
            Pt p = P(edges[e].way, i), q = P(edges[e].way, i + 1);
            double dx = (double(q.x) - p.x) / 10, dy = (double(q.y) - p.y) / 10, m = std::hypot(dx, dy);
            int steps = int(m / 40) + 1;
            for (int k = 0; k < steps; ++k) {
                double x = p.x / 10.0 + dx * (k + 0.5) / steps, y = p.y / 10.0 + dy * (k + 0.5) / steps;
                ++n;
                auto it = cells.find(key(x, y));
                if (it == cells.end()) continue;
                for (auto& s : it->second) {
                    double sx = s.x1 - s.x0, sy = s.y1 - s.y0, l = sx * sx + sy * sy + 1e-6, t = std::clamp(((x - s.x0) * sx + (y - s.y0) * sy) / l, 0.0, 1.0);
                    if (std::hypot(x - s.x0 - t * sx, y - s.y0 - t * sy) < 7 && std::fabs(dx * sx + dy * sy) > 0.94 * m * std::sqrt(l)) { ++on; break; }
                }
            }
        }
        kill[e] = on * 10 > n * 6;
    });
    double km = 0;
    for (size_t e = 0; e < edges.size(); ++e) if (kill[e]) off[e] = 1, km += edges[e].len / 1000;
    say("%.0f km of paths on railway beds removed", km);
}

// Join every town to its neighbours; what those routes use were the main roads.
void routes() {
    Grid g(400, [](const W& w) { return road(w) && w.cls <= osm::Street; });
    struct Town { double x, y; uint32_t v, people; };
    std::vector<Town> towns;
    for (auto& s : spots) {
        if (s.cls > osm::Village || (s.cls == osm::Village && s.people < 2500)) continue;
        double best = 8000;
        uint32_t at = ~0u;
        g.near(s.x * 10, s.y * 10, 8000, [&](uint32_t w, uint32_t i) {
            double u, v, e = nearest(s.x * 10, s.y * 10, P(w, i), P(w, i + 1), u, v);
            if (e >= best) return;
            for (uint32_t j : {i, i + 1}) if (uint32_t k = vert[refs[ways[w].ref + j]]) { best = e, at = k - 1; break; }
        });
        if (at != ~0u) towns.push_back({s.x, s.y, at, s.people});
    }
    std::vector<uint8_t> rank(edges.size(), 0);                 // 2: between towns of some size, 1: between any two
    std::vector<Search> S(static_cast<size_t>(threads));
    auto work = [&](uint32_t least, double range, uint8_t value) {
        std::vector<Town> list;
        for (auto& t : towns) if (t.people >= least) list.push_back(t);
        const double cell = range;
        std::unordered_map<uint64_t, std::vector<uint32_t>> cells;
        auto key = [&](double x, double y, int i, int j) { return uint64_t(uint32_t(int(std::floor(x / cell)) + i)) << 32 | uint32_t(int(std::floor(y / cell)) + j); };
        for (uint32_t i = 0; i < list.size(); ++i) cells[key(list[i].x, list[i].y, 0, 0)].push_back(i);
        parallel(list.size(), 4, [&](size_t i, int t) {
            // The nearest town in each of eight directions, if no other lies between.
            const Town& a = list[i];
            std::vector<std::pair<double, uint32_t>> near;
            for (int p = -1; p <= 1; ++p) for (int q = -1; q <= 1; ++q) if (auto it = cells.find(key(a.x, a.y, p, q)); it != cells.end())
                for (uint32_t k : it->second) if (k != i) if (double d = std::hypot(list[k].x - a.x, list[k].y - a.y); d < range && d > 300) near.push_back({d, k});
            std::sort(near.begin(), near.end());
            std::vector<uint32_t> goals;
            for (auto& [d, k] : near) {
                bool clear = goals.size() < 10;
                for (uint32_t o : goals) clear &= std::hypot(list[o].x - list[k].x, list[o].y - list[k].y) + std::hypot(list[o].x - a.x, list[o].y - a.y) > d * 1.25;
                if (clear) goals.push_back(k);
            }
            Search& s = S[size_t(t)];
            s.clear();
            if (goals.empty()) return;
            double far = 0;
            for (uint32_t o : goals) far = std::max(far, std::hypot(list[o].x - a.x, list[o].y - a.y));
            s.add(a.v, 0, ~0u);
            size_t left = goals.size();
            s.run([&](uint32_t e) {
                      static const float f[] = {1, 1, 1, 1.12f, 1.25f, 1.6f, 1.6f, 5};     // tuned
                      if (edges[e].way == kJoin) return edges[e].len;
                      const W& w = ways[edges[e].way];
                      return edges[e].len * f[cls[e]] * (w.hint & (Separated | ByName | Fast) ? 1.6f : 1.0f);
                  },
                  [&](uint32_t v, float c) {
                      for (uint32_t o : goals) if (list[o].v == v && !--left) return 2;
                      return c > far * 3 ? 2 : 0;
                  });
            for (uint32_t o : goals) for (uint32_t v = list[o].v; v != a.v && s.from(v) != ~0u;) {
                uint32_t e = s.from(v);
                if (rank[e] < value) rank[e] = value;
                v = edges[e].a == v ? edges[e].b : edges[e].a;
            }
        });
        say("routes between %zu towns", list.size());
    };
    work(0, 60000, 1);
    work(15000, 160000, 2);
    double up = 0, down = 0;
    quiet.assign(edges.size(), 0);
    for (size_t e = 0; e < edges.size(); ++e) {
        if (off[e] || edges[e].way == kJoin) continue;
        const W& w = ways[edges[e].way];
        if (rank[e] == 2 && cls[e] > osm::Primary) cls[e] = osm::Primary, up += edges[e].len;
        else if (rank[e] == 1 && cls[e] > osm::Secondary) cls[e] = osm::Secondary, up += edges[e].len;
        else if (!rank[e] && cls[e] == osm::Tertiary) quiet[e] = 1;
        else if (!rank[e] && cls[e] <= osm::Secondary && (w.hint & (ByName | Fast) || (cls[e] == osm::Trunk && w.hint & (Separated | Dual)))) off[e] = 1, down += edges[e].len;
    }
    say("%.0f km raised to main or secondary road, %.0f km of express road no route needs removed", up / 1000, down / 1000);
}

// The great roads of the time on a further chart (data/world/roads.tsv): each is followed on today's roads from place to place, by the old way through the towns where there is one, and becomes a
// main road of the surface the table gives. One that was opened in the war says in which quarter.
std::vector<uint8_t> great, opens;                              // by edge: 0 none, 1 track, 2 gravel, 3 metalled; 0 always there, else quarters after the last of 1937
void greatRoads(std::initializer_list<const char*> paths) {
    great.assign(edges.size(), 0), opens.assign(edges.size(), 0), ferry.resize(edges.size());
    Grid g(400, [](const W& w) { return road(w) && w.cls <= osm::Street; });
    // What hangs together: a bit of road by itself in a park lies nearest to many a town, and leads nowhere.
    std::vector<uint32_t> of(first.size());
    std::iota(of.begin(), of.end(), 0u);
    auto root = [&](uint32_t v) { while (of[v] != v) v = of[v] = of[of[v]]; return v; };
    for (size_t e = 0; e < edges.size(); ++e) if (!off[e]) of[root(edges[e].a)] = root(edges[e].b);
    std::vector<uint32_t> many(of.size(), 0);
    for (uint32_t v = 0; v < of.size(); ++v) ++many[root(v)];
    Search s;
    s.ferries = true;
    std::vector<std::string> head;
    double km = 0;
    std::ifstream f;
    for (const char* path : paths) for (f = std::ifstream(path), head.clear(); f;) {
        std::string l;
        if (!std::getline(f, l)) break;
        if (l.empty() || l[0] == '#') continue;
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (head.empty()) { head = c; continue; }
        c.resize(head.size());
        auto at = [&](const char* name) { return c[size_t(std::find(head.begin(), head.end(), name) - head.begin())]; };
        const std::string surface = at("surface"), opened = at("opened");
        int year = 0, month = 1;
        std::sscanf(opened.c_str(), "%d-%d", &year, &month);
        const uint8_t kind = surface == "metalled" ? 3 : surface == "gravel" ? 2 : 1, from = year < 1938 ? uint8_t(0) : uint8_t(std::clamp((year - 1938) * 4 + (month - 1) / 3 + 1, 1, 31));
        std::istringstream points(at("points"));
        uint32_t last = ~0u;
        double lx = 0, ly = 0, found = 0, crow = 0;
        int over = 0;
        for (std::string one; std::getline(points, one, ';');) {
            double lon, lat, x, y, best = 90000;
            if (std::sscanf(one.c_str(), "%lf %lf", &lon, &lat) != 2) continue;
            project(lon, lat, x, y);
            if (std::fabs(x) > 4.09e6 || y < map::kY0 || y > map::kY0 + map::kRoot) break;
            uint32_t v = ~0u;
            std::map<uint32_t, float> near;                     // junctions about the place and how far off, metres: the nearest one may be on a slip road nobody can leave
            g.near(x * 10, y * 10, 90000, [&](uint32_t w, uint32_t i) {
                double p, q, e = nearest(x * 10, y * 10, P(w, i), P(w, i + 1), p, q);
                for (uint32_t j : {i, i + 1}) if (uint32_t k = vert[refs[ways[w].ref + j]]; k && many[root(k - 1)] > 20000) {
                    if (e < best) best = e, v = k - 1;
                    const auto it = near.emplace(k - 1, float(e / 10)).first;
                    it->second = std::min(it->second, float(e / 10));
                    break;
                }
            });
            std::erase_if(near, [&](auto& n) { return n.second > best / 10 + 1500; });
            if (v != ~0u && last != ~0u && v != last) {
                const double far = std::hypot(x - lx, y - ly);
                crow += far;
                s.clear(), s.add(last, 0, ~0u);
                bool there = false;
                double least = 1e18;
                s.run([&](uint32_t e) {
                          static const float t[] = {3, 1.05f, 1, 1.05f, 1.2f, 1.7f, 1.7f, 4};
                          if (edges[e].way == kJoin) return edges[e].len;
                          const W& w = ways[edges[e].way];
                          if (ferry[e]) return std::max(0.0f, edges[e].len - 1e6f) + (ferry[e] == 2 ? 15000 : 0);
                          return edges[e].len * (great[e] ? 0.8f : t[cls[e]]) * (w.hint & (Separated | ByName | Fast) ? 1.7f : 1.0f);
                      },
                      [&](uint32_t u, float d) {
                          if (const auto it = near.find(u); it != near.end() && u != last && d + 3 * it->second < least) least = d + 3 * it->second, v = u, there = true;
                          return d > least || d > far * 3.5 + 60000 ? 2 : 0;
                      });
                if (there) for (uint32_t u = v; u != last && s.from(u) != ~0u;) {
                    const uint32_t e = s.from(u);
                    if (edges[e].way != kJoin && ferry[e]) over += ferry[e] == 2;
                    else if (edges[e].way != kJoin) {
                        if (!great[e] || opens[e] > from) opens[e] = from;
                        great[e] = std::max(great[e], kind), cls[e] = osm::Primary, found += edges[e].len / 1000;
                    }
                    u = edges[e].a == u ? edges[e].b : edges[e].a;
                } else say("  %s: no way to %s", at("id").c_str(), one.c_str());
            }
            if (v != ~0u) last = v, lx = x, ly = y;
        }
        if (crow > 0) say("  %-20s %5.0f km, %.2f of the crow's, %d ferries", at("id").c_str(), found, found * 1000 / crow, over);
        km += found;
    }
    say("%.0f km of great roads", km);
}

// Great rivers whose bridges of 1939 are known: every other road bridge goes (data/map/bridges_1939.tsv).
void bridges(const std::string& path) {
    struct River { std::vector<uint32_t> names; double w, s, e, n; std::vector<std::array<double, 3>> stood; std::vector<std::string> called; std::vector<std::vector<Vec>> found; std::vector<Vec> gone; };
    std::vector<River> rivers;
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (c.size() < 7) continue;
        auto num = [&](size_t i) { return atof(c[i].c_str()); };
        if (c[0] == "river") {
            River r{{}, num(2), num(3), num(5), num(6), {}, {}, {}, {}};
            for (size_t a = 0, b; a <= c[1].size(); a = b + 1) { b = std::min(c[1].find('|', a), c[1].size()); r.names.push_back(hashOf(sv(c[1]).substr(a, b - a))); }
            rivers.push_back(r);
        } else if (c[0] == "bridge" && !rivers.empty()) { double x, y; project(num(2), num(3), x, y), rivers.back().stood.push_back({x, y, num(4) * 1000}), rivers.back().called.push_back(c[1]), rivers.back().found.emplace_back(); }
    }
    if (rivers.empty()) { printf("no rivers in %s\n", path.c_str()); exit(1); }
    auto which = [&](const W& w) { for (size_t i = 0; i < rivers.size(); ++i) if (std::find(rivers[i].names.begin(), rivers[i].names.end(), w.name) != rivers[i].names.end()) return int(i); return -1; };
    Grid g(200, [&](const W& w) { return w.kind == osm::Water && w.cls == osm::River && w.name && which(w) >= 0; });
    std::vector<uint32_t> fallen;
    ferry.assign(edges.size(), 0);
    for (size_t e = 0; e < edges.size(); ++e) {
        if (off[e] || edges[e].way == kJoin) continue;
        for (uint32_t i = edges[e].from; i < edges[e].to && !off[e]; ++i) {
            Pt p = P(edges[e].way, i), q = P(edges[e].way, i + 1);
            const double l = dist(p, q) * 5 + 1;
            if (l > 30000) continue;
            g.near((p.x + double(q.x)) / 2, (p.y + double(q.y)) / 2, l, [&](uint32_t v, uint32_t s) {
                if (off[e]) return;
                Pt c = P(v, s), d = P(v, s + 1);
                double rx = double(q.x) - p.x, ry = double(q.y) - p.y, sx = double(d.x) - c.x, sy = double(d.y) - c.y, z = rx * sy - ry * sx;
                if (std::fabs(z) < 1) return;
                double k = ((c.x - double(p.x)) * sy - (c.y - double(p.y)) * sx) / z, m = ((c.x - double(p.x)) * ry - (c.y - double(p.y)) * rx) / z;
                if (k < 0 || k > 1 || m < 0 || m > 1) return;
                const double x = (p.x + rx * k) / 10, y = (p.y + ry * k) / 10;
                double lon, lat;
                unproject(x, y, lon, lat);
                const auto at = std::find_if(rivers.begin(), rivers.end(), [&](const River& o) { return std::find(o.names.begin(), o.names.end(), ways[v].name) != o.names.end() && lon >= o.w && lon <= o.e && lat >= o.s && lat <= o.n; });
                if (at == rivers.end()) return;                 // a river may have several rows, each with a box of its own
                River& r = *at;
                for (size_t b = 0; b < r.stood.size(); ++b) if (std::hypot(r.stood[b][0] - x, r.stood[b][1] - y) < r.stood[b][2]) { r.found[b].push_back({lon, lat}); return; }
                off[e] = 1, ferry[e] = 2, edges[e].len += 1e6f, fallen.push_back(uint32_t(e)), r.gone.push_back({lon, lat});                     // so long that no gap is ever mended with it
            });
        }
    }
    // The rest of each such bridge goes with it, when it was drawn as several ways: whatever hangs on it and is itself on a bridge, up to one that stood.
    size_t rest = 0;
    for (size_t i = 0; i < fallen.size(); ++i) for (uint32_t v : {edges[fallen[i]].a, edges[fallen[i]].b}) for (uint32_t k = first[v]; k < first[v + 1]; ++k) {
        const uint32_t e = adj[k];
        if (off[e] || edges[e].way == kJoin || !(ways[edges[e].way].flags & osm::Bridge)) continue;
        const Pt p = P(edges[e].way, (edges[e].from + edges[e].to) / 2);
        bool stands = false;
        for (auto& r : rivers) for (auto& b : r.stood) stands |= std::hypot(b[0] - p.x / 10.0, b[1] - p.y / 10.0) < b[2];
        if (stands) continue;
        off[e] = ferry[e] = 1, edges[e].len += 1e6f, fallen.push_back(e), ++rest;
    }
    say("%zu more stretches of those bridges removed", rest);
    for (auto& r : rivers) {
        say("a great river: %zu road crossings later than 1939 removed", r.gone.size());
        // Every bridge of the list with the crossings taken for it: more than one is worth a look, none is a gap.
        for (size_t b = 0; b < r.stood.size(); ++b) {
            printf("    %-28s %zu", r.called[b].c_str(), r.found[b].size());
            for (auto& v : r.found[b]) printf("  %.4f %.4f", v.x, v.y);
            puts(r.found[b].empty() ? "  no road found on a river of that name" : "");
        }
        if (getenv("WW2_LOOK")) for (auto& v : r.gone) printf("    gone: %.4f %.4f\n", v.x, v.y);
    }
}

// Loose ends left by all that: pieces joined to nothing.
void sweep() {
    Sets s(vertices);
    for (size_t e = 0; e < edges.size(); ++e) if (!off[e]) s.join(edges[e].a, edges[e].b);
    std::vector<float> len(vertices, 0);
    for (size_t e = 0; e < edges.size(); ++e) if (!off[e]) len[s.find(edges[e].a)] += edges[e].len;
    double gone = 0;
    for (size_t e = 0; e < edges.size(); ++e) if (!off[e] && len[s.find(edges[e].a)] < 1500) off[e] = 1, gone += edges[e].len;
    say("%.0f km of loose bits removed", gone / 1000);
}

// ---- Writing.
using map::Line;
// All lines, packed: there are some 60 million.
class Lines {
    struct Head { uint64_t xy, z; uint32_t n; float width, start; uint8_t kind, cls, surface, flags, town, high; };
    std::vector<Head> heads;
    std::vector<int32_t> xy;                                            // decimetres
    std::vector<float> z;
public:
    size_t size() const { return heads.size(); }
    size_t points(size_t i) const { return heads[i].n; }
    uint8_t kind(size_t i) const { return heads[i].kind; }
    uint8_t cls(size_t i) const { return heads[i].cls; }
    float width(size_t i) const { return heads[i].width; }
    void widen(size_t i, float w) { heads[i].width = w; }
    double x(size_t i, size_t k) const { return xy[heads[i].xy + 2 * k] / 10.0; }
    double y(size_t i, size_t k) const { return xy[heads[i].xy + 2 * k + 1] / 10.0; }
    void add(const Line& l) {
        heads.push_back({xy.size(), z.size(), uint32_t(l.size()), l.width, l.start, l.kind, l.cls, l.surface, l.flags, l.town, !l.z.empty()});
        for (double v : l.xy) xy.push_back(int32_t(std::lround(v * 10)));
        z.insert(z.end(), l.z.begin(), l.z.end());
    }
    Line operator[](size_t i) const {
        const Head& h = heads[i];
        Line l;
        l.kind = h.kind, l.cls = h.cls, l.surface = h.surface, l.flags = h.flags, l.town = h.town, l.width = h.width, l.start = h.start, l.id = uint32_t(i);
        l.xy.resize(size_t(h.n) * 2);
        for (size_t k = 0; k < l.xy.size(); ++k) l.xy[k] = xy[h.xy + k] / 10.0;
        if (h.high) l.z.assign(z.begin() + ptrdiff_t(h.z), z.begin() + ptrdiff_t(h.z + h.n));
        return l;
    }
};
Lines lines;
std::vector<Vec> railBridges, railTunnels;                      // middles of rail bridges and tunnels, for crossings

void thin(Line& l, double tol) {
    size_t n = l.size();
    if (n < 3) return;
    std::vector<uint8_t> keep(n, 0);
    keep[0] = keep[n - 1] = 1;
    std::vector<std::pair<size_t, size_t>> stack{{0, n - 1}};
    while (!stack.empty()) {
        auto [a, b] = stack.back();
        stack.pop_back();
        double ax = l.xy[2 * a], ay = l.xy[2 * a + 1], dx = l.xy[2 * b] - ax, dy = l.xy[2 * b + 1] - ay, m = dx * dx + dy * dy, worst = tol;
        size_t at = 0;
        for (size_t i = a + 1; i < b; ++i) {
            double px = l.xy[2 * i] - ax, py = l.xy[2 * i + 1] - ay, k = m > 0 ? std::clamp((px * dx + py * dy) / m, 0.0, 1.0) : 0, e = std::hypot(px - k * dx, py - k * dy);
            if (!l.z.empty()) e = std::max(e, std::fabs(l.z[i] - (l.z[a] + (l.z[b] - l.z[a]) * k)) * 4);
            if (e > worst) worst = e, at = i;
        }
        if (at) keep[at] = 1, stack.push_back({a, at}), stack.push_back({at, b});
    }
    size_t o = 0;
    for (size_t i = 0; i < n; ++i) if (keep[i]) { l.xy[2 * o] = l.xy[2 * i], l.xy[2 * o + 1] = l.xy[2 * i + 1]; if (!l.z.empty()) l.z[o] = l.z[i]; ++o; }
    l.xy.resize(2 * o);
    if (!l.z.empty()) l.z.resize(o);
}

// 1939 surfaces by country and class. Our estimate from the general state of roads then: tar and concrete in the west,
// rolled stone on main roads and bare earth on the rest in the east.
enum Region : uint8_t { West, Middle, South, East, North, Far };        // Far: China and the lands round it, where hardly a road was more than beaten earth
std::array<uint8_t, 256> region{};
map::Surface surfaceOf(uint8_t r, map::RoadClass c, uint32_t flags, bool town) {
    using enum map::Surface;
    using map::RoadClass;
    if (c == RoadClass::Highway) return Concrete;
    if (flags & osm::Stone) return Setts;
    if (town && c != RoadClass::Track) return Setts;
    if (c == RoadClass::Track) return Dirt;
    if (r == West) return c <= RoadClass::Secondary ? Asphalt : Macadam;
    if (r == Far) return Dirt;
    if (c == RoadClass::Main) return Macadam;
    if (c == RoadClass::Secondary) return r == East ? Dirt : Macadam;
    return r == North || r == South ? Macadam : Dirt;
}

// What kind of place a point lay in: see Line::town.
uint8_t townAt(double x, double y) {
    int best = 0;
    spotGrid->near(x, y, [&](const Spot& s) {
        const double d = std::hypot(x - s.x, y - s.y) / s.r, p = s.people;
        int t = p >= 100000 ? (d < 0.45 ? 5 : d < 1 ? 4 : d < 1.3 ? 3 : 0) : p >= 20000 ? (d < 0.35 ? 4 : d < 1 ? 3 : 0) : p >= 5000 ? (d < 0.5 ? 3 : d < 1.1 ? 2 : 0)
              : p >= 1200 ? (d < 0.4 ? 2 : d < 1.2 ? 1 : 0) : d < 1.6 ? 1 : 0;
        best = std::max(best, t);
    });
    return uint8_t(best);
}

// Motorways and express roads that came later have left their mark in the land cover. Their course is kept, to wipe it out.
void laterRoads() {
    size_t n0 = lines.size();
    auto add = [&](uint32_t w, uint32_t from, uint32_t to, float width) {
        Line l;
        l.kind = map::Erased, l.width = width;
        for (uint32_t i = from; i <= to; ++i) { Pt p = P(w, i); l.xy.push_back(p.x / 10.0), l.xy.push_back(p.y / 10.0); }
        thin(l, 4);
        if (l.size() > 1) lines.add(l);
    };
    for (uint32_t w = 0; w < ways.size(); ++w) if (ways[w].kind == osm::Way && ways[w].cls == osm::Motorway && ways[w].n > 1) add(w, 0, ways[w].n - 1, ways[w].flags & osm::Link ? 12 : 18);
    for (size_t e = 0; e < edges.size(); ++e) if (off[e] && edges[e].way != kJoin && ways[edges[e].way].cls <= osm::Secondary) add(edges[e].way, edges[e].from, edges[e].to, ways[edges[e].way].hint & (Dual | ByName) ? 24 : 10);
    say("%zu lines of later roads to wipe out", lines.size() - n0);
}

std::vector<Line> railGaps;                                    // see railMend
// The height of each railway's bed: the ground along it, smoothed as builders do with banks and cuttings.
void railBeds() {
    // Join the pieces first, or every joint would show a step.
    auto pieces = rails();
    pieces.insert(pieces.end(), railGaps.begin(), railGaps.end());
    std::unordered_map<uint64_t, std::vector<uint32_t>> ends;
    auto key = [](double x, double y) { return uint64_t(uint32_t(int32_t(std::lround(x * 2)))) << 32 | uint32_t(int32_t(std::lround(y * 2))); };
    for (uint32_t i = 0; i < pieces.size(); ++i) ends[key(pieces[i].xy[0], pieces[i].xy[1])].push_back(i), ends[key(pieces[i].xy[pieces[i].xy.size() - 2], pieces[i].xy.back())].push_back(i);
    std::vector<uint8_t> used(pieces.size(), 0);
    std::vector<Line> whole;
    for (uint32_t i = 0; i < pieces.size(); ++i) {
        if (used[i]) continue;
        Line l = pieces[i];
        used[i] = 1;
        for (int side = 0; side < 2; ++side) {                  // on from the end, then turned round and on from the other
            for (;;) {
                auto& at = ends[key(l.xy[l.xy.size() - 2], l.xy.back())];
                if (at.size() != 2) break;                      // a junction or an end
                uint32_t j = used[at[0]] ? at[1] : at[0];
                if (used[j] || pieces[j].flags != l.flags) break;
                used[j] = 1;
                auto& q = pieces[j].xy;
                bool fwd = key(q[0], q[1]) == key(l.xy[l.xy.size() - 2], l.xy.back());
                for (size_t k = 1; k < q.size() / 2; ++k) { size_t m = fwd ? k : q.size() / 2 - 1 - k; l.xy.push_back(q[2 * m]), l.xy.push_back(q[2 * m + 1]); }
            }
            std::vector<double> r;
            for (size_t k = l.size(); k--;) r.push_back(l.xy[2 * k]), r.push_back(l.xy[2 * k + 1]);
            l.xy.swap(r);
        }
        whole.push_back(std::move(l));
    }
    std::vector<double> bank(whole.size(), 0);
    parallel(whole.size(), 16, [&](size_t w, int) {
        Line& l = whole[w];
        std::vector<double> xy;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            double dx = l.xy[2 * i + 2] - l.xy[2 * i], dy = l.xy[2 * i + 3] - l.xy[2 * i + 1];
            int n = std::max(1, int(std::hypot(dx, dy) / 32));
            for (int k = 0; k < n; ++k) xy.push_back(l.xy[2 * i] + dx * k / n), xy.push_back(l.xy[2 * i + 1] + dy * k / n);
        }
        xy.push_back(l.xy[l.xy.size() - 2]), xy.push_back(l.xy.back());
        const size_t n = xy.size() / 2;
        std::vector<double> g(n), z(n), s(n);
        std::vector<uint8_t> water(n);
        for (size_t i = 0; i < n; ++i) g[i] = height(xy[2 * i], xy[2 * i + 1]), water[i] = cover(xy[2 * i], xy[2 * i + 1]) == map::Water;
        // Over a river the line keeps to the height of the banks: the lower of the two, or what lies between.
        for (size_t i = 0; i < n; ++i) if (water[i]) {
            size_t e = i;
            while (e < n && water[e]) ++e;
            if (i > 1 && e + 2 < n && e - i < 80) {              // up to 2.5 km; more is the sea or a lake
                double a = g[i - 1], b = g[e];
                for (size_t k = 1; k <= 3; ++k) a = std::max(a, i >= k ? g[i - k] : a), b = std::max(b, e + k - 1 < n ? g[e + k - 1] : b);
                a = std::min(a, b + 6), b = std::min(b, a + 6);
                for (size_t k = i; k < e; ++k) g[k] = std::max(g[k], a + (b - a) * double(k - i + 1) / double(e - i + 1));
            }
            i = e;
        }
        auto level = [&](size_t i) {                            // at the ends: the mean of the ground around, the same for every line that meets here
            double m = 0;
            for (int k = 0; k < 8; ++k) m += height(xy[2 * i] + 70 * std::cos(k * 0.785398), xy[2 * i + 1] + 70 * std::sin(k * 0.785398));
            return (m + 2 * g[i]) / 10;
        };
        z = g, z[0] = level(0), z[n - 1] = level(n - 1);
        for (int turn = 0; turn < 60; ++turn) { s = z; for (size_t i = 1; i + 1 < n; ++i) z[i] = (s[i - 1] + 2 * s[i] + s[i + 1]) / 4; }
        const double most = 0.025 * 32;                         // main lines climb 1 in 40 at the very most
        for (size_t i = 1; i < n; ++i) z[i] = std::clamp(z[i], z[i - 1] - most, z[i - 1] + most);
        for (size_t i = n - 1; i--;) z[i] = std::clamp(z[i], z[i + 1] - most, z[i + 1] + most);
        l.xy = xy, l.z.resize(n);
        for (size_t i = 0; i < n; ++i) l.z[i] = float(std::clamp(z[i] + 0.7, g[i] - 14, g[i] + 14)), bank[w] = std::max(bank[w], std::fabs(z[i] - g[i]));     // deeper than that it is a tunnel or a viaduct
        thin(l, 3);
        l.kind = map::Rail, l.width = l.flags & map::kNarrow ? 1.0f : 1.4f;
    });
    for (auto& l : whole) lines.add(l);
    say("%zu railway lines given a bed", whole.size());
}

void roads(const char* motorways) {
    using map::RoadClass;
    auto ownerAt = [&](double x, double y) {
        int i = std::clamp(int((x - map::kX0) / 1000), 0, int(world.ownerSide) - 1), j = std::clamp(int((y - map::kY0) / 1000), 0, int(world.ownerSide) - 1);
        return world.owner[size_t(j) * world.ownerSide + size_t(i)];
    };
    size_t n0 = lines.size();
    double km[int(RoadClass::Count)] = {};
    static const RoadClass to[] = {RoadClass::Highway, RoadClass::Main, RoadClass::Main, RoadClass::Secondary, RoadClass::Secondary, RoadClass::Minor, RoadClass::Street, RoadClass::Track};
    // In parallel, by runs of edges that start with a new way.
    std::vector<size_t> cuts{0};
    for (size_t e = 1; e < edges.size(); ++e) if (e - cuts.back() >= 20000 && edges[e].way != edges[e - 1].way) cuts.push_back(e);
    cuts.push_back(edges.size());
    std::mutex sum;
    // A hundred runs at a time: unpacked, all the roads together would need 20 GB.
    for (size_t first = 0; first + 1 < cuts.size(); first += 100) {
    std::vector<std::vector<Line>> made(std::min<size_t>(100, cuts.size() - 1 - first));
    parallel(made.size(), 1, [&](size_t slot, int) {
    const size_t part = first + slot;
    double here[int(RoadClass::Count)] = {};
    for (size_t e = cuts[part]; e < cuts[part + 1];) {
        if (off[e] || edges[e].way == kJoin) { ++e; continue; }
        const W& w = ways[edges[e].way];
        size_t f = e + 1;
        while (f < cuts[part + 1] && edges[f].way == edges[e].way && !off[f] && cls[f] == cls[e] && quiet[f] == quiet[e] && (great.empty() || (great[f] == great[e] && opens[f] == opens[e]))) ++f;
        Line l;
        l.kind = map::Road;
        for (uint32_t i = edges[e].from; i <= edges[f - 1].to; ++i) { Pt p = P(edges[e].way, i); double x = p.x / 10.0, y = p.y / 10.0; if (!l.size() || l.xy[l.xy.size() - 2] != x || l.xy.back() != y) l.xy.push_back(x), l.xy.push_back(y); }
        double len = 0;
        for (size_t k = e; k < f; ++k) len += edges[k].len;
        size_t mid = l.size() / 2;
        uint8_t c0 = cls[e], still = quiet[e];
        const uint8_t big = great.empty() ? uint8_t(0) : great[e], from = big ? opens[e] : uint8_t(0);
        e = f;
        if (l.size() < 2) continue;
        double mx = l.xy[2 * mid], my = l.xy[2 * mid + 1], in = inPlace(mx, my);
        l.town = townAt(mx, my);
        const bool city = l.town >= 3;
        RoadClass c = to[c0];
        uint8_t reg = region[ownerAt(mx, my)];
        if (still && reg != West) c = RoadClass::Minor;         // outside the west few such roads were built up by 1939
        l.cls = uint8_t(c), l.surface = uint8_t(surfaceOf(reg, c, w.flags, city));
        if (big && !city) l.surface = uint8_t(big == 3 ? (reg == South ? map::Surface::Macadam : map::Surface::Asphalt) : big == 2 ? map::Surface::Macadam : map::Surface::Dirt);
        static const float widths[] = {24, 6, 5, 3.8f, 4.5f, 2.6f};          // carriageway, metres: usual sizes, ours
        l.width = widths[int(c)] + (c == RoadClass::Main && reg != West ? -0.5f : 0) + (city && c <= RoadClass::Street && c != RoadClass::Highway ? 2.0f : 0);
        if (w.flags & osm::Bridge) l.flags |= map::kBridge;
        if (w.flags & (osm::Tunnel | osm::LayerDown)) l.flags |= map::kTunnel;
        if (in < 1) l.flags |= map::kFrontage;
        // Avenues: planted along most main roads of the plains from France to Poland; tagged ones everywhere. Ours.
        uint32_t h = (w.name ? w.name : w.refName ? w.refName : uint32_t(mx) / 7919u) * 2654435761u >> 16 & 255;
        uint32_t odds = c == RoadClass::Main ? 170 : c == RoadClass::Secondary ? 90 : c == RoadClass::Minor ? 25 : 0;
        if (reg == East || reg == North) odds /= 4;
        if (reg == South) odds /= 2;
        if (in >= 1 && (h < odds || w.flags & osm::TreeLined)) l.flags |= map::kAvenue;
        l.town = uint8_t(l.town | from << 3);                   // World::chunk() takes it apart
        thin(l, c == RoadClass::Track ? 3 : 1.5);
        here[int(c)] += len / 1000;
        made[slot].push_back(std::move(l));
    }
    std::lock_guard lock(sum);
    for (int i = 0; i < int(RoadClass::Count); ++i) km[i] += here[i];
    });
    for (auto& m : made) for (auto& l : m) lines.add(l);
    }
    // The motorways of 1939, already merged into one line each (tools/map/motorways.py).
    std::ifstream f(motorways);
    for (std::string s; std::getline(f, s);) {
        std::istringstream in(s);
        Line l;
        l.kind = map::Road, l.cls = uint8_t(RoadClass::Highway), l.surface = uint8_t(map::Surface::Concrete), l.width = 24;
        if (in.peek() == '=') { int q = 0; in.get(), in >> q; l.town = uint8_t(std::clamp(q, 0, 255)); }        // the quarter it was opened in: World::chunk() makes Line::opened of it
        double lon, lat, x, y, px = 0, py = 0;
        while (in >> lon >> lat) { project(lon, lat, x, y); if (l.size()) km[0] += std::hypot(x - px, y - py) / 1000; l.xy.push_back(x), l.xy.push_back(y), px = x, py = y; }
        if (l.size() > 1) thin(l, 2), lines.add(l);
    }
    const char* names[] = {"motorway", "main", "secondary", "minor", "street", "track"};
    say("%zu road lines", lines.size() - n0);
    for (int i = 0; i < int(RoadClass::Count); ++i) printf("    %-10s %8.0f km\n", names[i], km[i]);
}

// The dated railways have gaps: a bridge nobody drew, a station left out. Where a line stops and today's rails, or the bed of old ones, lead on
// from there to another dated line within three kilometres, that stretch is added. It goes to a file of its own, rail-gaps.lin (ODbL).
void railMend(const std::string& out) {
    graph(osm::Rail);
    const auto laid = rails();
    struct Seg { double x0, y0, x1, y1; uint32_t line; };
    std::unordered_map<uint64_t, std::vector<Seg>> cells;
    auto key = [](double x, double y) { return uint64_t(uint32_t(int(std::floor(x / 250)))) << 32 | uint32_t(int(std::floor(y / 250))); };
    std::unordered_map<uint64_t, std::vector<std::pair<uint32_t, bool>>> ends;        // to half a metre: line, whether it is its last point
    auto joint = [](double x, double y) { return uint64_t(uint32_t(int32_t(std::lround(x * 2)))) << 32 | uint32_t(int32_t(std::lround(y * 2))); };
    for (uint32_t i = 0; i < laid.size(); ++i) {
        auto& q = laid[i].xy;
        for (size_t k = 0; k + 3 < q.size(); k += 2) {
            const int n = int(std::hypot(q[k + 2] - q[k], q[k + 3] - q[k + 1]) / 100) + 1;
            uint64_t last = 0;
            for (int m = 0; m <= n; ++m) if (uint64_t c = key(q[k] + (q[k + 2] - q[k]) * m / n, q[k + 1] + (q[k + 3] - q[k + 1]) * m / n); c != last) cells[c].push_back({q[k], q[k + 1], q[k + 2], q[k + 3], i}), last = c;
        }
        ends[joint(q[0], q[1])].push_back({i, false}), ends[joint(q[q.size() - 2], q.back())].push_back({i, true});
    }
    // Distance from a point to the dated railways, up to 250 m; `but` leaves out the line we come from, near its end.
    auto away = [&](double x, double y, double bx, double by, Vec* at) {
        double best = 250;
        for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) if (auto it = cells.find(key(x + i * 250, y + j * 250)); it != cells.end()) for (auto& s : it->second) {
            const double dx = s.x1 - s.x0, dy = s.y1 - s.y0, m = dx * dx + dy * dy, k = m > 0 ? std::clamp(((x - s.x0) * dx + (y - s.y0) * dy) / m, 0.0, 1.0) : 0, u = s.x0 + k * dx, v = s.y0 + k * dy, d = std::hypot(x - u, y - v);
            if (d < best && std::hypot(u - bx, v - by) > 160) { best = d; if (at) *at = {u, v}; }
        }
        return best;
    };
    Grid g(200, [](const W& w) { return w.kind == osm::Rail && w.state == Kept; });
    Search s;
    std::unordered_map<uint64_t, bool> done;
    size_t loose = 0;
    double km = 0;
    for (auto& [_, list] : ends) {
        if (list.size() != 1) continue;
        auto& q = laid[list[0].first].xy;
        const size_t n = q.size(), e = list[0].second ? n - 2 : 0, b = list[0].second ? n - 4 : 2;
        const double x = q[e], y = q[e + 1], hx = x - q[b], hy = y - q[b + 1], h = std::hypot(hx, hy) + 1e-9;
        if (away(x, y, x, y, nullptr) < 25) continue;           // it does meet another line, only not in the same point
        ++loose;
        // Today's rails at that end: go along them, onwards only.
        uint32_t from = ~0u;
        double near = 400;
        g.near(x * 10, y * 10, 400, [&](uint32_t w, uint32_t i) {
            for (uint32_t k : {i, i + 1}) if (uint32_t v = vert[refs[ways[w].ref + k]]) if (double d = std::hypot(P(w, k).x - x * 10, P(w, k).y - y * 10); d < near) near = d, from = v - 1;
        });
        if (from == ~0u) {                                      // no junction near: the nearest end of the stretch it lies on, forwards
            double best = 400;
            g.near(x * 10, y * 10, 400, [&](uint32_t w, uint32_t i) {
                double u, v, d = nearest(x * 10, y * 10, P(w, i), P(w, i + 1), u, v);
                if (d >= best) return;
                for (uint32_t k = 0; k < ways[w].n; ++k) if (uint32_t c = vert[refs[ways[w].ref + k]]) if ((P(w, k).x - x * 10) * hx + (P(w, k).y - y * 10) * hy > 0 && std::hypot(P(w, k).x - x * 10, P(w, k).y - y * 10) < 15000) { best = d, from = c - 1; break; }
            });
        }
        if (from == ~0u) continue;
        s.clear(), s.add(from, 0, ~0u);
        uint32_t goal = ~0u;
        s.run([&](uint32_t d) {
                  const W& w = ways[edges[d].way];
                  return w.flags & osm::Narrow ? -1.0f : edges[d].len * (w.flags & osm::Gone ? 1.3f : 1.0f);
              },
              [&](uint32_t v, float c) {
                  if (c > 3000) return 2;
                  const Pt p = pos[nodeOf[v]];
                  const double px = p.x / 10.0, py = p.y / 10.0, d = std::hypot(px - x, py - y);
                  if (d > 120 && ((px - x) * hx + (py - y) * hy) / (d * h) < 0.55) return 1;             // not back or off to the side
                  if (c > 150 && away(px, py, x, y, nullptr) < 45) { goal = v; return 2; }
                  return 0;
              });
        if (goal == ~0u) continue;
        Line l;
        l.kind = map::Rail, l.width = 1.4f;
        std::vector<uint32_t> path;
        for (uint32_t v = goal; v != from && s.from(v) != ~0u;) { const uint32_t d = s.from(v); path.push_back(d), v = edges[d].a == v ? edges[d].b : edges[d].a; }
        l.xy = {x, y};
        uint32_t v = from;
        for (size_t k = path.size(); k--;) {
            const Edge& d = edges[path[k]];
            const bool fwd = d.a == v;
            for (uint32_t m = 0; m <= d.to - d.from; ++m) { const Pt p = P(d.way, fwd ? d.from + m : d.to - m); if (std::hypot(p.x / 10.0 - l.xy[l.xy.size() - 2], p.y / 10.0 - l.xy.back()) > 3) l.xy.push_back(p.x / 10.0), l.xy.push_back(p.y / 10.0); }
            v = fwd ? d.b : d.a;
        }
        Vec end{};
        away(l.xy[l.xy.size() - 2], l.xy.back(), x, y, &end), l.xy.push_back(end.x), l.xy.push_back(end.y);
        // Most of the way must be where no dated line runs already, or it only doubles one.
        size_t fresh = 0;
        for (size_t k = 0; k < l.size(); ++k) fresh += away(l.xy[2 * k], l.xy[2 * k + 1], x, y, nullptr) > 30;
        if (l.size() < 3 || fresh * 2 < l.size()) continue;
        double len = 0;
        for (size_t k = 1; k < l.size(); ++k) len += std::hypot(l.xy[2 * k] - l.xy[2 * k - 2], l.xy[2 * k + 1] - l.xy[2 * k - 1]);
        // The same gap is found from both its ends.
        const uint64_t mid = key(l.xy[l.size() / 2 * 2], l.xy[l.size() / 2 * 2 + 1]);
        bool twice = false;
        for (auto& o : railGaps) twice |= std::hypot(o.xy[0] - end.x, o.xy[1] - end.y) < 60 && std::hypot(o.xy[o.xy.size() - 2] - x, o.xy.back() - y) < 60;
        if (twice || !done.try_emplace(mid, true).second) continue;
        thin(l, 3), km += len / 1000, railGaps.push_back(std::move(l));
    }
    FILE* f = fopen((out + ".part").c_str(), "wb");
    const auto count = uint32_t(railGaps.size());
    fwrite("WW2LIN1", 1, 8, f), fwrite(&count, 4, 1, f);
    for (auto& l : railGaps) {
        const uint8_t kind[2] = {map::Rail, 0};
        const auto n = uint32_t(l.size());
        fwrite(kind, 1, 2, f), fwrite(&n, 4, 1, f);
        for (double v : l.xy) { const auto d = int32_t(std::lround(v * 10)); fwrite(&d, 4, 1, f); }
    }
    if (fclose(f) || rename((out + ".part").c_str(), out.c_str())) { perror(out.c_str()); exit(1); }
    say("%zu loose ends of railway; %zu gaps filled, %.0f km", loose, railGaps.size(), km);
}

void rivers(const char* drainedSquares) {
    graph(osm::Water);
    // Where reservoirs were drained the land cover shows no river any more. See below.
    std::vector<uint32_t> drained;
    if (std::ifstream f(drainedSquares, std::ios::binary | std::ios::ate); f) drained.resize(size_t(f.tellg()) / 4), f.seekg(0), f.read(reinterpret_cast<char*>(drained.data()), std::streamsize(drained.size() * 4));
    if (drained.empty()) { printf("no drained squares in %s\n", drainedSquares); exit(1); }
    auto dry = [&](double x, double y) { return std::binary_search(drained.begin(), drained.end(), uint32_t((y - map::kY0) / 250) * 32768 + uint32_t((x - map::kX0) / 250)); };
    struct Reach { uint32_t name; float x, y, width, len; uint32_t line; };                 // a stretch of a named river
    std::vector<Reach> known, hidden;
    // Kilometres of stream above each stretch, following the direction the lines are drawn in (downstream). Rivers are drawn in rings here and
    // there, an arm the wrong way round; all that can be reached in a ring counts as one place, or nothing below it would ever be counted.
    std::vector<uint32_t> ring(vertices, ~0u), seen(vertices, 0), low(vertices, 0), next(vertices), stack;
    uint32_t rings = 0, count = 0;
    std::vector<uint32_t> path;
    for (uint32_t v0 = 0; v0 < vertices; ++v0) {
        if (seen[v0]) continue;
        auto enter = [&](uint32_t v) { seen[v] = low[v] = ++count, next[v] = first[v], stack.push_back(v), path.push_back(v); };
        enter(v0);
        while (!path.empty()) {
            const uint32_t v = path.back();
            if (next[v] < first[v + 1]) {
                const Edge& e = edges[adj[next[v]++]];
                if (e.a != v) continue;
                if (!seen[e.b]) enter(e.b); else if (ring[e.b] == ~0u) low[v] = std::min(low[v], seen[e.b]);
                continue;
            }
            path.pop_back();
            if (!path.empty()) low[path.back()] = std::min(low[path.back()], low[v]);
            if (low[v] == seen[v]) { uint32_t u; do u = stack.back(), stack.pop_back(), ring[u] = rings; while (u != v); ++rings; }
        }
    }
    let(seen, low, next, stack, path);
    std::vector<double> flow(rings, 0);
    std::vector<uint32_t> out(rings, 0), order(edges.size());
    for (auto& e : edges) if (ring[e.a] != ring[e.b]) ++out[ring[e.a]]; else flow[ring[e.a]] += e.len / 1000;
    std::vector<float> above(edges.size(), 0);
    // Rings were numbered from the sea upwards.
    std::iota(order.begin(), order.end(), 0u);
    std::sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return ring[edges[a].a] > ring[edges[b].a]; });
    for (uint32_t i : order) {
        const Edge& e = edges[i];
        const uint32_t from = ring[e.a], to = ring[e.b];
        if (from == to) { above[i] = float(flow[from]); continue; }
        const double f = flow[from] / out[from] + e.len / 1000;
        above[i] = float(f), flow[to] += f;
    }
    let(ring);
    size_t n0 = lines.size();
    double wide = 0, km = 0;
    std::atomic<size_t> atSea = 0;
    // Neighbours one after the other, so the land cover is read once and not a hundred times.
    std::iota(order.begin(), order.end(), 0u);
    auto square = [&](uint32_t e) { Pt p = P(edges[e].way, edges[e].from); return uint64_t(uint32_t((p.y + 40960000) / 80000)) << 32 | uint32_t((p.x + 40960000) / 80000); };
    std::vector<uint64_t> where(edges.size());
    parallel(edges.size(), 65536, [&](size_t i, int) { where[i] = square(uint32_t(i)); });
    std::sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return where[a] != where[b] ? where[a] < where[b] : a < b; });
    let(where);
    const size_t batch = 1 << 20;
    for (size_t b = 0; b < edges.size(); b += batch) {
    std::vector<Line> got(std::min(batch, edges.size() - b));
    std::vector<uint8_t> how(got.size(), 0);                    // 1: measured across the water; 2: under a drained reservoir
    parallel(got.size(), 512, [&](size_t j, int) {
        const size_t i = order[b + j];
        const Edge& e = edges[i];
        const W& w = ways[e.way];
        Line l;
        l.kind = map::River, l.cls = w.cls;
        for (uint32_t k = e.from; k <= e.to; ++k) { Pt p = P(e.way, k); l.xy.push_back(p.x / 10.0), l.xy.push_back(p.y / 10.0); }
        double guess = 0.75 * std::sqrt(std::max(0.1, double(above[i])));   // fits the Vistula (350 m at Warsaw) and brooks of 1-2 m alike
        if (w.cls == osm::Stream) guess = std::min(guess, 6.0);
        if (w.cls == osm::River) guess = std::max(guess, 4.0);
        if (w.cls == osm::Canal) guess = std::min(std::max(guess, 6.0), 18.0);
        double width = w.width ? w.width / 10.0 : guess;
        size_t under = 0;
        for (size_t k = 0; k < l.size(); ++k) under += dry(l.xy[2 * k], l.xy[2 * k + 1]);
        if (guess > 10 || w.cls == osm::River) {
            // Where the land cover sees the water, measure across it.
            std::vector<double> seen;
            for (size_t k = 0; k + 1 < l.size(); k += std::max<size_t>(1, l.size() / 12)) {
                double x = (l.xy[2 * k] + l.xy[2 * k + 2]) / 2, y = (l.xy[2 * k + 1] + l.xy[2 * k + 3]) / 2, dx = l.xy[2 * k + 2] - l.xy[2 * k], dy = l.xy[2 * k + 3] - l.xy[2 * k + 1], m = std::hypot(dx, dy) + 1e-9;
                if (cover(x, y) != map::Water) { seen.push_back(0); continue; }
                double s[2];
                for (int side : {0, 1}) { double q = 8; for (; q < 800 && cover(x - dy / m * q * (side ? 1 : -1), y + dx / m * q * (side ? 1 : -1)) == map::Water; q += 8); s[side] = q; }
                seen.push_back(2 * std::min(s[0], s[1]));        // the line may run off centre: what surely is water
            }
            if (!seen.empty()) { std::nth_element(seen.begin(), seen.begin() + ptrdiff_t(seen.size() / 2), seen.end()); double m = seen[seen.size() / 2]; if (m > 16) width = std::clamp(m, 14.0, 1200.0), how[j] = 1; else if (!under || guess < 70) width = std::min(width, 22.0); }     
        }
        if (under * 2 >= l.size()) how[j] = 2;
        else if (under) how[j] = 0;                             // half in, half out: no measure for others
        l.width = float(std::max(1.0, width));
        if (w.flags & osm::Intermittent) l.flags |= map::kSeasonal;
        if (w.cls == osm::Canal) l.flags |= map::kCanal;
        // Mappers draw rivers on into the sea. There a line goes: where it is water for 600 m to both sides and lies as low as the sea.
        if (how[j] == 1 && width > 500) {
            auto sea = [&](size_t k) {
                const size_t a = std::min(k, l.size() - 2);
                const double dx = l.xy[2 * a + 2] - l.xy[2 * a], dy = l.xy[2 * a + 3] - l.xy[2 * a + 1], m = std::hypot(dx, dy) + 1e-9, x = l.xy[2 * k], y = l.xy[2 * k + 1];
                if (height(x, y) > 0.6f) return false;
                for (int side : {-1, 1}) for (int q = 100; q <= 600; q += 100) if (cover(x - dy / m * q * side, y + dx / m * q * side) != map::Water) return false;
                return true;
            };
            size_t from = 0, to = l.size();
            while (from < to && sea(from)) ++from;
            while (to > from && sea(to - 1)) --to;
            if (from) --from;                                   // a point beyond, or the river would end before it
            if (to < l.size()) ++to;
            if (from || to < l.size()) {
                if (to - from < 2 || (from + 1 >= to - 1 && sea(from) && sea(to - 1))) to = from + 1, l.width = 0.5f, how[j] = 0;            // a line of one point is not written
                l.xy = std::vector<double>(l.xy.begin() + ptrdiff_t(2 * from), l.xy.begin() + ptrdiff_t(2 * to)), ++atSea;
            }
        }
        if (l.size() > 1) thin(l, l.width < 8 ? 2 : 4);
        got[j] = std::move(l);
    });
    for (size_t j = 0; j < got.size(); ++j) km += edges[order[b + j]].len / 1000, wide += got[j].width >= 20 ? edges[order[b + j]].len / 1000 : 0, lines.add(got[j]);
    for (size_t j = 0; j < got.size(); ++j) if (const uint32_t e = order[b + j]; how[j] && ways[edges[e].way].cls == osm::River && ways[edges[e].way].name) {
        const Line& l = got[j];
        const size_t mid = l.size() / 2;
        (how[j] == 1 ? known : hidden).push_back({ways[edges[e].way].name, float(l.xy[2 * mid]), float(l.xy[2 * mid + 1]), l.width, edges[e].len, uint32_t(lines.size() - got.size() + j)});
    }
    }
    // A river under a reservoir is as wide as the river of the same name is elsewhere: the middle width of the nearest 40 km of it that can be seen.
    std::sort(known.begin(), known.end(), [](auto& a, auto& b) { return a.name < b.name; });
    double back = 0;
    parallel(hidden.size(), 16, [&](size_t i, int) {
        Reach& h = hidden[i];
        auto [k0, k1] = std::equal_range(known.begin(), known.end(), h, [](auto& a, auto& b) { return a.name < b.name; });
        std::vector<std::pair<float, const Reach*>> near;
        for (auto k = k0; k != k1; ++k) if (const float d = std::hypot(k->x - h.x, k->y - h.y); d < 400000) near.push_back({d, &*k});
        std::sort(near.begin(), near.end());
        double sum = 0;
        size_t n = 0;
        while (n < near.size() && sum < 40000) sum += near[n++].second->len;
        h.width = 0;
        if (sum < 5000) return;                                 // too little to go by
        near.resize(n);
        std::sort(near.begin(), near.end(), [](auto& a, auto& b) { return a.second->width < b.second->width; });
        double half = 0;
        for (auto& [_, k] : near) if ((half += k->len) >= sum / 2) { h.width = k->width; break; }
    });
    for (auto& h : hidden) if (h.width > 0) lines.widen(h.line, h.width), back += h.len / 1000;
    say("%.0f km of rivers under drained reservoirs as wide as elsewhere, of %zu stretches", back, hidden.size());
    say("%zu river lines, %.0f km, %.0f km of it 20 m or wider; %zu ended where the sea begins", lines.size() - n0, km, wide, atSea.load());
}

// The part of a line inside a square, as pieces.
void cut(const Line& l, double x0, double y0, double side, const std::function<void(Line&&)>& put) {
    Line o;
    auto flush = [&] { if (o.size() > 1) put(std::move(o)); o = Line{}; };
    double run = l.start;
    for (size_t i = 0; i + 1 < l.size(); ++i) {
        double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], bx = l.xy[2 * i + 2], by = l.xy[2 * i + 3], dx = bx - ax, dy = by - ay, a = 0, b = 1, len = std::hypot(dx, dy);
        auto clip = [&](double p, double d, double lo, double hi) {
            if (std::fabs(d) < 1e-9) { if (p < lo || p >= hi) a = 2; return; }
            double u = (lo - p) / d, v = (hi - p) / d;
            a = std::max(a, std::min(u, v)), b = std::min(b, std::max(u, v));
        };
        clip(ax, dx, x0, x0 + side), clip(ay, dy, y0, y0 + side);
        if (a < b) {
            auto add = [&](double k) { o.xy.push_back(ax + dx * k), o.xy.push_back(ay + dy * k); if (!l.z.empty()) o.z.push_back(float(l.z[i] + (l.z[i + 1] - l.z[i]) * k)); };
            if (a > 0 || !o.size()) { flush(); o.kind = l.kind, o.cls = l.cls, o.surface = l.surface, o.flags = l.flags, o.town = l.town, o.width = l.width, o.id = l.id, o.start = float(run + len * a); add(a); }
            add(b);
            if (b < 1) flush();
        } else flush();
        run += len;
    }
    flush();
}

using Pieces = std::unordered_map<uint64_t, std::vector<uint32_t>>;
Pieces squares(int level, const Lines& from) {
    Pieces out;
    double side = map::tileSize(level);
    for (uint32_t i = 0; i < from.size(); ++i) {
        uint64_t last = ~0ull;
        for (size_t k = 0; k + 1 < from.points(i); ++k) {
            auto at = [&](double v, double o) { return int((v - o) / side); };
            int x0 = at(std::min(from.x(i, k), from.x(i, k + 1)), map::kX0), x1 = at(std::max(from.x(i, k), from.x(i, k + 1)), map::kX0);
            int y0 = at(std::min(from.y(i, k), from.y(i, k + 1)), map::kY0), y1 = at(std::max(from.y(i, k), from.y(i, k + 1)), map::kY0);
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
                if (x < 0 || y < 0 || x >= 1 << level || y >= 1 << level) continue;
                uint64_t key = map::key(level, uint32_t(x), uint32_t(y));
                if (key == last) continue;
                auto& v = out[key];
                if (v.empty() || v.back() != i) v.push_back(i);
                last = key;
            }
        }
    }
    return out;
}

// Where lines in one square meet.
void crossings(map::Chunk& c, double x0, double y0, double side, const std::vector<Vec>& over, const std::vector<Vec>& under) {
    struct Seg { double x0, y0, x1, y1; uint32_t line; };
    std::unordered_map<uint64_t, std::vector<Seg>> cells;
    const double S = 120;
    for (uint32_t i = 0; i < c.lines.size(); ++i) for (size_t k = 0; k + 1 < c.lines[i].size(); ++k) {
        auto& q = c.lines[i].xy;
        Seg s{q[2 * k], q[2 * k + 1], q[2 * k + 2], q[2 * k + 3], i};
        for (int y = int(std::floor(std::min(s.y0, s.y1) / S)); y <= int(std::floor(std::max(s.y0, s.y1) / S)); ++y)
            for (int x = int(std::floor(std::min(s.x0, s.x1) / S)); x <= int(std::floor(std::max(s.x0, s.x1) / S)); ++x) cells[uint64_t(uint32_t(x)) << 32 | uint32_t(y)].push_back(s);
    }
    auto length = [&](const Line& l) { double m = 0; for (size_t i = 1; i < l.size(); ++i) m += std::hypot(l.xy[2 * i] - l.xy[2 * i - 2], l.xy[2 * i + 1] - l.xy[2 * i - 1]); return m; };
    auto close = [](const std::vector<Vec>& v, double x, double y, double r) { for (auto& p : v) if (std::hypot(p.x - x, p.y - y) < r) return true; return false; };
    std::vector<map::Crossing> all;
    for (auto& [key, v] : cells) for (size_t i = 0; i < v.size(); ++i) for (size_t j = i + 1; j < v.size(); ++j) {
        const Line *a = &c.lines[v[i].line], *b = &c.lines[v[j].line];
        Seg s = v[i], t = v[j];
        if (a->kind == b->kind || a->kind == map::Erased || b->kind == map::Erased) continue;
        if (a->kind == map::River || (a->kind == map::Rail && b->kind == map::Road)) std::swap(a, b), std::swap(s, t);       // a: road before rail before river
        double rx = s.x1 - s.x0, ry = s.y1 - s.y0, sx = t.x1 - t.x0, sy = t.y1 - t.y0, z = rx * sy - ry * sx;
        if (std::fabs(z) < 1e-9) continue;
        double k = ((t.x0 - s.x0) * sy - (t.y0 - s.y0) * sx) / z, m = ((t.x0 - s.x0) * ry - (t.y0 - s.y0) * rx) / z;
        if (k < 0 || k > 1 || m < 0 || m > 1) continue;
        map::Crossing o{};
        o.x = s.x0 + rx * k, o.y = s.y0 + ry * k, o.cls = a->kind == map::Road ? a->cls : 0, o.width = a->kind == map::Road ? a->width + 1 : 4.5f, o.turn = float(std::atan2(ry, rx));
        double sine = std::max(0.35, std::fabs(z) / (std::hypot(rx, ry) * std::hypot(sx, sy)));
        if (b->kind == map::River) {
            if (b->width < 1.5f && a->cls == uint8_t(map::RoadClass::Track) && a->kind == map::Road) continue;
            if ((a->flags | b->flags) & map::kTunnel) continue;
            bool ford = a->kind == map::Road && a->cls == uint8_t(map::RoadClass::Track) && !(a->flags & map::kBridge);
            if (ford && b->width > 25) continue;
            o.kind = ford ? map::CrossingKind::Ford : a->kind == map::Rail ? map::CrossingKind::RailBridge : map::CrossingKind::RoadBridge;
            double full = a->flags & map::kBridge ? length(*a) : 0, need = b->width / sine + 3;
            o.length = float(full > need && full < need * 3 + 30 ? full : need);
        } else {                                                // road and rail
            if (b->flags & map::kTunnel || std::fabs(z) < 0.2 * std::hypot(rx, ry) * std::hypot(sx, sy)) continue;
            bool up = a->flags & map::kBridge, down = (a->flags & map::kTunnel) || close(over, o.x, o.y, 40);
            if (!up && close(under, o.x, o.y, 60)) continue;    // the railway is in a tunnel here
            o.kind = down ? map::CrossingKind::RailOverRoad : up ? map::CrossingKind::RoadOverRail : map::CrossingKind::Level;
            o.length = float((down ? a->width + 3 : 9) / sine);
            if (down) o.width = 4.5f, o.turn = float(std::atan2(sy, sx));
        }
        all.push_back(o);
    }
    // A road on a bridge over water that has no line of its own there: a lake, a reservoir's reach, an arm of the sea.
    for (auto& l : c.lines) {
        if (l.kind != map::Road || !(l.flags & map::kBridge) || l.size() < 2) continue;
        auto edge = [&](size_t i) { return std::min({l.xy[i] - x0, l.xy[i + 1] - y0, x0 + side - l.xy[i], y0 + side - l.xy[i + 1]}) < 0.5; };
        if (edge(0) || edge(2 * l.size() - 2)) continue;        // cut in two by the square's edge: the crossing may be in the next one
        const double full = length(l), x = (l.xy[0] + l.xy[2 * l.size() - 2]) / 2, y = (l.xy[1] + l.xy.back()) / 2;
        const double ex = (l.xy[2 * l.size() - 2] - l.xy[0]) / full, ey = (l.xy.back() - l.xy[1]) / full;
        auto wet = [&](double d) { return cover(x - ey * d, y + ex * d) == map::Water; };
        if (full < 60 || full > 4000 || !(wet(0) || (wet(60) && wet(-60)))) continue;           // the land cover may see the deck
        if (std::any_of(all.begin(), all.end(), [&](auto& o) { return o.kind == map::CrossingKind::RoadBridge && std::hypot(o.x - x, o.y - y) < (full + double(o.length)) / 2 + 30; })) continue;
        map::Crossing o{};
        o.x = x, o.y = y, o.cls = l.cls, o.width = l.width + 1, o.kind = map::CrossingKind::RoadBridge, o.length = float(full);
        o.turn = float(std::atan2(l.xy.back() - l.xy[1], l.xy[2 * l.size() - 2] - l.xy[0]));
        all.push_back(o);
    }
    std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return std::tie(a.x, a.y) < std::tie(b.x, b.y); });
    for (auto& o : all) {                                       // double lines and double tracks give one crossing
        bool seen = false;
        for (size_t i = c.crossings.size(); i-- && c.crossings[i].x > o.x - 14;) seen |= c.crossings[i].kind == o.kind && std::hypot(c.crossings[i].x - o.x, c.crossings[i].y - o.y) < 14;
        if (!seen) c.crossings.push_back(o);
    }
}

// The lines of a coarse level: main roads and wide rivers, their pieces joined end to end before they are thinned. Drawn from far away a road is
// one line, not the hundreds of ways OpenStreetMap makes of it.
Lines longer(int level) {
    std::vector<uint32_t> of;
    for (size_t i = 0; i < lines.size(); ++i)
        if (lines.kind(i) == map::Road ? lines.cls(i) <= uint8_t(level == 7 ? map::RoadClass::Secondary : map::RoadClass::Main) : lines.kind(i) == map::River && lines.width(i) >= (level == 7 ? 12 : 60)) of.push_back(uint32_t(i));
    // Every end: where, and of which line; bit 0 is its last point.
    struct End { uint64_t at; uint32_t k; };
    std::vector<End> ends;
    auto place = [](double x, double y) { return uint64_t(uint32_t(int32_t(std::lround(x * 2)))) << 32 | uint32_t(int32_t(std::lround(y * 2))); };
    for (uint32_t k = 0; k < of.size(); ++k) { const size_t i = of[k], n = lines.points(i) - 1; ends.push_back({place(lines.x(i, 0), lines.y(i, 0)), 2 * k}), ends.push_back({place(lines.x(i, n), lines.y(i, n)), 2 * k + 1}); }
    std::sort(ends.begin(), ends.end(), [](auto& a, auto& b) { return a.at != b.at ? a.at < b.at : a.k < b.k; });
    std::vector<uint32_t> next(of.size() * 2, ~0u);             // the end that goes on from this one
    auto alike = [&](size_t a, size_t b) { return lines.kind(a) == lines.kind(b) && lines.cls(a) == lines.cls(b) && std::fabs(lines.width(a) - lines.width(b)) <= 0.3f * std::max(lines.width(a), lines.width(b)); };
    for (size_t a = 0, b; a < ends.size(); a = b) {
        for (b = a + 1; b < ends.size() && ends[b].at == ends[a].at;) ++b;
        for (size_t i = a; i < b; ++i) if (next[ends[i].k] == ~0u) for (size_t j = i + 1; j < b; ++j)          // at a fork the first two that match go on, the others end there
            if (next[ends[j].k] == ~0u && ends[i].k / 2 != ends[j].k / 2 && alike(of[ends[i].k / 2], of[ends[j].k / 2])) { next[ends[i].k] = ends[j].k, next[ends[j].k] = ends[i].k; break; }
    }
    Lines out;
    std::vector<uint8_t> used(of.size(), 0);
    size_t before = 0;
    for (int ring : {0, 1}) for (uint32_t k = 0; k < of.size(); ++k) {      // first from the open ends, then what is left: rings
        if (used[k]) continue;
        if (!ring && next[2 * k] != ~0u && next[2 * k + 1] != ~0u) continue;
        uint32_t in = next[2 * k] == ~0u || ring ? 2 * k : 2 * k + 1;       // the end we come in by
        Line l;
        double wide = 0, metres = 0;
        for (; in != ~0u && !used[in / 2]; in = next[in ^ 1]) {
            used[in / 2] = 1, ++before;
            const Line q = lines[of[in / 2]];
            const size_t n = q.size();
            if (!l.size()) l.kind = q.kind, l.cls = q.cls, l.surface = q.surface, l.town = q.town, l.flags = q.flags & uint8_t(~(map::kBridge | map::kTunnel));
            double len = 0;
            for (size_t i = 1; i < n; ++i) len += std::hypot(q.xy[2 * i] - q.xy[2 * i - 2], q.xy[2 * i + 1] - q.xy[2 * i - 1]);
            wide += q.width * (len + 0.01), metres += len + 0.01;
            for (size_t i = l.size() ? 1 : 0; i < n; ++i) { const size_t j = in & 1 ? n - 1 - i : i; l.xy.push_back(q.xy[2 * j]), l.xy.push_back(q.xy[2 * j + 1]); }
        }
        if (l.size() < 2 || metres < (level == 7 ? 60 : 600)) continue;     // too short to be seen at this level
        l.width = float(wide / metres);
        thin(l, level == 7 ? 25 : 200), out.add(l);
    }
    say("level %d: %zu pieces joined into %zu lines", level, before, out.size());
    return out;
}

void write(const std::string& path) {
    FILE* f = fopen((path + ".part").c_str(), "wb");
    map::NetHeader h{{'W', 'W', '2', 'N', 'E', 'T', '3', 0}, 0, 0, 0};
    fwrite(&h, sizeof h, 1, f);
    uint64_t at = sizeof h;
    std::vector<map::NetEntry> index;
    std::unordered_map<uint64_t, std::vector<map::Site>> sites;
    for (auto& s : spots) {
        if (s.cls == osm::Mosque) {                             // those of western and central Europe were built after the war
            const int i = std::clamp(int((s.x - map::kX0) / 1000), 0, int(world.ownerSide) - 1), j = std::clamp(int((s.y - map::kY0) / 1000), 0, int(world.ownerSide) - 1);
            const uint8_t reg = region[world.owner[size_t(j) * world.ownerSide + size_t(i)]];
            double lon, lat;
            unproject(s.x, s.y, lon, lat);
            if (reg == West || reg == North || (lon < 15.5 && lat > 36.5)) continue;
        }
        map::SiteKind k;
        switch (s.cls) {
            case osm::City: case osm::Town: k = map::SiteKind::Town; break;
            case osm::Village: case osm::Hamlet: k = map::SiteKind::Village; break;
            case osm::Church: k = map::SiteKind::Church; break;
            case osm::Mosque: k = map::SiteKind::Mosque; break;
            case osm::Synagogue: k = map::SiteKind::Synagogue; break;
            case osm::Windmill: k = map::SiteKind::Windmill; break;
            case osm::Watermill: k = map::SiteKind::Watermill; break;
            default: k = map::SiteKind::Castle;
        }
        double t = map::tileSize(10);
        sites[map::key(10, uint32_t((s.x - map::kX0) / t), uint32_t((s.y - map::kY0) / t))].push_back({s.x, s.y, k, s.people});
    }
    size_t kinds[int(map::CrossingKind::Count)] = {};
    for (int level : map::kNetLevels) {
        const Lines coarse = level == 10 ? Lines{} : longer(level);
        auto& from = level == 10 ? lines : coarse;
        auto sq = squares(level, from);
        if (level == 10) for (auto& [k, _] : sites) sq[k];
        std::vector<uint64_t> keys;
        for (auto& [k, _] : sq) keys.push_back(k);
        std::sort(keys.begin(), keys.end());
        const double side = map::tileSize(level);
        size_t start = index.size();
        for (size_t b = 0; b < keys.size(); b += 4096) {
            size_t n = std::min<size_t>(4096, keys.size() - b);
            std::vector<std::vector<uint8_t>> data(n);
            std::vector<size_t> raw(n);
            std::vector<std::array<size_t, 8>> counts(n);
            parallel(n, 4, [&](size_t i, int) {
                uint64_t k = keys[b + i];
                double x0 = map::kX0 + double(k & 0xffffff) * side, y0 = map::kY0 + double(k >> 24 & 0xffffff) * side;
                map::Chunk c;
                for (uint32_t l : sq.at(k)) cut(from[l], x0, y0, side, [&](Line&& p) { c.lines.push_back(std::move(p)); });
                if (level == 10) {
                    std::vector<Vec> over, under;
                    auto close = [&](const std::vector<Vec>& v, std::vector<Vec>& o) { for (auto it = std::lower_bound(v.begin(), v.end(), x0 - 100, [](auto& a, double x) { return a.x < x; }); it != v.end() && it->x < x0 + side + 100; ++it) if (it->y > y0 - 100 && it->y < y0 + side + 100) o.push_back(*it); };
                    close(railBridges, over), close(railTunnels, under);
                    crossings(c, x0, y0, side, over, under);
                    if (auto it = sites.find(k); it != sites.end()) c.sites = it->second;
                    for (auto& o : c.crossings) ++counts[i][size_t(o.kind)];
                }
                data[i] = map::encodeChunk(c, x0, y0, raw[i]);
            });
            for (size_t i = 0; i < n; ++i) {
                index.push_back({keys[b + i], at, uint32_t(data[i].size()), uint32_t(raw[i])});
                fwrite(data[i].data(), 1, data[i].size(), f), at += data[i].size();
                for (size_t k = 0; k < size_t(map::CrossingKind::Count); ++k) kinds[k] += counts[i][k];
            }
        }
        say("level %d: %zu squares, %.0f MB so far", level, index.size() - start, double(at) / 1e6);
    }
    std::sort(index.begin(), index.end(), [](auto& a, auto& b) { return a.key < b.key; });
    fwrite(index.data(), sizeof index[0], index.size(), f);
    h.count = uint32_t(index.size()), h.index = at;
    fseek(f, 0, SEEK_SET), fwrite(&h, sizeof h, 1, f);
    if (fclose(f) || rename((path + ".part").c_str(), path.c_str())) { perror(path.c_str()); exit(1); }
    say("%zu road bridges, %zu rail bridges, %zu fords, %zu level crossings, %zu roads over rail, %zu under", kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], kinds[5]);
}

// WW2_LOOK="lon lat metres" prints what became of each main road near a point after each step.
void look(const char* when) {
    static const char* at = getenv("WW2_LOOK");
    if (!at) return;
    double lon, lat, r, x, y;
    if (sscanf(at, "%lf %lf %lf", &lon, &lat, &r) != 3) return;
    project(lon, lat, x, y);
    std::unordered_map<uint32_t, std::array<int, 2>> n;
    for (size_t e = 0; e < edges.size(); ++e) if (edges[e].way != kJoin) ++n[edges[e].way][off[e]];
    printf("--- %s\n", when);
    for (uint32_t w = 0; w < ways.size(); ++w) {
        if (ways[w].kind != osm::Way || ways[w].cls > osm::Tertiary) continue;
        double best = 1e9, len = 0;
        for (uint32_t i = 0; i + 1 < ways[w].n; ++i) { double u, v; best = std::min(best, nearest(x * 10, y * 10, P(w, i), P(w, i + 1), u, v) / 10), len += dist(P(w, i), P(w, i + 1)); }
        if (best < r) printf("  way at %zu, class %d, %4.0f m off, %5.0f m long, %s, hints %d, stretches %d in %d out\n", ways[w].ref, ways[w].cls, best, len, ways[w].state == Kept ? "in" : "dropped", ways[w].hint, n[w][0], n[w][1]);
    }
}

int main(int argc, char** argv) {
    if (argc < 10) return puts("net PICKED europe.map europe.vec MOTORWAYS.txt OUT.net THREADS TOWNS.tsv BRIDGES.tsv DRAINED.bin"), 2;
    const std::string dir = argv[1];
    threads = std::max(1, atoi(argv[6]));
    if (const size_t k = std::string(argv[5]).rfind('/'); k != std::string::npos) scratch = std::string(argv[5]).substr(0, k);
    // An older rail-gaps.lin would be taken for dated railways if it lay beside the vectors.
    const std::string gaps = std::string(argv[5]).substr(0, std::string(argv[5]).rfind('/') + 1) + (std::getenv("WW2_CHART") ? std::string(std::getenv("WW2_CHART")) + "-gaps.lin" : "rail-gaps.lin");
    std::remove(gaps.c_str());
    std::string error;
    const char* chart = std::getenv("WW2_CHART");                // asia: the second chart. Its rail-gaps are called asia-gaps.lin
    if (chart && !map::useChart(chart)) return puts("no such chart"), 2;
    world.chart = map::chart();
    if (!world.open(argv[2], argv[3], error)) return puts(error.c_str()), 1;
    region.fill(South);
    for (auto& c : world.countries) {
        auto is = [&](std::initializer_list<sv> l) { return std::find(l.begin(), l.end(), sv(c.name)) != l.end(); };
        region[c.id] = is({"Germany", "France", "United Kingdom", "Netherlands", "Belgium", "Luxembourg", "Switzerland", "Denmark", "Italy", "Danzig", "Liechtenstein", "Monaco", "Ireland", "Jersey", "Guernsey", "Isle of Man"}) ? West
                     : is({"Poland", "Slovakia", "Hungary", "Lithuania", "Latvia", "Estonia", "Romania", "Yugoslavia"}) ? Middle
                     : is({"Soviet Union"}) ? East : is({"Sweden", "Norway", "Finland", "Iceland"}) ? North : South;
        // Asia: tar in Malaya, Java and Ceylon; gravel in Japan and her colonies, the Philippines, Siam, Burma and Indochina; stone in India (South).
        if (chart) region[c.id] = is({"Straits Settlements", "Federated Malay States", "Unfederated Malay States", "Netherlands East Indies", "Ceylon", "Hong Kong"}) ? West
                                  : is({"Japan", "Korea", "Formosa", "Karafuto", "Kwantung Leased Territory", "Philippines", "Siam", "Thailand", "Burma", "Tonkin", "Annam", "Cochinchina", "Cambodia", "Laos", "Sarawak", "British North Borneo", "Brunei"}) ? Middle
                                  : is({"Soviet Union"}) ? East : is({"British India", "French India", "Portuguese India", "Nepal", "Afghanistan"}) ? South : Far;
    }
    load(dir);
    places(dir, argv[7]);
    spotGrid = std::make_unique<SpotGrid>();
    roundabouts();
    carriageways();
    pos.freeze(), refs.freeze();                                // nothing moves any more
    separations();
    graph(osm::Way);
    look("graph");
    bypasses((std::string(argv[5]) + ".bypass.tsv").c_str());
    look("by-passes");
    bridges(argv[8]);
    streets();
    railTrails();
    mend();
    look("mended");
    routes();
    if (chart) greatRoads({"data/world/roads.tsv", "data/world/china_roads.tsv"});
    look("routes");
    mend();
    sweep();
    roads(argv[4]);
    laterRoads();
    for (uint32_t w = 0; w < ways.size(); ++w) if (ways[w].kind == osm::Rail && ways[w].state == Kept && ways[w].flags & (osm::Bridge | osm::Tunnel))
        for (uint32_t i = 0; i + 1 < ways[w].n; ++i) {
            Pt a = P(w, i), b = P(w, i + 1);
            int n = int(dist(a, b) / 30) + 1;
            for (int k = 0; k <= n; ++k) (ways[w].flags & osm::Bridge ? railBridges : railTunnels).push_back({(a.x + (double(b.x) - a.x) * k / n) / 10, (a.y + (double(b.y) - a.y) * k / n) / 10});
        }
    for (auto* v : {&railBridges, &railTunnels}) std::sort(v->begin(), v->end(), [](auto& a, auto& b) { return a.x < b.x; });
    let(adj, first, vert.bits, vert.before, edges, joins, roundabout);
    const std::string net = argv[5];
    railMend(gaps);
    rivers(argv[9]);
    let(edges, ways, adj, first, nodeOf, vert.bits, vert.before), refs.drop(), pos.drop();
    railBeds();
    write(argv[5]);
}
