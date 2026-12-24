// Letters that speak of a place (data/countries/<ID>/letters.txt): as long as one lies unanswered the map shows where the trouble is, a train without steam, a pit nobody goes down, a queue for bread. A click opens the letter.
#include "sound/cue.hpp"
#include "ui.hpp"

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
}  // namespace

void Ui::drawLetters(Paint& p, app::Game& g) {
    if (!g.war || skies_ || waters_ || countries_ || p.v.camera.dist > 4.6e6) return;
    const float s = p.s;
    for (auto& q : g.papers) if (q.placed && !q.sign.empty()) {
        const Pixel at = p.at({q.x, q.y});
        if (!at.ok) continue;
        const float y = at.y - 25 * s;
        const Rect box{at.x - 13 * s, y - 13 * s, at.x + 13 * s, y + 15 * s};
        const bool on = over(box) && !hot(mx_, my_);
        p.t.line(at.x, y + 10 * s, at.x, at.y - 3 * s, 1.8f * s, 1.8f * s, {kRed, kHalo, 1.2f * s, 0, false});
        p.t.disc(at.x, at.y, 3.2f * s, kRed, 0), p.t.disc(at.x, y, (on ? 13.0f : 12.0f) * s, kPaper, kRed);
        (q.sign == "train" ? train : q.sign == "pit" ? pit : q.sign == "tents" ? tents : q.sign == "ship" ? ship : bread)(p, at.x, y, kInk);
        label(p, {{at.x, at.y + 17 * s, true}, {at.x, y - 19 * s, true}}, q.title, kRed, true);
        if (on) hint_ = q.from + ": " + q.title;
        hots_.push_back({box, [this, id = q.id] { open_ = id, choice_ = -1, readTop_ = 0, sound::play(sound::Cue::Paper); }, {}, "letter:" + q.sign});
    }
}
}  // namespace ui
