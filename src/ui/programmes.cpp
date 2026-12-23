// "What we are building": the first page of the economy. Left what he has begun, in the order in which it is served, each with the day the economy reckons it is finished and
// what it takes from everything else; right what he could begin today. The economy itself does the reckoning (nation::foresee): nothing here promises anything it does not
// say. The books, thirteen pages of them, are one button away. Never on this page: forced labour, plunder, persecution (docs/economy.md).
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

void Ui::worksOpen(app::Game& g) {
    if (!g.war || !g.front || !begun_ || (modal() && !works_.open)) return;
    if (works_.open) { works_.open = false, sound::play(sound::Cue::Slide); return; }
    works_ = {}, works_.open = true, g.paused = true, sound::play(sound::Cue::Paper);
    g.report("what we are building");
}
// The lists of today. What it all comes to is reckoned one line in a picture: a year takes some hundredths of a second.
void Ui::worksAnew(app::Game& g) {
    campaign::Country& k = *booksOf(g);
    const auto& d = *k.files->data;
    auto& w = works_;
    w.day = g.war->hour / 24, w.war = g.wars, w.as = ahead(k, k.economy, 365), w.takes.clear();
    w.towns = g.war->depots(g.nation);
    const std::vector<int> was = w.at;
    w.wants = nation::wants(k.economy);
    if (auto turns = g.war->turnable(g.nation); !turns.empty()) {
        // One of every kind there is, of those that lie farthest from any enemy: the first is as good as the second.
        std::vector<Work> some;
        for (auto& t : turns) if (std::count_if(some.begin(), some.end(), [&](auto& x) { return x.what == t.what && k.economy.formations()[size_t(x.formation)].type == k.economy.formations()[size_t(t.formation)].type; }) < 4) some.push_back(t);
        w.wants.insert(w.wants.begin() + std::min<long>(2, long(w.wants.size())), {"Turn a division", std::move(some)});
    }
    w.at.assign(w.wants.size(), 0), w.offers.assign(w.wants.size(), {});
    for (size_t i = 0; i < w.wants.size(); ++i) {
        if (i < was.size() && was.size() == w.at.size()) w.at[i] = std::clamp(was[i], 0, int(w.wants[i].of.size()) - 1);
        Work x = w.wants[i].of[size_t(w.at[i])];
        if (x.kind <= Work::Turn) x.number = g.war->number(g.nation, x.what);
        if (x.kind == Work::Raise && !w.towns.empty()) x.place = w.towns[i % w.towns.size()];
        w.offers[i].work = x;
    }
    (void)d;
}
void Ui::worksReckon(app::Game& g) {
    campaign::Country& k = *booksOf(g);
    auto& w = works_;
    for (auto& r : k.economy.works()) if (r.done < 0 && !w.takes.count(r.id)) {
        nation::Economy e = k.economy;
        if (r.kind == Work::Turn) { w.takes[r.id] = ""; continue; }
        e.stop(r.id);
        w.takes[r.id] = nation::takes(k.economy, ahead(k, e, 365), w.as, r.id);
        return;
    }
    if (k.economy.running() >= nation::kPlaces) return;
    for (auto& o : w.offers) if (!o.known) {
        nation::Economy e = k.economy;
        if (o.work.kind == Work::Turn) e.refit(o.work.formation, 1000);
        if (const int id = e.start(o.work); id >= 0) {
            const nation::Outlook then = ahead(k, e, 365);
            o.day = then.day(id), o.alone = nation::itself(k.economy, w.as, o.work), o.takes = nation::takes(e, w.as, then, id);
        }
        o.known = true;
        return;
    }
}

