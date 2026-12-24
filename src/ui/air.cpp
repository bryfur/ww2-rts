// The air force on the same table: which commands there are, what each has fit to fly, what it is told to do from the next
// morning on, and what its aircraft do today. An order is made as for a corps: choose, point, approve.
#include "campaign/bombs.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 280, kEdge = 12;
static const char* const kFlights[] = {"Rest", "Air superiority", "Support an army", "Columns", "Reconnaissance", "Railways", "Airfields", "Supply", "Harbours, ships", "Factories", "Home defence"};        // campaign::Sortie
static std::string point(const std::string& place) { return !place.empty() && place[0] >= 'a' && place[0] <= 'z' ? "a point " + place : place; }
static std::string bare(std::string s) { if (size_t i = s.find(" ("); i != std::string::npos && s.back() == ')') s.resize(i); return s; }
// In a list of nothing else: "Leningrad" for the Air Force of the Leningrad Military District.
static std::string listed(const std::string& name) {
    static const std::string before = "Air Force of the ", after = " Military District";
    std::string s = bare(name);
    return s.size() > before.size() + after.size() && s.rfind(before, 0) == 0 && s.compare(s.size() - after.size(), after.size(), after) == 0 ? s.substr(before.size(), s.size() - before.size() - after.size()) : s;
}
static std::string theHq(const std::string& hq) { return hq.empty() || hq.find("Luftflotte") == 0 || hq == "Fighter Command" || hq == "Bomber Command" || hq == "Coastal Command" ? hq : "the " + hq; }

// An aircraft from above, nose up.
static void aircraft(Paint& p, float x, float y, float h, uint32_t c, uint32_t halo = 0) {
    for (int pass = halo ? 0 : 1; pass < 2; ++pass) {
        const float w = pass ? 0 : 1.6f * p.s;
        const uint32_t k = pass ? c : halo;
        p.t.line(x, y - h * 0.5f - w, x, y + h * 0.5f + w, h * 0.17f + 2 * w, h * 0.09f + 2 * w, {k});
        p.t.box(x - h * 0.55f - w, y - h * 0.2f - w, x + h * 0.55f + w, y - h * 0.02f + w, k);
        p.t.box(x - h * 0.21f - w, y + h * 0.33f - w, x + h * 0.21f + w, y + h * 0.45f + w, k);
    }
}

// ---- What there is ----------------------------------------------------------------------------------------------------
bool Ui::flies(const app::Game& g, const Wing& w, int hq) const {               // it belongs to this command, at any depth
    if (w.nation != g.nation) return false;
    for (int k = w.air, n = 0; k >= 0 && n < 8; k = g.war->airHqs[size_t(k)].parent, ++n) if (k == hq) return true;
    return false;
}
int Ui::openAir(const app::Game& g) const { return g.war && aloft_ && skies_ && g.formations.empty() && g.squadron < 0 && airHq_ >= 0 && size_t(airHq_) < g.war->airHqs.size() ? airHq_ : -1; }
AirOrder Ui::flight(const app::Game& g, int hq) const {
    if (auto it = flights_.find(hq); it != flights_.end()) return it->second;
    return g.war->airHqs[size_t(hq)].order;
}
// The commands under the highest one, each with what it has; of the one that is open those below it too.
std::vector<Ui::AirRow> Ui::airRows(const app::Game& g) const {
    const auto& all = g.war->airHqs;
    std::vector<AirRow> top;
    auto sum = [&](int hq) { AirRow r{hq, 0, 0, 0, 0}; for (auto& w : g.war->wings) if (flies(g, w, hq)) r.ready += w.ready, r.planes += w.planes, r.start += w.start; return r; };
    int root = -1;
    for (size_t i = 0; i < all.size() && root < 0; ++i) if (all[i].nation == g.nation && all[i].parent < 0) root = int(i);
    int open = airHq_;
    while (open >= 0 && all[size_t(open)].parent >= 0 && all[size_t(open)].parent != root) open = all[size_t(open)].parent;
    auto below = [&](int hq, int depth) {
        std::vector<AirRow> some;
        for (size_t i = 0; i < all.size(); ++i) if (all[i].nation == g.nation && all[i].parent == hq) if (AirRow r = sum(int(i)); r.start > 0) r.depth = depth, some.push_back(r);
        std::stable_sort(some.begin(), some.end(), [](auto& a, auto& b) { return a.start > b.start; });
        return some;
    };
    std::vector<AirRow> rows;
    for (auto& r : below(root, 0)) {
        rows.push_back(r);
        if (r.hq == open) for (auto& k : below(r.hq, 1)) rows.push_back(k);
    }
    return rows;
}
// What of it can fly this, and how much of that is near enough to its target.
Ui::AirReach Ui::airReach(const app::Game& g, int hq, const AirOrder& o) const {
    const Campaign& c = *g.war;
    AirReach r;
    std::vector<int> at;
    if (o.cell >= 0) at.push_back(o.cell);
    else if (o.hq >= 0) for (int i : under(g, o.hq)) if (c.units[size_t(i)].inField()) at.push_back(c.units[size_t(i)].cell);
    for (auto& w : c.wings) {
        if (!flies(g, w, hq) || w.ready < 3) continue;
        const bool fit = w.role == Role::Fighter ? o.what != Sortie::Supply : w.role == Role::Recon ? o.what == Sortie::Scout : w.role == Role::Transport ? o.what == Sortie::Supply
            : o.what == Sortie::Support || o.what == Sortie::Interdiction || o.what == Sortie::Rails || o.what == Sortie::Airfields || o.what == Sortie::Ports || o.what == Sortie::Works;
        if (!fit) continue;
        r.fit += w.ready;
        const double far = (w.reach * (o.what == Sortie::Ports && w.role == Role::Bomber ? 2 : 1) + 16 + (o.cell >= 0 ? o.reach : 0)) * 1000.0;
        for (int k : at) if (c.ground->metres(w.cell, k) < far) { r.near += w.ready; break; }
    }
    return r;
}
// What a raid has put out of action, in thousandths of the works.
static std::string harm(int v) { return v < 15 ? "hardly a hit" : v < 60 ? "some damage" : v < 160 ? "works damaged" : v < 350 ? "heavy damage" : v < 600 ? "half the works out" : "the works in ruins"; }
std::string Ui::sentence(const app::Game& g, const AirOrder& o) const {
    const Campaign& c = *g.war;
    const std::string who = o.hq >= 0 ? theHq(bare(c.hqs[size_t(o.hq)].name)) : "", where = o.cell >= 0 ? point(c.place(o.cell)) : "";
    const bool army = o.hq >= 0;
    const std::string how = std::string(o.night ? ", by night" : "") + (o.keep ? say(", with %d %% kept back", int(o.keep)) : "") + ".", round = o.reach >= 60 ? say("within %d km of ", int(o.reach)) + where : "near " + where;
    switch (o.what) {
    case Sortie::Superiority: if (!army && o.reach) return "Hold the sky " + round + how; break;
    case Sortie::Interdiction: if (!army && o.reach) return "Strike the enemy's columns " + round + how; break;
    case Sortie::Scout: if (!army && o.reach) return "Reconnoitre " + round + how; break;
    case Sortie::Rails: if (o.reach) return "Cut the enemy's railways " + round + how; break;
    case Sortie::Airfields: if (o.reach) return "Strike the enemy's airfields " + round + how; break;
    case Sortie::Ports: return "Strike harbours and ships " + round + how;
    case Sortie::Works: return "Strike the enemy's works " + round + how;
    case Sortie::Home: return "Guard our own towns " + round + how;
    case Sortie::Support: if (o.keep) return "Support " + (army ? who + " where it fights" : "the troops near " + where) + how; break;
    default: break;
    }
    switch (o.what) {
    case Sortie::Rest: return "Rest and repair.";
    case Sortie::Superiority: return "Keep the enemy's aircraft away from " + (army ? who : where) + ".";
    case Sortie::Support: return army ? "Support " + who + " where it fights." : "Support the troops near " + where + ".";
    case Sortie::Interdiction: return army ? "Strike the enemy's columns before " + who + "." : "Strike the columns near " + where + ".";
    case Sortie::Scout: return "Reconnoitre " + (army ? "before " + who : "near " + where) + ".";
    case Sortie::Rails: return "Strike the railways near " + where + ".";
    case Sortie::Airfields: return "Strike the airfields near " + where + ".";
    default: return "Fly supplies to " + (army ? who : "the troops near " + where) + ".";
    }
}
// What pointing there means: our troops are supported, what is the enemy's is struck, our own country is protected.
bool Ui::aim(const app::Game& g, int hq, float x, float y, Sortie what, AirOrder& o) const {
    const Campaign& c = *g.war;
    o = {what, -1, -1};
    bool bombs = false, fights = false, scouts = false;
    for (auto& w : c.wings) if (flies(g, w, hq)) bombs |= w.role == Role::Bomber || w.role == Role::Dive, fights |= w.role == Role::Fighter, scouts |= w.role == Role::Recon;
    const bool any = what == Sortie::Rest;
    const bool placed = what == Sortie::Rails || what == Sortie::Airfields || what == Sortie::Works || what == Sortie::Ports || what == Sortie::Home;            // these are places, never troops
    if (const int on = counterAt(g, x, y); on >= 0 && !placed) {
        const auto& k = g.counters[size_t(on)];
        const uint8_t n = k.key >= kStaff ? c.hqs[size_t(k.key - kStaff)].nation : c.units[size_t(k.units[0])].nation;
        if (c.friends(g.nation, n)) {
            o.hq = k.key >= kStaff ? k.key - kStaff : c.units[size_t(k.units[0])].hq;
            if (o.hq < 0) o.cell = c.units[size_t(k.units[0])].cell;
            if (any) o.what = bombs ? Sortie::Support : fights ? Sortie::Superiority : scouts ? Sortie::Scout : Sortie::Supply;
            return true;
        }
        if (k.key < kStaff && sighted(k.units[0])) {
            o.cell = sighted(k.units[0])->cell;
            if (any) o.what = bombs ? Sortie::Interdiction : fights ? Sortie::Superiority : Sortie::Scout;
            return true;
        }
    }
    Spot at;
    if (!view_ || !view_->pick(x, y, at.x, at.y)) return false;
    int cell = what == Sortie::Ports ? c.ground->cellAt(at.x, at.y) : square(g, at);       // ships lie on water
    if (cell < 0) return false;
    const bool foe = c.against(g.nation, c.owner[size_t(cell)]);
    // The next field or station, as far as a finger covers.
    const double finger = std::max(14e3, lookDist_ * 0.012);
    auto next = [&](bool field) {
        double best = finger;
        int to = -1;
        auto look = [&](int q) { if (c.against(g.nation, c.owner[size_t(q)])) if (const double d = c.ground->metres(q, cell); d < best) best = d, to = q; };
        if (field) for (auto& f : c.ground->fields) look(f.cell);
        else for (auto& t : c.ground->cities) if (t.people >= 60 && c.ground->rail[size_t(t.cell)]) look(t.cell);
        return to;
    };
    if (any) {
        o.what = Sortie::Superiority;
        if (!bombs && !fights) o.what = scouts ? Sortie::Scout : Sortie::Supply;
        else if (foe && bombs) {
            const int field = next(true), rail = next(false);
            o.what = Sortie::Interdiction;
            if (field >= 0 && (rail < 0 || c.ground->metres(field, cell) <= c.ground->metres(rail, cell))) o.what = Sortie::Airfields, cell = field;
            else if (rail >= 0) o.what = Sortie::Rails, cell = rail;
        }
    } else if (what == Sortie::Rails || what == Sortie::Airfields) { if (const int k = next(what == Sortie::Airfields); k >= 0) cell = k; }
    o.cell = cell;
    return true;
}
bool Ui::airPoint(app::Game& g, float x, float y, Sortie what) {
    const int h = openAir(g);
    AirOrder o;
    if (h < 0) return false;
    if (!aim(g, h, x, y, what, o)) { refusal_ = "No land there", refusedAt_ = -1; return true; }
    const AirOrder was = flight(g, h);                          // how it flies stays as he had it
    if (o.cell >= 0) o.reach = o.what == Sortie::Support || o.what == Sortie::Supply ? 40 : o.what == Sortie::Rails || o.what == Sortie::Airfields || o.what == Sortie::Interdiction ? 80 : 120;
    o.keep = was.keep, o.night = was.night, o.alone = was.alone;
    flights_[h] = o, sound::play(sound::Cue::Pencil);
    return true;
}
// A stroke over the map: round some land, or along it.
void Ui::airStroke(app::Game& g, const std::vector<Spot>& raw) {
    const int h = openAir(g);
    if (h < 0 || raw.empty()) return;
    double x = 0, y = 0, far = 0;
    for (auto& s : raw) x += s.x / double(raw.size()), y += s.y / double(raw.size());
    for (auto& s : raw) far = std::max(far, std::hypot(s.x - x, s.y - y));
    const int cell = g.war->ground->cellAt(x, y);
    if (cell < 0) return;
    AirOrder o = flight(g, h);
    o.what = airWhat_ == Sortie::Rest ? Sortie::Superiority : airWhat_, o.hq = -1, o.cell = cell, o.reach = int16_t(std::clamp(far / 1000, 40.0, 400.0));
    flights_[h] = o, sound::play(sound::Cue::Pencil);
}
bool Ui::signAir(app::Game& g) {
    const int h = openAir(g);
    auto it = h < 0 ? flights_.end() : flights_.find(h);
    if (it == flights_.end()) return false;
    Campaign& c = *g.war;
    const std::string what = sentence(g, it->second);
    if (const Answer a = c.fly(h, it->second); a != Answer::Yes) { refusal_ = capital(campaign::words(a)), refusedAt_ = -1; return true; }
    const AirOrder o = it->second;
    flights_.erase(it), tool_ = Tool::None;
    sound::play(sound::Cue::Stamp);
    const Spot at = o.cell >= 0 ? spot(g, o.cell) : o.hq >= 0 ? base(g, o.hq).at : Spot{};
    news_.push_back({c.hour, c.airHqs[size_t(h)].name + ": " + what, 0, 1, at.x != 0, at});
    g.report("air " + c.airHqs[size_t(h)].name + ": " + what), did("air");
    airHq_ = -1;                                                // signed, and out of his hand, as with a fleet
    return true;
}

