// Where one begins and as whom.
#include "calendar.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <fstream>

namespace ui {
struct Who { std::string id, name, start, line, lacks; };
static const std::vector<Who>& whos() {
    static const std::vector<Who> all = [] {
        std::vector<Who> v;
        std::ifstream in("data/countries/choose.tsv");
        for (std::string l; std::getline(in, l);) if (!l.empty() && l[0] != '#' && !l.starts_with("id\t")) {
            Who w;
            std::string* to[] = {&w.id, &w.name, &w.start, &w.line, &w.lacks};
            size_t at = 0;
            for (auto* t : to) { const size_t e = std::min(l.find('\t', at), l.size()); *t = l.substr(std::min(at, l.size()), e - std::min(at, l.size())), at = e + 1; }
            v.push_back(w);
        }
        return v;
    }();
    return all;
}
static uint32_t cloth(const std::string& id) { return id == "DE" ? 0xff4b5548u : id == "SU" ? 0xff24247au : id == "FR" ? 0xff8a4a2cu : id == "GB" ? 0xff3f6c8cu : id == "IT" ? 0xff4a6e3au : id == "ES" ? 0xff2f6fb0u : 0xff5e6468u; }
static void chip(Paint& p, float x, float y, float h, uint32_t c) {            // its counter on the map
    const float w = h * 1.42f, b = std::max(1.0f, h * 0.06f);
    p.t.box(x - b, y - b, x + w + b, y + h + b, 0xff1a1e21u), p.t.box(x, y, x + w, y + h, 0xffd4ebf2u), p.t.box(x + b, y + b, x + w - b, y + h - b, c);
    p.t.line(x + b, y + b, x + w - b, y + h - b, b * 1.4f, 0xffd4ebf2u), p.t.line(x + b, y + h - b, x + w - b, y + b, b * 1.4f, 0xffd4ebf2u);
}
static void leaf(Paint& p, Rect t, const char* month, const char* day, const char* year, bool on, float seed) {
    const float s = p.s * (t.x1 - t.x0) / (138 * p.s);
    p.t.paper(t.x0, t.y0, t.x1, t.y1, kPaper, (on ? 12 : 5) * p.s, p.s, seed);
    p.t.box(t.x0, t.y0, t.x1, t.y0 + 30 * s, on ? kRed : alpha(kFaint, 0.6f));
    const float mid = (t.x0 + t.x1) / 2, z = s / p.s;
    p.sign(mid, t.y0 + 20 * s, month, 14 * z, kPaper, Centre), p.type(mid, t.y0 + 104 * s, day, 76 * z, on ? kInk : kFaint, Centre), p.type(mid, t.y0 + 148 * s, year, 19 * z, on ? kInk : kFaint, Centre);
}
static const char* const kIds[] = {"1936-01-01", "1939-09-01"};

void Ui::choosePage(Paint& p, app::Game& g) {
    static const int style = std::getenv("WW2_PICK") ? std::atoi(std::getenv("WW2_PICK")) : 1;
    const float s = p.s, l = std::max(1.0f, s);
    std::vector<const Who*> six;
    for (auto& w : whos()) if (w.start == kIds[year_]) six.push_back(&w);
    if (six.empty()) return;
    who_ = std::clamp(who_, 0, int(six.size()) - 1);
    const Who& on = *six[size_t(who_)];
    if (style == 1) {                                           // the map is the menu: the land one points at is hatched, a slip says the rest
        const auto& gr = *g.war->ground;
        int nation = -1;
        for (size_t i = 1; i < g.war->nations.size(); ++i) if (g.war->nations[i].name == on.name) nation = int(i);
        for (int c : gr.landCells) if (gr.home[size_t(c)] == nation && (gr.x(c) + gr.y(c)) % 4 == 0) {
            const Pixel a = p.at({gr.mapX(c) - 4000, gr.mapY(c) + 4000}), b = p.at({gr.mapX(c) + 4000, gr.mapY(c) - 4000});
            if (a.ok && b.ok) p.t.line(a.x, a.y, b.x, b.y, 1.5f * s, alpha(kBlue, 0.75f));
        }
        for (size_t i = 0; i < six.size(); ++i) for (auto& t : gr.cities) if (t.capital && t.country < g.war->nations.size() && g.war->nations[t.country].name == six[i]->name) {
            const Pixel q = p.at({gr.mapX(t.cell), gr.mapY(t.cell)});
            if (!q.ok) continue;
            const float h = (int(i) == who_ ? 30 : 23) * s;
            p.t.line(q.x, q.y, q.x, q.y - 12 * s, 1.6f * s, 0xff1a1e21u);
            chip(p, q.x - h * 0.71f, q.y - 12 * s - h, h, cloth(six[i]->id));
            p.type(q.x, q.y - 18 * s - h, six[i]->name, int(i) == who_ ? 17 : 14, int(i) == who_ ? kBlue : kInk, Centre, kHalo);
        }
        const Rect r{24 * s, 24 * s, 330 * s, 214 * s};
        for (int i = 0; i < 2; ++i) { const float x = r.x0 + float(i) * 152 * s; leaf(p, {x, r.y0 + (i == year_ ? 0 : 10 * s), x + 138 * s, r.y0 + 172 * s + (i == year_ ? 0 : 10 * s)}, i ? "SEPTEMBER" : "JANUARY", "1", i ? "1939" : "1936", i == year_, 30 + float(i)); }
        const float w = 420 * s, x0 = p.v.w - 24 * s - w, h = 196 * s, y0 = p.v.h - 24 * s - h;
        p.sheet({x0, y0, x0 + w, y0 + h}, 14);
        chip(p, x0 + 26 * s, y0 + 26 * s, 24 * s, cloth(on.id)), p.type(x0 + 72 * s, y0 + 46 * s, on.name, 24);
        p.t.box(x0 + 26 * s, y0 + 62 * s, x0 + w - 26 * s, y0 + 62 * s + l, alpha(kInk, 0.7f));
        float y = y0 + 86 * s;
        for (auto& t : p.wrap(on.line, 15, w - 52 * s)) p.type(x0 + 26 * s, y, t, 15), y += 20 * s;
        if (!on.lacks.empty()) { float ly = y0 + h - 40 * s; for (auto& t : p.wrap(on.lacks, 12.5f, w - 200 * s)) p.sign(x0 + 26 * s, ly, t, 12.5f, kFaint), ly += 15 * s; }
        button(p, {x0 + w - 146 * s, y0 + h - 54 * s, x0 + w - 26 * s, y0 + h - 24 * s}, "Begin", 0, false, [] {}, kRed, "choose:begin");
        return;
    }
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    if (style == 2) {                                           // six files on the table, the chosen one drawn out
        const float w = 176 * s, gap = 14 * s, all = 6 * w + 5 * gap, x0 = p.v.w / 2 - all / 2, y0 = p.v.h / 2 - 60 * s;
        for (int i = 0; i < 2; ++i) { const float x = p.v.w / 2 + (i ? 12 : -124) * s; leaf(p, {x, y0 - 178 * s, x + 112 * s, y0 - 38 * s}, i ? "SEPTEMBER" : "JANUARY", "1", i ? "1939" : "1936", i == year_, 30 + float(i)); }
        for (size_t i = 0; i < six.size(); ++i) {
            const bool sel = int(i) == who_;
            const float x = x0 + float(i) * (w + gap), up = sel ? 22 * s : 0;
            const Rect f{x, y0 - up, x + w, y0 + 232 * s - up};
            const uint32_t manila = rgb(0xd9c08c);
            p.t.paper(f.x0 + 10 * s, f.y0 - 16 * s, f.x0 + 92 * s, f.y0 + 6 * s, manila, 3 * s, s, 40 + float(i));       // its tab
            p.t.paper(f.x0, f.y0, f.x1, f.y1, manila, (sel ? 14 : 6) * s, s, 50 + float(i));
            p.sign(f.x0 + 18 * s, f.y0 - 1 * s, year_ ? "1939" : "1936", 12, kInk);
            chip(p, f.x0 + 14 * s, f.y0 + 20 * s, 26 * s, cloth(six[i]->id));
            float y = f.y0 + 74 * s;
            for (auto& t : p.wrap(six[i]->name, 17, w - 24 * s)) p.type(f.x0 + 14 * s, y, t, 17), y += 20 * s;
            p.t.box(f.x0 + 14 * s, y - 8 * s, f.x1 - 14 * s, y - 8 * s + l, alpha(kInk, 0.6f)), y += 12 * s;
            for (auto& t : p.wrap(six[i]->line, 12.5f, w - 26 * s)) p.type(f.x0 + 14 * s, y, t, 12.5f), y += 16 * s;
            if (sel) button(p, {f.x0 + 14 * s, f.y1 - 40 * s, f.x1 - 14 * s, f.y1 - 14 * s}, "Begin", 0, false, [] {}, kRed, "choose:begin");
        }
        return;
    }
    // One sheet, a table: who, and when. One click begins.
    const float w = 760 * s, h = 484 * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2), x = x0 + 36 * s, e = x0 + w - 36 * s, first = x + 186 * s, col = (e - first) / 2;
    p.sheet({x0, y0, x0 + w, y0 + h}, 14);
    p.type(x, y0 + 56 * s, "The War in Europe", 26);
    for (int i = 0; i < 2; ++i) p.type(first + float(i) * col + 8 * s, y0 + 92 * s, i ? "1 September 1939" : "1 January 1936", 15, kRed);
    float y = y0 + 102 * s;
    for (size_t i = 0; i < six.size(); ++i) {
        p.t.box(x, y, e, y + l, kRule);
        chip(p, x, y + 19 * s, 20 * s, cloth(six[i]->id)), p.type(x + 40 * s, y + 35 * s, six[i]->name, 15);
        for (int k = 0; k < 2; ++k) {
            const Rect c{first + float(k) * col, y + 3 * s, first + float(k + 1) * col - 6 * s, y + 55 * s};
            if (int(i) == who_ && k == year_) p.t.box(c.x0, c.y0, c.x1, c.y1, kWash);
            const Who* it = nullptr;
            for (auto& q : whos()) if (q.id == six[i]->id && q.start == kIds[k]) it = &q;
            float ty = y + 21 * s;
            if (it) for (auto& t : p.wrap(it->line, 12.5f, col - 22 * s)) p.type(c.x0 + 8 * s, ty, t, 12.5f, int(i) == who_ && k == year_ ? kBlue : kInk), ty += 15 * s;
        }
        y += 58 * s;
    }
}
}  // namespace ui
