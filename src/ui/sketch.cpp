// The drawing on a programme's page (src/ui/research.cpp): a side or a plan drawn with a thin pen as on a drawing office's sheet, with its length below it. Not models: outlines, from the few
// numbers that stand in data/research/programmes.tsv, so that one can tell a long gun from a short one and a tank that slopes from one that does not.
#include "ui.hpp"
#include <cmath>

namespace ui {
namespace {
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
    void fill(float ax, float ay, float bx, float by, float how = 0.10f) { p.t.box(x0 + ax * k, y0 - by * k, x0 + bx * k, y0 - ay * k, alpha(ink, how)); }
    void track(float a, float b, float h, int wheels) {        // of a tank: two round ends and what runs between them
        const float r = h / 2;
        line(a + r, h, b - r, h), line(a + r, 0, b - r, 0), arc(a + r, r, r, 1.5708f, 4.7124f), arc(b - r, r, r, -1.5708f, 1.5708f);
        for (int i = 0; i < wheels; ++i) ring(a + r + (b - a - 2 * r) * (float(i) + 0.5f) / float(wheels), r * 0.86f, std::min(r * 0.72f, (b - a) / float(wheels) * 0.42f), 0.8f, 14);
    }
};
std::vector<float> numbers(const std::string& s, std::string& kind) {
    std::vector<float> v;
    size_t at = s.find(':');
    kind = s.substr(0, at);
    while (at != std::string::npos) { const size_t e = s.find(':', at + 1); v.push_back(float(std::atof(s.c_str() + at + 1))); at = e; }
    v.resize(6);
    return v;
}
}  // namespace