// ---- The left paper -------------------------------------------------------------------------------------------
static const char* const kRoles[] = {"Fighters", "Bombers", "Dive bombers", "Reconnaissance", "Transport"};        // campaign::Role
// Men of a crew, and how many of them do not come back when the aircraft is lost: over the enemy nearly all, over one's own land a third. Ours, for the bill alone.
static double airmen(const Wing& w, int planes) { static const double crew[] = {1, 4.5, 2, 3, 4}; return planes * crew[int(w.role)] * (w.role == Role::Fighter ? 0.55 : 0.75); }

void Ui::airNow(const app::Game& g) {
    if (airAt_ == g.war->hour && airWar_ == g.wars) return;
    if (airWar_ != g.wars) airPick_.clear();
    airAt_ = g.war->hour, airWar_ = g.wars;
    const Campaign& c = *g.war;
    airBill_ = {};
    for (auto& w : c.wings) if (w.nation == g.nation) {
        auto& k = airBill_.kinds[int(w.role)];
        const int lost = w.total.lost + w.today.lost;
        k.start += w.start, k.now += w.planes, k.ready += w.ready, k.lost += lost, k.men += airmen(w, lost), airBill_.flown += w.total.flown + w.today.flown;
    }
    // By weeks, out of the books of each day.
    std::map<int, std::pair<int, int>> days;                    // [day]: lost so far, ours and theirs
    for (auto& t : c.tolls) { if (t.nation == g.nation) days[t.day].first = t.planes; else if (c.enemies(g.nation, t.nation)) days[t.day].second += t.planes; }
    int day0 = days.empty() ? 0 : days.begin()->first, o0 = 0, t0 = 0;
    std::pair<int, int> last{0, 0};
    for (auto& [d, v] : days) { last = v; if (d - day0 >= 6) airBill_.weeks.push_back({day0, std::max(0, v.first - o0), std::max(0, v.second - t0)}), o0 = v.first, t0 = v.second, day0 = d + 1; }
    if (!days.empty() && days.rbegin()->first >= day0) airBill_.weeks.push_back({day0, std::max(0, last.first - o0), std::max(0, last.second - t0)});
    // Whose sky it is, by stretches of 128 km: as the fighters of either side fly today.
    airBill_.sky.clear();
    const int wide = std::max(1, c.zoneOf(kZone * c.ground->w)), side = c.side(g.nation);
    std::map<int, std::pair<int, int>> blocks;
    const auto& zones = c.zones();
    if (side >= 0) for (size_t z = 0; z < zones.size(); ++z) if (zones[z].control >= 0) { auto& b = blocks[int(z) / wide / 4 * wide + int(z) % wide / 4]; (zones[z].control == side ? b.first : b.second) += 1; }
    for (auto& [b, v] : blocks) {
        const double x = c.ground->mapX(0) + (b % wide * 4 + 1.5) * kZone * kCell, y = c.ground->mapY(0) + (b / wide * 4 + 1.5) * kZone * kCell;
        airBill_.sky.push_back({{x, y}, v.first > v.second * 2 ? 1 : v.second > v.first * 2 ? 2 : 3});
        ++(v.first > v.second * 2 ? airBill_.ours : v.second > v.first * 2 ? airBill_.theirs : airBill_.open);
    }
    airThink(g);
    for (auto& s : c.bombings) if (c.friends(g.nation, s.by)) airBill_.killed += s.dead; else if (c.friends(g.nation, s.on)) airBill_.suffered += s.dead;
}
// The command under the highest with most of these fit to fly that reach it, and nobody's order. Whoever is near comes first: aircraft 300 km further away count half, or the air force of North Africa is
// sent to Zweibrücken, since it is large and nobody needs it at home. The 300 are ours.
int Ui::airFor(const app::Game& g, Role a, Role b, int cell, int more) const {
    const Campaign& c = *g.war;
    int found = -1;
    double most = 0;
    for (auto& r : airRows(g)) if (!r.depth && !c.airHqs[size_t(r.hq)].held) {
        int n = 0;
        double worth = 0;
        for (auto& w : c.wings) if ((w.role == a || w.role == b) && flies(g, w, r.hq)) if (const double far = c.ground->metres(w.cell, cell); far < (w.reach + more) * 1000.0) n += w.ready, worth += w.ready / (1 + far / 300e3);
        if (n > 11 && worth > most) most = worth, found = r.hq;
    }
    return found;
}

