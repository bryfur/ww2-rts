// "The next weeks": a narrow strip under the clock with the player's own dates: what he is building, divisions that will be ready, orders on their way, answers that are due.
// A click goes there. When something of his is finished a slip says so, with the day it was promised for. Of others only what our own staff expects: allied divisions that
// are to land with us; nothing of the enemy is ever here.
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "nation/papers.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using nation::Work;
constexpr int kWeeks = 8;

// "Infantry Divisions", "Divisions for Guard Duty", "Garrisons or Brigades", "Mechanised Corps".
static std::string many_(std::string n) {
    size_t at = 0;
    if (const size_t k = n.find(" or "); k != n.npos && k && n[k - 1] != 's') n.insert(k, "s");
    if (at = std::min(n.find(" for "), n.find(" of ")); at != n.npos) { if (at && n[at - 1] != 's' && n[at - 1] != 'y') n.insert(at, "s"); return n; }
    return n.ends_with("s") ? n : n + "s";
}
void Ui::weeks(app::Game& g) {
    const campaign::Campaign& c = *g.war;
    const int today = c.hour / 24, end = today + kWeeks * 7;
    // The forecast is made once a day and when he changes something; papers and orders are looked at again whenever there is another one, or an hour has gone by.
    const bool anew = weeksAt_ != today || weeksWar_ != g.wars;
    weeksAt_ = today, weeksWar_ = g.wars;
    weeks_.clear();
    auto add = [&](Date_ d) { if (d.day >= today && (d.day < end || d.great)) weeks_.push_back(std::move(d)); };          // his own also when they are far away: they stand at the end of the line
    auto spotOf = [&](int cell) { return cell >= 0 ? Spot{c.ground->mapX(cell), c.ground->mapY(cell)} : Spot{}; };
    if (const campaign::Country* k = booksOf(g)) {
        const nation::Data& d = *k->files->data;
        if (anew) weeksAhead_ = ahead(*k, k->economy, k->economy.running() ? 240 : kWeeks * 7);
        const nation::Outlook& o = weeksAhead_;
        for (auto& w : k->economy.works()) if (w.done < 0) if (const int day = o.day(w.id); day >= 0)
            add({day, w.kind <= Work::Turn ? Sign::Troops : Sign::Works, nation::title(d, w) + (w.kind <= Work::Turn ? " is ready" + (townOf(g, w).empty() ? "" : " at " + townOf(g, w)) : w.kind == Work::Store ? "" : w.kind == Work::Floor ? " is finished" : " are delivered"), {}, "", true, true});
        // Of the plan's own divisions the days are the economy's, for those that are formed at home; so many of a kind in a week are one line.
        std::map<std::pair<int, int>, std::pair<int, int>> many;                // [week, type]: how many, the first day
        if (k->raises) for (auto& r : o.ready) if (!r.work) if (r.day < end) { auto& m = many[{(r.day - today) / 7, r.type}]; if (!m.first++) m.second = r.day; }
        for (auto& [key, m] : many) { const std::string noun = nation::noun(d, key.second); add({m.second, Sign::Troops, (m.first == 1 ? std::string(noun[0] == 'A' || noun[0] == 'I' ? "An " : "A ") + noun + " is ready" : say("%d new %s are ready", m.first, many_(noun).c_str())), {}, "", true}); }
    }
    // Divisions that stand somewhere and are not ready yet; then those that are still to come by the calendar, ours and the allies' that land with us.
    std::map<int, std::vector<int>> forming;
    for (size_t i = 0; i < c.units.size(); ++i) if (auto& u = c.units[i]; u.nation == g.nation && u.state == campaign::State::Mobilising && u.ready > c.hour && u.ready < campaign::Campaign::kNever) {
        const campaign::Country* k = booksOf(g);
        if (k && u.formation >= 0 && k->economy.workOf(u.formation)) continue;
        forming[u.ready / 24].push_back(int(i));
    }
    for (auto& [day, who] : forming) add({day, Sign::Troops, who.size() == 1 ? c.units[size_t(who[0])].name + " is ready" : say("%zu divisions are ready", who.size()), spotOf(c.units[size_t(who[0])].cell)});
    std::map<std::pair<int, int>, std::vector<int>> coming;     // [day, country]
    const campaign::Country* mine = booksOf(g);
    for (size_t i = 0; i < c.later.size(); ++i) {
        const campaign::Unit& u = c.later[i];
        if ((i < c.joined.size() && c.joined[i]) || u.cell < 0 || !c.friends(g.nation, u.nation) || std::any_of(c.rebuilt.begin(), c.rebuilt.end(), [&](auto& r) { return r.id == u.id; })) continue;
        if (u.nation != g.nation && c.seat(u.nation) >= 0 && !c.ground->byLand(u.cell, c.seat(u.nation))) continue;       // over the sea they come when their government sends them: below
        if (u.nation == g.nation ? mine && mine->raises : c.owner[size_t(u.cell)] != g.nation) continue;
        coming[{std::max(u.ready / 24, today), u.nation}].push_back(int(i));
    }
    for (auto& [key, who] : coming) {
        const campaign::Unit& u = c.later[size_t(who[0])];
        const bool ours = key.second == g.nation;
        const std::string whose = ours ? "" : people(c.nations[size_t(key.second)].name) + " ";
        add({key.first, Sign::Troops, who.size() == 1 ? (ours ? u.name : "The " + whose + u.name) + (ours ? " is ready" : " is expected") : say("%zu %sdivisions are %s", who.size(), whose.c_str(), ours ? "ready" : "expected"), spotOf(u.cell)});
    }
    // Troops of an ally over the sea who are on their way to us, or ours to him; and what he has promised. campaign/allies.cpp
    for (auto& f : c.overseas) if (f.host == g.nation || f.nation == g.nation) {
        std::map<int, std::vector<int>> ashore;
        for (size_t i = 0; i < f.bound.size() && i < f.lands.size(); ++i) ashore[std::max(f.lands[i] / 24, today)].push_back(f.bound[i]);
        for (auto& [day, who] : ashore) {
            const std::string whose = f.nation == g.nation ? "Our " : "The " + people(c.nations[f.nation].name) + " ";
            add({day, Sign::Troops, who.size() == 1 ? whose + c.units[size_t(who[0])].name + " lands" + (f.quay >= 0 ? " at " + c.townAt(f.quay) : "") : say("%zu %sdivisions land", who.size(), f.nation == g.nation ? "of our " : (people(c.nations[f.nation].name) + " ").c_str()), spotOf(f.quay >= 0 ? f.quay : f.place)});
        }
        if (f.promised > 0 && f.host == g.nation) add({f.by / 24, Sign::Troops, say("%d more %s promised by %s", int(f.promised), f.promised == 1 ? "division" : "divisions", c.city(f.nation).c_str()), spotOf(f.quay >= 0 ? f.quay : f.place)});
        if (f.plea && f.host == g.nation) add({f.due / 24, Sign::Page, c.city(f.nation) + " answers", {}});
    }
    // Answers. What he has begun himself lies there until it is done.
    for (auto& q : g.papers) if (q.kind == app::Paper::Question && q.answers.size() > 1 && q.due > c.hour) add({q.due / 24, Sign::Papers, q.quiet ? q.title + ": done" : "Answer due: " + q.title, {}, q.id});
    // A step of a path that is under way: paths.cpp.
    if (c.cabinets && c.cabinets.power[g.nation] >= 0) for (size_t i = 0; i < c.cabinets.data->steps.size(); ++i) if (const auto& t = c.cabinets.states.stride(int(i)); t.state == states::States::Stride::Going && c.cabinets.data->paths[size_t(c.cabinets.data->steps[i].path)].power == c.cabinets.power[g.nation])
        add({t.due, Sign::Stones, c.cabinets.data->steps[i].title + ": done", {}, "", false, true});
    // His army in peace: who sets out for another garrison.
    std::map<int, std::vector<int>> leave;
    for (size_t i = 0; i < c.units.size(); ++i) if (auto& u = c.units[i]; u.nation == g.nation && !u.gone_() && u.bound >= 0 && u.leaves > c.hour) leave[u.leaves / 24].push_back(int(i));
    for (auto& [day, who] : leave) add({day, Sign::Troops, who.size() == 1 ? c.units[size_t(who[0])].name + " leaves for " + c.place(c.units[size_t(who[0])].bound) : say("%zu divisions leave for other garrisons", who.size()), spotOf(c.units[size_t(who[0])].cell)});
    // His own attack that is prepared, and orders on their way.
    for (auto& d : c.deployments) if (d.nation == g.nation && d.hour > c.hour) add({d.hour / 24, Sign::Arrow, "Our attack", d.place.empty() ? Spot{} : spotOf(d.place[0]), "", false, true});
    std::map<int, std::vector<int>> orders;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (auto& q = c.hqs[h]; q.nation == g.nation && q.orderIn > 0) orders[(c.hour + q.orderIn) / 24].push_back(int(h));
    for (auto& [day, who] : orders) add({day, Sign::Page, who.size() == 1 ? "Your order reaches " + c.hqs[size_t(who[0])].name : say("Your orders reach %zu armies", who.size()), base(g, who[0]).at});
    std::stable_sort(weeks_.begin(), weeks_.end(), [](auto& a, auto& b) { return a.day != b.day ? a.day < b.day : a.great > b.great; });
}

