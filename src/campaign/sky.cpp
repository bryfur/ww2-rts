// The weather the armies feel (docs/weather.md). Once a day the days of map::Weather become whole numbers for every square of 8 km: mud, frost, snow and ice, cold, and how fast each kind of
// column gets on over the roads that are there. Everything else asks those: marching (move.cpp), supply (supply.cpp), digging and cold (campaign.cpp), battle (combat.cpp), aircraft (air.cpp).
// Nothing of it is in a saved war but the days that are history's: the same seed on the same day has the same sky on every machine.
#include "campaign.hpp"
#include "map/codec.hpp"
#include "map/land.hpp"
#include "map/weather.hpp"
#include "map/world.hpp"
#include "states/phrase.hpp"
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#include <zstd.h>

namespace campaign {
namespace {
using map::Mover;
using map::Surface;
using map::Weather;
constexpr int S = Weather::kSide, kWide = 32;                   // squares of 256 km along the map; squares of 8 km along one of those
constexpr float kRight[] = {1, 0.8f, 0.65f, 0.5f};              // that a forecast for so many days ahead comes true: as map::Weather::forecast()
constexpr int kLasts = 25;                                      // days in which what is unusual today has gone back to what is usual, for who has to guess. Ours

// The same as map::Weather::going(), as tables: per cent by mud, 0 to 100, and by snow, 0 to 50 cm.
struct Paces {
    int mud[4][3][101], snow[4][2][51], open[4][101];           // made road, earth road, and going across country; on roads and off them
    Paces() {
        for (int w = 0; w < 4; ++w) {
            for (int m = 0; m <= 100; ++m) {
                map::Sky s;
                s.mud = float(m) / 100;
                mud[w][0][m] = Weather::going(s, Surface::Macadam, Mover(w)), mud[w][1][m] = Weather::going(s, Surface::Dirt, Mover(w)), mud[w][2][m] = 100, open[w][m] = Weather::going(s, Surface::Count, Mover(w));
            }
            for (int h = 0; h <= 50; ++h) {
                map::Sky s;
                s.snow = float(h);
                snow[w][0][h] = Weather::going(s, Surface::Dirt, Mover(w)), snow[w][1][h] = Weather::going(s, Surface::Count, Mover(w));
            }
        }
    }
};
const Paces& paces() { static const Paces p; return p; }

// Between the middles of four squares of 256 km. In whole numbers.
struct Among {
    int c[4], w[4];
    template <class R> int of(const R& r) const { int64_t s = 0; for (int k = 0; k < 4; ++k) s += int64_t(r[size_t(c[k])]) * w[k]; return int(s >= 0 ? (s + 2048) / 4096 : -((2048 - s) / 4096)); }
};
Among among(const Ground& g, int cell) {
    auto side = [](double corner, double from, int at, int& i, int& f) {
        const int t = std::clamp(2 * (int(std::lround((corner - from) / kCell)) + at) + 1 - kWide, 0, (S - 1) * 2 * kWide - 1);        // half squares of 8 km from the middle of the first
        i = t / (2 * kWide), f = t % (2 * kWide);
    };
    int i, j, u, v;
    const int k = g.sheet(cell);                                // each chart has a table of its own, and counts within itself
    const Ground::Sheet on = k ? g.sheets[size_t(k)] : Ground::Sheet{0, g.h, g.x0, g.y0};
    side(on.x0 - map::east(k), map::kX0, g.x(cell), i, u), side(on.y0, map::kY0, g.y(cell) - on.row, j, v);
    return {{j * S + i, j * S + i + 1, (j + 1) * S + i, (j + 1) * S + i + 1}, {(64 - u) * (64 - v), u * (64 - v), (64 - u) * v, u * v}};
}
int nearest(const Among& a) { int best = 0; for (int k = 1; k < 4; ++k) if (a.w[k] > a.w[best]) best = k; return a.c[best]; }

// What of a road net is hard: columns take the made road where there is one, and no more fits on it than fits.
int made(const Ground& g, int c) {
    if (!g.metalled.empty()) return g.metalled[size_t(c)];
    if (g.hard.empty()) return 50;
    const int h = g.hard[size_t(c)], e = g.earth[size_t(c)];
    return h + e ? std::min(100, 100 * h * 2 / (h * 2 + e)) : 0;
}
struct Laid { int mean, night, mud, frost, snow, ice; };        // tenths of a degree; thousandths; millimetres
Soil lay(const Ground& g, const Season& r, int c, Laid v) {
    const Paces& p = paces();
    const Land land = Land(g.land[size_t(c)]);
    if (land == Land::Mountain) v.mean -= r.colder * 10, v.night -= r.colder * 10, v.snow = v.snow * r.whiter / 100;
    if (land == Land::Marsh) v.mud += (1000 - v.mud) * v.mud / 2000;
    Soil s;
    if (g.south() && g.desert[size_t(c)]) {                     // sand and stone do not turn to mud: there it is the heat of the day and the cold of the night that count
        s.night = int8_t(std::clamp(v.night / 10, -60, 60)), s.noon = int8_t(std::clamp((2 * v.mean - v.night) / 10, -60, 60));
        return s;
    }
    s.mud = uint8_t(std::clamp((v.mud + 5) / 10, 0, 100)), s.frost = uint8_t(std::clamp(v.frost / 10, 0, 250)), s.snow = uint8_t(std::clamp(v.snow / 10, 0, 250)), s.ice = uint8_t(std::clamp(v.ice / 10, 0, 250));
    s.night = int8_t(std::clamp(v.night / 10, -60, 60)), s.noon = int8_t(std::clamp((2 * v.mean - v.night) / 10, -60, 60));
    const bool ruts = s.frost > 1 && s.snow < 3 && s.night < 0;
    if (!s.mud && s.snow <= 3 && !ruts) return s;
    const int good = made(g, c), white = std::min<int>(s.snow, 50);
    auto on = [&](Mover who, bool snow) {
        const int w = int(who);
        int k = (p.mud[w][0][s.mud] * good + p.mud[w][1][s.mud] * (100 - good) + 50) / 100;
        if (snow) k = (k * p.snow[w][0][white] + 50) / 100;
        if (ruts && who != Mover::Foot) k = k * 92 / 100;
        return uint8_t(std::clamp(k, 2, 100));
    };
    s.foot = on(Mover::Foot, true), s.ski = on(Mover::Foot, false), s.horse = on(Mover::Horse, true), s.wheels = on(Mover::Wheels, true), s.tracks = on(Mover::Tracks, true);
    return s;
}
int half(int day) { const calendar::Date d = calendar::dateOf(day); return (d.month - 1) * 2 + (d.day > 15); }
int tenths(const Season& r, Season::What f, const Among& a, int day) {             // tenths of what the table has, between the middles of two half months
    const calendar::Date d = calendar::dateOf(day);
    const int in = d.day > 15 ? d.day - 16 : d.day - 1, k = half(day), other = in < 7 ? (k + 23) % 24 : (k + 1) % 24, w = std::abs(2 * in - 15);        // thirtieths of the other
    auto one = [&](int h) { int64_t s = 0; for (int q = 0; q < 4; ++q) s += int64_t(r.usual[f][size_t(a.c[q])][size_t(h)]) * 10 * a.w[q]; return int(s / 4096); };
    return (one(k) * (30 - std::min(w, 15)) + one(other) * std::min(w, 15)) / 30;
}
Laid usually(const Season& r, const Among& a, int day) { return {tenths(r, Season::Mean, a, day), tenths(r, Season::Night, a, day), tenths(r, Season::Mud, a, day), tenths(r, Season::Frost, a, day), tenths(r, Season::Snow, a, day), tenths(r, Season::Ice, a, day)}; }
Laid lieAs(const Weather::Whole& w, const Among& a) { return {a.of(w.mean), a.of(w.least), a.of(w.mud), a.of(w.frost), a.of(w.snow), a.of(w.ice)}; }
uint32_t luck(uint64_t seed, int a, int b) {
    uint64_t h = seed * 0x9e3779b97f4a7c15ull ^ (uint64_t(uint32_t(a)) << 32 | uint32_t(b)) * 0xbf58476d1ce4e5b9ull;
    h ^= h >> 30, h *= 0x94d049bb133111ebull, h ^= h >> 31;
    return uint32_t(h >> 32);
}
}  // namespace

const char* words(Going g) { static const char* const w[] = {"firm", "soft", "deep mud", "frozen hard", "deep snow"}; return g < Going::kGoings ? w[int(g)] : ""; }

// ---- The tables -----------------------------------------------------------------------------------------------------------
bool readSeason(const std::string& folder, Season& s, std::string& why) {
    auto rows = [&](const char* file, auto each) {
        std::ifstream f(folder + "/" + file);
        if (!f) return why = std::string("cannot read ") + file, false;
        bool head = false;
        for (std::string l; std::getline(f, l);) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (l.empty() || l[0] == '#') continue;
            if (!head) { head = true; continue; }
            std::vector<std::string> v;
            std::string one;
            for (std::istringstream i(l); std::getline(i, one, '\t');) v.push_back(one);
            if (!each(v)) return why = std::string(file) + ": " + l.substr(0, 60), false;
        }
        return true;
    };
    if (!rows("weather.tsv", [&](auto& v) { return v.size() >= 2 && (s.rule[v[0]] = std::atoi(v[1].c_str()), true); })) return false;
    s.marsh = s.get("marsh", 25), s.column = s.get("column", 2), s.lorry = s.get("lorry", 5), s.tank = s.get("tank", 12), s.ice = s.get("ice", 12), s.flowing = s.get("flowing", 60), s.warming = s.get("warming", 2), s.colder = s.get("mountain_cold", 5), s.whiter = s.get("mountain_snow", 160), s.hard = s.get("dig_hard", 10), s.stone = s.get("dig_stone", 40), s.deep = s.get("deep", 40), s.soft = s.get("soft", 15);
    if (!rows("winter.tsv", [&](auto& v) { Season::Kit k; int day; if (v.size() < 5 || !calendar::read(v[1].c_str(), day)) return false; k.nation = v[0], k.from = day, k.coat = int16_t(std::atoi(v[2].c_str())), k.skis = int16_t(std::atoi(v[3].c_str())), k.engine = int16_t(std::atoi(v[4].c_str())); s.kits.push_back(k); return true; })) return false;
    static const char* const name[] = {"mean", "night", "mud", "frost", "snow", "ice", "low", "fog", "stuck"};
    for (auto& u : s.usual) u.assign(size_t(S) * S, {});
    std::vector<uint8_t> has(size_t(S) * S);
    if (!rows("climate.tsv", [&](auto& v) {
            if (v.size() != 27) return false;
            const int x = std::atoi(v[0].c_str()), y = std::atoi(v[1].c_str());
            int f = 0;
            while (f < Season::kWhats && v[2] != name[f]) ++f;
            if (f == Season::kWhats || x < 0 || y < 0 || x >= S || y >= S) return false;
            for (size_t k = 0; k < 24; ++k) s.usual[f][size_t(y * S + x)][k] = int16_t(std::atoi(v[k + 3].c_str()));
            return has[size_t(y * S + x)] = 1, true;
        })) { for (auto& u : s.usual) u.clear(); return false; }
    // Out at sea nobody counted: as the nearest square that has land.
    for (int c = 0; c < S * S; ++c) if (!has[size_t(c)]) {
        int best = -1, far = 1 << 30;
        for (int q = 0; q < S * S; ++q) if (has[size_t(q)]) if (const int d = (q % S - c % S) * (q % S - c % S) + (q / S - c / S) * (q / S - c / S); d < far) far = d, best = q;
        if (best >= 0) for (auto& u : s.usual) u[size_t(c)] = u[size_t(best)];
    }
    return true;
}

