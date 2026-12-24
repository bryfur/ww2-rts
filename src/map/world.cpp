#include "world.hpp"
#include "ball.hpp"
#include "parts.hpp"
#include "calendar.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <tuple>
#include <utility>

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
constexpr float kRiverRise = 0.5f;       // a river's lower course over the sea, so that the shader can tell them apart
uint16_t toHeight(float m) { return uint16_t(std::clamp((m - kHeightBase) / kHeightScale + 0.5f, 0.0f, 65535.0f)); }
float metres(uint16_t v) { return v * kHeightScale + kHeightBase; }

}  // namespace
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

// Lambert azimuthal equal-area on WGS84, centred on each chart's middle.
const Chart charts[kCharts] = {{"europe", 52, 20, 0}, {"asia", 22, 112, 640000}};           // tools/map/chart.py has the same
namespace {
constexpr double A = 6378137.0, F = 1 / 298.257223563, E2 = F * (2 - F), DEG = 3.14159265358979323846 / 180;
const double E1 = std::sqrt(E2);
double q(double s) { return (1 - E2) * (s / (1 - E2 * s * s) - std::log((1 - E1 * s) / (1 + E1 * s)) / (2 * E1)); }
struct Laea {
    double lat, lon, east;
    double qp = q(1), s0 = std::sin(lat * DEG), b0 = std::asin(q(s0) / qp), rq = A * std::sqrt(qp / 2);
    double d = A * std::cos(lat * DEG) / std::sqrt(1 - E2 * s0 * s0) / (rq * std::cos(b0));
};
const Laea planes[kCharts] = {{52, 20, 0}, {22, 112, 640000}};
int here = 0;                                               // the chart that stands alone
int many = 1;                                               // on the table together
}  // namespace
int chart() { return here; }
bool useChart(const std::string& name) {
    for (int i = 0; i < kCharts; ++i) if (name == charts[i].name) return here = i, true;
    return false;
}
void openCharts(int n) { many = std::clamp(n, 1, kCharts); }
int openCharts() { return many; }
int whose(double lon, double lat) { return here ? here : many > 1 && lon >= (lat > 34 ? 62 : 60) ? 1 : 0; }
void project(int k, double lon, double lat, double& x, double& y) {
    const Laea& P = planes[k];
    double b = std::asin(q(std::sin(lat * DEG)) / P.qp), l = (lon - P.lon) * DEG;
    double B = P.rq * std::sqrt(2 / (1 + std::sin(P.b0) * std::sin(b) + std::cos(P.b0) * std::cos(b) * std::cos(l)));
    x = B * P.d * std::cos(b) * std::sin(l);
    y = B / P.d * (std::cos(P.b0) * std::sin(b) - std::sin(P.b0) * std::cos(b) * std::cos(l));
    if (k) x += P.east + east(k);
}
void project(double lon, double lat, double& x, double& y) { project(whose(lon, lat), lon, lat, x, y); }
void unproject(double x, double y, double& lon, double& lat) {
    const int k = std::min(chartOf(x), kCharts - 1);
    const Laea& P = planes[k];
    if (k) x -= P.east + east(k);
    double u = x / P.d, v = y * P.d, r = std::hypot(u, v);
    if (r < 1e-6) { lon = P.lon, lat = P.lat; return; }
    double c = 2 * std::asin(std::min(1.0, r / (2 * P.rq)));
    double b = std::asin(std::cos(c) * std::sin(P.b0) + v * std::sin(c) * std::cos(P.b0) / r);
    lon = P.lon + std::atan2(u * std::sin(c), r * std::cos(P.b0) * std::cos(c) - v * std::sin(P.b0) * std::sin(c)) / DEG;
    double t = b;                                         // authalic to geographic latitude
    for (int i = 0; i < 6; ++i) {
        double s = std::sin(t), k_ = 1 - E2 * s * s;
        t += k_ * k_ / (2 * std::cos(t)) * (P.qp * std::sin(b) / (1 - E2) - s / k_ + std::log((1 - E1 * s) / (1 + E1 * s)) / (2 * E1));
    }
    lat = t / DEG;
}

// A table inside a file. It follows data of any length and may begin at an odd place; then it is copied to an even one.
template <class T> static const T* table(const Source& f, uint64_t at, size_t n, std::vector<uint8_t>& room) {
    const uint8_t* p = f.read(at, n * sizeof(T), room);
    if (p && reinterpret_cast<uintptr_t>(p) % alignof(T)) room.assign(p, p + n * sizeof(T)), p = room.data();
    return reinterpret_cast<const T*>(p);
}
bool World::open(const std::string& terrain, const std::string& vectors, std::string& error) {
    left = kX0 + east(chart);
    file_ = openSource(terrain);
    std::vector<uint8_t> room;
    const uint8_t* p = file_ ? file_->read(0, sizeof(Header), room) : nullptr;
    sum_ = 0;
    if (!p) { error = "cannot read " + terrain; return false; }
    Header h;
    std::memcpy(&h, p, sizeof h);
    entries_ = std::memcmp(h.magic, "WW2MAP1", 8) ? nullptr : table<Entry>(*file_, h.index, h.count, index_);
    if (!entries_) { error = terrain + " is not a terrain file"; return false; }
    leaf_ = int(h.leaf), count_ = h.count;
    add(entries_, count_ * sizeof(Entry));
    terrain_ = sum_;
    if (chart) return openChart(vectors, error);
    if (const size_t cut = terrain.rfind('/'); (southFile_ = openSource(terrain.substr(0, cut == std::string::npos ? 0 : cut + 1) + "south.map"))) {
        const uint8_t* q = southFile_->read(0, sizeof(Header), room);
        if (q) std::memcpy(&h, q, sizeof h);
        south_ = !q || std::memcmp(h.magic, "WW2MAP1", 8) || int(h.leaf) + 1 != leaf_ ? nullptr : table<Entry>(*southFile_, h.index, h.count, southIndex_);
        if (south_) southCount_ = h.count, add(south_, southCount_ * sizeof(Entry)), terrain_ = sum_, ball::southern = true;
        else fprintf(stderr, "south.map is no terrain file of this version: the land ends with Europe\n"), southFile_.reset();
    }
    // europe.same (out/squares --as): this terrain counts as another for whoever fights on it. Heights and water have been put right to look at, and the squares of the wars that
    // are being fought are to stay as they were. It names the sum of the one and of the other, with south.map in it, and is of no use beside any third.
    if (const auto b = readWhole(terrain.substr(0, terrain.rfind('/') + 1) + "europe.same"); !b.empty()) {
        unsigned long long own = 0, as = 0;
        if (std::sscanf(std::string(b.begin(), b.end()).c_str(), "WW2SAME1 %llx %llx", &own, &as) == 2 && own == sum_) sum_ = as, terrain_ = sum_, lent = true, fprintf(stderr, "europe.same: the war goes by the squares of the map before this one\n");
        else fprintf(stderr, "europe.same is not of this europe.map and south.map: not used\n");
    }
    if (!readVectors(vectors, error)) return false;
    auto slash = vectors.rfind('/');
    const std::string dir = slash == std::string::npos ? "" : vectors.substr(0, slash + 1);
    folder = dir;
    openStreets(streetsFrom), openNet(dir + "europe.net"), openLand(dir + "europe.land"), openForts(std::ifstream("data/map/forts.tsv") ? "data/map/forts.tsv" : dir + "forts.tsv"), openWorks("data/nation/works.tsv"), openBases("data/map/bases.tsv"), openShores("data/map/shores_1939.tsv"), openHarbours("data/map/harbours.tsv"), openHarbours("data/map/harbours_channel.tsv"), openHarbours("data/map/harbours_west.tsv"), openHarbours("data/map/ouvrages.tsv"), openDepth(dir + "europe.depth"), openAreas(dir + "europe.areas", "data/map/areas.tsv"), openEarlier(dir + "names-1936.tsv"), openBorderTowns("data/map/border_towns.tsv"), openRegions("data/map/regions.tsv"), openCores("data/map/cores.tsv"), openCityHouses("data/map/city_houses.tsv"), openLandmarks("data/map/landmarks.tsv"), openSouth(dir), openTunnels(dir + "rail-tunnels.lin"), openPlans("data/map/town_plans.tsv");
    return true;
}

namespace { std::vector<std::unordered_map<std::string, std::string>> rowsOf(const std::string& path); }
uint16_t World::areaKm(int x, int y) const {
    if (x < 0 || y < 0 || size_t(y) + 1 >= rows_.size() || uint32_t(x) >= ownerSide) return 0;
    const auto from = runs_.begin() + rows_[size_t(y)], to = runs_.begin() + rows_[size_t(y) + 1];
    const auto at = std::upper_bound(from, to, x, [](int v, const Run& r) { return v < int(r.x); });
    return at == from ? uint16_t(0) : std::prev(at)->area;
}
// A further chart: asia.map, and beside it asia.areas (whose land each kilometre is, by the rows of world.globe's table, so that data/world/owners.tsv, cuts.tsv and occupied.tsv
// say it for the globe and the chart at once) and asia.vec (towns and dated lines). Both are made by tools/map/chart_vectors.py, where their forms stand. Without them there is
// bare land. What Europe's chart has in tables of its own (forts, works, harbours) is not read.
bool World::openChart(const std::string& vectors, std::string& error) {
    mixed_ = true;
    const auto slash = vectors.rfind('/');
    const std::string dir = slash == std::string::npos ? "" : vectors.substr(0, slash + 1), name = dir + charts[chart].name;
    folder = dir;
    for (auto& d : detail_) d.squares.resize(size_t(1) << (2 * d.level));
    ownerSide = 8192, owner.assign(size_t(ownerSide) * ownerSide, 0);
    const auto shift = int32_t(east(chart) * 10);                       // its files count from its own middle
    const auto points = [&](Reader& r, uint32_t k, std::vector<int32_t>& to) {
        to.resize(size_t(k) * 2), std::memcpy(to.data(), r.p, size_t(k) * 8), r.p += size_t(k) * 8;
        for (size_t i = 0; i < to.size(); i += 2) to[i] += shift;
    };
    if (!globe) globe = std::make_shared<Globe>(), globe->open(dir + "world.globe") ? void() : globe.reset();
    const auto dated = [&](int day) { if (day != INT32_MIN && day != INT32_MAX) (day <= linesOf ? since = std::max(since, day) : until = std::min(until, day)); };      // something is otherwise from that day on
    since = INT32_MIN, until = INT32_MAX;
    if (era < 0) era = linesOf >= 1339, dated(1339);                    // which of the two days whose owners are known
    std::vector<uint16_t> area;
    if (const std::vector<uint8_t> b = readFar(name + ".areas"); b.size() > 24 && !std::memcmp(b.data(), "WW2AREA2", 8)) {
        Reader r{b.data() + 8, b.data() + b.size()};
        const auto sum = r.get<uint64_t>();
        const auto side = r.get<uint32_t>(), z = r.get<uint32_t>();
        if (!globe || sum != globe->areaSum) return error = name + ".areas was made for another world.globe: tools/map/chart_vectors.py --areas", false;
        area.resize(size_t(side) * side);
        if (side != ownerSide || r.p + z > r.end || ZSTD_decompress(area.data(), area.size() * 2, r.p, z) != area.size() * 2) return error = name + ".areas is damaged", false;
        r.p += z;
        for (size_t y = 0; y < side; ++y) for (size_t x = 1; x < side; ++x) area[y * side + x] = uint16_t(area[y * side + x] + area[y * side + x - 1]);
        // The countries of this chart: the owners and holders of its areas, numbered from 1 in the order of data/world/countries.tsv.
        std::vector<double> sx(globe->realms.size()), sy(sx), n(sx);
        std::vector<uint8_t> also(globe->realms.size(), 0);
        rows_.assign(1, 0);
        for (size_t i = 0; i < area.size(); ++i) {
            const uint16_t a = area[i] < globe->areas.size() ? area[i] : uint16_t(0);
            if (i % side == 0 || a != runs_.back().area) { if (i && i % side == 0) rows_.push_back(uint32_t(runs_.size())); runs_.push_back({uint16_t(i % side), a}); }
            if (!a) continue;
            const uint16_t o = globe->areas[a].owner[era];
            sx[o] += double(i % side), sy[o] += double(i / side), ++n[o], also[globe->areas[a].holder[era]] = 1;
        }
        rows_.push_back(uint32_t(runs_.size()));
        number_.assign(globe->realms.size(), 0);
        for (size_t o = 1; o < number_.size(); ++o) if ((n[o] > 0 || also[o]) && countries.size() < 254) {
            const Realm& q = globe->realms[o];
            const double m = std::max(n[o], 1.0);
            number_[o] = uint8_t(countries.size() + 1);
            countries.push_back({number_[o], uint8_t(q.colour), uint8_t(q.colour >> 8), uint8_t(q.colour >> 16), float(left + (sx[o] / m + 0.5) * 1000), float(kY0 + (sy[o] / m + 0.5) * 1000), float(std::sqrt(n[o]) * 420), q.name[era]});
        }
        take({}), ownerChanges_ = 0;
        std::vector<int32_t> pts;
        for (uint32_t m = r.get<uint32_t>(); m-- && r.ok();) {
            auto one = r.get<uint16_t>(), other = r.get<uint16_t>();
            const auto k = r.get<uint32_t>();
            if (r.p + size_t(k) * 8 > r.end) break;
            points(r, k, pts);
            if (!one) std::swap(one, other);
            if (one && one < globe->areas.size() && other < globe->areas.size()) addLine(Border, 0, pts, one, other);
        }
        add(b.data(), b.size());
    }
    // The second and the third hold railways whose terms ask for sharing alike.
    for (const std::string& path : {vectors, name + "-odbl.vec", name + "-bysa.vec"}) if (const std::vector<uint8_t> b = readFar(path); b.size() >= 16 && !std::memcmp(b.data(), "WW2VEC2", 8)) {
        Reader r{b.data() + 8, b.data() + b.size()};
        for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
            Place p;
            p.x = float(r.get<float>() + east(chart)), p.y = r.get<float>(), p.people = r.get<uint32_t>(), p.rank = r.get<uint8_t>(), p.capital = r.get<uint8_t>() & 1;
            const auto a = r.get<uint16_t>();
            p.name = r.str(), p.now = r.str(), p.row = uint32_t(places.size());
            if (globe && a < globe->areas.size()) for (auto& c : countries) if (c.name == globe->realms[globe->areas[a].owner[era]].name[era]) p.owner = c.id;
            places.push_back(std::move(p));
        }
        std::vector<int32_t> pts;
        for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
            const auto kind = r.get<uint8_t>(), rank = r.get<uint8_t>();
            r.get<uint16_t>();                                          // millimetres of a railway's gauge, metres of a river: nobody asks yet
            const auto from = r.get<int32_t>(), to = r.get<int32_t>();
            const std::string line = r.str();
            const auto k = r.get<uint32_t>();
            if (r.p + size_t(k) * 8 > r.end) break;
            points(r, k, pts);
            const bool runs = linesOf >= from && linesOf < to;
            dated(from), dated(to);
            if (kind == River && !runs && from == INT32_MIN) {                          // a bed that is dry on this day: the cover knows the water of today only
                Course c;
                for (size_t i = 0; i + 1 < pts.size(); i += 2) {
                    const double x = pts[i] / 10.0, y = pts[i + 1] / 10.0;
                    c.xy.push_back(x), c.xy.push_back(y), c.x0 = std::min(c.x0, x), c.x1 = std::max(c.x1, x), c.y0 = std::min(c.y0, y), c.y1 = std::max(c.y1, y);
                }
                dryBeds_.push_back(std::move(c));
            }
            if (!runs) continue;
            if (kind == Rail) {
                Line l;
                l.kind = Rail, l.width = rank ? 1.0f : 1.4f, l.flags = rank ? kNarrow : 0, l.id = uint32_t(rails_.size());
                for (int32_t v : pts) l.xy.push_back(v / 10.0);
                rails_.push_back(std::move(l));
            }
            addLine(kind, rank, pts, 0, 0);
        }
        if (!r.ok()) return error = path + " is cut short", false;
        add(b.data(), b.size());
    }
    std::stable_sort(places.begin(), places.end(), [](const Place& a, const Place& b) { const int ra = a.capital ? -1 : a.rank, rb = b.capital ? -1 : b.rank; return ra != rb ? ra < rb : a.people > b.people; });
    if (const std::vector<uint8_t> b = readFar(name + "-gaps.lin"); b.size() > 12 && !std::memcmp(b.data(), "WW2LIN1", 8)) {        // links that the dated railways lack, by today's rails (ODbL)
        Reader r{b.data() + 8, b.data() + b.size()};
        readLines(r, shift), add(b.data(), b.size());
    }
    if (const std::vector<uint8_t> b = readFar(name + ".wet"); b.size() > 12 && !std::memcmp(b.data(), "WW2WET1", 8)) {
        Reader r{b.data() + 8, b.data() + b.size()};
        for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
            Flood f;
            const auto from = r.get<int32_t>(), to = r.get<int32_t>();
            f.x0 = r.get<double>() + east(chart), f.y0 = r.get<double>(), f.cell = r.get<double>(), f.w = int(r.get<uint32_t>()), f.h = int(r.get<uint32_t>());
            const auto z = r.get<uint32_t>();
            if (!r.ok() || r.p + z > r.end || f.w < 2 || f.h < 2 || f.w > 20000 || f.h > 20000) break;
            f.wet.resize(size_t(f.w) * size_t(f.h));
            const bool good = ZSTD_decompress(f.wet.data(), f.wet.size(), r.p, z) == f.wet.size();
            r.p += z, dated(from), dated(to);
            if (!good || linesOf < from || linesOf >= to) continue;
            for (int y = 0; y < f.h; ++y) for (int x = 1; x < f.w; ++x) f.wet[size_t(y) * size_t(f.w) + size_t(x)] = uint8_t(f.wet[size_t(y) * size_t(f.w) + size_t(x)] + f.wet[size_t(y) * size_t(f.w) + size_t(x) - 1]);
            const calendar::Date now = calendar::dateOf(linesOf);
            const int month = now.month;
            for (int k = -1; k < 2; ++k) for (int m : {5, 6, 11, 12}) dated(calendar::dayOf(now.year + k, m, 1));
            f.season = month >= 6 && month <= 10 ? 0 : month == 5 || month == 11 ? -8 : -14;                 // its water came with the rains of the summer
            floods_.push_back(std::move(f));
        }
        add(b.data(), b.size());
    }
    openNet(name + ".net"), openTunnels(name + "-tunnels.lin");
    day_ = linesOf, quarter_ = quarter(linesOf);                        // the roads made in the war are there from their quarter on
    openLand(name + ".land"), openDepth(name + ".depth"), openRegions("data/map/regions_asia.tsv"), openBases("data/world/airfields.tsv");
    std::erase_if(bases, [&](const Base& b) {                           // laid out in the war itself
        const size_t i = b.note.rfind("rom 19");
        const int from = i == std::string::npos ? INT32_MIN : calendar::dayOf(std::atoi(b.note.c_str() + i + 4), 1, 1);
        return dated(from), from > linesOf;
    });
    for (auto& r : rowsOf("data/world/ports.tsv")) {
        Base b;
        b.port = true, b.name = r["base"], b.size = std::clamp(std::atoi(r["size"].c_str()), 1, 5);
        if (const uint16_t q = globe ? globe->realm(r["land"]) : uint16_t(0)) b.nation = globe->realms[q].name[era];
        project(chart, std::strtod(r["lon"].c_str(), nullptr), std::strtod(r["lat"].c_str(), nullptr), b.x, b.y), bases.push_back(std::move(b));
    }
    std::erase_if(bases, [&](const Base& b) { return b.x < left || b.y < kY0 || b.x > left + kRoot || b.y > kY0 + kRoot; });
    return true;
}

