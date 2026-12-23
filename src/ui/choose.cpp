// The front page: the map is the menu. Two leaves of the calendar say when, six signs on their capitals say as whom, and a slip what that means.
// At the left lies what one needs besides. Begun anew out of a war it is the same page.
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "nation/nation.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include "app/cloth.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <fstream>

namespace ui {
using namespace campaign;
struct Who { std::string id, name, start, line, lacks, later; };          // later: why it cannot be begun yet
static const char* const kIds[] = {"1936-01-01", "1939-09-01"};

static const std::vector<Who>& whos() {
    static const std::vector<Who> all = [] {
        std::vector<Who> v;
        std::ifstream in(nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../countries/choose.tsv");
        for (std::string l; std::getline(in, l);) if (!l.empty() && l[0] != '#' && !l.starts_with("id\t")) {
            Who w;
            size_t at = 0;
            for (std::string* t : {&w.id, &w.name, &w.start, &w.line, &w.lacks, &w.later}) { const size_t e = std::min(l.find('\t', at), l.size()); *t = at < l.size() ? l.substr(at, e - at) : "", at = e + 1; }
            v.push_back(std::move(w));
        }
        if (v.empty()) for (const char* start : kIds) v.push_back({"DE", "Germany", start, "", "data/countries/choose.tsv is missing.", ""});           // never a page on which nothing can be begun
        return v;
    }();
    return all;
}
static std::vector<const Who*> of(int year) { std::vector<const Who*> v; for (auto& w : whos()) if (w.start == kIds[year]) v.push_back(&w); return v; }

// The land a country has at a start, on the ground of whichever war is loaded: Germany had taken Austria and the Czech lands between the two.
static bool owns(const Campaign& c, int cell, const std::string& name, bool early) {
    const auto& gr = *c.ground;
    if (c.nations[gr.home[size_t(cell)]].name != name) return false;
    if (!early || c.start / 24 < calendar::dayOf(1938, 1, 1) || !c.cabinets || gr.area.empty()) return true;
    const auto& d = *c.cabinets.data;
    for (size_t q = 0; q < d.table && q < c.cabinets.gives.size(); ++q) if (const auto& k = d.questions[q]; k.target >= 0 && k.claimant >= 0 && d.powers[size_t(k.claimant)].name == name)
        if (std::find(c.cabinets.gives[q].begin(), c.cabinets.gives[q].end(), gr.area[size_t(cell)]) != c.cabinets.gives[q].end()) return false;
    return true;
}
static void card(Paint& p, float x, float y, float h, uint32_t c, float a = 1) {            // its counter on the map; a: pale, where it cannot be begun yet
    const float w = h * 1.42f, b = std::max(1.0f, h * 0.06f);
    p.t.box(x - b, y - b, x + w + b, y + h + b, alpha(0xff1a1e21u, a)), p.t.box(x, y, x + w, y + h, alpha(0xffd4ebf2u, a)), p.t.box(x + b, y + b, x + w - b, y + h - b, alpha(c, a));
    p.t.line(x + b, y + b, x + w - b, y + h - b, b * 1.4f, alpha(0xffd4ebf2u, a)), p.t.line(x + b, y + h - b, x + w - b, y + b, b * 1.4f, alpha(0xffd4ebf2u, a));
}

// Over the player's own country, where its army stands.
void Ui::overOwn(app::Game& g) const {
    if (g.nation && g.war && g.war->nations[g.nation].name != "Germany") {
        // Where the middle of them is, whatever stands far off in Africa or on an island; somewhat to the right, for the papers lie at the left.
        std::vector<double> xs, ys;
        auto gather = [&](double x, double y, double within) {
            xs.clear(), ys.clear();
            for (auto& u : g.war->units) if (u.nation == g.nation && u.cell >= 0 && !u.gone_()) if (const Spot s = spot(g, u.cell); std::hypot(s.x - x, s.y - y) < within) xs.push_back(s.x), ys.push_back(s.y);
            std::sort(xs.begin(), xs.end()), std::sort(ys.begin(), ys.end());
        };
        gather(0, 0, 1e9);
        if (!xs.empty()) if (const double x = xs[xs.size() / 2], y = ys[ys.size() / 2]; true) gather(x, y, 8e5);
        if (!xs.empty()) {
            const size_t n = xs.size();
            const double wide = std::max((xs[n * 9 / 10] - xs[n / 10]) * 1.4, (ys[n * 9 / 10] - ys[n / 10]) * 2.1), far = std::clamp(wide, 1.0e6, 2.6e6);
            g.lookAt(xs[n / 2] - far * 0.04, ys[n / 2], far);
            return;
        }
    }
    double x, y;                                                // Germany: Poland, or in the years before the war itself and its neighbours
    const bool peace = g.start.starts_with("1936");
    map::project(peace ? 11.0 : 20.0, peace ? 50.6 : 51.9, x, y);
    g.lookAt(x, y, peace ? 1.7e6 : 1.15e6);
}
void Ui::beginAs(app::Game& g) {
    const auto six = of(year_);
    if (six.empty()) return;
    const Who& w = *six[size_t(std::clamp(who_, 0, int(six.size()) - 1))];
    if (!w.later.empty()) { sound::play(sound::Cue::Paper); return; }
    if (!parting(g)) return;
    g.start = year_ ? "" : kIds[0], g.country = w.name == "Germany" ? "" : w.name;
    if (std::string why; !g.newWar(&why)) { saidSaved_ = "It cannot be begun: " + why; return; }
    g.report("begins as " + w.name + ", " + (year_ ? "1939" : "1936"));
    begun_ = true, g.front = true, menu_ = NoPage, saved_.clear(), savesTop_ = 0;
    g.pace.notch[1] = year_ ? 0 : 1, g.pace.notch[2] = 2;
    overOwn(g), sound::play(sound::Cue::Paper);
}
bool Ui::chooseKey(int k, app::Game& g) {
    const int n = int(of(year_).size());
    if (!n) return false;
    if (k == SDLK_LEFT || k == SDLK_RIGHT) who_ = (who_ + (k == SDLK_RIGHT ? 1 : n - 1)) % n, sound::play(sound::Cue::Pencil);
    else if (k == SDLK_UP || k == SDLK_DOWN) year_ = !year_, sound::play(sound::Cue::Paper);
    else if (k == SDLK_RETURN) beginAs(g);
    else return false;
    return true;
}

void Ui::choosePage(Paint& p, app::Game& g) {
    // It must hold together at any size of text: the signs lie beside the names of the map, which do not grow with it.
    const float s = std::min(p.s, std::min(p.v.h / 700, p.v.w / 1240)), z = s / p.s, map = std::min(s, std::max(1.0f, p.v.h / 1080) * 1.1f), l = std::max(1.0f, s);
    const auto six = of(year_);
    if (six.empty() || !g.war) return;
    who_ = std::clamp(who_, 0, int(six.size()) - 1);
    const Who& on = *six[size_t(who_)];
    const Campaign& c = *g.war;
    const auto& gr = *c.ground;
    // Whose land the pointer is over: its sign grows, and a click chooses it.
    int over_ = -1;
    Spot at;
    if (!hot(mx_, my_) && p.v.pick(mx_, my_, at.x, at.y)) if (const int k = gr.cellAt(at.x, at.y); k >= 0 && gr.land[size_t(k)]) for (size_t i = 0; i < six.size(); ++i) if (owns(c, k, six[i]->name, !year_)) over_ = int(i);
    hots_.push_back({{0, 0, p.v.w, p.v.h}, [this, over_] { if (over_ >= 0) who_ = over_, sound::play(sound::Cue::Pencil); }, {}});
    for (int k : gr.landCells) if ((gr.x(k) + gr.y(k)) % 4 == 0 && owns(c, k, on.name, !year_)) {          // in pencil
        const Pixel a = p.at({gr.mapX(k) - 4000, gr.mapY(k) + 4000}), b = p.at({gr.mapX(k) + 4000, gr.mapY(k) - 4000});
        if (a.ok && b.ok && a.x > 0 && a.x < p.v.w && a.y > 0 && a.y < p.v.h) p.t.line(a.x, a.y, b.x, b.y, 1.5f * map, alpha(kBlue, 0.7f));
    }
    for (size_t i = 0; i < six.size(); ++i) for (auto& t : gr.cities) if (t.capital && c.nations[t.country].name == six[i]->name) {
        const Pixel q = p.at({gr.mapX(t.cell), gr.mapY(t.cell)});
        if (!q.ok) continue;
        const bool sel = int(i) == who_;
        const float pale = six[i]->later.empty() ? 1 : 0.45f;
        const float h = (sel ? 27 : int(i) == over_ ? 25 : 21) * map, y = q.y - 11 * map - h;                // above the dot; the name of the town lies to the right of it
        p.t.line(q.x, q.y, q.x, y + h, 1.6f * map, alpha(0xff1a1e21u, pale));
        card(p, q.x - h * 0.71f, y, h, app::clothOf(six[i]->name), pale);
        // Its name to the right, or to the left if a town's stands there.
        const float size = (sel ? 16 : 13.5f) * map / p.s, w = p.t.width(six[i]->name, {size * p.s, 0, 0, 0, Text::Typewriter}), rx = q.x + h * 0.71f + 6 * map, ly = q.x - h * 0.71f - 6 * map - w;
        auto free = [&](float x) { return std::none_of(g.names.begin(), g.names.end(), [&](auto& n) { return n.x0 < x + w && n.x1 > x && n.y0 < y + h * 0.9f && n.y1 > y + h * 0.15f; }); };
        const bool under = ly < 24 * s + 2 * 118 * s + 24 * s;      // the papers at the left lie over it there: then above the sign
        const float nx = free(rx) ? rx : under ? q.x - w / 2 : free(ly) ? ly : rx, ny = free(rx) || !under ? y + h * 0.66f : y - 5 * map;
        p.type(nx, ny, six[i]->name, size, alpha(sel || int(i) == over_ ? kBlue : kInk, pale < 1 ? 0.6f : 1), Left, kHalo);
        hots_.push_back({{std::min(nx, q.x - h * 0.8f), std::min(y - 3 * map, ny - 14 * map), std::max(nx + w, q.x + h * 0.8f), y + h + 3 * map}, [this, &g, i] {
            const bool again = who_ == int(i) && time_ - choseAt_ < 0.45;
            who_ = int(i), choseAt_ = time_, sound::play(sound::Cue::Pencil);
            if (again) beginAs(g);
        }, {}, "choose:" + six[i]->id});
    }
    // When.
    const float lx = 24 * s, lw = 118 * s, lh = 146 * s;
    for (int i = 0; i < 2; ++i) {
        const bool sel = i == year_;
        const float x0 = lx + float(i) * (lw + 12 * s), y0 = 22 * s + (sel ? 0 : 7 * s), mid = x0 + lw / 2, a = sel ? 1 : 0.55f;
        const Rect r{x0, y0, x0 + lw, y0 + lh};
        for (int d = 2; d > 0; --d) p.t.paper(r.x0 + float(d) * 2 * s, r.y0 + float(d) * 2.5f * s, r.x1 + float(d) * 2 * s, r.y1 + float(d) * 2.5f * s, kPaper, 4 * s, s, 30 + float(i * 3 + d));
        p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, (sel || r.has(mx_, my_) ? 11 : 5) * s, s, 30 + float(i * 3));
        p.t.box(r.x0, r.y0, r.x1, r.y0 + 26 * s, sel ? kRed : alpha(kFaint, 0.55f));
        p.sign(mid, r.y0 + 17.5f * s, i ? "SEPTEMBER" : "JANUARY", 12.5f * z, kPaper, Centre), p.type(mid, r.y0 + 90 * s, "1", 64 * z, alpha(kInk, a), Centre);
        p.sign(mid, r.y0 + 111 * s, i ? "Friday" : "Wednesday", 12 * z, alpha(kFaint, a), Centre), p.type(mid, r.y0 + 134 * s, i ? "1939" : "1936", 17 * z, alpha(kInk, a), Centre);
        hots_.push_back({r, [this, i] { year_ = i, sound::play(sound::Cue::Paper); }, {}, i ? "menu:New_war" : "menu:Before_the_war"});
    }
    // What else one may want: a war that was left, another, the settings, out.
    if (saved_.empty() && savesTop_ == 0) saved_ = g.saved(), savesTop_ = 1;
    const float mw = 2 * lw + 12 * s, my = 22 * s + lh + 26 * s;
    struct Item { const char* word; std::string small; std::function<void()> click; uint32_t ink; };
    std::vector<Item> items;
    if (begun_) items.push_back({"Carry on", "", [this, &g] { menu_ = NoPage, saved_.clear(), savesTop_ = 0, g.lookAt(leftX_, leftY_, leftDist_); }, kBlue});
    else items.push_back({"Continue", saved_.empty() ? "" : saved_[0].line, saved_.empty() ? std::function<void()>{} : [this, &g, path = saved_[0].path] {
        if (std::string error; g.load(path, error)) sound::play(sound::Cue::Paper); else saidSaved_ = "It cannot be opened: " + error;
    }, kBlue});
    items.push_back({"Open", "", saved_.empty() ? std::function<void()>{} : [this] { menu_ = Saves; }, kInk});
    items.push_back({"Settings", "", [this] { menu_ = Settings; }, kInk}), items.push_back({"Leave", "", [this, &g] { leave(g); }, kRed});
    float high = 16 * s;
    for (auto& i : items) high += (i.small.empty() ? 33 : 47) * s;
    p.sheet({lx, my, lx + mw, my + high + 18 * s}, 13);
    float y = my + 8 * s;
    for (auto& i : items) {
        const float h = (i.small.empty() ? 33 : 47) * s;
        const Rect r{lx + 6 * s, y, lx + mw - 6 * s, y + h};
        if (i.click && r.has(mx_, my_)) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        p.type(lx + 18 * s, y + 22 * s, i.word, 17 * z, i.click ? i.ink : alpha(kFaint, 0.5f));
        std::string t = i.small;
        while (t.size() > 4 && p.t.width(t, {12 * s, 0, 0, 0.012f, Text::Sign}) > mw - 36 * s) chop(t);
        p.sign(lx + 18 * s, y + 37 * s, t, 12 * z, kFaint);
        hots_.push_back({r, i.click, {}, std::string("menu:") + i.word});
        y += h;
    }
    const Rect cr{lx + 14 * s, y + 2 * s, lx + 150 * s, y + 18 * s};
    p.sign(lx + 18 * s, y + 14 * s, "Sources and licences", 11.5f * z, cr.has(mx_, my_) ? kBlue : kFaint), hots_.push_back({cr, [this] { menu_ = Credits, creditsTop_ = 0; }, {}, "menu:Sources"});
    // As whom.
    const float w = 440 * s, inner = w - 52 * s;
    const auto words = p.wrap(on.line, 15 * z, inner), lacks = on.lacks.empty() && on.later.empty() ? std::vector<std::string>{} : p.wrap(on.later.empty() ? on.lacks : on.later, 11.5f * z, inner);
    const std::string bad = saidSaved_ == "saved" ? "" : saidSaved_;
    const float h = (78 + float(words.size()) * 20 + (lacks.empty() ? 0 : 6 + float(lacks.size()) * 15) + (bad.empty() ? 0 : 18) + (on.later.empty() ? 52 : 14)) * s, x0 = p.v.w - 24 * s - w, y0 = p.v.h - 24 * s - h, x = x0 + 26 * s;
    p.sheet({x0, y0, x0 + w, y0 + h}, 14);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    card(p, x, y0 + 24 * s, 24 * s, app::clothOf(on.name), on.later.empty() ? 1 : 0.45f), p.type(x + 46 * s, y0 + 44 * s, on.name, 24 * z), p.type(x0 + w - 26 * s, y0 + 44 * s, year_ ? "1939" : "1936", 15 * z, kFaint, Right);
    p.t.box(x, y0 + 60 * s, x0 + w - 26 * s, y0 + 60 * s + l, alpha(kInk, 0.7f));
    y = y0 + 84 * s;
    for (auto& t : words) p.type(x, y, t, 15 * z), y += 20 * s;
    y += 4 * s;
    for (auto& t : lacks) p.type(x, y, t, 11.5f * z, kFaint), y += 15 * s;
    if (!bad.empty()) p.sign(x, y + 6 * s, bad, 12.5f * z, kRed);
    p.type(p.v.w - 26 * s, 52 * s, "The War in Europe", 30 * z, kPaper, Right);
    if (!on.later.empty()) return;                              // nothing to begin
    const Rect ok{x0 + w - 176 * s, y0 + h - 48 * s, x0 + w - 26 * s, y0 + h - 18 * s};
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, ok.has(mx_, my_) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed);
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 20 * s, "Begin", 16 * z, kRed, Centre);
    hots_.push_back({ok, [this, &g] { beginAs(g); }, {}, "choose:begin"});
}
}  // namespace ui
