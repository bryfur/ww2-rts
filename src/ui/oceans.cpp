// The seas beyond Europe's chart, with the page Navy open and from high up: the great ways of trade, the harbours where squadrons lie, and who is under way with the rest of his way ahead of him. docs/oceans.md.
// Of the enemy at sea nothing is shown but what has been met; in peace everybody's harbours, for masts can be counted.
#include "ui.hpp"
#include "paint.hpp"
#include "campaign/campaign.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace ui {
namespace {
constexpr float kPaper_ = 280 + 12;                             // how wide the left paper is, with its edge
Spot onChart(map::ball::Dir u) { double x, y; map::ball::toChart(0, u, x, y); return {x, y}; }
std::string kinds(const navy::Navy& n, const std::vector<int>& squadrons) {      // "2 battleships, 9 destroyers"
    std::map<navy::Kind, int> all;
    for (int k : squadrons) for (int i : n.squadrons[size_t(k)].ships) if (n.ships[size_t(i)].fit()) ++all[n.ships[size_t(i)].kind];
    std::string t;
    for (auto& [k, m] : all) { const std::string w = navy::words(k); t += (t.empty() ? "" : ", ") + std::to_string(m) + " " + w + (m > 1 ? "s" : ""); }
    return t;
}
}  // namespace