// Roads and rivers are optional: without the file the map simply has none.
void World::openNet(const std::string& path) {
    auto f = openSource(path);
    std::vector<uint8_t> room;
    const uint8_t* p = f ? f->read(0, sizeof(NetHeader), room) : nullptr;
    if (!p) return;
    NetHeader h;
    std::memcpy(&h, p, sizeof h);
    const NetEntry* e = std::memcmp(h.magic, "WW2NET3", 8) ? nullptr : table<NetEntry>(*f, h.index, h.count, net_.index);
    if (!e) { fprintf(stderr, "%s is not a road file of this version; drawing no roads\n", path.c_str()); return; }
    net_.entries = e, net_.count = h.count, net_.file = std::move(f);
    add(e, h.count * sizeof(NetEntry));
}

void World::openTunnels(const std::string& path) {
    const std::vector<uint8_t> b = readFar(path);
    if (b.size() < 12 || std::memcmp(b.data(), "WW2LIN1", 8)) return;
    Reader r{b.data() + 8, b.data() + b.size()};
    std::vector<int32_t> p;
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        r.get<uint8_t>(), r.get<uint8_t>();
        const auto m = r.get<uint32_t>();
        if (r.p + size_t(m) * 8 > r.end) break;
        p.resize(size_t(m) * 2), std::memcpy(p.data(), r.p, size_t(m) * 8), r.p += size_t(m) * 8;
        for (size_t i = 0; i + 3 < p.size(); i += 2) {
            const double x0 = p[i] / 10.0 + east(chart), y0 = p[i + 1] / 10.0, x1 = p[i + 2] / 10.0 + east(chart), y1 = p[i + 3] / 10.0, len = std::hypot(x1 - x0, y1 - y0);
            const int k = std::max(1, int(std::ceil(len / 128)));               // pieces so short that the cells of their ends are all they touch
            for (int j = 0; j < k; ++j) {
                const double a = double(j) / k, c = double(j + 1) / k, ax = x0 + (x1 - x0) * a, ay = y0 + (y1 - y0) * a, bx = x0 + (x1 - x0) * c, by = y0 + (y1 - y0) * c;
                tunnels_[uint64_t(uint32_t(int(std::floor((ax + bx) / 512)))) << 32 | uint32_t(int(std::floor((ay + by) / 512)))].push_back({float(ax - left), float(ay - kY0), float(bx - left), float(by - kY0)});
            }
        }
    }
    if (tunnels_.empty()) return;
    // The lines for drawing: each piece of railway beside a tunnel is marked, and what lies above ground of it goes in again.
    for (auto& d : detail_) for (auto& square : d.squares) for (size_t i = 0, n = square.size(); i < n; ++i) {
        const Segment s = square[i];
        if (s.kind != Rail) continue;
        const double x = s.x0 / 10.0, y = s.y0 / 10.0, dx = (double(s.x1) - s.x0) / 10, dy = (double(s.y1) - s.y0) / 10;
        const int k = std::max(1, int(std::hypot(dx, dy) / 25));
        int from = -1, under = 0;
        std::vector<std::pair<int, int>> seen;
        for (int j = 0; j <= k; ++j) {
            const bool is = j < k && !sunk(x + dx * (j + 0.5) / k, y + dy * (j + 0.5) / k, dx, dy);
            under += j < k && !is;
            if (is && from < 0) from = j;
            else if (!is && from >= 0) seen.push_back({from, j}), from = -1;
        }
        if (!under) continue;
        square[i].one = 1;
        for (auto [a, c] : seen) square.push_back({int32_t(std::lround(s.x0 + dx * 10 * a / k)), int32_t(std::lround(s.y0 + dy * 10 * a / k)), int32_t(std::lround(s.x0 + dx * 10 * c / k)), int32_t(std::lround(s.y0 + dy * 10 * c / k)), kSeen, s.rank});
    }
}
bool World::sunk(double x, double y, double dx, double dy) const {
    const int cx = int(std::floor(x / 256)), cy = int(std::floor(y / 256));
    const double px = x - left, py = y - kY0, len = std::hypot(dx, dy) + 1e-9;
    for (int j = cy - 1; j <= cy + 1; ++j) for (int i = cx - 1; i <= cx + 1; ++i) if (const auto it = tunnels_.find(uint64_t(uint32_t(i)) << 32 | uint32_t(j)); it != tunnels_.end()) for (auto& t : it->second) {
        const double tx = double(t[2]) - t[0], ty = double(t[3]) - t[1], l2 = tx * tx + ty * ty + 1e-9, k = std::clamp(((px - t[0]) * tx + (py - t[1]) * ty) / l2, 0.0, 1.0);
        if (std::hypot(px - t[0] - k * tx, py - t[1] - k * ty) < 40 && std::fabs(tx * dx + ty * dy) > 0.8 * len * std::sqrt(l2)) return true;
    }
    return false;
}
void World::sink(Chunk& c) const {
    std::vector<Line> out;
    for (auto& l : c.lines) {
        if (l.kind != Rail) { out.push_back(std::move(l)); continue; }
        Line now;
        const bool deep = !l.z.empty();
        auto fresh = [&] { now = {}, now.kind = l.kind, now.cls = l.cls, now.surface = l.surface, now.town = l.town, now.flags = l.flags, now.opened = l.opened, now.width = l.width, now.id = l.id; };
        auto end = [&] { if (now.size() > 1) out.push_back(std::move(now)); fresh(); };
        fresh();
        double along = 0;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const double x = l.xy[2 * i], y = l.xy[2 * i + 1], dx = l.xy[2 * i + 2] - x, dy = l.xy[2 * i + 3] - y;
            const int k = std::max(1, int(std::hypot(dx, dy) / 25));
            for (int j = 0; j < k; ++j) {
                if (sunk(x + dx * (j + 0.5) / k, y + dy * (j + 0.5) / k, dx, dy)) { end(); continue; }
                auto put = [&](double f) { now.xy.push_back(x + dx * f), now.xy.push_back(y + dy * f); if (deep) now.z.push_back(float(l.z[i] + (l.z[i + 1] - l.z[i]) * f)); };
                if (!now.size()) put(double(j) / k), now.start = l.start + float(along + std::hypot(dx, dy) * j / k);
                if (j == k - 1) put(1);
                else if (sunk(x + dx * (j + 1.5) / k, y + dy * (j + 1.5) / k, dx, dy)) put(double(j + 1) / k);
            }
            along += std::hypot(dx, dy);
        }
        end();
    }
    c.lines = std::move(out);
    std::erase_if(c.crossings, [&](const Crossing& o) {
        if (o.kind == CrossingKind::RoadBridge) return false;
        bool rail = false;
        for (auto& l : c.lines) if (l.kind == Rail && distance(l, o.x, o.y) < 15) { rail = true; break; }
        return !rail && (sunk(o.x, o.y, 1, 0) || sunk(o.x, o.y, 0, 1) || sunk(o.x, o.y, 1, 1) || sunk(o.x, o.y, 1, -1));
    });
}
void World::add(const void* data, size_t bytes) {
    const auto* p = static_cast<const uint8_t*>(data);
    for (uint64_t v; bytes >= 8; p += 8, bytes -= 8) std::memcpy(&v, p, 8), sum_ = (sum_ ^ v) * 0x9e3779b97f4a7c15u, sum_ ^= sum_ >> 29;
    for (; bytes; ++p, --bytes) sum_ = (sum_ ^ *p) * 0x9e3779b97f4a7c15u, sum_ ^= sum_ >> 29;
}

void World::openLand(const std::string& path) {
    const std::vector<uint8_t> b = chart ? readFar(path) : readWhole(path);
    if (b.size() < 16 || std::memcmp(b.data(), "WW2LAND1", 8)) return;
    std::memcpy(&landSide, b.data() + 8, 4);
    land.resize(size_t(landSide) * landSide * 2);
    if (landSide > 8192 || ZSTD_decompress(land.data(), land.size(), b.data() + 16, b.size() - 16) != land.size()) land.clear(), landSide = 0;
}

namespace {
std::vector<std::string> columns(const std::string& line) {
    std::vector<std::string> c(1);
    for (char k : line) if (k == '\t') c.emplace_back(); else c.back() += k;
    return c;
}
}  // namespace

void World::openWorks(const std::string& path) {
    static const char* kinds[] = {"mines", "oremines", "steelworks", "synthetic", "refinery", "buna", "smelters", "powder", "floor"};
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        const auto k = c.size() < 9 ? std::end(kinds) : std::find(std::begin(kinds), std::end(kinds), c[2]);
        if (l[0] == '#' || k == std::end(kinds)) continue;
        Work w;
        w.id = c[0], w.name = c[1], w.kind = Work::Kind(k - kinds), w.makes = c[3], w.region = c[4], w.nation = c[5], w.share = std::atoi(c[8].c_str());
        project(chart, std::strtod(c[6].c_str(), nullptr), std::strtod(c[7].c_str(), nullptr), w.x, w.y);
        if (c.size() > 12) calendar::span(c[12], w.from, w.to);
        if (!w.share) w.output = 0;                             // not built yet, or worked out
        works.push_back(std::move(w));
    }
}

void World::openBases(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l[0] == '#' || c.size() < 7 || (c[0] != "airfield" && c[0] != "port")) continue;
        Base b;
        b.port = c[0] == "port", b.name = c[1], b.nation = c[2], b.size = std::clamp(std::atoi(c[5].c_str()), 1, 5), b.note = c[6];
        project(chart, std::strtod(c[3].c_str(), nullptr), std::strtod(c[4].c_str(), nullptr), b.x, b.y);
        bases.push_back(std::move(b));
    }
}

void World::openRegions(const std::string& path) {
    std::ifstream f(path);
    auto list = [](const std::string& s) { std::vector<std::string> v(1); for (char k : s) if (k == ',') v.emplace_back(); else v.back() += k; return v; };
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l[0] == '#' || c.size() < 8 || c[0] == "name") continue;
        Region r;
        r.name = c[0], r.stems = list(c[1]);
        if (c[2] != "*") for (auto& n : list(c[2])) for (auto& k : countries) if (k.name == n) r.countries.push_back(k.id);
        r.west = std::strtod(c[3].c_str(), nullptr), r.south = std::strtod(c[4].c_str(), nullptr), r.east = std::strtod(c[5].c_str(), nullptr), r.north = std::strtod(c[6].c_str(), nullptr), r.above = std::strtof(c[7].c_str(), nullptr);
        if (c[2] == "*" || !r.countries.empty()) regions.push_back(std::move(r));
    }
}

