// The buttons of the table: at top left one for every page the player can open, at bottom right what the map shows. A button does what its key does, by sending that key
// (Game::press), so that the two cannot come to mean different things; the pages without a key are opened here. Each says its name, and the key when the pointer lies on it.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace ui {
constexpr float kEdge = 12, kWord = 11.5f;

// Small signs, drawn with the pen: the first six are those of pageIcon().
void glyph(Paint& p, float x, float y, Sign what, uint32_t ink, uint32_t ground) {
    const float s = p.s;
    auto box = [&](float x0, float y0, float x1, float y1, uint32_t c) { p.t.box(x + x0 * s, y + y0 * s, x + x1 * s, y + y1 * s, c); };
    auto line = [&](float x0, float y0, float x1, float y1, float w) { p.t.line(x + x0 * s, y + y0 * s, x + x1 * s, y + y1 * s, w * s, ink); };
    switch (what) {
    case Sign::Flag: box(-5, -7, -3.4f, 7, ink), box(-3.4f, -6.5f, 6, 0.5f, alpha(ink, 0.8f)); break;
    case Sign::Aircraft: p.t.line(x, y - 7 * s, x, y + 7 * s, 2.6f * s, ink), box(-7.5f, -3, 7.5f, -0.4f, ink), box(-3, 4.6f, 3, 6.4f, ink); break;
    case Sign::Anchor:
        line(0, -4, 0, 6.5f, 1.8f), box(-3.5f, -3, 3.5f, -1.4f, ink), p.t.disc(x, y - 5.5f * s, 2.2f * s, ground, ink);
        line(0, 6.5f, -5, 3, 1.8f), line(0, 6.5f, 5, 3, 1.8f), line(-5, 3, -5.2f, 0.5f, 1.6f), line(5, 3, 5.2f, 0.5f, 1.6f);
        break;
    case Sign::Works:                                           // a hall with its saw-tooth roof, and the chimney
        box(-8, 1, 8, 7, ink), box(4.6f, -8, 7, 1, ink);
        for (float a : {-8.0f, -3.8f, 0.4f}) for (float k = 0; k < 4.2f; k += 0.7f) box(a + k, 1 - 4.6f * (1 - k / 4.2f), a + k + 0.75f, 1.2f, ink);
        break;
    case Sign::Flask:                                           // a flask, and what is in it
        box(-2.4f, -8.5f, 2.4f, -6.9f, ink), line(-1.5f, -7, -1.5f, -2.5f, 1.5f), line(1.5f, -7, 1.5f, -2.5f, 1.5f), line(-1.5f, -2.5f, -6.4f, 6.4f, 1.6f), line(1.5f, -2.5f, 6.4f, 6.4f, 1.6f), box(-6.8f, 5.6f, 6.8f, 7.4f, ink);
        for (float k = 0; k < 4.6f; k += 0.7f) box(-3.0f - k * 0.62f, 1.4f + k, 3.0f + k * 0.62f, 2.2f + k, alpha(ink, 0.85f));
        break;
    case Sign::Aim:
        p.t.disc(x, y, 7.2f * s, ink, 0), p.t.disc(x, y, 5.6f * s, ground, 0), p.t.disc(x, y, 2.4f * s, ink, 0);
        line(-9, 0, -4, 0, 1.4f), line(4, 0, 9, 0, 1.4f), line(0, -9, 0, -4, 1.4f), line(0, 4, 0, 9, 1.4f);
        break;
    case Sign::Ways:                                            // a signpost
        box(-0.9f, -8, 0.9f, 8, ink), box(-0.9f, -7, 6, -3.2f, ink), line(5.6f, -6.6f, 8, -5.1f, 1.5f), line(8, -5.1f, 5.6f, -3.6f, 1.5f);
        box(-6, -1.6f, 0.9f, 2.2f, ink), line(-5.6f, -1.2f, -8, 0.3f, 1.5f), line(-8, 0.3f, -5.6f, 1.8f, 1.5f);
        break;
    case Sign::Stones:                                          // steps that lead up
        line(-8, 6.5f, -3, 3, 1.4f), line(-3, 3, 2.5f, -1, 1.4f), line(2.5f, -1, 7.5f, -6, 1.4f);
        for (auto [a, b] : {std::pair{-8.0f, 6.5f}, {-3.0f, 3.0f}, {2.5f, -1.0f}}) p.t.disc(x + a * s, y + b * s, 2.7f * s, ink, 0);
        p.t.disc(x + 7.5f * s, y - 6 * s, 3.4f * s, ink, 0), p.t.disc(x + 7.5f * s, y - 6 * s, 1.7f * s, ground, 0);
        break;
    case Sign::Troops:
        p.t.frame(x - 8.5f * s, y - 5.5f * s, x + 8.5f * s, y + 5.5f * s, 1.6f * s, ink), line(-8, -5, 8, 5, 1.3f), line(-8, 5, 8, -5, 1.3f);
        break;
    case Sign::Page:
        p.t.frame(x - 6 * s, y - 7.5f * s, x + 6 * s, y + 7.5f * s, 1.4f * s, ink);
        for (float a : {-4.0f, -1.0f, 2.0f}) box(-3.6f, a, 3.6f, a + 1.3f, ink);
        box(-3.6f, 4.6f, 1, 5.9f, ink);
        break;
    case Sign::Moon: p.t.disc(x - s, y, 7 * s, ink, 0), p.t.disc(x + 2.6f * s, y - 1.6f * s, 6 * s, ground, 0); break;
    case Sign::Bars: for (float a : {-5.6f, -0.9f, 3.8f}) box(-7, a, 7, a + 1.9f, ink); break;
    case Sign::Europe:                                          // a folded map with a way on it
        p.t.frame(x - 8 * s, y - 6 * s, x + 8 * s, y + 6 * s, 1.4f * s, ink), box(-3.2f, -6, -2.3f, 6, alpha(ink, 0.6f)), box(2.3f, -6, 3.2f, 6, alpha(ink, 0.6f));
        line(-6, 3.4f, -0.5f, -1, 1.5f), line(-0.5f, -1, 5.6f, -3.2f, 1.5f);
        break;
    case Sign::Lorry:
        box(-8, -5, 2.4f, 3, ink), box(3.2f, -2, 8, 3, ink), p.t.disc(x - 4.6f * s, y + 4 * s, 2.3f * s, ink, ground), p.t.disc(x + 5 * s, y + 4 * s, 2.3f * s, ink, ground);
        break;
    case Sign::Lands:                                           // two countries and the border between them
        p.t.frame(x - 8 * s, y - 6 * s, x + 8 * s, y + 6 * s, 1.4f * s, ink), box(-7, -5, -0.6f, 5, alpha(ink, 0.45f)), box(-0.8f, -6, 0.8f, 6, ink);
        break;
    case Sign::Arrow: line(-7.5f, 5, 4, -3, 2.6f), line(5.6f, -4.2f, -0.6f, -5, 2), line(5.6f, -4.2f, 3.6f, 1.8f, 2); break;
    case Sign::Cloud:
        p.t.disc(x - 3.6f * s, y - 1.5f * s, 3.6f * s, ink, 0), p.t.disc(x + 1.4f * s, y - 3.4f * s, 4.6f * s, ink, 0), p.t.disc(x + 5.2f * s, y - 0.8f * s, 3.0f * s, ink, 0), box(-4, -2, 5.4f, 2, ink);
        line(-3.6f, 4.2f, -5, 7.6f, 1.5f), line(0.8f, 4.2f, -0.6f, 7.6f, 1.5f), line(5.2f, 4.2f, 3.8f, 7.6f, 1.5f);
        break;
    case Sign::Eye:                                             // field glasses
        p.t.disc(x - 4.4f * s, y + 2.6f * s, 4.2f * s, ink, 0), p.t.disc(x + 4.4f * s, y + 2.6f * s, 4.2f * s, ink, 0), p.t.disc(x - 4.4f * s, y + 2.6f * s, 2.1f * s, ground, 0), p.t.disc(x + 4.4f * s, y + 2.6f * s, 2.1f * s, ground, 0);
        box(-6.4f, -6.6f, -2.4f, 0, ink), box(2.4f, -6.6f, 6.4f, 0, ink), box(-2.6f, -3.4f, 2.6f, -1, ink);
        break;
    case Sign::Recruit:                                         // a man in a helmet
        p.t.disc(x, y - 3.6f * s, 3.7f * s, ink, 0), p.t.disc(x, y - 5 * s, 4.6f * s, ink, 0), box(-6.4f, -5, 6.4f, -3.3f, ink), box(-1.7f, -1, 1.7f, 3, ink);
        for (float k = 0; k < 6; k += 0.7f) box(-3.6f - std::min(3.6f, k * 1.5f), 1.8f + k, 3.6f + std::min(3.6f, k * 1.5f), 2.6f + k, ink);
        break;
    case Sign::Barrel:
        box(-5.2f, -7.6f, 5.2f, 7.6f, ink), box(-6.2f, -5.2f, 6.2f, 5.2f, ink), box(-6.2f, -3, 6.2f, -1.9f, ground), box(-6.2f, 1.9f, 6.2f, 3, ground);
        break;
    case Sign::Swap:                                            // goods against goods
        line(-7.5f, -3.4f, 5.4f, -3.4f, 2.3f), line(7.4f, -3.4f, 3, -7.2f, 2.1f), line(7.4f, -3.4f, 3, 0.2f, 2.1f);
        line(7.5f, 4, -5.4f, 4, 2.3f), line(-7.4f, 4, -3, 0.4f, 2.1f), line(-7.4f, 4, -3, 7.6f, 2.1f);
        break;
    case Sign::Hall:                                            // columns under a gable
        for (float k = 0; k < 4.2f; k += 0.6f) box(-1 - k * 1.75f, -8 + k, 1 + k * 1.75f, -7.2f + k, ink);
        for (float a : {-6.6f, -2.6f, 1.0f, 5.0f}) box(a, -2.6f, a + 1.8f, 4.4f, ink);
        box(-8.4f, 5.2f, 8.4f, 7.4f, ink);
        break;
    case Sign::Spade: line(0, -8, 0, 1, 1.8f), line(-3, -8, 3, -8, 1.8f), box(-4, 1, 4, 5, ink), line(-3.4f, 5, 0, 8, 2), line(3.4f, 5, 0, 8, 2); break;
    case Sign::Papers: p.t.frame(x - 7 * s, y - 7 * s, x + 3 * s, y + 4 * s, 1.4f * s, ink), box(-3, -3, 7.4f, 7.4f, ground), p.t.frame(x - 3 * s, y - 3 * s, x + 7 * s, y + 7 * s, 1.4f * s, ink); break;
    }
}

