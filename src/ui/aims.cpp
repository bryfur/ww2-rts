// The page of his own aims: those he has signed and how they stand, those he may sign today, and what became of the others. It lies beside the list of his armies and does not stop
// him: the map can be led and the clock can run while it lies there. The rules are src/campaign/aims.*, the words data/countries/<ID>/aims.tsv, how it is meant docs/aims.md.
#include "calendar.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>

namespace ui {
using aims::Aim;

static std::string short_(int hour) { const std::string d = calendar::words(std::max(0, hour) / 24); return d.substr(0, d.rfind(' ')); }
static int lastDay(const Aim& a) { return a.by && a.over >= a.by ? a.by - 1 : a.over; }         // the last hour that counted, not the one after it

void Ui::aimsBegin(app::Game& g) {
    aims_ = aimsCame_ = false, book_ = {}, aimOffers_.clear(), aimsSeen_.clear(), aimsAt_ = -1, aimTop_ = 0;
    if (!g.war || !g.nation) return;
    std::string errors;
    book_.me = g.nation, book_.rows = aims::readRows(countries() + "/" + idOf(*g.war, g.nation) + "/aims.tsv", *g.war, g.nation, errors);
    if (!errors.empty()) g.report(errors);
}
// Once an hour of the war: what has been decided, and what there is to choose from now.
void Ui::aimsHour(app::Game& g) {
    const campaign::Campaign& c = *g.war;
    for (size_t i : book_.step(c)) {
        const Aim& a = book_.all[i];
        const aims::Row r = book_.row(c, a);
        app::Paper q;
        q.id = "aim:" + a.id, q.kind = app::Paper::Notice, q.from = office(g, "staff", "General Staff"), q.title = (a.state == Aim::Reached ? "Achieved: " : "Missed: ") + r.title, q.text = book_.verdict(c, a);
        q.hour = c.hour, q.due = c.hour + 72;
        if (a.cell >= 0) q.placed = true, q.x = c.ground->mapX(a.cell), q.y = c.ground->mapY(a.cell);
        g.report("aim " + a.id + (a.state == Aim::Reached ? " reached" : " missed"));
        g.pace.hold(60), g.papers.push_back(std::move(q));      // slowly for a moment: at a day in five seconds a slip is gone before it is read
    }
    aimOffers_ = book_.offers(c), aimsAt_ = c.hour;
}

// One line on the paper of his armies: the way to the page, and what he has set himself.
bool Ui::aimsLine(const app::Game& g) const { return g.front && (!aimOffers_.empty() || !book_.all.empty()); }
void Ui::drawAimsLine(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, x = r.x0 + 7 * s;
    if (aims_) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
    else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
    const int n = book_.running();
    const bool room = n < aims::Book::kMost, fresh = room && std::any_of(aimOffers_.begin(), aimOffers_.end(), [&](auto& o) { return !aimsSeen_.count(o.aim.id); });
    std::string t = n > 1 ? say("%d objectives: ", n) : n ? "Objective: " : aimOffers_.empty() ? "No objective set" : "Choose an objective";
    for (auto& a : book_.all) if (a.state == Aim::Runs) { t += book_.row(*g.war, a).title; break; }
    const float most = r.x1 - x - (fresh ? 20 : 8) * s;
    if (p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}) > most) { while (t.size() > 8 && p.t.width(t + "...", {13 * s, 0, 0, 0.012f, Text::Sign}) > most) chop(t); t += "..."; }
    p.sign(x, r.y0 + 15.5f * s, t, 13, n || !aimOffers_.empty() ? kBlue : kFaint);
    if (fresh) p.t.disc(r.x1 - 11 * s, (r.y0 + r.y1) / 2, 3.2f * s, kBlue, 0);                  // something there he has not read
    hots_.push_back({r, [this] { aims_ = !aims_, aimsCame_ = false, sound::play(sound::Cue::Paper); }, {}, "aims"});
}

