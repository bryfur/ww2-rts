#include "weather.hpp"
#include "calendar.hpp"
#include "codec.hpp"
#include "land.hpp"
#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace map {
namespace { constexpr int kPool = 7 * 365; }                // days of the table a week may be drawn from

float Weather::worth(Field f, uint8_t byte) {
    const auto v = float(byte);
    switch (f) {
        case Mean: case Least: return v / 2 - 60;
        case Rain: return v * v / 625;
        case Cloud: return v / 100;
        case WindX: case WindY: return (v - 128) / 3;
        case Soil: return v / 400;
        default: return v;
    }
}

bool Weather::open(const std::string& path, std::string& error) {
    std::ifstream f(path, std::ios::binary);
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    table_ = std::make_shared<Table>();
    Table& t = *table_;
    if (b.empty() && (t.file = openSource(path + ".parts"))) {
        std::vector<uint8_t> room;
        uint32_t h[6];                                  // two words of magic, the side, the days, the first of them, days to a part
        const uint8_t* p = t.file->read(0, sizeof h, room);
        if (p) std::memcpy(h, p, sizeof h);
        if (!p || std::memcmp(h, "WW2SKYP", 8) || h[2] != uint32_t(kSide) || h[4] < 19360101 || h[4] > 19390101 || h[4] % 10000 != 101 || h[3] < 2500 || h[3] > 100000 || h[5] != kPart) { table_.reset(), error = path + ".parts is not a weather file of this version"; return false; }
        t.parts.resize((h[3] + kPart - 1) / kPart);
        if (!(p = t.file->read(sizeof h, t.parts.size() * sizeof(Part), room))) { table_.reset(), error = path + ".parts is cut short"; return false; }
        std::memcpy(t.parts.data(), p, t.parts.size() * sizeof(Part));
        t.data.resize(size_t(h[3]) * kSide * kSide * kFields), t.here = std::make_unique<std::atomic<bool>[]>(t.parts.size());
        t.days = int(h[3]), t.first = -calendar::dayOf(int(h[4] / 10000), 1, 1);
        return true;
    }
    if (b.size() < 24 || std::memcmp(b.data(), "WW2SKY1", 8)) { table_.reset(), error = "cannot read " + path; return false; }
    uint32_t h[4];
    std::memcpy(h, b.data() + 8, 16);
    t.data.resize(size_t(h[1]) * kSide * kSide * kFields);
    if (h[0] != uint32_t(kSide) || h[2] < 19360101 || h[2] > 19390101 || h[2] % 10000 != 101 || h[1] < 2500 || ZSTD_decompress(t.data.data(), t.data.size(), b.data() + 24, h[3]) != t.data.size()) { table_.reset(), error = path + " is not a weather file of this version"; return false; }
    t.days = int(h[1]), t.first = -calendar::dayOf(int(h[2] / 10000), 1, 1);          // Europe's table begins with 1939, Asia's with 1937
    return true;
}
std::shared_ptr<Weather> Weather::of(const std::string& path, std::string& error) {
    static std::mutex one;
    static std::vector<std::pair<std::string, std::weak_ptr<Table>>> open_;
    std::lock_guard l(one);
    auto w = std::make_shared<Weather>();
    for (auto& [p, t] : open_) if (p == path) if ((w->table_ = t.lock())) return w;
    if (!w->open(path, error)) return nullptr;
    std::erase_if(open_, [&](auto& o) { return o.first == path; });
    open_.push_back({path, w->table_});
    return w;
}
std::shared_ptr<Weather> Weather::another() const {
    auto w = std::make_shared<Weather>();
    w->table_ = table_, w->seed_ = seed_, w->real_ = real_, w->begin_ = begin_;
    return w;
}
bool Weather::split(const std::string& path, const std::string& to, std::string& error) {
    Weather w;
    if (!w.open(path, error) || w.table_->file) return false;
    const Table& t = *w.table_;
    const size_t day = size_t(kSide) * kSide, n = size_t(t.days + kPart - 1) / kPart;
    std::vector<Part> parts(n);
    std::vector<uint8_t> all;
    const uint32_t h[4] = {uint32_t(kSide), uint32_t(t.days), uint32_t(calendar::dateOf(-t.first).year * 10000 + 101), kPart};
    for (size_t k = 0; k < n; ++k) {
        const size_t from = k * kPart, days = std::min<size_t>(kPart, size_t(t.days) - from);
        std::vector<uint8_t> raw, z;
        for (int f = 0; f < kFields; ++f) { const auto a = t.data.begin() + long((size_t(f) * size_t(t.days) + from) * day); raw.insert(raw.end(), a, a + long(days * day)); }
        z.resize(ZSTD_compressBound(raw.size())), z.resize(ZSTD_compress(z.data(), z.size(), raw.data(), raw.size(), 19));
        parts[k] = {8 + sizeof h + n * sizeof(Part) + all.size(), uint32_t(z.size()), 0}, all.insert(all.end(), z.begin(), z.end());
    }
    std::ofstream f(to, std::ios::binary);
    f.write("WW2SKYP", 8), f.write(reinterpret_cast<const char*>(h), sizeof h), f.write(reinterpret_cast<const char*>(parts.data()), long(n * sizeof(Part))), f.write(reinterpret_cast<const char*>(all.data()), long(all.size())), f.close();
    Weather back;
    const auto end = to.rfind(".parts");
    if (!f || end == std::string::npos || !back.open(to.substr(0, end), error) || !back.table_->file) return false;
    back.rest();
    return back.table_->data == t.data;
}
void Weather::need(int k) const {
    Table& t = *table_;
    if (t.here[size_t(k)].load(std::memory_order_acquire)) return;
    const size_t day = size_t(kSide) * kSide, from = size_t(k) * kPart, days = std::min<size_t>(kPart, size_t(t.days) - from);
    std::vector<uint8_t> room, raw(days * day * kFields);
    const Part& p = t.parts[size_t(k)];
    const uint8_t* b = t.file->read(p.at, p.packed, room);
    if (!b || ZSTD_decompress(raw.data(), raw.size(), b, p.packed) != raw.size()) { fprintf(stderr, "the weather of days %zu to %zu is damaged\n", from, from + days); abort(); }       // a war with other weather would be another war
    std::lock_guard l(t.one);
    if (t.here[size_t(k)]) return;
    for (size_t f = 0; f < kFields; ++f) std::memcpy(t.data.data() + (f * size_t(t.days) + from) * day, raw.data() + f * days * day, days * day);
    t.here[size_t(k)].store(true, std::memory_order_release);
}
void Weather::rest() const {
    if (table_ && table_->file) for (size_t k = 0; k < table_->parts.size(); ++k) need(int(k));
}
void Weather::start(uint32_t seed, int real, int day) {
    std::lock_guard l(mutex_);
    seed_ = seed, real_ = real, begin_ = day, grounds_.clear(), wholes_.clear();
}