// The key as it lies on this player's board, whatever he has put where.
static std::string keyName(const app::Game& g, SDL_Keycode usual) {
    SDL_Keycode k = usual;
    for (int i = 0; i < app::Keys::kAll; ++i) if (app::Keys::of(i).usual == usual) k = g.keys.now[i];
    const char* n = SDL_GetKeyName(k);
    return n ? n : "";
}

float Ui::clockLeft(const Paint& p) const { return std::floor(std::max(p.v.w / 2 - kClock / 2 * p.s, barEnd_ + 8 * p.s)); }
Rect Ui::skyStrip(const Paint& p) const { return {p.v.w - (kEdge + 280) * p.s, 6 * p.s, p.v.w - kEdge * p.s, 50 * p.s}; }
// Paths and Decisions: two sheets of one office. The one that lies on top has the other's name beside its own.
void Ui::governmentOpen(app::Game& g) {
    if (pathsOpen_ || couldOpen_) { pathsOpen_ = couldOpen_ = false, g.refused.clear(), sound::play(sound::Cue::Slide); return; }
    const auto& c = g.war->cabinets;
    const bool any = c && g.nation && c.power[g.nation] >= 0 && std::any_of(c.data->paths.begin(), c.data->paths.end(), [&](auto& q) { return q.here && q.power == c.power[g.nation]; });
    g.press.push_back(any && turn_.key != "could" ? SDLK_F2 : SDLK_U);
}
void Ui::governmentHead(Paint& p, app::Game& g, float x, float y, bool paths) {
    const float s = p.s;
    const auto& c = g.war->cabinets;
    const bool any = c && g.nation && c.power[g.nation] >= 0 && std::any_of(c.data->paths.begin(), c.data->paths.end(), [&](auto& q) { return q.here && q.power == c.power[g.nation]; });
    for (int i = any ? 0 : 1; i < 2; ++i) {
        const char* const word = i ? "Decisions" : "Paths";
        const bool here = paths == !i;
        const float w = p.headWidth(word, 32);
        const Rect r{x - 6 * s, y - 28 * s, x + w + 6 * s, y + 8 * s};
        p.title(x, y, word, 32, here ? kInk : over(r) ? kBlue : alpha(kInk, 0.32f));
        if (here) p.t.box(x, y + 8 * s, x + w, y + 11 * s, kTicket);
        else hots_.push_back({r, [this, &g, i] { pathsOpen_ = couldOpen_ = false, g.refused.clear(), g.press.push_back(i ? SDLK_U : SDLK_F2); }, {}, i ? "government:decisions" : "government:paths"});
        x += w + 30 * s;
    }
}

