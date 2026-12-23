// A player at the table, no cleverer than a man who has looked for a minute: he takes the command, brings everybody he has against one place, lays his guns on it first, sends the next when it
// is taken and does not wait three hours in between. He sees what the interface shows him and gives orders as it does, with its delays (Game::planDelay). For asking whether it matters who leads.
#pragma once
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace scenario {
struct Hand {
    struct Point { float x, y; };
    int hq = -1, look = 0;
    void begin(sim::Battle& b, int index) { hq = index, look = b.tick + 2, b.take(index, true); }
    void play(sim::Battle& b) {                                 // before every minute
        if (hq < 0 || b.tick < look) return;
        look = b.tick + 10;
        const sim::Headquarters& h = b.headquarters[size_t(hq)];
        struct Man { int n; float x, y; bool tanks; };
        std::vector<Man> all;
        float cx = 0, cy = 0;
        for (int n : h.battalions) {
            const sim::Battalion& m = b.battalions[size_t(n)];
            int count[16] = {}, fit = 0;
            float x = 0, y = 0;
            for (int i : m.companies) if (const auto& c = b.companies[size_t(i)]; !c.gone()) {
                ++count[int(sim::types[c.type].branch)];
                if (fights(c) && c.cohesion > 650) x += float(c.x) / 10, y += float(c.y) / 10, ++fit;
            }
            const auto kind = sim::Branch(std::max_element(count, count + 16) - count);
            const bool tanks = kind == sim::Branch::Tank, foot = kind == sim::Branch::Rifle || kind == sim::Branch::MotorRifle || kind == sim::Branch::Cavalry;
            if (fit < 2 || !(tanks || foot) || busy(b, m)) continue;
            all.push_back({n, x / float(fit), y / float(fit), tanks}), cx += x / float(fit), cy += y / float(fit);
        }
        if (all.empty()) return;
        cx /= float(all.size()), cy /= float(all.size());
        const float gx = float(h.goalX), gy = float(h.goalY);
        std::vector<Point> foes;
        for (const auto& c : b.companies) if (c.side != h.side && !c.gone() && c.knownTick >= 0 && b.tick - c.knownTick < 90) foes.push_back({float(c.knownX) / 10, float(c.knownY) / 10});
        const bool holds = h.mission != sim::Mission::Attack;
        const Point* mark = nullptr;
        float least = holds ? 1800.0f : 9000.0f;                // who holds goes only at one who has come in or stands at the door
        for (auto& f : foes) {
            const float d = holds ? std::hypot(f.x - gx, f.y - gy) : 0.5f * std::hypot(f.x - gx, f.y - gy) + std::hypot(f.x - cx, f.y - cy);
            if (d < least) least = d, mark = &f;
        }
        if (!mark) {
            if (holds || std::hypot(gx - cx, gy - cy) < 900) return;
            const float l = std::hypot(gx - cx, gy - cy) + 1, ux = (gx - cx) / l, uy = (gy - cy) / l;
            int k = 0;
            for (auto& m : all) {
                const auto& n = b.battalions[size_t(m.n)];
                const float side = k % 2 ? 450.0f : -450.0f, back = 600.0f * float(k / 2);
                ++k;
                if (n.held && n.task >= 0 && size_t(n.task) < n.plan.size() && n.plan[size_t(n.task)].go) continue;       // on its way
                b.replan(m.n, {{b.tick + 25, sim::Mission::Reserve, int32_t(gx - ux * back + uy * side), int32_t(gy - uy * back - ux * side), 0, 0, 800, 0, true}}, {}, 25);
            }
            return;
        }
        const float tx = mark->x, ty = mark->y, l = std::hypot(tx - cx, ty - cy) + 1, ux = (tx - cx) / l, uy = (ty - cy) / l;
        std::erase_if(all, [&](const Man& m) { return std::hypot(m.x - tx, m.y - ty) > (holds ? 4000.0f : 6000.0f); });
        if (holds && all.size() > 2) std::sort(all.begin(), all.end(), [&](const Man& p, const Man& q) { const float d = std::hypot(p.x - tx, p.y - ty), e = std::hypot(q.x - tx, q.y - ty); return d != e ? d < e : p.n < q.n; }), all.resize(2);
        if (all.empty()) return;
        std::sort(all.begin(), all.end(), [&](const Man& p, const Man& q) { const float d = -(p.x - cx) * uy + (p.y - cy) * ux, e = -(q.x - cx) * uy + (q.y - cy) * ux; return d != e ? d < e : p.n < q.n; });
        float way = 0;
        for (auto& m : all) way = std::max(way, std::hypot(m.x - (tx - ux * 1200), m.y - (ty - uy * 1200)) / (m.tanks ? 140.0f : 75.0f));
        const int T = b.tick + 25 + int(way) + 15, dusk = b.weather.dusk;
        if (T % 1440 > dusk - 45 || T % 1440 < b.weather.dawn - 10) return;
        int men = 0, k = 0;
        for (auto& m : all) men += !m.tanks;
        for (auto& m : all) {
            const int abreast = std::min(3, std::max(1, men)), row = m.tanks ? 0 : k / abreast;
            const float side = m.tanks ? 0 : (float(k % abreast) - float(abreast - 1) / 2) * 550;
            if (!m.tanks) ++k;
            const auto at = [&](float back, float s) { return std::pair<int32_t, int32_t>{int32_t(tx - ux * back - uy * s), int32_t(ty - uy * back + ux * s)}; };
            const auto [x, y] = at(0, side);
            const auto [fx, fy] = at(1200 + 500 * float(row), side);
            const int s = T + (m.tanks ? 10 : row * 25);
            b.replan(m.n, {{s, sim::Mission::Attack, x, y, fx, fy, m.tanks ? 1200 : 700, s + 120, false, -1, 0, true}}, {}, 25);
        }
        std::erase_if(b.fires, [&](const sim::FireTask& f) { return f.side == h.side; });
        for (auto& f : foes) if (std::hypot(f.x - tx, f.y - ty) < 900) b.fires.push_back({h.side, T - 15, T + 15, int32_t(f.x), int32_t(f.y)});
    }
    static bool fights(const sim::Company& c) { return c.state == sim::State::Ready || c.state == sim::State::Stalled; }
private:
    static bool busy(const sim::Battle& b, const sim::Battalion& m) {
        if (m.arrives >= 0) return true;
        if (!m.held || (m.task < 0 && m.plan.empty())) return false;
        if (size_t(m.task + 1) < m.plan.size()) return true;
        const sim::Task& t = m.plan[size_t(std::max(0, m.task))];
        return t.mission == sim::Mission::Attack && (m.phase < 3 || b.tick < std::min(t.end, m.since)) && b.tick < t.end + 40 && m.phase != 4;
    }
};
}  // namespace scenario