namespace { struct RoadsHead { char magic[8]; uint32_t w, h, packed, pad; double x0, y0; }; }
bool writeRoads(const std::string& path, const Ground& g, const std::vector<uint8_t>& hard, const std::vector<uint8_t>& earth) {
    std::vector<uint8_t> all(hard), z;
    all.insert(all.end(), earth.begin(), earth.end());
    z.resize(ZSTD_compressBound(all.size())), z.resize(ZSTD_compress(z.data(), z.size(), all.data(), all.size(), 19));
    const RoadsHead h{{'W', 'W', '2', 'R', 'O', 'A', 'D', '1'}, uint32_t(g.w), uint32_t(g.h), uint32_t(z.size()), 0, g.x0, g.y0};
    std::ofstream f(path, std::ios::binary);
    f.write(reinterpret_cast<const char*>(&h), sizeof h), f.write(reinterpret_cast<const char*>(z.data()), long(z.size()));
    return bool(f);
}
// By place, not by number: a file of a map with other corners serves as far as it goes, and where it has nothing a square has what is usual with so good or bad roads.
bool readRoads(const std::string& path, Ground& g) {
    std::ifstream f(path, std::ios::binary);
    const std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    RoadsHead h;
    g.hard.assign(g.size(), 0), g.earth.assign(g.size(), 0);
    for (int c : g.landCells) g.hard[size_t(c)] = uint8_t(g.road[size_t(c)] * g.road[size_t(c)] / 170), g.earth[size_t(c)] = uint8_t(std::max(0, 100 - int(g.road[size_t(c)])));          // 59 and 0 in the west, 15 and 50 in the Soviet Union
    if (b.size() < sizeof h) return false;
    std::memcpy(&h, b.data(), sizeof h);
    if (std::memcmp(h.magic, "WW2ROAD1", 8) || !h.w || !h.h || h.w > 4096 || h.h > 4096 || h.packed != b.size() - sizeof h) return false;
    const size_t n = size_t(h.w) * h.h;
    std::vector<uint8_t> all(n * 2);
    if (ZSTD_decompress(all.data(), all.size(), b.data() + sizeof h, h.packed) != all.size()) return false;
    const int dx = int(std::lround((g.x0 - h.x0) / kCell)), dy = int(std::lround((g.y0 - h.y0) / kCell));
    for (int c : g.landCells) if (const int x = g.x(c) + dx, y = g.y(c) + dy; x >= 0 && y >= 0 && x < int(h.w) && y < int(h.h)) {
        const size_t at = size_t(y) * h.w + size_t(x);
        if (all[at] != 255 || all[n + at] != 255) g.hard[size_t(c)] = all[at], g.earth[size_t(c)] = all[n + at];          // 255 and 255: water then, and nobody has looked
    }
    return true;
}

