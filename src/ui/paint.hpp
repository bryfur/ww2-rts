// The interface's hand: paper, ink, blue pencil for our side and red for the enemy, as on a German staff map of 1939.
#pragma once
#include "spot.hpp"
#include "app/game.hpp"
#include <string>

namespace ui {
constexpr uint32_t rgb(uint32_t hex, uint32_t alpha = 255) { return alpha << 24 | (hex & 255) << 16 | (hex & 0xff00) | hex >> 16; }
constexpr uint32_t alpha(uint32_t c, float a) { return (c & 0xffffff) | uint32_t(float(c >> 24) * a) << 24; }
constexpr uint32_t mix(uint32_t a, uint32_t b, float k) { uint32_t o = 0; for (int i = 0; i < 32; i += 8) o |= uint32_t(float(a >> i & 255) * (1 - k) + float(b >> i & 255) * k + 0.5f) << i; return o; }
constexpr uint32_t kPaper = rgb(0xeadfc4), kInk = rgb(0x2c2822), kFaint = rgb(0x7d7259), kRule = rgb(0xbfb190), kBlue = rgb(0x1d4aa6), kRed = rgb(0xb4362a), kHalo = rgb(0xf6efdc, 210), kWash = rgb(0x6b98dc, 105);

constexpr uint32_t kWell = rgb(0x55704a), kAmber = rgb(0xc08a2b);        // bars that say how things stand: well, and not so well; badly is kRed
constexpr uint32_t kCream = rgb(0xf3e9d2), kNight = rgb(0x0f0d0c), kTicket = rgb(0xc03a2c);        // the title, the menus and whatever lies straight on the picture: src/ui/title.cpp

struct Rect { float x0, y0, x1, y1; bool has(float x, float y) const { return x >= x0 && x < x1 && y >= y0 && y < y1; } };
struct Pixel { float x = 0, y = 0; bool ok = false; };
std::string say(const char* format, ...) __attribute__((format(printf, 1, 2)));
void chop(std::string& s);                                      // the last letter off, however many bytes it has
std::string clock(double minutes);                              // since midnight, as 08:05

enum Align { Left, Centre, Right };

struct Paint {
    app::View& v;
    Text& t;
    float s;                                                    // pixels per unit of layout
    float dark = 0;                                             // 0 by day, 1 at night: the pencil needs a paler ground under it then
    float drawn = 1;                                            // how much of every stroke the pencil has done yet
    explicit Paint(app::View& view);
    static std::vector<app::Game::Target>* said;                // where all that is written is noted down, for scripts

    float type(float x, float y, std::string_view w, float size, uint32_t c = kInk, Align a = Left, uint32_t halo = 0);      // typewriter
    float sign(float x, float y, std::string_view w, float size, uint32_t c = kInk, Align a = Left, uint32_t halo = 0);      // drawing office
    float head(float x, float y, std::string_view w, float size, uint32_t c = kInk, Align a = Left, bool worn = false);             // our own lettering, all capitals, for titles and the names of countries; the letters stand 0.7 of `size` high
    float headWidth(std::string_view w, float size) const;
    // The heading of a page or a slip: our lettering, smaller if it does not fit into `room` pixels; a name with letters we have not drawn stands in typewriter.
    float title(float x, float y, std::string_view w, float size, uint32_t c = kInk, float room = 0);
    // The emblem of a country, round, by the map's name for it: src/ui/emblems.cpp. alpha below 1: pale, one that cannot be chosen.
    void emblem(float x, float y, float r, const std::string& country, float alpha = 1);
    static bool known(const std::string& country);              // that there is an emblem of it
    static int today;                                           // the day of the calendar it is, for a country whose colours have changed
    std::vector<std::string> wrap(std::string_view w, float size, float width) const;       // typewriter lines
    std::vector<std::string> lines(std::string_view w, float size, float width) const;      // the same in the drawing office's hand (sign)
    void sheet(Rect r, float seed);
    void gauge(Rect r, float share, uint32_t c);                // flat; kWell turns amber by itself below three fifths
    void unit(float x, float y, float h, sim::Branch b, uint32_t c, uint32_t fill, bool unknown = false);   // tactical sign, centred
    void vehicles(float x, float y, int running, int broken, int wrecked);      // little hulls: whole, broken, burnt out
    void cross(float x, float y, float r, float w, uint32_t c) { t.line(x - r, y - r, x + r, y + r, w, c), t.line(x - r, y + r, x + r, y - r, w, c); }

    // On the ground
    Pixel at(Spot p) const;
    double metresPerPixel() const { return v.camera.dist * Camera::pixel(v.h); }
    void stroke(const std::vector<Pixel>& p, float w0, float w1, const Text::Pen& pen);
    void arrow(std::vector<Pixel> p, float w0, float w1, float head, const Text::Pen& pen);
    std::vector<Pixel> path(const std::vector<Spot>& p) const;                  // follows the ground between the points
    std::vector<Pixel> ring(Spot c, double rx, double ry, double angle = 0) const;
};
}  // namespace ui
