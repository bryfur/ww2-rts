// Somebody at the table says whatever comes into his head to the staffs of random battles, for hours, both sides at once, with a save and a load in between; and after every minute it is asked whether
// what he said still stands. It looks for what readers do not find: an order of his that a staff's plan sweeps away, a battalion both kept and sent, a stretch of line nobody goes back to.
//   test_orderwalk [--battles N] [--first SEED] [--log]
#include "sim.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
using namespace sim;

static int faults = 0;
static bool talk = false;
struct Walk {
    Battle b;
    std::mt19937_64 dice;
    uint64_t seed;
    std::string last = "nothing";
    // What he has said and must find again: an attack or an errand by battalion, a fire, and since when a staff has to be quiet or to stand.
    struct Said { int at; Task task; };
    std::map<int, Said> said;
    std::vector<FireTask> fires;
    std::map<int, int> stood;                                   // staff: its line when he said it
    std::map<int, int> idle;                                    // battalion: since when it has had nothing to go back to
    size_t heard = 0;
    // What he has been told: batteries on a place; that a battalion called off stays; when one that is sent will be there.
    struct Shoot { FireTask f; std::vector<int> guns, fired, excused; int blocked = 0, others = 0; };
    std::vector<Shoot> shoots;
    std::map<int, int> off;
    struct Trip { int battalion, tick; Sent sent; int32_t x, y; bool hurt = false; };
    std::vector<Trip> trips;
    int kept_ = 0, broken_ = 0;                                 // promises looked at, and broken ones that had no excuse
    int below(int n) { return int(dice() % uint64_t(n)); }