void Ui::hudButton(Paint& p, app::Game& g, Rect r, const Button& b) {
    const float s = p.s, cx = (r.x0 + r.x1) / 2;
    const bool near = over(r) && b.live, down = b.live && time_ - pressedAt_ < 0.13 && pressed_.x0 == r.x0 && pressed_.y0 == r.y0;
    float& k = wayLit_["hud:" + b.name];                        // lit up and gone out softly, as on the title
    k = moves_ ? k + std::clamp((near ? 1.0f : 0.0f) - k, -p.v.dt * 9, p.v.dt * 9) : near ? 1.0f : 0.0f;
    if (b.on) p.t.box(r.x0 + s, r.y0 + s, r.x1 - s, r.y1 - s, kInk);
    else if (k > 0.01f) p.t.box(r.x0 + s, r.y0 + s, r.x1 - s, r.y1 - s, alpha(kInk, 0.10f * k)), p.t.box(r.x0 + s, r.y1 - 3.5f * s, r.x1 - s, r.y1 - s, alpha(kTicket, k));
    const uint32_t ink = b.on ? kCream : b.live ? kInk : alpha(kInk, 0.28f);
    Paint big = p;
    big.s *= 1.32f;
    glyph(big, cx, b.word.empty() ? (r.y0 + r.y1) / 2 + (down ? s : 0) : r.y0 + (down ? 18.5f : 17.5f) * s, b.sign, ink, b.on ? kInk : kPaper);
    if (!b.word.empty()) p.sign(cx, r.y1 - 7 * s, b.word, b.size, ink, Centre);
    if (b.count == ".") p.t.disc(cx + 14 * s, r.y0 + 8 * s, 4 * s, kBlue, kPaper);        // its staff has a proposal: propose.cpp
    else if (!b.count.empty()) p.t.disc(cx + 14 * s, r.y0 + 8 * s, 6.8f * s, kTicket, kPaper), p.sign(cx + 14 * s, r.y0 + 12 * s, b.count, 11, kCream, Centre);
    if (over(r) && !b.on) hint_ = b.live || b.why.empty() ? b.hint + (b.key ? " (" + keyName(g, b.key) + ")" : "") : b.hint + ": " + b.why;
    std::function<void()> click;
    if (b.live) click = b.click ? b.click : [&g, key = b.key] { g.press.push_back(key); };
    if (b.live && works_.open && b.sign != Sign::Works && b.sign != Sign::Recruit && b.sign != Sign::Barrel && b.sign != Sign::Swap) click = [this, go = click] { works_.open = false, go(); };
    if (b.live && intel_.open && b.sign != Sign::Eye) click = [this, go = click] { intel_.open = false, go(); };
    if (b.live && lab_.open && b.sign != Sign::Flask) click = [this, go = click] { lab_.open = false, go(); };        // the bar stays in sight over a menu of the economy
    hots_.push_back({r, std::move(click), {}, b.name});
}