const uint8_t* Weather::page(Field f, int day) const {
    const Table& t = *table_;
    const int d = std::clamp(day, 0, t.days - 1);
    if (t.file) need(d / kPart);
    return t.data.data() + (size_t(f) * size_t(t.days) + size_t(d)) * kSide * kSide;
}
float Weather::raw(Field f, int day, int cell) const { return worth(f, page(f, day)[cell]); }

// Weeks of eight days, each from a year of its own, run into each other over two days.
int Weather::source(int day, int& other, float& mix) const {
    const int own = table_->first + day, late = day - begin_;
    const bool known = own >= 0 && own < table_->days;
    other = own, mix = 0;
    if (late < real_ && known) return own;
    auto drawn = [&](int week) {
        const uint32_t h = mix32(week, 0, seed_ * 2 + 1);
        const int season = (own % 365 + 365) % 365 + int(h >> 8) % 11 - 5;
        return ((int(h % 7) * 365 + season) % kPool + kPool) % kPool;
    };
    const int since = late - real_, week = since >= 0 ? since / 8 : -((7 - since) / 8), in = since - week * 8;
    if (in < 2) other = week ? drawn(week - 1) : known ? own : drawn(week), mix = in ? 0.33f : 0.67f;
    return drawn(week);
}
float Weather::value(Field f, int day, int cell) const {
    int other;
    float mix;
    const int s = source(day, other, mix);
    const float v = raw(f, s, cell);
    return mix > 0 ? v + (raw(f, other, cell) - v) * mix : v;
}

