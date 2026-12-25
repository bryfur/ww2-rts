// The world beyond the chart, under the pointer: whose land that is, and at a click a card about it. All of it from data/world, by way of map::Globe.
#include "paint.hpp"
#include "campaign/campaign.hpp"
#include "campaign/diplomacy.hpp"
#include "sound/cue.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace ui {
namespace {
std::string holderOf(const map::Globe& m, uint16_t realm, int e) {
    const map::Realm& r = m.realms[realm];
    return r.holder[e] != realm ? m.realms[r.holder[e]].name[e] : std::string();
}
std::string the(const std::string& n) { return n == "United Kingdom" || n == "Soviet Union" || n == "United States" || n == "Netherlands" || n == "Union of South Africa" ? "the " + n : n; }
// "Colony of the United Kingdom": what it is, and whose.
std::string standing(const map::Globe& m, uint16_t realm, int e) {
    const map::Realm& r = m.realms[realm];
    const std::string& k = r.kind[e];
    const std::string top = r.under[e] ? the(m.realms[r.under[e]].name[e]) : "";
    if (k == "state") return "Independent state";
    if (k == "dominion") return "Dominion under the British Crown";
    if (k == "mandate") return "Mandate of the League of Nations held by " + top;
    if (k == "condominium") return "Ruled by two powers, foremost " + top;
    if (k == "puppet") return "Set up and held by " + top;
    if (k == "warlord") return "Ruled by its own generals" + (top.empty() ? "" : ", part of " + top);
    if (k == "rebel") return "In revolt" + (top.empty() ? "" : " against " + top);
    if (k == "leased") return "Leased by " + top;
    if (k == "occupied") return "Occupied by " + top;
    if (k == "department") return "Part of " + top;
    if (k == "company") return "Ruled by a company under " + top;
    std::string w = k;
    if (!w.empty()) w[0] = char(std::toupper(w[0]));
    return top.empty() ? w : w + " of " + top;
}
std::string many(int64_t n) { return n >= 10000000 ? say("%.0f million people", double(n) / 1e6) : n >= 1000000 ? say("%.1f million people", double(n) / 1e6) : n >= 1000 ? say("%lld,%03lld people", (long long)(n / 1000), (long long)(n % 1000)) : say("%lld people", (long long)n); }
}  // namespace

class World : public app::Layer {
public:
    bool event(const SDL_Event& e, app::View& v, app::Game& g) override {
        const bool left = (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP) && e.button.button == SDL_BUTTON_LEFT;
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE && card_) return card_ = 0, true;
        if (!left || !open(v, g)) return false;
        if (card_ && box_.has(e.button.x, e.button.y)) { if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) { if (page_ && link_.has(e.button.x, e.button.y)) g.askedLand = page_; card_ = 0; } return true; }
        if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) { downX_ = e.button.x, downY_ = e.button.y; return false; }
        if (std::hypot(e.button.x - downX_, e.button.y - downY_) > 5 || g.pointX < 0) return false;       // the globe was turned, or a paper was meant
        const uint16_t a = landUnder(v, e.button.x, e.button.y);
        if (a && g.war && !g.lands.empty()) {                   // the pages of the countries lie open: to this one
            const auto& m = v.terrain.globe.map();
            if (const int n = campaign::landOf(*g.war, m, m.areas[a].owner[v.terrain.globe.era()], v.terrain.globe.era(), true)) { g.askedLand = n, card_ = 0; return false; }
        }
        if (a && a != card_) card_ = a, cardX_ = e.button.x, cardY_ = e.button.y, sound::play(sound::Cue::Paper), g.report("land " + v.terrain.globe.map().realms[v.terrain.globe.map().areas[a].owner[v.terrain.globe.era()]].name[v.terrain.globe.era()]);
        else card_ = 0;
        return false;                                           // the interface has seen the button go down and must see it come up
    }
    void overlay(app::View& v, app::Game& g) override {
        g.links.clear();
        if (!open(v, g)) { card_ = 0; return; }
        Paint p(v);
        if (card_ && landUnder(v, cardX_, cardY_) != card_) card_ = 0;           // the map has moved on under its needle: it speaks of a land that is not there any more
        if (card_) card(p, g);
        else if (g.pointX >= 0) if (const uint16_t a = landUnder(v, g.pointX, g.pointY)) tag(p, a, g.pointX, g.pointY);
    }