// Every hour: what of his has been finished. The slip compares with the day he was given when he began it.
void Ui::weeksTell(app::Game& g) {
    const campaign::Country* k = g.front && begun_ ? booksOf(g) : nullptr;
    if (!k) return;
    // What came of an answer he gave some months ago: once, on the day it was to be looked at.
    std::string came;
    int code = 0;
    for (auto& a : k->economy.echoes()) if (a.came >= 0 && a.day == g.war->hour / 24 && !finished_.count(-a.code)) {
        came += (came.empty() ? "" : " ") + nation::echoWords(*k->files->data, a), code = a.code;
        if (&a == &k->economy.echoes().back() || (&a + 1)->code != code) break;
    }
    if (code) {
        finished_[-code] = 1;
        const std::string what = nation::echoTitle(code);
        news_.push_back({g.war->hour, what + " " + came, 0, 2, false, {}});
        call(g, what, came, {}, BuildingPage), wirePage_ = Production, sound::play(sound::Cue::Telegram), g.report("came of it: " + what + " " + came);
    }
    if (!finished_.count(0)) {                                  // of a file that has just been opened he knows what is old
        finished_[0] = 0;
        for (auto& w : k->economy.works()) if (w.done >= 0 && g.war->hour / 24 - w.done > 2) finished_[w.id] = w.done;
    }
    for (auto& w : k->economy.works()) if (w.done >= 0 && !finished_.count(w.id)) {
        const campaign::Unit* unit = nullptr;
        for (auto& u : g.war->units) if (w.formation >= 0 && u.nation == g.nation && u.formation == w.formation && u.cell >= 0 && !u.gone_()) unit = &u;
        if (w.kind <= Work::Turn && !unit) continue;             // no place for it yet: it is told of when it stands somewhere
        finished_[w.id] = w.done;
        if (w.promised == Work::kStruck) continue;
        const nation::Data& d = *k->files->data;
        const std::string name = nation::title(d, w), town = unit ? near(g, g.war->ground->mapX(unit->cell), g.war->ground->mapY(unit->cell)) : "";
        std::string what = name + (w.kind == Work::Raise ? " is ready" + (town.empty() ? "" : town[0] >= '0' && town[0] <= '9' ? ", " + town : " at " + town) : w.kind == Work::Turn ? " is ready" : w.kind == Work::Store ? ": done" : w.kind == Work::Floor ? " is finished" : " are delivered"), under;
        if (w.promised > 0) { const int late = w.done - w.promised; under = "Begun on " + nation::dayWords(w.begun) + ", planned for " + nation::dayWords(w.promised) + (std::abs(late) < 2 ? ": on time." : late > 0 ? say(": %d days late.", late) : say(": %d days early.", -late)); }
        Spot at{};
        if (unit) at = {g.war->ground->mapX(unit->cell), g.war->ground->mapY(unit->cell)};
        news_.push_back({g.war->hour, what, 1, 2, at.x != 0, at});
        call(g, what, under, at, at.x != 0 ? Nothing : BuildingPage), wirePage_ = w.kind == Work::Store ? Supplies : w.kind <= Work::Turn ? Recruitment : Production, sound::play(sound::Cue::Telegram);
        g.report("finished: " + what + ". " + under);
        weeksAt_ = -1, works_.day = -1;
    }
}

