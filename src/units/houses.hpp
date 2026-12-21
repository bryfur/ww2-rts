// Where the houses are, so that nobody drives or stands inside one. Read from the map in the background, a tile at a time.
#pragma once
#include "map/world.hpp"
#include <cmath>
#include <future>
#include <unordered_map>

namespace units {
class Houses {
public:
    ~Houses() { if (busy_.valid()) busy_.wait(); }
    // Ask for the houses around a place on the map; they come some frames later.
    void want(map::World& world, double x, double y) {
        if (busy_.valid()) {
            if (busy_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
            for (auto& p : busy_.get()) cells_[cell(p.first, p.second)].push_back(p);
        }
        const double size = map::tileSize(map::kThings);
        for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
            const auto tx = int64_t(std::floor((x - map::kX0) / size)) + i, ty = int64_t(std::floor((y - map::kY0) / size)) + j;
            if (tx < 0 || ty < 0 || tx >= (1 << map::kThings) || ty >= (1 << map::kThings) || !asked_.try_emplace(tx << 32 | ty, true).second) continue;
            busy_ = std::async(std::launch::async, [&world, tx, ty, size] {
                auto t = std::make_unique<map::Tile>();
                world.load(map::kThings, uint32_t(tx), uint32_t(ty), *t);
                std::vector<std::pair<double, double>> out;
                for (auto& h : t->things) if (h.kind == map::House) out.push_back({map::kX0 + (double(tx) + h.x / 65535.0) * size, map::kY0 + (double(ty) + h.y / 65535.0) * size});
                return out;
            });
            return;
        }
    }
    // Steps round a house, always on the side it is on already.
    void aside(double ox, double oy, float& x, float& y, float heading) const {
        constexpr float R = 9.5f;
        const double wx = ox + x, wy = oy + y;
        for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
            auto it = cells_.find(cell(wx + i * kCell, wy + j * kCell));
            if (it == cells_.end()) continue;
            for (auto& h : it->second) {
                const auto dx = float(ox + x - h.first), dy = float(oy + y - h.second);
                if (dx * dx + dy * dy >= R * R) continue;
                const float c = std::cos(heading), s = std::sin(heading), along = dx * c + dy * s, off = -dx * s + dy * c;
                const float to = std::sqrt(R * R - along * along) * (off < 0 ? -1.0f : 1.0f) - off;
                x -= s * to, y += c * to;
            }
        }
    }
private:
    static constexpr double kCell = 24;
    static int64_t cell(double x, double y) { return int64_t(std::floor(x / kCell)) << 32 ^ (int64_t(std::floor(y / kCell)) & 0xffffffff); }
    std::unordered_map<int64_t, bool> asked_;
    std::unordered_map<int64_t, std::vector<std::pair<double, double>>> cells_;
    std::future<std::vector<std::pair<double, double>>> busy_;
};
}  // namespace units
