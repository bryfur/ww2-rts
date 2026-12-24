#include "paint.hpp"
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <utility>

namespace ui {
std::string say(const char* f, ...) {
    char b[256];
    va_list a;
    va_start(a, f), vsnprintf(b, sizeof b, f, a), va_end(a);
    return b;
}
void chop(std::string& s) {
    while (!s.empty()) { const char c = s.back(); s.pop_back(); if ((c & 0xc0) != 0x80) return; }
}
std::string clock(double m) { int t = int(m); return say("%02d:%02d", t / 60 % 24, t % 60); }

std::vector<app::Game::Target>* Paint::said = nullptr;
static float put(Text& t, float x, float y, std::string_view w, const Text::Style& st, Align a) {
    float n = t.width(w, st);
    t.add(a == Left ? x : a == Centre ? x - n / 2 : x - n, y, w, st);
    if (Paint::said) Paint::said->push_back({std::string(w), a == Left ? x : a == Centre ? x - n / 2 : x - n, y});
    return n;
}
float Paint::type(float x, float y, std::string_view w, float size, uint32_t c, Align a, uint32_t halo) { return put(t, x, y, w, {size * s, c, halo, 0, Text::Typewriter}, a); }
float Paint::sign(float x, float y, std::string_view w, float size, uint32_t c, Align a, uint32_t halo) { return put(t, x, y, w, {size * s, c, halo, 0.012f, Text::Sign}, a); }

// Capitals only; letters that would gape beside one another stand closer.
static std::string capitals(std::string_view w) {
    std::string o;
    for (size_t i = 0; i < w.size(); ++i) {
        const unsigned char a = (unsigned char)w[i];
        if (a < 0x80) { o += a >= 'a' && a <= 'z' ? char(a - 32) : char(a); continue; }
        if ((a & 0xE0) != 0xC0 || i + 1 >= w.size()) { o += char(a); continue; }           // three bytes: quotation marks, dashes
        uint32_t c = uint32_t(a & 0x1F) << 6 | uint32_t(w[++i] & 0x3F);
        if (c == 0xDF) { o += "SS"; continue; }
        if (c >= 0xE0 && c <= 0xFE && c != 0xF7) c -= 0x20;
        else if (c == 0xFF) c = 0x178;
        else if (c == 0x131) c = 'I';
        else if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) c += c & 1 ? 0 : 0xFFFFFFFF;        // here the capitals are the odd ones
        else if ((c >= 0x100 && c <= 0x177 && c != 0x138) || (c >= 0x218 && c <= 0x21B)) c &= ~1u;
        if (c < 0x80) o += char(c); else o += char(0xC0 | c >> 6), o += char(0x80 | (c & 0x3F));
    }
    return o;
}
// Whether the headline letters have all of it: Greek and Cyrillic they have not.
static bool cut(const Text& t, std::string_view w) {
    const std::string o = capitals(w);
    for (size_t i = 0; i < o.size();) {
        const unsigned char a = (unsigned char)o[i];
        const int n = a < 0x80 ? 1 : a < 0xE0 ? 2 : a < 0xF0 ? 3 : 4;
        uint32_t c = n == 1 ? a : a & (0x7F >> n);
        for (int k = 1; k < n && i + size_t(k) < o.size(); ++k) c = c << 6 | uint32_t(o[i + size_t(k)] & 0x3F);
        if (c >= 0x80 && !t.has(Text::Title, c)) return false;
        i += size_t(n);
    }
    return true;
}
static float closer(char a, char b) {
    static const char* const pairs[] = {"AV", "VA", "AW", "WA", "AY", "YA", "AT", "TA", "LT", "LY", "LV", "LW", "FA", "PA", "RY", "RT", "RV", "TO", "OT"};
    for (int i = 0; i < int(std::size(pairs)); ++i) if (pairs[i][0] == a && pairs[i][1] == b) return i < 4 ? -0.040f : i < 6 ? -0.055f : i < 8 ? -0.045f : i < 14 ? -0.040f : -0.012f;
    return 0;
}
float Paint::headWidth(std::string_view w, float size) const {
    const std::string o = capitals(w);
    float n = t.width(o, {size * s, 0, 0, 0.012f, Text::Title});
    for (size_t i = 1; i < o.size(); ++i) n += closer(o[i - 1], o[i]) * size * s;
    return n;
}
float Paint::title(float x, float y, std::string_view w, float size, uint32_t c, float room) {
    if (!cut(t, w)) {
        size *= 0.72f;
        while (room > 0 && size > 11 && t.width(w, {size * s, 0, 0, 0, Text::Typewriter}) > room) size -= 0.5f;
        return type(x, y, w, size, c);
    }
    while (room > 0 && size > 13 && headWidth(w, size) > room) size -= 0.5f;
    return head(x, y, w, size, c);
}
float Paint::head(float x, float y, std::string_view w, float size, uint32_t c, Align a, bool worn) {
    const std::string o = capitals(w);
    const Text::Style st{size * s, c, 0, 0.012f, Text::Title, worn};
    const float n = headWidth(w, size);
    float at = a == Left ? x : a == Centre ? x - n / 2 : x - n;
    if (said) said->push_back({std::string(w), at, y});
    for (size_t i = 0; i < o.size();) {                         // as far as the letters stand at their usual distance in one piece
        size_t e = i + 1;
        while (e < o.size() && closer(o[e - 1], o[e]) == 0) ++e;
        const std::string_view piece = std::string_view(o).substr(i, e - i);
        t.add(at, y, piece, st), at += t.width(piece, st) + st.spacing * st.size + (e < o.size() ? closer(o[e - 1], o[e]) * st.size : 0), i = e;
    }
    return n;
}

