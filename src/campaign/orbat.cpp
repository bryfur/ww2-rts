// The armies of a further chart. The tables of data/world say how they stood on some days; they lie ready beside its squares (Campaign::atlas) and take the field in the hour in which that chart wakes: whoever is
// at war there by the account (afield.cpp) then has divisions, staffs and a front, and from there on the account follows the squares for all land that lies on them. docs/asia.md, row G.
#include "campaign.hpp"
#include "calendar.hpp"
#include "map/world.hpp"
#include "states/table.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

namespace campaign {
using states::Table;

void readArrays(const std::string& folder, Campaign& c, std::vector<std::string>& notes) {
    if (!c.atlas || c.atlas->sheets.size() < 2 || !c.afar) return;
    const Ground& g = *c.atlas;
    auto out = std::make_shared<Arrays>();
    std::string why;
    Table t, u;
    if (t.read(folder + "/tempers.tsv", why)) for (size_t i = 0; i < t.rows.size(); ++i) for (auto& b : *c.afar) if (b.id == t.at(i, "power") && b.nation)
        out->tempers.push_back({b.nation, int8_t(t.number(i, "skill")), int8_t(t.number(i, "plan_hours")), int16_t(t.number(i, "boldness")), int16_t(t.number(i, "replace")), int16_t(t.number(i, "experience")), int16_t(t.number(i, "lives")), int16_t(t.number(i, "air"))});
    std::map<std::string, uint8_t> nation;
    for (size_t n = c.nations.size(); n-- > 1;) if (!c.nations[n].name.empty()) nation[c.nations[n].name] = uint8_t(n);
    // Behind the powers of powers.tsv, whose numbers run on without a gap, there is room for these.
    uint8_t next = uint8_t(kFar);
    for (auto& b : *c.afar) next = std::max<uint8_t>(next, uint8_t(b.nation + 1));
    if (t.read(folder + "/commands.tsv", why)) for (size_t i = 0; i < t.rows.size(); ++i) if (const auto n = nation.find(t.at(i, "power")); n != nation.end() && n->second < kFar && next < kHolders)
        out->commands.push_back({n->second, next, t.at(i, "name")}), n->second = next++;
    std::map<uint8_t, std::string> nations_;
    for (auto& b : *c.afar) if (b.nation) nations_[b.nation] = b.id;
    std::map<std::string, int> type;
    for (size_t k = c.types.size(); k-- > 0;) type[c.types[k].id] = int(k);
    if (!t.read(folder + "/armies.tsv", why)) { notes.push_back("Asia's armies: " + why); return; }
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Arrays::Day d;
        if (!calendar::read(t.at(i, "day").c_str(), d.day) || !u.read(folder + "/" + t.at(i, "units"), why)) { notes.push_back("Asia's armies: " + why); continue; }
        std::map<std::string, size_t> row;
        for (size_t k = 0; k < u.rows.size(); ++k) row[u.at(k, "id")] = k;
        // A row without a place stands where the staff above it stands.
        auto place = [&](size_t k) {
            for (int up = 0; up < 8; ++up) {
                if (!u.at(k, "lon").empty() && !u.at(k, "lat").empty()) { double x, y; map::project(1, std::atof(u.at(k, "lon").c_str()), std::atof(u.at(k, "lat").c_str()), x, y); return g.cellAt(x, y); }
                const auto p = row.find(u.at(k, "parent"));
                if (p == row.end()) return -1;
                k = p->second;
            }
            return -1;
        };
        auto who = [&](size_t k) { const auto n = nation.find(u.at(k, "nation")); return n == nation.end() || n->second < kFar ? uint8_t(0) : n->second; };       // of Europe's powers their commands; whoever has none there is left out, for his staff at home would count him in
        std::map<std::string, int> staff;
        for (size_t k = 0; k < u.rows.size(); ++k) if (const std::string& l = u.at(k, "level"); l == "corps" || l == "army" || l == "army_group" || l == "front") if (const uint8_t n = who(k)) if (const int q = place(k); q >= 0) {
            Hq h;
            h.id = u.at(k, "id"), h.name = u.at(k, "name"), h.commander = u.at(k, "commander"), h.nation = n, h.level = l == "corps" ? 1 : l == "army" ? 2 : 3, h.cell = q;
            staff[h.id] = int(d.hqs.size()), d.hqs.push_back(h);
        }
        auto above = [&](size_t k) {                            // the nearest staff over it, of its own country
            const uint8_t n = who(k);
            for (int up = 0; up < 8; ++up) {
                const auto p = row.find(u.at(k, "parent"));
                if (p == row.end()) return -1;
                k = p->second;
                if (const auto s = staff.find(u.at(k, "id")); s != staff.end() && d.hqs[size_t(s->second)].nation == n) return s->second;
            }
            return -1;
        };
        for (auto& [id, s] : staff) d.hqs[size_t(s)].parent = int16_t(above(row[id]));
        int lost = 0;
        for (size_t k = 0; k < u.rows.size(); ++k) if (const std::string& l = u.at(k, "level"); l == "division" || l == "brigade" || l == "regiment") if (const uint8_t n = who(k)) {
            if (const auto p = row.find(u.at(k, "parent")); p != row.end() && u.at(p->second, "level") == "division") continue;      // counted in its division
            const int q = place(k);
            if (q < 0 || !g.sheet(q)) continue;                 // it stands on neither chart, or on Europe's, which has it already
            const auto y = type.find(u.at(k, "type"));
            if (y == type.end()) { ++lost; continue; }
            const Type& of = c.types[size_t(y->second)];
            const double part = u.at(k, "strength_pct").empty() ? 1 : std::atof(u.at(k, "strength_pct").c_str()) / 100;
            Unit v;
            v.id = u.at(k, "id"), v.name = u.at(k, "name"), v.nation = n, v.hq = int16_t(above(k)), v.type = int16_t(y->second), v.cell = q;
            v.start = v.men = int32_t(std::lround(of.men * part)), v.tanks = int16_t(of.tanks * part), v.guns = int16_t(of.guns * part);
            for (auto& m : out->tempers) if (m.nation == n) v.experience = m.experience;
            if (int day = 0; calendar::read(u.at(k, "available").c_str(), day)) v.ready = day * 24;
            if (v.men > 0) d.units.push_back(std::move(v));
        }
        if (lost) notes.push_back("Asia's armies, " + t.at(i, "units") + ": " + std::to_string(lost) + " divisions are of a kind no table has");
        // Aircraft: a row is a group or a brigade; what flies from ships is not here yet.
        if (Table f; !t.at(i, "air").empty() && f.read(folder + "/" + t.at(i, "air"), why)) {
            std::map<std::string, int> commands;
            auto whose = [&](size_t k) { const auto n = nation.find(f.at(k, "nation")); return n == nation.end() || n->second < kFar ? uint8_t(0) : n->second; };
            auto spot = [&](size_t k) { if (f.at(k, "lon").empty() || f.at(k, "lat").empty()) return -1; double x, y; map::project(1, std::atof(f.at(k, "lon").c_str()), std::atof(f.at(k, "lat").c_str()), x, y); return g.cellAt(x, y); };
            for (size_t k = 0; k < f.rows.size(); ++k) if (f.at(k, "level") == "command" && whose(k)) if (const int q = spot(k); q >= 0 && g.sheet(q)) {
                AirHq h;
                h.id = f.at(k, "id"), h.name = f.at(k, "name"), h.commander = f.at(k, "commander"), h.nation = whose(k);
                commands[h.id] = int(d.airHqs.size()), d.airHqs.push_back(std::move(h));
            }
            auto above = [&](size_t k) { const auto p = commands.find(f.at(k, "parent")); return int16_t(p == commands.end() ? -1 : p->second); };
            for (size_t k = 0; k < f.rows.size(); ++k) if (const auto p = commands.find(f.at(k, "id")); p != commands.end()) d.airHqs[size_t(p->second)].parent = above(k);
            for (size_t k = 0; k < f.rows.size(); ++k) if (f.at(k, "level") == "unit" && whose(k)) {
                static const std::pair<const char*, Role> known[] = {{"fighter", Role::Fighter}, {"heavy fighter", Role::Fighter}, {"night fighter", Role::Fighter}, {"mixed", Role::Fighter}, {"bomber", Role::Bomber}, {"light bomber", Role::Bomber},
                    {"heavy bomber", Role::Bomber}, {"long-range bomber", Role::Bomber}, {"torpedo bomber", Role::Bomber}, {"dive bomber", Role::Dive}, {"ground attack", Role::Dive}, {"reconnaissance", Role::Recon}, {"observation", Role::Recon}, {"transport", Role::Transport}};
                const auto what = std::find_if(std::begin(known), std::end(known), [&](auto& q) { return f.at(k, "role") == q.first; });
                const int q = spot(k);
                if (what == std::end(known) || q < 0 || !g.sheet(q) || !g.land[size_t(q)]) continue;
                Wing w;
                w.nation = whose(k), w.role = what->second, w.cell = q, w.name = f.at(k, "name"), w.plane = f.at(k, "aircraft"), w.air = above(k);
                const int fit = f.at(k, "serviceable").empty() ? -1 : f.number(k, "serviceable"), all = f.number(k, "strength");
                w.planes = w.start = int16_t(std::min(999, all > 0 ? all : std::max(0, fit * 115 / 100))), w.ready = int16_t(fit >= 0 ? std::min<int>(fit, w.planes) : w.planes * 85 / 100);
                w.quality = 70;
                for (auto& m : out->tempers) if (m.nation == w.nation) w.quality = m.air;
                w.reach = w.role == Role::Bomber ? 800 : w.role == Role::Transport ? 600 : w.role == Role::Recon ? 500 : 350;       // kilometres. Ours; it is a wide country, and Japan's machines were built for it
                if (nations_[w.nation] == "JP") w.reach = int16_t(w.reach * 3 / 2);
                if (w.planes > 0) d.wings.push_back(std::move(w));
            }
        }
        out->days.push_back(std::move(d));
    }
    if (const auto to = nation.find("China"); to != nation.end() && t.read(folder + "/china_ways.tsv", why)) for (size_t i = 0; i < t.rows.size(); ++i) {
        Arrays::Way w;
        w.id = t.at(i, "id"), w.name = t.at(i, "name"), w.to = to->second;
        if (!calendar::read(t.at(i, "opened").c_str(), w.opened)) continue;       // when it was shut the table says too, but that is what a war decides
        double x0 = 0, y0 = 0;
        bool first = true;
        for (auto& p : states::split(t.at(i, "points"), ';')) {
            char* end = nullptr;
            const double lon = std::strtod(p.c_str(), &end), lat = std::strtod(end, nullptr);
            double x, y;
            map::project(1, lon, lat, x, y);
            for (int k = first ? 32 : 1; k <= 32; ++k) if (const int c = g.cellAt(first ? x : x0 + (x - x0) * k / 32, first ? y : y0 + (y - y0) * k / 32); c >= 0 && g.land[size_t(c)] && (w.cells.empty() || w.cells.back() != c)) w.cells.push_back(c);
            x0 = x, y0 = y, first = false;
        }
        if (!w.cells.empty()) out->ways.push_back(std::move(w));
    }
    if (t.read(folder + "/china_rivers.tsv", why)) for (size_t i = 0; i < t.rows.size(); ++i) {
        Arrays::River r;
        r.name = t.at(i, "name"), r.tons = int16_t(std::min(30000, t.number(i, "ship_t")));
        int m = 0;
        for (auto& d : states::split(t.at(i, "draught_dm"), ' ')) if (m < 12) r.draught[m++] = int16_t(std::atoi(d.c_str()));
        double x0 = 0, y0 = 0;
        bool first = true;
        for (auto& p : states::split(t.at(i, "points"), ';')) {
            char* end = nullptr;
            const double lon = std::strtod(p.c_str(), &end), lat = std::strtod(end, nullptr);
            double x, y;
            map::project(1, lon, lat, x, y);
            for (int k = first ? 48 : 1; k <= 48; ++k) {
                const int c = g.cellAt(first ? x : x0 + (x - x0) * k / 48, first ? y : y0 + (y - y0) * k / 48);
                if (c < 0) continue;
                int bank = g.land[size_t(c)] ? c : -1;          // a lake or a broad river has its landing places on the shore
                for (int d = 0; d < 8 && bank < 0; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)]) bank = q;
                if (bank >= 0 && (r.cells.empty() || r.cells.back() != bank)) r.cells.push_back(bank);
            }
            x0 = x, y0 = y, first = false;
        }
        if (m == 12 && r.cells.size() > 1) out->rivers.push_back(std::move(r));
    }
    std::stable_sort(out->days.begin(), out->days.end(), [](auto& a, auto& b) { return a.day < b.day; });
    readAffrays(folder, c, *out);
    c.arrays = std::move(out);
}