// What the net has in a country, brought to what the country had.
bool sumRoads(const std::string& path, const std::vector<Nation>& nations, Ground& g) {
    std::ifstream f(path);
    if (!f || g.hard.empty()) return false;
    std::map<std::string, std::array<int64_t, 2>> known;
    bool head = false;
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#') continue;
        if (!head) { head = true; continue; }
        std::istringstream i(l);
        std::string who, made_, earth_;
        if (std::getline(i, who, '\t') && std::getline(i, made_, '\t') && std::getline(i, earth_, '\t')) known[who] = {std::atoi(made_.c_str()), std::atoi(earth_.c_str())};
    }
    std::vector<std::array<int64_t, 3>> has(nations.size());
    for (int c : g.landCells) if (const size_t n = g.home[size_t(c)]; n < has.size()) has[n][0] += g.hard[size_t(c)], has[n][1] += g.earth[size_t(c)], ++has[n][2];
    for (int c : g.landCells) if (const size_t n = g.home[size_t(c)]; n < has.size()) if (const auto k = known.find(nations[n].name); k != known.end()) for (int i = 0; i < 2; ++i) {
        uint8_t& v = (i ? g.earth : g.hard)[size_t(c)];
        const int64_t sum = has[n][2] * 64 * k->second[size_t(i)] / 100, had = has[n][size_t(i)];
        // Where the net knows hardly any of a kind it says nothing about where they ran: then as many as the country had, everywhere.
        v = uint8_t(std::min<int64_t>(254, had * 4 >= sum ? (int64_t(v) * sum + had / 2) / std::max<int64_t>(1, had) : (sum + has[n][2] / 2) / has[n][2]));
    }
    g.metalled.clear();
    std::vector<uint8_t> good(g.size());
    for (int c : g.landCells) good[size_t(c)] = uint8_t(made(g, c));
    g.metalled = std::move(good);
    return true;
}

