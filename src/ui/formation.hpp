// Where each of several companies goes when they are all sent to one point: fighting companies in front, machine guns
// and anti-tank guns behind them, batteries well back; each on the side it already is on, so that they do not cross.
#pragma once
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
struct Slot { int company; double x, y; };                      // metres

inline int line(const sim::Company& c) {
    switch (sim::types[c.type].branch) {
    case sim::Branch::Artillery: return 2;
    case sim::Branch::MachineGun: case sim::Branch::AntiTank: return 1;
    default: return 0;
    }
}
// The spacings are invented: a company holds about 240 m of front.
inline std::vector<Slot> formation(const sim::Battle& b, const std::vector<int>& who, double gx, double gy) {
    std::vector<Slot> out;
    if (who.size() == 1) return {{who[0], gx, gy}};
    double cx = 0, cy = 0, fx = 0, fy = 0;
    for (int i : who) { auto& c = b.companies[size_t(i)]; cx += c.x / 10.0, cy += c.y / 10.0, fx += c.faceX, fy += c.faceY; }
    cx /= double(who.size()), cy /= double(who.size());
    double dx = gx - cx, dy = gy - cy, l = std::hypot(dx, dy);
    if (l < 150) dx = fx, dy = fy, l = std::hypot(fx, fy);       // hardly moving: keep the front they have
    if (l < 1e-6) dx = 1, dy = 0, l = 1;
    dx /= l, dy /= l;
    double back = 0;
    for (int k = 0; k < 3; ++k) {
        std::vector<int> in;
        for (int i : who) if (line(b.companies[size_t(i)]) == k) in.push_back(i);
        if (in.empty()) continue;
        if (k == 2) back = std::max(back, 1200.0);              // guns fire over the others
        const size_t wide = in.size() <= 4 ? in.size() : size_t(std::ceil(std::sqrt(double(in.size()) * 2)));
        // Nearest to the goal go in the front row; within a row, order by side.
        auto ahead = [&](int i) { auto& c = b.companies[size_t(i)]; return c.x / 10.0 * dx + c.y / 10.0 * dy; };
        auto right = [&](int i) { auto& c = b.companies[size_t(i)]; return c.x / 10.0 * dy - c.y / 10.0 * dx; };
        std::stable_sort(in.begin(), in.end(), [&](int p, int q) { return ahead(p) > ahead(q); });
        for (size_t r = 0; r * wide < in.size(); ++r) {
            size_t n = std::min(wide, in.size() - r * wide);
            auto first = in.begin() + long(r * wide);
            std::stable_sort(first, first + long(n), [&](int p, int q) { return right(p) < right(q); });
            for (size_t c = 0; c < n; ++c) {
                double side = (double(c) - double(n - 1) / 2) * 260;
                out.push_back({first[long(c)], gx + dy * side - dx * back, gy - dx * side - dy * back});
            }
            back += 300;
        }
    }
    return out;
}
}  // namespace ui