// Whose number a square, a town and a division there have: the command's.
void seat(Ground& g, const Campaign& c) {
    for (size_t q = size_t(g.sheets[1].row) * size_t(g.w); q < g.size(); ++q) if (g.home[q]) g.home[q] = c.commandOf(g.home[q]);
    for (auto& [q, him] : g.held) him = c.commandOf(him);
    for (City& t : g.cities) if (g.sheet(t.cell)) t.country = c.commandOf(t.country);
}

void Campaign::commands(bool there) {
    if (arrays) for (auto& k : arrays->commands) {
        Nation& n = nations[k.nation];
        if (!there) { if (!bound.empty()) bound[k.power].drop(k.nation); keeper_[k.nation] = 0; continue; }
        const Nation& of = nations[k.power];
        if (n.name.empty()) {                                   // out of a saved war they come with all they have
            n = {}, n.name = k.name, n.skill = of.skill, n.planHours = of.planHours, n.boldness = of.boldness, n.replace = of.replace, n.friends = of.friends;
            n.friends.add(k.power), nations[k.power].friends.add(k.nation);
            for (size_t o = 1; o < nations.size(); ++o) if (n.friends.has(o)) nations[o].friends.add(k.nation);
        }
        if (bound.empty()) bound.assign(kNations, {});
        bind(k.power, k.nation);
    }
    if (there && arrays) for (auto& a : arrays->commands) for (auto& b : arrays->commands) if (a.nation != b.nation && nations[a.power].friends.has(b.power)) nations[a.nation].friends.add(b.nation);
}