void Skies::fill(int strip) const {
    std::lock_guard l(one);
    if (there[size_t(strip)].load(std::memory_order_relaxed)) return;
    const Ground& g = *ground;
    const int first = strip * 64, end = std::min(int(g.size()), first + 64);
    // As among(), a row of squares at a time.
    auto place = [](int t) { return std::clamp(2 * t + 1 - kWide, 0, (S - 1) * 2 * kWide - 1); };
    const int k = g.sheet(first);
    const Ground::Sheet on = k ? g.sheets[size_t(k)] : Ground::Sheet{0, g.h, g.x0, g.y0};
    const std::vector<int16_t>& great = k ? farGreat : this->great;
    const int ox = int(std::lround((on.x0 - map::east(k) - map::kX0) / kCell)), oy = int(std::lround((on.y0 - map::kY0) / kCell)) - on.row;
    int x = g.x(first), y = g.y(first), row = -1, lines[6][2] = {}, column = -1, j = 0, v = 0;
    for (int c = first; c < end; ++c, ++x) {
        if (x == g.w) x = 0, ++y;
        if (!g.land[size_t(c)]) continue;
        if (k && great.empty()) { soil[size_t(c)] = {}; continue; }
        if (great.empty()) { soil[size_t(c)] = lay(g, *season, c, usually(*season, among(g, c), day)); continue; }
        const int tx = place(ox + x), i = tx / (2 * kWide), u = tx % (2 * kWide);
        if (y != row) { const int ty = place(oy + y); j = ty / (2 * kWide), v = ty % (2 * kWide), row = y, column = -1; }
        if (i != column) { column = i; for (int f = 0; f < 6; ++f) for (int k = 0; k < 2; ++k) { const int16_t* p = great.data() + f * S * S + j * S + i + k; lines[f][k] = p[0] * (64 - v) + p[S] * v; } }
        int o[6];
        for (int f = 0; f < 6; ++f) { const int32_t t = lines[f][0] * (64 - u) + lines[f][1] * u; o[f] = t >= 0 ? (t + 2048) / 4096 : -((2048 - t) / 4096); }
        soil[size_t(c)] = lay(g, *season, c, {o[0], o[1], o[2], o[3], o[4], o[5]});
    }
    there[size_t(strip)].store(1, std::memory_order_release);
}

namespace { const Season::Kit* wears(const Season& r, const std::string& nation, int day); }
// ---- The day --------------------------------------------------------------------------------------------------------------
void Campaign::weather() {
    if (!season || !season->ready() || season->kits.empty() || !ground) { skies_.reset(); return; }
    const int day = heaven();
    const auto own = uint32_t(seed ^ seed >> 32);
    const int real = skyShift ? 1 << 28 : skyReal;              // a day that a script has asked for is as it was
    if (sky && !sky->like(own, real, start / 24)) { auto w = sky->another(); w->start(own, real, start / 24), sky = std::move(w), skies_.reset(); }
    if (sea && sea.sky != sky) sea.sky = sky;
    if (farSky && awake() && !farSky->like(own, real, start / 24)) { auto w = farSky->another(); w->start(own, real, start / 24), farSky = std::move(w), skies_.reset(); }
    if (skies_ && skies_->day == day && (sky || skies_->light.size())) return;
    const Ground& g = *ground;
    const Season& r = *season;
    // Yesterday's sheet is written over if nobody else is looking at it: ten megabytes are not asked for anew every day.
    std::shared_ptr<Skies> s = skies_ && skies_.use_count() == 1 && skies_->soil.size() == g.size() ? std::const_pointer_cast<Skies>(skies_) : std::make_shared<Skies>();
    skies_.reset();
    const size_t strips = (g.size() >> 6) + 1;
    if (!s->there) s->there = std::make_unique<std::atomic<uint8_t>[]>(strips);
    for (size_t k = 0; k < strips; ++k) s->there[k].store(0, std::memory_order_relaxed);
    s->ground = ground, s->season = season, s->great.clear();
    s->day = day, s->soil.resize(g.size()), s->low.assign(size_t(S) * S, 0), s->light.resize(size_t(S) * S);
    const auto w = sky ? sky->whole(day) : nullptr;
    if (w) s->low.assign(w->low.begin(), w->low.end());
    else for (int c = 0; c < S * S; ++c) for (int q = 0; q < 4; ++q) {
        const int v = int(luck(own, day * 4 + q, c) % 100);
        s->low[size_t(c)] |= uint8_t((v < r.usual[Season::Low][size_t(c)][size_t(half(day))]) << q | (v < r.usual[Season::Fog][size_t(c)][size_t(half(day))]) << (q + 4));
    }
    if (w) for (auto* f : {&w->mean, &w->least, &w->mud, &w->frost, &w->snow, &w->ice}) s->great.insert(s->great.end(), f->begin(), f->end());
    const auto far = farSky && farSky->ready() && awake() ? farSky->whole(day) : nullptr;
    s->farGreat.clear(), s->farLow.clear(), s->farLight.clear();
    if (far) { s->farLow.assign(far->low.begin(), far->low.end()); for (auto* f : {&far->mean, &far->least, &far->mud, &far->frost, &far->snow, &far->ice}) s->farGreat.insert(s->farGreat.end(), f->begin(), f->end()); }
    // From sunrise to sunset, with the light before and after by which one can still aim: in quarters of an hour.
    const double dip = -0.40910518 * std::cos((calendar::dayOfYear(day) + 10.5) * 0.017202424);
    auto shines = [&](int chart, std::vector<uint8_t>& light) {
        light.resize(size_t(S) * S);
        for (int c = 0; c < S * S; ++c) {
            double lon, lat;
            map::unproject(map::east(chart) + map::kX0 + (c % S + 0.5) * map::kRoot / S, map::kY0 + (c / S + 0.5) * map::kRoot / S, lon, lat);
            const double l = lat * 0.017453293, h = (std::sin(-0.05) - std::sin(l) * std::sin(dip)) / std::max(1e-6, std::cos(l) * std::cos(dip));
            light[size_t(c)] = uint8_t(std::lround(std::acos(std::clamp(h, -1.0, 1.0)) * 24 / 3.14159265358979 * 4));
        }
    };
    shines(0, s->light);
    if (awake()) shines(1, s->farLight);
    s->kits.clear();
    for (auto& n : nations) s->kits.push_back(r.kits.empty() ? nullptr : wears(r, n.name, day));
    skies_ = std::move(s);
    if (cabinets && !monthsSet_) for (int n = 1; n < here(); ++n) if (const int p = cabinets.power[n]; p >= 0) if (const int c = seat(uint8_t(n)); c >= 0) cabinets.states.months[size_t(p)] = marchDays(c);
    monthsSet_ = true;
}

