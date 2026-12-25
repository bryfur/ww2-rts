#include "sea.hpp"
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include <bit>
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>

namespace app {
using namespace navy;
namespace {
std::string many(int n, Kind k) {
    const std::string w = navy::words(k);
    return n == 1 ? w : std::to_string(n) + " " + (w == "auxiliary" ? "auxiliaries" : w + "s");
}
std::string clock(int hour, int minute) { char b[48]; const calendar::Date d = calendar::dateOf(hour / 24); std::snprintf(b, sizeof b, "%d %s, %02d:%02d", d.day, calendar::monthName(d.month), hour % 24, minute); return b; }
std::string big(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
Point where(const Navy& n, int k) { const Pose p = n.lead(k, 0); return {int32_t(p.x), int32_t(p.y)}; }
// "Off Dunkirk", as the diary has it, and not "off Dunkerque" beside it.
std::string placed(const Navy& n, Point at) {
    const std::string t = n.place(at);
    for (const char* w : {" of ", "at ", "off "}) if (const size_t i = t.find(w), k = i + std::strlen(w); i != t.npos) return t.substr(0, k) + campaign::english(t.substr(k));
    return t;
}
}  // namespace

// Where a harbour beyond the chart really lies, on the table of the maps: the click on the globe that means it.
static Point placeOf(const Navy& n, const Port& p) {
    if (!p.station || p.point < 0) return p.at;
    double x, y;
    map::ball::toChart(0, n.book->net.points[size_t(p.point)].at, x, y);
    return {int32_t(x), int32_t(y)};
}
static double farFrom(const Navy& n, const Port& p, Point at) { return p.point < 0 ? apart(p.at, at) : map::ball::metres(n.book->net.points[size_t(p.point)].at, map::ball::fromChart(at.x, at.y)); }

SeaPaper seaPaper(const Game& g, int k) {
    SeaPaper p;
    if (!g.war || !g.war->sea || k < 0 || size_t(k) >= g.war->sea.squadrons.size()) return p;
    const Navy& n = g.war->sea;
    const Squadron& q = n.squadrons[size_t(k)];
    const std::string nation = n.book->nations[q.nation];
    p.ours = q.nation == g.nation, p.friendly = g.war->friends(g.nation, q.nation), p.held = q.held;
    if (!p.friendly && !g.everything) {                         // as reported
        const auto& known = n.known[g.nation];
        if (size_t(k) >= known.size() || known[size_t(k)].hour < 0) return p;
        const Sight& f = known[size_t(k)];
        p.title = f.flags & Sight::Named ? q.name : big(many(f.ships, Kind(f.kind)));
        p.sub = nation + (f.flags & Sight::Named ? ": " + many(f.ships, Kind(f.kind)) : "");
        p.seen = n.hour - f.hour;
        p.doing = std::string(f.flags & Sight::Port ? "In harbour " : "Seen ") + placed(n, f.at) + ".";
        p.last = "Reported " + clock(f.hour, 30) + (f.flags & Sight::Peace ? ", from peacetime records." : ".");
        return p;
    }
    p.title = q.name;
    std::map<Kind, int> kinds;
    for (int i : q.ships) ++kinds[n.ships[size_t(i)].kind];
    for (auto& [kind, m] : kinds) p.sub += (p.sub.empty() ? "" : ", ") + many(m, kind);
    p.sub = nation + ": " + p.sub;
    const Task& t = q.task;
    auto name = [&](int port) { return port >= 0 ? campaign::english(n.book->ports[size_t(port)].name) : std::string("port"); };
    const std::string here = q.station >= 0 ? "at " + name(q.station) : placed(n, where(n, k));
    switch (t.order) {
    case Order::Stay: p.doing = q.port >= 0 ? "In harbour at " + name(q.port) + (q.rest > n.hour ? ", refuelling and under repair until " + clock(q.rest, 0) : "") : q.station >= 0 ? "On station " + here : "On the way home to " + name(q.home) + ", " + here; break;
    case Order::Train: p.doing = "Exercising " + placed(n, t.at); break;
    case Order::Patrol: p.doing = "On patrol " + placed(n, t.at) + ", now " + here; break;
    case Order::Hunt: p.doing = "Hunting submarines " + placed(n, t.at) + ", now " + here; break;
    case Order::Block: p.doing = "Watching the coast " + placed(n, t.at) + ", now " + here; break;
    case Order::Support: p.doing = "Shelling the shore " + placed(n, t.at) + (q.port >= 0 ? " from its berth at " + name(q.port) : ""); break;
    case Order::Strike: p.doing = "Attacking the ships at " + name(t.port); break;
    case Order::Lay: p.doing = "On its way to lay mines " + placed(n, t.at); break;
    case Order::Sweep: p.doing = "Sweeping mines " + placed(n, t.at); break;
    case Order::Escort: p.doing = t.squadron >= 0 ? "Escorting " + n.squadrons[size_t(t.squadron)].name : !n.convoyed(q).empty() ? (q.sea() ? "Escorting " : "Due to escort ") + n.convoyed(q) + (q.sea() ? ", now " + here : "") : "On escort"; break;
    case Order::Move: case Order::Escape: p.doing = "On the way to " + name(t.port) + ", " + here; break;
    case Order::Raid: p.doing = q.station >= 0 ? "Raiding trade in the Atlantic" : "Lying in wait for ships " + placed(n, t.at); break;
    default: break;
    }
    if (Navy::Abroad a; n.abroad(k, a, 0) && (a.by || a.force)) {      // over the oceans: where it is, and when it is there
        const std::string to = campaign::english(n.book->net.points[size_t(a.to)].name), now = campaign::english(n.placeAbroad(a.at));
        p.doing = a.by ? (a.force ? std::string(navy::words(a.force->what)) + ": bound for " : "Bound for ") + to + ", now " + now + "; " + std::to_string(a.left) + " miles to go, there on " + clock(a.arrives, 0) : std::string(navy::words(a.force->what)) + ", off " + to + ", until " + clock(a.arrives, 0);
    }
    p.doing += ".";
    p.why = big(navy::words(Why(q.why)));
    if (!p.why.empty()) p.why += ".";
    if (q.nextIn >= 0 && !(q.next == q.task)) p.next = big(navy::words(q.next.order)) + (q.next.port >= 0 ? ", " + name(q.next.port) : q.next.at.x ? " " + placed(n, q.next.at) : "") + ": the order arrives in " + std::to_string(q.nextIn + 1) + (q.nextIn ? " hours." : " hour.");
    for (int i : q.ships) {
        const Ship& s = n.ships[size_t(i)];
        const Class& c = n.book->classes[size_t(s.type)];
        SeaPaper::Line l;
        l.name = s.name, l.kind = navy::words(s.kind), l.hull = float(s.hull) / 1000, l.guns = float(s.guns) / 1000, l.engine = float(s.engine) / 1000, l.fuel = float(s.miles) / float(std::max(1, c.range)), l.shells = float(c.guns.number ? s.shells : 1000) / 1000;
        l.state = s.burns > g.minutes() ? "on fire" : s.flood > 250 ? "taking water" : s.hull < 500 ? "badly damaged" : s.hull < 850 ? "damaged" : s.engine < 700 ? "engine trouble" : l.fuel < 0.25f ? "short of fuel" : "ready";
        if (s.kind == Kind::Submarine || c.tubes) l.state += ", " + std::to_string(s.torpedoes) + " torpedoes";
        if (s.mines) l.state += ", " + std::to_string(s.mines) + " mines";
        p.ships.push_back(std::move(l));
    }
    const auto& events = g.war->events;
    for (size_t e = events.size(); e-- > 0 && events.size() - e < 4000;) if (const auto& w = events[e]; w.what == campaign::Event::Sea && w.squadron == k && g.war->hears(g.nation, w)) { p.last = clock(w.hour, w.minute) + ": " + w.text + "."; break; }
    return p;
}

std::vector<SeaOrder> seaOrders(const Game& g, int k, double x, double y) {
    std::vector<SeaOrder> out;
    if (!g.war || !g.war->sea || k < 0 || size_t(k) >= g.war->sea.squadrons.size()) return out;
    const campaign::Campaign& c = *g.war;
    const Navy& n = c.sea;
    const Squadron& q = n.squadrons[size_t(k)];
    if (q.nation != g.nation) return out;
    const Point at{int32_t(x), int32_t(y)};
    auto offer = [&](Order o, const std::string& text, int port, int reach, Point where_, int whom = -1) {
        SeaOrder s;
        s.task.squadron = whom;
        s.task.order = o, s.task.port = port, s.task.reach = reach, s.task.at = where_, s.text = text;
        const auto r = c.considerSea(k, s.task);
        s.ok = r.ok, s.no = r.no, s.arrives = r.arrives, s.hours = r.hours;
        for (Point p : r.way) s.way.push_back({double(p.x), double(p.y)});
        out.push_back(std::move(s));
    };
    // A harbour under the pointer: ours to lie in, theirs to attack; and whoever stands on the shore.
    int port = -1;
    double far = 9000;
    for (size_t i = 0; i < n.book->ports.size(); ++i) if (!n.book->ports[i].station) if (const double d = apart(n.book->ports[i].at, at); d < far) far = d, port = int(i);
    int range = 0, mines = 0, asw = 0;
    bool sweeper = false;
    for (int i : q.ships) { const Ship& s = n.ships[size_t(i)]; const Class& t = n.book->classes[size_t(s.type)]; range = std::max({range, t.guns.calibre >= 75 ? t.guns.range : 0, t.second.calibre >= 75 ? t.second.range : 0}), mines += s.mines + (q.port >= 0 ? t.mines : 0), asw += t.asw, sweeper |= s.kind == Kind::Minesweeper; }
    const int cell = c.ground->cellAt(x, y);
    const uint8_t holds = cell >= 0 ? c.owner[size_t(cell)] : uint8_t(0);
    const bool sea = n.book->water.open(at), hostile = holds && c.against(g.nation, holds);
    if (port >= 0) {
        const std::string name = campaign::english(n.book->ports[size_t(port)].name);
        if (!hostile) offer(Order::Move, "Go to " + name + " and stay there", port, 0, at);
        else if (q.kind != Kind::Submarine && range > 0) {
            offer(Order::Strike, "Attack the ships at " + name, port, 0, at);
            // Before the harbour, where its lane reaches the sea.
            const auto& p = n.book->ports[size_t(port)];
            if (!p.lane.empty()) offer(Order::Block, "Watch the harbour of " + name, -1, 20000, p.lane.front());
        }
    }
    if (hostile && range >= 7000 && q.kind != Kind::Submarine) offer(Order::Support, "Shell the shore " + placed(n, at), -1, 0, at);
    // Harbours beyond the chart: the nearest to where he points on the globe.
    if (q.station >= 0 ? out.empty() : !sea || out.empty()) {
        int best = -1;
        double least = 400000;
        for (size_t i = 0; i < n.book->ports.size(); ++i) if (const auto& p = n.book->ports[i]; p.station && int(i) != q.station && (p.name == "Atlantic Ocean" || (p.power && (p.power == g.nation || c.friends(g.nation, p.power))))) if (const double d = farFrom(n, p, at); d < least) least = d, best = int(i);
        if (best >= 0) offer(Order::Move, n.book->ports[size_t(best)].name == "Atlantic Ocean" ? "Go out into the Atlantic to hunt raiders" : "Go to the station of " + campaign::english(n.book->ports[size_t(best)].name), best, 0, at);
    }
    if (std::string name; q.station < 0 && q.kind != Kind::Submarine) if (const int32_t whom = n.convoyNear(at, 15000, c.nations[g.nation].friends | Nations{g.nation}, &name)) offer(Order::Escort, "Escort " + name, -1, 0, at, whom);
    if (q.station < 0 && (sea || out.empty())) {
        const std::string there = placed(n, at);
        const int wide = q.kind == Kind::Submarine ? 25000 : q.kind <= Kind::Cruiser ? 40000 : 15000;
        offer(q.kind == Kind::Submarine ? Order::Raid : Order::Patrol, (q.kind == Kind::Submarine ? "Lie in wait " : "Patrol ") + there, -1, wide, at);
        if (q.kind == Kind::Submarine) offer(Order::Patrol, "Watch for warships " + there, -1, wide, at);
        if (asw > 1 && q.kind != Kind::Submarine) offer(Order::Hunt, "Hunt submarines " + there, -1, 15000, at);
        if (mines > 0) offer(Order::Lay, "Lay mines " + there, -1, 0, at);
        if (sweeper) offer(Order::Sweep, "Sweep mines " + there, -1, 8000, at);
    }
    if (q.sea()) offer(Order::Stay, "Return to " + (q.home >= 0 ? campaign::english(n.book->ports[size_t(q.home)].name) : std::string("port")), -1, 0, {});
    std::stable_sort(out.begin(), out.end(), [](const SeaOrder& a, const SeaOrder& b) { return a.ok && !b.ok; });
    return out;
}
bool giveSea(Game& g, int k, const SeaOrder& o) {
    if (!g.war) return false;
    const auto r = g.war->orderSea(k, o.task);
    g.report("squadron " + g.war->sea.squadrons[size_t(k)].name + ": " + (r.ok ? o.text : "no: " + r.no));
    return r.ok;
}
void releaseSea(Game& g, int k) { if (g.war) g.war->releaseSea(k), g.report("squadron " + g.war->sea.squadrons[size_t(k)].name + ": released"); }

std::vector<SeaRow> seaRows(const Game& g) {
    std::vector<SeaRow> out;
    if (!g.war || !g.war->sea) return out;
    const Navy& n = g.war->sea;
    const std::string overseas = "Overseas";
    std::map<std::string, std::pair<double, std::vector<int>>> stations;
    for (int k = 0; k < int(n.squadrons.size()); ++k) if (const Squadron& q = n.squadrons[size_t(k)]; q.nation == g.nation && !q.ships.empty()) {
        auto& s = stations[q.station >= 0 ? overseas : q.home >= 0 ? campaign::english(n.book->ports[size_t(q.home)].name) : "At sea"];
        s.first += n.strength(q), s.second.push_back(k);
    }
    // The strongest harbour first: there is the fleet. What is beyond the map comes last.
    std::vector<std::pair<std::string, std::vector<int>>> order;
    for (auto& [name, s] : stations) order.push_back({name, s.second});
    std::stable_sort(order.begin(), order.end(), [&](auto& a, auto& b) { return (a.first == overseas) != (b.first == overseas) ? b.first == overseas : stations[a.first].first > stations[b.first].first; });
    auto fights = [&](int k) { return std::any_of(n.clashes.begin(), n.clashes.end(), [&](const Clash& c) { return std::find(c.squadrons.begin(), c.squadrons.end(), k) != c.squadrons.end(); }) || std::any_of(n.falls.begin(), n.falls.end(), [&](const Fall& f) { return f.squadron == k; }); };
    for (auto& [name, list] : order) {
        SeaRow head;
        head.name = name;
        std::stable_sort(list.begin(), list.end(), [&](int a, int b) { return n.strength(n.squadrons[size_t(a)]) > n.strength(n.squadrons[size_t(b)]); });
        std::vector<SeaRow> rows;
        for (int k : list) {
            const Squadron& q = n.squadrons[size_t(k)];
            SeaRow r;
            r.depth = 1, r.name = q.name, r.ready = n.fit(q), r.all = int(q.ships.size()), r.held = q.held, r.key = k;
            r.where = q.station >= 0 ? campaign::english(n.book->ports[size_t(q.station)].name) : q.port < 0 ? placed(n, where(n, k)) : q.port != q.home ? campaign::english(n.book->ports[size_t(q.port)].name) : "";
            r.doing = fights(k) ? SeaDoing::Fighting : q.sea() ? SeaDoing::AtSea : SeaDoing::Harbour;
            head.ready += r.ready, head.all += r.all, head.doing = std::max(head.doing, r.doing), rows.push_back(std::move(r));
        }
        out.push_back(std::move(head)), out.insert(out.end(), rows.begin(), rows.end());
    }
    return out;
}

std::vector<SeaConvoy> seaConvoys(const Game& g) {
    std::vector<SeaConvoy> out;
    if (!g.war || !g.war->sea) return out;
    for (auto& v : g.war->sea.convoys()) if (std::any_of(std::begin(v.nations), std::end(v.nations), [&](uint8_t n) { return n && (n == g.nation || g.war->friends(g.nation, n)); })) out.push_back({v.name, v.at.x, v.at.y, v.at.heading, v.ships, v.escorts, v.code});
    return out;
}

std::vector<SeaChoice> seaChoices(const Game& g, int k) {
    std::vector<SeaChoice> out;
    if (!g.war || k < 0 || size_t(k) >= g.war->sea.squadrons.size()) return out;
    const auto& c = *g.war;
    const Navy& n = c.sea;
    const Squadron& q = n.squadrons[size_t(k)];
    if (q.nation != g.nation || q.ships.empty()) return out;
    const Point here = where(n, k);
    std::vector<std::pair<double, SeaChoice>> far;
    auto place = [&](const std::string& text, Point p) { far.push_back({apart(p, here), {text, double(p.x), double(p.y), false}}); };
    const bool boat = q.kind == Kind::Submarine;
    if (q.station < 0) {
        int mines = 0, asw = 0, guns = 0;
        bool sweeper = false;
        for (int i : q.ships) { const Ship& s = n.ships[size_t(i)]; const Class& t = n.book->classes[size_t(s.type)]; mines += s.mines + (q.port >= 0 ? t.mines : 0), asw += t.asw, sweeper |= s.kind == Kind::Minesweeper, guns = std::max(guns, t.guns.range); }
        out.push_back({boat ? "Lie in wait on open water" : "Patrol on open water", 0, 0, true});
        if (asw > 1 && !boat) out.push_back({"Hunt submarines on open water", 0, 0, true});
        if (mines) out.push_back({"Lay mines on open water", 0, 0, true});
        if (sweeper) out.push_back({"Sweep mines on open water", 0, 0, true});
        const double reach = n.miles(q) * 0.45 * 1852;
        for (auto& p : n.book->ports) if (!p.station && p.size >= 3 && apart(p.at, here) < reach) {
            const int cell = c.ground->cellAt(p.at.x, p.at.y);
            const uint8_t holds = cell >= 0 && c.owner[size_t(cell)] ? c.owner[size_t(cell)] : p.power;
            if (c.against(g.nation, holds) && !boat && guns > 0) place("Watch or attack " + p.name, p.at);
        }
        if (!boat) for (auto& v : seaConvoys(g)) if (std::hypot(v.x - here.x, v.y - here.y) < reach) place("Escort the convoy " + v.name, {int32_t(v.x), int32_t(v.y)});
    }
    for (auto& p : n.book->ports) if (p.station && (p.name == "Atlantic Ocean" || (p.power && (p.power == g.nation || c.friends(g.nation, p.power))))) {
        if (q.station >= 0 && &p == &n.book->ports[size_t(q.station)]) continue;
        if (p.size >= 3) { const Point there = placeOf(n, p); far.push_back({farFrom(n, p, here), {"Go to " + campaign::english(p.name), double(there.x), double(there.y), false}}); }
    }
    if (q.station >= 0) for (auto& p : n.book->ports) if (!p.station && p.size >= 4 && p.power == g.nation) place("Return to " + p.name, p.at);
    std::stable_sort(far.begin(), far.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (auto& [d, v] : far) if (out.size() < 12) out.push_back(std::move(v));
    return out;
}

std::vector<SeaLoss> seaLosses(const Game& g) {
    std::map<std::tuple<int, bool, int>, SeaLoss> all;
    if (g.war) for (auto& l : g.war->sea.losses) if (l.kind == Kind::Merchant) {
        const Cause c = Cause(l.cause);
        const int cause = c == Cause::Torpedo ? 0 : c == Cause::Mine ? 1 : c == Cause::Bombs ? 2 : 3;
        static const char* names[] = {"torpedoes", "mines", "aircraft", "guns"};
        for (bool ours : {true, false}) if (ours ? l.nation == g.nation : l.by == g.nation) {
            const int month = calendar::monthOf(l.hour / 24);
            auto& e = all[{month, !ours, cause}];
            e.month = month, e.cause = names[cause], ++e.ships, e.tons += l.tons, e.ours = ours;
        }
    }
    std::vector<SeaLoss> out;
    for (auto& [k, v] : all) out.push_back(v);
    return out;
}

static Crossing told(const Game& g, const campaign::Campaign::Convoyage& r) {
    Crossing c;
    if (!g.war || !g.war->sea) return c;
    const auto& book = *g.war->sea.book;
    auto time = [](int h) { return h < 48 ? std::to_string(h) + " hours" : std::to_string((h + 12) / 24) + " days"; };
    c.ok = r.go + r.wait > 0, c.no = r.no, c.lands = r.last, c.go = r.go, c.wait = r.wait, c.refused = r.refused;
    if (!c.ok) return c;
    c.title = r.to < 0 ? "By sea to this shore" : "By sea to " + campaign::english(book.ports[size_t(r.to)].name);
    c.words = std::to_string(r.ships) + (r.ships > 1 ? " ships from " : " ship from ") + campaign::english(book.ports[size_t(std::max(0, r.from))].name);
    if (r.last - r.first < 12) c.words += ", ashore in " + time(r.last);
    else c.words += ", the first ashore in " + time(r.first) + ", the last in " + time(r.last);
    if (r.risk >= 10) c.words += r.risk >= 800 ? ", most of the ships would be lost" : ", " + std::to_string((r.risk + 5) / 10) + " % of the ships may be lost";
    if (r.refused) c.words += "; " + std::to_string(r.refused) + " cannot go: " + r.no;
    return c;
}
Crossing crossing(const Game& g, const std::vector<int>& units, int cell) { return g.war ? told(g, g.war->considerVoyages(units, cell)) : Crossing{}; }
Crossing giveCrossing(Game& g, const std::vector<int>& units, int cell) { return g.war ? told(g, g.war->orderVoyages(units, cell)) : Crossing{}; }
bool aboard(const Game& g, int unit, double& x, double& y) {
    if (!g.war || g.war->units[size_t(unit)].state != campaign::State::OnShip) return false;
    const Voyage* v = g.war->sea.voyage(unit);
    if (!v) return false;
    const Merchant m = g.war->sea.steamer(*v, std::min(v->ships - 1, std::countr_one(v->sunk)), g.minutes() / 60);
    return x = m.x, y = m.y, true;
}
std::string crossingNow(const Game& g, int unit) {
    const Voyage* v = g.war && g.war->sea ? g.war->sea.voyage(unit) : nullptr;
    if (g.war && !v) if (const int to = g.war->waitsFor(unit); to >= 0) return "Waiting for ships to " + g.war->place(to) + ".";
    if (!v) return "";
    const auto& ports = g.war->sea.book->ports;
    const std::string from = campaign::english(ports[size_t(v->from)].name), to = v->to < 0 ? "an open shore" : campaign::english(ports[size_t(v->to)].name);
    const int left = std::popcount(v->sunk), h = g.war->hour;
    auto time = [](int n) { n = std::max(1, n); return n < 48 ? std::to_string(n) + (n > 1 ? " hours" : " hour") : std::to_string((n + 12) / 24) + " days"; };
    std::string s;
    switch (v->leg) {
    case Voyage::Gathering: s = "On the way to " + from + ", where " + std::to_string(v->ships) + (v->ships > 1 ? " ships are" : " ship is") + " waiting for it."; break;
    case Voyage::Loading: s = "Embarking at " + from + ", sails in " + time(v->sails - h) + "."; break;
    case Voyage::Sailing: s = v->home ? "Recalled, at sea to " + to + "." : "At sea to " + to + "."; break;
    default: s = v->to < 0 ? "Going ashore, everyone on land in " + time(v->until - h) + "." : "Landing at " + to + ", everyone ashore in " + time(v->until - h) + "."; break;
    }
    if (left) s += " " + std::to_string(left) + " of " + std::to_string(v->ships) + " ships lost.";
    return s;
}
}  // namespace app
