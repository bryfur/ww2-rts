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
    case Sign::Eye:                                             // field glasses
        p.t.disc(x - 4.4f * s, y + 2.6f * s, 4.2f * s, ink, 0), p.t.disc(x + 4.4f * s, y + 2.6f * s, 4.2f * s, ink, 0), p.t.disc(x - 4.4f * s, y + 2.6f * s, 2.1f * s, ground, 0), p.t.disc(x + 4.4f * s, y + 2.6f * s, 2.1f * s, ground, 0);
        box(-6.4f, -6.6f, -2.4f, 0, ink), box(2.4f, -6.6f, 6.4f, 0, ink), box(-2.6f, -3.4f, 2.6f, -1, ink);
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
    glyph(big, cx, r.y0 + (down ? 18.5f : 17.5f) * s, b.sign, ink, b.on ? kInk : kPaper);
    p.sign(cx, r.y1 - 7 * s, b.word, b.size, ink, Centre);
    if (!b.count.empty()) p.t.disc(cx + 14 * s, r.y0 + 8 * s, 6.8f * s, kTicket, kPaper), p.sign(cx + 14 * s, r.y0 + 12 * s, b.count, 11, kCream, Centre);
    if (over(r)) hint_ = b.live || b.why.empty() ? b.hint + (b.key ? " (" + keyName(g, b.key) + ")" : "") : b.hint + ": " + b.why;
    std::function<void()> click;
    if (b.live) click = b.click ? b.click : [&g, key = b.key] { g.press.push_back(key); };
    hots_.push_back({r, std::move(click), {}, b.name});
}