int Campaign::lit(int cell) const { return !skies_ ? 60 : ground->sheet(cell) ? skies_->farLight.empty() ? 52 : skies_->farLight[size_t(nearest(among(*ground, cell)))] : skies_ ? skies_->light[size_t(nearest(among(*ground, cell)))] : 60; }
bool Campaign::dark(int cell) const {
    if (!skies_) return night();
    double lon, lat;
    map::unproject(ground->mapX(cell), ground->mapY(cell), lon, lat);
    const double noon = 13 - lon / 15, late = std::fabs(std::fmod(hour % 24 + 0.5 - noon + 36, 24.0) - 12);          // by German time, an hour ahead of Greenwich
    return late * 8 > lit(cell);
}
int Campaign::fair(int cell, bool high) const {
    if (!skies_) return 100;
    const std::vector<uint8_t>& by = ground->sheet(cell) ? skies_->farLow : skies_->low;
    if (by.empty()) return 100;
    const int low = by[size_t(nearest(among(*ground, cell)))] >> (high ? 4 : 0);
    const int open = 100 - 50 * ((low >> 1 & 1) + (low >> 2 & 1)), need = season->get("short_day", 10) * 4;
    return open * std::clamp(lit(cell) - 8, 0, need - 8) / std::max(1, need - 8);
}