// The one thing in the air most worth doing now that nobody has been told to do: an army of ours under the enemy's sky, one that attacks without bombers, our towns without fighters, railways that feed his front.
void Ui::airThink(const app::Game& g) {
    airIdea_ = {};
    const Campaign& c = *g.war;
    const int side = c.side(g.nation);
    auto best = [&](Role a, Role b, int cell, int more) { return airFor(g, a, b, cell, more); };
    auto offer = [&](int hq, AirOrder o, std::string why) { if (hq < 0 || airIdea_.hq >= 0) return; if (auto it = notNow_.find(why); it != notNow_.end() && c.hour - it->second < 24 * 5) return; airIdea_ = {hq, o, std::move(why)}; };
    if (c.war(g.nation)) if (const auto* s = campaign::bombs::bled(c.bombings, g.nation, c.hour)) for (size_t i = 0; i < c.airHqs.size(); ++i) if (const AirHq& q = c.airHqs[i]; q.nation == g.nation && q.held && q.order.what == Sortie::Works && !q.order.night) {
        AirOrder o = q.order;
        o.night = true;
        offer(int(i), o, say("%d of %d aircraft did not come back from ", int(s->lost), int(s->planes)) + c.place(s->cell) + ". The groups are made up again and stay on their fields for five days.");
        break;
    }
    if (c.war(g.nation)) for (auto& l : c.landings) if (l.live() && l.nation == g.nation && (l.away || (c.hour > l.hour - 10 * 24 && c.hour < l.hour + 14 * 24))) {        // a landing of ours that no fighters cover
        if (std::any_of(c.airHqs.begin(), c.airHqs.end(), [&](const AirHq& q) { return q.nation == g.nation && q.held && q.order.cell >= 0 && c.ground->apart(q.order.cell, l.place) <= 20; })) continue;
        AirOrder o;
        o.what = Sortie::Superiority, o.cell = l.place, o.reach = 90;
        offer(best(Role::Fighter, Role::Fighter, l.place, 90), o, l.away ? "Our men are being taken off " + l.at() + ", and none of our fighters is over them." : "Our landing " + l.at() + " has no fighters over it.");
    }
    if (c.war(g.nation) && side >= 0) {
        struct Army { int hq = -1, bad = 0, help = 0, fights = 0, cell = -1; };
        std::map<int, Army> armies;
        for (auto& u : c.units) if (u.nation == g.nation && u.inField() && u.hq >= 0) {
            int h = u.hq;
            while (h >= 0 && c.hqs[size_t(h)].level < 2) h = c.hqs[size_t(h)].parent;
            if (h < 0) continue;
            const int cell = u.assault >= 0 ? u.assault : u.cell, z = c.zoneOf(cell);
            if (size_t(z) >= c.zones().size() || c.foesNear(g.nation, cell, 3) <= 0) continue;
            Army& a = armies[h];
            a.hq = h, a.cell = u.cell, a.bad += c.zones()[size_t(z)].control >= 0 && c.zones()[size_t(z)].control != side, a.fights += u.assault >= 0, a.help += c.zones()[size_t(z)].support[side] > 0;
        }
        const Army *under = nullptr, *alone = nullptr;
        for (auto& [h, a] : armies) { if (a.bad >= 2 && (!under || a.bad > under->bad)) under = &a; if (a.fights >= 2 && !a.help && (!alone || a.fights > alone->fights)) alone = &a; }
        if (under) { AirOrder o; o.what = Sortie::Superiority, o.hq = under->hq; offer(best(Role::Fighter, Role::Fighter, under->cell, 40), o, "The enemy's fighters hold the sky over " + theHq(bare(c.hqs[size_t(under->hq)].name)) + "."); }
        if (alone) { AirOrder o; o.what = Sortie::Support, o.hq = alone->hq; offer(best(Role::Dive, Role::Bomber, alone->cell, 40), o, capital(theHq(bare(c.hqs[size_t(alone->hq)].name))) + " attacks, and no aircraft helps it."); }
        for (size_t i = c.bombings.size(); i-- > 0 && c.hour - c.bombings[i].hour < 6 * 24;) if (const auto& s = c.bombings[i]; c.friends(g.nation, s.on)) { AirOrder o; o.what = Sortie::Home, o.cell = s.cell, o.reach = 150; offer(best(Role::Fighter, Role::Fighter, s.cell, 150), o, c.place(s.cell) + " was bombed, and no fighters are told off to guard our towns."); break; }
        // Whose army meets nobody can still reach the enemy's fleet at anchor: Wilhelmshaven on 4 September 1939.
        if (armies.empty() && c.sea && g.nation < c.sea.known.size()) {
            const navy::Port* there = nullptr;
            int most = 0;
            for (auto& p : c.sea.book->ports) if (!p.station && p.size >= 2) {
                int n = 0;
                const auto& k = c.sea.known[g.nation];
                for (size_t i = 0; i < k.size() && i < c.sea.squadrons.size(); ++i) if (const navy::Sight& x = k[i]; x.hour >= 0 && (x.flags & navy::Sight::Port) && x.ships && navy::Kind(x.kind) <= navy::Kind::Cruiser && c.enemies(g.nation, c.sea.squadrons[i].nation) && std::hypot(double(x.at.x) - p.at.x, double(x.at.y) - p.at.y) < 30e3) n += x.ships;
                if (n > most) most = n, there = &p;
            }
            if (there && most >= 2) { AirOrder o; o.what = Sortie::Ports, o.cell = c.ground->cellAt(there->at.x, there->at.y), o.reach = 60; if (o.cell >= 0) offer(best(Role::Bomber, Role::Bomber, o.cell, 400), o, "The enemy's great ships lie in harbour at " + english(there->name) + ", and nothing of ours can touch them there but bombers."); }
        }
        int junction = -1;
        for (auto& q : c.ground->cities) if (q.people >= 60 && c.ground->rail[size_t(q.cell)] && c.against(g.nation, c.owner[size_t(q.cell)]) && c.track[size_t(q.cell)] >= 100 && c.foesNear(g.nation, q.cell, 20) > 0 && (junction < 0 || c.trains[size_t(q.cell)] > c.trains[size_t(junction)])) junction = q.cell;
        if (junction >= 0 && c.trains[size_t(junction)] > 1) { AirOrder o; o.what = Sortie::Rails, o.cell = junction, o.reach = 80; offer(best(Role::Bomber, Role::Bomber, junction, 80), o, "The enemy's trains for the front run through " + c.place(junction) + "."); }
    } else {
        const City* town = nullptr;                             // before a war: the greatest town that a neighbour's bombers reach has no fighters over it
        for (auto& q : c.ground->cities) if (c.owner[size_t(q.cell)] == g.nation && (!town || q.people > town->people)) town = &q;
        if (town) { AirOrder o; o.what = Sortie::Home, o.cell = town->cell, o.reach = 150; offer(best(Role::Fighter, Role::Fighter, town->cell, 150), o, "If war comes, nobody is told off to guard the towns round " + c.place(town->cell) + "."); }
    }
}
std::string Ui::airDoing(const app::Game& g, int hq) const {
    const Campaign& c = *g.war;
    for (int k = hq, n = 0; k >= 0 && n < 8; k = c.airHqs[size_t(k)].parent, ++n) if (c.airHqs[size_t(k)].held) { std::string t = sentence(g, c.airHqs[size_t(k)].order); if (!t.empty() && t.back() == '.') t.pop_back(); return t; }
    std::map<int, int> what;
    for (auto& w : c.wings) if (flies(g, w, hq) && w.zone >= 0 && w.sortie != Sortie::Rest) what[int(w.sortie)] += w.ready;
    if (what.empty()) return c.war(g.nation) ? "On its fields" : "At peace, on its fields";
    static const char* const doing[] = {"resting", "over the front", "supporting the army", "striking columns", "scouting", "striking railways", "striking airfields", "flying supplies", "against harbours and ships", "against factories", "over our own towns"};
    const auto top = std::max_element(what.begin(), what.end(), [](auto& a, auto& b) { return a.second < b.second; });
    int all = 0;
    for (auto& [k, n] : what) all += n;
    return say("%d aircraft up today, most ", all) + doing[top->first];
}
float Ui::layAir(Paint& p, app::Game& g, float width, float most) {
    airNow(g);
    seaItems_.clear();
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), inner = width - 24 * s;
    auto item = [&](float h, std::function<void(float x, float y, float r)> draw) { seaItems_.push_back({h * s, std::move(draw)}); };
    auto rule = [&] { item(9, [&p, s, l](float x, float y, float r) { p.t.box(x, y + 4 * s, r, y + 4 * s + l, kRule); }); };
    const auto& b = airBill_;
    const int open = openAir(g);
    if (open < 0) {
        auto fact = [&](const std::string& what, const std::string& value, float share, bool bad, int tab) {
            item(21, [this, &p, s, what, value, share, bad, tab](float x, float y, float r) {
                const Rect row{x - 7 * s, y, r + 7 * s, y + 21 * s};
                if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f)), hint_ = tab ? "What bombs did, and to whom" : "Aircraft and crews: lost, new and ready";
                p.sign(x, y + 15 * s, what, 13);
                const float gx = r - 44 * s;
                if (share >= 0) gaugeOf(p, {gx, y + 6 * s, r, y + 14 * s}, bad ? std::min(share, 0.49f) : share);
                p.sign(share >= 0 ? gx - 7 * s : r, y + 15 * s, value, 13.5f, bad ? kRed : kInk, Right);
                hots_.push_back({row, [this, tab] { airPage_ = true, airTab_ = tab, airTop_ = 0, sound::play(sound::Cue::Paper); }, {}, tab ? "air:raids" : "air:bill"});
            });
        };
        int ready = 0, now = 0, lost = 0;
        double men = 0;
        for (auto& k : b.kinds) ready += k.ready, now += k.now, lost += k.lost, men += k.men;
        // The answer first: how many can fly today, and in a war whose sky it is.
        const std::vector<Figure> top{{thousands(b.kinds[0].ready), "fighters ready"}, {thousands(b.kinds[1].ready + b.kinds[2].ready), "bombers"}, {say("%d %%", ready * 100 / std::max(1, now)), "of all can fly", ready * 2 < now}};
        item(43, [this, &p, s, top](float x, float y, float r) { figures(p, {x - 7 * s, y, r + 7 * s, y + 41 * s}, top, [this] { airPage_ = true, airTab_ = 0, airTop_ = 0, sound::play(sound::Cue::Paper); }, "air:bill", "Aircraft and crews: lost, new and ready"); });
        if (c.war(g.nation)) {
            const int sum = b.ours + b.theirs + b.open;
            if (sum) item(38, [&p, s, l, b, sum](float x, float y, float r) {
                p.sign(x, y + 13 * s, "Whose sky", 13), p.sign(r, y + 13 * s, b.theirs == 0 && b.open == 0 ? std::string("ours, wherever we fly") : say("ours in %d of %d areas", b.ours, sum), 13, b.theirs > b.ours ? kRed : kInk, Right);
                float a = x;
                for (auto [n, ink] : {std::pair{b.ours, kBlue}, {b.open, alpha(kInk, 0.2f)}, {b.theirs, kRed}}) { const float w = (r - x) * float(n) / float(sum); if (n) p.t.box(a, y + 20 * s, a + w - l, y + 29 * s, ink); a += w; }
            });
            else fact("Whose sky", "nobody fights for it", -1, false, 0);
            if (!b.weeks.empty()) fact("Lost this week, ours / theirs", say("%d / %d", b.weeks.back().ours, b.weeks.back().theirs), -1, b.weeks.back().ours > b.weeks.back().theirs * 2 && b.weeks.back().ours > 20, 0);
            if (b.killed || b.suffered) fact("Townspeople killed", say("%s by us, %s here", thousands(b.killed).c_str(), thousands(b.suffered).c_str()), -1, false, 1);
        }
        if (airIdea_.hq >= 0) {
            const auto why = p.lines(airIdea_.why, 12.5f, inner - 16 * s), what = p.lines(listed(c.airHqs[size_t(airIdea_.hq)].name) + ": " + sentence(g, airIdea_.order), 12.5f, inner - 16 * s);
            item(float(why.size() + what.size()) * 15 + 50, [this, &p, &g, s, i = airIdea_, why, what](float x, float y, float r) {
                const float h = (float(why.size() + what.size()) * 15 + 42) * p.s;
                p.t.box(x, y + 5 * s, r, y + 5 * s + h, alpha(kBlue, 0.07f)), p.t.box(x, y + 5 * s, x + 2.5f * s, y + 5 * s + h, kBlue);
                float ty = y + 20 * s;
                for (auto& t : why) p.sign(x + 10 * s, ty, t, 12.5f), ty += 15 * s;
                for (auto& t : what) p.sign(x + 10 * s, ty, t, 12.5f, kBlue), ty += 15 * s;
                button(p, {x + 10 * s, ty - 6 * s, x + 104 * s, ty + 14 * s}, "Look at it", 0, false, [this, &g, i] {
                    takeAir(g, i.hq, 0), flights_[i.hq] = i.order;
                    const Spot at = i.order.cell >= 0 ? spot(g, i.order.cell) : base(g, i.order.hq).at;
                    if (at.x != 0) g.lookAt(at.x, at.y, 900e3);
                }, kBlue, "air:idea");
                button(p, {x + 110 * s, ty - 6 * s, x + 172 * s, ty + 14 * s}, "Not now", 0, false, [this, i, h = g.war->hour] { notNow_[i.why] = h, airAt_ = -1; }, alpha(kInk, 0.6f), "air:notnow");
            });
        } else rule();
        const auto rows = airRows(g);
        // What all of them do alike is said once, over the list.
        const std::string first = rows.empty() ? "" : airDoing(g, rows[0].hq);
        const bool alike = rows.size() > 1 && std::all_of(rows.begin(), rows.end(), [&](auto& w) { return !c.airHqs[size_t(w.hq)].held && !flights_.count(w.hq) && airDoing(g, w.hq) == first; });
        item(18, [&p, s, doing = alike ? first : std::string("Commands")](float x, float y, float r) { p.sign(x, y + 13 * s, doing, 12, kFaint), p.sign(r, y + 13 * s, "ready to fly", 12, kFaint, Right); });
        const float high = alike ? 25 : 36;
        float used = 46 * s;
        for (auto& i : seaItems_) used += i.h;
        const size_t room = size_t(std::max(3.0f, (most - used) / (high * s)));
        airTop_ = std::clamp(airTop_, 0, std::max(0, int(rows.size()) - int(room)));
        for (size_t k = size_t(airTop_); k < rows.size() && k < size_t(airTop_) + room; ++k) item(high, [this, &p, &g, s, high, alike, w = rows[k]](float x, float y, float r) {
            const AirHq& q = g.war->airHqs[size_t(w.hq)];
            const Rect row{x - 7 * s, y, r + 7 * s, y + high * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
            const float gx = r - 36 * s, tx = x + float(w.depth) * 12 * s;
            const bool whole = w.ready * 10 >= w.start * 8;     // some are always in the workshops: the number alone
            p.sign(whole ? r : gx - 6 * s, y + 16 * s, say("%d", w.ready), 14, kInk, Right);
            if (!whole) gaugeOf(p, {gx, y + 7 * s, r, y + 15 * s}, float(w.ready) / float(std::max(1, w.start)));
            p.sign(tx, y + 16 * s, cut(p, listed(q.name), 14.5f, gx - 38 * s - tx), 14.5f, q.held ? kBlue : kInk);
            if (!alike) p.sign(tx, y + 30 * s, fitting(p, flights_.count(w.hq) ? "In pencil: " + sentence(g, flights_.at(w.hq)) : airDoing(g, w.hq), 11.5f, r - tx), 11.5f, q.held ? kBlue : kFaint);
            hots_.push_back({row, [this, &g, h = w.hq, view = p.v.camera.dist] { takeAir(g, h, view); }, [this](int d) { airTop_ -= d; }, "air:" + q.name});
        });
        used = 46 * s;
        for (auto& i : seaItems_) used += i.h;
        std::string best;                                       // the fighter of which we have most
        if (const campaign::Country* k = booksOf(g)) { int64_t many = 0; const auto& all = k->files->data->designs; for (size_t i = 0; i < all.size(); ++i) if (all[i].kind == nation::Fighter && k->economy.fielded(int(i)) > many) many = k->economy.fielded(int(i)), best = all[i].id; }
        if (!best.empty()) photoItem(p, g, most - used, best, nation::Fighter);
    } else {
        const AirHq& q = c.airHqs[size_t(open)];
        item(20, [this, &p, &g, s](float x, float y, float r) { linkRow(p, {x - 7 * s, y - 2 * s, r + 7 * s, y + 18 * s}, "Back to the whole air force", [this] { airHq_ = -1, airPick_.clear(), giving_ = false, tool_ = Tool::None; }, "air:all"); (void)g; });
        item(38, [&p, s, &q, land = c.nations[q.nation].name](float x, float y, float r) {
            aircraft(p, x + 9 * s, y + 17 * s, 18 * s, kInk);
            p.sign(x + 25 * s, y + 17 * s, cut(p, bare(q.name), 16.5f, r - x - 42 * s), 16.5f), p.sign(x + 25 * s, y + 33 * s, q.commander.empty() ? land : q.commander, 12, kFaint);
            if (q.held) p.t.frame(r - 11 * s, y + 6 * s, r, y + 17 * s, 1.5f * s, kBlue), p.t.box(r - 8 * s, y + 9 * s, r - 3 * s, y + 14 * s, kBlue);
        });
        const auto words = p.lines(q.held ? sentence(g, q.order) : "Its staff leads it. " + airDoing(g, open) + ".", 13, inner);
        item(float(words.size()) * 16 + 4, [&p, s, words, mine = q.held](float x, float y, float) { for (auto& t : words) p.sign(x, y + 13 * s, t, 13, mine ? kBlue : kInk), y += 16 * s; });
        // What came of it.
        AirToll toll;
        double men = 0;
        for (auto& k : c.wings) if (flies(g, k, open)) { for (auto n : {&AirToll::flown, &AirToll::lost, &AirToll::hurt, &AirToll::shot, &AirToll::cuts, &AirToll::tons}) toll.*n += k.today.*n + k.total.*n; men += airmen(k, k.today.lost + k.total.lost); }
        std::string sum = toll.flown ? thousands(toll.flown) + say(" sorties, %s aircraft lost with some %s men", thousands(toll.lost).c_str(), thousands(int64_t(men + 0.5)).c_str()) : "";
        if (toll.shot) sum += ", " + thousands(toll.shot) + " destroyed on their fields";
        if (toll.cuts) sum += say(", %d %s cut", int(toll.cuts), toll.cuts == 1 ? "junction" : "junctions");
        if (!sum.empty()) { const auto t = p.lines(sum + ".", 12.5f, inner); item(float(t.size()) * 15 + 3, [&p, s, t](float x, float y, float) { for (auto& u : t) p.sign(x, y + 12 * s, u, 12.5f), y += 15 * s; }); }
        // Where it is today: the greatest three.
        struct Task { int zone; Sortie what; int planes; };
        std::vector<Task> tasks;
        for (auto& k : c.wings) if (flies(g, k, open) && k.zone >= 0 && k.sortie != Sortie::Rest) { auto it = std::find_if(tasks.begin(), tasks.end(), [&](auto& t) { return t.zone == k.zone && t.what == k.sortie; }); if (it == tasks.end()) tasks.push_back({k.zone, k.sortie, k.ready}); else it->planes += k.ready; }
        std::stable_sort(tasks.begin(), tasks.end(), [](auto& a, auto& b) { return a.planes > b.planes; });
        if (tasks.size() > 3) tasks.resize(3);
        const int wide = std::max(1, c.zoneOf(kZone * c.ground->w)), side = c.side(g.nation);
        for (size_t i = 0; i < tasks.size(); ++i) {
            const Task t = tasks[i];
            const int cell = std::min(c.ground->h - 1, t.zone / wide * kZone + kZone / 2) * c.ground->w + std::min(c.ground->w - 1, t.zone % wide * kZone + kZone / 2);
            std::string gain;
            bool bad = false;
            if (side >= 0 && size_t(t.zone) < c.zones().size()) {
                const Zone& z = c.zones()[size_t(t.zone)];
                if (t.what == Sortie::Support) gain = say("adds %d %% to attacks", int(z.support[side]));
                else if (t.what == Sortie::Interdiction) gain = say("slows columns by %d %%", int(z.harm[side]));
                else if (t.what == Sortie::Superiority || t.what == Sortie::Home) gain = z.control == side ? "the sky is ours" : z.control < 0 ? "the sky is contested" : "the sky is the enemy's", bad = z.control >= 0 && z.control != side;
                else if (t.what == Sortie::Ports) {             // whoever of ours found it: nobody writes down which group
                    int sunk = 0;
                    for (size_t n = c.sea.losses.size(); n-- > 0 && c.hour - c.sea.losses[n].hour < 7 * 24;) sunk += c.sea.losses[n].by == g.nation && c.sea.losses[n].cause == uint8_t(navy::Cause::Bombs);
                    gain = sunk ? say(sunk == 1 ? "%d ship sunk this week" : "%d ships sunk this week", sunk) : "no ship sunk this week";
                } else if (t.what == Sortie::Works) {
                    for (size_t n = c.bombings.size(); n-- > 0 && gain.empty();) if (const auto& b = c.bombings[n]; b.by == g.nation && b.seen >= 0 && c.zoneOf(b.cell) == t.zone) gain = "photographs: " + harm(b.seen);
                }
            }
            item(18, [this, &p, &g, s, t, i, gain, bad, what = std::string(kFlights[int(t.what)]) + ", " + c.place(cell), at = spot(g, cell), d = p.v.camera.dist](float x, float y, float r) {
                const Rect row{x - 7 * s, y, r + 7 * s, y + 18 * s};
                if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
                const float gw = gain.empty() ? 0 : p.t.width(gain, {11.5f * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
                p.sign(x, y + 13 * s, cut(p, say("%d ", t.planes) + what, 12.5f, r - x - gw), 12.5f, kInk), p.sign(r, y + 13 * s, gain, 11.5f, bad ? kRed : kFaint, Right);
                hots_.push_back({row, [&g, at, d] { g.lookAt(at.x, at.y, d > 700e3 ? 500e3 : 0); }, {}, say("sortie:%zu", i + 1)});
            });
        }
        rule();
        if (giving_) {
            item(20, [&p, s, n = airPick_.size()](float x, float y, float) { p.sign(x, y + 13 * s, n == 1 ? "This group goes to" : say("These %zu groups go to", n), 12.5f, kFaint); });
            for (size_t i = 0; i < c.airHqs.size(); ++i) if (const AirHq& t = c.airHqs[i]; t.nation == g.nation && int(i) != open && t.parent >= 0 && c.airHqs[size_t(t.parent)].parent < 0 && seaItems_.size() < 18)
                item(22, [this, &p, &g, s, to = int(i), name = listed(t.name)](float x, float y, float r) { linkRow(p, {x - 7 * s, y, r + 7 * s, y + 21 * s}, name, [this, &g, to] { giveWings(g, to); }, "give:" + name); });
            item(26, [this, &p, &g, s](float x, float y, float r) { linkRow(p, {x - 7 * s, y, r + 7 * s, y + 21 * s}, "A new air command", [this, &g] { giveWings(g, -1); }, "give:new"); });
            item(30, [this, &p, s](float x, float y, float) { button(p, {x, y + 2 * s, x + 74 * s, y + 24 * s}, "Cancel", 0, false, [this] { giving_ = false; }, alpha(kInk, 0.7f), "give:cancel"); });
        } else {
            // By kinds, each with its number and how it stands; its groups at a click.
            struct Sum { std::vector<int> list; int ready = 0, planes = 0, start = 0; } sums[5];
            for (int k = 0; k < int(c.wings.size()); ++k) if (const Wing& w = c.wings[size_t(k)]; w.planes > 0 && flies(g, w, open)) { auto& u = sums[int(w.role)]; u.list.push_back(k), u.ready += w.ready, u.planes += w.planes, u.start += w.start; }
            int kinds = 0;
            for (auto& u : sums) kinds += !u.list.empty(), std::stable_sort(u.list.begin(), u.list.end(), [&](int a, int z) { return c.wings[size_t(a)].planes > c.wings[size_t(z)].planes; });
            float used = 46 * s;
            for (auto& i : seaItems_) used += i.h;
            const size_t room = size_t(std::max(3.0f, (most - used - (54 + 15 + float(kinds) * 24) * s) / (20 * s)));
            item(15, [&p, s](float, float y, float r) { p.sign(r - 40 * s, y + 10 * s, "Fit to fly", 10.5f, kFaint, Right), p.sign(r - 34 * s, y + 10 * s, "Strength", 10.5f, kFaint); });
            auto tick = [&p, s, l](float x, float y, bool on) { p.t.frame(x, y, x + 11 * s, y + 11 * s, l, alpha(kInk, 0.6f)); if (on) p.t.line(x + 2 * s, y + 5 * s, x + 5 * s, y + 9 * s, 1.8f * s, kBlue), p.t.line(x + 5 * s, y + 9 * s, x + 12 * s, y - 1 * s, 1.8f * s, kBlue); };
            for (int k : {0, 2, 1, 3, 4}) if (const Sum& u = sums[k]; !u.list.empty()) {
                const bool here = airKind_ == k;
                item(24, [this, &p, s, tick, k, here, u](float x, float y, float r) {
                    const Rect row{x - 7 * s, y, r + 7 * s, y + 23 * s}, box{x - 7 * s, y, x + 15 * s, y + 23 * s};
                    if (here) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.06f));
                    if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f)), hint_ = say("%zu groups", u.list.size());
                    const bool all = std::all_of(u.list.begin(), u.list.end(), [&](int q) { return airPick_.count(q) > 0; });
                    tick(x, y + 6 * s, all), p.sign(x + 17 * s, y + 16 * s, kRoles[k], 13.5f), p.sign(r - 40 * s, y + 16 * s, say("%d of %d", u.ready, u.planes), 12.5f, kInk, Right);
                    gaugeOf(p, {r - 34 * s, y + 8 * s, r, y + 16 * s}, float(u.ready) / float(std::max(1, u.start)));
                    hots_.push_back({row, [this, k] { airKind_ = airKind_ == k ? -1 : k, airTop_ = 0, sound::play(sound::Cue::Paper); }, {}, std::string("role:") + kRoles[k]});
                    hots_.push_back({box, [this, u, all] { for (int q : u.list) if (all) airPick_.erase(q); else airPick_.insert(q); sound::play(sound::Cue::Pencil); }, {}, std::string("pick:") + kRoles[k]});
                });
                if (!here) continue;
                airTop_ = std::clamp(airTop_, 0, std::max(0, int(u.list.size()) - int(room)));
                for (size_t i = size_t(airTop_); i < u.list.size() && i < size_t(airTop_) + room; ++i) item(20, [this, &p, &g, s, tick, k = u.list[i]](float x, float y, float r) {
                    const Wing& w = g.war->wings[size_t(k)];
                    const Rect row{x - 7 * s, y, r + 7 * s, y + 20 * s};
                    const bool on = airPick_.count(k) > 0;
                    if (on) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f)), hint_ = w.plane + say(", on the field at %s, reach %d km", g.war->place(w.cell).c_str(), int(w.reach));
                    tick(x + 17 * s, y + 5 * s, on), p.sign(x + 34 * s, y + 14 * s, cut(p, w.name, 12.5f, 92 * s), 12.5f), p.sign(x + 130 * s, y + 14 * s, cut(p, w.plane, 11.5f, 60 * s), 11.5f, kFaint);
                    p.sign(r - 40 * s, y + 14 * s, say("%d of %d", int(w.ready), int(w.planes)), 12, kInk, Right);
                    gaugeOf(p, {r - 34 * s, y + 7 * s, r, y + 14 * s}, float(w.ready) / float(std::max<int>(1, w.start)));
                    hots_.push_back({row, [this, k] { if (!airPick_.erase(k)) airPick_.insert(k); sound::play(sound::Cue::Pencil); }, [this](int d) { airTop_ -= d; }, "wing:" + w.name});
                });
                if (u.list.size() > room) item(16, [&p, s, more = u.list.size() - room](float x, float y, float) { p.sign(x + 34 * s, y + 11 * s, say("and %zu more: scroll", more), 11.5f, kFaint); });
            }
            item(32, [this, &p, &g, s, any = !airPick_.empty(), led = q.held](float x, float y, float r) {
                button(p, {x, y + 6 * s, x + 94 * s, y + 28 * s}, "Give away", 0, false, any ? std::function<void()>([this] { giving_ = true; }) : nullptr, kInk, "air:give");
                button(p, {r - 118 * s, y + 6 * s, r, y + 28 * s}, "Its staff leads it", 'l', false, led ? std::function<void()>([this, &g] { letGo(g); }) : nullptr, kBlue, "air:leave");
            });
        }
    }
    float all = 0;
    for (auto& i : seaItems_) all += i.h;
    return all;
}
void Ui::takeAir(app::Game& g, int hq, double view) {
    if (airHq_ == hq && g.formations.empty() && view > 0) {     // again: to where its fields are
        double fx = 0, fy = 0, n = 0;
        for (auto& k : g.war->wings) if (k.planes > 0 && flies(g, k, hq)) { const Spot f = spot(g, k.cell); fx += f.x * k.planes, fy += f.y * k.planes, n += k.planes; }
        if (n > 0) g.lookAt(fx / n, fy / n, view > 1.6e6 ? 1.1e6 : 0);
    }
    airHq_ = hq, g.formations.clear(), g.squadron = -1, offers_.clear(), tool_ = Tool::None, airPick_.clear(), giving_ = false, airTop_ = 0;
    sound::play(sound::Cue::Paper);
}
void Ui::giveWings(app::Game& g, int to) {
    Campaign& c = *g.war;
    if (airPick_.empty()) return;
    if (to < 0) {
        int n = 1;
        std::string name;
        do name = say("Air Group %c", 'A' + n - 1); while (std::any_of(c.airHqs.begin(), c.airHqs.end(), [&](auto& q) { return q.nation == g.nation && q.name == name; }) && ++n < 26);
        to = c.raiseAir(g.nation, name);
    }
    if (to < 0) return;
    const std::string what = airPick_.size() == 1 ? c.wings[size_t(*airPick_.begin())].name : say("%zu groups", airPick_.size());
    for (int k : airPick_) c.handWing(k, to);
    news_.push_back({c.hour, c.airHqs[size_t(to)].name + ": " + what + (airPick_.size() == 1 ? " joins it." : " join it."), 0, 1, false, {}});
    g.report("air " + c.airHqs[size_t(to)].name + ": given " + what);
    airPick_.clear(), giving_ = false, airAt_ = -1, takeAir(g, to, 0), sound::play(sound::Cue::Stamp);
}