int Ui::armyWaits(const app::Game& g) const { return g.war->waits ? waitingFor(g) : 0; }        // a quiet front can wait: its slip comes by itself, and until then its number stands on the paper alone
void Ui::putDown(app::Game& g) {
    if (g.squadron >= 0) chooseSea(g, -1);
    tool_ = Tool::None, fleet_ = -1, airHq_ = -1, giving_ = false, standings_.clear(), flights_.clear();
}
void Ui::deskRow(Paint& p, app::Game& g, Rect r) {
    const campaign::Campaign& c = *g.war;
    struct Link { const char* word; const char* name; const char* hint; int count; bool on; std::function<void()> click; };
    std::vector<Link> all{{"Orders", "hud:orders", "Your orders, and armies that wait for one", c.waits ? waitingFor(g) : 0, ordersOpen_, [this] { ordersOpen_ = !ordersOpen_, ordersTop_ = 0; }}};
    if (c.calms) if (const auto quiet = lulls(g); !quiet.empty()) {     // not before there is one
        const auto ask = std::count_if(quiet.begin(), quiet.end(), [&](int h) { return c.hqs[size_t(h)].wish != campaign::Hq::Content; });
        all.push_back({"Quiet fronts", "hud:lull", "Quiet fronts: dig in, train, patrol, rest, raid", int(ask), lullLies(g), [this, &g] { lullOpen(g); }});
    }
    all.push_back({"Readiness", "hud:tonight", "If war came tonight: what each side could field (F8)", 0, tonight_, [this] { tonight_ = true; }});
    if (c.persons) all.push_back({"Commanders", "army:commanders", "Who commands what, who is free, and what each has done", 0, false, [this, &g] { rollOpen(g); }});         // people.cpp
    const float s = p.s, w = (r.x1 - r.x0) / float(all.size());
    for (size_t i = 0; i < all.size(); ++i) {
        const Link& k = all[i];
        const Rect b{r.x0 + w * float(i), r.y0, r.x0 + w * float(i + 1), r.y1};
        const bool near = over(b);
        const float wide = p.t.width(k.word, {13 * s, 0, 0, 0.012f, Text::Sign}), x = (b.x0 + b.x1) / 2 - (k.count ? 9 * s : 0), y = (b.y0 + b.y1) / 2;
        if (k.on) p.t.box(b.x0 + 2 * s, b.y0, b.x1 - 2 * s, b.y1, kInk); else if (near) p.t.box(b.x0 + 2 * s, b.y0, b.x1 - 2 * s, b.y1, alpha(kInk, 0.09f));
        if (near) hint_ = k.hint;
        if (i) p.t.box(b.x0, b.y0 + 4 * s, b.x0 + std::max(1.0f, s), b.y1 - 4 * s, alpha(kInk, 0.22f));
        p.sign(x, y + 4.5f * s, k.word, 13, k.on ? kCream : kInk, Centre);
        if (k.count) p.t.disc(x + wide / 2 + 11 * s, y, 7 * s, i ? kBlue : kTicket, 0), p.sign(x + wide / 2 + 11 * s, y + 4 * s, std::to_string(k.count), 11, kCream, Centre);
        hots_.push_back({b, [click = k.click] { click(), sound::play(sound::Cue::Paper); }, {}, k.name});
    }
}

