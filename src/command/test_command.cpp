// The sum of the supreme command by itself: no map, some seconds.   test_command [ROUNDS]
#include "command.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
using namespace command;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-120s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }
uint64_t r = 88172645463325252ull;
int roll(int n) { r ^= r << 13, r ^= r >> 7, r ^= r << 17; return int(r % uint64_t(std::max(1, n))); }
Place at(Kind k, int aim, int his, int here, int x = 0) { static int16_t id = 0; Place p; p.id = ++id, p.kind = k, p.aim = int16_t(aim), p.his = his, p.here = here, p.x = int16_t(x); return p; }
int64_t sum(const Plan& p, bool wants) { int64_t s = 0; for (auto& l : p.lines) s += wants ? l.wants : l.here; return s; }
std::vector<Place> after(std::vector<Place> p, const Plan& plan) { for (size_t i = 0; i < p.size(); ++i) p[i].here = plan.lines[i].wants, p[i].stays = std::min(p[i].stays, p[i].here); return p; }
std::vector<Place> world() {
    std::vector<Place> p{at(Kind::Home, 200, 50 + roll(300), roll(1500))};
    p[0].stays = std::min(p[0].here, roll(200));
    const int n = 1 + roll(6);
    for (int i = 0; i < n; ++i) {
        Place q = at(Kind(1 + roll(3)), 200 + roll(300), roll(3000), roll(1500), roll(250));
        q.likely = q.kind == Kind::Front ? 1000 : int16_t(roll(700)), q.ground = int16_t(100 + roll(150)), q.beside = roll(4) ? 0 : roll(600), q.stays = roll(3) ? 0 : roll(q.here + 1), q.room = 1000 + roll(4000);
        if (q.kind == Kind::Watch && !roll(3)) q.wish = roll(1500);
        p.push_back(q);
    }
    if (!roll(3)) { Place q = at(Kind::Abroad, 200, roll(3000), roll(200), roll(250)); q.sea = true, q.duty = int16_t(roll(201)), q.stays = q.here, q.beside = roll(2000), q.room = roll(1000), p.push_back(q); }
    return p;
}
}  // namespace