void Ui::weeksSlip(Paint& p, app::Game& g) {
    under_ = 0;
    if (!papers_ || !g.front || !begun_ || modal() || !g.war || tool_ != Tool::None || drawing_) return;       // with the pencil in hand the map is wanted, not one more paper on it
    size_t seen = size_t(g.war->hour) * 1000003;
    for (auto& q : g.papers) seen = (seen ^ std::hash<std::string>()(q.id)) * 1099511628211ull;
    for (size_t i = 0; i < g.war->hqs.size(); ++i) if (auto& q = g.war->hqs[i]; q.nation == g.nation && q.orderIn > 0) seen = (seen ^ (i * 512 + size_t(q.orderIn))) * 1099511628211ull;
    for (auto& f : g.war->overseas) if (f.host == g.nation || f.nation == g.nation) seen = (seen ^ (f.bound.size() * 64 + size_t(f.plea) * 8 + size_t(std::max<int>(0, f.promised)))) * 1099511628211ull;       // campaign/allies.cpp
    if (weeksAt_ != g.war->hour / 24 || weeksWar_ != g.wars || seen != weeksSeen_) weeks(g), weeksSeen_ = seen;
    const float s = p.s, w = kClock * s, x = clockLeft(p), y = 45 * s, h = 43 * s;
    const Rect r{x, y, x + w, y + h};
    under_ = h - 2 * s;
    const Laid laid = lay(p, 42);
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 6 * s, s, 43);
    hots_.push_back({r, {}, {}, "weeks"});
    const int today = g.war->hour / 24;
    const float x0 = x + 14 * s, x1 = x + w - 14 * s, ly = y + 32 * s, day = (x1 - x0) / float(kWeeks * 7);
    p.t.box(x0, ly, x1, ly + std::max(1.0f, 1.4f * s), alpha(kInk, 0.55f));
    for (int i = 0; i < kWeeks * 7; ++i) {
        const auto t = calendar::dateOf(today + i);
        const float a = x0 + day * float(i);
        if ((today + i) % 7 == 5) p.t.box(a, ly - 2 * s, a + std::max(1.0f, s), ly + 3 * s, alpha(kInk, 0.4f));               // Mondays
        if (t.day == 1) p.t.box(a, ly - 5 * s, a + std::max(1.0f, 1.4f * s), ly + 5 * s, kInk), p.sign(a + 3 * s, ly + 10 * s, calendar::monthName(t.month), 9.5f, kFaint);
    }
    // One sign for a day; the one under the pointer, else the first, is said in words.
    int say_ = -1;
    float last = -100;
    std::vector<std::pair<int, float>> put;
    for (size_t i = 0; i < weeks_.size(); ++i) {
        const float a = std::clamp(x0 + day * (float(weeks_[i].day - today) + 0.5f), x0 + 5 * s, x1);
        if (a - last < 9 * s && !(weeks_[i].great && !put.empty() && !weeks_[size_t(put.back().first)].great)) continue;
        if (a - last < 9 * s) put.pop_back();
        put.push_back({int(i), a}), last = a;
    }
    for (auto& [i, a] : put) {
        const Date_& d = weeks_[size_t(i)];
        const Rect q{a - 5 * s, y + 18 * s, a + 5 * s, r.y1};
        if (over(q)) say_ = i;
        const uint32_t ink = d.great ? kBlue : kInk;
        if (d.sign == Sign::Troops) p.t.box(a - 4 * s, ly - 6 * s, a + 4 * s, ly, ink);
        else if (d.sign == Sign::Works) p.t.disc(a, ly - 3 * s, 3.6f * s, ink, 0);
        else if (d.sign == Sign::Papers) p.t.box(a - 3 * s, ly - 7 * s, a + 3 * s, ly + s, kPaper), p.t.frame(a - 3 * s, ly - 7 * s, a + 3 * s, ly + s, 1.3f * s, kRed);
        else p.t.line(a, ly - 8 * s, a, ly, 2.4f * s, d.sign == Sign::Arrow ? kRed : ink);
    }
    // Without a finger on it: what comes within the week, else the first of his own, else the first there is.
    if (say_ < 0 && !weeks_.empty() && weeks_[0].day - today <= 7) say_ = 0;
    for (size_t i = 0; i < weeks_.size() && say_ < 0; ++i) if (weeks_[i].great) say_ = int(i);
    if (say_ < 0 && !weeks_.empty()) say_ = 0;
    if (say_ < 0) p.sign(x0, y + 17 * s, booksOf(g) ? "Nothing is due yet. Start something: Production." : "Nothing is due in the next weeks.", 13, kFaint);
    else {
        const Date_& d = weeks_[size_t(say_)];
        const auto t = calendar::dateOf(d.day);
        const int in = d.day - today;
        const std::string when = say("%d %.3s", t.day, calendar::monthName(t.month)), away = in < 1 ? "today" : in == 1 ? "tomorrow" : in < 21 ? say("%d days", in) : say("%d weeks", (in + 3) / 7);
        p.type(x0, y + 17 * s, when, 13.5f, kInk), p.sign(x1 - 108 * s, y + 17 * s, away, 12.5f, kFaint, Right);
        std::string text = d.text;
        const float room = x1 - x0 - (118 + 108) * s;
        const Text::Style st{13.5f * s, 0, 0, 0.012f, Text::Sign};
        if (p.t.width(text, st) > room && text.ends_with(" Division is ready")) text = "A new division is ready";        // which one the diary says that morning
        if (p.t.width(text, st) > room) { while (text.size() > 4 && p.t.width(text + "\u2026", st) > room) chop(text); text += "\u2026"; }
        p.sign(x0 + 56 * s, y + 17 * s, text, 13.5f, d.great ? kBlue : kInk);
    }
    auto go = [this, &g](size_t i) {
        if (i >= weeks_.size()) return;
        const Date_ d = weeks_[i];
        g.report("goes to: " + d.text);
        if (!d.paper.empty()) open_ = d.paper, choice_ = -1, sound::play(sound::Cue::Paper);
        else if (d.at.x != 0) g.lookAt(d.at.x, d.at.y, 400e3);
        else if (d.works) worksOpen(g, d.sign == Sign::Troops ? Recruitment : Production);
    };
    if (say_ >= 0) hots_.push_back({{x, y, x + w - 120 * s, y + 20 * s}, [go, i = size_t(say_)] { go(i); }, {}, "weeks:first"});
    else if (booksOf(g)) hots_.push_back({{x, y, x + w - 120 * s, y + 20 * s}, [this, &g] { worksOpen(g); }, {}, "weeks:first"});
    int n = 0;
    for (auto& [i, a] : put) hots_.push_back({{a - 5 * s, y + 20 * s, a + 5 * s, r.y1}, [go, i = size_t(i)] { go(i); }, {}, say("week:%d", ++n)});
}
}  // namespace ui