// The pages. On the map of the war all of them, at a battle those that make sense there. What belongs to one button is not a button of its own: orders, quiet fronts, readiness and objectives stand on the paper of the army.
void Ui::hudBar(Paint& p, app::Game& g) {
    barEnd_ = 0;
    if (!papers_) return;
    std::vector<Button> all;
    const bool war = g.war != nullptr, front = war && g.front;
    auto add = [&](Sign sign, const char* word, std::string hint, const char* name, SDL_Keycode key, bool live = true, const char* why = "", bool on = false, std::function<void()> click = {}, std::string count = "") {
        all.push_back({sign, word, std::move(hint), name, why, std::move(count), key, live, on, std::move(click)});
    };
    add(Sign::Bars, "Menu", "Menu: save, load, settings", "hud:menu", SDLK_ESCAPE, true, "", false, [this] { openMenu(); });
    if (!aloft_ && war) add(Sign::Europe, "Map", "Back to the map", "hud:map", SDLK_HOME);
    if (!aloft_) add(Sign::Page, "Orders", "What this battle is about", "hud:brief", 0, true, "", briefing_, [this] { briefing_ = !briefing_, sound::play(sound::Cue::Paper); });
    if (aloft_) {
        const campaign::Campaign& c = *g.war;
        const bool wings = std::any_of(c.airHqs.begin(), c.airHqs.end(), [&](auto& q) { return q.nation == g.nation; });
        const int waits = armyWaits(g);
        coulds(g);
        add(Sign::Troops, "Army", waits ? "Your armies: some of them wait for an answer" : "Your armies, their orders and quiet fronts", "hud:army", 0, true, "", !skies_ && !waters_ && !countries_ && !pageLies(), [this, &g] { putDown(g), skies_ = waters_ = countries_ = false; }, waits ? std::to_string(waits) : "");
        add(Sign::Aircraft, "Air", "The air force", "skies", 0, wings, "we have none on the map", skies_ && !pageLies(), [this, &g] { putDown(g), skies_ = !skies_, countries_ = waters_ = false; if (skies_) g.formations.clear(); }, aloft_ && turn_.key == "air" ? "." : "");
        add(Sign::Anchor, "Navy", "The navy", "waters", 0, bool(c.sea), "there are no ships in this war", waters_ && !pageLies(), [this, &g] { putDown(g), waters_ = !waters_, countries_ = skies_ = false, seaTop_ = 0; if (waters_) g.formations.clear(); }, aloft_ && turn_.key == "sea" ? "." : "");
    }
    const std::string lit = aloft_ ? turn_.key : "";         // one of them at the most: propose.cpp
    auto point = [&](const char* key) { return std::string(lit == key ? "." : ""); };
    if (war && front && aloft_) {                               // at a battle one needs the map, the orders and the men: factories and laboratories are up there
        auto page = [&](Sign sign, const char* word, const char* hint, const char* name, SDL_Keycode key, EcoPage at) { add(sign, word, hint, name, key, true, "", works_.open && works_.page == at, [this, &g, at] { worksOpen(g, at); }, lit == "books" && turn_.page == at ? "." : ""); };
        page(Sign::Works, "Production", "Production: what our factories make", "hud:production", SDLK_E, Production);
        page(Sign::Recruit, "Recruitment", "Recruitment: men and divisions", "hud:recruitment", SDLK_R, Recruitment);
        page(Sign::Barrel, "Supply", "Supply: how long fuel, shells and bread will last", "hud:supply", SDLK_F, Supplies);
        page(Sign::Swap, "Trade", "Trade: what we buy, and from whom", "hud:trade", SDLK_F7, Trade);
    }
    if (const int n = labFree(g); war && n >= 0 && aloft_) add(Sign::Flask, "Research", lit == "lab" ? n == 1 ? "Research: a team without work" : "Research: teams without work" : "Research: new weapons, and how we fight", "hud:lab", SDLK_Y, true, "", lab_.open, [this, &g] { labOpen(g); }, point("lab"));
    if (aloft_) {
        add(Sign::Flag, "Diplomacy", "Diplomacy: allies, enemies, treaties and offers", "countries", 0, true, "", countries_ && !pageLies(), [this, &g] { putDown(g), countries_ = !countries_, skies_ = waters_ = false; });
        if (front) add(Sign::Eye, "Intelligence", "Intelligence: what we know of the others, agents, photographs, ciphers", "hud:intel", SDLK_F9, true, "", intel_.open, [this, &g] { intelOpen(g); }, point("intel"));
        add(Sign::Hall, "Government", lit == "paths" ? "Government: the next step on our path can begin" : could_.empty() ? "Government: our long aims, and decisions of state" : say("Government: our long aims, and %zu decisions you can take now", could_.size()), "hud:government", SDLK_F2, front, "your government decides in this war", pathsOpen_ || couldOpen_, [this, &g] { governmentOpen(g); }, lit == "paths" || lit == "could" ? "." : "");
    }
    if (war && !aloft_ && mornings_.size() > 1) add(Sign::Page, "Report", "The latest morning report", "hud:report", 0, true, "", false, [this] { morning_ = true, sound::play(sound::Cue::Paper); });
    // Every button as wide as its word, and all of them left of the clock.
    // As wide as the middle of the screen leaves it, or, on a narrow one, as wide as the clock can move to the right for it: up to the diary.
    const float s = p.s, y0 = 6 * s, y1 = kHud * s, room = std::max(p.v.w / 2 - (kClock / 2 + 8 + kEdge) * s, p.v.w - (kEdge + 280 + 6 + kClock + 8 + kEdge) * s);
    std::vector<float> wide;
    float sum = 0;
    for (float size = kWord; size >= 8; size -= 0.25f) {        // smaller letters rather than under the clock's papers
        wide.clear(), sum = 0;
        for (auto& b : all) b.size = size, wide.push_back(std::max(33 * s, p.t.width(b.word, {size * s, 0, 0, 0.012f, Text::Sign}) + 0.7f * size * s)), sum += wide.back();
        if (sum <= room) break;
    }
    const float more = std::clamp((room - sum) / float(all.size()), 0.0f, 7 * s), x1 = kEdge * s + sum + more * float(all.size());
    float x = kEdge * s;
    barEnd_ = x1;
    p.t.paper(x, y0, x1, y1, kPaper, 7 * s, s, 41);
    hots_.push_back({{x, y0, x1, y1}, {}, {}});
    for (size_t i = 0; i < all.size(); ++i) {
        if (i && (all[i].sign == Sign::Works || all[i].sign == Sign::Flask || all[i].sign == Sign::Flag || i == 1)) p.t.box(x, y0 + 9 * s, x + std::max(1.0f, s), y1 - 9 * s, alpha(kInk, 0.22f));     // the menu, the war, our economy, research, the world
        hudButton(p, g, {x, y0, x + wide[i] + more, y1}, all[i]), x += wide[i] + more;
    }
}

