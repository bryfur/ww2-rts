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
    void fault(const std::string& what) {
        ++faults;
        printf("BAD  battle %llu, %02d:%02d, after \"%s\": %s\n", static_cast<unsigned long long>(seed), b.tick / 60 % 24, b.tick % 60, last.c_str(), what.c_str());
    }
    void forget(int n) { said.erase(n); }
    void order() {
        const int h = below(2);
        Headquarters& q = b.headquarters[size_t(h)];
        const int n = q.battalions[size_t(below(int(q.battalions.size()) - 1))];
        const int32_t x = 3000 + below(6000), y = 2500 + below(7000);
        if (!q.automatic) { last = "given back"; b.take(h, false); for (int k : q.battalions) b.battalions[size_t(k)].held = false; std::vector<int> all; for (size_t i = 0; i < b.companies.size(); ++i) if (b.companies[i].held && b.companies[i].side == q.side) all.push_back(int(i)); b.release(all); return; }
        auto mark = [&](int k) { for (auto& t : b.battalions[size_t(k)].plan) if (t.his && (t.mission == Mission::Attack || t.end > b.tick)) said[k] = {b.tick, t}; };
        switch (below(13)) {
        case 0: case 1: { last = "send in"; const Sent s = b.sendIn(h, x, y); if (s.battalion >= 0) { forget(s.battalion), mark(s.battalion); if (!said.count(s.battalion)) fault("sent in, and it has no such order"); if (b.duty(s.battalion) != Battle::Duty::Told) fault(b.battalions[size_t(s.battalion)].name + " was sent and is not told off"); } break; }
        case 2: { last = "call back " + b.battalions[size_t(n)].name; if (b.callBack(h, n)) { forget(n); if (b.told(n)) fault("called back, and still told off"); } break; }
        case 3: last = "at any cost"; b.stand(h, true), stood[h] = q.line; break;
        case 4: last = "may give way"; b.stand(h, false), stood.erase(h); break;
        case 5: { last = "keep half"; auto hand = b.inHand(h, true); hand.resize((hand.size() + 1) / 2); b.keep(h, hand); break; }
        case 6: last = "break off"; b.breakOff(h, 60 + below(120)); for (int k : q.battalions) if (said.count(k) && said[k].task.mission == Mission::Attack) forget(k); break;
        case 7: { last = "postpone " + b.battalions[size_t(n)].name; if (b.postpone(h, 40, {n}) >= 0) { forget(n), mark(n); for (auto& f : b.fires) if (f.his && std::none_of(fires.begin(), fires.end(), [&](auto& o) { return o.x == f.x && o.y == f.y && o.start == f.start; })) fires.push_back(f); } break; }
        case 8: { last = "all in"; int32_t at[2] = {}; if (!b.everybody(h, 0, at).tasks.empty()) for (int k : b.throwIn(h, at[0], at[1])) forget(k), mark(k); break; }
        case 9: { last = "back a line"; if (auto o = b.nextLine(h, true); !o.tasks.empty()) { b.stand(h, false), stood.erase(h); for (auto& [k, t] : o.tasks) t.his = true, forget(k); b.adopt(h, o); } break; }
        case 10: { last = "guns"; const FireTask f{q.side, b.tick + 10, b.tick + 30, x, y, false, -1, true}; b.fires.push_back(f), fires.push_back(f); break; }
        case 11: { last = "by hand " + b.battalions[size_t(n)].name; if (below(2)) b.tell(b.battalions[size_t(n)].companies[0], Order::Move, x, y, 5); else b.replan(n, {{b.tick + 60, Mission::Hold, x, y, 0, 0, 900, 0}}, {}, 20), forget(n); break; }
        default: if (!below(4)) { last = "takes the command"; b.take(h, true); stood.erase(h); break; }
            last = "saved and loaded";
            Battle o;
            o.ground = b.ground;
            if (!o.load(b.save()) || o.hash() != b.hash() || o.save() != b.save()) fault("it is not the same after loading"); else b = std::move(o);
        }
        if (talk) printf("     %02d:%02d %s: %s\n", b.tick / 60 % 24, b.tick % 60, h ? "defenders" : "attackers", last.c_str());
    }
    void look() {
        for (size_t h = 0; h < b.headquarters.size(); ++h) {
            const Headquarters& q = b.headquarters[h];
            for (int n : q.kept) {
                if (b.told(n)) { if (talk) for (auto& t : b.battalions[size_t(n)].plan) printf("       %02d:%02d mission %d by %d his %d home %d end %d, task %d phase %d\n", t.start / 60 % 24, t.start % 60, int(t.mission), t.by, t.his, t.home, t.end, b.battalions[size_t(n)].task, b.battalions[size_t(n)].phase); fault(b.battalions[size_t(n)].name + " is kept and sent at once"); }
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
        std::erase_if(fires, [&](const FireTask& f) { return f.end <= b.tick; });
        for (size_t k = 0; k < fires.size(); ++k) if (std::none_of(b.fires.begin(), b.fires.end(), [&](const FireTask& f) { return f.his && f.x == fires[k].x && f.y == fires[k].y && f.start == fires[k].start; })) fault("a fire of his is gone"), fires.erase(fires.begin() + long(k--));
        for (; heard < b.events.size(); ++heard) if (const Event& e = b.events[heard]; e.battalion >= 0 && e.company < 0 && e.text.ends_with(" attacks")) {
            const Battalion& m = b.battalions[size_t(e.battalion)];
            const Headquarters& q = b.headquarters[size_t(m.hq)];
            if (!m.held && q.automatic && q.mission == Mission::Attack && q.calm > e.tick && !m.plan[size_t(m.task)].his) fault(m.name + " attacks, and it was broken off until " + std::to_string(q.calm / 60 % 24) + ":" + std::to_string(q.calm % 60));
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
            if (!below(14)) order(), look();
            b.step(), look();
        }
    }
};
int main(int n, char** a) {
    int battles = 60;
    uint64_t first = 1;
    for (int i = 1; i < n; ++i) if (!std::strcmp(a[i], "--battles") && i + 1 < n) battles = std::atoi(a[++i]); else if (!std::strcmp(a[i], "--first") && i + 1 < n) first = std::strtoull(a[++i], nullptr, 10); else if (!std::strcmp(a[i], "--log")) talk = true;
    int fought = 0;
    for (int k = 0; k < battles && faults < 20; ++k) { Walk w(first + uint64_t(k)); w.run(); for (auto& e : w.b.events) fought += e.text.ends_with(" attacks"); }
    return printf("%d battles, %d attacks, %d faults\n", battles, fought, faults), faults != 0;
}
