#include "labels.hpp"

namespace {
uint32_t fade(uint32_t c, float a) { return (c & 0xffffff) | uint32_t(float(c >> 24) * a) << 24; }
std::string capitals(const std::string& s) {                    // country names are plain ASCII
    std::string o = s;
    for (char& c : o) if (c >= 'a' && c <= 'z') c = char(c - 32);
    return o;
}
// How far away (metres) a place of each rank is still named. Small ranks are great cities.
float farthest(const map::Place& p) {
    static const float far[14] = {5.5e6f, 3.6e6f, 2.8e6f, 1.9e6f, 1.35e6f, 1.0e6f, 7.6e5f, 5.8e5f, 4.4e5f, 3.0e5f, 1.7e5f, 1.0e5f, 6.0e4f, 3.0e4f};
    return p.capital ? 6.5e6f : far[std::min<int>(p.rank, 13)];
}
}  // namespace

bool Labels::take(Rect r) {
    for (auto& t : taken_) if (r.x0 < t.x1 && t.x0 < r.x1 && r.y0 < t.y1 && t.y0 < r.y1) return false;
    taken_.push_back(r);
    return true;
}

void Labels::draw(Text& text, const Terrain& terrain, const Camera& cam, float w, float h, float dt) {
    taken_.clear();
    const float step = std::min(1.0f, dt * 5), aspect = w / h;
    double ex, ey, ez;
    cam.eye(ex, ey, ez);
    const auto& m = terrain.frame.viewProj.m;
    auto project = [&](double x, double y, float& sx, float& sy) {
        float p[3] = {float(x - ex), float(y - ey), float(cam.ground - ez)};
        if (cam.dist < 150000) p[2] = terrain.groundAt(x, y) * terrain.frame.exag - float(ez);
        float cx = m[0] * p[0] + m[4] * p[1] + m[8] * p[2], cy = m[1] * p[0] + m[5] * p[1] + m[9] * p[2], cw = m[3] * p[0] + m[7] * p[1] + m[11] * p[2];
        if (cw <= 0) return 0.0f;
        sx = (cx / cw * 0.5f + 0.5f) * w, sy = (cy / cw * 0.5f + 0.5f) * h;
        return sx > -200 && sx < w + 200 && sy > -50 && sy < h + 50 ? cw : 0.0f;
    };
    const float scale = std::max(1.0f, h / 1080);

    // Places. The list is sorted by importance, so the first to claim a spot keeps it.
    double reach = 0;
    {                                                           // half the width of the view, for a quick cut
        double x, y;
        for (double a : {-1.0, 1.0}) for (double b : {-1.0, 1.0})
            reach = std::max(reach, cam.pick(a, b, aspect, x, y) ? std::hypot(x - cam.x, y - cam.y) : cam.dist * 8);
    }
    static std::vector<uint32_t> next;
    next.clear();
    int shown = 0;
    auto consider = [&](uint32_t i) {
        auto& p = world_->places[i];
        float far = farthest(p), sx = 0, sy = 0, want = 0, d = 0;
        bool close = std::fabs(p.x - cam.x) < reach && std::fabs(p.y - cam.y) < reach;
        if (close && (d = project(p.x, p.y, sx, sy)) > 0) {
            Text::Style st;
            int grade = p.capital || p.rank <= 2 ? 3 : p.rank <= 6 ? 2 : p.rank <= 10 ? 1 : 0;
            st.size = (grade == 3 ? 17.0f : grade == 2 ? 15.0f : grade == 1 ? 14.0f : 13.0f) * scale;
            float r = (grade == 3 ? 4.6f : grade == 2 ? 3.8f : 3.0f) * scale, tw = text.width(p.name, st);
            if (d < far && shown < 260) {
                Rect box{sx - r - 3, sy - st.size * 0.8f, sx + r + 5 + tw + 4, sy + st.size * 0.6f};
                if (take(box)) want = 1, ++shown;
            }
            float& a = place_[i];
            a += std::clamp(want - a, -step, step);
            if (a > 0.01f) {
                text.disc(sx, sy, r, fade(p.capital ? 0xff2222b0u : 0xff201c1au, a), fade(0xe0f0f4f6u, a));
                st.colour = fade(0xff16120fu, a), st.halo = fade(0xc8ecf2f5u, a);
                text.add(sx + r + 4 * scale, sy + st.size * 0.36f, p.name, st);
            }
        } else place_[i] = 0;
        if (place_[i] > 0) next.push_back(i);
    };
    // First the great cities, then the countries, then everything important enough for this height.
    uint32_t end = 0, great = 0;
    for (; end < world_->places.size(); ++end)
        if (farthest(world_->places[end]) < cam.dist * 0.25) break;
    while (great < end && (world_->places[great].capital || world_->places[great].rank == 0)) ++great;
    for (uint32_t i = 0; i < great; ++i) consider(i);

    // Countries, from high up.
    float up = std::clamp(float((std::log10(cam.dist) - 5.75) / 0.2), 0.0f, 1.0f);
    for (size_t i = 0; i < world_->countries.size(); ++i) {
        auto& c = world_->countries[i];
        float sx = 0, sy = 0, want = 0, d = up > 0 ? project(c.x, c.y, sx, sy) : 0;
        Text::Style st;
        std::string n;
        if (d > 0) {
            float px = c.reach / d / terrain.frame.pixel;       // radius of the land on screen
            n = capitals(c.name);
            st.size = std::clamp(px * 0.20f, 0.0f, 34.0f * scale), st.spacing = 0.22f;
            float tw = text.width(n, st);
            if (tw > px * 2.1f) st.size *= px * 2.1f / tw, tw = px * 2.1f;
            if (st.size >= 10.5f * scale) {
                sx -= tw / 2;
                for (float dy : {0.0f, -1.6f, 1.6f, -3.0f, 3.0f}) {          // step aside for a city
                    float y = sy + dy * std::max(st.size, 16 * scale);
                    if (want == 0 && take({sx - 6, y - st.size * 0.6f, sx + tw + 6, y + st.size * 0.6f})) want = up, landShift_[i] = dy;
                }
            }
        }
        land_[i] += std::clamp(want - land_[i], -step, step);
        if (d > 0 && land_[i] > 0.01f && st.size > 6) {
            st.colour = fade(0xe0201c1au, land_[i]), st.halo = fade(0x58e8f0f4u, land_[i]);
            text.add(sx, sy + landShift_[i] * std::max(st.size, 16 * scale) + st.size * 0.35f, n, st);
        }
    }

    for (uint32_t i = great; i < end; ++i) consider(i);
    for (uint32_t i : live_) if (i >= end) consider(i);         // still fading out
    live_ = next;
}