// What the map shows, left of its scale. The last one brings the papers back, so it stays when they are put away.
void Ui::hudViews(Paint& p, app::Game& g) {
    std::vector<Button> all;
    if (papers_) {
        if (aloft_) all.push_back({Sign::Lorry, "", "Supply on the map", "view:supply", "", "", SDLK_F6, true, g.supplyShown, {}});
        if (aloft_ && g.war && g.war->season) all.push_back({Sign::Cloud, "", "The ground today: firm, soft, mud, frozen, snow", "view:ground", "", "", SDLK_F5, true, g.groundShown, {}});
        if (aloft_) all.push_back({Sign::Lands, "", "Colour the countries", "view:lands", "", "", SDLK_P, true, g.landsShown, {}});
        all.push_back({Sign::Arrow, "", aloft_ ? "Plans of other armies: faint, clear, off" : "Plans of other battalions: faint, clear, off", "view:plans", "", "", SDLK_O, true, plans_ == 1, {}});
    }
    if (g.now() && !aloft_) all.push_back({Sign::Eye, "", "Who fires at whom (while X is held)", "view:fire", "", "", 0, true, aimsOn_, [this, &g] { aimsOn_ = !aimsOn_, g.report(aimsOn_ ? "fire shown" : "fire hidden"); }});
    all.push_back({Sign::Papers, "", papers_ ? "Hide all papers" : "Show the papers", "view:papers", "", "", SDLK_TAB, true, false, {}});
    const float s = p.s, w = 35 * s, x1 = p.v.w - 246 * s, x0 = std::floor(x1 - w * float(all.size())), y1 = p.v.h - 10 * s, y0 = y1 - 31 * s;        // signs alone, each with its words under the pointer: the map and the scale beside it need the room
    p.t.paper(x0, y0, x1, y1, kPaper, 7 * s, s, 42);
    hots_.push_back({{x0, y0, x1, y1}, {}, {}});
    for (size_t i = 0; i < all.size(); ++i) hudButton(p, g, {x0 + w * float(i), y0, x0 + w * float(i + 1), y1}, all[i]);
}
}  // namespace ui