// ---- What it means for whom ----------------------------------------------------------------------------------------------
const Season::Kit& Campaign::kit(uint8_t nation) const {
    static const Season::Kit plain;
    return skies_ && nation < skies_->kits.size() ? *skies_->kits[nation] : plain;
}
namespace {
// The row of that country that holds on that day, else that of everybody who is not named.
const Season::Kit* wears(const Season& r, const std::string& nation, int day) {
    const Season::Kit *best = nullptr, *first = nullptr, *all = nullptr;
    for (auto& k : r.kits) if (k.nation == nation) { if (!first || k.from < first->from) first = &k; if (k.from <= day && (!best || k.from > best->from)) best = &k; } else if (k.nation.empty()) all = &k;
    return best ? best : first ? first : all ? all : &r.kits.front();
}
}
int Campaign::skis(const Unit& u) const {
    const Type& t = types[size_t(u.type)];
    if (!season || t.motorised || t.kind == Type::Fortress) return 0;
    return t.kind == Type::Mountain ? std::max<int>(300, kit(u.nation).skis) : kit(u.nation).skis;
}
int Campaign::pace(const Unit& u, const Soil& s) const {
    const Type& t = types[size_t(u.type)];
    if (t.motorised) {
        const int k = t.armoured ? (2 * s.wheels + s.tracks) / 3 : s.wheels, cold = season ? kit(u.nation).engine - s.night : 0;
        return cold > 0 ? std::max(2, k * (100 - std::min(40, cold * season->warming)) / 100) : k;
    }
    const int k = t.kind == Type::Cavalry ? s.horse : t.horses ? (s.foot + s.horse) / 2 : s.foot;
    return s.snow > 3 && s.ski > k ? k + (s.ski - k) * skis(u) / 1000 : k;
}
int Campaign::afield(int cell, bool tracks, int skis) const {
    const Soil& s = soil(cell);
    const Paces& p = paces();
    const int w = int(tracks ? Mover::Tracks : Mover::Foot), m = p.open[w][s.mud], k = m * p.snow[w][1][std::min<int>(s.snow, 50)] / 100;
    return k + (m - k) * (tracks ? 0 : skis) / 1000;
}
float Campaign::room(const Unit& u, int cell) const {
    const Ground& g = *ground;
    const Land l = Land(g.land[size_t(cell)]);
    if (!skies_ || g.hard.empty() || (l != Land::Wood && l != Land::Marsh)) return 1;
    const int km = g.hard[size_t(cell)] + g.earth[size_t(cell)], need = season->get("wilderness", 25);
    if (km >= need) return 1;
    const float by = float(km) / float(need);
    return by + (1 - by) * float(afield(cell, false, skis(u))) / 100;
}
bool Campaign::bears(int cell, int tons, bool flows) const {
    if (!skies_) return false;
    const int h = soil(cell).ice * (flows ? season->flowing : 100) / 100;
    return h * h * season->ice >= tons * 1000;
}
int64_t Campaign::roadTons(int cell) const {
    const Ground& g = *ground;
    if (!season) return 1 << 30;
    if (g.south() && g.desert[size_t(cell)]) return g.lorries[size_t(cell)];
    const Soil& s = soil(cell);
    const int h = g.hard.empty() ? 50 : g.hard[size_t(cell)], e = g.hard.empty() ? 50 : g.earth[size_t(cell)];
    // Roads run every way: of those that cross a square half lead towards the front.
    const int64_t dry = std::max<int64_t>((int64_t(h) * season->get("hard_road", 1500) + int64_t(e) * season->get("earth_road", 350)) / 16, 0) + season->get("no_road", 40);
    return dry * (s.wheels + s.horse) / 200;
}
Going Campaign::going(const Soil& s) const {
    const int deep = season ? season->deep : 40, soft = season ? season->soft : 15;
    return s.snow >= 20 ? Going::Snow : s.mud >= deep ? Going::Mud : s.frost >= 8 ? Going::Frozen : s.mud >= soft ? Going::Soft : Going::Firm;
}

float Campaign::digs(int cell) const {
    if (!skies_) return 1;
    const Soil& s = soil(cell);
    if (s.frost < season->hard && s.mud < season->deep) return 1;
    return float(s.frost >= season->stone ? season->get("dug_stone", 25) : s.frost >= season->hard ? season->get("dug_hard", 50) : s.mud >= season->deep ? season->get("dug_mud", 60) : 100) / 100;
}

// ---- What will be ----------------------------------------------------------------------------------------------------------
Soil Campaign::usual(int cell, int day) const { return season && season->ready() && !ground->sheet(cell) ? lay(*ground, *season, cell, usually(*season, among(*ground, cell), day)) : Soil{}; }
// A wrong forecast is the right weather a day or two early or late, which is how they mostly went wrong.
int Campaign::slips(int nearest_, int days) const {
    if (days <= 0) return 0;
    const uint32_t h = luck(seed + 501, heaven() * 16 + days, nearest_);
    return float(h % 1000) < 1000 * kRight[std::min(days, 3)] ? 0 : h & 1024 ? 2 : h & 2048 ? 1 : -1;
}
Soil Campaign::ahead(int cell, int days, bool* known) const {
    if (ground->sheet(cell)) {                                  // of that chart nobody has a table of usual years: what is known for three days, and after that what lies there today
        if (known) *known = farSky && days <= 3;
        if (days <= 0 || days > 3 || !farSky || !season || !season->ready()) return soil(cell);
        const Among a = among(*ground, cell);
        return lay(*ground, *season, cell, lieAs(*farSky->whole(heaven() + days + slips(nearest(a), days)), a));
    }
    if (known) *known = true;
    if (days <= 0 || !season || !season->ready()) return soil(cell);
    const int day = heaven();
    const Among a = among(*ground, cell);
    if (days <= 3 && sky) return lay(*ground, *season, cell, lieAs(*sky->whole(day + days + slips(nearest(a), days)), a));
    if (known) *known = false;
    // Beyond that the calendar: what is usual then, and of what is unusual today less every day.
    const Laid now = sky ? lieAs(*sky->whole(day), a) : usually(*season, a, day), was = usually(*season, a, day), then = usually(*season, a, day + days);
    const int left = std::max(0, kLasts - days);
    auto mix = [&](int x, int y, int z) { return z + (x - y) * left / kLasts; };
    Laid l{mix(now.mean, was.mean, then.mean), mix(now.night, was.night, then.night), std::max(0, mix(now.mud, was.mud, then.mud)), std::max(0, mix(now.frost, was.frost, then.frost)), std::max(0, mix(now.snow, was.snow, then.snow)), std::max(0, mix(now.ice, was.ice, then.ice))};
    return lay(*ground, *season, cell, l);
}
Campaign::Outlook Campaign::outlook(int cell, int days) const {
    Outlook o;
    o.soil = ahead(cell, days, &o.known);
    const auto& from = ground->sheet(cell) ? farSky : sky;
    if (!skies_ || !from || days > 3) return o.known = false, o;
    const Among a = among(*ground, cell);
    const auto w = from->whole(heaven() + days + slips(nearest(a), days));
    const int low = w->low[size_t(nearest(a))], rain = a.of(w->rain), mean = a.of(w->mean);
    o.sky = rain >= 20 ? mean < 6 ? Outlook::Snow : Outlook::Rain : a.of(w->cloud) >= 50 ? Outlook::Cloud : Outlook::Clear, o.grounded = low & 6;
    return o;
}
int Campaign::ready(int cell, const Unit& like, int least, int within) const {
    auto good = [&](int d) { return pace(like, ahead(cell, d)) >= least; };
    if (!skies_ || pace(like, soil(cell)) >= least) return 0;
    for (int d = 1; d <= within; d += d < 4 ? 1 : 3) if (good(d) && good(d + 5) && good(d + 10)) return d;
    return -1;
}