// Whose the land is by the account, on the squares: at the hour of waking; and of one piece that has been taken over the sea, what nobody stands on.
void Campaign::spread(int piece, uint8_t from) {
    const Ground& g = *ground;
    if (!farLand || farHolds.size() != farLand->pieces.size()) return;
    for (size_t c = size_t(g.sheets[1].row) * size_t(g.w); c < g.size(); ++c) if (const int k = g.pieceOf(int(c)); k >= 0 && g.land[c] && (piece < 0 || (k == piece && friends(from, owner[c]) && at(int(c)).empty()))) {
        const uint8_t now = commandOf(farHolds[size_t(k)]);
        if (piece < 0 && farHolds[size_t(k)] == farLand->pieces[size_t(k)].first) continue;
        owner[c] = now;
    }
}

// By right it is another's where it was given away without a war.
void Campaign::given() {
    const Ground& g = *ground;
    if (!awake() || !farLand || farHolds.size() != farLand->pieces.size()) return;
    std::vector<uint8_t> to(farHolds.size());
    for (size_t k = 0; k < to.size(); ++k) if (const uint8_t now = farHolds[k], was = farLand->pieces[k].owner; now != farLand->pieces[k].first && now != was && !enemies(now, was) && !friends(now, was)) to[k] = commandOf(now);
    for (size_t c = size_t(g.sheets[1].row) * size_t(g.w); c < g.size(); ++c) if (const int k = g.pieceOf(int(c)); k >= 0 && g.land[c]) law[c] = to[size_t(k)] ? to[size_t(k)] : g.home[c];
}