// The ground remembers: rain that has not dried, cold that has not thawed. Worked out from the hundred days before.
// The constants are ours, set so that October 1941 before Moscow is mud, January 1940 frozen, and September 1939 dry.
std::shared_ptr<const Weather::Ground> Weather::ground(int day) const {
    {
        std::lock_guard l(mutex_);
        for (auto& g : grounds_) if (g.first == day) return g.second;
    }
    auto g = std::make_shared<Ground>();
    const int from = day - begin_ > 100 || begin_ < -table_->first ? day - 100 : std::max(day - 100, -table_->first);        // not from before the table, unless the war itself begins there
    constexpr size_t N = size_t(kSide) * kSide;
    // Day by day, all squares at once: where a day comes from is the same for each of them.
    std::vector<float> wet(N), cold(N), got[3];
    auto read = [&](Field f, int d, std::vector<float>& to) {
        int other;
        float mix;
        const int s = source(d, other, mix);
        const uint8_t *a = page(f, s), *b = mix > 0 ? page(f, other) : a;
        to.resize(N);
        for (size_t c = 0; c < N; ++c) { const float v = worth(f, a[c]); to[c] = mix > 0 ? v + (worth(f, b[c]) - v) * mix : v; }
    };
    read(Soil, from, got[0]), read(Snow, from, got[1]);
    for (size_t c = 0; c < N; ++c) wet[c] = std::clamp((got[0][c] - 0.27f) * 220, 0.0f, 30.0f), g->frost[c] = 0, g->ice[c] = 0, g->snow[c] = got[1][c];
    for (int d = from; d < day; ++d) {
        read(Mean, d, got[0]), read(Rain, d, got[1]);
        for (size_t c = 0; c < N; ++c) {
            const float t = got[0][c], rain = got[1][c];
            float &frost = g->frost[c], &ice = g->ice[c], &snow = g->snow[c], in = 0;
            if (t < 0.6f) snow = snow * 0.97f + rain * 0.95f;                               // fresh snow settles
            else { const float melt = std::min(snow, 0.7f * t + 0.1f * rain); snow -= melt, in = rain + melt * 2.2f; }
            frost = t < 0 ? std::min(120.0f, frost - 0.75f * t / (1 + snow / 9)) : std::max(0.0f, frost - 1.5f * t);
            // Ice: the water has to cool first, then it grows with the root of the cold; it thaws from above and below, 0.7 cm for a degree and day.
            const float more = std::max(0.0f, cold[c] - t - 8);
            cold[c] = std::clamp(cold[c] - t, 0.0f, 8.0f);
            ice = t < 0 ? std::sqrt(ice * ice + 5.3f * more) : std::max(0.0f, ice - 0.7f * t);
            wet[c] = std::clamp(wet[c] + in - (frost > 3 ? 0.2f : 1.3f + 0.17f * std::max(0.0f, t) + 0.05f * wet[c]), 0.0f, 34.0f);
        }
    }
    for (size_t c = 0; c < N; ++c) {
        const float soft = std::clamp((wet[c] - 3) / 22, 0.0f, 1.0f);
        g->mud[c] = soft * soft * (3 - 2 * soft) * std::clamp(1 - g->frost[c] / 7, 0.06f, 1.0f);
    }
    std::lock_guard l(mutex_);
    if (grounds_.size() > 12) grounds_.erase(grounds_.begin());
    grounds_.push_back({day, g});
    return g;
}

