#include "globe.hpp"
#include "ball.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <tuple>
#include <unordered_map>
#include <zstd.h>

namespace map {
namespace {
using Row = std::unordered_map<std::string, std::string>;
std::vector<Row> table(const std::string& name) {
    std::ifstream f("data/world/" + name);
    std::vector<Row> out;
    std::vector<std::string> head;
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#') continue;
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else if (k != '\r') c.back() += k;
        if (head.empty()) { head = c; continue; }
        Row r;
        for (size_t i = 0; i < head.size(); ++i) r[head[i]] = i < c.size() ? c[i] : "";
        out.push_back(std::move(r));
    }
    return out;
}
std::vector<std::string> split(const std::string& s, char by) {
    std::vector<std::string> c(1);
    for (char k : s) if (k == by) c.emplace_back(); else c.back() += k;
    return c;
}
uint32_t pale(uint32_t c, double k) {           // towards paper
    uint32_t o = 0xff000000u;
    const int paper[3] = {214, 204, 180};
    for (int i = 0; i < 3; ++i) { const int v = int(c >> 8 * i & 255); o |= uint32_t(std::lround(v + (paper[i] - v) * k)) << 8 * i; }
    return o;
}
const char* const kDay[2] = {"_1936", "_1939"};
std::string of(const std::string& id) {         // whose
    static const std::unordered_map<std::string, std::string> all{{"GB", "British"}, {"FR", "French"}, {"IT", "Italian"}, {"JP", "Japanese"}, {"NL", "Dutch"}, {"PT", "Portuguese"}, {"BE", "Belgian"}, {"ES", "Spanish"},
        {"US", "American"}, {"DK", "Danish"}, {"AU", "Australian"}, {"NZ", "New Zealand's"}, {"ZA", "South African"}, {"NO", "Norwegian"}, {"SU", "Soviet"}, {"CN", "Chinese"}, {"EG", "Egyptian"}, {"DE", "German"}};
    const auto i = all.find(id);
    return i == all.end() ? "" : i->second;
}
// "China, occupied by Japan" and "Manchukuo (Manchuria, taken from China by Japan)": the name, and what stands under it.
std::pair<std::string, std::string> parted(const std::string& s) {
    const size_t i = s.find(" ("), k = s.find(", ");
    if (i < k && s.back() == ')') return {s.substr(0, i), s.substr(i + 2, s.size() - i - 3)};
    return k == std::string::npos ? std::pair{s, std::string()} : std::pair{s.substr(0, k), s.substr(k + 2)};
}
}  // namespace

uint16_t Globe::realm(const std::string& id) const {
    for (size_t i = 1; i < realms.size(); ++i) if (realms[i].id == id) return uint16_t(i);
    return 0;
}