static std::vector<std::string> broken(const Text& t, std::string_view w, const Text::Style& st, float width) {
    std::vector<std::string> out(1);
    while (!w.empty()) {
        size_t n = std::min(w.find(' '), w.size());
        std::string next = out.back().empty() ? std::string(w.substr(0, n)) : out.back() + " " + std::string(w.substr(0, n));
        if (out.back().empty() || t.width(next, st) <= width) out.back() = next;
        else out.push_back(std::string(w.substr(0, n)));
        w.remove_prefix(std::min(n + 1, w.size()));
    }
    return out;
}
std::vector<std::string> Paint::wrap(std::string_view w, float size, float width) const { return broken(t, w, {size * s, 0, 0, 0, Text::Typewriter}, width); }
std::vector<std::string> Paint::lines(std::string_view w, float size, float width) const { return broken(t, w, {size * s, 0, 0, 0.012f, Text::Sign}, width); }
void Paint::sheet(Rect r, float seed) { t.paper(std::floor(r.x0), std::floor(r.y0), std::floor(r.x1), std::floor(r.y1), kPaper, 16 * s, s, seed); }
void Paint::gauge(Rect r, float share, uint32_t c) {
    share = std::clamp(share, 0.0f, 1.0f);
    if (c == kWell && share < 0.6f) c = kAmber;
    t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.14f));
    if (share > 0) t.box(r.x0, r.y0, std::max(r.x0 + s, r.x0 + (r.x1 - r.x0) * share), r.y1, c);
}