namespace {
constexpr float kLowCloud = 0.82f, kFog = 0.97f, kPours = 2.5f, kDrowns = 6;       // share of the sky under cloud from which the base lies under 600 m, and under some 300; mm of rain an hour. As in Sky::flying(); the second of each is for high bombers, ours
}
float Weather::fallen(int c, int day, int quarter) const {
    // Rain comes in spells: each quarter of a day gets its share, drawn for each square.
    float sum = 0, mine = 0;
    for (int k = 0; k < 4; ++k) { const float r = unit32(mix32(c, (day - begin_) * 4 + k, seed_ + 77)); const float w = r * r * r; sum += w, mine = k == quarter ? w : mine; }
    return mine / (sum + 1e-4f);
}
std::shared_ptr<const Weather::Whole> Weather::whole(int day) const {
    {
        std::lock_guard l(mutex_);
        for (auto& w : wholes_) if (w.first == day) return w.second;
    }
    const auto g = ground(day);
    auto w = std::make_shared<Whole>();
    auto round = [](float v) { return int16_t(std::floor(v + 0.5f)); };
    constexpr size_t N = size_t(kSide) * kSide;
    int other;
    float mix;
    const int s = source(day, other, mix);
    auto read = [&](Field f, auto&& put) {
        const uint8_t *a = page(f, s), *b = mix > 0 ? page(f, other) : a;
        for (size_t c = 0; c < N; ++c) { const float v = worth(f, a[c]); put(c, mix > 0 ? v + (worth(f, b[c]) - v) * mix : v); }
    };
    std::vector<float> rain_(N);
    read(Mean, [&](size_t c, float v) { w->mean[c] = round(v * 10); }), read(Least, [&](size_t c, float v) { w->least[c] = round(v * 10); }), read(Rain, [&](size_t c, float v) { rain_[c] = v, w->rain[c] = round(v * 10); });
    read(Cloud, [&](size_t c, float v) {
        const float falls = std::max(0.0f, rain_[c] - 0.6f) / 6, over = v * 0.9f;
        unsigned low = 0;
        for (int q = 0; q < 4; ++q) {
            const float rain = falls > 0 ? falls * fallen(int(c), day, q) : 0, cloud = std::min(1.0f, over + std::min(0.5f, rain * 0.6f)) + 0.24f * std::min(2.0f, rain);        // rain brings the cloud down with it, as in look()
            low |= unsigned(cloud > kLowCloud || rain > kPours) << q | unsigned(cloud > kFog + 0.12f || rain > kDrowns) << (q + 4);
        }
        w->low[c] = uint8_t(low), w->cloud[c] = round(std::min(1.0f, v) * 100);
    });
    for (size_t k = 0; k < N; ++k) w->mud[k] = round(g->mud[k] * 1000), w->frost[k] = round(std::min(300.0f, g->frost[k]) * 10), w->snow[k] = round(std::min(300.0f, g->snow[k]) * 10), w->ice[k] = round(std::min(300.0f, g->ice[k]) * 10);
    std::lock_guard l(mutex_);
    if (wholes_.size() > 7) wholes_.erase(wholes_.begin());
    wholes_.push_back({day, w});
    return w;
}

float Weather::month(double hours) {
    const int day = int(std::floor(hours / 24));
    const calendar::Date d = calendar::dateOf(day);
    return float(d.month + (d.day - 1 + hours / 24 - day) / calendar::daysIn(d.year, d.month));
}

void Weather::sunAt(double hours, double lon, double lat, float& height, float& turn) {
    const double rad = 3.14159265358979 / 180, date = calendar::dayOfYear(int(std::floor(hours / 24))) + hours / 24 - std::floor(hours / 24), dip = -23.44 * std::cos((date + 10) * 360 / 365.25 * rad) * rad;
    const double b = (date - 81) * 360 / 364 * rad, late = 9.87 * std::sin(2 * b) - 7.53 * std::cos(b) - 1.5 * std::sin(b);       // minutes the sundial is fast
    const double noon = hours - 1 + lon / 15 + late / 60, a = (noon - 12) * 15 * rad, l = lat * rad;                             // German time is an hour ahead of Greenwich
    const double s = std::sin(l) * std::sin(dip) + std::cos(l) * std::cos(dip) * std::cos(a);
    height = float(std::asin(std::clamp(s, -1.0, 1.0)));
    turn = float(std::atan2(-std::cos(dip) * std::sin(a), std::sin(dip) * std::cos(l) - std::cos(dip) * std::cos(a) * std::sin(l)));
}