bool Globe::open(const std::string& path) {
    file_ = openSource(path);
    std::vector<uint8_t> room;
    const uint8_t* p = file_ ? file_->read(0, 20, room) : nullptr;
    if (!p || std::memcmp(p, "WW2GLOB1", 8)) { file_.reset(); return false; }
    uint32_t n[3];
    std::memcpy(n, p + 8, 12);
    const size_t head = 28 * size_t(n[0]) + 32 * size_t(n[1]) + 32 * size_t(n[2]);
    if (n[0] > 100 || n[1] > 100000 || n[2] > 100 || !(p = file_->read(20, head, room))) { file_.reset(); return false; }
    auto name = [](const uint8_t* q) { char b[9] = {}; std::memcpy(b, q, 8); return std::string(b); };
    for (uint32_t i = 0; i < n[0]; ++i, p += 28) {
        Picture v{name(p)};
        uint32_t k[5];
        std::memcpy(k, p + 8, 20), v.width = k[0], v.height = k[1], v.channels = k[2], v.levels = k[3], v.layers = k[4];
        pictures.push_back(v);
    }
    for (uint32_t i = 0; i < n[1]; ++i, p += 32) { Chunk c; std::memcpy(&c, p, sizeof c), chunks.push_back(c); }
    std::unordered_map<std::string, std::vector<uint8_t>> tables;
    struct Blob { std::string name; uint64_t k[3]; };
    std::vector<Blob> blobs;
    for (uint32_t i = 0; i < n[2]; ++i, p += 32) { Blob b{name(p), {}}; std::memcpy(b.k, p + 8, 24), blobs.push_back(b); }
    for (auto& b : blobs) {
        const uint8_t* z = file_->read(b.k[0], b.k[1], room);
        std::vector<uint8_t> out(b.k[2]);
        if (!z || ZSTD_decompress(out.data(), out.size(), z, b.k[1]) != out.size()) { fprintf(stderr, "%s: %s is damaged\n", path.c_str(), b.name.c_str()); file_.reset(); return false; }
        tables[b.name] = std::move(out);
    }
    auto lines = [&](const std::vector<uint8_t>& b, std::vector<Line>& out) {
        const uint8_t *q = b.data(), *end = q + b.size();
        uint32_t count = 0;
        if (b.size() >= 4) std::memcpy(&count, q, 4), q += 4;
        for (; count-- && q + 8 <= end;) {
            uint16_t s[2];
            uint32_t m;
            std::memcpy(s, q, 4), std::memcpy(&m, q + 4, 4), q += 8;
            if (q + size_t(m) * 8 > end) break;
            out.push_back({s[0], s[1], uint32_t(points.size() / 2), m});
            points.resize(points.size() + size_t(m) * 2), std::memcpy(points.data() + points.size() - size_t(m) * 2, q, size_t(m) * 8), q += size_t(m) * 8;
        }
    };
    lines(tables["borders"], borders), lines(tables["rivers"], rivers);
    if (const auto& t = tables["south"]; t.size() > 4) south.resize((t.size() - 4) / 2), std::memcpy(south.data(), t.data() + 4, south.size() * 2);

    // Whose land it is.
    realms.assign(1, {});
    std::unordered_map<std::string, uint16_t> number{{"", 0}};
    const auto rows = table("countries.tsv");
    for (auto& r : rows) number[r.at("id")] = uint16_t(number.size());
    for (auto r : rows) {
        Realm v;
        v.id = r["id"], v.native = r["native"], v.group = r["group"], v.note = r["note"];
        for (int e = 0; e < 2; ++e) {
            const std::string other = e && !r["capital_1939"].empty() ? "_1939" : "";
            v.capital[e] = r["capital" + other], v.lon[e] = std::atof(r["lon" + other].c_str()), v.lat[e] = std::atof(r["lat" + other].c_str());
            v.name[e] = e && !r["name_1939"].empty() ? r["name_1939"] : r["name"];
            v.kind[e] = r[std::string("kind") + kDay[e]], v.under[e] = number[r[std::string("under") + kDay[e]]], v.people[e] = std::atoll(r[std::string("people") + kDay[e]].c_str()), v.government[e] = r[std::string("government") + kDay[e]];
        }
        const auto c = uint32_t(std::strtoul(r["colour"].c_str(), nullptr, 16));
        v.own = 0xff000000u | (c & 255) << 16 | (c & 0xff00) | c >> 16;
        realms.push_back(v);
    }
    for (size_t i = 1; i < realms.size(); ++i) for (int e = 0; e < 2; ++e) {
        uint16_t top = uint16_t(i);
        for (int k = 0; k < 5 && realms[top].under[e]; ++k) top = realms[top].under[e];
        realms[i].holder[e] = top;
    }
    for (size_t i = 1; i < realms.size(); ++i) {
        const Realm& top = realms[realms[i].holder[1] ? realms[i].holder[1] : i];
        const std::string& k = realms[i].kind[1];
        realms[i].colour = &top == &realms[i] || k == "warlord" || k == "rebel" || k == "puppet" ? realms[i].own : pale(top.own, 0.34);
    }
    std::unordered_map<std::string, Row> units, cuts;
    for (auto& r : table("owners.tsv")) units[r.at("adm1")] = r;
    for (auto& r : table("cuts.tsv")) cuts[r.at("id")] = r;
    areas.assign(1, {});
    const auto& text = tables["areas"];
    areaSum = 0xcbf29ce484222325u;
    for (uint8_t c : text) areaSum = (areaSum ^ c) * 0x100000001b3u;
    for (auto& l : split(std::string(text.begin(), text.end()), '\n')) {
        if (l.empty()) continue;
        auto c = split(l, '\t');
        Area a{c[0], {c.begin() + 1, c.end()}};
        for (int e = 0; e < 2; ++e) {
            const std::string o = std::string("owner") + kDay[e], h = std::string("holder") + kDay[e];
            uint16_t own = number[units[a.unit][o]], held = number[units[a.unit][h]];
            for (auto& k : a.cuts) {
                if (const uint16_t v = number[cuts[k][o]]) own = v, held = 0;
                if (const uint16_t v = number[cuts[k][h]]) held = v;
            }
            a.owner[e] = own, a.holder[e] = held && held != own ? held : own;
        }
        areas.push_back(std::move(a));
    }
    for (auto& l : split(std::string(tables["towns"].begin(), tables["towns"].end()), '\n')) if (auto c = split(l, '\t'); c.size() >= 6 && !ball::charted(std::atof(c[0].c_str()), std::atof(c[1].c_str())))
        towns.push_back({std::atof(c[0].c_str()), std::atof(c[1].c_str()), std::atoll(c[3].c_str()), uint8_t(std::atoi(c[2].c_str())), {}, {}, {c[4], c[5]}});
    // Capitals beyond the chart by the table of lands: the town that lies there, or a new one.
    for (size_t i = 1; i < realms.size(); ++i) for (int e = 0; e < 2; ++e) if (const Realm& r = realms[i]; !r.capital[e].empty() && r.kind[e] != "none" && !ball::charted(r.lon[e], r.lat[e])) {
        const bool own = (!r.under[e] && r.kind[e] != "occupied") || r.kind[e] == "puppet", great = r.id == "US" || r.id == "JP" || r.id == "CN";
        Town* best = nullptr;
        for (auto& t : towns) if (std::hypot((t.lon - r.lon[e]) * std::cos(r.lat[e] * 0.01745), t.lat - r.lat[e]) < 0.35 && (!best || t.rank < best->rank)) best = &t;
        if (!best) towns.push_back({r.lon[e], r.lat[e], r.people[e] / 100, uint8_t(own ? 5 : 7), {}, {}, {r.capital[e], r.capital[e]}}), best = &towns.back();
        best->rank = std::min<uint8_t>(best->rank, own ? 5 : 6);
        best->capital[e] = best->capital[e] || own, best->great[e] = best->great[e] || great;
    }
    std::stable_sort(towns.begin(), towns.end(), [](const Town& a, const Town& b) { return std::tuple(!a.great[0] && !a.great[1], a.rank, -a.people) < std::tuple(!b.great[0] && !b.great[1], b.rank, -b.people); });
    for (auto& r : table("groups.tsv")) { int y = 1936, m = 1, d = 1; std::sscanf(r["since"].c_str(), "%d-%d-%d", &y, &m, &d), wholes_.push_back({r["id"], r["name"], number[r["under"]], std::atof(r["lon"].c_str()), std::atof(r["lat"].c_str()), y * 10000 + m * 100 + d}); }
    for (auto& r : table("seas.tsv")) seas_.push_back({Label::Sea, r["name"], "", std::atof(r["lon"].c_str()), std::atof(r["lat"].c_str()), float(std::atof(r["reach"].c_str()) * 1000)});
    for (auto& r : table("occupied.tsv")) told_.push_back({r.at("where"), r.at("year") == "1939", {r.at("label"), r["line"], r.at("text")}});
    return true;
}