void World::openBorderTowns(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l.empty() || l[0] == '#' || c.size() < 5 || c[0] == "on_map") continue;
        double x, y;
        project(chart, std::strtod(c[1].c_str(), nullptr), std::strtod(c[2].c_str(), nullptr), x, y);
        for (auto& p : places) if (p.name == c[0] && std::hypot(double(p.x) - x, double(p.y) - y) < 5000) for (auto& k : countries) if (k.name == c[4]) p.owner = k.id, p.name = c[3];
    }
}

bool World::famous(double x, double y, double margin) const {
    for (auto* all : {&landmarks, &grounds}) for (auto& b : *all) if (const double dx = x - b.x, dy = y - b.y; !b.bridge && std::fabs(dx) < 1000 && std::fabs(dy) < 1000) {
        const double c = std::cos(b.turn), s = std::sin(b.turn);
        if (std::fabs(dx * c + dy * s) < b.length / 2 + margin && std::fabs(dy * c - dx * s) < b.depth / 2 + margin) return true;
    }
    return false;
}

void World::openLandmarks(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l[0] == '#' || c.size() < 11 || (c[0] != "building" && c[0] != "bridge" && c[0] != "ground") || landmarks.size() >= 65536) continue;
        auto num = [&](size_t i) { return std::strtof(c[i].c_str(), nullptr); };
        Landmark o;
        o.bridge = c[0] == "bridge", o.name = c[1], o.model = c[2];
        project(chart, std::strtod(c[3].c_str(), nullptr), std::strtod(c[4].c_str(), nullptr), o.x, o.y);
        o.turn = num(5) * 3.14159265f / 180, o.clear = num(6), o.length = num(7), o.depth = num(8), o.height = num(9), o.spans = std::atoi(c[10].c_str());
        if (int a, b; c[0] == "building" && std::sscanf(c[10].c_str(), "%d..%d", &a, &b) == 2) o.spans = 0, o.from = a, o.to = b;
        (c[0] == "ground" ? grounds : landmarks).push_back(std::move(o));
    }
}

void World::openAreas(const std::string& path, const std::string& table) {
    std::ifstream f(path, std::ios::binary), t(table);
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    if (b.size() < 20 || std::memcmp(b.data(), "WW2AREA1", 8) || !t) return;
    Reader r{b.data() + 8, b.data() + b.size()};
    const auto side = r.get<uint32_t>(), z = r.get<uint32_t>();
    if (side != ownerSide || r.p + z > r.end) { fprintf(stderr, "%s does not fit the borders\n", path.c_str()); return; }
    std::vector<uint8_t> grid(size_t(side) * side);
    if (ZSTD_decompress(grid.data(), grid.size(), r.p, z) != grid.size()) { fprintf(stderr, "%s is damaged\n", path.c_str()); return; }
    r.p += z;
    // States that were gone by 1939 are countries too, with ids of their own.
    auto number = [&](const std::string& name) {
        uint8_t most = 0;
        for (auto& c : countries) { if (c.name == name) return c.id; most = std::max(most, c.id); }
        Country c{uint8_t(most + 1), 134, 122, 150, 0, 0, 0, name};
        if (name == "Austria") c.r = 176, c.g = 96, c.b = 84; else if (name == "Czechoslovakia") c.r = 112, c.g = 132, c.b = 168;
        countries.push_back(c);
        return c.id;
    };
    areas.assign(1, {});
    for (std::string l; std::getline(t, l);) {
        const auto c = columns(l);
        if (l.empty() || l[0] == '#' || c.size() < 3) continue;
        if (c[0] == "area") {
            for (size_t i = 2; i < c.size(); ++i) { int y = 0, m = 0, d = 0; std::sscanf(c[i].c_str(), "%d-%d-%d", &y, &m, &d); areaDays.push_back(calendar::dayOf(y, m, d)); }
            continue;
        }
        Area a{c[1], {}};
        for (size_t i = 2; i < c.size(); ++i) a.owners.push_back(number(c[i]));
        if (a.owners.size() != areaDays.size() || std::atoi(c[0].c_str()) != int(areas.size())) { fprintf(stderr, "%s: bad row %s\n", table.c_str(), c[0].c_str()); areas.clear(); return; }
        areas.push_back(std::move(a));
    }
    for (uint8_t& v : grid) if (v != 255 && v >= areas.size()) { fprintf(stderr, "%s and %s do not belong together\n", path.c_str(), table.c_str()); areas.clear(); return; }
    area_ = std::move(grid);
    for (auto& d : detail_) for (auto& q : d.squares) std::erase_if(q, [](const Segment& s) { return s.kind == Border; });      // the ones here know what they part
    std::vector<int32_t> pts;
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        const auto one = r.get<uint8_t>(), other = r.get<uint8_t>();
        const auto m = r.get<uint32_t>();
        if (r.p + size_t(m) * 8 > r.end || one >= areas.size() || other >= areas.size()) break;
        pts.resize(size_t(m) * 2);
        std::memcpy(pts.data(), r.p, size_t(m) * 8), r.p += size_t(m) * 8;
        addLine(Border, 0, pts, one, other);
    }
    // Where the names of those states stand: the widest place is good enough by the middle.
    for (auto& c : countries) if (c.reach <= 0) {
        double sx = 0, sy = 0, n = 0;
        for (size_t i = 0; i < area_.size(); i += 7) if (const uint8_t a = area_[i]; a && a != 255 && areas[a].owners[0] == c.id) sx += double(i % side), sy += double(i / side), ++n;
        if (n > 0) c.x = float(left + (sx / n + 0.5) * 1000), c.y = float(kY0 + (sy / n + 0.5) * 1000), c.reach = float(std::sqrt(n * 7) * 300);
    }
    setOwners(ownersOn(calendar::dayOf(1939, 9, 1)));                // the day europe.vec describes
    ownerChanges_ = 0;
}

std::vector<uint8_t> World::ownersOn(int day) const {
    std::vector<uint8_t> out(areas.size(), 0);
    for (size_t a = 1; a < areas.size(); ++a) for (size_t k = 0; k < areaDays.size(); ++k) if (!k || day >= areaDays[k]) out[a] = areas[a].owners[k];
    return out;
}

void World::setOwners(const std::vector<uint8_t>& byArea) {
    if (areas.empty() || byArea.size() != areas.size()) return;
    { std::lock_guard lock(areaMutex_); holders_ = std::make_shared<const std::vector<uint8_t>>(byArea); }
    for (uint32_t y = 0; y < ownerSide; ++y) for (uint32_t x = 0, from = 0, run = 0; x <= ownerSide; ++x) {
        const size_t i = size_t(y) * ownerSide + x;
        const uint8_t a = x < ownerSide ? area_[i] : 0;
        const bool other = a && a != 255 && owner[i] != byArea[a];
        if (other) owner[i] = byArea[a], from = run++ ? from : x;
        else if (run) renew(left + from * 1000.0 - 1000, kY0 + y * 1000.0 - 1000, left + x * 1000.0 + 1000, kY0 + y * 1000.0 + 2000), run = 0;
    }
    for (auto& e : earlier_) places[e.place].name = byArea[e.area] == areas[e.area].owners[0] ? e.then : e.now;
    ++ownerChanges_;
}

// Whose land it is by law makes the borders, and who holds it the colour and a border more, as on the globe.
void World::take(const std::vector<std::pair<uint16_t, uint16_t>>& now) {
    if (!globe || rows_.empty() || (now == taken_ && parts_)) return;
    taken_ = now;
    std::vector<uint8_t> held(globe->areas.size(), 0);
    std::vector<uint16_t> parts(held.size(), 0);
    for (size_t a = 1; a < held.size(); ++a) held[a] = number_[globe->areas[a].holder[era]];
    for (auto [a, r] : now) if (a < held.size() && r < number_.size() && number_[r]) held[a] = number_[r];
    for (size_t a = 1; a < held.size(); ++a) parts[a] = uint16_t(number_[globe->areas[a].owner[era]] << 8 | held[a]);
    const auto before = parts_;
    { std::lock_guard lock(areaMutex_); parts_ = std::make_shared<const std::vector<uint16_t>>(parts); }
    changed_[0] = ownerSide, changed_[1] = 0;
    for (uint32_t y = 0; y + 1 < rows_.size(); ++y) for (uint32_t k = rows_[y]; k < rows_[y + 1]; ++k) {
        const uint16_t a = runs_[k].area;
        if (before && (*before)[a] == parts[a]) continue;
        const uint32_t x0 = runs_[k].x, x1 = k + 1 < rows_[y + 1] ? runs_[k + 1].x : ownerSide;
        std::fill(owner.begin() + ptrdiff_t(size_t(y) * ownerSide + x0), owner.begin() + ptrdiff_t(size_t(y) * ownerSide + x1), held[a]);
        changed_[0] = std::min(changed_[0], y), changed_[1] = std::max(changed_[1], y + 1);
        if (before) renew(left + x0 * 1000.0 - 1000, kY0 + y * 1000.0 - 1000, left + x1 * 1000.0 + 1000, kY0 + y * 1000.0 + 2000);
    }
    for (auto& s : squares_) colour(s.x, s.y, s.holder);
    ++ownerChanges_;
}

// An army stands on squares, and not on lands: these have a holder of their own, whatever their land has.
void World::hold(std::vector<Square> now) {
    if (!parts_) return;
    auto before = [](const Square& a, const Square& b) { return std::tie(a.y, a.x) < std::tie(b.y, b.x); };
    std::sort(now.begin(), now.end(), before);
    now.erase(std::unique(now.begin(), now.end(), [](const Square& a, const Square& b) { return a.x == b.x && a.y == b.y; }), now.end());
    if (now == squares_) return;
    auto whole = [](const Square& a, const Square& b) { return std::tie(a.y, a.x, a.holder) < std::tie(b.y, b.x, b.holder); };
    changed_[0] = ownerSide, changed_[1] = 0;
    for (auto& s : squares_) if (!std::binary_search(now.begin(), now.end(), s, before)) colour(s.x, s.y, 0);
    for (auto& s : now) if (!std::binary_search(squares_.begin(), squares_.end(), s, whole)) colour(s.x, s.y, s.holder);
    squares_ = std::move(now), ++ownerChanges_;
}
void World::colour(uint32_t col, uint32_t row, uint16_t holder) {
    const uint32_t x0 = col * 8, y0 = row * 8;
    const uint8_t n = holder < number_.size() ? number_[holder] : uint8_t(0);
    if (x0 + 8 > ownerSide || y0 + 8 > ownerSide || y0 + 8 >= rows_.size()) return;
    bool other = false;
    for (uint32_t y = y0; y < y0 + 8; ++y) {
        uint32_t k = uint32_t(std::upper_bound(runs_.begin() + rows_[y], runs_.begin() + rows_[y + 1], x0, [](uint32_t x, auto& r) { return x < r.x; }) - runs_.begin());
        for (uint32_t x = x0; x < x0 + 8; ++x) {
            while (k < rows_[y + 1] && runs_[k].x <= x) ++k;
            const uint16_t a = k > rows_[y] ? runs_[k - 1].area : uint16_t(0);
            const uint8_t law = uint8_t((*parts_)[a] & 255), is = a && n ? n : law;                    // the sea stays the sea
            other |= std::exchange(owner[size_t(y) * ownerSide + x], is) != is;
        }
    }
    if (other) changed_[0] = std::min(changed_[0], y0), changed_[1] = std::max(changed_[1], y0 + 8);
}

void World::openEarlier(const std::string& path) {
    std::ifstream f(path);
    std::vector<uint32_t> at(places.size());                    // they were sorted since
    for (uint32_t i = 0; i < places.size(); ++i) at[places[i].row] = i;
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l.empty() || l[0] == '#' || c.size() < 3) continue;
        const auto row = size_t(std::atoi(c[0].c_str())), i = row < at.size() ? size_t(at[row]) : places.size();
        if (i >= places.size() || places[i].name != c[1]) { fprintf(stderr, "%s belongs to other vectors\n", path.c_str()); earlier_.clear(); return; }
        if (const uint8_t a = areaAt(double(places[i].x), double(places[i].y)); a && a < areas.size()) earlier_.push_back({uint32_t(i), a, c[2], c[1]});
    }
}

namespace {
// A table with a head line; the rows as they are in the file.
std::vector<std::unordered_map<std::string, std::string>> rowsOf(const std::string& path) {
    std::ifstream f(path);
    std::vector<std::unordered_map<std::string, std::string>> out;
    std::vector<std::string> head;
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#') continue;
        auto c = columns(l);
        if (head.empty()) { head = c; continue; }
        out.emplace_back();
        for (size_t i = 0; i < head.size() && i < c.size(); ++i) out.back()[head[i]] = c[i];
    }
    return out;
}
std::vector<int32_t> pointsOf(const std::string& s) {               // "lon lat;lon lat", to decimetres of the chart
    std::vector<int32_t> out;
    const char* p = s.c_str();
    for (double lon, lat, x, y; *p;) {
        char* e;
        lon = std::strtod(p, &e);
        if (e == p) break;
        lat = std::strtod(e, &e), project(0, lon, lat, x, y), out.push_back(int32_t(std::lround(x * 10))), out.push_back(int32_t(std::lround(y * 10)));
        for (p = e; *p == ';' || *p == ' ';) ++p;
    }
    return out;
}
bool southOf(double lon, double lat) { return ball::charted(lon, lat) && !ball::european(lon, lat); }

// Lakes that were filled after 1939: data/world/newer_lakes.tsv. Read once, before the first tile.
struct Filled { double w, s, e, n, x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18; };
const std::vector<Filled>& filled() {
    static const std::vector<Filled> all = [] {
        std::vector<Filled> out;
        for (auto& r : rowsOf("data/world/newer_lakes.tsv")) if (std::atoi(r["filled"].c_str()) > 1939) {
            Filled f{std::strtod(r["west"].c_str(), nullptr), std::strtod(r["south"].c_str(), nullptr), std::strtod(r["east"].c_str(), nullptr), std::strtod(r["north"].c_str(), nullptr)};
            for (int k = 0; k <= 8; ++k) for (int m = 0; m <= 8; ++m) {
                double x, y;
                project(0, f.w + (f.e - f.w) * k / 8, f.s + (f.n - f.s) * m / 8, x, y);
                f.x0 = std::min(f.x0, x), f.x1 = std::max(f.x1, x), f.y0 = std::min(f.y0, y), f.y1 = std::max(f.y1, y);
            }
            out.push_back(f);
        }
        return out;
    }();
    return all;
}
}  // namespace

void World::southTowns() {
    if (!ball::southern) return;
    for (auto& r : rowsOf("data/world/towns.tsv")) {
        const double lon = std::strtod(r["lon"].c_str(), nullptr), lat = std::strtod(r["lat"].c_str(), nullptr);
        if (!southOf(lon, lat)) continue;
        double x, y;
        project(chart, lon, lat, x, y);
        Place p;
        p.x = float(x), p.y = float(y), p.name = r["name"], p.people = uint32_t(std::max(0, std::atoi(r["people_1939"].c_str()))), p.row = uint32_t(places.size());
        const std::string& what = r["what"];
        const int n = int(p.people), size = n >= 1000000 ? 1 : n >= 300000 ? 3 : n >= 100000 ? 4 : n >= 50000 ? 5 : n >= 20000 ? 6 : n >= 5000 ? 7 : 8;
        p.rank = uint8_t(what.find("port") != std::string::npos && size > 6 ? 6 : size);        // a harbour in the desert counts for more than its people
        const std::string& land = r["land"];
        p.capital = what.find("capital") != std::string::npos && (land == "EG" || land == "IQ" || land == "IR" || land == "SA");
        places.push_back(std::move(p));
    }
}