void Ui::aimsSheet(Paint& p, app::Game& g) {
    const campaign::Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = 452 * s, inner = w - 32 * s, narrow = inner - 92 * s, most = p.v.h - (kHud + 18) * s;
    // What is on it, from above: each piece with its height, so that it fits on any screen.
    struct Piece { enum Kind { Head, Mine, Offered, Past, Word } kind; std::string title; std::vector<std::string> text, how; size_t i; float high; };
    std::vector<Piece> all;
    auto high = [&](Piece q) { q.high = (q.kind == Piece::Head ? 24 : q.kind == Piece::Word ? 6 + float(q.text.size()) * 17 : 42 + float(q.text.size() + q.how.size()) * 17) * s; all.push_back(std::move(q)); };
    const int running = book_.running();
    for (size_t i = 0; i < book_.all.size(); ++i) if (const Aim& a = book_.all[i]; a.state == Aim::Runs) {
        const aims::Row r = book_.row(c, a);
        high({Piece::Mine, r.title, p.lines(r.text, 14, inner), p.lines(book_.how(c, a), 14, inner), i, 0});
    }
    const int left = aims::Book::kMost - running;
    if (aimOffers_.empty()) high({Piece::Word, "", p.wrap(running ? "There are no other objectives for now." : "There are no objectives for now. New ones come with events.", 13, inner), {}, 0, 0});
    else if (!left) high({Piece::Word, "", p.wrap("Three at a time. Give one up to take another.", 13, inner), {}, 0, 0});
    else {
        high({Piece::Head, running ? (left == 1 ? "You can take one more" : "You can take two more") : "Take up to three, or none", {}, {}, 0, 0});
        for (size_t i = 0; i < aimOffers_.size(); ++i) high({Piece::Offered, aimOffers_[i].row.title, p.lines(aimOffers_[i].row.text, 14, narrow), {}, i, 0}), aimsSeen_.insert(aimOffers_[i].aim.id);
    }
    bool first = true;
    for (size_t i = book_.all.size(); i-- > 0;) if (const Aim& a = book_.all[i]; a.state != Aim::Runs) {
        if (first) high({Piece::Head, "Earlier objectives", {}, {}, 0, 0}), first = false;
        high({Piece::Past, book_.row(c, a).title, p.wrap((a.state == Aim::Reached ? "Achieved. " : a.state == Aim::Missed ? "Missed. " : "") + book_.verdict(c, a), 14, inner), {}, i, 0});
    }
    float body = 0;
    for (auto& q : all) body += q.high;
    const float h = std::min(most, body + 92 * s), x0 = army_.x1 + 8 * s, y0 = (kHud + 6) * s;       // under the bar, beside his armies
    const Laid laid = lay(p, 31);
    p.sheet({x0, y0, x0 + w, y0 + h}, 31);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, [this](int d) { aimTop_ -= d; }, "aimspage"});
    const float x = x0 + 16 * s, e = x0 + w - 16 * s, top = y0 + 44 * s, bottom = y0 + h - 44 * s;
    p.title(x, y0 + 27 * s, "Objectives", 23), p.sign(e, y0 + 26 * s, short_(c.hour), 13, kFaint, Right);
    p.t.box(x, y0 + 35 * s, e, y0 + 35 * s + l, alpha(kInk, 0.6f));
    int last = int(all.size());
    for (float f = 0; last > 0 && (f += all[size_t(last) - 1].high) <= bottom - top + 1;) --last;
    aimTop_ = std::clamp(aimTop_, 0, last);
    float y = top;
    for (size_t k = size_t(aimTop_); k < all.size() && y + all[k].high <= bottom + 1; y += all[k].high, ++k) {
        const Piece& q = all[k];
        if (q.kind == Piece::Head) { p.sign(x, y + 14 * s, q.title, 12.5f, kFaint); continue; }
        p.t.box(x, y + 4 * s, e, y + 4 * s + l, alpha(kRule, 0.8f));
        float t = y + 23 * s;
        if (q.kind == Piece::Word) { for (auto& line : q.text) p.sign(x, t, line, 13, kFaint), t += 16 * s; continue; }
        const Aim& a = q.kind == Piece::Offered ? aimOffers_[q.i].aim : book_.all[q.i];
        std::string title = q.title;
        const float room = q.kind == Piece::Past ? inner : narrow;
        p.title(x, t, title, 19, q.kind == Piece::Mine ? kBlue : q.kind == Piece::Past ? (a.state == Aim::Missed ? kRed : a.state == Aim::Reached ? kBlue : kFaint) : kInk, room), t += 18 * s;
        for (auto& line : q.text) p.sign(x, t, line, 14, q.kind == Piece::Offered ? kInk : kFaint), t += 17 * s;
        for (auto& line : q.how) p.sign(x, t, line, 14, kInk), t += 17 * s;
        if (q.kind == Piece::Mine) button(p, {e - 80 * s, y + 9 * s, e, y + 31 * s}, "Give up", 0, false, [this, &g, i = q.i] {
            book_.aside(*g.war, i), g.report("aim " + book_.all[i].id + " put aside"), aimOffers_ = book_.offers(*g.war), sound::play(sound::Cue::Slide);
        }, kInk, "aims:aside:" + a.id);
        if (q.kind == Piece::Offered) button(p, {e - 80 * s, y + 9 * s, e, y + 31 * s}, "Take", 0, false, [this, &g, id = a.id] {
            for (auto& o : aimOffers_) if (o.aim.id == id) { if (book_.sign(*g.war, o)) g.report("aim " + id + " signed"), sound::play(sound::Cue::Pencil); break; }
            aimOffers_ = book_.offers(*g.war);
        }, kBlue, "aims:sign:" + a.id);
        if (a.cell >= 0) hots_.push_back({{x, y + 5 * s, x + room - 8 * s, y + 28 * s}, [this, &g, cell = a.cell] { g.lookAt(g.war->ground->mapX(cell), g.war->ground->mapY(cell), 0); }, {}, "aims:where:" + a.id});
    }
    if (aimTop_ < last || aimTop_ > 0) {                         // there is more than fits: nobody has to know that the wheel turns a paper
        int next = aimTop_;
        for (float f = bottom - top; next < last && (f -= all[size_t(next)].high) > 0;) ++next;
        if (aimTop_ >= last) next = 0;
        button(p, {x, y0 + h - 36 * s, x + 108 * s, y0 + h - 12 * s}, aimTop_ >= last ? "Back" : "Read more", 0, false, [this, next] { aimTop_ = next, sound::play(sound::Cue::Paper); }, kBlue, "aims:on");
    }
    button(p, {e - 108 * s, y0 + h - 36 * s, e, y0 + h - 12 * s}, "Close", 0, false, [this] { aims_ = aimsCame_ = false, sound::play(sound::Cue::Slide); }, kInk, "aims:away");
}

