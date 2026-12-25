#include "borders.hpp"
#include "kin.hpp"
#include "map/world.hpp"
#include "render/terrain.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace app {
using namespace campaign;

// ---- Whose land -----------------------------------------------------------------------------------------------
// The map keeps owners by the kilometre, the war by 8 km. Conquered squares are drawn with soft edges, and never spill
// over a border of the start that has not been crossed.
// Only the part that has changed.
static void owners(const Borders::Held& war, const Ground& g, const map::World& world, Borders::Drawn& to) {
    const int side = int(world.ownerSide), k = kCell / 1000;
    const int bx = int((g.x0 - map::kX0) / 1000), by = int((g.y0 - map::kY0) / 1000);
    const int rows = g.sheets.empty() ? g.h : g.sheets[0].h;    // of Europe: the other chart has a picture of its own, by whole areas (map::World::take)
    int x0 = g.w, y0 = rows, x1 = -1, y1 = -1;
    for (int c : g.landCells) if (c < rows * g.w && war.owner[size_t(c)] != war.drawn[size_t(c)]) x0 = std::min(x0, g.x(c)), x1 = std::max(x1, g.x(c)), y0 = std::min(y0, g.y(c)), y1 = std::max(y1, g.y(c));
    if (war.first) {                                        // the first time also Danzig, which the campaign counts as German
        for (int y = 0; y < rows * k; ++y) for (int x = 0; x < g.w * k; ++x) {
            uint8_t o = world.owner[size_t(y + by) * size_t(side) + size_t(x + bx)];
            if (o && o != 255 && o < war.nations.size() && war.nations[o].name == "Danzig") x0 = std::min(x0, x / k), x1 = std::max(x1, x / k), y0 = std::min(y0, y / k), y1 = std::max(y1, y / k);
        }
    }
    if (x1 < 0) return;
    x0 = std::max(1, x0 - 1), y0 = std::max(1, y0 - 1), x1 = std::min(g.w - 2, x1 + 1), y1 = std::min(rows - 2, y1 + 1);
    const int w = (x1 - x0 + 1) * k, h = (y1 - y0 + 1) * k;
    std::vector<uint8_t>& out = to.out;
    out.assign(size_t(w) * size_t(h), 0);
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        const int kx = x0 * k + i, ky = y0 * k + j;
        uint8_t was = world.owner[size_t(ky + by) * size_t(side) + size_t(kx + bx)];
        uint8_t& o = out[size_t(j) * size_t(w) + size_t(i)];
        o = was;
        if (!was || was == 255 || was >= war.nations.size()) continue;
        if (war.nations[was].name == "Danzig") was = war.player, o = was;
        if (!war.nations[was].foes && was != war.player) continue;
        // The four squares around this kilometre vote with their nearness.
        float fx = (float(kx) + 0.5f) / float(k) - 0.5f, fy = (float(ky) + 0.5f) / float(k) - 0.5f;
        int cx = int(std::floor(fx)), cy = int(std::floor(fy));
        fx -= float(cx), fy -= float(cy);
        uint8_t who[4]; float vote[4] = {};
        int n = 0;
        for (int q = 0; q < 4; ++q) {
            int c = (cy + (q >> 1)) * g.w + cx + (q & 1);
            float s = (q & 1 ? fx : 1 - fx) * (q >> 1 ? fy : 1 - fy);
            if (!g.land[size_t(c)]) continue;
            const uint8_t right = war.law[size_t(c)], holds = war.owner[size_t(c)];
            const bool parted = war.half(right) && war.half(was);             // no treaty has drawn that line: each square shows whose it is
            uint8_t a = right == holds && !parted ? was : holds;
            if (right != was && right == holds && !parted) s *= 0.2f;      // the land beyond the border says little
            int f = 0;
            while (f < n && who[f] != a) ++f;
            if (f == n) who[n++] = a;
            vote[f] += s;
        }
        int best = -1;
        for (int f = 0; f < n; ++f) if (best < 0 || vote[f] > vote[best]) best = f;
        if (best >= 0 && (who[best] == was || war.nations[was].foes.has(who[best]) || war.nations[was].fallen)) o = who[best];
    }
    to.x = uint32_t(x0 * k + bx), to.y = uint32_t(y0 * k + by), to.w = uint32_t(w), to.h = uint32_t(h);
}

