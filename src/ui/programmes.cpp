// What he has begun, in the order in which it is served, each with the day the economy reckons it is finished and what it takes from everything else; and one line for a thing
// that can be begun. The economy itself does the reckoning (nation::foresee): nothing here promises anything it does not say. Never among it: forced labour, plunder,
// persecution (docs/economy.md).
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using nation::Work;

campaign::Country* Ui::booksOf(const app::Game& g) const { return g.war ? g.war->books(g.nation) : nullptr; }
nation::Outlook Ui::ahead(const campaign::Country& k, const nation::Economy& e, int days) const {
    if (const int today = k.economy.today(); earlyDay_ != today) earlyDay_ = today, early_ = nation::soon(*k.files, k.economy, k.asked, today - (k.economy.warSince() ? k.economy.warSince() : k.files->data->begins));
    return nation::foresee(*k.files, e, k.following != 0, days, early_);
}
std::string Ui::townOf(const app::Game& g, const Work& w) { return w.place >= 0 && g.war->friends(g.nation, g.war->owner[size_t(w.place)]) ? g.war->townAt(w.place) : ""; }
static std::string inWeeks(int days) { return days < 1 ? "today" : days == 1 ? "tomorrow" : days < 14 ? say("in %d days", days) : days < 100 ? say("in %d weeks", (days + 3) / 7) : say("in %d months", (days + 15) / 30); }
static std::string soon(int days) { return days < 14 ? days == 1 ? "a day" : say("%d days", days) : days < 100 ? say("%d weeks", (days + 3) / 7) : say("%d months", (days + 15) / 30); }

std::string Ui::fits(Paint& p, std::string t, float size, float room, bool typed) const {
    const Text::Style st{size * p.s, 0, 0, typed ? 0 : 0.012f, typed ? Text::Typewriter : Text::Sign};
    if (p.t.width(t, st) <= room) return t;
    while (t.size() > 4 && p.t.width(t + "\u2026", st) > room) chop(t);
    return t + "\u2026";
}
void Ui::nib(Paint& p, Rect r, int way, std::function<void()> click, const std::string& name, const char* hint) {
    const float s = p.s;
    const bool hot = click && over(r);
    const uint32_t ink = !click ? alpha(kFaint, 0.3f) : hot ? kBlue : kInk;
    if (hot) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kBlue, 0.13f)), hint_ = hint;
    const float cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2, a = 4.5f * s, t = 1.7f * s;
    if (way == -1 || way == 1) p.t.line(cx - a, cy - float(way) * a * 0.5f, cx, cy + float(way) * a * 0.6f, t, ink), p.t.line(cx, cy + float(way) * a * 0.6f, cx + a, cy - float(way) * a * 0.5f, t, ink);
    else if (way == 0) p.cross(cx, cy, a * 0.85f, t, ink);
    else if (way <= 3) { p.t.line(cx - a, cy, cx + a, cy, t, ink); if (way == 3) p.t.line(cx, cy - a, cx, cy + a, t, ink); }
    else { const float f = way == 4 ? -1.0f : 1.0f; p.t.line(cx - f * a * 0.5f, cy - a, cx + f * a * 0.6f, cy, t, ink), p.t.line(cx + f * a * 0.6f, cy, cx - f * a * 0.5f, cy + a, t, ink); }
    hots_.push_back({r, std::move(click), {}, name});
}