    explicit Walk(uint64_t s) : dice(s), seed(s) {
        Ground& g = b.ground;
        g.w = g.h = 384;
        const size_t cells = size_t(g.w) * size_t(g.h);
        g.height.assign(cells, 0), g.cover.assign(cells, Open), g.edge.assign(cells, None);
        for (int k = 0; k < 12; ++k) { const int cx = below(384), cy = below(384), r = 4 + below(14); for (int y = std::max(0, cy - r); y < std::min(384, cy + r); ++y) for (int x = std::max(0, cx - r); x < std::min(384, cx + r); ++x) g.cover[g.at(x, y)] = k % 3 ? Wood : Buildings; }
        b.tick = 8 * 60 + below(120), b.keen = true, b.seed = s, b.scene = "walk", b.beats = 1;
        for (const Side side : {Side::Germany, Side::Poland}) {
            const bool german = side == Side::Germany;
            Headquarters h;
            h.name = german ? "attackers" : "defenders", h.side = side, h.mission = german ? Mission::Attack : Mission::Hold, h.goalX = 8000, h.goalY = 6000, h.start = b.tick + below(60), h.end = b.tick + 1440, h.delay = 15 + below(40), h.look = b.tick;
            if (!german) h.lines = {{7000, 2500, 7000, 9500}, {9500, 2500, 9500, 9500}};
            const int many = 4 + below(5);
            for (int n = 0; n < many; ++n) {
                Battalion m;
                m.name = (german ? "G" : "P") + std::to_string(n), m.side = side, m.hq = int(b.headquarters.size()), m.delay = 5;
                const bool line = !german && n * 3 < many * 2;
                const int x = german ? 2500 + 700 * (n % 3) : line ? 7000 : 9000, y = german ? 3000 + 900 * n : line ? 3000 + 6500 * n / many : 4500 + 700 * n % 3000;
                m.rallyX = german ? 1500 : 10500, m.rallyY = y;
                if (!german) m.plan = {{b.tick, line ? Mission::Hold : Mission::Reserve, x, y, 0, 0, 1200, 0}};
                h.battalions.push_back(int(b.battalions.size())), b.battalions.push_back(m);
                for (int k = 0; k < 3; ++k) b.add(german ? "German rifle company" : "Polish rifle company", h.battalions.empty() ? "" : m.name + "." + std::to_string(k), h.battalions.back(), x, y - 350 + 350 * k, 400 + below(300), line ? 600 : 0);
            }
            Battalion guns;
            guns.name = german ? "G guns" : "P guns", guns.side = side, guns.hq = int(b.headquarters.size()), guns.rallyX = german ? 1000 : 11000, guns.rallyY = 6000;
            guns.plan = {{b.tick, Mission::Support, german ? 1500 : 10800, 6000, 0, 0, 900, 0}};
            h.battalions.push_back(int(b.battalions.size())), b.battalions.push_back(guns);
            for (int k = 0; k < 3; ++k) b.add("105 mm battery", guns.name + std::to_string(k), h.battalions.back(), german ? 1500 : 10800, 5000 + 700 * k, 500, 200);
            b.headquarters.push_back(h);
        }
    }
    std::map<std::string, int> once;
    void fault(const std::string& what) {
        if (once[what]++) return;                               // one battle says each thing once
        ++faults;
        if (talk) for (size_t n = 0; n < b.battalions.size(); ++n) if (what.starts_with(b.battalions[n].name)) {
            const Battalion& m = b.battalions[n];
            for (auto& t : m.plan) printf("       %02d:%02d mission %d at %d %d by %d his %d home %d end %d\n", t.start / 60 % 24, t.start % 60, int(t.mission), t.x, t.y, t.by, t.his, t.home, t.end);
            printf("       task %d phase %d duty %d, line %d\n", m.task, m.phase, int(b.duty(int(n))), b.headquarters[size_t(m.hq)].line);
            for (auto& e : b.events) if (e.battalion == int(n) || e.battalion < 0) printf("       %02d:%02d %s\n", e.tick / 60 % 24, e.tick % 60, e.text.c_str());
        }
        printf("BAD  battle %llu, %02d:%02d, after \"%s\": %s\n", static_cast<unsigned long long>(seed), b.tick / 60 % 24, b.tick % 60, last.c_str(), what.c_str());
    }
    void forget(int n) { said.erase(n), off.erase(n), std::erase_if(trips, [&](auto& t) { return t.battalion == n; }); }
    void order() {
        const int h = below(2);
        Headquarters& q = b.headquarters[size_t(h)];
        const int n = q.battalions[size_t(below(int(q.battalions.size()) - 1))];
        const int32_t x = 3000 + below(6000), y = 2500 + below(7000);
        if (!q.automatic) { last = "given back"; b.take(h, false); for (int k : q.battalions) b.battalions[size_t(k)].held = false, off.erase(k); std::vector<int> all; for (size_t i = 0; i < b.companies.size(); ++i) if (b.companies[i].held && b.companies[i].side == q.side) all.push_back(int(i)); b.release(all); return; }
        auto mark = [&](int k) { for (auto& t : b.battalions[size_t(k)].plan) if (t.his && (t.mission == Mission::Attack || t.end > b.tick)) said[k] = {b.tick, t}; };
        switch (below(13)) {
        case 0: case 1: { last = "send in"; const Sent s = b.sendIn(h, x, y); if (s.battalion >= 0) { forget(s.battalion), mark(s.battalion), trips.push_back({s.battalion, b.tick, s, x, y}); if (!said.count(s.battalion)) fault("sent in, and it has no such order"); if (b.duty(s.battalion) != Battle::Duty::Told) fault(b.battalions[size_t(s.battalion)].name + " was sent and is not told off"); } break; }
        case 2: { last = "call back " + b.battalions[size_t(n)].name; if (b.callBack(h, n)) { forget(n), off[n] = b.tick; if (b.told(n)) fault("called back, and still told off"); } break; }
        case 3: last = "at any cost"; b.stand(h, true), stood[h] = q.line; break;
        case 4: last = "may give way"; b.stand(h, false), stood.erase(h); break;
        case 5: { last = "keep half"; auto hand = b.inHand(h, true); hand.resize((hand.size() + 1) / 2); if (!below(3)) hand.clear(); b.keep(h, hand); for (int k : q.battalions) off.erase(k); break; }
        case 6: last = "break off"; b.breakOff(h, 60 + below(120)); for (int k : q.battalions) if (said.count(k) && said[k].task.mission == Mission::Attack) forget(k); break;
        case 7: { last = "postpone " + b.battalions[size_t(n)].name; if (b.postpone(h, 40, {n}) >= 0) { forget(n), mark(n); for (auto& f : b.fires) if (f.his && std::none_of(fires.begin(), fires.end(), [&](auto& o) { return o.x == f.x && o.y == f.y && o.start == f.start; })) fires.push_back(f); } break; }
        case 8: { last = "all in"; int32_t at[2] = {}; if (!b.everybody(h, 0, at).tasks.empty()) for (int k : b.throwIn(h, at[0], at[1])) forget(k), mark(k); break; }
        case 9: { last = "back a line"; if (auto o = b.nextLine(h, true); !o.tasks.empty()) { b.stand(h, false), stood.erase(h); for (auto& [k, t] : o.tasks) t.his = true, forget(k); b.adopt(h, o); } break; }
        case 10: {
            last = "guns";
            int32_t gx = x, gy = y;                             // mostly at somebody who is known
            if (below(4)) for (const Company& e : b.companies) if (e.side != q.side && !e.gone() && e.knownTick >= 0 && b.tick - e.knownTick < 60 && !below(3)) gx = e.knownX / 10, gy = e.knownY / 10;
            const FireTask f{q.side, b.tick + 10, b.tick + 30, gx, gy, false, -1, true};
            const auto s = b.shoot(q.side, gx, gy, f.start, f.end);
            if (!s.can()) break;
            b.fires.push_back(f), fires.push_back(f), shoots.push_back({f, s.guns, std::vector<int>(s.guns.size(), 0), std::vector<int>(s.guns.size(), 0)});
            break;
        }
        case 11: { last = "by hand " + b.battalions[size_t(n)].name; off.erase(n); if (below(2)) b.tell(b.battalions[size_t(n)].companies[0], Order::Move, x, y, 5); else b.replan(n, {{b.tick + 60, Mission::Hold, x, y, 0, 0, 900, 0}}, {}, 20), forget(n); break; }
        default: if (!below(4)) { last = "takes the command"; b.take(h, true); stood.erase(h); for (int k : q.battalions) off.erase(k); break; }
            if (!below(3)) { last = "on again"; q.calm = 0, q.look = b.tick + 1; break; }
            last = "saved and loaded";
            Battle o;
            o.ground = b.ground;
            if (!o.load(b.save()) || o.hash() != b.hash() || o.save() != b.save()) fault("it is not the same after loading"); else b = std::move(o);
        }
        if (talk) printf("     %02d:%02d %s: %s\n", b.tick / 60 % 24, b.tick % 60, h ? "defenders" : "attackers", last.c_str());
    }
    void fault_(bool ok, const std::string& what) { ++kept_; if (!ok) ++broken_, fault(what); }
    // Four batteries were promised: did four fire there? Whoever is pinned, on the move, without shells or has them before his own muzzles is excused, and all of them while one of ours lies too near.
    void guns() {
        for (auto it = shoots.begin(); it != shoots.end();) {
            Shoot& s = *it;
            if (b.tick > s.f.start && b.tick <= s.f.end) {
                s.blocked += b.tooNear(s.f.side, s.f.x, s.f.y) >= 0;
                int others = 0;
                for (const FireTask& f : b.fires) others += f.side == s.f.side && f.his && f.start < s.f.end && f.end > s.f.start && (f.x != s.f.x || f.y != s.f.y);
                s.others = std::max(s.others, others);
                for (size_t k = 0; k < s.guns.size(); ++k) {
                    const Company& c = b.companies[size_t(s.guns[k])];
                    if (c.aimed && c.aimX == s.f.x && c.aimY == s.f.y) ++s.fired[k];
                    else if (c.suppression >= 400 || c.moving || !c.path.empty() || c.state != State::Ready || c.ammo[0] <= 0 || c.held || (c.fired && c.target >= 0) || b.tick - c.halted < 17) ++s.excused[k];
                }
            }
            if (b.tick <= s.f.end) { ++it; continue; }
            if (!s.others) for (size_t k = 0; k < s.guns.size(); ++k) fault_(s.fired[k] + s.excused[k] + s.blocked >= 14, b.companies[size_t(s.guns[k])].name + " was promised at " + std::to_string(s.f.x) + " " + std::to_string(s.f.y) + " and fired there " + std::to_string(s.fired[k]) + " minutes of twenty, excused in " + std::to_string(s.excused[k]) + ", held back in " + std::to_string(s.blocked));
            it = shoots.erase(it);
        }
        for (auto it = trips.begin(); it != trips.end();) {     // and whoever was to be there at 10:40, was he?
            Trip& t = *it;
            const Battalion& m = b.battalions[size_t(t.battalion)];
            int near = 0, all = 0;
            for (int i : m.companies) if (const Company& c = b.companies[size_t(i)]; !c.gone()) { ++all, near += std::hypot(float(c.x) / 10 - float(t.x), float(c.y) / 10 - float(t.y)) < 1000; t.hurt |= c.suppression > 150 || c.cohesion < 700 || c.held || c.state != State::Ready; }
            t.hurt |= b.duty(t.battalion) == Battle::Duty::Fighting;      // whoever marches stops before an enemy he meets
            bool in = near * 2 >= all;
            for (const Event& e : b.events) in |= e.battalion == t.battalion && e.company < 0 && e.tick >= t.tick && (e.text.ends_with(" attacks") || e.text.ends_with(" marches"));
            if (in || t.hurt || !all) { ++kept_, it = trips.erase(it); continue; }
            if (b.tick < t.sent.at + 30) { ++it; continue; }
            fault_(false, m.name + (t.sent.attacks ? " was to attack at " : " was to be there at ") + std::to_string(t.sent.at / 60 % 24) + ":" + std::to_string(t.sent.at % 60) + ", half an hour ago");
            it = trips.erase(it);
        }
    }
    // All that the strip says now, against the battle as it is.
    void words() {
        for (int h : {0, 1}) {
            const auto o = b.outlook(h);
            const Headquarters& q = b.headquarters[size_t(h)];
            for (int n : q.kept) if (b.duty(n) != Battle::Duty::Gone) fault_(std::any_of(o.kept.begin(), o.kept.end(), [&](auto& k) { return k.battalion == n; }), b.battalions[size_t(n)].name + " is kept, and the strip does not show it");
            for (auto& k : o.kept) fault_(b.duty(k.battalion) != Battle::Duty::Kept || std::find(o.hand.begin(), o.hand.end(), k.battalion) != o.hand.end(), b.battalions[size_t(k.battalion)].name + " stands ready in his hand, and he cannot send it");
            for (int n : o.hand) { Battle c = b; fault_(c.sendIn(h, 5000 + below(3000), 4000 + below(4000), n).battalion == n, b.battalions[size_t(n)].name + " is counted in hand and cannot be sent"); }
            fault_(o.quiet < 0 || o.quiet == q.calm, "the hour of the quiet");
            if (!o.back.empty()) {                              // back a line: everybody he was told of goes, and nobody is left in the old one
                Battle c = b;
                Option p = c.nextLine(h, true);
                for (auto& [n, t] : p.tasks) t.his = true;
                c.adopt(h, p);
                for (int n : o.back) fault_(c.told(n), c.battalions[size_t(n)].name + " was to go back a line, and has no such order");
                line(c, h, "after back a line");
            }
            line(b, h, "now");
        }
        std::vector<int> all;
        for (size_t n = 0; n < b.battalions.size(); ++n) all.push_back(int(n));
        for (auto& m : b.happenings(all)) if (m.kind == Battle::Happening::Next) for (int n : m.who) {
            const Battalion& w = b.battalions[size_t(n)];
            fault_(w.hq == b.battalions[size_t(m.who[0])].hq, "two divisions in one line");
            fault_(std::any_of(w.plan.begin() + std::max(0, w.task), w.plan.end(), [&](const Task& t) { return t.mission == Mission::Attack && t.start >= m.at && t.start <= m.at + 30 && t.start >= b.tick; }), w.name + " has no attack at that hour");
        }
    }
    // Whoever belongs to the line belongs to the one that is held now, and not to one given up.
    void line(const Battle& c, int h, const char* when) {
        const Headquarters& q = c.headquarters[size_t(h)];
        if (q.mission != Mission::Hold || !q.automatic || q.step == Headquarters::Leaving) return;
        for (int n : q.battalions) {
            const Battalion& m = c.battalions[size_t(n)];
            if (m.held || m.plan.empty() || c.duty(n) == Battle::Duty::Gone || c.duty(n) == Battle::Duty::His || std::any_of(c.events.begin(), c.events.end(), [&](const Event& e) { return e.battalion == n && e.text == Battle::kByHand; })) continue;
            const Task& t = m.plan.back();
            if ((t.mission != Mission::Hold && t.mission != Mission::Withdraw) || t.end > 0) continue;
            const int now = std::abs(t.x - q.lines[size_t(std::min<int>(q.line, int(q.lines.size()) - 1))].x0);
            for (const Line& l : q.lines) if (std::abs(t.x - l.x0) + 300 < now) { fault_(false, m.name + " belongs to a line that is given up, " + when); break; }
        }
    }
    void look() {
        for (size_t h = 0; h < b.headquarters.size(); ++h) {
            const Headquarters& q = b.headquarters[h];
            for (int n : q.kept) {
                if (b.told(n) && b.battalions[size_t(n)].plan.back().mission != Mission::Withdraw) { if (talk) for (auto& t : b.battalions[size_t(n)].plan) printf("       %02d:%02d mission %d by %d his %d home %d end %d, task %d phase %d\n", t.start / 60 % 24, t.start % 60, int(t.mission), t.by, t.his, t.home, t.end, b.battalions[size_t(n)].task, b.battalions[size_t(n)].phase); fault(b.battalions[size_t(n)].name + " is kept and sent at once"); }
                for (size_t k = size_t(std::max(0, b.battalions[size_t(n)].task)); k < b.battalions[size_t(n)].plan.size(); ++k) if (const Task& t = b.battalions[size_t(n)].plan[k]; t.by == int(h) && t.mission == Mission::Attack && t.start > b.tick && t.end > b.tick) { if (talk) for (auto& q_ : b.battalions[size_t(n)].plan) printf("       %02d:%02d mission %d by %d his %d home %d end %d, task %d phase %d\n", q_.start / 60 % 24, q_.start % 60, int(q_.mission), q_.by, q_.his, q_.home, q_.end, b.battalions[size_t(n)].task, b.battalions[size_t(n)].phase); fault(b.battalions[size_t(n)].name + " is kept, and its staff has an attack for it"); }
                if (b.battalions[size_t(n)].held) fault(b.battalions[size_t(n)].name + " is kept, and he leads it himself");
            }
            for (int n : b.inHand(int(h), true)) if (const auto d = b.duty(n); d != Battle::Duty::Free && d != Battle::Duty::Kept && d != Battle::Duty::Line) fault("in hand, and not free");
            if (auto it = stood.find(int(h)); it != stood.end()) { if (q.line > it->second) fault(q.name + " gave up its line, held at any cost"); if (!q.stands) fault("the word to stand is gone"); }
            if (q.step == Headquarters::Leaving) for (int n : q.battalions) forget(n);
        }
        for (auto it = said.begin(); it != said.end();) {       // an order of his is done, or it is in the plan
            const Battalion& m = b.battalions[size_t(it->first)];
            const Task& t = it->second.task;
            const bool there = std::any_of(m.plan.begin(), m.plan.end(), [&](const Task& p) { return p.his && p.x == t.x && p.y == t.y; });
            if (!there) fault("the order to " + m.name + " of " + std::to_string(b.tick - it->second.at) + " minutes ago is gone without a word");
            if (!there || !b.told(it->first) || b.duty(it->first) == Battle::Duty::Gone) it = said.erase(it); else ++it;
        }
        std::erase_if(fires, [&](const FireTask& f) { return f.end <= b.tick || (f.by >= 0 && std::none_of(b.fires.begin(), b.fires.end(), [&](const FireTask& o) { return o.his && o.x == f.x && o.y == f.y && o.start == f.start; })); });      // those before an attack he has put off end with it
        for (size_t k = 0; k < fires.size(); ++k) if (std::none_of(b.fires.begin(), b.fires.end(), [&](const FireTask& f) { return f.his && f.x == fires[k].x && f.y == fires[k].y && f.start == fires[k].start; })) fault("a fire of his is gone"), fires.erase(fires.begin() + long(k--));
        for (; heard < b.events.size(); ++heard) if (const Event& e = b.events[heard]; e.battalion >= 0 && e.company < 0 && e.text.ends_with(" attacks")) {
            const Battalion& m = b.battalions[size_t(e.battalion)];
            const Headquarters& q = b.headquarters[size_t(m.hq)];
            if (off.count(e.battalion) && !m.held) fault(m.name + " was called back at " + std::to_string(off[e.battalion] / 60 % 24) + ":" + std::to_string(off[e.battalion] % 60) + ", and attacks"), off.erase(e.battalion);
            if (!m.held && q.automatic && q.calm > e.tick && !m.plan[size_t(m.task)].his) fault(m.name + " attacks, and it was broken off until " + std::to_string(q.calm / 60 % 24) + ":" + std::to_string(q.calm % 60));
        }
        // Of a division that holds nobody is left lying where his counter-attack ended.
        for (size_t n = 0; n < b.battalions.size(); ++n) {
            const Battalion& m = b.battalions[n];
            const Headquarters& q = b.headquarters[size_t(m.hq)];
            const bool lost = q.mission == Mission::Hold && q.automatic && !m.held && m.task >= 0 && size_t(m.task) + 1 >= m.plan.size() && m.plan[size_t(m.task)].mission == Mission::Attack && b.duty(int(n)) != Battle::Duty::Gone && b.plans(int(n));
            if (!lost) { idle.erase(int(n)); continue; }
            if (!idle.count(int(n))) idle[int(n)] = b.tick; else if (b.tick - idle[int(n)] == 60) { if (talk) { for (auto& t : m.plan) printf("       %02d:%02d mission %d by %d his %d home %d end %d\n", t.start / 60 % 24, t.start % 60, int(t.mission), t.by, t.his, t.home, t.end); for (auto& e : b.events) if (e.battalion == int(n) || e.battalion < 0) printf("       %02d:%02d %s\n", e.tick / 60 % 24, e.tick % 60, e.text.c_str()); } fault(m.name + " has lain for an hour where its attack ended, and nobody has told it to go back"); }
        }
    }
    void run() {
        for (int t = 0; t < 540; ++t) {
            if (!below(14)) order(), look(), words();
            b.step(), look(), guns();
            if (t % 15 == 14) words();
        }
    }
};
int main(int n, char** a) {
    int battles = 60;
    uint64_t first = 1;
    for (int i = 1; i < n; ++i) if (!std::strcmp(a[i], "--battles") && i + 1 < n) battles = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--first") && i + 1 < n) first = std::strtoull(a[++i], nullptr, 10); else if (!std::strcmp(a[i], "--log")) talk = true;
    int fought = 0;
    long long looked = 0;
    for (int k = 0; k < battles && faults < 400; ++k) { Walk w(first + uint64_t(k)); w.run(), looked += w.kept_; for (auto& e : w.b.events) fought += e.text.ends_with(" attacks"); }
    return printf("%d battles, %d attacks, %lld things said and looked at, %d faults\n", battles, fought, looked, faults), faults != 0;
}
