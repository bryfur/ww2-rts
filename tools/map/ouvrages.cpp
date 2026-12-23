// Sets the blocks of the Maginot line's works on the land of the map: writes data/map/ouvrages.tsv, in the columns of data/map/harbours.tsv, from data/oob/positions_forts_1940-05-10.tsv.
//   tools/dev/run bash -c 'B=/home/bryan/ww2-data/build-map; g++ -std=c++20 -O2 -Isrc -Isrc/map tools/map/ouvrages.cpp $B/libworldmap.a $B/libmaths.a -lzstd -o out/ouvrages && out/ouvrages /home/bryan/ww2-data/map44'
// Known: where each work was, to some 200 m, and its guns. By a rule of ours: how many blocks, which, and the place of each. Fighting blocks stand on high ground towards the enemy, some 60 m or
// more apart; the two entrances of a great work lie 450 to 900 m behind, lower, in a wood where there is one; rails and wire run before the blocks and leave the roads free.
#include "world.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
using namespace map;

struct Spot { double x, y; };
static World w;
static std::vector<std::string> split(const std::string& l) { std::vector<std::string> c(1); for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k; return c; }

static bool clear(double x, double y, double room, const std::vector<Line>& ways) {
    for (int k = 0; k < 9; ++k) { const Cover c = w.cover(x + (k % 3 - 1) * room, y + (k / 3 - 1) * room); if (c == Water || c == Built) return false; }
    for (auto& l : ways) for (size_t i = 0; i + 1 < l.size(); ++i) {
        const double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], dx = l.xy[2 * i + 2] - ax, dy = l.xy[2 * i + 3] - ay, m = dx * dx + dy * dy, t = m > 0 ? std::clamp(((x - ax) * dx + (y - ay) * dy) / m, 0.0, 1.0) : 0;
        if (std::hypot(x - ax - t * dx, y - ay - t * dy) < room + l.width / 2) return false;
    }
    return true;
}
static double steep(double x, double y) { return std::max(std::fabs(w.height(x + 20, y) - w.height(x - 20, y)), std::fabs(w.height(x, y + 20) - w.height(x, y - 20))) / 40; }