// ---- Begun ----------------------------------------------------------------------------------------------------
void Ui::begunList(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const nation::Economy& eco = k->economy;
    const nation::Data& d = *k->files->data;
    auto& q = works_;
    const float s = p.s, l = std::max(1.0f, s), x = r.x0, right = r.x1, high = std::floor((r.y1 - r.y0) / float(nation::kPlaces));
    const int today = g.war->hour / 24;
    auto change = [this](auto what) { return [this, what] { what(), changed(), sound::play(sound::Cue::Pencil); }; };
    int n = 0;
    for (auto& w : eco.works()) if (w.done < 0) {
        const float yy = r.y0 + high * float(n);
        const Rect box{x, yy + 3 * s, right, yy + high - 4 * s};
        p.t.frame(box.x0, box.y0, box.x1, box.y1, l, alpha(kInk, 0.35f));
        p.type(x + 18 * s, yy + 33 * s, say("%d", n + 1), 24, alpha(kInk, 0.45f), Centre);
        const float tx = x + 38 * s, buttons = right - 26 * s, dx = buttons - 6 * s;
        const int day = q.as.day(w.id);
        const std::string when = day < 0 ? "not within a year" : nation::dayWords(day);
        p.type(tx, yy + 23 * s, fits(p, nation::title(d, w), 16, dx - tx - p.t.width(when, {15 * s, 0, 0, 0, Text::Typewriter}) - 10 * s, true), 16);
        p.type(dx, yy + 23 * s, when, 15, day < 0 ? kRed : kInk, Right);
        const int done = nation::share(eco, w);
        p.t.box(tx, yy + 31 * s, dx, yy + 36 * s, alpha(kInk, 0.13f)), p.t.box(tx, yy + 31 * s, tx + (dx - tx) * float(done) / 1000, yy + 36 * s, kBlue);
        std::string how;
        if (w.kind == Work::Raise || w.kind == Work::Turn) {
            const nation::Lack lack = nation::lacks(eco, w.formation);
            const auto& f = eco.formations()[size_t(w.formation)];
            const std::string town = townOf(g, w);
            how = town + (town.empty() ? "" : ". ") + (f.men > 0 ? thousands(f.men) + " men. " : "") + (lack.text.empty() ? say(day < 0 ? "It has its weapons; the instructors are with those before it" : "It has its weapons; %d weeks of drill to come", std::max(1, (day < 0 ? 365 : day - today) + 6) / 7) : "Still short of " + lack.text);
        } else if (w.kind == Work::Pieces) how = thousands(w.made / 1000) + " are made";
        else if (w.kind == Work::Store) how = thousands(w.made / 1000000 * 1000) + " t laid by";
        else how = w.made >= w.amount ? "The steel is there; machines and halls are going up" : say("%d in a hundred of its steel has been given", int(w.made * 100 / std::max<int64_t>(1, w.amount)));
        const bool late = w.promised > 0 && (day < 0 || day > w.promised + 2);
        const std::string note = (day < 0 ? "" : inWeeks(day - today)) + (late ? (day < 0 ? "" : ", ") + std::string("first reckoned for ") + nation::dayWords(w.promised).substr(0, nation::dayWords(w.promised).size() - 5) : "");
        p.sign(dx, yy + 51 * s, note, 13, late ? kRed : kFaint, Right);
        p.sign(tx, yy + 51 * s, fits(p, how, 13, dx - tx - p.t.width(note, {13 * s, 0, 0, 0.012f, Text::Sign}) - 10 * s), 13, kInk);
        if (const auto t = q.takes.find(w.id); t != q.takes.end() && !t->second.empty()) {
            float ty = yy + 67 * s;
            for (auto& line : p.wrap("At the cost of: " + t->second + ".", 11.5f, dx - tx)) { if (ty > box.y1 - 3 * s) break; p.type(tx, ty, line, 11.5f, kRed), ty += 14 * s; }
        }
        const float b0 = box.y0 + 4 * s, bs = (box.y1 - box.y0 - 8 * s) / 3;
        const int id = w.id;
        nib(p, {buttons, b0, right - 3 * s, b0 + bs}, -1, n ? std::function<void()>(change([k, id] { k->economy.rank(id, -1); })) : nullptr, say("build:up:%d", n + 1), "Before the one above it");
        nib(p, {buttons, b0 + bs, right - 3 * s, b0 + 2 * bs}, 1, n + 1 < eco.running() ? std::function<void()>(change([k, id] { k->economy.rank(id, 1); })) : nullptr, say("build:down:%d", n + 1), "After the one below it");
        nib(p, {buttons, b0 + 2 * bs, right - 3 * s, b0 + 3 * bs}, 0, w.kind == Work::Turn ? nullptr : std::function<void()>(change([k, id, &g] { g.report("stopped: " + nation::title(*k->files->data, *std::find_if(k->economy.works().begin(), k->economy.works().end(), [&](auto& v) { return v.id == id; }))), k->economy.stop(id); })), say("build:stop:%d", n + 1), w.kind == Work::Turn ? "It has handed in its old weapons: it cannot go back" : w.kind == Work::Raise ? "Stop: its men and weapons go back to the depots" : w.kind == Work::Floor && w.made > 0 ? "Strike it off: what has its steel is built all the same" : "Stop: what is made is there");
        ++n;
    }
    for (int i = n; i < nation::kPlaces; ++i) {
        const float yy = r.y0 + high * float(i);
        p.t.frame(x, yy + 3 * s, right, yy + high - 4 * s, l, alpha(kInk, 0.13f));
        if (i == n) p.sign((x + right) / 2, yy + high / 2 + 4 * s, n ? "A free place" : "Nothing yet. Begin something on one of the pages above.", 13.5f, kFaint, Centre);
    }
}

