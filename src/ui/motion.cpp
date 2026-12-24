// Movement of papers and pencil: short, quiet, and never in the way. A paper answers from the first moment where it will lie.
#include "ui.hpp"
#include <cmath>

namespace ui {
constexpr double kIn = 0.20, kOut = 0.13, kStroke = 0.45;       // seconds. To be tuned

// Where a paper comes from: those at the left edge from the left, orders and diary from the right, slips from above, all that
// lies in the middle from below. By the numbers the papers have for their grain.
Ui::Laid Ui::lay(Paint& p, int id) {
    float dx = 0, dy = 0;
    switch (id) {
    case 2: case 3: case 4: dx = -30; break;
    case 5: case 6: case 7: case 9: case 19: dx = 30; break;
    case 11: case 20: dy = -22; break;
    case 60: case 61: case 62: case 63: case 64: case 65: case 68: case 69: case 70: case 71: case 72: case 73: dx = 30; break;       // one for each country and start: the last goes as the next comes
    default: dy = 22; break;
    }
    return Laid{*this, p, id, dx * p.s, dy * p.s, p.t.size()};
}
Ui::Laid::~Laid() {
    Lain& k = ui.lain_[id];
    if (k.frame < ui.frame_ - 1) k.born = ui.time_;
    if (k.frame == ui.frame_) return;                           // two sheets of one paper: the first has moved them both
    k.frame = ui.frame_, k.gone = -1, k.dx = dx, k.dy = dy;
    if (!ui.moves_) { k.last.clear(); return; }
    k.last = p.t.piece(from);
    const double t = std::min(1.0, (ui.time_ - k.born) / kIn);
    if (t < 1) { const float left = float(std::pow(1 - t, 3)); p.t.shift(from, dx * left, dy * left, float(std::min(1.0, t * 1.6))); }
}
void Ui::leaving(Paint& p) {
    for (auto it = lain_.begin(); it != lain_.end();) {
        Lain& k = it->second;
        if (k.frame == frame_) { ++it; continue; }
        if (k.gone < 0) k.gone = time_;
        const double t = (time_ - k.gone) / kOut;
        if (t >= 1 || !moves_ || k.last.empty()) { it = lain_.erase(it); continue; }
        p.t.add(k.last, k.dx * float(t * t), k.dy * float(t * t), float(1 - t));
        ++it;
    }
}
float Ui::pencilled(const std::string& what) {
    auto [it, fresh] = strokes_.try_emplace(what, time_, frame_);
    if (!fresh && it->second.second < frame_ - 1) it->second.first = time_;
    it->second.second = frame_;
    if (strokes_.size() > 200) std::erase_if(strokes_, [&](auto& k) { return k.second.second < frame_ - 1; });
    if (!moves_) return 1;
    const double t = std::min(1.0, (time_ - it->second.first) / kStroke);
    return float(t * t * (3 - 2 * t));
}
}  // namespace ui