float Ui::sketch(Paint& p, Rect r, const std::string& what, uint32_t ink, bool sheet) {
    std::string kind;
    const auto n = numbers(what, kind);
    const float l = std::max(1.0f, p.s), W = r.x1 - r.x0, H = r.y1 - r.y0;
    if (sheet) {                                                // the drawing office's paper: squares, and a frame
        p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(ink, 0.05f));
        const float step = 14 * p.s;
        for (float x = r.x0 + step; x < r.x1; x += step) p.t.box(x, r.y0, x + l, r.y1, alpha(ink, 0.07f));
        for (float y = r.y0 + step; y < r.y1; y += step) p.t.box(r.x0, y, r.x1, y + l, alpha(ink, 0.07f));
        p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(ink, 0.45f));
    }
    Pen q{p};
    q.ink = ink, q.w = std::max(1.0f, (sheet ? 1.5f : 1.15f) * p.s);
    float wide = 4, high = 2, length = 0;                       // of the drawing in metres; what stands below it
    auto fit = [&](float w, float h, float named = 0) { wide = w, high = h, length = named; const float m = sheet ? 0.80f : 0.92f; q.k = std::min(W * m / wide, H * (sheet ? 0.66f : 0.92f) / high); q.x0 = r.x0 + (W - wide * q.k) / 2, q.y0 = r.y1 - (H - high * q.k) / 2 - (sheet ? 4 * p.s : 0); };
    if (kind == "tank") {
        const float L = n[0], h = n[1], b = n[2], t = h * 0.42f, over = std::max(0.0f, L * 0.62f + b - L);
        fit(L + over, h, L);
        q.track(0, L, t, L > 5.8f ? 8 : 6);
        if (n[3] > 0) q.shape({{0.15f, t}, {0.5f, h * 0.66f}, {L * 0.68f, h * 0.66f}, {L - 0.15f, t}}, false);
        else q.shape({{0.2f, t}, {0.2f, h * 0.6f}, {L * 0.74f, h * 0.6f}, {L * 0.78f, h * 0.5f}, {L - 0.2f, t}}, false);
        const float y = n[3] > 0 ? h * 0.66f : h * 0.6f, a = L * 0.28f, e = L * 0.62f;
        q.shape({{a, y}, {a + 0.25f, h}, {e - (n[3] > 0 ? 0.55f : 0.2f), h}, {e, y}}, false);
        q.line(e - 0.15f, (y + h) / 2 + 0.06f, e + b, (y + h) / 2 + 0.06f), q.line(e - 0.1f, (y + h) / 2 - 0.06f, e + b, (y + h) / 2 - 0.06f), q.line(e + b, (y + h) / 2 + 0.06f, e + b, (y + h) / 2 - 0.06f);
        q.line(a + 0.5f, h, a + 0.5f, h + 0.16f), q.line(a + 0.5f, h + 0.16f, a + 1.0f, h + 0.16f), q.line(a + 1.0f, h + 0.16f, a + 1.0f, h);
        q.fill(a + 0.25f, y, e - 0.4f, h), q.fill(0.5f, t, L * 0.7f, y);
    } else if (kind == "assault" || kind == "hunter") {
        const float L = n[0], h = n[1], b = n[2], t = h * 0.44f, e = L * (kind == "assault" ? 0.66f : 0.62f), y = h * (kind == "assault" ? 0.72f : 0.78f);
        fit(std::max(L, e + b), h, L);
        q.track(0, L, t, 6);
        if (kind == "assault") q.shape({{0.2f, t}, {0.3f, h * 0.62f}, {L * 0.22f, h * 0.66f}, {L * 0.26f, h}, {e, h}, {e + 0.25f, h * 0.6f}, {L * 0.82f, h * 0.56f}, {L - 0.2f, t}}, false);
        else q.shape({{0.2f, t}, {0.2f, h * 0.54f}, {L * 0.1f, h * 0.56f}, {L * 0.16f, h}, {e - 0.3f, h}, {e + 0.05f, h * 0.56f}, {L - 0.5f, h * 0.54f}, {L - 0.2f, t}}, false);
        q.line(e, y + 0.06f, e + b, y + 0.06f), q.line(e, y - 0.06f, e + b, y - 0.06f), q.line(e + b, y + 0.06f, e + b, y - 0.06f), q.fill(L * 0.26f, t, e, h);
    } else if (kind == "carrier") {
        const float L = n[0], h = n[1];
        fit(L, h, L), q.track(0, L * 0.7f, h * 0.42f, 6), q.ring(L * 0.88f, h * 0.2f, h * 0.2f), q.shape({{0, h * 0.44f}, {0.2f, h}, {L * 0.62f, h}, {L * 0.74f, h * 0.72f}, {L * 0.97f, h * 0.62f}, {L, h * 0.36f}}, false), q.line(L * 0.4f, h, L * 0.52f, h * 1.22f), q.fill(0.2f, h * 0.44f, L * 0.62f, h);
    } else if (kind == "lorry") {
        fit(6.4f, 2.7f, 6.4f), q.shape({{0, 0.9f}, {0, 2.6f}, {4.0f, 2.6f}, {4.0f, 0.9f}}), q.shape({{4.2f, 0.8f}, {4.2f, 2.2f}, {5.0f, 2.2f}, {5.25f, 1.6f}, {6.3f, 1.5f}, {6.3f, 0.7f}}), q.fill(0, 0.9f, 4, 2.6f);
        for (float x : {0.9f, 2.1f, 5.6f}) q.ring(x, 0.5f, 0.5f), q.ring(x, 0.5f, 0.16f);
    } else if (kind == "flail") {
        fit(7.6f, 2.9f), q.track(0, 5.4f, 1.1f, 6), q.shape({{0.2f, 1.1f}, {0.2f, 1.7f}, {4.2f, 1.7f}, {5.1f, 1.1f}}, false), q.shape({{1.4f, 1.7f}, {1.6f, 2.7f}, {3.2f, 2.7f}, {3.6f, 1.7f}}, false), q.line(4.6f, 1.2f, 6.6f, 1.3f), q.ring(6.6f, 1.3f, 0.3f);
        for (int i = 0; i < 10; ++i) { const float a = 0.628f * float(i); q.line(6.6f + 0.3f * std::cos(a), 1.3f + 0.3f * std::sin(a), 6.6f + 1.1f * std::cos(a + 0.35f), std::max(0.02f, 1.3f + 1.1f * std::sin(a + 0.35f)), 0.7f); }
    } else if (kind == "gun") {
        const float b = n[0], c = n[1], w = b + 2.6f;
        fit(w, c * 2.1f, b), q.ring(2.2f, c * 0.5f, c * 0.5f), q.ring(2.2f, c * 0.5f, c * 0.12f), q.line(2.2f, c * 0.5f, 0, 0.05f), q.line(0, 0.05f, 0.25f, 0.05f);
        const float up = n[2] > 0 ? 0.02f : 0.34f;
        for (float o : {0.0f, 0.07f}) q.line(1.7f, c + o, 1.7f + b, c + o + up * b);
        q.line(1.7f + b, c + up * b, 1.7f + b, c + 0.07f + up * b), q.line(1.9f, c - 0.08f, 1.9f + b * 0.5f, c - 0.08f + up * b * 0.5f, 0.8f);
        if (n[2] > 0) q.shape({{2.35f, c * 0.35f}, {2.25f, c * 1.25f}, {1.95f, c * 1.6f}}, false, 1.4f);
    } else if (kind == "flak") {
        const float b = n[0];
        fit(b * 0.9f + 2.0f, b * 0.8f + 1.4f, b), q.line(0, 0.05f, 3.2f, 0.05f), q.line(1.6f, 0.05f, 1.6f, 1.2f, 2.2f), q.shape({{0.9f, 0.05f}, {1.6f, 0.8f}, {2.3f, 0.05f}}, false);
        for (float o : {0.0f, 0.10f}) q.line(1.3f - o, 1.0f + o, 1.3f + b * 0.7f - o, 1.0f + b * 0.7f + o);
        q.ring(1.6f, 1.25f, 0.22f);
    } else if (kind == "tube") {
        fit(1.9f, 0.9f, 1.4f), q.line(0.1f, 0.35f, 1.5f, 0.55f), q.line(0.1f, 0.42f, 1.5f, 0.62f), q.shape({{1.5f, 0.52f}, {1.62f, 0.50f}, {1.82f, 0.64f}, {1.60f, 0.70f}, {1.5f, 0.66f}}), q.line(0.6f, 0.42f, 0.56f, 0.2f), q.line(0.85f, 0.46f, 0.82f, 0.24f);
    } else if (kind == "mg") {
        fit(1.35f, 0.7f, 1.2f), q.shape({{0.30f, 0.36f}, {0.30f, 0.50f}, {0.72f, 0.50f}, {0.72f, 0.36f}}), q.line(0.72f, 0.44f, 1.3f, 0.44f, 2.4f), q.shape({{0.30f, 0.46f}, {0.04f, 0.44f}, {0.02f, 0.28f}, {0.30f, 0.38f}}), q.line(0.95f, 0.42f, 0.85f, 0.04f), q.line(0.95f, 0.42f, 1.08f, 0.04f), q.line(0.42f, 0.36f, 0.36f, 0.18f, 2), q.arc(0.58f, 0.36f, 0.12f, 3.2f, 6.2f);
    } else if (kind == "smg") {
        fit(1.0f, 0.6f, 0.8f), q.line(0.30f, 0.40f, 0.95f, 0.40f, 3), q.line(0.30f, 0.36f, 0.70f, 0.36f), q.shape({{0.30f, 0.42f}, {0.05f, 0.34f}, {0.04f, 0.20f}, {0.30f, 0.32f}}), q.shape({{0.52f, 0.35f}, {0.50f, 0.06f}, {0.58f, 0.06f}, {0.60f, 0.35f}}), q.line(0.36f, 0.34f, 0.32f, 0.18f, 2);
    } else if (kind == "rifle") {
        const bool brief = what.find("short") != std::string::npos;
        const float L = brief ? 0.94f : 1.1f;
        fit(L, 0.45f, L), q.line(0.34f, 0.26f, L, 0.26f, 2), q.shape({{0.34f, 0.27f}, {0.02f, 0.20f}, {0.02f, 0.07f}, {0.34f, 0.19f}}), q.shape({{0.34f, 0.19f}, {0.70f, 0.20f}, {0.70f, 0.24f}}, false);
        if (brief) q.shape({{0.46f, 0.19f}, {0.50f, 0.02f}, {0.58f, 0.03f}, {0.55f, 0.19f}}), q.line(0.36f, 0.18f, 0.33f, 0.06f, 2); else q.shape({{0.42f, 0.19f}, {0.43f, 0.13f}, {0.52f, 0.13f}, {0.53f, 0.19f}});
    } else if (kind == "mortar") {
        fit(1.6f, 1.6f, 1.5f), q.line(0.25f, 0.1f, 1.15f, 1.45f), q.line(0.37f, 0.03f, 1.27f, 1.38f), q.shape({{0, 0}, {0.6f, 0}, {0.5f, 0.1f}, {0.1f, 0.1f}}), q.line(0.95f, 0.98f, 1.15f, 0), q.line(0.95f, 0.98f, 1.5f, 0), q.line(1.05f, 0.45f, 1.27f, 0.42f);
    } else if (kind == "rockets") {
        fit(6.6f, 3.6f, 6.6f), q.shape({{4.2f, 0.8f}, {4.2f, 2.1f}, {5.0f, 2.1f}, {5.3f, 1.5f}, {6.3f, 1.4f}, {6.3f, 0.7f}}), q.line(0, 0.95f, 4.2f, 0.95f, 2);
        for (float x : {0.9f, 2.0f, 5.6f}) q.ring(x, 0.5f, 0.5f);
        for (int i = 0; i < 3; ++i) { const float o = 0.24f * float(i); q.line(0.5f, 1.2f + o, 5.2f, 2.8f + o), q.shape({{1.0f, 1.40f + o}, {2.2f, 1.80f + o}, {2.4f, 1.92f + o}}, false, 2.6f); }
        q.line(1.6f, 0.95f, 1.9f, 1.6f), q.line(2.8f, 0.95f, 2.9f, 1.95f);
    } else if (kind == "plane" || kind == "jet" || kind == "glider") {         // from above, the nose up
        const bool jet = kind == "jet", glide = kind == "glider";
        const float S = jet ? 12.5f : glide ? 22 : n[0], L = jet ? 10.6f : glide ? 11 : n[1], c = S / 2, f = L * (glide ? 0.07f : 0.055f), y = L * 0.60f, root = S * (glide ? 0.10f : 0.17f), tip = root * 0.45f, back = jet ? S * 0.10f : 0;
        const int eng = jet ? 2 : glide ? 0 : int(n[2]);
        fit(S, L, S);
        q.shape({{c - f, L * 0.9f}, {c - f, L * 0.45f}, {c - f * 0.45f, L * 0.06f}, {c, 0}, {c + f * 0.45f, L * 0.06f}, {c + f, L * 0.45f}, {c + f, L * 0.9f}, {c, L}});
        for (float m : {-1.0f, 1.0f}) {
            q.shape({{c + m * f, y + root * 0.5f}, {c + m * S * 0.5f, y + tip * 0.35f - back}, {c + m * S * 0.5f, y - tip * 0.65f - back}, {c + m * f, y - root * 0.5f}}, false);
            q.shape({{c + m * f * 0.4f, L * 0.15f}, {c + m * S * 0.17f, L * 0.12f}, {c + m * S * 0.17f, L * 0.05f}, {c + m * f * 0.4f, L * 0.04f}}, false);
        }
        for (int i = 0; i < eng; ++i) {
            const float side = eng == 1 ? 0 : i % 2 ? 1.0f : -1.0f, at = eng == 1 ? c : c + side * S * (eng == 2 ? 0.17f : i < 2 ? 0.13f : 0.26f), nose = eng == 1 ? L : y + root * (jet ? 0.55f : 0.95f), w = jet ? 0.42f : S * 0.026f;
            if (eng > 1) q.shape({{at - w, y - root * 0.5f}, {at - w, nose - 0.3f}, {at, nose}, {at + w, nose - 0.3f}, {at + w, y - root * 0.5f}}, jet);
            if (!jet) q.line(at - std::min(1.7f, S * 0.12f), nose, at + std::min(1.7f, S * 0.12f), nose, 0.8f);
        }
        q.arc(c, L * 0.62f, f * 0.7f, 0, 6.2832f, 0.8f), q.fill(c - f, L * 0.45f, c + f, L * 0.9f, 0.08f);
    } else if (kind == "turbine") {
        fit(3.9f, 1.0f, 3.9f), q.shape({{0, 0.25f}, {0.4f, 0.12f}, {2.6f, 0.08f}, {3.4f, 0.22f}, {3.9f, 0.3f}, {3.9f, 0.7f}, {3.4f, 0.78f}, {2.6f, 0.92f}, {0.4f, 0.88f}, {0, 0.75f}}), q.line(0.1f, 0.5f, 3.8f, 0.5f, 0.8f), q.shape({{3.2f, 0.36f}, {3.9f, 0.5f}, {3.2f, 0.64f}}, false);
        for (int i = 0; i < 8; ++i) q.line(0.5f + 0.13f * float(i), 0.18f, 0.5f + 0.13f * float(i), 0.82f, 0.8f);
        q.line(2.75f, 0.14f, 2.75f, 0.86f, 1.6f);
        for (float y : {0.22f, 0.66f}) q.shape({{1.7f, y}, {2.55f, y}, {2.55f, y + 0.14f}, {1.7f, y + 0.14f}});
    } else if (kind == "rocketwing") {
        fit(4.2f, 1.6f), q.shape({{0, 1.3f}, {4.2f, 1.5f}, {4.2f, 1.36f}, {0, 1.12f}});
        for (int i = 0; i < 4; ++i) { const float x = 0.5f + 0.95f * float(i); q.line(x + 0.2f, 1.2f, x + 0.2f, 0.9f), q.shape({{x, 0.2f}, {x, 0.8f}, {x + 0.2f, 1.0f}, {x + 0.4f, 0.8f}, {x + 0.4f, 0.2f}}), q.line(x - 0.12f, 0.1f, x, 0.4f), q.line(x + 0.52f, 0.1f, x + 0.4f, 0.4f); }
    } else if (kind == "sub") {
        const float L = n[0], h = 9;
        fit(L, h + (n[1] == 1 ? 6 : 2), L), q.shape({{0, 4.6f}, {L * 0.10f, 6.2f}, {L * 0.9f, 6.4f}, {L, 5.6f}, {L * 0.96f, 2.4f}, {L * 0.8f, 0.8f}, {L * 0.14f, 0.8f}, {L * 0.03f, 3.0f}});
        q.shape({{L * 0.44f, 6.3f}, {L * 0.45f, 10}, {L * 0.55f, 10}, {L * 0.57f, 6.4f}}, false), q.line(L * 0.50f, 10, L * 0.50f, 12.4f), q.line(L * 0.5f, 12.4f, L * 0.515f, 12.4f), q.fill(L * 0.1f, 0.8f, L * 0.9f, 6.2f, 0.08f);
        if (n[1] == 1) q.line(L * 0.53f, 10, L * 0.53f, 14.6f, 1.8f), q.line(L * 0.53f, 14.6f, L * 0.51f, 14.6f, 1.8f);
        if (n[1] == 0) q.line(L * 0.66f, 6.4f, L * 0.66f, 7.6f), q.line(L * 0.64f, 7.6f, L * 0.72f, 8.2f);
        if (n[1] == 2) for (int i = 0; i < 6; ++i) q.shape({{L * (0.18f + 0.1f * float(i)), 1.6f}, {L * (0.25f + 0.1f * float(i)), 1.6f}, {L * (0.25f + 0.1f * float(i)), 3.4f}, {L * (0.18f + 0.1f * float(i)), 3.4f}}, true, 0.7f);
    } else if (kind == "torpedo") {
        fit(7.2f, 1.1f, 7.2f), q.shape({{0.6f, 0.30f}, {6.4f, 0.30f}, {7.0f, 0.42f}, {7.16f, 0.57f}, {7.0f, 0.72f}, {6.4f, 0.84f}, {0.6f, 0.84f}, {0.15f, 0.64f}, {0.15f, 0.50f}}), q.line(5.2f, 0.30f, 5.2f, 0.84f), q.line(3.2f, 0.30f, 3.2f, 0.84f), q.shape({{0.6f, 0.84f}, {0.3f, 1.06f}, {0.1f, 1.06f}, {0.1f, 0.62f}}, false), q.shape({{0.6f, 0.30f}, {0.3f, 0.08f}, {0.1f, 0.08f}, {0.1f, 0.52f}}, false), q.fill(5.2f, 0.3f, 6.6f, 0.84f);
    } else if (kind == "ship" || kind == "deck" || kind == "asdic" || kind == "hedgehog" || kind == "landing") {
        const float L = kind == "ship" || kind == "deck" ? n[0] : kind == "landing" ? 57 : 62, h = L * (kind == "deck" ? 0.14f : 0.13f), v = n[1];
        const bool dips = kind == "asdic";
        fit(L, h * (dips ? 3.4f : 2.1f), kind == "asdic" || kind == "hedgehog" ? 0 : L);
        if (dips) q.y0 -= h * 1.3f * q.k;
        if (kind == "landing") q.shape({{0, h * 0.7f}, {L * 0.02f, 0.4f}, {L * 0.86f, 0.4f}, {L, h * 0.55f}, {L, h * 1.0f}, {L * 0.2f, h * 0.9f}, {0, h * 0.9f}}), q.shape({{L * 0.04f, h * 0.9f}, {L * 0.04f, h * 1.7f}, {L * 0.18f, h * 1.7f}, {L * 0.18f, h * 0.9f}}, false), q.line(L, h * 0.55f, L * 1.0f, 0.2f, 1.6f);
        else q.shape({{0, h * 0.55f}, {L * 0.03f, 0}, {L * 0.92f, 0}, {L, h * 0.8f}, {L * 0.6f, h * 0.55f}});
        if (kind == "deck") q.shape({{L * 0.01f, h * 0.55f}, {L * 0.01f, h * 0.95f}, {L * 0.99f, h * 0.95f}, {L * 0.97f, h * 0.7f}}, false, 1.5f), q.shape({{L * 0.55f, h * 0.95f}, {L * 0.55f, h * 1.5f}, {L * 0.66f, h * 1.5f}, {L * 0.67f, h * 0.95f}}, false), q.line(L * 0.6f, h * 1.5f, L * 0.6f, h * 2.0f), q.line(L * 0.2f, h * 0.99f, L * 0.24f, h * 1.1f, 2), q.line(L * 0.3f, h * 0.99f, L * 0.34f, h * 1.1f, 2);
        else if (kind != "landing") {
            const float m = v == 3 ? 0.40f : v == 0 || v == 2 ? 0.44f : 0.46f;
            q.shape({{L * m, h * 0.55f}, {L * m, h * 1.15f}, {L * (m + 0.12f), h * 1.15f}, {L * (m + 0.13f), h * 0.6f}}, false), q.shape({{L * (m - 0.09f), h * 0.55f}, {L * (m - 0.08f), h * 1.45f}, {L * (m - 0.03f), h * 1.45f}, {L * (m - 0.02f), h * 0.55f}}, false), q.line(L * (m + 0.08f), h * 1.15f, L * (m + 0.08f), h * 2.0f);
            if (v == 3) for (float x : {0.12f, 0.70f, 0.82f}) q.shape({{L * x, h * 0.6f}, {L * x, h * 0.85f}, {L * (x + 0.06f), h * 0.85f}, {L * (x + 0.07f), h * 0.6f}}, false), q.line(L * (x + (x < 0.5f ? 0 : 0.06f)), h * 0.78f, L * (x + (x < 0.5f ? -0.07f : 0.13f)), h * 0.86f, 1.6f);
            else if (v == 0 || v == 2) for (float x : {0.16f, 0.74f}) q.line(L * x, h * 0.55f, L * x, h * 1.7f), q.line(L * x, h * 0.9f, L * (x + 0.10f), h * 1.5f), q.line(L * x, h * 0.9f, L * (x - 0.10f), h * 1.5f);
            else q.line(L * 0.80f, h * 0.7f, L * 0.88f, h * 1.0f, 1.8f);
            if (v == 2) q.shape({{L * 0.02f, h * 0.35f}, {L * 0.94f, h * 0.35f}}, false, 2.2f);
        }
        if (dips) for (float a : {1.0f, 1.6f, 2.2f}) q.arc(L * 0.7f, 0, h * a, 3.5f, 5.0f, 0.8f);
        if (kind == "hedgehog") for (int i = 0; i < 6; ++i) q.arc(L * (0.86f + 0.02f * float(i)), h * (1.3f - 0.1f * float(i)), h * (0.5f + 0.09f * float(i)), 0.2f, 2.6f, 0.7f);
    } else if (kind == "mine") {
        fit(3.6f, 2.0f), q.shape({{0.6f, 0.2f}, {0.6f, 1.0f}, {2.6f, 1.0f}, {2.9f, 0.8f}, {2.9f, 0.4f}, {2.6f, 0.2f}}), q.line(0, 0.05f, 3.6f, 0.05f, 0.8f), q.line(1.6f, 0.2f, 1.6f, 1.0f);
        for (float a : {0.5f, 0.8f, 1.1f}) q.arc(1.7f, 1.0f, a, 0.9f, 2.25f, 0.7f);
    } else if (kind == "harbour") {
        fit(62, 20, 62), q.shape({{0, 2}, {0, 18}, {6, 18}, {6, 10}, {56, 10}, {56, 18}, {62, 18}, {62, 2}}), q.line(0, 6, 62, 6, 0.8f), q.shape({{6, 10}, {6, 13}, {56, 13}}, false);
        for (int i = 1; i < 6; ++i) q.line(6 + 50.0f * float(i) / 6, 2, 6 + 50.0f * float(i) / 6, 10, 0.8f);
    } else if (kind == "aerial") {
        fit(5, 4), q.line(2.5f, 0, 2.5f, 3.6f, 1.4f), q.shape({{1.3f, 0}, {2.5f, 2.4f}, {3.7f, 0}}, false);
        for (float a : {0.5f, 0.9f, 1.3f}) q.arc(2.5f, 3.5f, a, -0.7f, 0.7f, 0.9f), q.arc(2.5f, 3.5f, a, 2.44f, 3.84f, 0.9f);
    } else if (kind == "masts") {
        fit(150, 110, 0);
        for (float x : {10.0f, 50.0f, 90.0f}) { q.line(x, 0, x + 6, 106), q.line(x + 18, 0, x + 12, 106); for (int i = 0; i < 6; ++i) { const float a = 17.0f * float(i), l1 = x + 6 * a / 106, r1 = x + 18 - 6 * a / 106; q.line(l1, a, r1 - 1, a + 17, 0.7f), q.line(x - 3, a + 17, x + 21, a + 17, 0.7f); } }
        for (int i = 0; i < 4; ++i) q.line(16, 98 - 14 * float(i), 96, 98 - 14 * float(i), 0.7f);
        for (float a : {20.0f, 32.0f, 44.0f}) q.arc(112, 60, a, -0.6f, 0.6f, 0.9f);
    } else if (kind == "dish" || kind == "nose") {
        fit(4.4f, 3.6f);
        if (kind == "dish") q.arc(2.6f, 2.2f, 1.5f, 1.9f, 4.4f, 1.6f), q.line(1.3f, 2.2f, 2.7f, 2.2f), q.shape({{0.9f, 0}, {1.5f, 1.6f}, {2.1f, 0}}, false), q.line(0.6f, 0, 2.6f, 0);
        else { q.arc(0.4f, 1.8f, 1.3f, -1.2f, 1.2f), q.line(0, 3.0f, 0.9f, 3.0f), q.line(0, 0.6f, 0.9f, 0.6f); for (float y : {1.0f, 1.6f, 2.0f, 2.6f}) q.line(1.4f, y, 2.4f, y), q.line(2.4f, y - 0.25f, 2.4f, y + 0.25f); }
        for (float a : {0.5f, 0.9f, 1.3f}) q.arc(2.9f, kind == "dish" ? 2.2f : 1.8f, a, -0.6f, 0.6f, 0.8f);
    } else if (kind == "beams") {
        fit(10, 5), q.line(0, 0.3f, 8, 4.2f, 0.8f), q.line(0, 0, 8.2f, 3.8f, 0.8f), q.line(10, 0, 7.4f, 4.6f, 0.8f), q.line(9.7f, 0, 7.1f, 4.6f, 0.8f), q.ring(7.75f, 3.85f, 0.45f, 1.6f), q.shape({{0, 0}, {0.3f, 0.7f}, {0.6f, 0}}), q.shape({{9.5f, 0}, {9.8f, 0.7f}, {10, 0}});
    } else if (kind == "table") {
        fit(6, 3.4f), q.shape({{0, 0.8f}, {1.4f, 2.8f}, {4.6f, 2.8f}, {6, 0.8f}}), q.line(0.2f, 0.8f, 0.2f, 0), q.line(5.8f, 0.8f, 5.8f, 0), q.shape({{1.6f, 1.2f}, {2.2f, 1.8f}, {2.0f, 2.3f}, {3.0f, 2.5f}, {4.2f, 1.9f}, {3.6f, 1.2f}}, true, 0.8f);
        for (auto [x, y] : {std::pair{2.4f, 1.5f}, {3.2f, 2.0f}, {3.9f, 1.6f}}) q.shape({{x, y}, {x + 0.3f, y}, {x + 0.3f, y + 0.25f}, {x, y + 0.25f}}, true, 1.4f);
    } else if (kind == "magnetron" || kind == "rotor") {
        fit(3, 3), q.ring(1.5f, 1.5f, 1.45f, 1.4f, 36), q.ring(1.5f, 1.5f, 0.42f);
        for (int i = 0; i < (kind == "rotor" ? 26 : 8); ++i) { const float a = 6.2832f * float(i) / (kind == "rotor" ? 26 : 8); if (kind == "rotor") q.line(1.5f + 1.45f * std::cos(a), 1.5f + 1.45f * std::sin(a), 1.5f + 1.2f * std::cos(a), 1.5f + 1.2f * std::sin(a), 0.8f); else q.ring(1.5f + 0.9f * std::cos(a), 1.5f + 0.9f * std::sin(a), 0.24f), q.line(1.5f + 0.42f * std::cos(a), 1.5f + 0.42f * std::sin(a), 1.5f + 0.66f * std::cos(a), 1.5f + 0.66f * std::sin(a)); }
        if (kind == "rotor") for (int i = 0; i < 7; ++i) { const float a = 1.7f * float(i), b = 2.9f * float(i) + 0.8f; q.line(1.5f + 1.1f * std::cos(a), 1.5f + 1.1f * std::sin(a), 1.5f + 1.1f * std::cos(b), 1.5f + 1.1f * std::sin(b), 0.6f); }
    } else if (kind == "valves" || kind == "box") {
        fit(4.4f, 2.8f), q.shape({{0, 0}, {0, 2.8f}, {4.4f, 2.8f}, {4.4f, 0}});
        if (kind == "valves") for (int y = 0; y < 3; ++y) for (int x = 0; x < 7; ++x) q.arc(0.45f + 0.58f * float(x), 0.45f + 0.8f * float(y), 0.19f, 0, 3.1416f, 1, 8), q.line(0.26f + 0.58f * float(x), 0.2f + 0.8f * float(y), 0.26f + 0.58f * float(x), 0.45f + 0.8f * float(y)), q.line(0.64f + 0.58f * float(x), 0.2f + 0.8f * float(y), 0.64f + 0.58f * float(x), 0.45f + 0.8f * float(y));
        else for (float x : {0.9f, 2.2f, 3.5f}) q.ring(x, 1.7f, 0.5f), q.line(x, 1.7f, x + 0.3f, 2.0f), q.shape({{x - 0.3f, 0.4f}, {x + 0.3f, 0.4f}, {x + 0.3f, 0.8f}, {x - 0.3f, 0.8f}});
    } else if (kind == "shell") {
        fit(3.2f, 1.2f), q.shape({{0, 0.15f}, {2.0f, 0.15f}, {2.7f, 0.35f}, {3.15f, 0.6f}, {2.7f, 0.85f}, {2.0f, 1.05f}, {0, 1.05f}}), q.line(2.0f, 0.15f, 2.0f, 1.05f), q.line(0.3f, 0.15f, 0.3f, 1.05f);
        for (float x : {2.2f, 2.45f}) q.ring(x, 0.6f, 0.13f);
        for (float a : {0.3f, 0.5f}) q.arc(3.0f, 0.6f, a, -0.9f, 0.9f, 0.7f);
    } else if (kind == "foil") {
        fit(5, 3.4f);
        for (int i = 0; i < 26; ++i) { const float x = 0.3f + 4.3f * float((i * 37) % 100) / 100, y = 0.2f + 3.0f * float((i * 61) % 100) / 100, a = float(i) * 1.3f; q.line(x, y, x + 0.32f * std::cos(a), y + 0.32f * std::sin(a), 1.2f); }
    } else if (kind == "tent") {
        fit(6, 3), q.shape({{0, 0}, {0.6f, 1.5f}, {3, 2.8f}, {5.4f, 1.5f}, {6, 0}}), q.line(0.6f, 1.5f, 5.4f, 1.5f, 0.8f), q.shape({{2.4f, 0}, {2.6f, 1.5f}, {3.4f, 1.5f}, {3.6f, 0}}, false), q.line(3, 2.8f, 3, 3.0f);
    } else if (kind == "mould") {
        fit(3.4f, 3.4f), q.ring(1.7f, 1.7f, 1.65f, 1.4f, 36), q.ring(1.7f, 1.7f, 1.5f, 0.7f, 36), q.ring(1.2f, 2.1f, 0.42f);
        for (int i = 0; i < 9; ++i) { const float a = 0.7f * float(i); q.ring(1.2f + 0.24f * std::cos(a), 2.1f + 0.24f * std::sin(a), 0.07f, 0.7f, 8); }
        for (int i = 0; i < 12; ++i) q.ring(1.9f + 0.9f * float((i * 43) % 100) / 100 - 0.4f, 0.6f + 1.0f * float((i * 71) % 100) / 100, 0.08f, 0.9f, 8);
    } else if (kind == "works") {
        fit(9, 5), q.shape({{0, 0}, {0, 2.2f}, {1.2f, 3.0f}, {1.2f, 2.2f}, {2.4f, 3.0f}, {2.4f, 2.2f}, {3.6f, 3.0f}, {3.6f, 0}}), q.shape({{4.2f, 0}, {4.2f, 4.2f}, {4.8f, 4.2f}, {4.8f, 0}}), q.shape({{5.2f, 0}, {5.2f, 4.9f}, {5.7f, 4.9f}, {5.7f, 0}}), q.ring(7.4f, 1.3f, 1.25f), q.line(4.8f, 3.4f, 5.2f, 3.4f), q.line(5.7f, 1.4f, 6.2f, 1.4f);
    } else if (kind == "bridge") {
        fit(12, 3), q.line(0, 1, 12, 1, 1.6f), q.line(0, 2.4f, 12, 2.4f, 1.6f);
        for (int i = 0; i <= 8; ++i) { const float x = 1.5f * float(i); q.line(x, 1, x, 2.4f); if (i < 8) q.shape({{x, 1.7f}, {x + 0.75f, 2.4f}, {x + 1.5f, 1.7f}, {x + 0.75f, 1}}, true, 0.8f); }
        q.shape({{0, 1}, {0.6f, 0}}, false), q.shape({{12, 1}, {11.4f, 0}}, false);
    } else if (kind == "detector") {
        fit(3, 2.2f), q.line(0.5f, 0.3f, 2.4f, 1.8f, 1.6f), q.arc(0.5f, 0.2f, 0.45f, 0, 6.2832f, 1.3f), q.shape({{2.3f, 1.2f}, {2.7f, 1.2f}, {2.7f, 1.8f}, {2.3f, 1.8f}});
        for (float a : {0.35f, 0.6f}) q.arc(0.5f, 0.1f, a, 3.6f, 5.8f, 0.7f);
    } else if (kind == "seam") {
        fit(4, 2.2f), q.shape({{0, 0}, {0, 0.7f}, {1.8f, 0.7f}, {2.0f, 0.2f}, {2.0f, 0}}), q.shape({{4, 0}, {4, 0.7f}, {2.2f, 0.7f}, {2.0f, 0.2f}, {2.0f, 0}}), q.shape({{1.7f, 1.0f}, {2.3f, 1.0f}, {2.6f, 2.1f}, {1.4f, 2.1f}}), q.line(2, 1.0f, 2, 0.4f, 1.6f);
    } else if (kind == "mat") {
        fit(6, 2.4f);
        for (int y = 0; y < 3; ++y) { const float a = 0.8f * float(y), o = y % 2 ? 0.6f : 0; q.shape({{o, a}, {o + 5.4f, a}, {o + 5.4f, a + 0.74f}, {o, a + 0.74f}}); for (int i = 0; i < 9; ++i) q.ring(o + 0.36f + 0.58f * float(i), a + 0.37f, 0.18f, 0.8f, 10); }
    } else {                                                    // a flask, for all that is mixed and not built
        fit(2.6f, 3.4f), q.shape({{1.0f, 3.3f}, {1.0f, 2.1f}, {0.1f, 0.4f}, {0.3f, 0}, {2.3f, 0}, {2.5f, 0.4f}, {1.6f, 2.1f}, {1.6f, 3.3f}}), q.line(0.85f, 3.35f, 1.75f, 3.35f, 1.6f), q.line(0.48f, 1.1f, 2.12f, 1.1f), q.fill(0.4f, 0, 2.2f, 1.0f);
        for (auto [x, y] : {std::pair{1.0f, 0.6f}, {1.5f, 0.4f}, {1.3f, 0.85f}}) q.ring(x, y, 0.09f, 0.8f, 10);
    }
    if (sheet && length > 0) {                                  // how long it is, between two ticks
        const float a = q.x0, b = q.x0 + (kind == "gun" || kind == "flak" ? wide : std::min(wide, length)) * q.k, y = std::min(r.y1 - 9 * p.s, q.y0 + 13 * p.s);
        const char* const form = length < 10 ? "%.1f m" : "%.0f m";
        const std::string words = kind == "gun" || kind == "flak" ? "barrel " + say(form, double(length)) : say(form, double(length));
        const float half = p.t.width(words, {10 * p.s, 0, 0, 0.012f, Text::Sign}) / 2 + 5 * p.s, mid = (a + b) / 2;
        if (mid - half > a) p.t.box(a, y - 3 * p.s, mid - half, y - 3 * p.s + l, alpha(ink, 0.6f)), p.t.box(mid + half, y - 3 * p.s, b, y - 3 * p.s + l, alpha(ink, 0.6f));
        for (float x : {a, b}) p.t.box(x, y - 6 * p.s, x + l, y, alpha(ink, 0.6f));
        p.sign(mid, y, words, 10, alpha(ink, 0.85f), Centre);
    }
    return q.k;
}

