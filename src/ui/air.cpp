// The air force on the same table: which commands there are, what each has fit to fly, what it is told to do from the next
// morning on, and what its aircraft do today. An order is made as for a corps: choose, point, approve.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 280, kEdge = 12;
static const char* const kFlights[] = {"Rest", "Protect", "Support", "Columns", "Scout", "Railways", "Airfields", "Supply"};        // campaign::Sortie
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
            : o.what == Sortie::Support || o.what == Sortie::Interdiction || o.what == Sortie::Rails || o.what == Sortie::Airfields;
        if (!fit) continue;
        r.fit += w.ready;
        for (int k : at) if (c.ground->metres(w.cell, k) < (w.reach + 16) * 1000.0) { r.near += w.ready; break; }
    }
    return r;
}
std::string Ui::sentence(const app::Game& g, const AirOrder& o) const {
    const Campaign& c = *g.war;
    const std::string who = o.hq >= 0 ? theHq(bare(c.hqs[size_t(o.hq)].name)) : "", where = o.cell >= 0 ? point(c.place(o.cell)) : "";
    const bool army = o.hq >= 0;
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
    const bool placed = what == Sortie::Rails || what == Sortie::Airfields;            // these are places, never troops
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
    int cell = square(g, at);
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
    } else if (placed) if (const int k = next(what == Sortie::Airfields); k >= 0) cell = k;
    o.cell = cell;
    return true;
}
bool Ui::airPoint(app::Game& g, float x, float y, Sortie what) {
    const int h = openAir(g);
    AirOrder o;
    if (h < 0) return false;
    if (!aim(g, h, x, y, what, o)) refusal_ = "No land there", refusedAt_ = -1;
    else flights_[h] = o, sound::play(sound::Cue::Pencil);
    return true;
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
    g.report("air " + c.airHqs[size_t(h)].name + ": " + what);
    return true;
}

// ---- The papers -------------------------------------------------------------------------------------------------------
void Ui::airList(Paint& p, app::Game& g, Rect sheet) {
    const auto rows = airRows(g);
    const float s = p.s, step = 22 * s, x = sheet.x0 + 12 * s;
    float y = sheet.y0 + 38 * s;
    for (auto& w : rows) {
        if (y + step > sheet.y1) break;
        const AirHq& q = g.war->airHqs[size_t(w.hq)];
        const Rect r{sheet.x0 + 5 * s, y, sheet.x1 - 5 * s, y + step};
        if (w.hq == openAir(g)) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
        const float bx = sheet.x1 - 48 * s, cy = y + step / 2, tx = x + float(w.depth) * 13 * s;
        const std::string name = listed(q.name);
        float size = w.depth ? 13 : 13.5f;                      // the long names of 1939 in a smaller hand
        while (size > 10.5f && p.t.width(name, {size * s, 0, 0, 0.012f, Text::Sign}) > bx - 34 * s - tx) size -= 0.5f;
        p.sign(tx, y + 15.5f * s, name, size, q.held ? kBlue : kInk);
        p.type(bx - 6 * s, y + 15.5f * s, say("%d", w.ready), 12, kFaint, Right);
        p.gauge({bx, cy - 4 * s, bx + 36 * s, cy + 4 * s}, float(w.ready) / float(std::max(1, w.start)), w.ready * 2 < w.start ? kRed : alpha(kInk, 0.75f));
        hots_.push_back({r, [this, &g, h = w.hq, view = p.v.camera.dist] {
            if (airHq_ == h && g.formations.empty()) {          // again: to where its fields are
                double fx = 0, fy = 0, n = 0;
                for (auto& k : g.war->wings) if (k.planes > 0 && flies(g, k, h)) { const Spot f = spot(g, k.cell); fx += f.x * k.planes, fy += f.y * k.planes, n += k.planes; }
                if (n > 0) g.lookAt(fx / n, fy / n, view > 1.6e6 ? 1.1e6 : 0);
            }
            airHq_ = h, g.formations.clear(), g.squadron = -1, offers_.clear(), tool_ = Tool::None;
            sound::play(sound::Cue::Paper);
        }, {}, "air:" + q.name});
        y += step;
    }
}