// The same signs as on the counters (shaders/units_counter.frag): a cross for rifles, a track for armour, a ball for guns.
void Paint::unit(float x, float y, float h, sim::Branch b, uint32_t c, uint32_t fill, bool unknown) {
    using B = sim::Branch;
    const float w = h * 0.72f, k = h / 2, l = std::max(1.0f, h * 0.10f);
    if (unknown) {
        t.box(x - w, y - k, x + w, y + k, fill), t.frame(x - w, y - k, x + w, y + k, l, c);
        put(t, x, y + h * 0.33f, "?", {h * 0.95f, c, 0, 0, Text::Sign}, Centre);
        return;
    }
    t.box(x - w, y - k, x + w, y + k, fill), t.frame(x - w, y - k, x + w, y + k, l, c);
    switch (b) {
    case B::Tank: case B::ArmouredCar: case B::Tankette: {      // a track, seen from the side
        const float r = h * (b == B::Tankette ? 0.13f : 0.19f), m = h * (b == B::Tankette ? 0.24f : 0.38f) - r;
        float px = x + m, py = y - r;
        for (int i = 1; i <= 18; ++i) {                         // half a turn, along, half a turn, along
            const float a = float((i - 1) % 9) * 0.3926991f - 1.5707963f, side = i <= 9 ? 1.0f : -1.0f;
            const float nx = x + side * (m + r * std::cos(a)), ny = y + side * r * std::sin(a);
            t.line(px, py, nx, ny, l, c), px = nx, py = ny;
        }
        t.line(px, py, x + m, y - r, l, c);
        if (b == B::ArmouredCar) t.line(x - w, y + k, x + w, y - k, l, c);
        if (b == B::Tankette) t.disc(x, y, h * 0.06f, c, 0);
        break;
    }
    case B::Rifle: case B::MotorRifle:
        t.line(x - w, y - k, x + w, y + k, l, c), t.line(x - w, y + k, x + w, y - k, l, c);
        if (b == B::MotorRifle) t.disc(x - w * 0.55f, y + k + h * 0.10f, h * 0.12f, c, 0), t.disc(x + w * 0.55f, y + k + h * 0.10f, h * 0.12f, c, 0);
        break;
    case B::Cavalry: t.line(x - w, y + k, x + w, y - k, l, c); break;
    case B::MachineGun: t.line(x, y + k * 0.7f, x, y - k * 0.1f, l * 1.2f, c), t.line(x, y - k * 0.05f, x, y - k * 0.75f, h * 0.36f, 0, {c}); break;
    case B::AntiTank: t.line(x - w * 0.8f, y + k * 0.8f, x, y - k * 0.7f, l, c), t.line(x + w * 0.8f, y + k * 0.8f, x, y - k * 0.7f, l, c); break;
    case B::Artillery: t.disc(x, y, h * 0.21f, c, 0); break;
    case B::Engineer:
        t.line(x - w * 0.6f, y - k * 0.4f, x + w * 0.6f, y - k * 0.4f, l, c);
        for (int i = -1; i <= 1; ++i) t.line(x + float(i) * w * 0.6f, y - k * 0.45f, x + float(i) * w * 0.6f, y + k * 0.5f, l, c);
        break;
    case B::Train: t.box(x - w * 0.7f, y - k * 0.35f, x + w * 0.7f, y + k * 0.25f, c), t.line(x - w, y + k * 0.6f, x + w, y + k * 0.6f, l, c); break;
    default: break;
    }
}
void Paint::vehicles(float x, float y, int running, int broken, int wrecked) {
    const float w = 9 * s, h = 6 * s, l = std::max(1.0f, s);
    for (int i = 0; i < running + broken + wrecked; ++i, x += w + 2 * s) {
        if (i < running) t.box(x, y, x + w, y + h, kInk);
        else if (i < running + broken) t.frame(x, y, x + w, y + h, l, alpha(kInk, 0.75f)), t.line(x, y + h, x + w, y, l, alpha(kInk, 0.75f));
        else cross(x + w / 2, y + h / 2, h * 0.55f, 1.4f * s, kRed);
    }
}