// Whose land each area is by right: most of its squares say it. One without a square is whose it was on the first day of this start.
static std::vector<uint8_t> holders(const Borders::Held& war, const Ground& g, const map::World& world) {
    if (world.areas.empty() || g.area.empty()) return {};
    std::vector<uint8_t> by = world.ownersOn(war.day);
    std::vector<int32_t> votes(by.size() * 256);
    for (int c : g.landCells) if (const size_t a = g.area[size_t(c)]; a && a < by.size()) ++votes[a * 256 + war.law[size_t(c)]];
    for (size_t a = 1; a < by.size(); ++a) for (size_t n = 1, most = 0; n < 256; ++n) if (size_t(votes[a * 256 + n]) > most) most = size_t(votes[a * 256 + n]), by[a] = uint8_t(n);
    return by;
}

// ---- The front -----------------------------------------------------------------------------------------------
// Between hostile squares: a level line of "ours minus theirs", smoothed a little, then rounded.
static void fronts(const Borders::Held& c, const Ground& g, std::vector<Borders::Line>& lines) {
    int x0 = g.w, y0 = g.h, x1 = 0, y1 = 0;
    std::vector<int8_t> side(g.size(), 0);                      // 1 ours, -1 against us, 0 neither
    uint8_t first = 0;                                          // on the further chart, in a war of others: one of them. His enemies are the other half
    for (int q : g.landCells) {
        uint8_t o = c.owner[size_t(q)];
        if (!c.nations[o].foes) continue;
        side[size_t(q)] = (o == c.player || c.nations[c.player].friends.has(o)) ? 1 : c.nations[c.player].foes.has(o) ? -1 : 0;
        // The Soviet Union's own front against Poland is on the map as well.
        if (!side[size_t(q)]) side[size_t(q)] = 2;
        if (side[size_t(q)] == 2 && g.sheet(q)) { if (!first) first = o; if (c.nations[first].foes.has(o)) side[size_t(q)] = 3; }
        for (auto& h : c.halves) if (side[size_t(q)] == 2 && h.second == o) side[size_t(q)] = 3;        // nor is the war of others among themselves a secret
        x0 = std::min(x0, g.x(q)), x1 = std::max(x1, g.x(q)), y0 = std::min(y0, g.y(q)), y1 = std::max(y1, g.y(q));
    }
    auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= g.w || y >= g.h ? int8_t(0) : side[size_t(y * g.w + x)]; };
    for (int pass = 0; pass < (c.halves.empty() && !first ? 2 : 3); ++pass) {        // 0: we against them; 1: the third party against them; 2: two halves of another country
        const int8_t us = pass ? 2 : 1, them = pass == 2 ? 3 : -1;
        auto value = [&](int x, int y, bool& ok) {              // at a square's centre
            int8_t s = at(x, y);
            ok = s == us || s == them;
            if (!ok) return 0.0f;
            float sum = 0, w = 0;
            for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
                int8_t t = at(x + i, y + j);
                if (t != us && t != them) continue;
                float k = i || j ? (i && j ? 0.35f : 0.6f) : 2.6f;
                sum += t == us ? k : -k, w += k;
            }
            return sum / w;
        };
        struct Piece { float ax, ay, bx, by; };
        std::vector<Piece> pieces;
        for (int y = y0 - 1; y <= y1; ++y) for (int x = x0 - 1; x <= x1; ++x) {
            if (at(x, y) == at(x + 1, y) && at(x, y) == at(x, y + 1) && at(x, y) == at(x + 1, y + 1)) continue;
            bool ok[4];
            float f[4] = {value(x, y, ok[0]), value(x + 1, y, ok[1]), value(x + 1, y + 1, ok[2]), value(x, y + 1, ok[3])};
            // On a coast or beside a neutral the missing corner takes its neighbours' mean, so that lines reach the shore.
            int known = ok[0] + ok[1] + ok[2] + ok[3];
            if (known < 2) continue;
            for (int i = 0; i < 4; ++i) if (!ok[i]) { float s = 0; int n = 0; for (int d : {1, 3}) if (ok[(i + d) & 3]) s += f[(i + d) & 3], ++n; f[i] = n ? s / float(n) : 0.01f; }
            static const float cx[4] = {0, 1, 1, 0}, cy[4] = {0, 0, 1, 1};
            float hx[4], hy[4]; int n = 0; bool up[4];
            for (int e = 0; e < 4; ++e) {
                int a = e, b = (e + 1) & 3;
                if ((f[a] > 0) == (f[b] > 0)) continue;
                float t = f[a] / (f[a] - f[b]);
                hx[n] = float(x) + cx[a] + (cx[b] - cx[a]) * t, hy[n] = float(y) + cy[a] + (cy[b] - cy[a]) * t, up[n] = f[a] > 0, ++n;
            }
            // Leaving through an edge from ours to theirs, going round the square, keeps our land on the right.
            for (int i = 0; i + 1 < n; i += 2) {
                int a = i, b = i + 1;
                if (!up[a]) std::swap(a, b);
                pieces.push_back({hx[a], hy[a], hx[b], hy[b]});
            }
        }
        // Join them end to end.
        auto key = [](float x, float y) { return int64_t(std::lround(x * 1024)) << 32 | uint32_t(std::lround(y * 1024)); };
        std::unordered_map<int64_t, int> starts, ends;
        for (size_t i = 0; i < pieces.size(); ++i) starts[key(pieces[i].ax, pieces[i].ay)] = int(i), ends[key(pieces[i].bx, pieces[i].by)] = int(i);
        std::vector<uint8_t> used(pieces.size());
        for (size_t i = 0; i < pieces.size(); ++i) {
            if (used[i]) continue;
            size_t first = i;
            for (int guard = 0; guard < 20000; ++guard) {
                auto it = ends.find(key(pieces[first].ax, pieces[first].ay));
                if (it == ends.end() || used[size_t(it->second)] || size_t(it->second) == i) break;
                first = size_t(it->second);
            }
            std::vector<std::pair<float, float>> p{{pieces[first].ax, pieces[first].ay}};
            for (size_t k = first;;) {
                used[k] = 1, p.push_back({pieces[k].bx, pieces[k].by});
                auto it = starts.find(key(pieces[k].bx, pieces[k].by));
                if (it == starts.end() || used[size_t(it->second)]) break;
                k = size_t(it->second);
            }
            // On the further chart it ends at the coast: what runs on over water goes. (Europe's lines are as they were.)
            const auto wet = [&](const std::pair<float, float>& q) {
                const int x = int(std::lround(q.first)), y = int(std::lround(q.second));
                return x < 0 || y < 0 || x >= g.w || y >= g.h || !g.land[size_t(y * g.w + x)];
            };
            if (g.sheets.size() > 1 && p.front().second > float(g.sheets[1].row - 1) && p.front() != p.back()) {
                while (p.size() > 2 && wet(p.back()) && wet(p[p.size() - 2])) p.pop_back();
                size_t from = 0;
                while (p.size() - from > 2 && wet(p[from]) && wet(p[from + 1])) ++from;
                p.erase(p.begin(), p.begin() + long(from));
            }
            Borders::Line l;
            l.third = pass > 0;
            if (pass == 2) {                                    // which country's halves: those about its middle
                const auto [mx, my] = p[p.size() / 2];
                for (auto& h : c.halves) for (int y = int(my) - 2; y <= int(my) + 2; ++y) for (int x = int(mx) - 2; x <= int(mx) + 2; ++x) if (x >= 0 && y >= 0 && x < g.w && y < g.h && c.owner[size_t(y * g.w + x)] == h.second) l.left = h.first, l.right = h.second;
            }
            l.ring = p.size() > 3 && std::hypot(p.front().first - p.back().first, p.front().second - p.back().second) < 0.01f;
            float along = 0;                                    // scraps between two squares say nothing
            for (size_t k = 0; k + 1 < p.size(); ++k) along += std::hypot(p[k + 1].first - p[k].first, p[k + 1].second - p[k].second);
            if (along < (l.ring ? 4.5f : 2.5f)) continue;
            for (int round = 0; round < 3; ++round) {           // cut the corners
                std::vector<std::pair<float, float>> q;
                if (!l.ring) q.push_back(p.front());
                for (size_t k = 0; k + 1 < p.size(); ++k) {
                    auto [ax, ay] = p[k]; auto [bx, by] = p[k + 1];
                    q.push_back({ax * 0.75f + bx * 0.25f, ay * 0.75f + by * 0.25f}), q.push_back({ax * 0.25f + bx * 0.75f, ay * 0.25f + by * 0.75f});
                }
                q.push_back(l.ring ? q.front() : p.back());
                p = std::move(q);
            }
            const Ground::Sheet on = g.sheets.empty() ? Ground::Sheet{0, g.h, g.x0, g.y0} : g.sheets[size_t(double(p[0].second) >= g.sheets.back().row - 1 ? g.sheets.size() - 1 : 0)];
            for (auto [x, y] : p) l.xy.push_back(float(on.x0 + (double(x) + 0.5) * kCell)), l.xy.push_back(float(on.y0 + (double(y) - on.row + 0.5) * kCell));
            lines.push_back(std::move(l));
        }
    }
}