// ---- One thing that can be begun --------------------------------------------------------------------------------
// Two lines and a button: what and how many, the day and how much sooner than without his word, and what it costs. Gives the height it took.
float Ui::orderRow(Paint& p, app::Game& g, float x, float y, float e, const std::string& id, Work start, const std::string& word) {
    campaign::Country* k = booksOf(g);
    const nation::Economy& eco = k->economy;
    const nation::Data& d = *k->files->data;
    const float s = p.s;
    const int today = eco.today();
    auto at = works_.orders.find(id);
    if (at == works_.orders.end() || at->second.kind != start.kind || at->second.what != start.what || (start.kind == Work::Turn && at->second.formation != start.formation)) at = works_.orders.insert_or_assign(id, start).first;
    Work& w = at->second;
    if (w.kind <= Work::Turn) w.number = g.war->number(g.nation, w.what);
    const bool same = (w.kind == Work::Pieces || w.kind == Work::Store) && std::any_of(eco.works().begin(), eco.works().end(), [&](auto& r) { return r.done < 0 && r.kind == w.kind && (r.kind == Work::Store || r.what == w.what); });
    const bool full = eco.running() >= nation::kPlaces && !same;
    std::string name = nation::title(d, w);
    if (w.kind == Work::Turn) for (auto& u : g.war->units) if (u.nation == g.nation && u.formation == w.formation && !u.gone_()) name = u.name + " into " + (nation::noun(d, w.what)[0] == 'A' ? "an " : "a ") + nation::noun(d, w.what);
    name = fits(p, name, 15, e - 78 * s - x - 44 * s, true);
    p.type(x, y + 16 * s, name, 15);
    const float after = x + p.t.width(name, {15 * s, 0, 0, 0, Text::Typewriter}) + 8 * s;
    if (const int64_t step = nation::step(w)) {
        auto by = [this, id](int64_t much) { return [this, id, much] { auto& v = works_.orders[id]; v.amount = std::max<int64_t>(std::llabs(much), v.amount + much), sound::play(sound::Cue::Pencil); }; };
        nib(p, {after, y + 1 * s, after + 18 * s, y + 21 * s}, 2, w.amount > step ? std::function<void()>(by(-step)) : nullptr, "order:less:" + id, "Fewer"), nib(p, {after + 18 * s, y + 1 * s, after + 36 * s, y + 21 * s}, 3, by(step), "order:more:" + id, "More");
    }
    const Trial* t = full ? nullptr : &trial("order:" + id + say(":%d:%d:%lld:%d", w.kind, w.what, (long long)w.amount, w.formation), [w](nation::Economy& c) { if (w.kind == Work::Turn) c.refit(w.formation, 1000); return c.start(w); });
    button(p, {e - 70 * s, y + 2 * s, e, y + 24 * s}, word.c_str(), 0, false, full ? std::function<void()>() : [this, id, &g, k, day = t->known ? t->day : -1, known = t->known] {
        const Work mine = works_.orders[id];
        if (const int n = g.war->build(g.nation, mine); n >= 0) { if (known) k->economy.promise(n, day); g.report("begun: " + nation::title(*k->files->data, mine) + (day > 0 ? ", " + nation::dayWords(day) : "")), sound::play(sound::Cue::Stamp); }
        works_.orders.erase(id), changed();
    }, kRed, "order:begin:" + id);
    std::string line, cost;
    if (full) line = "Five things at a time. Stop one on the Overview to begin another.";
    else if (!t->known) line = "...";
    else if (t->day < 0) line = "Not within a year";
    else {
        line = nation::dayWords(t->day);
        if (same) line = "Added to the order that runs: " + line;
        else if (w.kind == Work::Pieces) line += t->alone < 0 ? ". Without your word not within a year" : t->alone - t->day >= 3 ? ". " + soon(t->alone - t->day) + " sooner than without your word" : ". It comes as soon without your word";
    }
    if (t && t->known) cost = t->takes.empty() ? "Nothing else has less for it." : "At the cost of: " + t->takes + ".";
    p.sign(x, y + 33 * s, fits(p, line, 13, e - x), 13, full ? kRed : kInk);
    float yy = y + 48 * s;
    if (!cost.empty()) for (auto& q : p.wrap(cost, 11.5f, e - x)) p.type(x, yy, q, 11.5f, t->takes.empty() ? kFaint : kRed), yy += 14 * s;
    (void)today;
    return yy - y;
}
}  // namespace ui
