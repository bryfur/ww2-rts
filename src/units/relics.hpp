// What a fight leaves belongs to the place, not to the picture of one battle: when battles grow, move to other ground, come
// together or end, and when nobody looks for a while, the dead and the wrecks stay where they are on the map.
#pragma once
#include "field.hpp"

namespace units {

class Relics {
public:
    // A stand's picture is given up: what lies there is kept. `ids`: who its companies are (app::Stand::ids), may be empty.
    void bury(Field& f, int key, double ox, double oy, const std::vector<int32_t>& ids) {
        for (Fallen& o : f.fallen) {
            const auto c = size_t(o.company);
            dead_.push_back({ox + o.x, oy + o.y, o.company >= 0 && c < ids.size() ? ids[c] : -1, key, std::move(o)});
        }
        f.fallen.clear();
        if (dead_.size() > 40000) dead_.erase(dead_.begin(), dead_.end() - 30000);
    }
    // And another one takes over what lies on its ground, w by h metres.
    void adopt(Field& f, int key, double ox, double oy, double w, double h, const std::vector<int32_t>& ids, size_t companies) {
        auto on = [&](double x, double y) { return x >= ox && y >= oy && x < ox + w && y < oy + h; };
        std::erase_if(dead_, [&](Dead& d) {
            if (!on(d.x, d.y)) return false;
            Fallen& o = d.f;
            // Whose he was, if that company is here: a wreck may be mended, and is not counted twice.
            int whose = -1;
            if (d.id >= 0) { for (size_t i = 0; i < ids.size() && whose < 0; ++i) if (ids[i] == d.id) whose = int(i); }
            else if (d.key == key && size_t(o.company) < companies) whose = o.company;
            o.x = float(d.x - ox), o.y = float(d.y - oy), o.company = whose, o.item = -1, o.placed = -100, o.settled = false;
            f.fallen.push_back(std::move(o)), f.heir = true;
            return true;
        });
    }
    bool empty() const { return dead_.empty(); }
    void clear() { dead_.clear(); }

private:
    struct Dead { double x, y; int32_t id; int key; Fallen f; };
    std::vector<Dead> dead_;
};
}  // namespace units