// ---- The slip with its task -----------------------------------------------------------------------------------
void Ui::flightSheet(Paint& p, app::Game& g) {
    const int h = openAir(g);
    if (h < 0 || ask_ || pool_ || lull_ || slips_.his()) return;                // what asks him something comes first
    const Campaign& c = *g.war;
    const AirHq& q = c.airHqs[size_t(h)];
    const bool changed = flights_.count(h) > 0, aims = tool_ == Tool::Air, has = changed || q.held;
    const AirOrder o = flight(g, h);
    const float s = p.s, line = std::max(1.0f, s), w = 330 * s, inner = w - 24 * s;
    int above = q.parent;                                       // whose order it follows if it has none of its own
    while (above >= 0 && !c.airHqs[size_t(above)].held) above = c.airHqs[size_t(above)].parent;
    std::string say_ = aims ? airWhat_ == Sortie::Support || airWhat_ == Sortie::Supply ? "Click an army of ours, or a place." : "Click a place, or draw round the land it is to cover." : has ? sentence(g, o) : above >= 0 ? sentence(g, c.airHqs[size_t(above)].order) : "Its staff leads it: it decides every morning.";
    std::string note;
    bool bad = false;
    if (has && !aims) {
        const AirReach k = airReach(g, h, o);
        if (o.what == Sortie::Rest) note = "All its aircraft stay on the ground.";
        else if (!k.fit) note = "It has no aircraft for this.", bad = true;
        else if (!k.near) note = o.reach > 0 ? "None of its aircraft can reach it from where they are: they move to fields nearer to it first." : say("None of its %d aircraft can reach it.", k.fit), bad = o.reach <= 0;
        else note = say("%d of %d aircraft can reach it", k.near, k.fit) + (o.keep ? say(", %d stay behind.", k.near * o.keep / 100) : ".");
        if (o.what != Sortie::Rest && k.fit) {
            if (o.what == Sortie::Works) {
                const auto odds = c.raidOdds(h, o);
                if (odds.cell < 0) note += c.war(g.nation) ? " There are no works of the enemy." : "", bad |= c.war(g.nation);
                else note += say(" Of a hundred aircraft some %d will be lost%s, and of a hundred bombs some %d fall on %s.", std::max(1, int(odds.lost + 0.5)), o.night ? " to the enemy, wind and ice" : odds.lost > 20 ? " to the fighters there" : "", int(odds.town + 0.5), c.place(odds.cell).c_str()) + " They kill people who live beside the works.";
            } else if (o.night) note += " By night few are shot down and few bombs hit.";
            else if (o.alone && (o.what == Sortie::Rails || o.what == Sortie::Ports)) note += " Without fighters many will not come back.";
        }
        note += changed ? " From 5:00 in the morning." : "";
    } else if (!aims && above >= 0) note = "As ordered for " + theHq(bare(c.airHqs[size_t(above)].name)) + ".";
    const auto words = p.lines(say_, 13.5f, inner), notes = note.empty() ? std::vector<std::string>{} : p.lines(note, 12.5f, inner);
    const bool more = has && !aims && o.what != Sortie::Rest && o.what != Sortie::Supply;
    const float high = (46 + 4 * 24 + (more ? 28 : 0) + 15 + float(words.size()) * 17 + float(notes.size()) * 15 + 48) * s;
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    slip_ = {x1 - w, y1 - high, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, "Orders", 23);
    p.sign(r, slip_.y0 + 26 * s, cut(p, bare(q.name), 13, inner - 80 * s), 13, kFaint, Right);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + line, alpha(kInk, 0.6f));
    float y = slip_.y0 + 42 * s;
    static const struct { Sortie what; const char* hint; } tabs[] = {{Sortie::Superiority, "Drive the enemy's aircraft out of the sky there"}, {Sortie::Support, "Help an army where it fights"}, {Sortie::Interdiction, "Strike what marches behind the enemy's front"},
        {Sortie::Rails, "Cut the enemy's railway junctions"}, {Sortie::Airfields, "Strike aircraft on their fields"}, {Sortie::Ports, "Strike harbours, warships and merchant ships"}, {Sortie::Works, "Strike the enemy's works"}, {Sortie::Home, "Fighters over our own towns"},
        {Sortie::Scout, "See what stands and marches there, and photograph what bombs did"}, {Sortie::Supply, "Fly supplies to troops that are cut off"}, {Sortie::Rest, "Rest and repair"}};
    const float gap = 3 * s, tw = (inner - 2 * gap) / 3;
    for (int i = 0; i < 11; ++i) {
        const Sortie k = tabs[i].what;
        const float bx = x + float(i % 3) * (tw + gap), by = y + float(i / 3) * 24 * s;
        const bool on = aims ? airWhat_ == k : has && o.what == k;
        if (button(p, {bx, by, bx + tw, by + 21 * s}, kFlights[int(k)], 0, on, [this, h, k, o, has] {
            const bool placed = k == Sortie::Rails || k == Sortie::Airfields || k == Sortie::Works || k == Sortie::Ports || k == Sortie::Home;
            if (k == Sortie::Rest) { flights_[h] = {}, tool_ = Tool::None; return; }
            if (has && (o.cell >= 0 || (o.hq >= 0 && !placed))) { AirOrder n = o; n.what = k, flights_[h] = n, tool_ = Tool::None; return; }     // the same place, another task
            airWhat_ = k, tool_ = Tool::Air;
        }, kBlue, std::string("fly:") + kFlights[int(k)])) hint_ = tabs[i].hint;
    }
    y += 4 * 24 * s + 3 * s;
    if (more) {                                                 // by day or by night, with or without fighters, and what stays behind
        auto turn = [this, h, o](auto change) { return [this, h, o, change] { AirOrder n = o; change(n), flights_[h] = n; }; };
        const bool bombs = o.what == Sortie::Works || o.what == Sortie::Ports || o.what == Sortie::Rails || o.what == Sortie::Airfields;
        float bx = x;
        auto put = [&](const char* word, float wide, bool on, bool live, std::function<void()> click, const char* hint) { if (button(p, {bx, y, bx + wide * s, y + 21 * s}, word, 0, on, live ? std::move(click) : nullptr, kBlue, std::string("air:") + word)) hint_ = hint; bx += wide * s + gap; };
        put(o.night ? "By night" : "By day", 66, o.night, bombs, turn([](AirOrder& n) { n.night = !n.night; }), o.night ? "Fly by day: more bombs hit, and the enemy's fighters are up" : "Fly by night: most bombs fall in open country, and nobody flies in bad weather");
        put(o.alone ? "No escort" : "Escorted", 70, !o.alone, bombs && !o.night, turn([](AirOrder& n) { n.alone = !n.alone; }), o.alone ? "Its fighters stay over their own fields" : "Its fighters go with its bombers as far as they reach");
        p.sign(r - 3 * 33 * s - 2 * gap - 6 * s, y + 15 * s, "Kept back", 12, kFaint, Right);
        bx = r - 3 * 33 * s - 2 * gap;
        for (int k : {0, 25, 50}) { static const char* const words_[] = {"none", "25 %", "50 %"}; put(words_[k / 25], 33, o.keep == k, true, turn([k](AirOrder& n) { n.keep = int16_t(k); }), "What stays on its fields: it is repaired sooner, and is there tomorrow"); }
        y += 28 * s;
    }
    y += 13 * s;
    for (auto& t : words) p.sign(x, y, t, 13.5f, has || aims ? kBlue : kInk), y += 17 * s;
    for (auto& t : notes) p.sign(x, y, t, 12.5f, bad ? kRed : kFaint), y += 15 * s;
    y = slip_.y1 - 40 * s;
    const Rect ok{x, y, x + 150 * s, y + 28 * s};
    if (changed && !aims) {
        p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f));
        p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, line, alpha(kRed, 0.7f));
        stamp(p, ok, "Approve", kRed);
        hots_.push_back({ok, [this, &g] { signAir(g); }, {}, "button:Approve"});
    } else p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, line, alpha(kFaint, 0.3f)), stamp(p, ok, "Approve", alpha(kFaint, 0.35f));
    if (changed || aims) button(p, {r - 58 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this, h] { flights_.erase(h), tool_ = Tool::None; });
    else if (q.held && o.cell >= 0) button(p, {r - 96 * s, y + 3 * s, r, y + 25 * s}, "Another place", 0, false, [this, k = o.what] { airWhat_ = k, tool_ = Tool::Air; }, kBlue, "air:another");
}