// The pages. On the map of the war all of them, at a battle those that make sense there.
void Ui::hudBar(Paint& p, app::Game& g) {
    if (!papers_) return;
    std::vector<Button> all;
    const bool war = g.war != nullptr, front = war && g.front;
    auto add = [&](Sign sign, const char* word, const char* hint, const char* name, SDL_Keycode key, bool live = true, const char* why = "", bool on = false, std::function<void()> click = {}, std::string count = "") {
        all.push_back({sign, word, hint, name, why, std::move(count), key, live, on, std::move(click)});
    };
    add(Sign::Bars, "Menu", "Menu: save, load, settings", "hud:menu", SDLK_ESCAPE, true, "", false, [this] { openMenu(); });
    if (!aloft_ && war) add(Sign::Europe, "Map", "Back to the map", "hud:map", SDLK_HOME);
    if (!aloft_) add(Sign::Page, "Orders", "What this battle is about", "hud:brief", 0, true, "", briefing_, [this] { briefing_ = !briefing_, sound::play(sound::Cue::Paper); });
    if (aloft_) {
        const campaign::Campaign& c = *g.war;
        const bool wings = std::any_of(c.airHqs.begin(), c.airHqs.end(), [&](auto& q) { return q.nation == g.nation; });
        add(Sign::Troops, "Army", "Armies and their commanders", "hud:army", 0, true, "", !skies_ && !waters_ && !countries_, [this, &g] { if (waters_) chooseSea(g, -1); skies_ = waters_ = countries_ = false, tool_ = Tool::None; });
        const int waits = c.waits ? waitingFor(g) : 0;
        add(Sign::Arrow, "Orders", "Your orders, and armies that wait for one", "hud:orders", 0, true, "", ordersOpen_, [this] { ordersOpen_ = !ordersOpen_, ordersTop_ = 0, sound::play(sound::Cue::Paper); }, waits ? std::to_string(waits) : "");
        if (c.calms) {                                          // not before there is one
            const auto quiet = lulls(g);
            const auto ask = std::count_if(quiet.begin(), quiet.end(), [&](int h) { return c.hqs[size_t(h)].wish != campaign::Hq::Content; });
            if (!quiet.empty()) add(Sign::Spade, "Quiet", "Quiet fronts: dig in, train, patrol, rest, raid", "hud:lull", 0, true, "", lullLies(g), [this, &g] { lullOpen(g), sound::play(sound::Cue::Paper); }, ask ? std::to_string(ask) : "");
        }
        add(Sign::Aircraft, "Air", "The air force", "skies", 0, wings, "we have none on the map", skies_, [this, &g] { skies_ = !skies_, countries_ = waters_ = false, tool_ = Tool::None; if (skies_) g.formations.clear(), chooseSea(g, -1); });
        add(Sign::Anchor, "Navy", "The navy", "waters", 0, bool(c.sea), "there are no ships in this war", waters_, [this, &g] { waters_ = !waters_, countries_ = skies_ = false, tool_ = Tool::None, fleet_ = -1, seaTop_ = 0; if (waters_) g.formations.clear(); else chooseSea(g, -1); });
    }
    if (war) add(Sign::Works, "Economy", "Economy: production, manpower, divisions, supplies", "hud:books", SDLK_E, true, "", works_.open, {}, front && booksOf(g) && !booksOf(g)->economy.running() ? "!" : "");          // nothing is being built
    if (const int n = labFree(g); war && n >= 0) add(Sign::Flask, "Research", "Research: new weapons, and how we fight", "hud:lab", SDLK_Y, true, "", lab_.open, [this, &g] { labOpen(g); }, n ? std::to_string(n) : "");
    if (front && aloft_) add(Sign::Eye, "Intelligence", "Intelligence: what we know of the others, agents, photographs, ciphers", "hud:intel", SDLK_F9, true, "", intel_.open, [this, &g] { intelOpen(g); });
    if (aloft_) {
        add(Sign::Flag, "Diplomacy", "Diplomacy: allies, enemies, treaties and offers", "countries", 0, true, "", countries_, [this] { countries_ = !countries_, skies_ = waters_ = false; });
        const bool fresh = book_.running() < aims::Book::kMost && std::any_of(aimOffers_.begin(), aimOffers_.end(), [&](auto& o) { return !aimsSeen_.count(o.aim.id); });
        add(Sign::Aim, "Objectives", "Objectives you set yourself", "hud:aims", SDLK_I, aims_ || aimsLine(g), "there are none for this country", aims_, {}, fresh ? "!" : "");
        {
            const bool any = g.war->cabinets && g.nation && g.war->cabinets.power[g.nation] >= 0 && std::any_of(g.war->cabinets.data->paths.begin(), g.war->cabinets.data->paths.end(), [&](auto& q) { return q.here && q.power == g.war->cabinets.power[g.nation]; });
            if (any) add(Sign::Stones, "Paths", "The long aims of our country, step by step", "hud:paths", SDLK_F2, front, "your government decides in this war", pathsOpen_, [this, &g] { pathsOpen(g); }, pathsFresh(g) ? "!" : "");
        }
        add(Sign::Ways, "Decisions", "Decisions of state you can take now", "hud:could", SDLK_U, front, "your government decides in this war", false, {}, could_.empty() ? "" : std::to_string(could_.size()));
    }
    if (war && !aloft_) add(Sign::Page, "Report", "The latest morning report", "hud:report", 0, mornings_.size() > 1, "the first comes tomorrow morning", false, [this] { morning_ = true, sound::play(sound::Cue::Paper); });
    // Every button as wide as its word, and all of them left of the clock.
    const float s = p.s, y0 = 6 * s, y1 = kHud * s, room = p.v.w / 2 - (231 + kEdge) * s;
    std::vector<float> wide;
    float sum = 0;
    for (float size = kWord; size >= 8; size -= 0.25f) {        // smaller letters rather than under the clock's papers
        wide.clear(), sum = 0;
        for (auto& b : all) b.size = size, wide.push_back(std::max(33 * s, p.t.width(b.word, {size * s, 0, 0, 0.012f, Text::Sign}) + 0.7f * size * s)), sum += wide.back();
        if (sum <= room) break;
    }
    const float more = std::clamp((room - sum) / float(all.size()), 0.0f, 7 * s), x1 = kEdge * s + sum + more * float(all.size());
    float x = kEdge * s;
    p.t.paper(x, y0, x1, y1, kPaper, 7 * s, s, 41);
    hots_.push_back({{x, y0, x1, y1}, {}, {}});
    for (size_t i = 0; i < all.size(); ++i) {
        if (i && (all[i].sign == Sign::Works || i == 1)) p.t.box(x, y0 + 9 * s, x + std::max(1.0f, s), y1 - 9 * s, alpha(kInk, 0.22f));     // the menu, the forces, the state
        hudButton(p, g, {x, y0, x + wide[i] + more, y1}, all[i]), x += wide[i] + more;
    }
}

// What the map shows, left of its scale. The last one brings the papers back, so it stays when they are put away.
void Ui::hudViews(Paint& p, app::Game& g) {
    std::vector<Button> all;
    if (papers_) {
        if (aloft_) all.push_back({Sign::Lorry, "Supply", "Supply on the map", "view:supply", "", "", SDLK_F6, true, g.supplyShown, {}});
        if (aloft_) all.push_back({Sign::Lands, "Lands", "Colour the countries", "view:lands", "", "", SDLK_P, true, g.landsShown, {}});
        all.push_back({Sign::Arrow, "Plans", aloft_ ? "Plans of other armies: faint, clear, off" : "Plans of other battalions: faint, clear, off", "view:plans", "", "", SDLK_O, true, plans_ == 1, {}});
    }
    all.push_back({Sign::Papers, "Papers", papers_ ? "Hide all papers" : "Show the papers", "view:papers", "", "", SDLK_TAB, true, false, {}});
    const float s = p.s, w = 42 * s, x1 = p.v.w - 240 * s, x0 = std::floor(x1 - w * float(all.size())), y1 = p.v.h - 12 * s, y0 = y1 - (kHud - 6) * s;
    p.t.paper(x0, y0, x1, y1, kPaper, 7 * s, s, 42);
    hots_.push_back({{x0, y0, x1, y1}, {}, {}});
    for (size_t i = 0; i < all.size(); ++i) hudButton(p, g, {x0 + w * float(i), y0, x0 + w * float(i + 1), y1}, all[i]);
}
}  // namespace ui