// And back: a piece is his who holds more than three fifths of its squares, or of the squares of it that anybody holds. Once a day.
void Campaign::gather() {
    if (!awake() || !farLand || farHolds.size() != farLand->pieces.size()) return;
    const Ground& g = *ground;
    std::vector<std::array<std::pair<uint8_t, int>, 6>> held(farHolds.size());
    std::vector<int> all(farHolds.size());
    for (size_t c = size_t(g.sheets[1].row) * size_t(g.w); c < g.size(); ++c) if (g.land[c]) if (const int k = g.pieceOf(int(c)); k >= 0 && owner[c]) {
        ++all[size_t(k)];
        const uint8_t his = isCommand(owner[c]) ? master(owner[c]) : owner[c];
        for (auto& [who, n] : held[size_t(k)]) if (who == his || !n) { who = his, ++n; break; }
    }
    for (size_t k = 0; k < held.size(); ++k) for (auto& [who, n] : held[k]) if (n && who != farHolds[k] && n * 5 > all[k] * 3) farHolds[k] = who;
    given();
}

int Campaign::nearestRoom(int cell, uint8_t nation, const std::vector<int>& crowd) const {
    const Ground& g = *ground;
    int best = -1;
    double far = 1e18;
    for (int ring = 0; ring < 40 && best < 0; ++ring) for (int dy = -ring; dy <= ring; ++dy) for (int dx = -ring; dx <= ring; ++dx) if (std::max(std::abs(dx), std::abs(dy)) == ring) {
        const int x = g.x(cell) + dx, y = g.y(cell) + dy;
        if (x < 0 || x >= g.w || y < g.sheets[1].row || y >= g.h) continue;
        const int q = y * g.w + x;
        if (g.land[size_t(q)] && passes(nation, owner[size_t(q)]) && crowd[size_t(q)] < 3) if (const double m = std::hypot(dx, dy); m < far) far = m, best = q;
    }
    return best;
}