// ---- The bill -------------------------------------------------------------------------------------------------
void Ui::airBillSheet(Paint& p, app::Game& g) {
    airNow(g);
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1080 * s, p.v.w - 24 * s), h = std::min(640 * s, p.v.h - 24 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 46);
    p.sheet({x0, y0, x0 + w, y0 + h}, 46);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 34 * s, e = x0 + w - 34 * s;
    p.sign(e, y0 + 42 * s, campaign::dateOf(c.hour / 24), 15, kFaint, Right);
    static const char* const pages[] = {"Aircraft and crews", "What the bombs did"};
    float tx = x;
    for (int i = 0; i < 2; ++i) {
        const float tw = p.t.width(pages[i], {17 * s, 0, 0, 0.012f, Text::Sign}) + 24 * s;
        const Rect r{tx, y0 + 24 * s, tx + tw, y0 + 54 * s};
        const bool here = airTab_ == i;
        if (here) p.t.box(r.x0, r.y0, r.x1, r.y1, kInk); else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.1f));
        p.sign(tx + 12 * s, y0 + 44 * s, pages[i], 17, here ? kPaper : kInk);
        hots_.push_back({r, [this, i] { airTab_ = i, airTop_ = 0, sound::play(sound::Cue::Paper); }, {}, say("airpage:%d", i + 1)});
        tx += tw + 4 * s;
    }
    p.t.box(x, y0 + 54 * s, e, y0 + 54 * s + 2 * l, kInk);
    const Rect r{x, y0 + 72 * s, e, y0 + h - 54 * s};
    const auto& b = airBill_;
    if (airTab_ == 0) {
        const float mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.56f);
        p.title(r.x0, r.y0 + 16 * s, "What we have", 22);
        static const char* const heads[] = {"at first", "lost", "new", "now", "fit to fly"};
        float col[5];
        for (int i = 0; i < 5; ++i) col[i] = r.x0 + (200 + float(i) * 72) * s, p.sign(col[i], r.y0 + 44 * s, heads[i], 12, kFaint, Right);
        float y = r.y0 + 54 * s;
        int64_t sum[5] = {};
        double men = 0;
        auto row = [&](const std::string& name, const int64_t (&v)[5], bool bold) {
            p.sign(r.x0, y + 16 * s, name, bold ? 14.5f : 14);
            for (int i = 0; i < 5; ++i) p.sign(col[i], y + 16 * s, v[i] ? thousands(v[i]) : "\u2013", 14, i == 1 && v[i] ? kRed : i == 2 && v[i] ? kBlue : kInk, Right);
            y += 24 * s, p.t.box(r.x0, y - l, mid - 24 * s, y, alpha(kRule, bold ? 0 : 0.7f));
        };
        for (int k : {0, 2, 1, 3, 4}) if (const auto& q = b.kinds[k]; q.start + q.now > 0) {
            const int64_t v[5] = {q.start, q.lost, std::max(0, q.now - q.start + q.lost), q.now, q.ready};
            for (int i = 0; i < 5; ++i) sum[i] += v[i];
            men += q.men, row(kRoles[k], v, false);
        }
        p.t.box(r.x0, y, mid - 24 * s, y + l, alpha(kInk, 0.6f)), y += 2 * s, row("All", sum, true);
        y += 14 * s;
        const int flown = b.flown;
        for (auto& t : p.lines(flown ? thousands(flown) + " sorties since the war began. One aircraft was lost in " + thousands(std::max<int64_t>(1, flown / std::max<int64_t>(1, sum[1]))) + ". Some " + thousands(int64_t(men + 0.5)) + " men of the crews are dead or taken prisoner; the others came down on our side and fly again." : "Nothing has flown against an enemy yet.", 13.5f, mid - 28 * s - r.x0)) p.sign(r.x0, y, t, 13.5f), y += 17 * s;
        y += 6 * s;
        int hurt = 0;
        for (auto& k : c.wings) if (k.nation == g.nation) hurt += k.planes - k.ready;
        for (auto& t : p.lines(say("%s stand in the hangars to be repaired. The mechanics give back a quarter of them every night, as long as there are parts.", thousands(hurt).c_str()), 13.5f, mid - 28 * s - r.x0)) p.sign(r.x0, y, t, 13.5f), y += 17 * s;
        p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
        const float cx = mid + 10 * s;
        p.title(cx, r.y0 + 16 * s, "Lost, week by week", 22);
        p.t.box(cx, r.y0 + 32 * s, cx + 10 * s, r.y0 + 42 * s, kRed), p.sign(cx + 15 * s, r.y0 + 42 * s, "ours", 12.5f), p.t.box(cx + 58 * s, r.y0 + 32 * s, cx + 68 * s, r.y0 + 42 * s, kBlue), p.sign(cx + 73 * s, r.y0 + 42 * s, "the enemy's, by our count", 12.5f);
        int most = 10;
        for (auto& k : b.weeks) most = std::max({most, k.ours, k.theirs});
        const float top = r.y0 + 74 * s, foot = r.y1 - 26 * s;
        const size_t show = std::min<size_t>(b.weeks.size(), 16), from = b.weeks.size() - show;
        const float step = std::min(56 * s, (r.x1 - cx) / float(std::max<size_t>(1, show)));
        p.t.box(cx, foot, r.x1, foot + l, alpha(kInk, 0.6f));
        for (size_t i = from; i < b.weeks.size(); ++i) {
            const auto& k = b.weeks[i];
            const float bx = cx + float(i - from) * step, bw = step * 0.36f;
            p.t.box(bx + step * 0.1f, foot - (foot - top) * float(k.ours) / float(most), bx + step * 0.1f + bw, foot, kRed), p.t.box(bx + step * 0.14f + bw, foot - (foot - top) * float(k.theirs) / float(most), bx + step * 0.14f + 2 * bw, foot, kBlue);
            if (step > 40 * s) for (int of : {0, 1}) if (const int n = of ? k.theirs : k.ours) p.sign(bx + step * (of ? 0.68f : 0.28f), foot - (foot - top) * float(n) / float(most) - 4 * s, thousands(n), 10.5f, of ? kBlue : kRed, Centre);
            const std::string d = campaign::dateOf(k.day);
            if (step > 34 * s || (i - from) % 3 == 0) p.sign(bx + step * 0.1f, foot + 15 * s, d.substr(0, d.find(' ') + 4), 11, kFaint);
            if (over({bx, top, bx + step, foot + 16 * s})) hint_ = "Week from " + d.substr(0, d.rfind(' ')) + say(": %d of ours, %d of theirs", k.ours, k.theirs);
        }
        if (b.weeks.empty()) p.sign(cx, r.y0 + 70 * s, "No losses.", 13.5f, kFaint);
    } else {
        float y = r.y0 + 16 * s;
        p.title(r.x0, y, "Raids on towns", 22);
        const std::string sum = b.killed || b.suffered ? "Killed in towns: " + thousands(b.killed) + " people by our side's bombs, " + thousands(b.suffered) + " by the enemy's" : "No town has been bombed for its works";
        p.sign(r.x1, y, sum, 13.5f, kInk, Right);
        static const char* const heads[] = {"", "Town", "Flown by, aircraft", "Tonnes", "Lost", "The crews report", "Photographs show", "Townspeople killed"};
        static const float at[] = {0, 72, 262, 452, 508, 530, 672, 1012};
        y += 26 * s;
        const float k = (r.x1 - r.x0) / (1012 * s) * s;
        for (int i = 1; i < 8; ++i) p.sign(r.x0 + at[i] * k, y, heads[i], 12, kFaint, i == 3 || i == 4 || i == 7 ? Right : Left);
        y += 8 * s;
        const int room = int((r.y1 - 40 * s - y) / (23 * s));
        airTop_ = std::clamp(airTop_, 0, std::max(0, int(c.bombings.size()) - room));
        hots_.push_back({r, {}, [this](int d) { airTop_ -= d; }});
        int n = 0;
        for (size_t i = c.bombings.size(); i-- > 0;) {
            const Strike& q = c.bombings[i];
            if (!c.friends(g.nation, q.by) && !c.friends(g.nation, q.on) && !c.enemies(g.nation, q.by)) continue;
            if (n++ < airTop_) continue;
            if (y + 23 * s > r.y1 - 36 * s) break;
            const bool ours = c.friends(g.nation, q.by);
            const std::string d = campaign::dateOf(q.hour / 24);
            const Rect line{r.x0 - 6 * s, y, r.x1 + 6 * s, y + 22 * s};
            if (over(line)) p.t.box(line.x0, line.y0, line.x1, line.y1, kWash);
            p.sign(r.x0, y + 15 * s, d.substr(0, d.find(' ') + 4), 13, kFaint), p.sign(r.x0 + at[1] * k, y + 15 * s, cut(p, c.place(q.cell) + (q.night ? ", by night" : ""), 14, (at[2] - at[1] - 10) * k), 14);
            p.sign(r.x0 + at[2] * k, y + 15 * s, cut(p, c.nations[q.by].name + say(", %d", int(q.planes)), 13, (at[3] - at[2] - 50) * k), 13, ours ? kBlue : kRed);
            p.sign(r.x0 + at[3] * k, y + 15 * s, thousands(q.tons), 13, kInk, Right), p.sign(r.x0 + at[4] * k, y + 15 * s, ours ? say("%d", int(q.lost)) : "\u2013", 13, q.lost && ours ? kRed : kInk, Right);
            p.sign(r.x0 + at[5] * k, y + 15 * s, ours ? harm(q.claimed) : "\u2013", 13);        // of raids on us we know what they did
            p.sign(r.x0 + at[6] * k, y + 15 * s, !ours ? harm(q.harm) : q.seen >= 0 ? harm(q.seen) : c.hour - q.hour > 12 * 24 ? "nothing was photographed" : "not photographed yet", 13, ours && q.seen < 0 ? kFaint : kInk);
            p.sign(r.x1, y + 15 * s, thousands(q.dead), 14, q.dead ? kRed : kFaint, Right);
            hots_.push_back({line, [this, &g, m = spot(g, q.cell)] { airPage_ = false, g.lookAt(m.x, m.y, 300e3); }, {}, say("raid:%d", n)});
            y += 23 * s;
        }
        if (!n) for (auto& t : p.lines("When works are bombed, the raid is written down here: what the crews report, what photographs show some days later, and how many people of the town were killed, whoever flew it.", 13.5f, 620 * s)) p.sign(r.x0, y + 18 * s, t, 13.5f, kFaint), y += 17 * s;
        p.sign(r.x0, r.y1 - 6 * s, "Killing townspeople has not made any government give in. What counts for the war is what is out of action in the works and on the railways.", 12.5f, kFaint);
    }
    button(p, {e - 100 * s, y0 + h - 44 * s, e, y0 + h - 18 * s}, "Close", 0, false, [this] { airPage_ = false, sound::play(sound::Cue::Slide); }, kInk, "air:away");
}