Pixel Paint::at(Spot p) const {
    Pixel q{0, 0, false};
    q.ok = v.project(p.x, p.y, v.terrain.groundAt(p.x, p.y) + 1, q.x, q.y);
    return q;
}
Paint::Paint(app::View& view) : v(view), t(view.text), s(view.scale) {
    const auto& f = view.terrain.frame;
    dark = std::clamp(1.25f - 1.6f * (0.35f * (f.sunlit.x + f.sunlit.y + f.sunlit.z) / 3 + (f.skylit.x + f.skylit.y + f.skylit.z) / 3), 0.0f, 1.0f);
}
// The first part of a line, as far as the pencil has come.
static std::vector<Pixel> upTo(const std::vector<Pixel>& p, float share) {
    float total = 0;
    for (size_t i = 1; i < p.size(); ++i) total += std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
    float left = total * share;
    std::vector<Pixel> out;
    for (size_t i = 0; i < p.size(); ++i) {
        if (i) {
            const float l = std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
            if (l >= left) { const float k = l > 0 ? left / l : 0; out.push_back({p[i - 1].x + (p[i].x - p[i - 1].x) * k, p[i - 1].y + (p[i].y - p[i - 1].y) * k, p[i].ok}); break; }
            left -= l;
        }
        out.push_back(p[i]);
    }
    return out;
}
void Paint::stroke(const std::vector<Pixel>& p, float w0, float w1, const Text::Pen& pen) {
    if (drawn < 1) { const float all = std::exchange(drawn, 1.0f); stroke(upTo(p, all), w0, w1, pen), drawn = all; return; }
    if (dark > 0 && pen.halo) {                                 // a paler rim, the darker the land is
        Text::Pen q = pen;
        const float a = float(pen.halo >> 24) / 255;
        q.halo = (pen.halo & 0xffffff) | uint32_t(255 * std::min(1.0f, a + (0.95f - a) * dark)) << 24, q.haloWidth = pen.haloWidth * (1 + 0.7f * dark);
        const float was = std::exchange(dark, 0.0f);
        stroke(p, w0, w1, q), dark = was;
        return;
    }
    float total = 0, along = 0;
    for (size_t i = 1; i < p.size(); ++i) total += std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
    if (total <= 0) return;
    for (size_t i = 1; i < p.size(); ++i) {
        const Pixel &a = p[i - 1], &b = p[i];
        float l = std::hypot(b.x - a.x, b.y - a.y), m = 40 * s;
        bool off = (a.x < -m && b.x < -m) || (a.y < -m && b.y < -m) || (a.x > v.w + m && b.x > v.w + m) || (a.y > v.h + m && b.y > v.h + m);
        if (a.ok && b.ok && !off && l > 0 && l < 20000) t.line(a.x, a.y, b.x, b.y, w0 + (w1 - w0) * along / total, w0 + (w1 - w0) * (along + l) / total, pen, along);
        along += l;
    }
}
void Paint::arrow(std::vector<Pixel> p, float w0, float w1, float head, const Text::Pen& pen) {
    if (drawn < 1) { const float all = std::exchange(drawn, 1.0f); arrow(upTo(p, all), w0, w0 + (w1 - w0) * all, head, pen), drawn = all; return; }
    if (p.size() < 2 || !p.back().ok) return;
    Pixel tip = p.back();
    while (p.size() > 1 && std::hypot(p.back().x - tip.x, p.back().y - tip.y) < head) p.pop_back();
    float dx = tip.x - p.back().x, dy = tip.y - p.back().y, l = std::hypot(dx, dy);
    if (l < 1 || !p.back().ok) return;
    Pixel neck{tip.x - dx / l * head, tip.y - dy / l * head, true};
    p.push_back(neck);
    stroke(p, w0, w1, pen);
    Text::Pen solid = pen;
    solid.dash = 0;
    t.line(neck.x, neck.y, tip.x, tip.y, head * 0.95f, 0, solid);
}
std::vector<Pixel> Paint::path(const std::vector<Spot>& p) const {
    std::vector<Pixel> out;
    const double step = std::max(30.0, 24 * s * metresPerPixel());
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        int n = std::clamp(int(std::hypot(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y) / step), 1, 60);
        for (int k = i ? 1 : 0; k <= n; ++k) out.push_back(at({p[i].x + (p[i + 1].x - p[i].x) * k / n, p[i].y + (p[i + 1].y - p[i].y) * k / n}));
    }
    return out;
}
std::vector<Pixel> Paint::ring(Spot c, double rx, double ry, double angle) const {
    std::vector<Pixel> out;
    const int n = 40;
    for (int k = 0; k <= n; ++k) {
        double a = k * 6.283185307 / n, x = std::cos(a) * rx, y = std::sin(a) * ry;
        out.push_back(at({c.x + x * std::cos(angle) - y * std::sin(angle), c.y + x * std::sin(angle) + y * std::cos(angle)}));
    }
    return out;
}
}  // namespace ui