// A way to fight, as an officer draws it on a blackboard: the enemy above, we below.
void Ui::board(Paint& p, Rect r, const std::string& way, uint32_t ours, uint32_t theirs) {
    const float s = p.s, w = r.x1 - r.x0, h = r.y1 - r.y0, l = std::max(1.0f, s);
    p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.04f)), p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(kInk, 0.22f));
    auto X = [&](float x) { return r.x0 + w * x; };
    auto Y = [&](float y) { return r.y0 + h * y; };
    auto unit = [&](float x, float y, sim::Branch b, bool his = false, float size = 13) { p.unit(X(x), Y(y), size * s, b, his ? theirs : ours, kPaper); };
    auto line = [&](float x0, float y0, float x1, float y1, uint32_t c, float t = 1.4f) { p.t.line(X(x0), Y(y0), X(x1), Y(y1), t * s, c); };
    auto arrow = [&](float x0, float y0, float x1, float y1, uint32_t c) {
        line(x0, y0, x1, y1, c, 1.8f);
        const float dx = X(x1) - X(x0), dy = Y(y1) - Y(y0), n = std::max(1.0f, std::hypot(dx, dy)), a = 6 * s;
        for (float k : {-1.0f, 1.0f}) p.t.line(X(x1), Y(y1), X(x1) - (dx / n * a - k * dy / n * a * 0.6f), Y(y1) - (dy / n * a + k * dx / n * a * 0.6f), 1.8f * s, c);
    };
    auto dashes = [&](float y, float x0, float x1, uint32_t c) { for (float x = x0; x < x1; x += 0.05f) line(x, y, std::min(x + 0.03f, x1), y, c); };
    using B = sim::Branch;
    if (way == "infantry") { dashes(0.22f, 0.08f, 0.92f, theirs); for (float x : {0.2f, 0.5f, 0.8f}) unit(x - 0.07f, 0.74f, B::Rifle), unit(x + 0.07f, 0.74f, B::Tank), arrow(x, 0.58f, x, 0.32f, ours); }
    else if (way == "together") { dashes(0.22f, 0.08f, 0.40f, theirs), dashes(0.22f, 0.60f, 0.92f, theirs); for (float x : {0.40f, 0.50f, 0.60f}) unit(x, 0.68f, B::Tank); unit(0.45f, 0.90f, B::MotorRifle, false, 11), unit(0.55f, 0.90f, B::Artillery, false, 11), unit(0.14f, 0.74f, B::Rifle), unit(0.86f, 0.74f, B::Rifle), arrow(0.5f, 0.52f, 0.5f, 0.08f, ours); }
    else if (way == "cavalry") { dashes(0.42f, 0.25f, 0.75f, theirs), unit(0.5f, 0.22f, B::Rifle, true), unit(0.12f, 0.84f, B::Tank), unit(0.88f, 0.84f, B::Tank), line(0.12f, 0.66f, 0.12f, 0.24f, ours, 1.8f), arrow(0.12f, 0.24f, 0.36f, 0.14f, ours), line(0.88f, 0.66f, 0.88f, 0.24f, ours, 1.8f), arrow(0.88f, 0.24f, 0.64f, 0.14f, ours); }
    else if (way == "plan") { for (int i = 0; i < 3; ++i) dashes(0.16f + 0.15f * float(i), 0.10f, 0.90f, alpha(theirs, 1.0f - 0.25f * float(i))); for (float x : {0.2f, 0.4f, 0.6f, 0.8f}) unit(x, 0.86f, B::Artillery), arrow(x, 0.70f, x, 0.52f, ours); }
    else if (way == "observers") { unit(0.52f, 0.20f, B::Rifle, true), p.t.disc(X(0.46f), Y(0.52f), 3 * s, ours, 0); for (float x : {0.15f, 0.40f, 0.65f, 0.88f}) unit(x, 0.88f, B::Artillery), arrow(x, 0.72f, 0.52f + (x - 0.52f) * 0.12f, 0.33f, ours); }
    else if (way == "line") { for (float x : {0.14f, 0.38f, 0.62f, 0.86f}) unit(x, 0.46f, B::Rifle); line(0.05f, 0.30f, 0.95f, 0.30f, ours, 2.6f); for (float x : {0.26f, 0.74f}) arrow(x, 0.04f, x, 0.22f, theirs); }
    else if (way == "depth") { dashes(0.26f, 0.08f, 0.92f, alpha(ours, 0.6f)); for (float x : {0.25f, 0.75f}) unit(x, 0.52f, B::Rifle, false, 11); for (float x : {0.12f, 0.5f}) unit(x, 0.86f, B::Rifle); unit(0.88f, 0.86f, B::Tank), arrow(0.5f, 0.02f, 0.5f, 0.50f, theirs), arrow(0.82f, 0.72f, 0.58f, 0.46f, ours); }
    else if (way == "detail" || way == "task") { unit(0.5f, 0.88f, B::Rifle); for (float x : {0.18f, 0.5f, 0.82f}) if (way == "detail") line(0.5f, 0.72f, x, 0.52f, ours), arrow(x, 0.52f, x, 0.14f, ours); else p.t.disc(X(0.5f), Y(0.16f), 7 * s, 0, ours), arrow(x, 0.66f, 0.5f + (x - 0.5f) * 0.35f, 0.26f, ours); if (way == "detail") dashes(0.52f, 0.08f, 0.92f, alpha(ours, 0.5f)), dashes(0.32f, 0.08f, 0.92f, alpha(ours, 0.5f)); }
    else if (way == "beside" || way == "ahead") { auto plane = [&](float x, float y, float k, uint32_t c) { line(x, y - 0.09f * k, x, y + 0.09f * k, c, 2), line(x - 0.05f * k, y - 0.01f, x + 0.05f * k, y - 0.01f, c, 2), line(x - 0.02f * k, y + 0.08f * k, x + 0.02f * k, y + 0.08f * k, c, 1.4f); }; for (float x : {0.38f, 0.5f, 0.62f}) plane(x, 0.74f, 1.7f, ours); if (way == "beside") for (float x : {0.24f, 0.76f, 0.30f, 0.70f}) plane(x, x < 0.28f || x > 0.72f ? 0.66f : 0.92f, 0.9f, ours); else for (float x : {0.30f, 0.43f, 0.57f, 0.70f}) plane(x, 0.24f, 0.9f, ours); plane(0.86f, 0.18f, 0.9f, theirs); }
    else if (way == "army") { dashes(0.36f, 0.08f, 0.92f, theirs), unit(0.5f, 0.22f, B::AntiTank, true), unit(0.35f, 0.86f, B::Tank), unit(0.65f, 0.86f, B::Rifle), arrow(0.12f, 0.80f, 0.44f, 0.28f, ours), arrow(0.88f, 0.80f, 0.56f, 0.28f, ours), arrow(0.35f, 0.70f, 0.35f, 0.48f, alpha(ours, 0.5f)); }
    else if (way == "far") { dashes(0.72f, 0.08f, 0.92f, theirs); line(0.10f, 0.22f, 0.90f, 0.22f, theirs); for (int i = 0; i < 12; ++i) line(0.12f + 0.07f * float(i), 0.17f, 0.12f + 0.07f * float(i), 0.27f, theirs, 1); arrow(0.30f, 0.96f, 0.46f, 0.32f, ours), arrow(0.70f, 0.96f, 0.54f, 0.32f, ours); }
    else if (way == "convoys") { for (int y = 0; y < 2; ++y) for (int x = 0; x < 5; ++x) p.t.box(X(0.26f + 0.10f * float(x)), Y(0.42f + 0.20f * float(y)), X(0.32f + 0.10f * float(x)), Y(0.49f + 0.20f * float(y)), ours); for (auto [x, y] : {std::pair{0.14f, 0.52f}, {0.86f, 0.52f}, {0.40f, 0.16f}, {0.62f, 0.90f}}) p.t.disc(X(x), Y(y), 3.4f * s, 0, ours); arrow(0.94f, 0.10f, 0.80f, 0.34f, theirs); }
    else if (way == "hunting") { p.t.disc(X(0.62f), Y(0.34f), 3.4f * s, theirs, 0), p.t.disc(X(0.62f), Y(0.34f), 15 * s, 0, alpha(theirs, 0.5f)); for (auto [x, y] : {std::pair{0.22f, 0.86f}, {0.34f, 0.90f}, {0.46f, 0.88f}}) p.t.disc(X(x), Y(y), 3.4f * s, 0, ours), arrow(x + 0.02f, y - 0.10f, x + 0.16f, 0.52f, ours); }
}
}  // namespace ui