void World::openSouth(const std::string& dir) {
    globe = std::make_shared<Globe>();
    if (!globe->open(dir + "world.globe")) { globe.reset(), ball::southern = false; return; }
    if (!ball::southern || globe->south.empty() || ownerSide != 8192) { ball::southern = false; return; }
    // Whose: the land itself, if the chart has it as a country, else whoever holds it. One that has neither stays nobody's.
    std::vector<uint8_t> id(globe->realms.size(), 0);
    auto named = [&](const Realm& q) { for (auto& c : countries) if (c.name == q.name[1]) return c.id; return uint8_t(0); };
    for (size_t i = 1; i < id.size(); ++i) if (!(id[i] = named(globe->realms[i]))) id[i] = named(globe->realms[globe->realms[i].holder[1]]);
    std::vector<uint8_t> of(globe->areas.size(), 0);
    for (size_t a = 1; a < of.size(); ++a) of[a] = id[globe->areas[a].owner[1]];
    struct Sum { double x = 0, y = 0, n = 0; } sums[256];
    const size_t rows = globe->south.size() / ownerSide;
    for (size_t j = 0; j < rows; ++j) for (size_t i = 0; i < ownerSide; ++i) {
        const uint16_t a = globe->south[j * ownerSide + i];
        uint8_t& o = owner[j * ownerSide + i];
        if (a == 65535 || o != 255) continue;
        o = a < of.size() ? of[a] : uint8_t(0);
        auto& k = sums[o];
        k.x += double(i), k.y += double(j), ++k.n;
    }
    for (int k = 1; k < 255; ++k) if (sums[k].n > 0) southern_.push_back(uint8_t(k));
    // Names stand in the middle of the land, where it lies in the south and has no other.
    for (auto& c : countries) if (const auto& k = sums[c.id]; k.n > 0 && std::none_of(globe->realms.begin(), globe->realms.end(), [&](const Realm& q) { return q.name[1] == c.name && (q.id == "FR" || q.id == "IT" || q.id == "ES" || q.id == "GB" || q.id == "IR" || q.id == "TR"); }))
        c.x = float(left + (k.x / k.n + 0.5) * 1000), c.y = float(kY0 + (k.y / k.n + 0.5) * 1000), c.reach = float(std::sqrt(k.n) * 420);
    for (auto& l : globe->borders) {
        if (globe->areas[l.one].owner[1] == globe->areas[l.other].owner[1]) continue;
        std::vector<int32_t> pts;
        auto end = [&] { if (pts.size() > 2) addLine(Border, 0, pts, 0, 0); pts.clear(); };
        for (uint32_t i = 0; i < l.count; ++i) {
            const double lon = globe->points[2 * (l.first + i)] * 1e-6, lat = globe->points[2 * (l.first + i) + 1] * 1e-6;
            double x, y;
            project(chart, lon, lat, x, y);
            if (southOf(lon, lat)) pts.push_back(int32_t(x * 10)), pts.push_back(int32_t(y * 10));
            else end();
        }
        end();
    }
    for (auto& l : globe->rivers) if (l.one <= 5) {
        std::vector<int32_t> pts;
        auto end = [&] { if (pts.size() > 2) addLine(River, uint8_t(l.one), pts, 0, 0); pts.clear(); };
        for (uint32_t i = 0; i < l.count; ++i) {
            const double lon = globe->points[2 * (l.first + i)] * 1e-6, lat = globe->points[2 * (l.first + i) + 1] * 1e-6;
            double x, y;
            project(chart, lon, lat, x, y);
            if (southOf(lon, lat)) pts.push_back(int32_t(x * 10)), pts.push_back(int32_t(y * 10));
            else end();
        }
        end();
    }
    // What of a line lies in the south, to the kilometre: Europe's map has its own.
    auto within = [&](const std::vector<int32_t>& pts, auto&& add) {
        std::vector<int32_t> run;
        auto end = [&] { if (run.size() > 2) add(run); run.clear(); };
        for (size_t i = 0; i + 1 < pts.size(); i += 2) {
            const int steps = i ? std::max(1, int(std::hypot(double(pts[i]) - pts[i - 2], double(pts[i + 1]) - pts[i - 1]) / 1e4)) : 1;
            bool last = false;
            for (int k = i ? 1 : steps; k <= steps; ++k) {
                const double u = double(k) / steps, x = i ? pts[i - 2] + (double(pts[i]) - pts[i - 2]) * u : pts[i], y = i ? pts[i - 1] + (double(pts[i + 1]) - pts[i - 1]) * u : pts[i + 1];
                double lon, lat;
                unproject(x / 10, y / 10, lon, lat);
                const bool in = southOf(lon, lat);
                if (in && (run.empty() || k == steps)) run.push_back(int32_t(x)), run.push_back(int32_t(y));
                if (!in && !run.empty()) { run.push_back(int32_t(x)), run.push_back(int32_t(y)); end(); }
                last = in;
            }
            if (!last) end();
        }
        end();
    };
    for (auto& r : rowsOf("data/world/newer_lakes.tsv")) if (const std::string& way = r["river"]; way.size() > 2)      // the river through a lake that is not there yet
        within(pointsOf(way.substr(way.find(' ') + 1)), [&](const std::vector<int32_t>& pts) { addLine(River, uint8_t(std::atoi(way.c_str())), pts, 0, 0); });
    for (auto& r : rowsOf("data/world/rail.tsv")) {
        if (const int year = std::atoi(r["opened"].c_str()); year > 1939) continue;
        const bool narrow = std::atoi(r["gauge_mm"].c_str()) < 1300;
        within(pointsOf(r["points"]), [&](const std::vector<int32_t>& pts) {
            Line l;
            l.kind = Rail, l.width = narrow ? 1.0f : 1.4f, l.flags = narrow ? kNarrow : 0, l.id = uint32_t(rails_.size());
            for (int32_t v : pts) l.xy.push_back(v / 10.0);
            rails_.push_back(std::move(l)), addLine(Rail, narrow, pts, 0, 0);
        });
    }
    for (auto& r : rowsOf("data/world/roads.tsv")) {
        if (const int year = std::atoi(r["opened"].c_str()); year > 1939) continue;
        const std::string& s = r["surface"];
        const RoadClass c = s == "metalled" ? RoadClass::Main : s == "gravel" ? RoadClass::Secondary : RoadClass::Track;
        within(pointsOf(r["points"]), [&](const std::vector<int32_t>& pts) { addLine(Road, uint8_t(uint8_t(c) | uint8_t(s == "metalled" ? Surface::Asphalt : s == "gravel" ? Surface::Macadam : Surface::Dirt) << 3), pts, 0, 0); });
    }
    openBases("data/world/airfields.tsv");
    for (auto& r : rowsOf("data/world/ports.tsv")) {
        Base b;
        b.port = true, b.name = r["base"], b.size = std::clamp(std::atoi(r["size"].c_str()), 1, 5);
        if (const uint16_t q = globe->realm(r["land"])) b.nation = globe->realms[q].name[1];
        project(chart, std::strtod(r["lon"].c_str(), nullptr), std::strtod(r["lat"].c_str(), nullptr), b.x, b.y), bases.push_back(std::move(b));
    }
    std::erase_if(bases, [](const Base& b) { double lon, lat; unproject(b.x, b.y, lon, lat); return !ball::charted(lon, lat); });
    for (auto& p : places) if (!p.owner) if (const int x = int((p.x - left) / 1000), y = int((p.y - kY0) / 1000); x > 0 && y > 0 && x < 8191 && y < 8191)
        for (int d = 0; d < 9 && (!p.owner || p.owner == 255); ++d) p.owner = owner[size_t(y + d / 3 - 1) * ownerSide + size_t(x + d % 3 - 1)];
    ++ownerChanges_;
}

bool World::holdsLand(uint8_t country) const {
    if (std::find(southern_.begin(), southern_.end(), country) != southern_.end()) return true;
    std::lock_guard lock(areaMutex_);
    return !holders_ || std::find(holders_->begin() + 1, holders_->end(), country) != holders_->end();
}

uint8_t World::areaAt(double x, double y) const {
    const double u = (x - left) / 1000, v = (y - kY0) / 1000;
    return area_.empty() || u < 0 || v < 0 || u >= ownerSide || v >= ownerSide ? 0 : area_[size_t(v) * ownerSide + size_t(u)];
}

uint8_t World::region(double x, double y) const {
    double lon, lat;
    unproject(x, y, lon, lat);
    // Whose land it is; on a coast and on small islands, of the nearest that is somebody's.
    uint8_t whose = 0;
    for (int ring = 0; ring < 7 && !whose && ownerSide; ++ring) for (int j = -ring; j <= ring && !whose; ++j) for (int i = -ring; i <= ring && !whose; ++i) {
        if (std::max(std::abs(i), std::abs(j)) != ring) continue;
        const double u = (x - left) / 1000 + i, v = (y - kY0) / 1000 + j;
        if (u >= 0 && v >= 0 && u < ownerSide && v < ownerSide) {
            const size_t at = size_t(v) * ownerSide + size_t(u);          // as of 1 September 1939, whoever has it now: houses do not change hands
            if (const uint8_t o = area_.empty() || !area_[at] || area_[at] == 255 ? owner[at] : areas[area_[at]].owners.back(); o != 255) whose = o;
        }
    }
    float mean = -1e9f;                                         // height of the country around, only if asked for
    for (size_t k = 0; k < regions.size(); ++k) {
        const Region& r = regions[k];
        if (lon < r.west || lon >= r.east || lat < r.south || lat >= r.north) continue;
        if (!r.countries.empty() && std::find(r.countries.begin(), r.countries.end(), whose) == r.countries.end()) continue;
        if (r.above > -500) {
            if (mean < -1e8f) { mean = 0; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) mean += height(x + i * 3000, y + j * 3000) / 9; }
            if (mean < r.above) continue;
        }
        return uint8_t(k);
    }
    return 0;
}

float World::share(int from, int to) const {
    return calendar::share(day_, from, to);
}

uint8_t World::quarter(int day) const {
    if (day == kShown) return quarter_;
    const calendar::Date d = calendar::dateOf(std::clamp(day, -3000, 5000));
    if (chart) return uint8_t(std::clamp((d.year - 1933) * 4 + (d.month - 1) / 3 + 1, 1, 254));
    const int last = (1939 - 1933) * 4 + 3, q = std::clamp((d.year - 1933) * 4 + (d.month - 1) / 3 + 1, 0, last);      // later ones are not on the map
    return q == last ? uint8_t(255) : uint8_t(q);
}

void World::setDay(int day) {
    if (day == day_) return;
    std::vector<int> before;
    for (auto& f : forts) before.push_back(int(built(f) * 12));
    const uint8_t old = quarter_;
    const int was = day_;
    day_ = day, quarter_ = quarter(day);
    bool other = quarter_ != old;                               // bridges are made anew
    for (auto& w : works) if (const bool was = w.built > 0; was != (w.from <= day)) for (auto& y : plainYards(w)) renew(w.x + y.x - 2100, w.y + y.y - 2100, w.x + y.x + 2100, w.y + y.y + 2100);        // begun
    for (auto& w : works) { const float was = w.built; w.built = w.from < -90000 ? 1.0f : day >= w.to ? 1.0f : day < w.from ? 0.0f : float(day - w.from + 1) / float(std::max(1, w.to - w.from)); other |= int(was * 8) != int(w.built * 8); }
    if (other) ++bridgeChanges_;
    for (auto& l : landmarks) if (const auto on = [&](int d) { return d >= l.from && d < l.to; }; on(was) != on(day)) renew(l.x - l.length, l.y - l.length, l.x + l.length, l.y + l.length);        // put up, moved or pulled down
    for (size_t i = 0; i < forts.size(); ++i) if (int(built(forts[i]) * 12) != before[i]) {
        const Fort& f = forts[i];
        const double wide = 1000 * double(f.width) + 500;
        for (size_t k = 0; k + 1 < f.xy.size(); k += 2) {       // piece by piece: a line may run round half a country
            const size_t q = k + 3 < f.xy.size() ? k + 2 : k;
            renew(std::min(f.xy[k], f.xy[q]) - wide, std::min(f.xy[k + 1], f.xy[q + 1]) - wide, std::max(f.xy[k], f.xy[q]) + wide, std::max(f.xy[k + 1], f.xy[q + 1]) + wide);
        }
    }
    if (quarter_ == old) return;
    std::vector<Dated> roads;
    { std::lock_guard lock(netMutex_); roads = dated_; }        // a square read later is drawn by the new quarter
    for (auto& r : roads) if (stands(r.opened) != (!r.opened || r.opened <= old)) renew(r.x0 - 100, r.y0 - 100, r.x1 + 100, r.y1 + 100);
}

void World::renew(double x0, double y0, double x1, double y1) {
    for (int l = 0; l <= kRenewed; ++l) {
        const double side = tileSize(l), wide = side / 16;      // what lies a little outside is drawn at its edge
        const int n = 1 << l;
        const auto i0 = int(std::max(0.0, std::floor((x0 - wide - left) / side))), i1 = int(std::min(n - 1.0, std::floor((x1 + wide - left) / side)));
        const auto j0 = int(std::max(0.0, std::floor((y0 - wide - kY0) / side))), j1 = int(std::min(n - 1.0, std::floor((y1 + wide - kY0) / side)));
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) renewed_[((size_t(1) << 2 * l) - 1) / 3 + (size_t(j) << l) + size_t(i)].fetch_add(1, std::memory_order_release);
    }
}

void World::openForts(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#' || l.starts_with("name\t")) continue;
        const auto c = columns(l);
        if (c.size() < 8) continue;
        Fort o;
        o.name = c[0], o.nation = c[1];
        o.kind = c[2] == "line" ? Fort::Line : c[2] == "area" ? Fort::Area : Fort::Work;
        o.width = std::strtof(c[3].c_str(), nullptr), o.strength = std::strtof(c[4].c_str(), nullptr), o.doubt = std::strtof(c[6].c_str(), nullptr);
        if (c.size() > 10) calendar::span(c[10], o.from, o.to);
        o.state = c[5] == "ready" ? Fort::Ready : c[5] == "partly" ? Fort::Partly : c[5] == "disarmed" ? Fort::Disarmed : Fort::Old;
        const char* p = c[7].c_str();
        for (;;) {
            char* e;
            double lon = std::strtod(p, &e), lat = std::strtod(e, &e), x, y;
            if (e == p) break;
            project(chart, lon, lat, x, y), o.xy.push_back(x), o.xy.push_back(y);
            p = *e == ';' ? e + 1 : e;
            if (!*p) break;
        }
        if (!o.xy.empty()) forts.push_back(std::move(o));
    }
}