namespace {
// The table knows the rain of a day and of 256 km. Real rain falls in bands and showers, some tens of kilometres wide, that come over with the west wind.
// This is how many times the mean falls here and now: nothing over most of the land, much in the core of a shower, and one in the mean. The lighter the rain
// of the day, the less of the land gets any of it. Sizes and speed are ours.
float shower(double hours, double x, double y, float mean, uint32_t seed) {
    if (mean <= 0.01f) return 1;
    auto knot = [&](int32_t i, int32_t j, int32_t k, uint32_t s) { return unit32(mix32(i, j, s ^ uint32_t(k) * 0x9e3779b1u)); };
    auto noise = [&](double u, double v, double t, uint32_t s) {
        const double fu = std::floor(u), fv = std::floor(v), ft = std::floor(t);
        auto ease = [](double q) { return float(q * q * (3 - 2 * q)); };
        const float a = ease(u - fu), b = ease(v - fv), c = ease(t - ft);
        float sum = 0;
        for (int k = 0; k < 2; ++k) for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) sum += (i ? a : 1 - a) * (j ? b : 1 - b) * (k ? c : 1 - c) * knot(int32_t(fu) + i, int32_t(fv) + j, int32_t(ft) + k, s);
        return sum;
    };
    const double east = x - hours * 38000, north = y - hours * 9000;        // some 10 m/s
    // Two sizes of it, brought to a mean of 0 and a spread of 1.
    const float z = ((noise(east / 70000, north / 110000, hours / 5, seed + 901) - 0.5f) * 0.62f + (noise(east / 21000, north / 24000, hours / 1.6, seed + 902) - 0.5f) * 0.38f) / 0.137f;
    const float share = std::clamp(0.14f + 0.36f * mean, 0.14f, 0.7f);
    // Above which z lies this share, and the mean of what stands out above it, for a normal spread.
    const float p = std::min(share, 1 - share), t = std::sqrt(-2 * std::log(p)), q = t - (2.30753f + 0.27061f * t) / (1 + 0.99229f * t + 0.04481f * t * t), edge = share < 0.5f ? q : -q;
    const float over = 0.398942f * std::exp(-edge * edge / 2) - edge * share;
    return std::max(0.0f, z - edge) / over;
}
}  // namespace