// Where those are that have a place: a small sign over the town.
void Ui::drawAims(Paint& p, app::Game& g) {
    if (skies_ || waters_ || countries_ || p.v.camera.dist > 3.4e6) return;
    const float s = p.s;
    for (auto& a : book_.all) if (a.state == Aim::Runs) {
        int cell = a.cell;
        const aims::Row r = book_.row(*g.war, a);
        for (auto* tests : {&r.win, &r.lose}) for (auto& line : *tests) for (auto& t : line) if (cell < 0 && t.kind == aims::Test::Hold) cell = t.cell;
        const Pixel q = cell < 0 ? Pixel{} : p.at(spot(g, cell));
        if (!q.ok) continue;
        const float y = q.y - 23 * s;
        const Rect box{q.x - 11 * s, y - 11 * s, q.x + 11 * s, y + 13 * s};
        p.t.line(q.x, y + 8 * s, q.x, q.y - 4 * s, 1.8f * s, 1.8f * s, {kBlue, kHalo, 1.2f * s, 0, false}), p.t.disc(q.x, y, 10 * s, kPaper, kBlue);
        Paint small = p;
        small.s *= 0.75f;
        glyph(small, q.x, y, Sign::Aim, kBlue, kPaper);
        if (over(box) && !hot(mx_, my_)) hint_ = r.title;
        hots_.push_back({box, [this] { aims_ = true, aimsCame_ = false, sound::play(sound::Cue::Paper); }, {}, "aim:" + a.id});
    }
}

// Where manoeuvres are held: tents on the map, and until when.
void Ui::drawExercises(Paint& p, app::Game& g) {
    if (!g.war || skies_ || waters_ || countries_ || p.v.camera.dist > 3.4e6) return;
    const float s = p.s;
    for (auto& e : g.war->exercises) {
        const Pixel q = p.at(spot(g, e.cell));
        if (!q.ok) continue;
        for (float dx : {-7.0f, 5.0f}) for (int k = 0; k < 2; ++k) {
            const float w = k ? 1.8f : 4.2f, x = q.x + dx * s, y = q.y;
            const uint32_t ink = k ? kBlue : kHalo;
            p.t.line(x - 6 * s, y + 5 * s, x, y - 6 * s, w * s, ink), p.t.line(x, y - 6 * s, x + 6 * s, y + 5 * s, w * s, ink), p.t.line(x - 6 * s, y + 5 * s, x + 6 * s, y + 5 * s, w * s, ink);
        }
        label(p, {{q.x, q.y + 21 * s, true}, {q.x, q.y - 14 * s, true}}, e.until ? "Manoeuvres until " + short_(e.until) : "Manoeuvres: they are coming", kBlue, true);
    }
}

// For the accounts at the end: the name of each, and what became of it. His country's own first, then the last of those the war brought.
std::vector<std::pair<std::string, std::string>> Ui::aimsAccount(const app::Game& g) const {
    std::vector<std::pair<std::string, std::string>> out;
    for (int own = 1; own >= 0; --own) for (size_t i = book_.all.size(); i-- > 0 && out.size() < 5;) if (const Aim& a = book_.all[i]; (a.id.find(':') == a.id.npos) == bool(own))
        out.push_back({book_.row(*g.war, a).title, a.state == Aim::Runs ? "open" : (a.state == Aim::Reached ? "achieved, " : a.state == Aim::Missed ? "missed, " : "given up, ") + short_(lastDay(a))});
    return out;
}
}  // namespace ui
