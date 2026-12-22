// Where things have stood, driven or dug lately: what grows there is flat or gone (src/render/cover.cpp). Whoever draws such a thing within
// kNear of the eye says so with press(), as often as he likes. Kept while the game runs, not saved; it changes nothing but the picture.
#pragma once
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace render {
class Trodden {
public:
    static constexpr double kSquare = 12.5;                     // cells of half a metre in squares of cover.cpp
    static constexpr int kSide = 25;
    static constexpr float kNear = 150;
    enum How { Flat, Gone };                                    // under wheels and boots; dug up, burnt, or a wreck stands there
    struct Square { std::bitset<kSide * kSide> is[2]; uint32_t changes = 0; uint64_t used = 0; };

    // A strip about (x, y), map metres: `half` to either side of it and `ahead` before and behind, its head pointing `dir`, radians from east.
    void press(double x, double y, float half, float ahead, float dir, How how) {
        const float c = std::cos(dir), s = std::sin(dir), r = ahead + half + 0.36f;
        const auto cell = [](double v) { return int64_t(std::floor(v * (kSide / kSquare))); };
        for (int64_t j = cell(y - r); j <= cell(y + r); ++j) for (int64_t i = cell(x - r); i <= cell(x + r); ++i) {
            const auto dx = float((double(i) + 0.5) * (kSquare / kSide) - x), dy = float((double(j) + 0.5) * (kSquare / kSide) - y);
            const float along = std::max(0.0f, std::fabs(dx * c + dy * s) - ahead), aside = dy * c - dx * s;
            if (along * along + aside * aside > (half + 0.08f) * (half + 0.08f)) continue;
            const int64_t I = i >= 0 ? i / kSide : -((kSide - 1 - i) / kSide), J = j >= 0 ? j / kSide : -((kSide - 1 - j) / kSide);
            Square& q = squares_[key(I, J)];
            const auto bit = size_t((j - J * kSide) * kSide + i - I * kSide);
            q.used = ++now_;
            if (!q.is[how][bit]) q.is[how][bit] = true, ++q.changes;
        }
        if (squares_.size() > kMost) {                          // the older half goes
            for (auto it = squares_.begin(); it != squares_.end();) it = it->second.used < half_ ? squares_.erase(it) : std::next(it);
            half_ = now_;
        }
    }
    void clear() { squares_.clear(); }                          // another war
    const Square* at(int64_t i, int64_t j) const { const auto it = squares_.find(key(i, j)); return it == squares_.end() ? nullptr : &it->second; }

private:
    static constexpr size_t kMost = 30000;                      // 5 MB
    static uint64_t key(int64_t i, int64_t j) { return uint64_t(uint32_t(int32_t(i))) << 32 | uint32_t(int32_t(j)); }
    std::unordered_map<uint64_t, Square> squares_;
    uint64_t now_ = 0, half_ = 0;
};
}  // namespace render
