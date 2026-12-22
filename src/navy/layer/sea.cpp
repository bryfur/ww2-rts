#include "sea.hpp"
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include <cmath>
#include <map>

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
}  // namespace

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
        p.doing = std::string(f.flags & Sight::Port ? "In harbour " : "Seen ") + n.place(f.at) + ".";
        p.last = "Reported " + clock(f.hour, 30) + (f.flags & Sight::Peace ? ", from the files of peace." : ".");
        return p;
    }
    p.title = q.name;
    std::map<Kind, int> kinds;
    for (int i : q.ships) ++kinds[n.ships[size_t(i)].kind];
    for (auto& [kind, m] : kinds) p.sub += (p.sub.empty() ? "" : ", ") + many(m, kind);
    p.sub = nation + ": " + p.sub;
    const Task& t = q.task;
    auto name = [&](int port) { return port >= 0 ? n.book->ports[size_t(port)].name : std::string("port"); };
    const std::string here = q.station >= 0 ? "at " + name(q.station) : n.place(where(n, k));
    switch (t.order) {
    case Order::Stay: p.doing = q.port >= 0 ? "In harbour at " + name(q.port) + (q.rest > n.hour ? ", taking on fuel and mending until " + clock(q.rest, 0) : "") : q.station >= 0 ? "On station " + here : "On the way home to " + name(q.home) + ", " + here; break;
    case Order::Train: p.doing = "At exercises " + n.place(t.at); break;
    case Order::Patrol: p.doing = "On patrol " + n.place(t.at) + ", now " + here; break;
    case Order::Hunt: p.doing = "Hunting submarines " + n.place(t.at) + ", now " + here; break;
    case Order::Block: p.doing = "Watching the coast " + n.place(t.at) + ", now " + here; break;
    case Order::Support: p.doing = "Firing on the shore " + n.place(t.at) + (q.port >= 0 ? " from its berth at " + name(q.port) : ""); break;
    case Order::Strike: p.doing = "Against the ships at " + name(t.port); break;
    case Order::Lay: p.doing = "To lay mines " + n.place(t.at); break;
    case Order::Sweep: p.doing = "Sweeping mines " + n.place(t.at); break;
    case Order::Escort: p.doing = t.squadron >= 0 ? "Escorting " + n.squadrons[size_t(t.squadron)].name : !n.convoyed(q).empty() ? (q.sea() ? "With " : "To go with ") + n.convoyed(q) + (q.sea() ? ", now " + here : "") : "On escort"; break;
    case Order::Move: case Order::Escape: p.doing = "On the way to " + name(t.port) + ", " + here; break;
    case Order::Raid: p.doing = q.station >= 0 ? "Raiding trade in the Atlantic" : "Lying in wait for ships " + n.place(t.at); break;
    default: break;
    }
    p.doing += ".";
    p.why = big(navy::words(Why(q.why)));
    if (!p.why.empty()) p.why += ".";
    if (q.nextIn >= 0 && !(q.next == q.task)) p.next = big(navy::words(q.next.order)) + (q.next.port >= 0 ? ", " + name(q.next.port) : q.next.at.x ? " " + n.place(q.next.at) : "") + ": the order arrives in " + std::to_string(q.nextIn + 1) + (q.nextIn ? " hours." : " hour.");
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
        const std::string name = n.book->ports[size_t(port)].name;
        if (!hostile) offer(Order::Move, "Go to " + name + " and stay there", port, 0, at);
        else if (q.kind != Kind::Submarine && range > 0) {
            offer(Order::Strike, "Attack the ships at " + name, port, 0, at);
            // Before the harbour, where its lane reaches the sea.
            const auto& p = n.book->ports[size_t(port)];
            if (!p.lane.empty()) offer(Order::Block, "Watch the harbour of " + name, -1, 20000, p.lane.front());
        }
    }
    if (hostile && range >= 7000 && q.kind != Kind::Submarine) offer(Order::Support, "Fire on the shore " + n.place(at), -1, 0, at);
    // Stations beyond the map lie where their ships leave it, or for a squadron out there anywhere.
    for (size_t i = 0; i < n.book->ports.size(); ++i) if (const auto& p = n.book->ports[i]; p.station && int(i) != q.station && (q.station >= 0 ? out.empty() || apart(p.at, at) < 250000 : apart(p.at, at) < 250000)) {
        const bool ours = p.power && (p.power == g.nation || c.friends(g.nation, p.power));
        if (p.name == "Atlantic Ocean") offer(Order::Move, "Go out into the Atlantic to look for raiders", int(i), 0, at);
        else if (ours) offer(Order::Move, "Go to the station of " + p.name, int(i), 0, at);
    }
    if (std::string name; q.station < 0 && q.kind != Kind::Submarine) if (const int32_t whom = n.convoyNear(at, 15000, &name)) offer(Order::Escort, "Go with " + name, -1, 0, at, whom);
    if (q.station < 0 && (sea || out.empty())) {
        const std::string there = n.place(at);
        const int wide = q.kind == Kind::Submarine ? 25000 : q.kind <= Kind::Cruiser ? 40000 : 15000;
        offer(q.kind == Kind::Submarine ? Order::Raid : Order::Patrol, (q.kind == Kind::Submarine ? "Lie in wait " : "Patrol ") + there, -1, wide, at);
        if (q.kind == Kind::Submarine) offer(Order::Patrol, "Watch for warships " + there, -1, wide, at);
        if (asw > 1 && q.kind != Kind::Submarine) offer(Order::Hunt, "Hunt submarines " + there, -1, 15000, at);
        if (mines > 0) offer(Order::Lay, "Lay mines " + there, -1, 0, at);
        if (sweeper) offer(Order::Sweep, "Sweep mines " + there, -1, 8000, at);
    }
    if (q.sea()) offer(Order::Stay, "Come home to " + (q.home >= 0 ? n.book->ports[size_t(q.home)].name : std::string("port")), -1, 0, {});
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
    std::map<std::string, std::vector<int>> stations;
    for (int k = 0; k < int(n.squadrons.size()); ++k) if (const Squadron& q = n.squadrons[size_t(k)]; q.nation == g.nation && !q.ships.empty()) stations[q.station >= 0 ? "Overseas" : q.home >= 0 ? n.book->ports[size_t(q.home)].name : "At sea"].push_back(k);
    for (auto& [name, list] : stations) {
        SeaRow head;
        head.name = name;
        std::stable_sort(list.begin(), list.end(), [&](int a, int b) { return n.strength(n.squadrons[size_t(a)]) > n.strength(n.squadrons[size_t(b)]); });
        std::vector<SeaRow> rows;
        for (int k : list) {
            const Squadron& q = n.squadrons[size_t(k)];
            SeaRow r;
            r.depth = 1, r.name = q.name, r.ready = n.fit(q), r.all = int(q.ships.size()), r.held = q.held, r.key = k;
            head.ready += r.ready, head.all += r.all, rows.push_back(std::move(r));
        }
        out.push_back(std::move(head)), out.insert(out.end(), rows.begin(), rows.end());
    }
    return out;
}
}  // namespace app