Look World::look(double x, double y) const {
    if (!landSide) return {};
    auto at = [&](double v) { return size_t(std::clamp(int(v / kRoot * landSide), 0, int(landSide) - 1)); };
    const size_t i = at(y - kY0) * landSide + at(x - left);
    return {land[i], land[i + size_t(landSide) * landSide]};
}

std::shared_ptr<const Chunk> World::chunk(int level, int64_t x, int64_t y) const {
    static const auto none = std::make_shared<const Chunk>();
    if (!net_.count || x < 0 || y < 0 || x >= (1 << level) || y >= (1 << level)) return none;
    uint64_t k = key(level, uint32_t(x), uint32_t(y));
    {
        std::unique_lock lock(netMutex_);
        for (;;) {
            if (auto it = netCache_.find(k); it != netCache_.end()) {
                netOrder_.splice(netOrder_.begin(), netOrder_, it->second.second);
                return it->second.first;
            }
            if (std::find(netComing_.begin(), netComing_.end(), k) == netComing_.end()) break;
            netCame_.wait(lock);                        // another thread has it in hand: neighbouring tiles ask for the same square at once, and one may be of megabytes
        }
        netComing_.push_back(k);
    }
    struct Done { const World& w; uint64_t k; ~Done() { { std::lock_guard l(w.netMutex_); std::erase(w.netComing_, k); } w.netCame_.notify_all(); } } done{*this, k};
    auto* e = std::lower_bound(net_.entries, net_.entries + net_.count, k, [](const NetEntry& a, uint64_t v) { return a.key < v; });
    if (e == net_.entries + net_.count || e->key != k) return none;
    thread_local std::vector<uint8_t> room;
    const uint8_t* bytes = net_.file->read(e->offset, e->size, room);
    if (!bytes) return none;
    auto c = std::make_shared<Chunk>();
    const double side = tileSize(level);
    if (!decodeChunk(bytes, e->size, e->raw, left + double(x) * side, kY0 + double(y) * side, *c)) return none;
    for (auto& l : c->lines) if (l.kind == Road && l.cls == uint8_t(RoadClass::Highway)) l.opened = l.town, l.town = 0;
    else if (l.kind == Road && l.town > 7) l.opened = uint8_t((l.town >> 3) + 20), l.town &= 7;          // a road made in the war, on a further chart: quarters after the last of 1937
    for (auto& o : c->crossings) if (o.cls == uint8_t(RoadClass::Highway) && o.kind != CrossingKind::RailBridge) {
        double best = 40;
        for (auto& l : c->lines) if (l.kind == Road && l.cls == uint8_t(RoadClass::Highway)) if (const double d = distance(l, o.x, o.y); d < best) best = d, o.opened = l.opened;
    }
    if (!tunnels_.empty()) sink(*c);
    if (!mends_.empty()) mend(level, left + double(x) * side, kY0 + double(y) * side, *c);
    std::lock_guard lock(netMutex_);
    if (std::find(datedOf_.begin(), datedOf_.end(), k) == datedOf_.end()) {
        const size_t before = dated_.size();
        for (auto& l : c->lines) if (l.opened && l.kind == Road && l.size()) {
            Dated r{l.opened, 1e18, 1e18, -1e18, -1e18};
            for (size_t i = 0; i < l.size(); ++i) r.x0 = std::min(r.x0, l.xy[2 * i]), r.x1 = std::max(r.x1, l.xy[2 * i]), r.y0 = std::min(r.y0, l.xy[2 * i + 1]), r.y1 = std::max(r.y1, l.xy[2 * i + 1]);
            dated_.push_back(r);
        }
        if (dated_.size() != before) datedOf_.push_back(k);
    }
    if (!netCache_.count(k)) {
        netOrder_.push_front(k);
        netCache_[k] = {c, netOrder_.begin()};
        if (netCache_.size() > 128) netCache_.erase(netOrder_.back()), netOrder_.pop_back();
    }
    return c;
}

template <class F> void World::chunks(double x0, double y0, double x1, double y1, F f) const {
    const double side = tileSize(kNetLevels[0]);
    for (auto y = int64_t(std::floor((y0 - kY0) / side)); y <= int64_t(std::floor((y1 - kY0) / side)); ++y)
        for (auto x = int64_t(std::floor((x0 - left) / side)); x <= int64_t(std::floor((x1 - left) / side)); ++x) f(*chunk(kNetLevels[0], x, y));
}
namespace {
// Does any piece of the line touch the box? (By the bounds of each piece.)
bool touches(const Line& l, double x0, double y0, double x1, double y1) {
    for (size_t i = 0; i + 1 < l.size(); ++i) {
        auto* p = &l.xy[2 * i];
        if (std::max(p[0], p[2]) >= x0 && std::min(p[0], p[2]) <= x1 && std::max(p[1], p[3]) >= y0 && std::min(p[1], p[3]) <= y1) return true;
    }
    return false;
}
}  // namespace
std::vector<Line> World::roads(double x0, double y0, double x1, double y1, RoadClass least, int day) const {
    const uint8_t open = quarter(day);
    std::vector<Line> out;
    chunks(x0, y0, x1, y1, [&](const Chunk& c) { for (auto& l : c.lines) if (l.kind == Road && l.cls <= uint8_t(least) && l.opened <= open && touches(l, x0, y0, x1, y1)) out.push_back(l); });
    return out;
}
std::vector<Line> World::rivers(double x0, double y0, double x1, double y1, float narrowest) const {
    std::vector<Line> out;
    chunks(x0, y0, x1, y1, [&](const Chunk& c) { for (auto& l : c.lines) if (l.kind == River && l.width >= narrowest && touches(l, x0, y0, x1, y1)) out.push_back(l); });
    return out;
}
std::vector<Line> World::railBeds(double x0, double y0, double x1, double y1) const {
    std::vector<Line> out;
    chunks(x0, y0, x1, y1, [&](const Chunk& c) { for (auto& l : c.lines) if (l.kind == Rail && touches(l, x0, y0, x1, y1)) out.push_back(l); });
    return out;
}
std::vector<Crossing> World::crossings(double x0, double y0, double x1, double y1) const {
    std::vector<Crossing> out;
    chunks(x0, y0, x1, y1, [&](const Chunk& c) { for (auto& o : c.crossings) if (o.x >= x0 && o.x <= x1 && o.y >= y0 && o.y <= y1) out.push_back(o); });
    return out;
}
std::vector<Site> World::sites(double x0, double y0, double x1, double y1) const {
    std::vector<Site> out;
    chunks(x0, y0, x1, y1, [&](const Chunk& c) { for (auto& s : c.sites) if (s.x >= x0 && s.x <= x1 && s.y >= y0 && s.y <= y1) out.push_back(s); });
    return out;
}
std::vector<Line> World::rails() const { return rails_; }

float World::height(double x, double y) const {
    const double cell = tileSize(leaf_) / kCells, u = (x - left) / cell, v = (y - kY0) / cell;
    auto i = int64_t(std::floor(u)), j = int64_t(std::floor(v));
    auto l = leafAt(floorDiv(i, kCells), floorDiv(j, kCells));
    if (!l) return 0;
    const uint16_t* p = &l->height[size_t(j - floorDiv(j, kCells) * kCells + 1) * kHeightN + size_t(i - floorDiv(i, kCells) * kCells + 1)];
    const auto fx = float(u - double(i)), fy = float(v - double(j));
    float a = p[0] + (p[1] - p[0]) * fx, b = p[kHeightN] + (p[kHeightN + 1] - p[kHeightN]) * fx;
    return (a + (b - a) * fy) * kHeightScale + kHeightBase;
}
Cover World::cover(double x, double y) const {
    if (const int k = patches_.empty() ? -1 : shoreAt(x, y); k >= 0) return Cover(k);
    const double u = (x - left) / tileSize(leaf_), v = (y - kY0) / tileSize(leaf_);
    auto l = leafAt(int64_t(std::floor(u)), int64_t(std::floor(v)));
    if (!l) return Water;
    int i = int((u - std::floor(u)) * l->n), j = int((v - std::floor(v)) * l->n);
    return Cover(l->pair[size_t(j + 1) * size_t(l->n + 2) + size_t(i + 1)] & 15);
}

void World::addLine(uint8_t kind, uint8_t rank, const std::vector<int32_t>& pts, uint16_t one, uint16_t other) {
    const auto m = uint32_t(pts.size() / 2);
    for (auto& d : detail_) {
        double side = tileSize(d.level) * 10;
        for (uint32_t i = 0, j = 1; j < m; ++j) {
            double dx = double(pts[2 * j]) - pts[2 * i], dy = double(pts[2 * j + 1]) - pts[2 * i + 1];
            if (j + 1 < m && dx * dx + dy * dy < d.thin * d.thin * 100) continue;
            Segment s{pts[2 * i], pts[2 * i + 1], pts[2 * j], pts[2 * j + 1], kind, rank, one, other};
            auto at = [&](double v, double o) { return std::clamp(int((v - o * 10) / side), 0, (1 << d.level) - 1); };
            int x0 = at(std::min(s.x0, s.x1), left), x1 = at(std::max(s.x0, s.x1), left);
            int y0 = at(std::min(s.y0, s.y1), kY0), y1 = at(std::max(s.y0, s.y1), kY0);
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) d.squares[size_t(y) << d.level | size_t(x)].push_back(s);
            i = j;
        }
    }
}

void World::readLines(Reader& r, int32_t shift) {
    std::vector<int32_t> pts;
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        auto kind = r.get<uint8_t>(), rank = r.get<uint8_t>();
        auto m = r.get<uint32_t>();
        if (r.p + size_t(m) * 8 > r.end) { r.p = r.end + 1; break; }
        pts.resize(size_t(m) * 2);
        std::memcpy(pts.data(), r.p, size_t(m) * 8), r.p += size_t(m) * 8;
        if (shift) for (size_t i = 0; i < pts.size(); i += 2) pts[i] += shift;
        if (kind == Rail) {
            Line l;
            l.kind = Rail, l.width = rank ? 1.0f : 1.4f, l.flags = rank ? kNarrow : 0, l.id = uint32_t(rails_.size());
            for (int32_t v : pts) l.xy.push_back(v / 10.0);
            rails_.push_back(std::move(l));
        }
        addLine(kind, rank, pts, 0, 0);
    }
}

bool World::readVectors(const std::string& path, std::string& error) {
    const std::vector<uint8_t> b = readWhole(path);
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
        p.row = uint32_t(places.size());
        places.push_back(std::move(p));
    }
    southTowns();
    std::stable_sort(places.begin(), places.end(), [](const Place& a, const Place& b) {
        int ra = a.capital ? -1 : a.rank, rb = b.capital ? -1 : b.rank;
        return ra != rb ? ra < rb : a.people > b.people;
    });
    add(b.data(), b.size());
    for (auto& d : detail_) d.squares.resize(size_t(1) << (2 * d.level));
    readLines(r);
    // Railways whose licence asks for sharing alike are kept in files of their own.
    const auto slash = path.rfind('/');
    for (const char* name : {"rail-odbl.lin", "rail-bysa.lin", "rail-gaps.lin", "rail-africa.lin", "rail-missing.lin"}) {
        std::ifstream g((slash == std::string::npos ? "" : path.substr(0, slash + 1)) + name, std::ios::binary);
        std::vector<uint8_t> more((std::istreambuf_iterator<char>(g)), {});
        if (more.size() < 12 || std::memcmp(more.data(), "WW2LIN1", 8)) continue;
        add(more.data(), more.size());
        Reader q{more.data() + 8, more.data() + more.size()};
        readLines(q);
        if (!q.ok()) { error = std::string(name) + " is cut short"; return false; }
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
    for (auto [all, n] : {std::pair{south_, southCount_}, std::pair{entries_, count_}}) {
        auto* e = std::lower_bound(all, all + n, k, [](const Entry& a, uint64_t v) { return a.key < v; });
        if (e != all + n && e->key == k) return e;
    }
    return nullptr;
}
// On a chart whose fineness changes from block to block: the next stored tile over this one, if nothing finer than that is stored there at all. If something is,
// the tile is missing because it is sea.
const Entry* World::coarser(int level, int64_t x, int64_t y) const {
    for (int up = 1; up <= level; ++up) if (const Entry* e = find(level - up, x >> up, y >> up)) {
        for (int k = 0; k < 4; ++k) if (find(level - up + 1, (x >> up) * 2 + (k & 1), (y >> up) * 2 + (k >> 1))) return nullptr;
        return e;
    }
    return nullptr;
}
// A tile of `level` out of a coarser one: heights by a smooth curve through its samples, cover read a little to one side so that its cells do not show as steps.
void World::finer(const Entry* e, int level, int64_t x, int64_t y, Leaf& o) const {
    thread_local Leaf l;
    decode(e, l);
    const int up = level - int(e->key >> 48), s = 1 << up;
    const int64_t gx = (x & (s - 1)) * kCells, gy = (y & (s - 1)) * kCells;             // samples of `level` from the corner of the stored tile
    thread_local std::vector<std::array<float, 4>> w;               // over the open sea the next stored tile may be many levels up
    w.resize(size_t(s));
    for (size_t f = 0; f < size_t(s); ++f) {
        const float t = float(f) / float(s), t2 = t * t, t3 = t2 * t;
        w[f][0] = 0.5f * (-t3 + 2 * t2 - t), w[f][1] = 0.5f * (3 * t3 - 5 * t2 + 2), w[f][2] = 0.5f * (-3 * t3 + 4 * t2 + t), w[f][3] = 0.5f * (t3 - t2);
    }
    auto from = [&](int64_t j, int64_t i) { return float(l.height[size_t(std::clamp<int64_t>(j + 1, 0, kHeightN - 1)) * kHeightN + size_t(std::clamp<int64_t>(i + 1, 0, kHeightN - 1))]); };
    for (int j = 0; j < kHeightN; ++j) for (int i = 0; i < kHeightN; ++i) {
        const int64_t u = gx + i - 1, v = gy + j - 1, a = floorDiv(u, s), b = floorDiv(v, s);
        const auto &p = w[size_t(u - a * s)], &q = w[size_t(v - b * s)];
        float h = 0, lo = 65535, hi = 0;
        for (int n = 0; n < 4; ++n) for (int m = 0; m < 4; ++m) {
            const float k = from(b + n - 1, a + m - 1);
            h += k * p[m] * q[n];
            if ((n == 1 || n == 2) && (m == 1 || m == 2)) lo = std::min(lo, k), hi = std::max(hi, k);
        }
        o.height[size_t(j) * kHeightN + size_t(i)] = lo == hi ? uint16_t(lo) : uint16_t(std::clamp(h, lo - 200, hi + 200) + 0.5f);       // the sea stays flat; a curve goes 20 m past its points at most
    }
    const int n = kCells, N = l.n + 2;
    o.n = n, o.pair.resize(size_t(n + 2) * size_t(n + 2)), o.frac.resize(o.pair.size());
    const double k = double(l.n) / double(s) / n;                    // of its cells to one of ours
    for (int j = 0; j < n + 2; ++j) for (int i = 0; i < n + 2; ++i) {
        const double px = (double(gx + i) - 0.5) * k, py = (double(gy + j) - 0.5) * k;           // in its cells
        const double wx = px + double(e->key & 0xffffff) * l.n, wy = py + double(e->key >> 24 & 0xffffff) * l.n;
        const double qx = px + 0.36 * noise(wx / 1.7, wy / 1.7, 61) + 0.14 * noise(wx / 0.6, wy / 0.6, 62), qy = py + 0.36 * noise(wx / 1.7, wy / 1.7, 63) + 0.14 * noise(wx / 0.6, wy / 0.6, 64);
        const size_t at = size_t(std::clamp(int(std::floor(qy)) + 1, 0, N - 1)) * size_t(N) + size_t(std::clamp(int(std::floor(qx)) + 1, 0, N - 1)), to = size_t(j) * size_t(n + 2) + size_t(i);
        o.pair[to] = l.pair[at], o.frac[to] = l.frac[at];
    }
}
const Entry* World::above(int64_t x, int64_t y) const {
    const Entry* e = south_ && x >= 0 && y >= 0 ? find(leaf_ - 1, x >> 1, y >> 1) : nullptr;
    return e >= south_ && e < south_ + southCount_ ? e : nullptr;
}