private:
    bool open(const app::View& v, const app::Game& g) const { return v.terrain.globe.begun() && !g.veiled && !g.sheet && v.camera.dist > 100000; }
    // The area under a point of the picture, if it lies beyond the chart: there the chart's own interface answers.
    uint16_t landUnder(app::View& v, float x, float y) const {
        map::ball::Dir u;
        double lon, lat;
        if (!Bend(v.camera).pick(v.camera, 2.0 * x / v.w - 1, 2.0 * y / v.h - 1, double(v.w) / v.h, u)) return 0;
        map::ball::lonLat(u, lon, lat);
        const auto& m = v.terrain.globe.map();
        const uint16_t a = m.areaAt(lon, lat);
        const bool chart = map::ball::charted(lon, lat);
        return a && m.areas[a].owner[v.terrain.globe.era()] && !(chart && v.camera.dist < 6.0e6) ? a : uint16_t(0);
    }
    void tag(Paint& p, uint16_t a, float x, float y) {
        const auto& m = p.v.terrain.globe.map();
        const int e = p.v.terrain.globe.era();
        const uint16_t realm = m.areas[a].owner[e];
        const uint16_t held = p.v.terrain.globe.holder(a);
        const bool changed = p.v.terrain.globe.changed(a);
        const auto* told = changed ? nullptr : m.occupied(a, e);
        const std::string name = m.realms[realm].name[e], line = changed && held != realm ? "Held by " + the(m.realms[held].name[e]) : told ? std::string(1, char(std::toupper(told->line[0]))) + told->line.substr(1) : standing(m, realm, e);
        const float s = p.s, w = std::max(p.t.width(name, {14 * s, 0, 0, 0, Text::Typewriter}), p.t.width(line, {12.5f * s, 0, 0, 0, Text::Typewriter})) + 34 * s, h = 41 * s;
        x = std::floor(x + 16 * s + w < p.v.w - 6 * s ? x + 16 * s : x - 12 * s - w), y = std::floor(std::min(y + 18 * s, p.v.h - h - 6 * s));
        p.t.paper(x, y, x + w, y + h, kPaper, 8 * s, s, 11);
        flag(p, a, x + 9 * s, y + 8 * s, 9 * s, h - 16 * s);
        p.type(x + 24 * s, y + 17 * s, name, 14), p.type(x + 24 * s, y + 33 * s, line, 12.5f, kFaint);
    }
    // Its colour on the globe, with the stripes of whoever holds it.
    void flag(Paint& p, uint16_t a, float x, float y, float w, float h) {
        const auto& m = p.v.terrain.globe.map();
        const int e = p.v.terrain.globe.era();
        const auto& r = m.realms[m.areas[a].owner[e]];
        const uint32_t own = r.colour, held = p.v.terrain.globe.holder(a) != m.areas[a].owner[e] ? m.realms[p.v.terrain.globe.holder(a)].colour : r.kind[e] == "puppet" && r.under[e] ? m.realms[r.under[e]].colour : own;
        for (int i = 0; i < 4; ++i) p.t.box(x, y + h * float(i) / 4, x + w, y + h * float(i + 1) / 4, i & 1 ? held : own);
        p.t.frame(x, y, x + w, y + h, std::max(1.0f, p.s * 0.8f), alpha(kInk, 0.6f));
    }
    void card(Paint& p, app::Game& g) {
        const auto& m = p.v.terrain.globe.map();
        const int e = p.v.terrain.globe.era();
        const uint16_t realm = m.areas[card_].owner[e];
        const map::Realm& r = m.realms[realm];
        const auto* told = p.v.terrain.globe.changed(card_) ? nullptr : m.occupied(card_, e);
        const float s = p.s, w = 372 * s, in = w - 30 * s;
        struct Row { std::string text; float size; uint32_t colour; float gap; };
        std::vector<Row> rows;
        auto put = [&](const std::string& t, float size, uint32_t c, float gap) { for (auto& l : p.wrap(t, size, in)) rows.push_back({l, size, c, gap}), gap = 0; };
        if (!r.native.empty() && r.native != r.name[e] && std::all_of(r.native.begin(), r.native.end(), [](char c) { return uint8_t(c) < 0xc6; })) put(r.native, 12.5f, kFaint, 0);      // our letters have no Chinese or Arabic
        put(standing(m, realm, e) + ".", 13, kInk, 3 * s);
        if (const std::string top = holderOf(m, realm, e); !top.empty() && r.under[e] != r.holder[e]) put("In the end under " + the(top) + ".", 13, kInk, 0);
        if (!r.government[e].empty()) put(r.government[e] + (r.government[e].back() == '.' ? "" : "."), 13, kInk, 3 * s);
        std::string facts = r.capital[e];
        if (r.people[e] > 0) facts += (facts.empty() ? "" : "; ") + many(r.people[e]);
        if (!facts.empty()) put(facts + ".", 13, kInk, 3 * s);
        if (told) put(told->text, 13, kRed, 7 * s);
        else if (const uint16_t held = p.v.terrain.globe.holder(card_); p.v.terrain.globe.changed(card_) && held != realm) put("Taken by " + the(m.realms[held].name[e]) + " in this war.", 13, kRed, 7 * s);
        // Whoever governs there is one with whom one can deal, in a war: the way to his page.
        page_ = g.war && g.nation ? campaign::landOf(*g.war, m, realm, e, true) : 0;
        if (page_ == g.nation) page_ = 0;
        const std::string way = page_ ? "Diplomacy with " + the(g.war->nations[size_t(page_)].name) : "";
        float h = (page_ ? 72 : 48) * s;
        for (auto& l : rows) h += 16.5f * s + l.gap;
        box_ = {std::floor(std::clamp(cardX_ + 22 * s, 6 * s, p.v.w - w - 6 * s)), 0, 0, 0};
        if (cardX_ + 22 * s + w > p.v.w - 6 * s) box_.x0 = std::floor(std::max(6 * s, cardX_ - 22 * s - w));
        box_.y0 = std::floor(std::clamp(cardY_ - h * 0.35f, 60 * s, std::max(60 * s, p.v.h - h - 60 * s))), box_.x1 = box_.x0 + w, box_.y1 = box_.y0 + h;
        p.t.line(cardX_, cardY_, cardX_ < box_.x0 ? box_.x0 + 4 * s : box_.x1 - 4 * s, box_.y0 + h * 0.35f, 1.2f * s, alpha(kInk, 0.7f)), p.t.disc(cardX_, cardY_, 3.2f * s, kRed, kCream);
        p.sheet(box_, 17);
        flag(p, card_, box_.x0 + 14 * s, box_.y0 + 14 * s, 13 * s, 17 * s);
        p.sign(box_.x0 + 35 * s, box_.y0 + 28 * s, r.name[e], 18);
        float y = box_.y0 + 46 * s;
        for (auto& l : rows) y += l.gap, p.type(box_.x0 + 15 * s, y, l.text, l.size, l.colour), y += 16.5f * s;
        link_ = {};
        if (page_) {
            y += 6 * s, link_ = {box_.x0 + 9 * s, y - 12 * s, box_.x1 - 9 * s, y + 8 * s};
            if (link_.has(g.pointX, g.pointY)) p.t.box(link_.x0, link_.y0, link_.x1, link_.y1, alpha(kInk, 0.08f));
            p.type(box_.x0 + 15 * s, y + 2 * s, way, 13, kBlue), g.links.push_back({"land:page:open", (link_.x0 + link_.x1) / 2, (link_.y0 + link_.y1) / 2});
        }
    }
    uint16_t card_ = 0;
    int page_ = 0;                                              // the country whose page the card leads to
    Rect link_{};
    float cardX_ = 0, cardY_ = 0, downX_ = -99, downY_ = -99;
    Rect box_{};
};
}  // namespace ui

std::unique_ptr<app::Layer> app::makeWorld() { return std::make_unique<ui::World>(); }