void Ui::drawOceans(Paint& p, app::Game& g) {
    if (!g.war || !g.war->sea || !waters_ || !papers_ || plans_ == 2 || p.v.camera.dist < 1.2e6) return;
    const auto& n = g.war->sea;
    const auto& net = n.book->net;
    if (!net) return;
    const float s = p.s;
    const uint8_t me = g.nation;
    const double second = std::clamp(g.minutes() * 60 - g.war->hour * 3600.0, 0.0, 3600.0);
    const bool look = inside_ && !busy() && tool_ == Tool::None && mx_ > kPaper_ * s, near = p.v.camera.dist < 1.05e7;
    auto side = [&](uint8_t o) { return o == me || g.war->friends(me, o) ? 1 : g.war->enemies(me, o) ? -1 : 0; };
    auto line = [&](const std::vector<int16_t>& by, double from, double to, float w, uint32_t ink, float a, float dash) {      // from, to: miles of it
        navy::Net::Way way;
        way.by = by;
        std::vector<Pixel> all;
        const int parts = std::clamp(int((to - from) / 90), 2, 160);
        for (int k = 0; k <= parts; ++k) all.push_back(p.at(onChart(net.along(way, from + (to - from) * k / parts))));
        for (size_t i = 0; i < all.size();) {                   // what is on this side of the globe
            size_t j = i;
            while (j < all.size() && all[j].ok) ++j;
            if (j - i > 1) p.stroke({all.begin() + long(i), all.begin() + long(j)}, w, w, {alpha(ink, a), alpha(kHalo, a * 0.4f), 1.0f * s, dash, true});
            i = std::max(j, i + 1);
        }
        return all;
    };
    auto distance = [&](const std::vector<Pixel>& way) { float d = 1e9f; for (auto& q : way) if (q.ok) d = std::min(d, std::hypot(q.x - mx_, q.y - my_)); return d; };
    // Trade: as wide as what sails there.
    float best = 9 * s;
    bool sea = look;                                            // over land the pointer asks for the land
    if (Spot at; look && p.v.terrain.globe.there() && p.v.pick(mx_, my_, at.x, at.y)) { double lon, lat; map::ball::lonLat(map::ball::fromChart(at.x, at.y), lon, lat), sea = !p.v.terrain.globe.map().land(lon, lat); }
    for (size_t i = 0; i < n.book->sealanes.size(); ++i) {
        const auto& l = n.book->sealanes[i];
        const int of = side(l.nation), open = i < n.ocean.lanes.size() ? n.ocean.lanes[i].open : 1000, sunk = i < n.ocean.lanes.size() ? n.ocean.lanes[i].sunk : 0;
        const auto way = line(l.way.by, 0, l.way.miles, std::clamp(float(std::sqrt(double(l.ships))) * 0.32f, 1.0f, 4.0f) * s, of > 0 ? (open < 400 ? kRed : sunk ? kAmber : kBlue) : of < 0 ? rgb(0x7a2d25) : rgb(0x3a4a52), of ? 0.5f : 0.32f, open < 400 ? 9 * s : 0);
        if (sea) if (const float d = distance(way); d < best) best = d, hint_ = l.name + ": " + l.cargo + say(". %d ships a month", l.ships) + (open >= 1000 ? "" : say(", %d %% of them sail", open / 10)) + (sunk ? say(", %d sunk so far", sunk) : "");
    }
    // Who lies where, and who is under way.
    std::map<std::pair<int, uint8_t>, std::vector<int>> lies;
    std::map<int, std::vector<int>> sails;                      // by force; -1 - squadron for one that goes alone
    std::map<int, navy::Navy::Abroad> where;
    for (int k = 0; k < int(n.squadrons.size()); ++k) {
        const auto& q = n.squadrons[size_t(k)];
        navy::Navy::Abroad a;
        if (q.station < 0 || q.ships.empty() || !n.abroad(k, a, second)) continue;
        const int of = side(q.nation);
        if (of <= 0 && n.book->net.points[size_t(a.from)].kind != navy::Net::Harbour && !a.by) continue;         // somewhere on the ocean, and nobody's business
        if (a.force && of <= 0 && !a.force->seen.has(me)) continue;
        if (a.by || a.force) { const int key = a.force ? a.force->id : -1 - k; if (of > 0 || a.force) sails[key].push_back(k), where[key] = a; }
        else if (of >= 0 || !g.war->war(me) || !near) lies[{a.from, q.nation}].push_back(k);
    }
    const auto ink = [&](uint8_t o) { const int of = side(o); return of > 0 ? kBlue : of < 0 ? kRed : rgb(0x2f3b40); };
    // The greatest first: a name that finds no room is left to the pointer.
    std::vector<std::pair<int, std::pair<int, uint8_t>>> order;
    for (auto& [at, list] : lies) { int many = 0; for (int k : list) many += n.fit(n.squadrons[size_t(k)]); if (many) order.push_back({-many, at}); }
    std::sort(order.begin(), order.end());
    std::vector<Rect> names;
    std::map<int, float> under;                                 // several navies in one harbour stand under one another
    auto free = [&](Rect r) { return std::none_of(names.begin(), names.end(), [&](const Rect& o) { return r.x0 < o.x1 && r.x1 > o.x0 && r.y0 < o.y1 && r.y1 > o.y0; }); };
    std::vector<std::tuple<Pixel, float, uint32_t>> dots;
    for (auto& [less, at] : order) {
        const auto& h = net.points[size_t(at.first)];
        Pixel q = p.at(onChart(h.at));
        if (!q.ok || q.x < 0 || q.y < 0 || q.x > p.v.w || q.y > p.v.h) continue;
        const int many = -less;
        const float r = std::clamp(2.2f + std::sqrt(float(many)) * 0.5f, 2.6f, 7.0f) * s;
        const bool first = !under.count(at.first);
        if (!first) q.y = under[at.first] + r + 1.5f * s;
        under[at.first] = q.y + r;
        dots.push_back({q, r, ink(at.second)});
        if (first && many >= (near ? 1 : 12)) {
            const std::string t = h.name + " " + std::to_string(many);
            const float w = p.t.width(t, {12.5f * s, 0, 0, 0.012f, Text::Sign});
            for (const float x : {q.x + r + 4 * s, q.x - r - 4 * s - w}) if (const Rect room{x - 2 * s, q.y - 8 * s, x + w + 2 * s, q.y + 7 * s}; free(room)) { names.push_back(room), p.sign(x, q.y + 4 * s, t, 12.5f, ink(at.second), Left, kHalo); break; }
        }
        if (side(at.second) > 0 || !g.war->war(me)) g.seaCounters.push_back({lies[at][0], lies[at], q.x - r - 3 * s, q.y - r - 3 * s, q.x + r + 3 * s, q.y + r + 3 * s});          // a click takes them in hand, one after the other
        if (look && std::hypot(q.x - mx_, q.y - my_) < r + 6 * s) hint_ = h.name + ", " + g.war->nations[at.second].name + ": " + kinds(n, lies[at]), best = 0;
    }
    for (auto& [q, r, c] : dots) p.t.disc(q.x, q.y, r, c, kHalo);
    for (auto& [key, list] : sails) {
        const auto& a = where[key];
        const uint8_t o = n.squadrons[size_t(list[0])].nation;
        const Pixel q = p.at(onChart(a.at)), e = p.at(onChart(a.ahead));
        if (a.by && side(o) > 0) { double all = 0; for (size_t i = 0; i + 1 < a.by->size(); ++i) all += net.link((*a.by)[i], (*a.by)[i + 1])->miles; line(*a.by, all - a.left, all, 1.6f * s, ink(o), 0.75f, 7 * s); }
        if (!q.ok || q.x < 0 || q.y < 0 || q.x > p.v.w || q.y > p.v.h) continue;
        // A ship's plan, bow ahead.
        const float l = std::hypot(e.x - q.x, e.y - q.y), ux = e.ok && l > 0.001f ? (e.x - q.x) / l : 1, uy = e.ok && l > 0.001f ? (e.y - q.y) / l : 0;
        p.t.line(q.x - ux * 6 * s, q.y - uy * 6 * s, q.x + ux * 6 * s, q.y + uy * 6 * s, 6.4f * s, kHalo), p.t.line(q.x - ux * 5 * s, q.y - uy * 5 * s, q.x + ux * 5 * s, q.y + uy * 5 * s, 3.8f * s, ink(o));
        const std::string to = net.points[size_t(a.to)].name;
        g.seaCounters.push_back({list[0], list, q.x - 9 * s, q.y - 9 * s, q.x + 9 * s, q.y + 9 * s});
        const int days = (a.arrives - g.war->hour + 23) / 24;
        if (near && side(o) > 0) p.sign(q.x + 9 * s, q.y - 5 * s, a.by ? to + say(", %d day%s", days, days == 1 ? "" : "s") : "off " + to, 12, ink(o), Left, kHalo);
        if (look && std::hypot(q.x - mx_, q.y - my_) < 11 * s) hint_ = (list.size() == 1 ? n.squadrons[size_t(list[0])].name : g.war->nations[o].name) + ": " + kinds(n, list) + ". " + (a.force ? std::string(navy::words(a.force->what)) + ", " : "") + (a.by ? "bound for " + to + say(", %d miles to go", a.left) : "off " + to), best = 0;
    }
}
}  // namespace ui