void World::decode(const Entry* e, Leaf& o) const {
    thread_local std::vector<uint8_t> room;
    const uint8_t* bytes = (e >= south_ && e < south_ + southCount_ ? *southFile_ : *file_).read(e->offset, size_t(e->heightSize) + e->coverSize, room);
    if (!bytes || !decodeHeights(bytes, e->heightSize, o.height, kHeightN)) std::fill(std::begin(o.height), std::end(o.height), kSea);      // cannot be had: sea
    o.n = e->coverN - 2;
    size_t cells = size_t(e->coverN) * e->coverN;
    thread_local std::vector<uint8_t> raw;
    raw.resize(cells * 2);
    if (bytes) ZSTD_decompress(raw.data(), raw.size(), bytes + e->heightSize, e->coverSize);
    else std::fill(raw.begin(), raw.end(), uint8_t(0));
    o.pair.assign(raw.begin(), raw.begin() + ptrdiff_t(cells));
    o.frac.assign(raw.begin() + ptrdiff_t(cells), raw.end());
    if (bytes && (!dryBeds_.empty() || !floods_.empty())) turnRivers(e, o);
    if (!bytes || e < south_ || e >= south_ + southCount_) return;
    const int level = int(e->key >> 48), n = o.n, N = n + 2;
    const double side = tileSize(level), x0 = left + double(e->key & 0xffffff) * side, y0 = kY0 + double(e->key >> 24 & 0xffffff) * side, cell = side / n;
    for (const Filled& f : filled()) {
        const int i0 = std::max(0, int((f.x0 - x0) / cell)), i1 = std::min(N - 1, int((f.x1 - x0) / cell) + 2), j0 = std::max(0, int((f.y0 - y0) / cell)), j1 = std::min(N - 1, int((f.y1 - y0) / cell) + 2);
        if (f.x1 < x0 - cell || f.y1 < y0 - cell) continue;
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
            uint8_t& p = o.pair[size_t(j) * size_t(N) + size_t(i)];
            if ((p & 15) != Water && (p >> 4) != Water) continue;
            double lon, lat;
            unproject(x0 + (i - 0.5) * cell, y0 + (j - 0.5) * cell, lon, lat);
            if (lon < f.w || lon > f.e || lat < f.s || lat > f.n) continue;
            const int a = (p & 15) == Water ? int(Bare) : p & 15, b = (p >> 4) == Water ? int(Bare) : p >> 4;
            p = uint8_t(a | b << 4);
        }
    }
}

// Rivers that ran elsewhere on this day. Along a dry bed what is water today is sand; and where the new one went, water and marsh lie over the fields as far as the ground was low
// (asia.wet, tools/map/chart_flood.py): the Yellow River in Honan and Anhwei from 1938 to 1947.
void World::turnRivers(const Entry* e, Leaf& o) const {
    const int level = int(e->key >> 48), n = o.n, N = n + 2;
    const double side = tileSize(level), X = left + double(e->key & 0xffffff) * side, Y = kY0 + double(e->key >> 24 & 0xffffff) * side, cell = side / n;
    constexpr double kBeside = 3500;
    for (auto& c : dryBeds_) {
        if (c.x1 + kBeside < X - cell || c.y1 + kBeside < Y - cell || c.x0 - kBeside > X + side + cell || c.y0 - kBeside > Y + side + cell) continue;
        for (size_t k = 0; k + 3 < c.xy.size(); k += 2) {
            const double ax = c.xy[k], ay = c.xy[k + 1], dx = c.xy[k + 2] - ax, dy = c.xy[k + 3] - ay, l = std::max(1.0, dx * dx + dy * dy);
            const int i0 = std::max(0, int((std::min(ax, ax + dx) - kBeside - X) / cell)), i1 = std::min(N - 1, int((std::max(ax, ax + dx) + kBeside - X) / cell) + 1);
            const int j0 = std::max(0, int((std::min(ay, ay + dy) - kBeside - Y) / cell)), j1 = std::min(N - 1, int((std::max(ay, ay + dy) + kBeside - Y) / cell) + 1);
            for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
                uint8_t& p = o.pair[size_t(j) * size_t(N) + size_t(i)];
                if ((p & 15) != Water && p >> 4 != Water) continue;
                const double px = X + (i - 0.5) * cell - ax, py = Y + (j - 0.5) * cell - ay, t = std::clamp((px * dx + py * dy) / l, 0.0, 1.0);
                if (std::hypot(px - t * dx, py - t * dy) > kBeside) continue;
                const size_t h = size_t(std::clamp((j - 1) * kCells / n + 1, 0, kHeightN - 1)) * kHeightN + size_t(std::clamp((i - 1) * kCells / n + 1, 0, kHeightN - 1));
                if (o.height[h] > kSea + 1) p = uint8_t(((p & 15) == Water ? int(Bare) : p & 15) | ((p >> 4) == Water ? int(Bare) : p >> 4) << 4);        // the sea before its mouth stays
            }
        }
    }
    for (auto& f : floods_) {
        const double x1 = f.x0 + f.cell * f.w, y1 = f.y0 + f.cell * f.h;
        if (x1 < X - cell || y1 < Y - cell || f.x0 > X + side + cell || f.y0 > Y + side + cell) continue;
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) {
            const double x = X + (i - 0.5) * cell, y = Y + (j - 0.5) * cell, u = (x - f.x0) / f.cell - 0.5, v = (y - f.y0) / f.cell - 0.5;
            const int a = int(std::floor(u)), b = int(std::floor(v));
            if (a < 0 || b < 0 || a + 1 >= f.w || b + 1 >= f.h) continue;
            const uint8_t* q = &f.wet[size_t(b) * size_t(f.w) + size_t(a)];
            const auto s = float(u - a), t = float(v - b);
            float wet = (q[0] * (1 - s) + q[1] * s) * (1 - t) + (q[f.w] * (1 - s) + q[f.w + 1] * s) * t;
            if (wet < 80) continue;
            const double kx = (x - left) / 1000, ky = (y - kY0) / 1000;                                                // kilometres
            wet += 7 * noise(kx / 1.9, ky / 1.9, 72) + 6 * noise(kx / 0.5, ky / 0.5, 73) + float(f.season);
            const size_t at = size_t(j) * size_t(N) + size_t(i);
            uint8_t& p = o.pair[at];
            if ((p & 15) == Built && wet < 160) continue;                                                          // villages stand on their mounds
            if (wet >= 128) p = Water, o.frac[at] = 0;
            else if (wet >= 96 && (p & 15) != Water) p = Wetland | (noise(kx / 0.8, ky / 0.8, 74) > 0.25f ? int(Crop) : int(Wetland)) << 4, o.frac[at] = (p >> 4) == Crop ? uint8_t(150) : uint8_t(0);
        }
    }
}

std::shared_ptr<const World::Leaf> World::leafAt(int64_t x, int64_t y) const {
    auto* e = find(leaf_, x, y);
    const Entry* up = e ? nullptr : mixed_ ? coarser(leaf_, x, y) : above(x, y);
    if (!e && !up) return nullptr;
    const uint64_t name = key(leaf_, uint32_t(x), uint32_t(y));
    {
        std::lock_guard lock(mutex_);
        if (auto it = cache_.find(name); it != cache_.end()) {
            order_.splice(order_.begin(), order_, it->second.second);
            return it->second.first;
        }
    }
    auto leaf = std::make_shared<Leaf>();
    if (e) decode(e, *leaf);
    else if (mixed_) finer(up, leaf_, x, y, *leaf);
    else {                                                      // a quarter of the coarser tile: heights between its samples, its cover as it is
        thread_local Leaf l;
        decode(up, l);
        const int qx = int(x & 1), qy = int(y & 1), n = l.n / 2, N = l.n + 2;
        for (int j = 0; j < kHeightN; ++j) for (int i = 0; i < kHeightN; ++i) {
            const int u = i + 1 + qx * kCells, v = j + 1 + qy * kCells, a = u >> 1, b = v >> 1;       // in half samples from the parent's first
            const uint16_t* p = &l.height[size_t(b) * kHeightN + size_t(a)];
            const int right = u & 1, top = v & 1 ? kHeightN : 0;
            leaf->height[size_t(j) * kHeightN + size_t(i)] = uint16_t((p[0] + p[right] + p[top] + p[top + right] + 2) / 4);
        }
        leaf->n = n;
        leaf->pair.resize(size_t(n + 2) * size_t(n + 2)), leaf->frac.resize(leaf->pair.size());
        for (int j = 0; j < n + 2; ++j) {
            const size_t from = size_t(j + qy * n) * size_t(N) + size_t(qx * n), to = size_t(j) * size_t(n + 2);
            std::memcpy(&leaf->pair[to], &l.pair[from], size_t(n + 2)), std::memcpy(&leaf->frac[to], &l.frac[from], size_t(n + 2));
        }
    }
    std::lock_guard lock(mutex_);
    if (!cache_.count(name)) {
        order_.push_front(name);
        cache_[name] = {leaf, order_.begin()};
        if (cache_.size() > 96) cache_.erase(order_.back()), order_.pop_back();
    }
    return leaf;
}

