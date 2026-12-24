// A thin pen on a drawing office's sheet: metres, x to the right and y up from the ground, fitted into a box of the page.
#pragma once
#include "paint.hpp"
#include <cmath>
#include <initializer_list>
#include <vector>

namespace ui {
struct Pen {                                    // metres, x to the right and y up from the ground, fitted into a box
    Paint& p;
    float x0 = 0, y0 = 0, k = 1;                // where the origin lies, pixels a metre
    float w = 1;                                // of a stroke
    uint32_t ink = kInk, pale = kInk;
    float left = 0;                             // how much of the drawing is there yet, 0 to 1, and what of it has been used
    void line(float ax, float ay, float bx, float by, float thick = 1) { p.t.line(x0 + ax * k, y0 - ay * k, x0 + bx * k, y0 - by * k, w * thick, ink); }
    void shape(std::initializer_list<std::pair<float, float>> v, bool close = true, float thick = 1) {
        auto a = v.begin();
        for (auto b = a + 1; b != v.end(); a = b++) line(a->first, a->second, b->first, b->second, thick);
        if (close) line(a->first, a->second, v.begin()->first, v.begin()->second, thick);
    }
    void ring(float x, float y, float r, float thick = 1, int n = 20) {
        for (int i = 0; i < n; ++i) { const float a = 6.2832f * float(i) / float(n), b = 6.2832f * float(i + 1) / float(n); line(x + r * std::cos(a), y + r * std::sin(a), x + r * std::cos(b), y + r * std::sin(b), thick); }
    }
    void arc(float x, float y, float r, float from, float to, float thick = 1, int n = 14) {
        for (int i = 0; i < n; ++i) { const float a = from + (to - from) * float(i) / float(n), b = from + (to - from) * float(i + 1) / float(n); line(x + r * std::cos(a), y + r * std::sin(a), x + r * std::cos(b), y + r * std::sin(b), thick); }
    }
    void area(float ax, float ay, float bx, float by, uint32_t c) { p.t.box(x0 + ax * k, y0 - by * k, x0 + bx * k, y0 - ay * k, c); }
    void fill(float ax, float ay, float bx, float by, float how = 0.10f) { p.t.box(x0 + ax * k, y0 - by * k, x0 + bx * k, y0 - ay * k, alpha(ink, how)); }
    void track(float a, float b, float h, int wheels) {        // of a tank: two round ends and what runs between them
        const float r = h / 2;
        line(a + r, h, b - r, h), line(a + r, 0, b - r, 0), arc(a + r, r, r, 1.5708f, 4.7124f), arc(b - r, r, r, -1.5708f, 1.5708f);
        for (int i = 0; i < wheels; ++i) ring(a + r + (b - a - 2 * r) * (float(i) + 0.5f) / float(wheels), r * 0.86f, std::min(r * 0.72f, (b - a) / float(wheels) * 0.42f), 0.8f, 14);
    }
};
}  // namespace ui