void Borders::follow(const Campaign& war, map::World& world, Terrain& terrain, uint8_t player, bool wait, int day) {
    if (day >= 0) {                                             // history's borders of a day, for the page where a war is chosen
        if (busy_.valid()) { if (!wait && busy_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return; busy_.get(), stale_ = false; }
        if (day != day_) day_ = day, holders_ = world.ownersOn(day), world.setOwners(holders_), lines.clear();
        return;
    }
    if (day_ >= 0) day_ = -1, version_ = -1, first_ = true, drawn_ = war.ground->home;           // back to the war: its own are worked out, and are others than these
    if (busy_.valid() && (wait || busy_.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) {
        Drawn d = busy_.get();
        if (holders_.empty()) holders_ = world.ownersOn(calendar::dayOf(1939, 9, 1));        // the map comes with these
        if (!stale_ && d.holders != holders_ && !d.holders.empty()) {
            // The thread rests now. The picture takes the new owners in this frame, all of them; what is occupied goes on top of it from the next one on.
            holders_ = std::move(d.holders), world.setOwners(holders_), drawn_ = war.ground->home, first_ = true, version_ = -1;
            return;
        }
        if (!stale_) {
            if (d.w) terrain.own(d.x, d.y, d.w, d.h, d.out.data());
            lines = std::move(d.lines), drawn_ = std::move(d.owner), first_ = false;
        }
        if (stale_) stale_ = false, version_ = -1;              // it was of another war
    }
    if (busy_.valid() || (version_ == war.version && version_ >= 0)) return;
    if (drawn_.size() != war.ground->size()) drawn_ = war.ground->home;
    // A country that this war has made has a name and a colour on the map as long as it is there. The thread rests: nobody reads the list.
    bool listed = true;
    std::erase_if(world.countries, [&](const map::Country& k) { const bool gone = kin::find(k.name) && std::none_of(war.splits.begin(), war.splits.end(), [&](auto& s) { return s.runs() && s.half[1] == k.id; }); listed &= !gone; return gone; });
    for (auto& s : war.splits) if (s.runs() && std::none_of(world.countries.begin(), world.countries.end(), [&](auto& k) { return k.id == s.half[1]; })) {
        const kin::Of* o = kin::find(s.name);
        const uint32_t v = o ? o->colour : 0xa89070;
        kin::add({s.name, war.nations[s.half[0]].name, s.adjective, 0, v});
        world.countries.push_back({s.half[1], uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v), 0, 0, 0, s.name}), listed = false;
    }
    if (!listed) terrain.repaint();
    version_ = war.version;
    Held h{war.owner, war.law, drawn_, {}, player, war.start / 24, first_};
    h.nations.reserve(war.nations.size());
    for (auto& n : war.nations) h.nations.push_back({n.name, n.foes, n.friends, n.fallen});
    for (auto& s : war.splits) if (s.runs()) h.halves.push_back({s.half[0], s.half[1]});
    busy_ = std::async(std::launch::async, [h = std::move(h), g = war.ground, &world] {
        Drawn d;
        owners(h, *g, world, d), fronts(h, *g, d.lines), d.holders = holders(h, *g, world);
        d.owner = h.owner;
        return d;
    });
    if (wait) follow(war, world, terrain, player, true, day);
}
void Borders::forget() {
    stale_ = busy_.valid(), version_ = -1, first_ = true, lines.clear();
}
}  // namespace app