Sky Weather::look(double hours, double x, double y, int slip, bool bands) const {
    Sky s;
    double lon, lat;
    unproject(x, y, lon, lat);
    x -= east(chartOf(x));                                      // a table is of one chart, and counts within it
    sunAt(hours, lon, lat, s.sun, s.sunTurn);
    if (!ready()) return s;
    const int day = int(std::floor(hours / 24));
    const auto h = float(hours - day * 24.0);
    const double u = std::clamp((x - kX0) / kRoot * kSide - 0.5, 0.0, kSide - 1.001), v = std::clamp((y - kY0) / kRoot * kSide - 0.5, 0.0, kSide - 1.001);
    const int i = int(u), j = int(v);
    const float fx = float(u - i), fy = float(v - j);
    const auto g0 = ground(day), g1 = ground(day + 1);
    auto over = [&](auto&& f) { const int c = j * kSide + i; return (f(c) * (1 - fx) + f(c + 1) * fx) * (1 - fy) + (f(c + kSide) * (1 - fx) + f(c + kSide + 1) * fx) * fy; };
    auto field = [&](Field f, int d) { return over([&](int c) { return value(f, d + slip, c); }); };
    // Days run into each other at midnight; within a day, warmest at three in the afternoon.
    auto smooth = [&](Field f) { const float now = field(f, day); return h < 6 ? now + (field(f, day - 1) - now) * (6 - h) / 12 : h > 18 ? now + (field(f, day + 1) - now) * (h - 18) / 12 : now; };
    const float mean = smooth(Mean), swing = std::clamp(mean - smooth(Least), 0.5f, 9.0f);
    s.celsius = mean + swing * std::cos((h - 15) * 0.261799f);
    s.windX = smooth(WindX), s.windY = smooth(WindY);
    const int quarter = std::clamp(int(h / 6), 0, 3);
    auto fall = [&](int q) { const int d = q < 0 ? day - 1 : q > 3 ? day + 1 : day; return over([&](int c) { return std::max(0.0f, value(Rain, d + slip, c) - 0.6f) * fallen(c, d + slip, (q + 4) % 4) / 6; }); };
    const float in = h / 6 - float(quarter), here = fall(quarter);
    s.rain = in < 0.2f ? here + (fall(quarter - 1) - here) * (0.2f - in) * 2.5f : in > 0.8f ? here + (fall(quarter + 1) - here) * (in - 0.8f) * 2.5f : here;
    if (bands) s.rain = std::min(14.0f, s.rain * shower(hours + slip * 24.0, x, y, s.rain, seed_));
    if (s.rain < 0.05f) s.rain = 0;
    s.cloud = std::clamp(smooth(Cloud) * 0.9f + std::min(0.5f, s.rain * 0.6f), 0.0f, 1.0f);
    s.base = s.cloud < 0.3f ? 9999 : std::max(120.0f, 1500 - 1100 * s.cloud - 260 * std::min(2.0f, s.rain));
    const float k = h / 24;
    auto lie = [&](auto Ground::*m) { return over([&](int c) { const float a = ((*g0).*m)[size_t(c)], b = ((*g1).*m)[size_t(c)]; return a + (b - a) * k; }); };
    s.mud = lie(&Ground::mud), s.frost = lie(&Ground::frost), s.snow = lie(&Ground::snow), s.ice = lie(&Ground::ice);
    if (s.rain > 0 && s.frost < 2) s.mud = std::min(1.0f, s.mud + 0.05f * std::min(3.0f, s.rain));           // slippery at once
    return s;
}
Sky Weather::at(double hours, double x, double y) const { return look(hours, x, y, 0); }
Sky Weather::broad(double hours, double x, double y) const { return look(hours, x, y, 0, false); }

Sky Weather::forecast(double now, double then, double x, double y) const {
    // A wrong forecast is the right weather a day or two early or late, which is how they mostly went wrong.
    const int lead = std::max(0, int(std::ceil((then - now) / 24)));
    const auto issued = int(std::floor(now / 24)) - begin_;
    const int region = int((x - east(chartOf(x)) - kX0) / kRoot * 8) * 8 + int((y - kY0) / kRoot * 8);
    const uint32_t h = mix32(issued * 16 + lead, region, seed_ + 501);
    static constexpr float right[] = {1, 0.8f, 0.65f, 0.5f, 0.4f, 0.33f};
    if (unit32(h) < right[std::min(lead, 5)]) return look(then, x, y, 0);
    return look(then, x, y, h & 1 ? 2 : h & 2 ? 1 : -1);
}

int Weather::going(const Sky& s, Surface on, Mover who) {
    // Per cent of the dry speed on the same ground: at full mud, and in deep snow (50 cm). Ours, after the usual accounts: lorries
    // stop first, tracks labour, horses and men get through.
    static constexpr int mud[3][4] = {{96, 96, 94, 98}, {82, 78, 62, 85}, {62, 48, 10, 42}};       // made road, rolled stone, earth
    static constexpr int cross[4] = {55, 42, 5, 34}, road[4] = {62, 58, 48, 80}, deep[4] = {33, 38, 7, 58};      // off the road in mud; on roads and off them in snow
    const int w = int(who), k = on == Surface::Count ? 3 : on == Surface::Dirt ? 2 : on == Surface::Macadam ? 1 : 0;
    float v = 1 - s.mud * float(100 - (k == 3 ? cross[w] : mud[k][w])) / 100;
    const float white = std::clamp((s.snow - 3) / 47, 0.0f, 1.0f);
    v *= 1 - white * float(100 - (k == 3 ? deep[w] : road[w])) / 100;
    if (s.frost > 1 && s.snow < 3 && s.celsius < 1 && who != Mover::Foot) v *= 0.92f;               // hard ruts and ice
    return std::clamp(int(v * 100 + 0.5f), 2, 100);
}

}  // namespace map