// Between which days an army usually gets on there: from spring's last mud until autumn's first. Not the mean of the mud, which shows none of its bad days, but how often columns stick: one day in thirty is
// next to never, and from one in twenty on it may be any week. Both ours; what comes of it: the end of April to the middle of October in the west, from early May in Poland, and from the middle or end
// of May to the second week of October before Moscow, to the second half of it in White Russia and the Ukraine.
states::Months Campaign::marchDays(int cell) const {
    states::Months m;
    if (!season || !season->ready() || cell < 0) return m;
    if (ground->sheet(cell) || (ground->south() && ground->desert[size_t(cell)])) return m.thaw = m.dry = 0, m.mud = 365, m;
    const Among a = among(*ground, cell);
    const int year = calendar::dayOf(1939, 1, 1);
    auto sticks = [&](int d) { return tenths(*season, Season::Stuck, a, year + d); };
    int dry = -1, mud = -1;
    for (int d = 45; d < 200 && dry < 0; ++d) if (sticks(d) < 50 && tenths(*season, Season::Mud, a, year + d) < 50 && sticks(d + 14) < 50) dry = d;      // by the same measure as in autumn: more days that carry than days that do not
    for (int d = 200; d < 365 && mud < 0; ++d) if (sticks(d) >= 50 && (d >= 274 || sticks(d + 21) >= 50)) mud = d;       // before October only what lasts: one wet August among seven, at Vitebsk, is no autumn
    m.dry = int16_t(dry < 0 ? 180 : dry), m.mud = int16_t(mud < 0 ? 365 : mud), m.thaw = int16_t(std::max(0, m.dry - 70));
    return m;
}
// Of a way from one place to another: it is dry when all of it is, and over when one part of it is.
states::Months Campaign::marchDays(int from, int to) const {
    states::Months m = marchDays(from);
    if (from < 0 || to < 0) return m;
    const Ground& g = *ground;
    for (int k = 1; k <= 2; ++k) {
        const states::Months o = marchDays((g.y(from) + (g.y(to) - g.y(from)) * k / 2) * g.w + g.x(from) + (g.x(to) - g.x(from)) * k / 2);
        m.dry = std::max(m.dry, o.dry), m.mud = std::min(m.mud, o.mud), m.thaw = std::max(m.thaw, o.thaw);
    }
    return m;
}
int Campaign::hardened(uint8_t n, int cell, int days) const {
    constexpr int kHard = 10, kLong = 60, kWinter = 50, kShiver = 5;               // cm; days beyond which nobody counts on frost; tenths of points: short days and cold, and for each degree below what the men are dressed for. Ours
    if (!skies_ || cell < 0 || soil(cell).frost < kHard || days > kLong) return -1;
    int night = soil(cell).night;
    for (int d = 5; d <= std::max(14, days); d += 5) { const Soil s = ahead(cell, d); if (s.frost < kHard || s.mud >= 15) return -1; night = std::min<int>(night, s.night); }
    return std::min(150, kWinter + kShiver * std::max(0, kit(n).coat - night));
}
int Campaign::bog(int cell) const {
    if (!skies_ || cell < 0) return 0;
    auto by = [](const Soil& s) { return 100 - (s.foot + s.horse) / 2; };
    return std::max(by(soil(cell)), by(ahead(cell, 3)));
}
int Campaign::spoilt(int cell, const Unit& like, int below, int within) const {
    auto bad = [&](int d) { return pace(like, ahead(cell, d)) < below; };
    if (!skies_ || pace(like, soil(cell)) < below) return skies_ ? 0 : -1;
    for (int d = 1; d <= within; d += d < 4 ? 1 : 3) if (bad(d) && bad(d + 5)) return d;
    return -1;
}