// A stored tile. Leaf tiles keep cover twice as fine as their heights; four cells are merged into one here, and the
// border needs a second ring of fine cells, which only the neighbours have.
void World::stored(const Entry* e, int level, uint32_t tx, uint32_t ty, Tile& t) {
    if (level != leaf_) {
        thread_local Leaf l;
        if (const int have = int(e->key >> 48); have < level) finer(e, level, tx, ty, l); else decode(e, l);
        std::memcpy(t.height, l.height, sizeof t.height);
        if (l.n == kCells) {
            for (size_t i = 0; i < l.pair.size() && i < size_t(kCoverN) * kCoverN; ++i) t.cover[2 * i] = l.pair[i], t.cover[2 * i + 1] = l.frac[i];
            return;
        }
        // The finest tiles of the south, drawn from a little further off: four of their cells to one, and at the border the nearest there are.
        const int step = l.n / kCells, N = l.n + 2;
        for (int y = 0; y < kCoverN; ++y) for (int x = 0; x < kCoverN; ++x) {
            int w[16] = {};
            for (int j = 0; j < step; ++j) for (int i = 0; i < step; ++i) {
                const size_t k = size_t(std::clamp((y - 1) * step + j + 1, 0, N - 1)) * size_t(N) + size_t(std::clamp((x - 1) * step + i + 1, 0, N - 1));
                w[l.pair[k] & 15] += 510 - l.frac[k], w[l.pair[k] >> 4] += l.frac[k];
            }
            const int a = int(std::max_element(w, w + 16) - w);
            int b = a ? 0 : 1;
            for (int c = 0; c < 16; ++c) if (c != a && w[c] > w[b]) b = c;
            if (!w[b]) b = a;
            uint8_t* o = &t.cover[(size_t(y) * kCoverN + size_t(x)) * 2];
            o[0] = uint8_t(a | b << 4), o[1] = a == b ? 0 : uint8_t(std::min(255, w[b] * 510 / (w[a] + w[b])));
        }
        return;
    }
    std::shared_ptr<const Leaf> near[3][3];
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) near[j][i] = leafAt(int64_t(tx) + i - 1, int64_t(ty) + j - 1);
    const Leaf& l = *near[1][1];
    std::memcpy(t.height, l.height, sizeof t.height);
    const int n = l.n, step = n / kCells;
    for (int y = 0; y < kCoverN; ++y)
        for (int x = 0; x < kCoverN; ++x) {
            int w[16] = {};
            for (int j = 0; j < step; ++j) for (int i = 0; i < step; ++i) {
                int fx = (x - 1) * step + i, fy = (y - 1) * step + j;
                int a = fx < 0 ? 0 : fx >= n ? 2 : 1, b = fy < 0 ? 0 : fy >= n ? 2 : 1;
                auto& q = near[b][a];
                if (!q) { w[Water] += 510; continue; }
                const int cx = (fx - (a - 1) * n) * q->n / n, cy = (fy - (b - 1) * n) * q->n / n;         // in the south there are half as many
                size_t k = size_t(cy + 1) * size_t(q->n + 2) + size_t(cx + 1);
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
    if (near[1][1]) n = near[1][1]->n;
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
            size_t i = size_t((cy - b * n) * l->n / n + 1) * size_t(l->n + 2) + size_t((cx - a * n) * l->n / n + 1);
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

// Squares of europe.net that a tile of this level draws from.
template <class F> void World::netLines(int level, double x0, double y0, double x1, double y1, double reach, F f) const {
    if (!net_.count || level < kNetLevels[2]) return;
    const int l = level >= kNetLevels[0] ? kNetLevels[0] : level >= kNetLevels[1] ? kNetLevels[1] : kNetLevels[2];
    const double side = tileSize(l);
    for (auto y = int64_t(std::floor((y0 - reach - kY0) / side)); y <= int64_t(std::floor((y1 + reach - kY0) / side)); ++y)
        for (auto x = int64_t(std::floor((x0 - reach - left) / side)); x <= int64_t(std::floor((x1 + reach - left) / side)); ++x) {
            auto c = chunk(l, x, y);
            for (auto& line : c->lines) f(line);
            if (l == kNetLevels[0]) { const auto more = laid(x, y); for (auto& line : more->lines) f(line); }
        }
}

namespace {
// Runs f(cell x, cell y, distance in cells) for all cells of a tile within `reach` cells of a piece. Cell centres are whole numbers.
template <int N = kCoverN, class F> void around(float x0, float y0, float x1, float y1, float reach, F f) {
    int ax = std::max(0, int(std::floor(std::min(x0, x1) - reach))), bx = std::min(N - 1, int(std::ceil(std::max(x0, x1) + reach)));
    int ay = std::max(0, int(std::floor(std::min(y0, y1) - reach))), by = std::min(N - 1, int(std::ceil(std::max(y0, y1) + reach)));
    if (ax > bx || ay > by) return;
    float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, inv = l2 > 0 ? 1 / l2 : 0;
    for (int y = ay; y <= by; ++y)
        for (int x = ax; x <= bx; ++x) {
            float px = float(x) - x0, py = float(y) - y0, k = std::clamp((px * dx + py * dy) * inv, 0.0f, 1.0f);
            float ex = px - k * dx, ey = py - k * dy, e2 = ex * ex + ey * ey;
            if (e2 < reach * reach) f(x, y, std::sqrt(e2));
        }
}
uint8_t toEdge(float cells) { return uint8_t(std::clamp((cells + kLineInside) * (255.0f / (kLineReach + kLineInside)) + 0.5f, 0.0f, 255.0f)); }
}  // namespace

// Wide rivers have one width all along, their real banks have not: ground this high beside one is not in it.
uint16_t World::bankOf(const Line& l, size_t i) const {
    if (l.width < 25) return 65535;
    const double *p = &l.xy[2 * i], *q = p + 2;
    return toHeight(1.5f + std::min({height(p[0], p[1]), height(q[0], q[1]), height((p[0] + q[0]) / 2, (p[1] + q[1]) / 2)}));
}

bool World::atSea(const Line& l, size_t i) const {
    const double *p = &l.xy[2 * i], *q = p + 2, x = (p[0] + q[0]) / 2, y = (p[1] + q[1]) / 2;
    if (patchAt(kOpenSea, x, y) || (l.width >= 25 && patchAt(kRiverPort, x, y))) return true;       // among basins and islands only the land cover knows where water is
    if (l.width < 60) return false;
    const double dx = q[0] - p[0], dy = q[1] - p[1], len = std::hypot(dx, dy) + 1e-9, far = l.width / 2 + 200;
    return height(x, y) < 0.6f && cover(x - dy / len * far, y + dx / len * far) == Water && cover(x + dy / len * far, y - dx / len * far) == Water;
}

void World::drawLines(int level, uint32_t tx, uint32_t ty, Tile& t) const {
    const Detail* d = &detail_[2];
    for (auto& c : detail_) if (level >= c.level) { d = &c; break; }
    const double size = tileSize(level) * 10, cell = size / kCells;                         // decimetres
    const double ox = (left * 10 + tx * size), oy = (kY0 * 10 + ty * size), side = tileSize(d->level) * 10;
    const double reach = kLineReach * cell;
    auto put = [&](uint8_t kind, int x, int y, float edge) {
        uint8_t &o = t.lines[(size_t(y) * kCoverN + size_t(x)) * 4 + kind], v = toEdge(edge);
        if (v >= o) return false;
        o = v;
        return true;
    };
    auto at = [&](double v, double o) { return std::clamp(int(std::floor((v - o * 10) / side)), 0, (1 << d->level) - 1); };
    const bool net = net_.count > 0;
    std::shared_ptr<const std::vector<uint8_t>> holders;
    std::shared_ptr<const std::vector<uint16_t>> parts;
    { std::lock_guard lock(areaMutex_); holders = holders_, parts = parts_; }
    for (int by = at(oy - reach, kY0); by <= at(oy + size + reach, kY0); ++by)
        for (int bx = at(ox - reach, left); bx <= at(ox + size + reach, left); ++bx)
            for (auto& s : d->squares[size_t(by) << d->level | size_t(bx)]) {
                if (s.kind == Border && holders && (*holders)[s.one] == (*holders)[s.other] && s.one) continue;                  // the same state on both sides
                if (s.kind == Border && parts && (*parts)[s.one] == (*parts)[s.other]) continue;
                if (s.kind == River && (level > (net || mixed_ ? 6 : 9) || s.rank > level + 2)) continue;       // finer rivers come from europe.net
                const uint8_t kind = s.kind == kSeen ? uint8_t(Rail) : s.kind;
                if (kind == Rail && (level < 5 || (s.rank && level < 8) || (s.kind == Rail && s.one))) continue;
                if (s.kind == Road && level < 5) continue;                  // only those of the south lie here; all others in europe.net
                float x0 = float((s.x0 - ox) / cell) + 0.5f, y0 = float((s.y0 - oy) / cell) + 0.5f;  // border cell, then centres
                float x1 = float((s.x1 - ox) / cell) + 0.5f, y1 = float((s.y1 - oy) / cell) + 0.5f;
                around(x0, y0, x1, y1, kLineReach, [&](int x, int y, float e) {
                    if (!put(kind, x, y, e) || kind != Road) return;
                    uint8_t* k = &t.marks[(size_t(y) * kCoverN + size_t(x)) * 2];
                    k[0] = s.rank, k[1] = uint8_t((s.rank & 7) == uint8_t(RoadClass::Main) ? 28 : (s.rank & 7) == uint8_t(RoadClass::Secondary) ? 24 : 16);       // 7, 6 and 4 m
                });
            }

    const uint16_t shallow = toHeight(0.25f);
    const double c = cell / 10, X = ox / 10, Y = oy / 10;                                   // the same in metres
    auto close = std::make_unique<float[]>(size_t(kCoverN) * kCoverN);                      // to the edge of the nearest road, not rounded
    std::fill_n(close.get(), size_t(kCoverN) * kCoverN, 1e9f);
    netLines(level, X, Y, X + size / 10, Y + size / 10, kLineReach * c + (level >= 9 ? 600 : 0), [&](const Line& l) {
        if ((l.kind != River && l.kind != Road) || !stands(l.opened)) return;
        if (l.kind == Road && ((l.cls == uint8_t(RoadClass::Track) && level < 12) || (l.cls >= uint8_t(RoadClass::Minor) && level < 11) || (l.flags & kTunnel && l.cls != uint8_t(RoadClass::Highway) && l.width < 1))) return;
        if (l.kind == River && level < 9 && l.width < 1500 / double(1 << std::max(0, level - 3))) return;
        // Half a cell at least close up, or a brook would show only where it passes the middle of one.
        const float half = std::max(float(l.width / 2 / c), l.kind == River && level >= 13 ? 0.6f : 0.0f), r = kLineReach + half;
        const auto look = uint8_t(l.cls | l.surface << 3 | (l.flags & kBridge ? 64 : 0)), wide = uint8_t(std::clamp(l.width * 4, 1.0f, 255.0f));
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            if (l.kind == River && level >= 8 && atSea(l, i)) continue;
            const uint16_t bank = l.kind == River && level >= 10 ? bankOf(l, i) : 65535;      // not from afar: it reads the ground there
            around(float((l.xy[2 * i] - X) / c) + 0.5f, float((l.xy[2 * i + 1] - Y) / c) + 0.5f, float((l.xy[2 * i + 2] - X) / c) + 0.5f, float((l.xy[2 * i + 3] - Y) / c) + 0.5f, r,
                   [&](int x, int y, float e) {
                       // In a harbour or off the coast there is no river, though mappers draw one through.
                       if (l.kind == River && e < half && t.height[size_t(y) * kHeightN + size_t(x)] < shallow) {
                           bool open = true;
                           for (auto [a, b] : {std::pair{0, 0}, {4, 0}, {-4, 0}, {0, 4}, {0, -4}}) open &= (t.cover[(size_t(std::clamp(y + b, 0, kCoverN - 1)) * kCoverN + size_t(std::clamp(x + a, 0, kCoverN - 1))) * 2] & 15) == Water;
                           if (open && (l.width < 25 || seaDepth(X + (x - 0.5) * c, Y + (y - 0.5) * c) > 0.5f)) return;
                       }
                       // The bank's height counts as distance, a metre up as six along: so the edge stays even.
                       const float up = bank == 65535 ? -1e9f : (float(t.height[size_t(y) * kHeightN + size_t(x)]) - float(bank)) * kHeightScale * 6 / float(c);
                       put(l.kind, x, y, std::max(e - half, up));
                       size_t k = size_t(y) * kCoverN + size_t(x);
                       if (l.kind == Road && e - half < close[k]) close[k] = e - half, t.marks[2 * k] = look, t.marks[2 * k + 1] = wide;
                   });
        }
    });
}

// What the lines do to the land: later motorways are wiped away, rivers too narrow for the land cover become water in a bed
// of their own, and railways get their banks and cuttings.
void World::shapeLand(int level, uint32_t tx, uint32_t ty, Tile& t) const {
    if (level < 8) return;
    const double size = tileSize(level), c = size / kCells, X = left + tx * size, Y = kY0 + ty * size;
    const bool fine = level > leaf_;
    // An airfield of the time was a wide meadow. The runways and halls of today go under it.
    if (level >= 9) for (auto& b : bases) {
        const double r = b.reach();
        if (b.port || b.x + r < X || b.y + r < Y || b.x - r > X + size || b.y - r > Y + size) continue;
        const int u0 = std::max(0, int((b.x - r - X) / c)), u1 = std::min(kCoverN - 1, int((b.x + r - X) / c) + 1), v0 = std::max(0, int((b.y - r - Y) / c)), v1 = std::min(kCoverN - 1, int((b.y + r - Y) / c) + 1);
        for (int v = v0; v <= v1; ++v) for (int u = u0; u <= u1; ++u) {
            const double x = X + (u - 0.5) * c, y = Y + (v - 0.5) * c, d = std::hypot((x - b.x) * 0.9, y - b.y) / r;
            uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
            if (d + 0.12 * noise((x - left) / 160, (y - kY0) / 160, 47) < 0.86 && (o[0] & 15) != Water) o[0] = Grass | Grass << 4, o[1] = 0;
        }
    }
    // A palace stands on level ground. The heights of today still hold a little of its roofs, or of a hill it was dug into: a quarter of the way up from the lowest.
    if (level >= 10) for (auto& b : landmarks) {
        if (b.bridge || std::max(b.length, b.depth) < 60 || cover(b.x, b.y) == Water) continue;       // some bridges stand like buildings, for the net has no crossing there
        constexpr double kSlope = 28;
        const double co = std::cos(b.turn), si = std::sin(b.turn), L = b.length / 2 + 3, D = b.depth / 2 + 3, rx = std::fabs(co) * L + std::fabs(si) * D + kSlope, ry = std::fabs(si) * L + std::fabs(co) * D + kSlope;
        if (b.x + rx < X - 2 * c || b.y + ry < Y - 2 * c || b.x - rx > X + size + 2 * c || b.y - ry > Y + size + 2 * c) continue;
        std::array<float, 35> z;
        for (int k = 0; k < 35; ++k) { const double u = (k % 7 - 3) / 3.0 * (L - 3), v = (k / 7 - 2) / 2.0 * (D - 3); z[size_t(k)] = height(b.x + u * co - v * si, b.y + u * si + v * co); }
        std::sort(z.begin(), z.end());
        const float flat = z[9];
        for (int j = std::max(0, int((b.y - ry - Y) / c)); j <= std::min(kHeightN - 1, int((b.y + ry - Y) / c) + 2); ++j) for (int i = std::max(0, int((b.x - rx - X) / c)); i <= std::min(kHeightN - 1, int((b.x + rx - X) / c) + 2); ++i) {
            const double dx = X + (i - 1) * c - b.x, dy = Y + (j - 1) * c - b.y, a = std::max(0.0, std::fabs(dx * co + dy * si) - L), d = std::max(0.0, std::fabs(dy * co - dx * si) - D), away = std::hypot(a, d);
            if (away >= kSlope) continue;
            const auto t_ = float(away / kSlope), k = 1 - t_ * t_ * (3 - 2 * t_);
            uint16_t& h = t.height[size_t(j) * kHeightN + size_t(i)];
            if (h > kSea) h = toHeight((float(h) * kHeightScale + kHeightBase) * (1 - k) + flat * k);
        }
    }
    // Round a famous building there is a square or a lawn, not the wood of today's park.
    if (level >= 11) for (auto& b : landmarks) {
        const double r = b.clear * 0.95;
        if (b.bridge || b.x + r < X || b.y + r < Y || b.x - r > X + size || b.y - r > Y + size) continue;
        const int u0 = std::max(0, int((b.x - r - X) / c)), u1 = std::min(kCoverN - 1, int((b.x + r - X) / c) + 1), v0 = std::max(0, int((b.y - r - Y) / c)), v1 = std::min(kCoverN - 1, int((b.y + r - Y) / c) + 1);
        for (int v = v0; v <= v1; ++v) for (int u = u0; u <= u1; ++u) {
            uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
            if (std::hypot(X + (u - 0.5) * c - b.x, Y + (v - 0.5) * c - b.y) < r && (o[0] & 15) != Water && (o[0] & 15) != Built) o[0] = Grass | Grass << 4, o[1] = 0;
        }
    }
    pave(level, X, Y, t, Built);
    // Gardens and great squares, where today's land cover shows a town or the houses would stand: rectangles, `clear` metres of trees along both long sides.
    if (level >= 8) for (auto& b : grounds) {
        const double co = std::cos(b.turn), si = std::sin(b.turn), rx = std::fabs(co) * b.length / 2 + std::fabs(si) * b.depth / 2, ry = std::fabs(si) * b.length / 2 + std::fabs(co) * b.depth / 2;
        if (b.x + rx < X || b.y + ry < Y || b.x - rx > X + size || b.y - ry > Y + size) continue;
        const int u0 = std::max(0, int((b.x - rx - X) / c)), u1 = std::min(kCoverN - 1, int((b.x + rx - X) / c) + 1), v0 = std::max(0, int((b.y - ry - Y) / c)), v1 = std::min(kCoverN - 1, int((b.y + ry - Y) / c) + 1);
        const char what = b.model.empty() ? 's' : b.model[0] == 'g' ? b.model[2] : b.model[0];              // l(awn), a: gravel, o: grove, s(quare)
        for (int v = v0; v <= v1; ++v) for (int u = u0; u <= u1; ++u) {
            uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
            const double dx = X + (u - 0.5) * c - b.x, dy = Y + (v - 0.5) * c - b.y, a = dx * co + dy * si, d = std::fabs(dy * co - dx * si);
            if (std::fabs(a) > b.length / 2 || d > b.depth / 2 || (o[0] & 15) == Water) continue;
            const bool shade = what == 'o' ? d > b.clear : b.clear > 0 && d > b.depth / 2 - b.clear;
            if (shade) o[0] = Tree | Grass << 4, o[1] = 120;
            else if (what == 'o' && b.clear < 12) o[0] = Grass | Bare << 4, o[1] = 60;                  // a walk by the river
            else o[0] = what == 'l' ? Grass | Bare << 4 : what == 's' ? uint8_t(Built | Built << 4) : uint8_t(Bare | Grass << 4), o[1] = what == 'l' ? 30 : 0;
        }
    }
    std::vector<float> cut;                                                                 // metres to dig, per height sample
    std::vector<const Line*> water, beds;
    std::vector<std::shared_ptr<const Chunk>> hold;                                         // keeps the lines alive
    const int l0 = level >= kNetLevels[0] ? kNetLevels[0] : kNetLevels[1];
    const double side = tileSize(l0), reach = 2 * c + 610;
    if (!net_.count) return;
    for (auto y = int64_t(std::floor((Y - reach - kY0) / side)); y <= int64_t(std::floor((Y + size + reach - kY0) / side)); ++y)
        for (auto x = int64_t(std::floor((X - reach - left) / side)); x <= int64_t(std::floor((X + size + reach - left) / side)); ++x) {
            hold.push_back(chunk(l0, x, y));
            for (auto& l : hold.back()->lines) {
                if (l.kind == River && (fine || l.width >= c * 0.75)) water.push_back(&l);
                else if (l.kind == Rail && fine) beds.push_back(&l);
                else if (l.kind == Erased) {
                    const float half = float((l.width / 2 + 14) / c), out = float(60 / c);
                    for (size_t i = 0; i + 1 < l.size(); ++i) {
                        const auto x0 = float((l.xy[2 * i] - X) / c) + 0.5f, y0 = float((l.xy[2 * i + 1] - Y) / c) + 0.5f, x1 = float((l.xy[2 * i + 2] - X) / c) + 0.5f, y1 = float((l.xy[2 * i + 3] - Y) / c) + 0.5f;
                        const float m = std::hypot(x1 - x0, y1 - y0) + 1e-6f, nx = -(y1 - y0) / m, ny = (x1 - x0) / m;
                        around(x0, y0, x1, y1, half, [&](int u, int v, float) {
                            uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
                            const int was = o[0] & 15;
                            if (was != Built && was != Bare && was != Grass && was != Shrub) return;
                            const float s = (float(u) - x0) * nx + (float(v) - y0) * ny < 0 ? -1.0f : 1.0f;
                            int best = Grass;                                                // what lies beyond the verge, on this side
                            const float d = (float(u) - x0) * nx + (float(v) - y0) * ny;
                            // From the stored cover, not this tile's: the neighbour must come to the same answer.
                            auto beyond = [&](float at) { return int(cover(X + (double(u) - 0.5 - double(d - at) * nx) * c, Y + (double(v) - 0.5 - double(d - at) * ny) * c)); };
                            if (beyond(half + out) == Water && beyond(-half - out) == Water) best = Water;       // it was a bridge
                            else if ((beyond(half + out) == Built) + (beyond(-half - out) == Built) + (beyond(half + out * 2.2f) == Built) + (beyond(-half - out * 2.2f) == Built) >= 3) best = Built;       // houses stood where it was cut through a town
                            else for (float k : {1.0f, 1.5f, 2.2f}) if (int q = beyond(s * (half + out * k)); q != Built && q != Bare && q != Water) { best = q; break; }
                            o[0] = uint8_t(best | best << 4), o[1] = 0;
                        });
                    }
                }
            }
        }
    // Under the bridges that stand there is water too, though the land cover sees their decks.
    if (level >= leaf_ && l0 == kNetLevels[0])
        for (auto y = int64_t(std::floor((Y - reach - kY0) / side)); y <= int64_t(std::floor((Y + size + reach - kY0) / side)); ++y)
            for (auto x = int64_t(std::floor((X - reach - left) / side)); x <= int64_t(std::floor((X + size + reach - left) / side)); ++x)
                for (const auto held = chunkBridges(x, y); auto& b : *held) {
                    if ((b.kind != CrossingKind::RoadBridge && b.kind != CrossingKind::RailBridge) || b.length < 25) continue;
                    const double ux = std::cos(b.turn), uy = std::sin(b.turn), h = b.length / 2;
                    around(float((b.x - ux * h - X) / c) + 0.5f, float((b.y - uy * h - Y) / c) + 0.5f, float((b.x + ux * h - X) / c) + 0.5f, float((b.y + uy * h - Y) / c) + 0.5f, float((b.width / 2 + 22) / c), [&](int u, int v, float) {
                        uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
                        if ((o[0] & 15) == Water) return;
                        const double wx = X + (u - 0.5) * c, wy = Y + (v - 0.5) * c;
                        if (spanned(wx, wy, ux, uy)) o[0] = Water | Water << 4, o[1] = 0;
                    });
                }
    std::vector<uint8_t> rise;                                  // height samples in or by a great river
    // A brook that runs on into a wide river is not dug into its bed there.
    std::vector<uint8_t> wet;
    if (fine && !water.empty()) { wet.resize(size_t(kCoverN) * kCoverN); for (size_t i = 0; i < wet.size(); ++i) wet[i] = (t.cover[2 * i] & 15) == Water && t.cover[2 * i + 1] < 128; }
    for (auto* p : water) {
        const Line& l = *p;
        const float half = float(l.width / 2 / c);
        const float deep = std::min(3.0f, 0.5f + 0.35f * std::sqrt(l.width)), bank = float((1.5 + 2.2 * deep) / c);      // sizes are ours
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const auto x0 = float((l.xy[2 * i] - X) / c), y0 = float((l.xy[2 * i + 1] - Y) / c), x1 = float((l.xy[2 * i + 2] - X) / c), y1 = float((l.xy[2 * i + 3] - Y) / c);
            if (atSea(l, i)) continue;
            const uint16_t high = half > 0.35f && level >= 10 ? bankOf(l, i) : 65535;
            // The lower course of a great river lies as low as the sea in the heights. Half a metre more tells the two apart, by eye too; it goes where the sea begins.
            if (l.width >= 25 && deepSide_ && level >= 8) around<kHeightN>(x0 + 1, y0 + 1, x1 + 1, y1 + 1, half + 1 + float((l.width > 600 ? 400 : 80) / c), [&](int x, int y, float) {
                if (rise.empty()) rise.resize(size_t(kHeightN) * kHeightN);
                rise[size_t(y) * kHeightN + size_t(x)] = 1;
            });
            if (half > 0.9f) around(x0 + 0.5f, y0 + 0.5f, x1 + 0.5f, y1 + 0.5f, half + 0.01f, [&](int x, int y, float) { if (t.height[size_t(y) * kHeightN + size_t(x)] + 5 > high) return; uint8_t* o = &t.cover[(size_t(y) * kCoverN + size_t(x)) * 2]; o[0] = Water | Water << 4, o[1] = 0; });
            if (!fine || l.width >= 25) continue;               // the heights already have the wide ones
            if (cut.empty()) cut.assign(size_t(kHeightN) * kHeightN, 0.0f);
            around<kHeightN>(x0 + 1, y0 + 1, x1 + 1, y1 + 1, half + bank, [&](int x, int y, float e) {    // height samples sit on cell corners
                if (wet[size_t(std::min(y, kCoverN - 1)) * kCoverN + size_t(std::min(x, kCoverN - 1))]) return;
                float k = std::clamp(1 - (e - half) / bank, 0.0f, 1.0f);
                float& o = cut[size_t(y) * kHeightN + size_t(x)];
                o = std::max(o, deep * k * k * (3 - 2 * k));
            });
        }
    }
    for (size_t i = 0; i < rise.size(); ++i) if (rise[i]) {
        const int x = int(i % kHeightN), y = int(i / kHeightN);
        uint16_t& h = t.height[i];
        if (h < toHeight(-0.6f) || h >= toHeight(kRiverRise) || (t.cover[(size_t(std::min(y, kCoverN - 1)) * kCoverN + size_t(std::min(x, kCoverN - 1))) * 2] & 15) != Water) continue;
        h = std::max(h, toHeight(kRiverRise * std::clamp(1 - seaDepth(X + (x - 1) * c, Y + (y - 1) * c) / 2.5f, 0.0f, 1.0f)));
    }
    if (!beds.empty()) {
        // Ground beside a railway may be no higher or lower than a slope of 1 in 1.5 from the edge of its bed allows.
        std::vector<float> least(size_t(kHeightN) * kHeightN, -1e9f), most(size_t(kHeightN) * kHeightN, 1e9f);
        for (auto* p : beds) for (size_t i = 0; i + 1 < p->size(); ++i) {
            bool aloft = false;                                 // on a long bridge over a flood plain there is no bank under the rails
            for (auto& b : spans_) aloft |= b.depth > 0 && std::hypot((p->xy[2 * i] + p->xy[2 * i + 2]) / 2 - b.x, (p->xy[2 * i + 1] + p->xy[2 * i + 3]) / 2 - b.y) < b.length / 2;
            if (aloft) continue;
            const auto x0 = float((p->xy[2 * i] - X) / c) + 1, y0 = float((p->xy[2 * i + 1] - Y) / c) + 1, x1 = float((p->xy[2 * i + 2] - X) / c) + 1, y1 = float((p->xy[2 * i + 3] - Y) / c) + 1;
            const float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy + 1e-6f, top = p->flags & kNarrow ? 2.6f : 4.2f;
            around<kHeightN>(x0, y0, x1, y1, float(34 / c), [&](int x, int y, float e) {
                float k = std::clamp(((float(x) - x0) * dx + (float(y) - y0) * dy) / l2, 0.0f, 1.0f), z = p->z[i] + (p->z[i + 1] - p->z[i]) * k;
                float d = std::max(0.0f, e * float(c) - top) * 0.67f;
                size_t s = size_t(y) * kHeightN + size_t(x);
                least[s] = std::max(least[s], z - d), most[s] = std::min(most[s], z + d);
            });
        }
        for (size_t i = 0; i < least.size(); ++i) if (least[i] > -1e8f) {
            const size_t x = i % kHeightN, y = i / kHeightN;
            if ((t.cover[(std::min<size_t>(y, kCoverN - 1) * kCoverN + std::min<size_t>(x, kCoverN - 1)) * 2] & 15) == Water) continue;
            t.height[i] = toHeight(std::max(std::min(metres(t.height[i]), std::max(most[i], least[i])), least[i]));
        }
    }
    if (fine && l0 == kNetLevels[0])
        approaches(X, Y, c, hold, int64_t(std::floor((X - reach - left) / side)), int64_t(std::floor((Y - reach - kY0) / side)), int64_t(std::floor((X + size + reach - left) / side)), int64_t(std::floor((Y + size + reach - kY0) / side)), t);
    for (size_t i = 0; i < cut.size(); ++i) if (cut[i] > 0) t.height[i] = uint16_t(std::max(0.0f, float(t.height[i]) - cut[i] / kHeightScale));
    shapeShores(level, X, Y, t);
    shapeHarbours(level, X, Y, t);
    for (auto& p : patches_) if (p.as == kRiverPort && p.x1 > X && p.y1 > Y && p.x0 < X + size && p.y0 < Y + size)
        for (int j = 0; j < kHeightN; ++j) for (int i = 0; i < kHeightN; ++i) if (uint16_t& h = t.height[size_t(j) * kHeightN + size_t(i)]; h < toHeight(kRiverRise) && patchAt(kRiverPort, X + (i - 1) * c, Y + (j - 1) * c)) h = toHeight(kRiverRise);
}