void Campaign::takeField() {
    if (!awake() || !arrays || arrays->days.empty()) return;
    const Ground& g = *ground;
    const Arrays::Day* d = &arrays->days.front();
    for (auto& q : arrays->days) if (q.day * 24 <= hour) d = &q;
    for (auto& m : arrays->tempers) { Nation& n = nations[m.nation]; n.skill = m.skill, n.planHours = m.planHours, n.boldness = m.boldness, n.replace = m.replace; }
    const int base = int(hqs.size());
    std::vector<int> crowd(g.size());
    for (Hq h : d->hqs) {
        if (h.parent >= 0) h.parent = int16_t(h.parent + base);
        h.until = h.hold = std::max(midnight(), hour);
        hqs.push_back(std::move(h));
    }
    const int first = int(airHqs.size());
    for (AirHq h : d->airHqs) { if (h.parent >= 0) h.parent = int16_t(h.parent + first); airHqs.push_back(std::move(h)); }
    for (Wing w : d->wings) {
        if (nations[w.nation].name.empty() || nations[w.nation].fallen) continue;
        if (!passes(w.nation, owner[size_t(w.cell)])) { w.cell = nearestRoom(w.cell, w.nation, crowd); if (w.cell < 0) continue; }
        if (w.air >= 0) w.air = int16_t(w.air + first);
        if (isCommand(w.nation)) for (auto& o : wings) if (o.nation == keeper(w.nation) && o.role == w.role) { w.quality = o.quality, w.reach = o.reach; break; }
        wings.push_back(std::move(w));
    }
    for (Unit u : d->units) {
        if (nations[u.nation].name.empty() || nations[u.nation].fallen) continue;
        const int best = nearestRoom(u.cell, u.nation, crowd);  // the front may have moved since the table's day
        if (best < 0) continue;
        ++crowd[size_t(best)];
        u.cell = u.target = best;
        if (u.hq >= 0) u.hq = int16_t(u.hq + base);
        // What the war there has cost so far, by the account: places that nobody has filled yet.
        if (const FarHost* h = farHost(u.nation); h && h->owed > 0) u.men = std::max(500, int32_t(int64_t(u.men) * h->men / std::max(1, h->men + h->owed)));
        bool front = false;
        for (int y = -3; y <= 3 && !front; ++y) for (int x = -3; x <= 3 && !front; ++x) if (const int q = best + y * g.w + x; q >= 0 && size_t(q) < g.size() && g.land[size_t(q)]) front = enemies(u.nation, owner[size_t(q)]);
        u.dug = front ? 700 : 200;
        u.state = u.ready > hour ? State::Mobilising : State::Ready;
        nations[u.nation].start += std::max(u.men, u.start);
        units.push_back(std::move(u));
    }
    for (auto& k : known) if (!k.empty()) k.resize(units.size());
}