// ---- On the map -------------------------------------------------------------------------------------------------------
// Our fields with what stands on them, and where it flies today. The enemy's fields only as places: what stands there nobody knows.
void Ui::drawAir(Paint& p, app::Game& g) {
    airfields_.clear();
    if (!skies_ || !g.war) return;
    airNow(g);
    const Campaign& c = *g.war;
    const int open = openAir(g);
    const float s = p.s;
    const double dist = p.v.camera.dist;
    if (dist > 7e6) return;
    // Whose sky it is: the flat of the pencil over each stretch of 128 km, blue for ours, red for theirs, both across each other where it is fought for.
    if (c.war(g.nation) && dist < 5e6) for (auto& [m, whose] : airBill_.sky) {
        const double h = 64e3;
        const Pixel a = p.at({m.x - h, m.y + h}), b = p.at({m.x + h, m.y - h});
        if (!a.ok || !b.ok || b.x < 0 || b.y < 0 || a.x > p.v.w || a.y > p.v.h) continue;
        const float step = 8 * s, x0 = std::min(a.x, b.x), x1 = std::max(a.x, b.x), y0 = std::min(a.y, b.y), y1 = std::max(a.y, b.y);
        auto shade = [&](bool rise, uint32_t ink) {
            for (float k = std::floor((rise ? x0 + y0 : x0 - y1) / step) * step; k < (rise ? x1 + y1 : x1 - y0); k += step) {
                // x + y = k, or x - y = k, cut at the box
                const float u0 = std::max(x0, rise ? k - y1 : k + y0), u1 = std::min(x1, rise ? k - y0 : k + y1);
                if (u1 > u0) p.t.line(u0, rise ? k - u0 : u0 - k, u1, rise ? k - u1 : u1 - k, 1.5f * s, alpha(ink, 0.5f));
            }
        };
        p.t.box(x0, y0, x1, y1, alpha(whose == 1 ? kBlue : whose == 2 ? kRed : rgb(0x5b4a6a), whose == 3 ? 0.10f : 0.17f));
        if (whose & 1) shade(true, kBlue);
        if (whose & 2) shade(false, kRed);
    }
    // The land each command is to cover.
    for (size_t i = 0; i < c.airHqs.size(); ++i) if (const AirHq& q = c.airHqs[i]; q.nation == g.nation) {
        const bool pencil = flights_.count(int(i)) > 0;
        if (!pencil && !q.held) continue;
        const AirOrder o = flight(g, int(i));
        if (o.cell < 0 || o.reach < 40) continue;
        const Spot at = spot(g, o.cell);
        drawWaters(p, {{{int32_t(at.x), int32_t(at.y)}}, o.reach * 1000, ""}, kBlue, int(i) == open ? 1.0f : 0.45f, pencil, int(i) == open ? "" : listed(q.name));
    }
    if (open >= 0 && tool_ == Tool::Air && seaDraws_ && seaStroke_.size() > 1) { std::vector<Pixel> way; for (auto& q : seaStroke_) way.push_back(p.at(q)); p.stroke(way, 2.2f * s, 2.2f * s, {kBlue, kHalo, 1.4f * s, 0, true}); }
    // Towns bombed in the last fortnight.
    for (size_t i = c.bombings.size(); i-- > 0 && c.hour - c.bombings[i].hour < 14 * 24;) if (const Pixel q = p.at(spot(g, c.bombings[i].cell)); q.ok && q.x > 0 && q.y > 0 && q.x < p.v.w && q.y < p.v.h) {
        const uint32_t ink = c.friends(g.nation, c.bombings[i].by) ? kBlue : kRed;
        for (int k = 0; k < 6; ++k) { const float t = float(k) * 1.0472f + 0.3f; p.t.line(q.x + std::cos(t) * 4 * s, q.y + std::sin(t) * 4 * s, q.x + std::cos(t) * 9 * s, q.y + std::sin(t) * 9 * s, 2 * s, alpha(ink, 0.9f)); }
    }
    if (open >= 0 && dist < 3e6) {
        std::vector<Pixel> drawn;
        for (auto& f : c.ground->fields) if (c.against(g.nation, c.owner[size_t(f.cell)])) {
            const Pixel q = p.at(spot(g, f.cell));
            if (!q.ok || q.x < 0 || q.y < 0 || q.x > p.v.w || q.y > p.v.h) continue;
            if (std::any_of(drawn.begin(), drawn.end(), [&](auto& k) { return std::hypot(k.x - q.x, k.y - q.y) < 22 * s; })) continue;
            drawn.push_back(q);
            p.t.disc(q.x, q.y, 5 * s, alpha(kPaper, 0.75f), alpha(kRed, 0.8f)), p.t.line(q.x, q.y - 4 * s, q.x, q.y + 4 * s, 1.4f * s, alpha(kRed, 0.8f));
        }
    }
    std::map<int, std::pair<int, int>> fields;                  // by square: aircraft of the open command, and of all
    struct Way { double x = 0, y = 0; int planes = 0; bool bombs = false; };
    std::map<int, Way> ways;                                    // by zone
    for (auto& w : c.wings) if (w.nation == g.nation && w.planes > 0) {
        const bool mine = open >= 0 && flies(g, w, open);
        fields[w.cell].second += w.planes, fields[w.cell].first += mine ? w.planes : 0;
        if ((open >= 0 && !mine) || w.zone < 0) continue;
        const Spot at = spot(g, w.cell);
        Way& k = ways[w.zone];
        k.x += at.x * w.ready, k.y += at.y * w.ready, k.planes += w.ready, k.bombs |= w.role != Role::Fighter;
    }
    const int wide = std::max(1, c.zoneOf(kZone * c.ground->w));
    int most = 1, least = 1;                                    // the greatest dozen, or half a dozen of one command: more is no picture
    std::vector<int> sizes;
    for (auto& [z, k] : ways) sizes.push_back(k.planes);
    std::sort(sizes.rbegin(), sizes.rend());
    if (!sizes.empty()) most = std::max(1, sizes[0]), least = sizes[std::min<size_t>(sizes.size() - 1, open >= 0 ? 5 : 11)];
    if (!flights_.count(open)) for (auto& [z, k] : ways) {
        if (k.planes < std::max(least, 1)) continue;
        const Spot to = spot(g, std::min(c.ground->h - 1, z / wide * kZone + kZone / 2) * c.ground->w + std::min(c.ground->w - 1, z % wide * kZone + kZone / 2)), from{k.x / k.planes, k.y / k.planes};
        if (std::hypot(to.x - from.x, to.y - from.y) < 20e3) continue;
        const float w = (1 + 2.4f * std::sqrt(float(k.planes) / float(most))) * s;
        p.arrow(p.path({from, midway(from, to, z), to}), w * 0.6f, w, 9 * s + w, {alpha(kBlue, open >= 0 ? 0.85f : 0.5f), kHalo, 1.2f * s, k.bombs ? 0 : 7 * s, true});
    }
    struct Mark { float x, y; int mine, all, cell, big; };
    std::vector<Mark> marks;
    for (auto& [cell, n] : fields) {
        const Pixel q = p.at(spot(g, cell));
        if (!q.ok || q.x < 0 || q.y < 0 || q.x > p.v.w || q.y > p.v.h) continue;
        Mark* near = nullptr;
        for (auto& m : marks) if (std::hypot(m.x - q.x, m.y - q.y) < 26 * s) near = &m;
        if (!near) { marks.push_back({q.x, q.y, n.first, n.second, cell, n.second}); continue; }
        near->mine += n.first, near->all += n.second;
        if (n.second > near->big) near->big = n.second, near->cell = cell;
    }
    for (auto& m : marks) {
        const bool strong = open < 0 || m.mine > 0;
        aircraft(p, m.x, m.y, (strong ? 15 : 11) * s, alpha(kBlue, strong ? 1 : 0.4f), alpha(kHalo, strong ? 1 : 0.25f));
        if (strong) p.sign(m.x + 10 * s, m.y + 5 * s, say("%d", open < 0 ? m.all : m.mine), 12, kBlue, Left, kHalo);
        airfields_.push_back({m.x, m.y, m.cell});
    }
    // What the pencil says.
    if (open >= 0) if (const AirOrder o = flight(g, open); flights_.count(open) || c.airHqs[size_t(open)].held) {
        Spot at{};
        double r = 16e3;
        if (o.cell >= 0 && o.reach < 40) at = spot(g, o.cell);
        else if (o.hq >= 0) { const Base b = base(g, o.hq); at = b.at, r = std::max(16e3, b.wide * 0.7); }
        if (at.x != 0) {
            r = std::max(r, 30 * s * p.metresPerPixel());
            p.stroke(p.ring(at, r, r), 2.4f * s, 2.4f * s, {kBlue, kHalo, 1.6f * s, flights_.count(open) ? 0 : 9 * s, true});
        }
    }
}
void Ui::airTag(const app::Game& g, std::string& a, std::string& b) const {
    const int h = openAir(g);
    if (h >= 0 && tool_ == Tool::Air) { if (AirOrder o; aim(g, h, mx_, my_, airWhat_, o)) a = sentence(g, o); return; }
    for (auto& m : airfields_) if (std::hypot(m.x - mx_, m.y - my_) < 12 * lookScale_) {
        const Wing* first = nullptr;
        int groups = 0;
        for (auto& w : g.war->wings) if (w.nation == g.nation && w.cell == m.cell && w.planes > 0) { ++groups; if (!first || w.planes > first->planes) first = &w; }
        if (first) a = first->name, b = say("%d of %d %s, %s", int(first->ready), int(first->planes), first->plane.c_str(), g.war->place(m.cell).c_str()) + (groups > 1 ? say(", and %d more", groups - 1) : "");
        return;
    }
}
}  // namespace ui