void World::bare(int level, uint32_t x, uint32_t y, Tile& t) {
    t.things.clear();
    std::fill(std::begin(t.count), std::end(t.count), 0u);
    int up = std::max(0, level - leaf_);
    const Entry* e = find(level - up, x >> up, y >> up);
    if (!e && mixed_) e = coarser(level - up, x >> up, y >> up);
    else if (!e && level >= leaf_) e = above(x >> up, y >> up);
    t.sea = !e;
    std::memset(t.lines, 255, sizeof t.lines), std::memset(t.marks, 0, sizeof t.marks);
    if (!e) {
        std::fill(std::begin(t.height), std::end(t.height), kSea);
        std::memset(t.cover, 0, sizeof t.cover);
    } else if (up) generated(level, x, y, t);
    else stored(e, level, x, y, t);
    if (e) shapeLand(level, x, y, t);
}

std::vector<double> World::rail(double x0, double y0, double x1, double y1) const {
    std::vector<double> out;
    const Detail& d = detail_[0];
    const double side = tileSize(d.level);
    auto at = [&](double v, double o) { return std::clamp(int((v - o) / side), 0, (1 << d.level) - 1); };
    std::vector<std::array<int32_t, 4>> seen;                   // a segment is listed in every square it touches
    for (int y = at(y0, kY0); y <= at(y1, kY0); ++y) for (int x = at(x0, left); x <= at(x1, left); ++x)
        for (auto& s : d.squares[size_t(y) << d.level | size_t(x)])
            if (s.kind == Rail && std::max(s.x0, s.x1) >= x0 * 10 && std::min(s.x0, s.x1) <= x1 * 10 && std::max(s.y0, s.y1) >= y0 * 10 && std::min(s.y0, s.y1) <= y1 * 10)
                seen.push_back({s.x0, s.y0, s.x1, s.y1});
    std::sort(seen.begin(), seen.end());
    seen.erase(std::unique(seen.begin(), seen.end()), seen.end());
    for (auto& s : seen) for (int32_t v : s) out.push_back(v / 10.0);
    return out;
}

void World::workGround(int level, double X, double Y, Tile& t) const {
    if (level < 11) return;
    const double size = tileSize(level), c = size / kCells;
    for (auto& w : works) {
        if (w.from > day_ || std::fabs(w.x - X - size / 2) > size / 2 + 2400 || std::fabs(w.y - Y - size / 2) > size / 2 + 2400) continue;
        for (auto& y : yards(w)) {
            const double mx = w.x + y.x, my = w.y + y.y, r = 260, a = y.eighth * 0.78539816339744831, cs = std::cos(a), sn = std::sin(a);
            const int u0 = std::max(0, int((mx - r - X) / c)), u1 = std::min(kCoverN - 1, int((mx + r - X) / c) + 1), v0 = std::max(0, int((my - r - Y) / c)), v1 = std::min(kCoverN - 1, int((my + r - Y) / c) + 1);
            for (int v = v0; v <= v1; ++v) for (int u = u0; u <= u1; ++u) {
                const double px = X + (u - 0.5) * c, py = Y + (v - 0.5) * c, dx = px - mx, dy = py - my, wander = 25 * noise((px - left) / 60, (py - kY0) / 60, 48);
                uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
                if (std::fabs(dx * cs + dy * sn) + wander < 195 && std::fabs(-dx * sn + dy * cs) + wander < 130 && (o[0] & 15) != Water && (o[0] & 15) != City) o[0] = Built | Built << 4, o[1] = 0;
            }
        }
    }
}

void World::load(int level, uint32_t x, uint32_t y, Tile& t) { load(level, x, y, t, nullptr, nullptr); }
void World::drawn(int level, uint32_t x, uint32_t y, Tile& t) {
    const auto all = plots();
    std::shared_ptr<const std::vector<uint64_t>> broken;
    { std::lock_guard lock(plotMutex_); broken = ruins_; }
    load(level, x, y, t, level >= 9 && all && !all->beds.empty() ? all.get() : nullptr, broken && !broken->empty() ? broken.get() : nullptr);         // on coarser tiles a plot is less than a few cells
}
void World::load(int level, uint32_t x, uint32_t y, Tile& t, const Plots* plots, const std::vector<uint64_t>* ruins) {
    bare(level, x, y, t);
    if (!t.sea) {
        if (plots) layPlots(*plots, level, x, y, t);
        pave(level, left + x * tileSize(level), kY0 + y * tileSize(level), t, City);
        shapeBanks(level, left + x * tileSize(level), kY0 + y * tileSize(level), t);
        workGround(level, left + x * tileSize(level), kY0 + y * tileSize(level), t);
        drawLines(level, x, y, t);
        if (level == kThings) placeThings(level, x, y, t, plots, ruins);
        raiseWoods(level, x, y, t);
    }
    auto [a, b] = std::minmax_element(std::begin(t.height), std::end(t.height));
    t.lo = metres(*a), t.hi = metres(*b);
}

}  // namespace map