void Campaign::musters() {
    if (!awake() || !arrays) return;
    const int day = hour / 24;
    for (FarHost& h : farHosts) if (const Afield::Way* w = wayOf(h.nation); w && nations[h.nation].foes && !nations[h.nation].fallen) {
        const FarWord& word = farWord(h.nation);
        const int called = day < word.calledTo ? word.called : 100;       // per cent
        const int64_t room = std::max<int64_t>(0, w->most - h.men - h.calls);       // the fewer it lacks of all it can ever have there, the fewer come
        h.calls += int32_t(std::min<int64_t>(room, int64_t(w->grows) * called / 100 / 52 * std::min<int64_t>(1000, room * 2000 / std::max(1, w->most)) / 1000));
    }
    std::vector<int> crowd;
    std::map<std::string, int> there;
    for (size_t k = 1; k < arrays->days.size(); ++k) {
        const Arrays::Day &last = arrays->days[k - 1], &next = arrays->days[k];
        if (day <= last.day) break;
        if (k + 1 < arrays->days.size() && arrays->days[k + 1].day <= day) continue;       // a later table says who of these there still is
        std::set<std::string> old;
        for (auto& u : last.units) old.insert(u.id);
        std::map<uint8_t, int> count, at_;                      // of each country: how many come between the two days, and the how manieth this one is
        for (auto& u : next.units) if (!old.count(u.id)) ++count[u.nation];
        for (Unit u : next.units) if (!old.count(u.id)) {
            const int due = last.day + (next.day - last.day) * ++at_[u.nation] / count[u.nation];
            if (day < due) continue;
            if (there.empty()) { for (size_t i = 0; i < units.size(); ++i) there[units[i].id] = int(i); crowd.assign(ground->size(), 0); for (auto& o : units) if (o.inField()) ++crowd[size_t(o.cell)]; }
            if (there.count(u.id)) continue;
            FarHost* h = nullptr;
            for (FarHost& q : farHosts) if (q.nation == u.nation) h = &q;
            if (!h || nations[u.nation].fallen || h->calls < u.men) continue;      // it comes as soon as there are men for it
            const int cell = nearestRoom(u.cell, u.nation, crowd);
            if (cell < 0) continue;
            h->calls -= u.men, ++crowd[size_t(cell)];
            const std::string staff = u.hq >= 0 ? next.hqs[size_t(u.hq)].id : "";
            u.hq = -1;
            double far = 1e18;
            for (size_t q = 0; q < hqs.size(); ++q) if (const Hq& o = hqs[q]; o.nation == u.nation && o.level <= 2 && o.cell >= 0) {       // its own, or the nearest
                if (o.id == staff) { u.hq = int16_t(q); break; }
                if (const double m = ground->metres(o.cell, cell); m < far) far = m, u.hq = int16_t(q);
            }
            u.cell = u.target = cell, u.dug = 0, u.ready = 0, u.state = State::Ready, u.experience = int16_t(u.experience * 3 / 4);      // green men, and officers out of older ones
            nations[u.nation].start += u.men;
            there[u.id] = int(units.size());
            enlist(std::move(u));
            say(Event::Note, units.back().nation, cell, 0, nations[units.back().nation].name + " has a new division: " + units.back().name).unit = int(units.size()) - 1;
        }
    }
}

bool Campaign::open(const Arrays::Way& w) const {
    return hour / 24 >= w.opened && std::none_of(w.cells.begin(), w.cells.end(), [&](int32_t c) { return enemies(w.to, owner[size_t(c)]); });
}

// What a war there was about, beside towns and the armies in them: the last ways by which the enemy's arms come, and the places where railways meet. Both hold for either side: who has lost such a place wants it back. Ours
int Campaign::prize(uint8_t n, int cell) const {
    const Ground& g = *ground;
    if (!g.sheet(cell) || !arrays) return 0;
    constexpr int kNear = 4, kWay = 120, kMeet = 40;            // squares; tenths of points
    int v = 0;
    for (auto& w : arrays->ways) {
        const bool his = enemies(n, w.to), ours = n == w.to || friends(n, w.to);
        if ((!his && !ours) || hour / 24 < w.opened) continue;
        if (std::none_of(w.cells.begin(), w.cells.end(), [&](int32_t c) { return g.apart(c, cell) <= kNear; })) continue;
        if (his ? open(w) : enemies(n, owner[size_t(cell)])) v = kWay;
    }
    int lines = 0;
    for (int d = 0; d < 8; ++d) lines += g.rail[size_t(cell)] >> d & 1;
    return v + (lines >= 3 ? kMeet : 0);
}
}  // namespace campaign
