// Letters that speak of a place (data/countries/<ID>/letters.txt): as long as one lies unanswered the map shows where the trouble is, a train without steam, a pit nobody goes down, a queue for bread. A click opens the letter.
#include "sound/cue.hpp"
#include "ui.hpp"
#include "calendar.hpp"

namespace ui {
namespace {
// Drawn as on the other signs of the map: ink on a small round paper, 20 units across.
void train(Paint& p, float x, float y, uint32_t ink) {
    const float s = p.s;
    p.t.box(x - 3 * s, y - 3.5f * s, x + 7 * s, y + 1.5f * s, ink);           // boiler
    p.t.box(x - 7 * s, y - 6 * s, x - 2.5f * s, y + 1.5f * s, ink);           // cab
    p.t.box(x + 3.6f * s, y - 6.5f * s, x + 5.6f * s, y - 3 * s, ink);        // the chimney, and nothing above it
    p.t.box(x - 5.8f * s, y - 4.8f * s, x - 3.8f * s, y - 2.6f * s, kPaper);
    for (float dx : {-4.6f, 0.4f, 4.8f}) p.t.disc(x + dx * s, y + 3 * s, 2.1f * s, ink, 0);
    p.t.box(x - 8 * s, y + 5.4f * s, x + 8 * s, y + 6.6f * s, ink);
}
void pit(Paint& p, float x, float y, uint32_t ink) {
    const float s = p.s, w = 1.5f * s;
    p.t.line(x - 1 * s, y - 5 * s, x - 5 * s, y + 6 * s, w, ink), p.t.line(x - 1 * s, y - 5 * s, x + 2.5f * s, y + 6 * s, w, ink), p.t.line(x - 1 * s, y - 5 * s, x + 7 * s, y + 6 * s, w, ink);
    p.t.line(x - 3.4f * s, y + 1.5f * s, x + 1.2f * s, y + 1.5f * s, w * 0.8f, ink);
    p.t.disc(x - 1 * s, y - 5 * s, 2.6f * s, kPaper, ink);
    p.t.box(x - 7 * s, y + 5.6f * s, x + 8 * s, y + 6.8f * s, ink);
}
void bread(Paint& p, float x, float y, uint32_t ink) {
    const float s = p.s;
    p.t.disc(x - 3.5f * s, y, 4 * s, ink, 0), p.t.disc(x + 3.5f * s, y, 4 * s, ink, 0), p.t.box(x - 3.5f * s, y - 4 * s, x + 3.5f * s, y + 4 * s, ink);
    p.t.box(x - 8 * s, y + 1.6f * s, x + 8 * s, y + 4.4f * s, ink);
    for (float dx : {-3.6f, 0.0f, 3.6f}) p.t.line(x + (dx - 1) * s, y + 0.2f * s, x + (dx + 1) * s, y - 2.6f * s, 1.1f * s, kPaper);
}
void tents(Paint& p, float x, float y, uint32_t ink) {
    const float s = p.s, w = 1.5f * s;
    for (float dx : {-4.0f, 4.0f}) p.t.line(x + (dx - 4) * s, y + 5 * s, x + dx * s, y - 5 * s, w, ink), p.t.line(x + dx * s, y - 5 * s, x + (dx + 4) * s, y + 5 * s, w, ink);
    p.t.box(x - 9 * s, y + 4.6f * s, x + 9 * s, y + 5.8f * s, ink);
}
void ship(Paint& p, float x, float y, uint32_t ink) {          // down by the bow
    const float s = p.s;
    p.t.line(x - 8 * s, y - 1 * s, x + 7 * s, y + 4.5f * s, 4 * s, ink), p.t.line(x - 3 * s, y - 1.5f * s, x - 1.6f * s, y - 6 * s, 2.4f * s, ink), p.t.line(x + 1.5f * s, y - 0.5f * s, x + 3 * s, y - 5 * s, 1.4f * s, ink);
    p.t.box(x - 9 * s, y + 5.4f * s, x + 9 * s, y + 6.6f * s, ink);
}
void anchor(Paint& p, float x, float y, uint32_t ink) {        // a harbour
    const float s = p.s, w = 1.7f * s;
    p.t.disc(x, y - 6 * s, 2 * s, kPaper, ink), p.t.line(x, y - 4 * s, x, y + 6.4f * s, w, ink), p.t.line(x - 3.6f * s, y - 2 * s, x + 3.6f * s, y - 2 * s, w, ink);
    p.t.line(x, y + 6.4f * s, x - 4.6f * s, y + 4.4f * s, w, ink), p.t.line(x - 4.6f * s, y + 4.4f * s, x - 6.4f * s, y + 0.6f * s, w, ink);
    p.t.line(x, y + 6.4f * s, x + 4.6f * s, y + 4.4f * s, w, ink), p.t.line(x + 4.6f * s, y + 4.4f * s, x + 6.4f * s, y + 0.6f * s, w, ink);
}
void factory(Paint& p, float x, float y, uint32_t ink) {       // the chimney is there, and nothing comes out of it
    const float s = p.s, w = 1.5f * s;
    p.t.box(x - 8 * s, y - 0.5f * s, x + 8 * s, y + 5.5f * s, ink);
    for (float dx : {-8.0f, -3.4f, 1.2f}) for (int k = 0; k < 4; ++k) p.t.box(x + (dx + float(k) * 0.9f) * s, y - (1.0f + float(k) * 0.9f) * s, x + (dx + 3.8f) * s, y - float(k) * 0.9f * s, ink);       // the saw of its roof
    p.t.box(x + 5.6f * s, y - 8 * s, x + 7.6f * s, y, ink);
    for (float dx : {-5.6f, -1.6f, 2.4f}) p.t.box(x + dx * s, y + 1.6f * s, x + (dx + 2) * s, y + 3.6f * s, kPaper);
    p.t.line(x - 9 * s, y + 6.6f * s, x + 9 * s, y + 6.6f * s, w * 0.8f, ink);
}
void bunker(Paint& p, float x, float y, uint32_t ink) {
    const float s = p.s;
    p.t.disc(x, y + 0.5f * s, 5.4f * s, ink, 0), p.t.box(x - 7.5f * s, y - 0.5f * s, x + 7.5f * s, y + 5.6f * s, ink);
    p.t.box(x - 5 * s, y + 0.6f * s, x + 5 * s, y + 2.4f * s, kPaper);           // the slit
    p.t.line(x, y + 1.5f * s, x + 6.5f * s, y + 1.5f * s, 0.9f * s, ink);
    p.t.box(x - 9 * s, y + 5.4f * s, x + 9 * s, y + 6.6f * s, ink);
}
void plane(Paint& p, float x, float y, uint32_t ink) {         // from above, its nose up
    const float s = p.s;
    p.t.line(x, y - 6.5f * s, x, y + 6 * s, 2.4f * s, ink), p.t.line(x - 8.5f * s, y - 1.2f * s, x + 8.5f * s, y - 1.2f * s, 2.8f * s, ink);
    p.t.line(x - 3.2f * s, y + 5.4f * s, x + 3.2f * s, y + 5.4f * s, 1.8f * s, ink), p.t.line(x - 2.2f * s, y - 7.2f * s, x + 2.2f * s, y - 7.2f * s, 0.9f * s, ink);
}
void coins(Paint& p, float x, float y, uint32_t ink) {         // bars of gold, two and one
    const float s = p.s;
    auto bar = [&](float bx, float by) { p.t.box(x + (bx - 3.2f) * s, y + (by - 2) * s, x + (bx + 3.2f) * s, y + (by + 2) * s, ink), p.t.box(x + (bx - 1.6f) * s, y + (by - 0.8f) * s, x + (bx + 1.6f) * s, y + (by + 0.1f) * s, kPaper); };
    bar(-3.8f, 3.6f), bar(3.8f, 3.6f), bar(0, -1.4f);
    p.t.box(x - 8.5f * s, y + 6 * s, x + 8.5f * s, y + 7 * s, ink);
}
void crowd(Paint& p, float x, float y, uint32_t ink) {         // people who stand there, and one stands before them
    const float s = p.s;
    auto one = [&](float dx, float dy, float k) { p.t.disc(x + dx * s, y + (dy - 3.6f * k) * s, 1.9f * k * s, ink, 0), p.t.line(x + dx * s, y + (dy - 0.4f * k) * s, x + dx * s, y + (dy + 3.6f * k) * s, 3.6f * k * s, ink); };
    one(-5.6f, -0.4f, 0.8f), one(0, -1.6f, 0.8f), one(5.6f, -0.4f, 0.8f);
    one(-2.9f, 2.2f, 1), one(3.1f, 2.2f, 1);
}
void mast(Paint& p, float x, float y, uint32_t ink) {          // of a wireless station, and what goes out from it
    const float s = p.s, w = 1.3f * s;
    p.t.line(x, y - 6 * s, x - 4 * s, y + 6 * s, w, ink), p.t.line(x, y - 6 * s, x + 4 * s, y + 6 * s, w, ink);
    p.t.line(x - 1.7f * s, y - 1 * s, x + 2.9f * s, y + 2.6f * s, w * 0.7f, ink), p.t.line(x + 1.7f * s, y - 1 * s, x - 2.9f * s, y + 2.6f * s, w * 0.7f, ink);
    for (float side : {-1.0f, 1.0f}) p.t.line(x + side * 3.2f * s, y - 7.6f * s, x + side * 4.4f * s, y - 5 * s, w, ink), p.t.line(x + side * 4.4f * s, y - 5 * s, x + side * 3.2f * s, y - 2.4f * s, w, ink), p.t.line(x + side * 6 * s, y - 8.4f * s, x + side * 7.8f * s, y - 5 * s, w, ink), p.t.line(x + side * 7.8f * s, y - 5 * s, x + side * 6 * s, y - 1.6f * s, w, ink);
    p.t.box(x - 7 * s, y + 5.6f * s, x + 7 * s, y + 6.8f * s, ink);
}
static const std::pair<const char*, void (*)(Paint&, float, float, uint32_t)> drawn[] = {{"train", train}, {"pit", pit}, {"tents", tents}, {"ship", ship}, {"anchor", anchor}, {"factory", factory}, {"bunker", bunker}, {"plane", plane}, {"gold", coins}, {"crowd", crowd}, {"mast", mast}, {"bread", bread}};
}  // namespace

void Ui::drawLetters(Paint& p, app::Game& g) {
    if (!g.war || skies_ || waters_ || countries_ || p.v.camera.dist > 4.6e6) return;
    // What was built because a letter was answered stays: the same signs, smaller, in ink on the land itself.
    if (p.v.camera.dist < 1.7e6) for (auto& m : g.war->landmarks) if (m.sign != "works") {           // those front.cpp draws
        const Pixel at = p.at({double(m.x), double(m.y)});
        if (!at.ok) continue;
        const float whole = p.s, r = 9.5f * whole;
        const bool on = over({at.x - r, at.y - r, at.x + r, at.y + r}) && !hot(mx_, my_);
        p.t.disc(at.x, at.y, r, alpha(kPaper, on ? 0.95f : 0.72f), alpha(kInk, 0.55f));
        p.s = whole * 0.72f;
        for (auto& [word, draw] : drawn) if (m.sign == word) draw(p, at.x, at.y, alpha(kInk, 0.85f));
        p.s = whole;
        if (on) hint_ = m.name + (m.sign == "mast" ? ": masts" : m.sign == "factory" ? ": a works" : m.sign == "anchor" ? ": a yard" : "") + ", since " + calendar::words(m.day);
        if (p.v.camera.dist < 700e3 && std::none_of(strongholds_.begin(), strongholds_.end(), [&](auto& w) { return w.marked && w.name == m.name; })) label(p, {{at.x, at.y + 19 * whole, true}, {at.x, at.y - 13 * whole, true}}, m.name, kInk, false);
    }
    const float s = p.s;
    for (auto& q : g.papers) if (q.placed && !q.sign.empty()) {
        const Pixel at = p.at({q.x, q.y});
        if (!at.ok) continue;
        const float y = at.y - 25 * s;
        const Rect box{at.x - 13 * s, y - 13 * s, at.x + 13 * s, y + 15 * s};
        const bool on = over(box) && !hot(mx_, my_);
        p.t.line(at.x, y + 10 * s, at.x, at.y - 3 * s, 1.8f * s, 1.8f * s, {kRed, kHalo, 1.2f * s, 0, false});
        p.t.disc(at.x, at.y, 3.2f * s, kRed, 0), p.t.disc(at.x, y, (on ? 13.0f : 12.0f) * s, kPaper, kRed);
        for (auto& [word, draw] : drawn) if (q.sign == word) draw(p, at.x, y, kInk);
        label(p, {{at.x, at.y + 17 * s, true}, {at.x, y - 19 * s, true}}, q.title, kRed, true);
        if (on) hint_ = q.from + ": " + q.title;
        hots_.push_back({box, [this, id = q.id] { open_ = id, choice_ = -1, readTop_ = 0, sound::play(sound::Cue::Paper); }, {}, "letter:" + q.sign});
    }
}
}  // namespace ui