// What an army of the player's says of the ground, once each time it turns, and all that say the same in one sentence. Only those with an enemy before them, and only what lasts for two days.
void Campaign::turns() {
    if (!skies_ || !war(player) || quiet_[player]) return;
    struct Says { std::vector<int> who; int pace = 0, days = -1; };
    std::map<Going, Says> all;
    for (size_t h = 0; h < hqs.size(); ++h) {
        const Hq& q = hqs[h];
        if (q.nation != player || q.level != 2 || q.cell < 0 || empty(int(h)) || expected(player, q.cell, 12) <= 0) continue;
        auto t = std::find_if(grounds.begin(), grounds.end(), [&](const Told& k) { return k.hq == int32_t(h); });
        // What has been said holds until it is clearly over: snow that settles by a few centimetres, or a drier day, is no news.
        auto as = [&](const Soil& s) { return t != grounds.end() && ((t->what == Going::Snow && s.snow >= 12) || (t->what == Going::Mud && s.mud >= season->deep - 12)) ? t->what : going(s); };
        const Going now = as(soil(q.cell));
        if (t == grounds.end()) { grounds.push_back({int32_t(h), now, hour}); if (now != Going::Mud && now != Going::Snow) continue; t = grounds.end() - 1; }        // firm ground is no news
        else if (t->what == now || hour < t->hour + 48) { if (t->what == now) t->hour = hour; continue; }
        else if (as(ahead(q.cell, 1)) != now) continue;      // gone again tomorrow, as far as anybody can say
        const Going before = t->what;
        t->what = now, t->hour = hour;
        // Soft ground, or snow after frost, changes little. That mud has dried or frozen, he will want to know.
        if (now == Going::Soft || (now == Going::Frozen && before != Going::Mud && before != Going::Snow) || (now == Going::Firm && before == Going::Soft)) continue;
        const Unit *slow = nullptr;
        for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && (!slow || pace(u, u.cell) < pace(*slow, slow->cell))) slow = &u;
        if ((now == Going::Mud || now == Going::Snow) && (!slow || pace(*slow, slow->cell) >= 90)) continue;       // on skis one gets on
        Says& s = all[now];
        s.who.push_back(int(h));
        if (slow) { s.pace = std::max(s.pace, pace(*slow, slow->cell)); if (now == Going::Mud || now == Going::Snow) s.days = std::max(s.days, ready(slow->cell, *slow, 75)); }
    }
    for (auto& [now, s] : all) {
        std::string who = s.who.size() == 1 ? hqs[size_t(s.who[0])].name : s.who.size() == 2 ? hqs[size_t(s.who[0])].name + " and " + hqs[size_t(s.who[1])].name : hqs[size_t(s.who[0])].name + " and " + std::to_string(s.who.size() - 1) + " other armies";
        const bool one = s.who.size() == 1;
        const std::string at = beside(hqs[size_t(s.who[0])].cell);
        std::string text;
        if (now == Going::Mud || now == Going::Snow) {
            text = std::string(now == Going::Mud ? "Deep mud " : "Deep snow ") + at + ": " + who + (one ? " marches" : " march") + (s.pace >= 75 ? " more slowly" : " at " + std::string(s.pace >= 60 ? "two thirds" : s.pace >= 42 ? "half" : s.pace >= 28 ? "a third" : "a quarter") + " of the usual pace") + ", and supplies come up as slowly.";
            if (s.days > 6) { const calendar::Date d = calendar::dateOf(heaven() + s.days); text += " It usually lasts until " + std::string(d.day <= 10 ? "early " : d.day <= 20 ? "the middle of " : "late ") + calendar::monthName(d.month) + "."; }
        } else text = now == Going::Frozen ? "The ground has frozen " + at + " and carries lorries and guns again: " + who + (one ? " can move." : " can move.") : "The roads have dried " + at + ": " + who + (one ? " marches at its full pace again." : " march at their full pace again.");
        say(Event::Note, player, hqs[size_t(s.who[0])].cell, 1, text, true).hq = s.who[0];
    }
}

// ---- The cold --------------------------------------------------------------------------------------------------------------
void Campaign::cold() {
    if (!skies_) return;
    if (frozen.size() != kNations) frozen.assign(kNations, 0);
    const int bitten = season->get("bitten", 90), billets = season->get("billets", 15), worn = std::max(1, season->get("worn", 3)), engines = season->get("engines", 3);
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (!u.inField() || !war(u.nation) || quiet_[u.nation] || u.state == State::Mobilising) continue;
        const Soil& s = soil(u.cell);
        const Season::Kit& k = kit(u.nation);
        const Type& t = types[size_t(u.type)];
        const bool front = hostileNear(u.cell, u.nation) > 0, open = front || u.next >= 0;
        if (const int c = k.engine - s.night; c > 0 && u.tanks > 0) { const int n = std::min<int>(u.tanks, draw(float(u.tanks * c * engines) / 1000 * (open ? 1.0f : 0.5f), int(i), 91)); u.tanks = int16_t(u.tanks - n), u.broken = int16_t(u.broken + n); }
        const int c = k.coat - (t.kind == Type::Mountain ? 4 : 0) - s.night;
        if (c <= 0) continue;
        // Who has dug himself in has a roof and a stove; who is hungry freezes sooner; a town takes many in.
        float part = open ? 1 - 0.5f * float(u.dug) / 1000 : float(billets) / 100;
        if (const int q = ground->city[size_t(u.cell)]; q >= 0 && ground->cities[size_t(q)].people >= 40) part *= 0.4f;
        if (u.supply < 300) part *= 1.5f;
        const int n = std::min<int>(u.men, draw(float(u.men) * float(c * bitten) * part / 1e6f, int(i), 90));
        shareLoss(int(i), float(n) / float(std::max(1, u.men)), false);
        u.men -= n, u.toll += n, nations[u.nation].dead += n, frozen[u.nation] += n;
        u.spent = int16_t(std::min(900, u.spent + draw(float(c) * part / float(worn), int(i), 92)));
    }
}
}  // namespace campaign
