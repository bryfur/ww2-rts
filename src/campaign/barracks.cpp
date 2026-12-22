// Peace: the barracks of a garrison town, and a day in them. All of it follows from the town, the company and the calendar, so whoever looks in a year later, or loads a game, finds
// what he would have found if he had watched. How a barracks is laid out, who goes out when and for how long is ours; that a regiment of 1936 lay in one, two or three towns is not
// (data/oob/positions_1936-01-01.tsv). What stands in the yard and who works there: camp.cpp.
#include "deploy.hpp"
#include "calendar.hpp"
#include <algorithm>
#include <cmath>

namespace deploy {
using namespace campaign;
namespace {
constexpr double kPi = 3.14159265358979;
uint32_t mix(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
uint32_t mix(uint32_t a, uint32_t b, uint32_t c = 0) { return mix(mix(mix(a * 0x9e3779b1u + 7) ^ b * 0x85ebca77u) ^ c * 0xc2b2ae3du); }
double chance(uint32_t h) { return double(h >> 8) / 16777216.0; }
}  // namespace

// From the middle of the town outwards, each in a direction of its own, until the houses end; then the best ground about there. The more a town has, the further out.
Chart::Yard Chart::yard(double townX, double townY, int place) {
    const std::array<int, 3> key{int(std::lround(townX / 10)), int(std::lround(townY / 10)), place};
    {
        std::lock_guard lock(mutex_);
        if (auto it = yards_.find(key); it != yards_.end()) return it->second;
    }
    const uint32_t h = mix(uint32_t(key[0]), uint32_t(key[1]), 91);
    const double a = chance(h) * 2 * kPi + place * 2.399963, ux = std::cos(a), uy = std::sin(a);
    // How little a yard of some 260 by 200 metres suits a place: houses, woods, water and roads in it, and the slope of it.
    auto cost = [&](double x, double y, double turn, double enough) {
        const double c = std::cos(turn), s = std::sin(turn), z = height(x, y);
        double sum = cover(x, y) == sim::Open && !road(x, y) && !barred(x, y) ? 0 : 250;
        for (int i = -5; i <= 5 && sum < enough; ++i) for (int j = -4; j <= 4; ++j) {              // close enough that no road slips through
            const double px = x + c * i * 28 - s * j * 27, py = y + s * i * 28 + c * j * 27;
            const auto k = cover(px, py);
            sum += (k == sim::Open ? 0 : k == sim::Water ? 40 : 8) + (road(px, py) || barred(px, py) ? 30 : 0) + std::fabs(height(px, py) - z) * 0.6;
        }
        return sum;
    };
    double least = 1e18;
    Yard best{{townX, townY}, {1, 0}};
    int since = 0;
    for (double r = 350 + place / 8 * 320.0; r < 9000; r += 130) {
        for (int k = -2; k <= 2; ++k) {
            const double x = townX + ux * r - uy * k * 110, y = townY + uy * r + ux * k * 110;
            for (const double turn : {0.0, 0.5}) {
                const double facing = std::atan2(townY - y, townX - x) + turn, gate = cost(x, y, facing, least) + r / 90 + std::abs(k) * 2;
                if (gate >= least) continue;
                const Point g{x + std::cos(facing) * 125, y + std::sin(facing) * 125}, way = street(g.x, g.y, 400);
                const double c = gate + std::min(400.0, std::hypot(way.x - g.x, way.y - g.y)) / 12;      // a road should pass its gate
                if (c < least) least = c, best = {{x, y}, {std::cos(facing), std::sin(facing)}}, since = 0;
            }
        }
        if (least < 14 || (++since > 14 && least < 120)) break;
    }
    std::lock_guard lock(mutex_);
    return yards_.emplace(key, best).first->second;
}

Point before(const Chart::Yard& y, int n) {                     // data/map/barracks.tsv keeps some room before each company's house free, and there are four
    const double forward = n / 2 % 2 ? -42 : 38, left = (n % 2 ? -1 : 1) * (56.0 - n / 4 % 2 * 14);
    return {y.at.x + y.ahead.x * forward - y.ahead.y * left, y.at.y + y.ahead.y * forward + y.ahead.x * left};
}

// The day: up at six, out from a quarter past seven, back for dinner or by half past four, on Saturdays by noon; nobody on Sundays and holidays. From November to February most of a class of recruits
// that came in autumn is on the square and learns to stand and shoot, a quarter of the companies marches out; from March on, half of them. Out there they practise the attack.
void Division::routine(int minute) {
    const int day = minute >= 0 ? minute / 1440 : -((1439 - minute) / 1440), m = minute - day * 1440;
    if (outDay_ != day) {
        outDay_ = day, outings_.assign(now_.size(), {});
        const calendar::Date d = calendar::dateOf(day);
        const int week = ((day + 2) % 7 + 7) % 7;               // Monday is 0: 1 January 1936 was a Wednesday
        const bool rests = week == 6 || (d.month == 1 && d.day == 1) || (d.month == 5 && d.day == 1) || (d.month == 12 && d.day >= 24 && d.day <= 27), young = d.month >= 11 || d.month <= 2;
        uint32_t who = 2166136261u;
        for (unsigned char k : unit_.id) who = (who ^ k) * 16777619u;
        for (size_t i = 0; i < now_.size() && !rests; ++i) {
            const int q = roll_.lodges[size_t(roll_.companies[i].group)];
            const Group::Job job = roll_.groups[size_t(roll_.companies[i].group)].job;
            const uint32_t h = mix(who, uint32_t(i), 17);
            if (q < 0 || !roll_.companies[i].fights || int(mix(h, uint32_t(day)) % 100) >= (young ? 25 : 50)) continue;
            const auto& w = roll_.quarters[size_t(q)];
            const Chart::Yard y = chart_.yard(w.x, w.y, w.place);
            const double a = std::atan2(-y.ahead.y, -y.ahead.x) + (chance(mix(h, uint32_t(day % 3), 5)) - 0.5) * 2, r = (job == Group::Tanks || job == Group::Guns ? 2600 : 1700) + 900 * chance(mix(h, uint32_t(day % 3), 6));
            const Point to = chart_.dry(y.at.x + std::cos(a) * r, y.at.y + std::sin(a) * r, 900, true);
            Outing& o = outings_[i];
            o.way = chart_.way(home_[i], to), o.leave = 435 + int(h % 10) * 9;
            const int walk = int(o.way->length() / roll_.companies[i].pace) + 1;
            o.back = std::max(week == 5 ? 720 - walk : mix(h, uint32_t(day), 3) & 1 ? 720 - walk : 990 - walk, o.leave + walk + 40);
        }
    }
    minute_ = minute;
    for (size_t i = 0; i < now_.size(); ++i) {
        Body& b = now_[i];
        const int q = roll_.lodges[size_t(roll_.companies[i].group)];
        b = {b.at, b.face, q >= 0 && roll_.companies[i].fights, false, true, false, 0, false, -1};
        if (q < 0) continue;
        const Outing& o = outings_[i];
        const Point home = home_[i];
        b.at = home, b.face = faces_[i], walk_[i] = {};
        if (o.leave < 0 || m < o.leave - 12) continue;
        const double pace = roll_.companies[i].pace, long_ = o.way->length();
        const double gone = (m - o.leave) * pace, left = (m - o.back) * pace;
        if (left >= long_ + 5 * pace) continue;                 // in again
        b.out = 1;
        if (m < o.leave || left >= long_) continue;             // falls in before its house, and falls out
        b.settled = false;
        if (left > 0) { b.at = o.way->point(long_ - left, &b.face), b.face = {-b.face.x, -b.face.y}, b.moving = b.column = true; continue; }
        if (gone < long_) { b.at = o.way->point(gone, &b.face), b.moving = b.column = true; walk_[i] = {o.way, gone, 0, 0, false}; continue; }
        // Out there: forward in open order by bounds, a word from the captain, back again, forty minutes a time.
        Point ahead;
        const Point field = o.way->point(long_, &ahead);
        const int t = (m - o.leave - int(long_ / pace)) % 40;
        const double s = std::min(t < 3 ? 0.0 : t < 13 ? (t - 3) * 26.0 : t < 24 ? 260.0 : t < 34 ? 260 - (t - 24) * 26.0 : 0.0, (o.back - m) * 26.0);      // and at the end they come together where the road begins
        b.at = {field.x + ahead.x * s, field.y + ahead.y * s}, b.face = t >= 24 && t < 34 ? Point{-ahead.x, -ahead.y} : ahead, b.moving = (t >= 3 && t < 13) || (t >= 24 && t < 34) || (s > 0 && (o.back - m) * 26 < 260), b.drill = t < 24;
    }
}
}  // namespace deploy