bool Globe::read(const Chunk& c, std::vector<uint8_t>& out) const {
    const Picture& v = pictures[c.picture];
    const size_t row = size_t(v.width >> c.level) * v.channels;
    std::vector<uint8_t> room;
    const uint8_t* z = file_ ? file_->read(c.at, c.bytes, room) : nullptr;
    out.resize(row * c.rows);
    if (!z || ZSTD_decompress(out.data(), out.size(), z, c.bytes) != out.size()) return false;
    if (v.name != "area") for (uint32_t y = 0; y < c.rows; ++y) { uint8_t* q = &out[y * row]; for (size_t x = v.channels; x < row; ++x) q[x] = uint8_t(q[x] + q[x - v.channels]); }
    return true;
}

uint16_t Globe::areaAt(double lon, double lat) const {
    if (area.empty()) return 0;
    const int w = 4096, h = 2048, x = int(std::floor((lon + 180) / 360 * w)) & (w - 1), y = std::clamp(int((lat + 90) / 180 * h), 0, h - 1);
    const size_t i = (size_t(y) * w + size_t(x)) * 2;
    const auto a = uint16_t(area[i] | area[i + 1] << 8);
    return a < areas.size() ? a : uint16_t(0);
}

bool Globe::land(double lon, double lat) const {
    if (shore.size() < 2048 * 1024) return false;
    return shore[size_t(std::clamp(int((lat + 90) / 180 * 1024), 0, 1023)) * 2048 + size_t(int(std::floor((lon + 180) / 360 * 2048)) & 2047)] > 127;
}