void Ui::worksSheet(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1180 * s, p.v.w - 24 * s), h = std::min(690 * s, p.v.h - 24 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 41);
    p.sheet({x0, y0, x0 + w, y0 + h}, 41);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 34 * s, e = x0 + w - 34 * s;
    const Rect away{e - 100 * s, y0 + h - 44 * s, e, y0 + h - 18 * s};
    auto shut = [this] { works_.open = false, sound::play(sound::Cue::Slide); };
    p.type(x, y0 + 44 * s, "What we are building", 24), p.type(e, y0 + 44 * s, calendar::words(g.war->hour / 24), 15, kInk, Right);
    p.t.box(x, y0 + 74 * s, e, y0 + 74 * s + l, alpha(kInk, 0.7f));
    campaign::Country* k = booksOf(g);
    if (!k) {
        p.type(x, y0 + 108 * s, "The war economy of " + the(g.war->nations[g.nation].name) + " is not kept in this game yet, so nothing can be begun here.", 15);
        button(p, away, "Put away", 0, false, shut, kInk, "build:away");
        return;
    }
    auto& q = works_;
    const nation::Economy& eco = k->economy;
    const nation::Data& d = *k->files->data;
    const int today = g.war->hour / 24;
    if (q.day != today || q.war != g.wars) worksAnew(g); else worksReckon(g);
    const nation::Conference c = nation::conference(eco, eco.policy);
    int64_t asked = 0;
    for (auto& o : c.office) asked += o.asks;
    p.sign(x, y0 + 63 * s, say("Steel: %s t a month. Everybody together asks for %s.", thousands(c.steel / 1000000 * 1000).c_str(), thousands(asked / 1000000 * 1000).c_str()), 13.5f, kFaint);

    // ---- Begun: in the order in which it is served.
    const float mid = std::floor(x + (e - x) * 0.505f), top = y0 + 84 * s, bottom = y0 + h - 54 * s, high = std::floor((bottom - top - 22 * s) / float(nation::kPlaces));
    p.type(x, top + 14 * s, "Begun. The first is served first.", 14.5f);
    auto fits = [&](std::string t, float size, float room) {    // cut at a word
        const Text::Style st{size * s, 0, 0, 0.012f, Text::Sign};
        if (p.t.width(t, st) <= room) return t;
        while (t.size() > 4 && p.t.width(t + "\u2026", st) > room) chop(t);
        return t + "\u2026";
    };
    auto small = [&](Rect r, int way, std::function<void()> click, const std::string& name, const char* hint) {         // -1 up, 1 down, 0 stop, 2 less, 3 more, 4 before, 5 next
        const bool hot = click && over(r);
        const uint32_t ink = !click ? alpha(kFaint, 0.3f) : hot ? kBlue : kInk;
        if (hot) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kBlue, 0.13f)), hint_ = hint;
        const float cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2, a = 4.5f * s, t = 1.7f * s;
        if (way == -1 || way == 1) p.t.line(cx - a, cy - float(way) * a * 0.5f, cx, cy + float(way) * a * 0.6f, t, ink), p.t.line(cx, cy + float(way) * a * 0.6f, cx + a, cy - float(way) * a * 0.5f, t, ink);
        else if (way == 0) p.cross(cx, cy, a * 0.85f, t, ink);
        else if (way <= 3) { p.t.line(cx - a, cy, cx + a, cy, t, ink); if (way == 3) p.t.line(cx, cy - a, cx, cy + a, t, ink); }
        else { const float f = way == 4 ? -1.0f : 1.0f; p.t.line(cx - f * a * 0.5f, cy - a, cx + f * a * 0.6f, cy, t, ink), p.t.line(cx + f * a * 0.6f, cy, cx - f * a * 0.5f, cy + a, t, ink); }
        hots_.push_back({r, std::move(click), {}, name});
    };
    auto change = [this](auto what) { return [this, what] { what(), works_.day = -1, weeksAt_ = -1, sound::play(sound::Cue::Pencil); }; };
    float y = top + 22 * s;
    int n = 0;
    for (auto& r : eco.works()) if (r.done < 0) {
        const float yy = y + high * float(n), right = mid - 26 * s;
        const Rect box{x, yy + 3 * s, right, yy + high - 4 * s};
        p.t.frame(box.x0, box.y0, box.x1, box.y1, l, alpha(kInk, 0.35f));
        p.type(x + 18 * s, yy + 33 * s, say("%d", n + 1), 24, alpha(kInk, 0.45f), Centre);
        const float tx = x + 38 * s, buttons = right - 26 * s, dx = buttons - 6 * s;
        p.type(tx, yy + 23 * s, nation::title(d, r), 16);
        const int day = q.as.day(r.id);
        p.type(dx, yy + 23 * s, day < 0 ? "not within a year" : nation::dayWords(day), 15, day < 0 ? kRed : kInk, Right);
        const int done = nation::share(eco, r);
        p.t.box(tx, yy + 31 * s, dx, yy + 36 * s, alpha(kInk, 0.13f)), p.t.box(tx, yy + 31 * s, tx + (dx - tx) * float(done) / 1000, yy + 36 * s, kBlue);
        std::string how;
        if (r.kind == Work::Raise || r.kind == Work::Turn) {
            const nation::Lack lack = nation::lacks(eco, r.formation);
            const auto& f = eco.formations()[size_t(r.formation)];
            const std::string town = townOf(g, r);
            how = town + (town.empty() ? "" : ". ") + (f.men > 0 ? thousands(f.men) + " men. " : "") + (lack.text.empty() ? say(day < 0 ? "It has its weapons; the instructors are with those before it" : "It has its weapons; %d weeks of drill to come", std::max(1, (day < 0 ? 365 : day - today) + 6) / 7) : "Still short of " + lack.text);
        } else if (r.kind == Work::Pieces) {
            how = thousands(r.made / 1000) + " are made";
        } else if (r.kind == Work::Store) how = thousands(r.made / 1000000 * 1000) + " t laid by";
        else how = r.made >= r.amount ? "The steel is there; machines and halls are going up" : say("%d in a hundred of its steel has been given", int(r.made * 100 / std::max<int64_t>(1, r.amount)));
        const float room = dx - tx;
        const bool late = r.promised > 0 && (day < 0 || day > r.promised + 2);
        const std::string when = (day < 0 ? "" : inWeeks(day - today)) + (late ? (day < 0 ? "" : ", ") + std::string("first reckoned for ") + nation::dayWords(r.promised).substr(0, nation::dayWords(r.promised).size() - 5) : "");
        p.sign(dx, yy + 51 * s, when, 13, late ? kRed : kFaint, Right);
        p.sign(tx, yy + 51 * s, fits(how, 13, room - p.t.width(when, {13 * s, 0, 0, 0.012f, Text::Sign}) - 10 * s), 13, kInk);
        if (const auto t = q.takes.find(r.id); t != q.takes.end() && !t->second.empty()) {
            float ty = yy + 67 * s;
            for (auto& line : p.wrap("At the cost of: " + t->second + ".", 11.5f, room)) { if (ty > box.y1 - 3 * s) break; p.type(tx, ty, line, 11.5f, kRed), ty += 14 * s; }
        }
        const float b0 = box.y0 + 4 * s, bs = (box.y1 - box.y0 - 8 * s) / 3;
        const int id = r.id;
        small({buttons, b0, right - 3 * s, b0 + bs}, -1, n ? std::function<void()>(change([k, id] { k->economy.rank(id, -1); })) : nullptr, say("build:up:%d", n + 1), "Before the one above it");
        small({buttons, b0 + bs, right - 3 * s, b0 + 2 * bs}, 1, n + 1 < eco.running() ? std::function<void()>(change([k, id] { k->economy.rank(id, 1); })) : nullptr, say("build:down:%d", n + 1), "After the one below it");
        small({buttons, b0 + 2 * bs, right - 3 * s, b0 + 3 * bs}, 0, r.kind == Work::Turn ? nullptr : std::function<void()>(change([k, id, this, &g] { g.report("stopped: " + nation::title(*k->files->data, *std::find_if(k->economy.works().begin(), k->economy.works().end(), [&](auto& v) { return v.id == id; }))), k->economy.stop(id); })), say("build:stop:%d", n + 1), r.kind == Work::Turn ? "It has handed in its old weapons: it cannot go back" : r.kind == Work::Raise ? "Stop: its men and weapons go back to the depots" : r.kind == Work::Floor && r.made > 0 ? "Strike it off: what has its steel is built all the same" : "Stop: what is made is there");
        ++n;
    }
    for (int i = n; i < nation::kPlaces; ++i) {
        const float yy = y + high * float(i);
        p.t.frame(x, yy + 3 * s, mid - 26 * s, yy + high - 4 * s, l, alpha(kInk, 0.13f));
        if (i == n) p.sign((x + mid - 26 * s) / 2, yy + high / 2 + 4 * s, n ? "A free place" : "Nothing yet. Begin something on the right.", 13.5f, kFaint, Centre);
    }

    // ---- What he could begin.
    const float rx = mid + 4 * s;
    p.t.box(mid - 11 * s, top, mid - 11 * s + l, bottom, alpha(kInk, 0.25f));
    const bool full = eco.running() >= nation::kPlaces;
    p.type(rx, top + 14 * s, full ? "Five things at a time. Stop one to begin another." : "What we could begin", 14.5f, full ? kRed : kInk);
    const float each = std::floor((bottom - top - 22 * s) / float(std::max<size_t>(1, q.offers.size())));
    for (size_t i = 0; i < q.offers.size(); ++i) {
        const Offer& o = q.offers[i];
        const auto& kinds = q.wants[i].of;
        const float yy = y + each * float(i);
        p.t.box(rx, yy + each - 2 * s, e, yy + each - 2 * s + l, alpha(kRule, 0.8f));
        float tx = rx;
        const auto turn = [this, i, &g](int by) { return [this, i, by, &g] {
            auto& v = works_;
            const int m = int(v.wants[i].of.size());
            v.at[i] = (v.at[i] + by + m) % m;
            Work x2 = v.wants[i].of[size_t(v.at[i])];
            if (x2.kind <= Work::Turn) x2.number = g.war->number(g.nation, x2.what);
            if (x2.kind == Work::Raise) x2.place = v.offers[i].work.place;
            v.offers[i] = {x2}, sound::play(sound::Cue::Pencil);
        }; };
        if (kinds.size() > 1) small({tx - 4 * s, yy + 1 * s, tx + 14 * s, yy + 21 * s}, 4, turn(-1), say("offer:before:%zu", i + 1), "Another kind"), small({tx + 14 * s, yy + 1 * s, tx + 32 * s, yy + 21 * s}, 5, turn(1), say("offer:next:%zu", i + 1), "Another kind");
        tx += 38 * s;
        std::string name = nation::title(d, o.work);
        if (o.work.kind == Work::Turn) for (auto& u : g.war->units) if (u.nation == g.nation && u.formation == o.work.formation && !u.gone_()) name = u.name + " into " + (nation::noun(d, o.work.what)[0] == 'A' ? "an " : "a ") + nation::noun(d, o.work.what);
        name = [&] { const Text::Style st{15 * s, 0, 0, 0, Text::Typewriter}; const float room = e - 70 * s - tx; if (p.t.width(name, st) <= room) return name; while (name.size() > 4 && p.t.width(name + "\u2026", st) > room) chop(name); return name + "\u2026"; }();
        p.type(tx, yy + 16 * s, name, 15);
        const float after = tx + p.t.width(name, {15 * s, 0, 0, 0, Text::Typewriter}) + 8 * s;
        if (const int64_t step = nation::step(o.work)) {
            auto by = [this, i](int64_t much) { return [this, i, much] { auto& v = works_.offers[i]; v.work.amount = std::max<int64_t>(std::llabs(much), v.work.amount + much), v.known = false, sound::play(sound::Cue::Pencil); }; };
            small({after, yy + 1 * s, after + 18 * s, yy + 21 * s}, 2, o.work.amount > step ? std::function<void()>(by(-step)) : nullptr, say("offer:less:%zu", i + 1), "Fewer"), small({after + 18 * s, yy + 1 * s, after + 36 * s, yy + 21 * s}, 3, by(step), say("offer:more:%zu", i + 1), "More");
        } else if (o.work.kind == Work::Raise && !q.towns.empty()) {
            const std::string town = "at " + g.war->townAt(o.work.place);
            const Rect r{after, yy + 3 * s, after + p.t.width(town, {13 * s, 0, 0, 0.012f, Text::Sign}) + 4 * s, yy + 21 * s};
            p.sign(after, yy + 16 * s, town, 13, kBlue);
            if (over(r)) p.t.box(r.x0, yy + 18 * s, r.x1, yy + 18 * s + l, kBlue), hint_ = "Another town";
            hots_.push_back({r, [this, i] { auto& v = works_; auto at = std::find(v.towns.begin(), v.towns.end(), v.offers[i].work.place); v.offers[i].work.place = at == v.towns.end() || ++at == v.towns.end() ? v.towns[0] : *at; }, {}, say("offer:town:%zu", i + 1)});
        }
        const Rect go{e - 62 * s, yy + 2 * s, e, yy + 24 * s};
        button(p, go, "Begin", 0, false, full ? std::function<void()>() : [this, i, &g, k] {
            auto& v = works_;
            const Offer mine = v.offers[i];
            const int id = g.war->build(g.nation, mine.work);
            if (id >= 0) { if (mine.known) k->economy.promise(id, mine.day); g.report("begun: " + nation::title(*k->files->data, mine.work) + (mine.day > 0 ? ", " + nation::dayWords(mine.day) : "")), sound::play(sound::Cue::Stamp); }
            v.day = -1, weeksAt_ = -1;
        }, kRed, say("offer:begin:%zu", i + 1));
        // The day, how much sooner than without his word, and what it costs.
        // What was reckoned before the last free place was taken is not true any more.
        std::string line = !o.known ? full ? "" : "..." : o.day < 0 ? "Not within a year" : nation::dayWords(o.day);
        if (o.known && o.day >= 0) {
            if ((o.work.kind == Work::Pieces || o.work.kind == Work::Store) && std::any_of(eco.works().begin(), eco.works().end(), [&](auto& r) { return r.done < 0 && r.kind == o.work.kind && (r.kind == Work::Store || r.what == o.work.what); })) line = "Added to the order that runs: " + line;
            else if (o.work.kind == Work::Pieces) line += o.alone < 0 ? ". Without your word not within a year" : o.alone - o.day >= 3 ? ". " + soon(o.alone - o.day) + " sooner than without your word" : ". It comes as soon without your word";
            else if (o.work.kind == Work::Raise) line += std::string(". ") + [&] { const std::string& t = d.types[size_t(o.work.what)].name; const size_t comma = t.find(", "); return comma == std::string::npos ? "" : char(std::toupper(t[comma + 2])) + t.substr(comma + 3) + ", "; }() + thousands(d.patterns[size_t(d.pattern(o.work.what, today))].men) + " men";
        }
        p.sign(tx, yy + 32 * s, fits(line, 13, e - tx), 13, full ? kFaint : kInk);
        std::string cost = o.takes;
        if (o.work.kind <= Work::Turn) { const std::string out = "takes " + nation::outfit(d, o.work.what, today) + (o.work.kind == Work::Raise ? ", and men: " + thousands(eco.trained() / 1000 * 1000) + " are trained and free" : ""); cost = cost.empty() ? out : cost + "; " + out; }
        if (o.known && !full && !cost.empty() && each > 46 * s) p.sign(tx, yy + 46 * s, fits(cost, 12, e - tx), 12, full ? kFaint : kRed);
    }

    // What is finished, the last three.
    std::string done;
    int shown = 0;
    std::vector<Work> over_;
    for (auto& r : eco.works()) if (r.done >= 0 && r.promised != Work::kStruck) over_.push_back(r);
    std::stable_sort(over_.begin(), over_.end(), [](auto& a, auto& b) { return a.done > b.done; });
    for (size_t i = 0; i < over_.size() && shown < 3; ++i) if (const Work& r = over_[i]; true) done += (done.empty() ? "Finished: " : "; ") + nation::title(d, r) + ", " + nation::dayWords(r.done), ++shown;
    if (!done.empty()) p.sign(x + 130 * s, y0 + h - 27 * s, fits(done, 13, away.x0 - x - 160 * s), 13, kBlue);
    button(p, {x, y0 + h - 44 * s, x + 110 * s, y0 + h - 18 * s}, "All the books", 0, false, [this, &g] { works_.open = false, g.books = 2, sound::play(sound::Cue::Paper); }, kInk, "build:books");
    button(p, away, "Put away", 0, false, shut, kInk, "build:away");
}
}  // namespace ui
