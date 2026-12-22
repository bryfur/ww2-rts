#include "bridges.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace { constexpr uint8_t kBridgeKind = 18; }           // as in shaders/things.vert
static_assert(kBridgeKind == map::kThingKinds);

void Bridges::shutdown() {
    if (busy_.valid()) busy_.wait();
    if (gpu_) { gpu_->destroy(buffer_); for (auto& [_, b] : old_) gpu_->destroy(b); old_.clear(); }
}

void Bridges::prepare(double x, double y, double dist) {
    while (!old_.empty() && old_.front().first + 4 < gpu_->frame) gpu_->destroy(old_.front().second), old_.erase(old_.begin());
    if (busy_.valid()) {
        if (busy_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        now_ = busy_.get();
        if (buffer_.handle) old_.push_back({gpu_->frame, buffer_}), buffer_ = {};
        const size_t t = now_.things.size() * sizeof(map::Thing), v = now_.vertices.size() * sizeof(ShapeVertex);
        vertexAt_ = (t + 63) / 64 * 64;
        if (v) {
            buffer_ = gpu_->buffer(vertexAt_ + v, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
            std::memcpy(buffer_.map, now_.things.data(), t), std::memcpy(buffer_.map + vertexAt_, now_.vertices.data(), v);
        }
        now_.things = {}, now_.vertices = {};
    }
    const bool off = dist > 14000;
    const double reach = std::clamp(dist * 2.2, 1500.0, 14000.0);
    if (off || (now_.reach > 0 && std::hypot(x - now_.x, y - now_.y) < now_.reach * 0.25 && reach < now_.reach * 1.3 && reach > now_.reach * 0.4 && now_.changes == world_->bridgeChanges())) return;
    busy_ = std::async(std::launch::async, [world = world_, x, y, reach] {
        Built b;
        b.x = x, b.y = y, b.reach = reach, b.changes = world->bridgeChanges();
        auto all = world->bridges(x - reach, y - reach, x + reach, y + reach, reach > 7000 ? 25 : reach > 4000 ? 10 : 0);
        std::sort(all.begin(), all.end(), [&](auto& p, auto& q) { return std::hypot(p.x - x, p.y - y) - p.length * 20 < std::hypot(q.x - x, q.y - y) - q.length * 20; });
        for (auto& r : all) {
            if (b.vertices.size() > 900000) break;
            const auto first = uint32_t(b.vertices.size());
            makeBridge(r, b.vertices);
            b.items.push_back({r.x, r.y, r.length, first, uint32_t(b.vertices.size()) - first});
            b.things.push_back({0, 0, r.deck, 128, 0, uint8_t(r.id * 2654435761u >> 24), kBridgeKind});
        }
        // The great works, from further off than anything else: their smoke is seen across the country.
        for (auto& w : world->works) {
            if (std::hypot(w.x - x, w.y - y) > reach * 1.2) continue;
            const auto first = uint32_t(b.vertices.size());
            makeWork(w, [&](float u, float v) { return world->height(w.x + u, w.y + v); }, b.vertices);
            b.items.push_back({w.x, w.y, 420, first, uint32_t(b.vertices.size()) - first});
            b.things.push_back({0, 0, 0, 128, 0, uint8_t(map::mix32(int32_t(w.x), int32_t(w.y), 97) >> 24), kBridgeKind});
        }
        for (auto& f : world->bases) {
            if (f.port || std::hypot(f.x - x, f.y - y) > reach) continue;
            const auto first = uint32_t(b.vertices.size());
            makeAirfield(f, [&](float u, float v) { return world->height(f.x + u, f.y + v); }, b.vertices);
            b.items.push_back({f.x, f.y, 60, first, uint32_t(b.vertices.size()) - first});
            b.things.push_back({0, 0, 0, 128, 0, uint8_t(map::mix32(int32_t(f.x), int32_t(f.y), 98) >> 24), kBridgeKind});
        }
        return b;
    });
}

void Bridges::draw(VkPipelineLayout layout, VkDeviceAddress frame, double eyeX, double eyeY, float farthest) const {
    if (!buffer_.handle) return;
    for (uint32_t i = 0; i < now_.items.size(); ++i) {
        const Item& t = now_.items[i];
        const double d = std::hypot(t.x - eyeX, t.y - eyeY);
        if (d > farthest + t.size || d > 400 + t.size * 160) continue;          // small ones are gone sooner
        struct { VkDeviceAddress frame, things, mesh; float x, y, size, fade; } push{frame, buffer_.address, buffer_.address + vertexAt_, float(t.x - eyeX), float(t.y - eyeY), 0, 1};
        vkCmdPushConstants(gpu_->cmd, layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
        vkCmdDraw(gpu_->cmd, t.count, 1, t.first, i);
    }
}