const Globe::Told* Globe::occupied(uint16_t area, int era) const {
    if (!area || area >= areas.size()) return nullptr;
    const Area& a = areas[area];
    if (a.holder[era] == a.owner[era] && realms[a.owner[era]].kind[era] != "puppet") return nullptr;
    for (auto c = a.cuts.rbegin(); c != a.cuts.rend(); ++c) for (auto& r : told_) if (r.era == era && r.where == *c) return &r.told;
    for (auto& r : told_) if (r.era == era && (r.where == a.unit || r.where == realms[a.owner[era]].id)) return &r.told;
    return nullptr;
}

std::vector<Globe::Label> Globe::labels(int era) const {
    std::vector<Label> out;
    if (area.empty()) return out;
    // On squares of 20 km at the equator: steps to the edge of each realm's land, the nearest way over eight neighbours, east and west shorter to the north.
    constexpr int W = 2048, H = 1024;
    // Each area has the number of what it is named after: its owner, or the piece another's army holds, one number for each text.
    std::vector<uint16_t> named(areas.size(), 0);
    std::vector<const Told*> held;
    for (size_t a = 1; a < areas.size(); ++a) {
        named[a] = areas[a].owner[era];
        if (const Told* t = areas[a].holder[era] != areas[a].owner[era] ? occupied(uint16_t(a), era) : nullptr; t) {
            const auto i = std::find_if(held.begin(), held.end(), [&](const Told* o) { return o->label == t->label && o->line == t->line; });
            named[a] = uint16_t(realms.size() + size_t(i - held.begin()));
            if (i == held.end()) held.push_back(t);
        }
    }
    const size_t count = realms.size() + held.size();
    std::vector<uint8_t> chart(count, 0), beyond(count, 0);
    std::vector<uint16_t> own(size_t(W) * H);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const size_t i = (size_t(y) * 2 * 4096 + size_t(x) * 2) * 2;
        const auto a = uint16_t(area[i] | area[i + 1] << 8);
        const uint16_t o = a < areas.size() ? named[a] : uint16_t(0);
        own[size_t(y) * W + size_t(x)] = o, (ball::european((x + 0.5) * 360 / W - 180, (y + 0.5) * 180 / H - 90) ? chart : beyond)[o] = 1;
    }
    std::vector<float> deep(own.size(), 0);
    const float cell = 20015.0f / H;            // km
    auto at = [&](int x, int y) { return size_t(y) * W + size_t(x & (W - 1)); };
    auto relax = [&](int x, int y, int dx, int dy, float step) {
        const size_t i = at(x, y);
        if (y + dy < 0 || y + dy >= H) return;
        const size_t j = at(x + dx, y + dy);
        deep[i] = std::min(deep[i], own[j] == own[i] ? deep[j] + step : step * 0.5f);
    };
    for (auto& d : deep) d = 1e9f;
    for (int turn = 0; turn < 2; ++turn) {
        for (int y = 0; y < H; ++y) {
            const float e = cell * std::max(0.05f, std::cos(((float(y) + 0.5f) / H - 0.5f) * 3.14159265f)), g = std::hypot(e, cell);
            for (int x = 0; x < W * 2; ++x) if (own[at(x, y)]) relax(x, y, -1, 0, e), relax(x, y, 0, -1, cell), relax(x, y, -1, -1, g), relax(x, y, 1, -1, g);
        }
        for (int y = H - 1; y >= 0; --y) {
            const float e = cell * std::max(0.05f, std::cos(((float(y) + 0.5f) / H - 0.5f) * 3.14159265f)), g = std::hypot(e, cell);
            for (int x = W * 2 - 1; x >= 0; --x) if (own[at(x, y)]) relax(x, y, 1, 0, e), relax(x, y, 0, 1, cell), relax(x, y, 1, 1, g), relax(x, y, -1, 1, g);
        }
    }
    // The middle of each one's land, on the ball; then the widest place, and among wide ones the one nearest to the middle.
    std::vector<ball::Dir> mid(count);
    std::vector<float> most(count, 0), best(count, -1e9f);
    std::vector<double> size(count, 0);
    auto dir = [&](int x, int y) { return ball::at((double(x) + 0.5) * 360 / W - 180, (double(y) + 0.5) * 180 / H - 90); };
    for (int y = 0; y < H; ++y) {
        const double k = std::cos(((double(y) + 0.5) / H - 0.5) * 3.14159265);
        for (int x = 0; x < W; ++x) if (const uint16_t o = own[at(x, y)]) {
            size[o] += k * cell * cell;
            if (deep[at(x, y)] > 30) mid[o] = mid[o] + dir(x, y) * k, most[o] = std::max(most[o], deep[at(x, y)]);
        }
    }
    std::vector<Label> found(count);
    for (auto& m : mid) if (ball::dot(m, m) > 0) m = ball::unit(m);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const uint16_t o = own[at(x, y)];
        const float d = deep[at(x, y)];
        if (!o || d < most[o] * 0.55f) continue;
        const float v = d - float(ball::metres(dir(x, y), mid[o])) / 1000 * 0.35f;
        // How far the letters may run: a long land has room for more than the circle in it, along its length at least.
        if (v > best[o]) best[o] = v, found[o].lon = (x + 0.5) * 360 / W - 180, found[o].lat = (y + 0.5) * 180 / H - 90, found[o].reach = d * 1000;
    }
    for (size_t i = 1; i < count; ++i) {
        Label& l = found[i];
        if (i >= realms.size()) {
            if (best[i] <= -1e8f) continue;
            l.text = parted(held[i - realms.size()]->label).first, l.under = held[i - realms.size()]->line;
            l.kind = Label::Held, l.held = true, l.realm = 0, l.edge = chart[i] && beyond[i];
        } else {
            const Realm& r = realms[i];
            if (best[i] <= -1e8f) {             // too small for a square: by its capital, once one is near
                if (r.kind[era] == "none" || chart[i]) continue;
                l.lon = r.lon[era], l.lat = r.lat[era], l.reach = 25000;
            }
            if (chart[i] && !beyond[i]) continue;               // the chart's own names
            l.text = r.name[era], l.realm = uint16_t(i), l.edge = chart[i], l.group = r.group;
            const Realm& top = realms[r.holder[era]];
            const Told* told = nullptr;
            for (auto& n : told_) if (n.era == era && n.where == r.id) told = &n.told;
            if (told) l.under = told->line, l.held = true;
            else if (const std::string whose = of(top.id); &top != &r && !whose.empty() && r.kind[era] != "warlord" && r.kind[era] != "rebel" && l.text.find(whose) == std::string::npos && l.text.find(top.name[era]) == std::string::npos) {
                const std::string& k = r.kind[era];
                l.under = k == "department" ? "part of " + top.name[era] : whose + (k == "leased" ? " lease" : k == "company" ? " protectorate" : " " + k);
            }
        }
        // Long letters for wide lands: between the circle in it and its whole surface.
        const double round = std::sqrt(size[i] / 3.14159265) * 1000;                         // were it all one circle
        l.reach = float(l.reach < round * 0.5 ? round * 0.95 : std::sqrt(double(l.reach) * std::max(double(l.reach), round * 0.8)));       // islands, or a land that winds: the name runs across all of it
        out.push_back(l);
    }
    for (auto& w : wholes_) {
        if (era == 0 ? w.since > 19360101 : false) continue;
        double all = 0;
        for (size_t i = 1; i < realms.size(); ++i) if (realms[i].group == w.id) all += size[i];
        out.push_back({Label::Whole, w.name, "", w.lon, w.lat, float(std::sqrt(all / 3.14159265) * 1000 * 0.85), w.under, w.id});
    }
    std::stable_sort(out.begin(), out.end(), [](const Label& a, const Label& b) { return a.reach > b.reach; });
    out.insert(out.end(), seas_.begin(), seas_.end());
    return out;
}

}  // namespace map