int main(int argc, char** argv) {
    const int rounds = argc > 1 ? std::atoi(argv[1]) : 20000;
    check(log2of(8, 1) == 300 && log2of(1, 4) == -200 && std::abs(log2of(150, 100) - 58) <= 1, "100 times the logarithm of the odds", log2of(150, 100));

    std::vector<Doctrine> all;
    std::string error, folder = "data/command";
    for (auto f = std::filesystem::absolute(argv[0]).parent_path(); !std::filesystem::exists(folder) && f.has_relative_path(); f = f.parent_path()) folder = (f / "data/command").string();
    const bool whole = read(folder + "/doctrine.tsv", all, error);
    check(whole && of(all, "FR").safe > of(all, "*").safe && of(all, "nobody").id == "*", "doctrine.tsv is read " + error, double(all.size()));
    const Doctrine d = of(all, "*");

    {   // Two fronts alike, everybody at one of them.
        const std::vector<Place> p{at(Kind::Home, 200, 100, 100), at(Kind::Front, 400, 1000, 1000), at(Kind::Front, 400, 1000, 0, 60)};
        const Plan a = make(d, p, 25);
        check(std::abs(a.lines[1].wants - a.lines[2].wants) <= 400 && a.lines[2].wants >= 300, "two fronts alike, all at one of them: the other gets", a.lines[2].wants);
        check(a.lines[2].with == p[1].id, "and it says from where", a.lines[2].with);
        std::vector<Place> q = p;
        q[2].his = 3000;
        check(make(d, q, 25).lines[2].wants > a.lines[2].wants, "three times as many opposite: more", make(d, q, 25).lines[2].wants);
        q = p, q[2].ground = 250;
        check(make(d, q, 25).lines[2].wants < a.lines[2].wants, "behind works: fewer", make(d, q, 25).lines[2].wants);
        q = p, q[1].stays = 1000;
        check(make(d, q, 25).lines[1].wants == 1000, "whoever attacks, or has just come, is not taken: stay", make(d, q, 25).lines[1].wants);
    }
    {   // A front that is held gives; one that is not is not stripped for a lesser thing.
        const std::vector<Place> p{at(Kind::Home, 200, 100, 100), at(Kind::Front, 500, 1000, 1000), at(Kind::Watch, 300, 900, 0, 40)};
        const Plan a = make(d, p, 25);
        check(a.lines[1].wants >= 900, "a front that is barely held is not stripped for a border at peace: stay", a.lines[1].wants);
        std::vector<Place> q = p;
        q[1].here = 3000;
        check(make(d, q, 25).lines[2].wants >= 900, "one with three times what it needs gives", make(d, q, 25).lines[2].wants);
        q[2].likely = 50;
        check(make(d, q, 25).lines[2].wants <= 100, "but not against somebody who will hardly come", make(d, q, 25).lines[2].wants);
    }
    {   // The war is over in the east: a hundred divisions at home, and one enemy left.
        std::vector<Place> p{at(Kind::Home, 200, 200, 2500, 60), at(Kind::Front, 500, 2000, 900), at(Kind::Watch, 300, 2500, 0, 100)};
        p[1].ground = 200, p[2].likely = 80;
        const Plan a = make(d, p, 60, true);
        check(a.lines[1].wants > 2000, "nobody left to fight in the east: they go where the war is decided", a.lines[1].wants);
        check(a.lines[2].wants >= 100 && a.lines[2].wants <= 500, "and somebody watches the neighbour", a.lines[2].wants);
        check(a.lines[0].wants >= 200, "and somebody stays", a.lines[0].wants);
    }
    {   // An attack: what it would cost elsewhere.
        std::vector<Place> p{at(Kind::Home, 200, 100, 100), at(Kind::Front, 400, 800, 700), at(Kind::Front, 500, 1500, 1500, 100)};
        p[0].stays = 100;
        const Draw a = draw(d, p, 25, 1, 1500);
        check(a.can && a.bare >= 300 && a.from == p[2].id, "an attack that strips the other front costs it, tenths of points", a.bare);
        p[2].his = 400;
        const Draw b = draw(d, p, 25, 1, 1400);
        check(b.can && b.bare == 0, "one that takes whom nobody needs costs nothing", b.bare);
        check(!draw(d, p, 25, 1, 5000).can, "and what is not there cannot be brought", draw(d, p, 25, 1, 5000).has);
        p[1].takes = 1300;
        check(make(d, p, 25).lines[1].wants >= 1300 && make(d, p, 25).lines[1].task == Task::Prepare, "what is resolved gets what it takes", make(d, p, 25).lines[1].wants);
    }

    {   // A claim gathers whom nobody needs, and strips no front.
        std::vector<Place> p{at(Kind::Home, 200, 100, 900), at(Kind::Front, 450, 1000, 1000, 60), at(Kind::Watch, 320, 200, 0, 30)};
        p[2].likely = 100, p[2].wish = 500;
        const Plan a = make(d, p, 25);
        check(a.lines[2].wants >= 480 && a.lines[2].task == Task::Prepare && a.lines[1].wants >= 1000, "a claim gathers those whom nobody needs", a.lines[2].wants);
        p[0].here = 100;
        check(make(d, p, 25).lines[1].wants >= 1000 && make(d, p, 25).lines[2].wants <= 100, "and strips no front for it", make(d, p, 25).lines[2].wants);
    }

    // Any world: nobody is lost or made, nobody is taken who stays, no room is overfilled, a plan carried out is one that stands, and a small change turns nobody round.
    int lost = 0, taken = 0, over = 0, again = 0, stripped = 0, wrong = 0;
    int64_t went = 0, back = 0, first = 0;
    for (int k = 0; k < rounds; ++k) {
        std::vector<Place> p = world();
        const Doctrine& his = all[size_t(roll(int(all.size())))];
        const int32_t share = 25 + roll(50);
        const Plan a = make(his, p, share);
        lost += sum(a, true) != sum(a, false), first += a.moved;
        for (size_t i = 0; i < p.size(); ++i) {
            const Line& l = a.lines[i];
            taken += l.wants < std::min(p[i].stays, p[i].here), over += l.wants > p[i].here && l.wants > p[i].room + share;
            // Nobody has given while he was worth more there than anywhere he could have gone.
            if (l.wants < l.here) { int best = 0; for (size_t o = 0; o < p.size(); ++o) if (a.lines[o].wants > a.lines[o].here) best = std::max(best, std::max(worth(his, p[o], a.lines[o].wants - share), 600 * (p[o].takes > 0) + 150)); stripped += std::max(l.needs, p[i].wish) - l.wants >= share / 3 && p[i].wish == 0 && worth(his, p[i], l.wants) > best + kChange; }
            Names n;
            n.foe = "Germany", n.ally = p[i].kind == Kind::Abroad ? "France" : "", n.claim = p[i].wish > 0;
            const std::string t = because(l, n), u = turn(l, n);
            wrong += t.empty() || (t.find("is enough") != std::string::npos && l.ratio >= 88) || (t.find("could bring twice") != std::string::npos && (l.ratio < 170 || l.ratio > 245)) || (!u.empty() && u.back() != '.');
        }
        std::vector<Place> q = after(p, a);
        const Plan b = make(his, q, share);
        again += b.moved > 0;
        for (auto& o : q) o.his = o.his * (92 + roll(17)) / 100;
        const Plan c = make(his, q, share);
        went += a.moved;
        for (size_t i = 0; i < p.size(); ++i) if ((a.lines[i].wants - a.lines[i].here > 0) != (c.lines[i].wants - c.lines[i].here > 0)) back += std::min(std::abs(a.lines[i].wants - a.lines[i].here), std::abs(c.lines[i].wants - c.lines[i].here));
    }
    check(!lost, "worlds in which strength is lost or made", lost);
    check(!taken, "places that gave whom they could not", taken);
    check(!over, "places that got more than they have room for", over);
    check(stripped * 200 <= rounds, "places that gave more than it was worth", stripped);
    check(again * 50 <= rounds, "worlds of " + std::to_string(rounds) + " in which the plan that was carried out is changed at once", again);
    check(back * 50 <= went, "strength that is sent back when he is a little stronger or weaker, per cent of what went", went ? 100.0 * double(back) / double(went) : 0);
    check(!wrong, "sentences that say what the numbers do not", wrong);

    // Crimes of states are no aim, no means and no price here: the library and its data have no word for people under occupation, for what is taken from them, or for their labour.
    int bad = 0, files = 0;
    const std::filesystem::path root = std::filesystem::path(folder).parent_path().parent_path();
    std::vector<std::filesystem::path> texts{root / "src/campaign/supreme.cpp"};
    for (const auto& f : {root / "data/command", root / "src/command"}) if (std::filesystem::exists(f)) for (auto& e : std::filesystem::directory_iterator(f)) if (e.path().filename() != "test_command.cpp") texts.push_back(e.path());
    for (auto& path : texts) if (std::filesystem::exists(path)) {
        std::ifstream in(path);
        std::stringstream s;
        s << in.rdbuf(), ++files;
        std::string t = s.str();
        std::transform(t.begin(), t.end(), t.begin(), [](unsigned char c) { return char(std::tolower(c)); });
        for (const char* w : {"labour", "deport", "civilian", "population", "inhabitant", "grain", "harvest", "requisition", "hunger", "starv", "jew", "ghetto", "camp ", "camps", "reprisal", "hostage", "partisan", "occupied people", "slave", "deed"}) if (t.find(w) != std::string::npos) ++bad, printf("      %s: \"%s\"\n", path.c_str(), w);
    }
    check(files >= 4 && !bad, "words in its " + std::to_string(files) + " files that have no place in this sum", bad);
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