void Ui::airSheet(Paint& p, app::Game& g) {
    const int h = openAir(g);
    if (h < 0) return;
    const Campaign& c = *g.war;
    const AirHq& q = c.airHqs[size_t(h)];
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s;
    static const char* const kinds[] = {"Fighters", "Bombers", "Dive bombers", "Reconnaissance", "Transport"};        // campaign::Role
    int ready[5] = {}, planes[5] = {}, start[5] = {}, have = 0, idle = 0;
    struct Task { int zone; Sortie what; int planes; };
    std::vector<Task> tasks;
    AirToll toll;                                               // since the war began, today with it
    for (auto& k : c.wings) if (flies(g, k, h)) {
        for (auto n : {&AirToll::flown, &AirToll::lost, &AirToll::hurt, &AirToll::shot, &AirToll::cuts, &AirToll::tons}) toll.*n += k.today.*n + k.total.*n;
        const int r = int(k.role);
        ready[r] += k.ready, planes[r] += k.planes, start[r] += k.start, have += k.planes;
        if (k.zone < 0 || k.sortie == Sortie::Rest) { idle += k.ready; continue; }
        auto it = std::find_if(tasks.begin(), tasks.end(), [&](auto& t) { return t.zone == k.zone && t.what == k.sortie; });
        if (it == tasks.end()) tasks.push_back({k.zone, k.sortie, k.ready}); else it->planes += k.ready;
    }
    std::stable_sort(tasks.begin(), tasks.end(), [](auto& a, auto& b) { return a.planes > b.planes; });
    std::vector<std::string> came;                              // what came of it all
    if (toll.flown) {
        came.push_back(thousands(toll.flown) + say(" sorties, %s aircraft lost", thousands(toll.lost).c_str()));
        std::string t;
        auto also = [&](int n, const std::string& what) { if (n) t += (t.empty() ? "" : ", ") + thousands(n) + what; };
        also(toll.shot, " destroyed on the ground"), also(toll.cuts, toll.cuts == 1 ? " junction cut" : " junctions cut"), also(toll.tons, " tonnes flown in");
        if (!t.empty()) came.push_back(t);
    }
    int kindsHere = 0;
    for (int n : start) kindsHere += n > 0;
    const float space = (p.v.h - army_.y1) / s - 24 - 62 - float(kindsHere) * 17 - 30 - 44 - (came.empty() ? 0 : 8 + float(came.size()) * 16);
    const size_t show = std::min<size_t>(tasks.size(), size_t(std::clamp(space / 34, 1.0f, 5.0f)));
    const float high = (62 + float(kindsHere) * 17 + 12 + 20 + (show ? float(show) * 34 : 18) + (tasks.size() > show ? 16 : 0) + 42 + (came.empty() ? 0 : 8 + float(came.size()) * 16)) * s;
    const float x0 = kEdge * s, y0 = p.v.h - kEdge * s - high;
    unit_ = {x0, y0, x0 + w, y0 + high};
    const Laid laid = lay(p, 3);
    p.sheet(unit_, 3);
    hots_.push_back({unit_, {}, {}});
    const float x = x0 + 12 * s, r = x0 + w - 12 * s;
    aircraft(p, x + 9 * s, y0 + 27 * s, 19 * s, kInk);
    std::string title = bare(q.name);
    while (title.size() > 4 && p.t.width(title, {16 * s, 0, 0, 0, Text::Typewriter}) > r - x - 44 * s) chop(title);
    p.type(x + 27 * s, y0 + 25 * s, title, 16), p.sign(x + 27 * s, y0 + 41 * s, q.commander.empty() ? c.nations[q.nation].name : q.commander, 12.5f, kFaint);
    if (q.held) p.t.frame(r - 11 * s, y0 + 14 * s, r, y0 + 25 * s, 1.5f * s, kBlue), p.t.box(r - 8 * s, y0 + 17 * s, r - 3 * s, y0 + 22 * s, kBlue);
    p.t.box(x, y0 + 49 * s, r, y0 + 49 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 66 * s;
    for (int k : {0, 2, 1, 3, 4}) if (start[k] > 0) {
        p.sign(x, y, kinds[k], 13);
        p.type(x + 172 * s, y, say("%d of %d", ready[k], planes[k]), 12, kInk, Right);
        p.gauge({x + 184 * s, y - 8 * s, r, y}, float(ready[k]) / float(start[k]), ready[k] * 2 < start[k] ? kRed : alpha(kInk, 0.75f));
        y += 17 * s;
    }
    if (!came.empty()) for (y += 5 * s; auto& t : came) p.sign(x, y, t, 12.5f), y += 16 * s;
    if (!came.empty()) y += 3 * s;
    y += 8 * s;
    p.sign(x, y, c.war(g.nation) ? "Today" : "On its airfields", 12, kFaint);
    if (idle && show) p.sign(r, y, say("%d not flying", idle), 12, kFaint, Right);
    y += 17 * s;
    // The places a group was sent to are squares of 32 km; their middle has a name.
    const int wide = c.zoneOf(kZone * c.ground->w), side = c.side(g.nation);
    const auto& zones = c.zones();
    if (!show) p.sign(x, y, c.war(g.nation) ? c.warAge() < 6 ? "Nothing has flown yet." : "None of it is flying." : "We are at peace.", 13), y += 18 * s;
    for (size_t i = 0; i < show; ++i) {
        const Task& t = tasks[i];
        const int zx = t.zone % std::max(1, wide), zy = t.zone / std::max(1, wide), cell = std::min(c.ground->h - 1, zy * kZone + kZone / 2) * c.ground->w + std::min(c.ground->w - 1, zx * kZone + kZone / 2);
        const Rect row{x0 + 5 * s, y - 14 * s, r + 7 * s, y + 19 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        std::string what = std::string(kFlights[int(t.what)]) + ", " + c.place(cell);
        while (what.size() > 4 && p.t.width(what, {13 * s, 0, 0, 0, Text::Typewriter}) > r - x - 34 * s) chop(what);
        p.type(x, y, what, 13, kBlue), p.type(r, y, say("%d", t.planes), 13, kInk, Right);
        std::string gain;                                       // what the troops there have of it
        bool bad = false;
        if (side >= 0 && size_t(t.zone) < zones.size()) {
            const Zone& z = zones[size_t(t.zone)];
            if (t.what == Sortie::Support) gain = say("adds %d %% to attacks there", int(z.support[side]));
            else if (t.what == Sortie::Interdiction) gain = say("slows the enemy there by %d %%", int(z.harm[side]));
            else if (t.what == Sortie::Superiority) gain = z.control == side ? "the sky there is ours" : z.control < 0 ? "the sky there is contested" : "the sky there is the enemy's", bad = z.control >= 0 && z.control != side;
            else if (t.what == Sortie::Rails) {
                bool cut = false;
                for (auto& k : c.ground->cities) cut |= c.zoneOf(k.cell) == t.zone && c.ground->rail[size_t(k.cell)] && c.against(g.nation, c.owner[size_t(k.cell)]) && c.track[size_t(k.cell)] < 100;
                gain = cut ? "no trains get through" : "trains still get through";
            } else if (t.what == Sortie::Airfields) gain = "hitting aircraft on the ground";
            else if (t.what == Sortie::Scout) gain = "watching the roads";
            else if (t.what == Sortie::Supply) gain = "for troops out of supply";
        }
        p.sign(x, y + 15 * s, gain, 12, bad ? kRed : kFaint);
        hots_.push_back({row, [&g, at = spot(g, cell), d = p.v.camera.dist] { g.lookAt(at.x, at.y, d > 700e3 ? 500e3 : 0); }, {}, say("sortie:%zu", i + 1)});
        y += 34 * s;
    }
    if (tasks.size() > show) p.sign(x, y, say("and %zu more places", tasks.size() - show), 12, kFaint);
    button(p, {r - 80 * s, y0 + high - 34 * s, r, y0 + high - 11 * s}, "Release", 'l', false, q.held ? std::function<void()>([this, &g] { letGo(g); }) : std::function<void()>{}, kBlue);
}

void Ui::flightSheet(Paint& p, app::Game& g) {
    const int h = openAir(g);
    if (h < 0) return;
    const Campaign& c = *g.war;
    const AirHq& q = c.airHqs[size_t(h)];
    const bool changed = flights_.count(h) > 0;
    const AirOrder o = flight(g, h);
    const float s = p.s, line = std::max(1.0f, s), w = kWide * s, inner = w - 24 * s;
    int above = q.parent;                                       // whose order it follows if it has none of its own
    while (above >= 0 && !c.airHqs[size_t(above)].held) above = c.airHqs[size_t(above)].parent;
    const bool aims = tool_ == Tool::Air;
    std::string say_ = aims ? std::string("Choose a place, or troops of ours.") : changed || q.held ? sentence(g, o) : above >= 0 ? sentence(g, c.airHqs[size_t(above)].order) : "Its own staff decides every morning.";
    std::string note;
    bool bad = false;
    if (changed || q.held) {
        const AirReach k = airReach(g, h, o);
        if (o.what == Sortie::Rest) note = "All its aircraft stay on the ground.";
        else if (!k.fit) note = "It has no aircraft for this.", bad = true;
        else if (!k.near) note = say("None of its %d aircraft can reach it.", k.fit), bad = true;
        else note = say("%d of %d aircraft can reach it.", k.near, k.fit);
        note += changed ? " From 5:00 in the morning." : " By your order.";
    } else if (above >= 0) note = "As ordered for " + theHq(bare(c.airHqs[size_t(above)].name)) + ".";
    const auto words = p.wrap(say_, 13.5f, inner), notes = note.empty() ? std::vector<std::string>{} : p.wrap(note, 12.5f, inner);
    const float high = (46 + 2 * 24 + 15 + float(words.size()) * 16 + float(notes.size()) * 15 + 48) * s;
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    slip_ = {x1 - w, y1 - high, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.type(x, slip_.y0 + 26 * s, "Orders", 16);
    std::string who = bare(q.name);
    while (who.size() > 4 && p.t.width(who, {13 * s, 0, 0, 0.012f, Text::Sign}) > inner - 80 * s) chop(who);
    p.sign(r, slip_.y0 + 26 * s, who, 13, kFaint, Right);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + line, alpha(kInk, 0.6f));
    float y = slip_.y0 + 42 * s;
    static const Sortie tabs[] = {Sortie::Support, Sortie::Interdiction, Sortie::Rails, Sortie::Airfields, Sortie::Superiority, Sortie::Scout, Sortie::Supply, Sortie::Rest};
    const float gap = 3 * s, tw = (inner - 3 * gap) / 4;
    for (int i = 0; i < 8; ++i) {
        const Sortie k = tabs[i];
        const float bx = x + float(i % 4) * (tw + gap), by = y + float(i / 4) * 24 * s;
        const bool on = aims ? airWhat_ == k : (changed || q.held) && o.what == k;
        button(p, {bx, by, bx + tw, by + 21 * s}, kFlights[int(k)], 0, on, [this, h, k, o, has = changed || c.airHqs[size_t(h)].held] {
            const bool placed = k == Sortie::Rails || k == Sortie::Airfields;
            if (k == Sortie::Rest) { flights_[h] = {}, tool_ = Tool::None; return; }
            if (has && (o.cell >= 0 || (o.hq >= 0 && !placed))) { flights_[h] = {k, o.hq, o.cell}, tool_ = Tool::None; return; }     // the same place, another task
            airWhat_ = k, tool_ = Tool::Air;
        }, kBlue, std::string("fly:") + kFlights[int(k)]);
    }
    y += 2 * 24 * s + 13 * s;
    for (auto& t : words) p.type(x, y, t, 13.5f, changed || q.held || aims ? kBlue : kInk), y += 16 * s;
    y += 1 * s;
    for (auto& t : notes) p.sign(x, y, t, 12.5f, bad ? kRed : kFaint), y += 15 * s;
    y = slip_.y1 - 40 * s;
    const Rect ok{x, y, x + 150 * s, y + 28 * s};
    if (changed) {
        p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f));
        p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, line, alpha(kRed, 0.7f));
        p.type((ok.x0 + ok.x1) / 2, ok.y0 + 19 * s, "Approve", 16, kRed, Centre);
        hots_.push_back({ok, [this, &g] { signAir(g); }, {}, "button:Approve"});
        button(p, {r - 52 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this, h] { flights_.erase(h), tool_ = Tool::None; });
    } else p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, line, alpha(kFaint, 0.3f)), p.type((ok.x0 + ok.x1) / 2, ok.y0 + 19 * s, "Approve", 16, alpha(kFaint, 0.35f), Centre);
}

// ---- On the map -------------------------------------------------------------------------------------------------------
// Our fields with what stands on them, and where it flies today. The enemy's fields only as places: what stands there nobody knows.
void Ui::drawAir(Paint& p, app::Game& g) {
    airfields_.clear();
    if (!skies_ || !g.war) return;
    const Campaign& c = *g.war;
    const int open = openAir(g);
    const float s = p.s;
    const double dist = p.v.camera.dist;
    if (dist > 7e6) return;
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
        if (strong) p.type(m.x + 10 * s, m.y + 5 * s, say("%d", open < 0 ? m.all : m.mine), 12, kBlue, Left, kHalo);
        airfields_.push_back({m.x, m.y, m.cell});
    }
    // What the pencil says.
    if (open >= 0) if (const AirOrder o = flight(g, open); flights_.count(open) || c.airHqs[size_t(open)].held) {
        Spot at{};
        double r = 16e3;
        if (o.cell >= 0) at = spot(g, o.cell);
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
