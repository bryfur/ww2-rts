// What a stroke of the pencil means: goal line or arrow, who gets which share, where the boundaries run. On a map of 100 by 60 squares of 8 km: ours in the west up to
// column 40, the enemy east of it, a gulf in the north of his land.
#include "stroke.hpp"
#include <cstdio>
using namespace ui;
static int bad = 0, done = 0;
static void check(bool yes, const char* what, double value = 0) { ++done, bad += !yes, printf("%s %-100s %.1f\n", yes ? "ok  " : "FAIL", what, value); }
constexpr double kM = 8000;
constexpr int W = 100, H = 60;
static Field field() {
    Field f;
    f.any = [](Spot s) { const int x = int(std::floor(s.x / kM)), y = int(std::floor(s.y / kM)); return x < 0 || y < 0 || x >= W || y >= H ? -1 : y * W + x; };
    auto sea = [](int c) { return c / W >= 50 && c % W >= 55; };
    f.square = [f, sea](Spot s) { const int c = f.any(s); return c >= 0 && !sea(c) ? c : -1; };
    f.middle = [](int c) { return Spot{(c % W + 0.5) * kM, (c / W + 0.5) * kM}; };
    f.enemy = [](int c) { return c % W >= 40 && c / W < 55; };
    f.free = [](int c) { return c / W < 55; };                  // north of it a neutral
    return f;
}
static bool within(const campaign::Directive& d, const Field& f, Spot p) {      // as Campaign::within has it: right of the left one, left of the right one
    auto side = [&](const std::vector<int32_t>& l) { const Spot a = f.middle(l[0]), b = f.middle(l[1]); return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); };
    return (d.left.size() < 2 || side(d.left) <= 0) && (d.right.size() < 2 || side(d.right) >= 0);
}
int main() {
    const Field f = field();
    auto land = [&](Spot s) { return f.square(s) >= 0; };
    const std::vector<Corps> three{{7, {300e3, 100e3}, 60e3, 4}, {3, {310e3, 300e3}, 60e3, 8}, {5, {305e3, 200e3}, 60e3, 4}};          // from south to north: 7, 5, 3
    {   // Each its share, in order, whichever way the hand goes.
        std::vector<Spot> up;
        for (int i = 0; i <= 40; ++i) up.push_back({480e3 + 10e3 * std::sin(i * 0.4), 80e3 + 6e3 * i});
        for (int turn = 0; turn < 2; ++turn) {
            const auto k = cut(up, three, land);
            const double all = length(up);
            check(k.size() == 3 && k[0].from == 0 && k[2].to == all && k[0].to == k[1].from && k[1].to == k[2].from, turn ? "drawn the other way it is the same: no gap, nothing twice" : "the pieces cover the line once and in order");
            const int first[2][3] = {{7, 5, 3}, {3, 5, 7}};
            check(k[0].hq == first[turn][0] && k[1].hq == first[turn][1] && k[2].hq == first[turn][2], "    each before its own troops: nobody crosses anybody");
            const double most = turn ? k[0].to - k[0].from : k[2].to - k[2].from;
            check(std::fabs(most / all - 0.5) < 0.02, "    eight divisions of sixteen get half of it, per cent", 100 * most / all);
            for (size_t i = 0; i < 3; ++i) {
                const Corps& who = *std::find_if(three.begin(), three.end(), [&](auto& c) { return c.hq == k[i].hq; });
                auto by = [&](int j) -> const Corps* { return j < 0 || j > 2 ? nullptr : &*std::find_if(three.begin(), three.end(), [&](auto& c) { return c.hq == k[size_t(j)].hq; }); };
                const Spot m = along(up, (k[i].from + k[i].to) / 2);
                const auto d = attack(up, k[i], who, flank(who, by(int(i) - 1), along(up, 0), m), flank(who, by(int(i) + 1), along(up, all), m), f);
                check(d.objective >= 0 && std::hypot(f.middle(d.objective).x - m.x, f.middle(d.objective).y - m.y) < 12e3, "    its goal is the middle of its piece, km off", std::hypot(f.middle(d.objective).x - m.x, f.middle(d.objective).y - m.y) / 1000);
                check(d.left.size() == 2 && d.right.size() == 2 && within(d, f, m) && within(d, f, who.at), "    and both it and its troops lie between its boundaries");
                for (int j : {-1, 1}) if (const Corps* o = by(int(i) + j)) check(!within(d, f, o->at), "    its neighbour's do not");
            }
            std::reverse(up.begin(), up.end());
        }
    }
    {   // One that doubles back, and one half over water.
        std::vector<Spot> back;
        for (int i = 0; i <= 20; ++i) back.push_back({450e3, 80e3 + 10e3 * i});
        for (int i = 0; i <= 8; ++i) back.push_back({470e3, 280e3 - 10e3 * i});
        const auto k = cut(back, three, land);
        double sum = 0;
        for (auto& q : k) sum += q.to - q.from;
        check(k.size() == 3 && std::fabs(sum - length(back)) < 1 && k[0].hq == 7 && k[2].hq == 3, "a line that doubles back is covered once as well");
        std::vector<Spot> wet{{480e3, 200e3}, {480e3, 460e3}};      // land up to 400 km, then the gulf
        const auto q = cut(wet, three, land);
        check(q.size() == 3 && q[1].to < 201e3 && std::fabs(q[0].to - 50e3) < 3e3, "over water nobody gets a share: the last begins after half the land, km", q[1].to / 1000);
        for (auto& e : q) { const auto d = attack(wet, e, three[0], three[0].at, three[0].at, f); check(d.objective >= 0 && land(f.middle(d.objective)), "    and every goal lies on land"); }
        const auto far = cut({{480e3, 420e3}, {480e3, 460e3}}, three, land);
        check(far.size() == 3 && attack({{480e3, 420e3}, {480e3, 460e3}}, far[1], three[0], three[0].at, three[0].at, f).objective < 0, "a line in the open sea is no goal");
    }
    {   // Goal line or arrow, before he lets go.
        check(meant(false, {{480e3, 100e3}, {480e3, 200e3}}, f) == Stroke::Goal, "begun in the enemy's land: a goal line");
        check(meant(false, {{300e3, 100e3}, {480e3, 200e3}}, f) == Stroke::Arrow, "begun on our own ground: an arrow");
        check(meant(false, {{480e3, 100e3}, {482e3, 100e3}}, f) == Stroke::Arrow && meant(true, {{480e3, 100e3}, {480e3, 200e3}}, f) == Stroke::Line, "a point is an arrow, and the other tool a line");
        std::vector<Spot> hook;
        for (int i = 0; i <= 20; ++i) hook.push_back({290e3 + 12e3 * i, 100e3});
        for (int i = 1; i <= 12; ++i) hook.push_back({530e3, 100e3 + 12e3 * i});
        const auto d = way(hook, f);
        bool turns = false;
        for (int32_t c : d.axis) turns |= std::hypot(f.middle(c).x - 530e3, f.middle(c).y - 100e3) < 16e3;
        check(d.objective >= 0 && std::hypot(f.middle(d.objective).x - 530e3, f.middle(d.objective).y - 244e3) < 12e3 && turns && d.axis.size() <= 3, "an arrow round a corner passes the corner, places on the way", double(d.axis.size()));
        for (int32_t c : d.axis) check(f.enemy(c), "    and names no place that is ours");
        check(way({{300e3, 100e3}, {480e3, 100e3}}, f).axis.empty() && way({{300e3, 100e3}, {480e3, 160e3}}, f).axis.empty(), "a straight one needs none");
        check(way({{100e3, 100e3}, {200e3, 100e3}}, f).objective < 0, "one that never leaves our land has no goal");
    }
    {   // A line of any shape.
        std::vector<Spot> river;
        for (int i = 0; i <= 60; ++i) river.push_back({250e3 + 40e3 * std::sin(i * 0.12), 60e3 + 5e3 * i});
        const auto k = cut(river, {three[0]}, land);
        const auto d = hold(river, k[0], f);
        double off = 0;
        for (int i = 0; i <= 60; ++i) {
            double best = 1e18;
            for (size_t j = 0; j + 1 < d.line.size(); ++j) for (int t = 0; t <= 20; ++t) { const Spot a = f.middle(d.line[j]), b = f.middle(d.line[j + 1]); best = std::min(best, std::hypot(a.x + (b.x - a.x) * t / 20 - river[size_t(i)].x, a.y + (b.y - a.y) * t / 20 - river[size_t(i)].y)); }
            off = std::max(off, best);
        }
        check(d.line.size() > 3 && d.line.size() < 20 && off < 14e3, "a line along a river keeps its bends, km off at most", off / 1000);
        std::vector<Spot> border;                               // along the neutral's border, now on this side of it and now on that
        for (int i = 0; i <= 40; ++i) border.push_back({60e3 + 5e3 * i, 440e3 + 9e3 * std::sin(i * 0.7)});
        const auto ours = ashore(border, f);
        const auto b = hold(ours, cut(ours, {three[0]}, land)[0], f);
        bool all = b.line.size() > 1;
        for (int32_t c : b.line) all &= f.free(c);
        check(all && std::fabs(f.middle(b.line.back()).x - f.middle(b.line.front()).x) > 180e3, "a line along a border slides on to our side and keeps its length, km", std::fabs(f.middle(b.line.back()).x - f.middle(b.line.front()).x) / 1000);
        const auto s = snap({{480e3, 100e3}, {484e3, 150e3}, {480e3, 200e3}}, {{478e3, 151e3}, {520e3, 150e3}}, 9e3);
        check(std::hypot(s[1].x - 478e3, s[1].y - 151e3) < 1 && std::hypot(s[0].x - 480e3, s[0].y - 100e3) < 1, "it goes through a town close by, and not through one far off");
    }
    printf("%d checks, %d failed\n", done, bad);
    return bad != 0;
}