int main(int, char** v) {
    std::string e, d = v[1];
    if (!w.open(d + "/europe.map", d + "/europe.vec", e)) return puts(e.c_str()), 1;
    FILE* out = fopen("data/map/ouvrages.tsv", "w");
    fprintf(out, "# The works of the Maginot and Alpine lines, block by block, in the columns of harbours.tsv. Written by tools/map/ouvrages.cpp: the place of a work and its guns are known (data/oob/positions_forts_1940-05-10.tsv,\n"
                 "# from Wikipedia's tables), the place and number of its blocks, its rails and its wire are made up by a rule. turn: of the model's x axis; the enemy lies towards its +y.\nkind\tharbour\tmodel\tpoints\tturn\tlength\tdepth\tyear\tsource\n");
    std::ifstream f("data/oob/positions_forts_1940-05-10.tsv");
    int works = 0, blocks = 0, strips = 0, poor = 0;
    for (std::string l; std::getline(f, l);) {
        const auto c = split(l);
        if (c.size() < 12 || !c[0].starts_with("Ouvrage ")) continue;
        const std::string name = c[0].substr(8);
        const bool great = c[5] == "great";
        int guns75 = 0, guns135 = 0, guns81 = 0;
        for (const char* p = c[10].c_str(); *p;) { int n = 0, mm = 0; if (sscanf(p, "%d of %d", &n, &mm) == 2) (mm == 75 ? guns75 : mm == 135 ? guns135 : guns81) = n; while (*p && *p != ';') ++p; if (*p) ++p; }
        double cx, cy;
        project(std::atof(c[3].c_str()), std::atof(c[2].c_str()), cx, cy);
        // Where the enemy is: the land of another state within 30 km, near ones first.
        double ex = 0, ey = 0;
        const uint8_t home = w.owner[size_t((cy - kY0) / 1000) * w.ownerSide + size_t((cx - kX0) / 1000)];
        for (int j = -30; j <= 30; ++j) for (int i = -30; i <= 30; ++i) {
            const uint8_t o = w.owner[size_t((cy - kY0) / 1000 + j) * w.ownerSide + size_t((cx - kX0) / 1000 + i)];
            if (const double r2 = i * i + j * j; o && o != 255 && o != home && r2 <= 900 && r2 > 0) ex += i / (r2 * std::sqrt(r2)), ey += j / (r2 * std::sqrt(r2));
        }
        const double len = std::hypot(ex, ey);
        if (len <= 0) { printf("%s: no enemy near\n", name.c_str()); continue; }
        ex /= len, ey /= len;
        const double sx = ey, sy = -ex;                         // along the front, to the right hand of who looks at the enemy
        const float front = float(std::atan2(sy, sx));
        const auto ways = w.roads(cx - 1300, cy - 1300, cx + 1300, cy + 1300, RoadClass::Street);
        std::vector<Spot> taken;
        auto put = [&](const char* model, double x, double y, float turn, const char* note) {
            double lo, la;
            unproject(x, y, lo, la);
            fprintf(out, "single\t%s\t%s\t%.6f %.6f\t%.1f\t\t\t\t%s\n", name.c_str(), model, lo, la, turn * 57.29578, note);
        };
        // The best place by `worth` among those `from` to `to` metres towards the enemy and `side` to either hand.
        auto best = [&](double from, double to, double side0, double side1, double room, double apart, const std::function<double(double, double, double)>& worth, Spot& at) {
            double top = -1e9;
            for (double a = from; a <= to; a += 20) for (double b = side0; b <= side1; b += 20) {
                const double x = cx + ex * a + sx * b, y = cy + ey * a + sy * b;
                if (std::any_of(taken.begin(), taken.end(), [&](auto& t) { return std::hypot(t.x - x, t.y - y) < apart; })) continue;
                const double q = worth(x, y, a);
                if (q <= top || !clear(x, y, room, ways)) continue;
                top = q, at = {x, y};
            }
            return top > -1e8;
        };
        auto high = [&](double x, double y, double a) { return w.height(x, y) + a * 0.02 - 60 * std::max(0.0, steep(x, y) - 0.12) - (w.cover(x, y) == Tree ? 3 : 0); };
        std::vector<std::string> want;
        if (great) {
            const int turrets = std::max(1, guns75 / 4 + guns135 / 2), casemates = std::max(1, (guns75 - 2 * (guns75 / 4) + 2) / 3), mortars = guns81 / 2;
            for (int i = 0; i < std::min(4, turrets); ++i) want.push_back(i % 3 == 2 ? "MaginotTurretGun_2" : "MaginotTurretGun_1");
            for (int i = 0; i < std::min(3, casemates); ++i) want.push_back("MaginotCasemateGun_1");
            for (int i = 0; i < std::min(2, mortars); ++i) want.push_back("MaginotTurretGun_2");
            want.push_back("MaginotTurretMg_1"), want.push_back("MaginotCasemate_1"), want.push_back("MaginotCasemate_1"), want.push_back("MaginotCupola_1");
        } else want = {"MaginotTurretMg_1", "MaginotCasemate_1", "MaginotCupola_1"};
        const double wide = great ? 60.0 * double(want.size()) / 2 : 80;
        std::vector<Spot> fighting;
        for (auto& m : want) {
            Spot at{};
            if (!best(-120, 200, -wide, wide, 14, 60, high, at)) { ++poor; continue; }
            taken.push_back(at), fighting.push_back(at), ++blocks;
            const double side = (at.x - cx) * sx + (at.y - cy) * sy;
            // A gun casemate fires to the flank: its closed side is turned to the enemy, and a little away from the middle of the work.
            put(m.c_str(), at.x, at.y, m == "MaginotCasemateGun_1" ? front + (side > 0 ? 0.5f : -0.5f) : front, "a rule of ours");
        }
        if (great) for (const char* m : {"MaginotEntranceMen_1", "MaginotEntranceStores_1"}) {
            Spot at{};
            const double top = w.height(cx, cy);
            auto low = [&](double x, double y, double a) { const double s = steep(x, y); return -std::fabs(w.height(x, y) - (top - 25)) * 0.4 + (w.cover(x, y) == Tree ? 12 : 0) - 80 * std::fabs(s - 0.15) - std::fabs(a + 650) * 0.01; };
            if (!best(-900, -450, -300, 300, 18, 150, low, at)) { ++poor; continue; }
            taken.push_back(at), ++blocks;
            const double gx = w.height(at.x + 25, at.y) - w.height(at.x - 25, at.y), gy = w.height(at.x, at.y + 25) - w.height(at.x, at.y - 25);        // the door looks down the slope, or away from the enemy
            const bool slope = std::hypot(gx, gy) > 2;
            put(m, at.x, at.y, float(slope ? std::atan2(gy, gx) : std::atan2(ey, ex)) - 1.5707963f, "a rule of ours");
        }
        // Rails and wire: a line 90 m before the foremost blocks, as wide as the work and a little more.
        if (!fighting.empty()) {
            double lead = -1e9, s0 = 1e9, s1 = -1e9;
            for (auto& t : fighting) lead = std::max(lead, (t.x - cx) * ex + (t.y - cy) * ey), s0 = std::min(s0, (t.x - cx) * sx + (t.y - cy) * sy), s1 = std::max(s1, (t.x - cx) * sx + (t.y - cy) * sy);
            s0 -= 120, s1 += 120;
            const double mid = (s0 + s1) / 2, half = (s1 - s0) / 2;
            for (int belt = 0; belt < 2; ++belt) for (double b = s0; b < s1; b += 24) {
                auto at = [&](double q) { const double k = (q - mid) / half, a = lead + (belt ? 60 : 90) - 70 * k * k; return Spot{cx + ex * a + sx * q, cy + ey * a + sy * q}; };
                const Spot p = at(b), q = at(b + 24);
                const double x = (p.x + q.x) / 2, y = (p.y + q.y) / 2;
                if (w.cover(x, y) == Tree || steep(x, y) > 0.35 || !clear(x, y, 9, ways)) continue;
                put(belt ? "MaginotWire_1" : "MaginotRails_1", x, y, float(std::atan2(q.y - p.y, q.x - p.x)), "a rule of ours"), ++strips;
            }
        }
        ++works;
    }
    fclose(out);
    printf("%d works, %d blocks, %d pieces of rails and wire; %d blocks found no place\n", works, blocks, strips, poor);
}
