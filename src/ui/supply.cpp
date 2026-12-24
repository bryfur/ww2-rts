// Supply: how long each thing lasts that the country and its troops live on, a line each, red where it runs out first; and at the right the one he looks at: what comes in, who uses it, how the
// store will stand in the months to come, and what can be done about it. What is bought from whom stands on Trade (docs/economy.md).
#include "economy.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace nation;
namespace {
// share: how full its bar is; ends: the month in which the store will be all but empty, -1; way: 1 it grows, -1 it falls.
struct Stock { std::string id, name, amount, lasts; double share = -1; int ends = -1, way = 0; bool low = false; };
std::string monthWords(int month) { const Date t = dateOfMonth(month); return std::string(calendar::monthName(t.month)) + " " + std::to_string(t.year); }
std::string tonnes_(int64_t kg) { return tonnes(kg) + " t"; }
std::string spell(double months) { return months >= 24 ? "for years" : months >= 2.5 ? say("%d months", int(months + 0.5)) : months >= 0.5 ? say("%d weeks", std::max(2, int(months * 4.35))) : say("%d days", std::max(1, int(months * 30))); }
}  // namespace

void Ui::supplyPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    auto& w = works_;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.565f), wide = mid - 22 * s;
    const Month& last = monthShown(eco);
    std::vector<Stock> lines;
    auto store = [&](const char* id, const char* name, Mat m) {
        Stock q{id, name, tonnes_(eco.stock(m)), "", -1, -1, 0, false};
        const double months = lasts(eco, last, m) / 30.4;
        q.share = months / 12, q.lasts = spell(months);
        q.ends = runsOut(last, w.course, m);
        if (w.course.size() > 5) { const int64_t then = w.course[5].stock[m]; q.way = then * 100 > eco.stock(m) * 107 ? 1 : then * 100 < eco.stock(m) * 93 ? -1 : 0; }
        if (last.used[m] > 0 || eco.stock(m) > 0) lines.push_back(q);
    };
    store("petrol", "Petrol", Petrol), store("diesel", "Diesel oil", Diesel), store("avgas", "Aviation spirit", Avgas), store("fueloil", "Fuel oil", FuelOil);
    int cold = -1;                                              // the month from which the heap is empty: homes come last, and get what is left over
    for (auto& c : w.course) if (cold < 0 && c.used[Coal] > 0 && c.stock[Coal] * 50 < c.used[Coal]) cold = c.month;
    if (last.used[Coal] > 0) {                                  // no store to live on: what matters is whether the works get theirs
        int days = 0;
        for (auto& shop : last.limit) days += shop[ByCoal];
        const double met = 1 - double(days) / double(std::max(1, last.days * int(kShops)));
        Stock q{"coal", "Coal", tonnes_(last.used[Coal]) + " a month", met > 0.99 ? cold >= 0 ? std::string("until ") + calendar::monthName(dateOfMonth(cold).month) : "enough for all" : say("works stand still %d days", std::max(1, days / int(kShops))), met, runsOut(last, w.course, Coal), 0, met < 0.75};
        lines.push_back(q);
    }
    // Of the other goods that Trade has, whichever will not last the year: the two pages have one rule.
    for (auto [id, name, m] : {std::tuple{"ore", "Iron ore", Ore}, {"steel", "Steel", Steel}, {"copper", "Copper", Copper}, {"aluminium", "Aluminium", Aluminium}, {"rubber", "Rubber", Rubber}}) if (runsOut(last, w.course, m) >= 0) store(id, name, m);
    int64_t shells = 0, fired = 0, wanted = 0, load = 0;
    for (int i = 0; i < kShells; ++i) shells += eco.shells(Shell(i)), fired += last.fired[i], wanted += last.shellsAsked[i];
    for (auto& u : g.war->units) if (u.nation == g.nation && !u.gone_()) load += campaign::shellLoad(g.war->types[size_t(u.type)]);
    const int heavy = int(double(shells) * 3 / double(std::max<int64_t>(1, load)));           // days, if every division were in heavy fighting: what its columns carry lasts three (campaign.cpp)
    {
        Stock q{"shells", "Shells", tonnes_(shells), "", 0, -1, 0, false};
        const double months = fired > 0 ? double(shells) * last.days / 30.4 / double(fired) : 99;
        if (!eco.peace() && fired > 0) q.share = months / 12, q.lasts = spell(months); else q.share = heavy / 45.0, q.lasts = say("%d days of battle", heavy);
        auto all = [](const Month& m) { int64_t n = 0; for (int64_t x : m.shellStock) n += x; return n; };
        auto used = [](const Month& m) { int64_t n = 0; for (int64_t x : m.fired) n += x; return n; };
        for (auto& c : w.course) if (!eco.peace() && q.ends < 0 && used(c) > 0 && all(c) * 4 < used(c)) q.ends = c.month;
        if (w.course.size() > 5) q.way = all(w.course[5]) * 100 > shells * 107 ? 1 : all(w.course[5]) * 100 < shells * 93 ? -1 : 0;
        if (wanted > 0 && fired * 100 < wanted * 80) q.low = true;
        lines.push_back(q);
    }
    {
        Stock q{"bread", "Bread", tonnes_(eco.stock(Grain)), "", 0, -1, 0, false};
        const int ration = last.ration;
        int year = 0;
        const int then = d.get("grain_spread", 0) ? breadAhead(g, *k, year) : ration;
        const double months = lasts(eco, last, Grain) / 30.4;
        q.low = ration > 0 && ration < 930, q.share = q.low ? ration / 1000.0 : months / 12, q.lasts = q.low ? say("%d %% ration", ration / 10) : spell(months), q.way = then < ration - 20 ? -1 : 0;
        for (size_t i = 0; i + 1 < w.course.size(); ++i) if (const Month& c = w.course[i]; q.ends < 0 && c.ration > 0 && c.ration < 850 && c.ration < ration - 30) q.ends = c.month;          // not the last: a year hence there is time
        lines.push_back(q);
    }
    {
        const double carried = last.railWant > 0 ? double(last.railDone) / last.railWant : 1;
        Stock q{"railway", "Railway", "", "", carried, -1, 0, carried < 0.93};
        q.lasts = carried > 0.995 ? "carries all" : say("carries %d %%", int(carried * 100));
        if (w.course.size() > 5 && w.course[5].railWant > 0) { const double then = double(w.course[5].railDone) / w.course[5].railWant; q.way = then > carried + 0.02 ? 1 : then < carried - 0.02 ? -1 : 0; }
        lines.push_back(q);
    }
    int64_t need[kKinds] = {};
    eco.establishment(need);
    int64_t lorries = 0, spare = 0;
    for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].kind == Truck || d.designs[i].kind == Tractor) lorries += eco.fielded(int(i)), spare += eco.depot(int(i));
    if (const int64_t n = need[Truck] + need[Tractor]; n > 0) {
        const double part = double(std::min(n, lorries)) / double(n);
        lines.push_back({"lorries", "Lorries", about(spare / 1000) + " in store", say("%d %% of need", int(part * 100 + 0.001)), part, -1, 0, part < 0.85});
    }
    // The one that gives out first: by the month in which it will, else what is short today. A short store that does not shrink is no alarm.
    int worst = -1;
    for (int i = 0; i < int(lines.size()); ++i) if (lines[size_t(i)].ends >= 0 && (worst < 0 || lines[size_t(i)].ends < lines[size_t(worst)].ends)) worst = i;
    if (worst < 0) for (int i = 0; i < int(lines.size()); ++i) if (lines[size_t(i)].low && (worst < 0 || lines[size_t(i)].share < lines[size_t(worst)].share)) worst = i;
    if (std::none_of(lines.begin(), lines.end(), [&](auto& q) { return q.id == w.good; })) w.good = worst >= 0 ? lines[size_t(worst)].id : std::min_element(lines.begin(), lines.end(), [](auto& a, auto& b) { return a.share < b.share; })->id;

    p.sign(r.x0, r.y0 + 11 * s, worst >= 0 && lines[size_t(worst)].ends < 0 ? "Falls short" : "Runs out first", 12, kFaint);
    p.sign(r.x0, r.y0 + 33 * s, worst < 0 ? "Nothing within a year" : lines[size_t(worst)].name, 19, worst < 0 ? kInk : kRed);
    if (worst >= 0) {
        const Stock& q = lines[size_t(worst)];
        const float x = r.x0 + p.t.width(q.name, {19 * s, 0, 0, 0.012f, Text::Sign}) + 16 * s;
        p.sign(x, r.y0 + 32 * s, q.id == "bread" && q.low ? say("people get %d %% of what they need", last.ration / 10) + (q.ends >= 0 ? ", less from " + monthWords(q.ends) : "") : q.ends >= 0 ? (q.id == "bread" ? "less than people need from " : q.id == "coal" ? "too little for the works from " : "all but gone in ") + monthWords(q.ends) : q.id == "shells" && q.low ? say("the guns get %d %% of what they ask for", int(fired * 100 / std::max<int64_t>(1, wanted))) : q.lasts, 14.5f);
    }
    float y = r.y0 + 46 * s;
    p.t.box(r.x0, y, r.x1, y + l, alpha(kRule, 0.9f)), y += 8 * s;
    const float row = std::min(58 * s, (r.y1 - y) / float(lines.size())), bar0 = r.x0 + 136 * s, bar1 = wide - 150 * s;
    for (int i = 0; i < int(lines.size()); ++i, y += row) {
        const Stock& q = lines[size_t(i)];
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + row - 2 * s};
        const bool on = w.good == q.id, bad = i == worst;
        if (on) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        hots_.push_back({at, [this, id = q.id] { works_.good = id, sound::play(sound::Cue::Paper); }, {}, "lasts:" + q.id});
        const float my = y + row / 2 - 1 * s;
        p.sign(r.x0, my + 5.5f * s, q.name, 17, bad ? kRed : on ? kBlue : kInk);
        p.t.box(bar0, my - 9 * s, bar1, my + 9 * s, alpha(kInk, 0.12f));
        p.t.box(bar0, my - 9 * s, bar0 + (bar1 - bar0) * float(std::clamp(q.share, 0.004, 1.0)), my + 9 * s, bad ? kRed : alpha(kInk, 0.6f));
        if (!q.amount.empty()) {
            const float full = (bar1 - bar0) * float(std::clamp(q.share, 0.0, 1.0)), room = p.t.width(q.amount, {12.5f * s, 0, 0, 0.012f, Text::Sign}) + 14 * s;
            if (full > room) p.sign(bar0 + 8 * s, my + 4.5f * s, q.amount, 12.5f, kCream); else p.sign(bar0 + full + 8 * s, my + 4.5f * s, q.amount, 12.5f, kInk);
        }
        p.sign(wide - 20 * s, my + 5.5f * s, q.lasts, 15.5f, bad ? kRed : kInk, Right);
        if (q.way) {                                            // which way it goes
            const float ax = wide - 6 * s, a = q.way > 0 ? -1.0f : 1.0f;
            p.t.line(ax, my - a * 6 * s, ax, my + a * 5 * s, 1.8f * s, q.way > 0 ? kInk : bad ? kRed : kInk), p.t.line(ax - 4 * s, my + a * 1 * s, ax, my + a * 6 * s, 1.8f * s, bad ? kRed : kInk), p.t.line(ax + 4 * s, my + a * 1 * s, ax, my + a * 6 * s, 1.8f * s, bad ? kRed : kInk);
        }
    }
    p.t.box(mid - 9 * s, r.y0 + 56 * s, mid - 9 * s + l, r.y1, alpha(kInk, 0.2f));

    // ---- The one he looks at ----
    const Stock& q = *std::find_if(lines.begin(), lines.end(), [&](auto& v) { return v.id == w.good; });
    const float x = mid + 6 * s, e = r.x1;
    y = r.y0 + 72 * s;
    p.sign(x, y, q.name, 21);
    y += 12 * s;
    auto figures = [&](std::vector<std::pair<std::string, std::string>> all) {
        const float one = (e - x) / float(all.size());
        for (size_t i = 0; i < all.size(); ++i) p.sign(x + one * float(i), y + 18 * s, fits(p, all[i].first, 17, one - 8 * s), 17), p.sign(x + one * float(i), y + 34 * s, all[i].second, 12, kFaint);
        y += 48 * s;
    };
    // How the store will stand, month by month, if everything goes on as it is.
    auto course = [&](auto what, const char* title) {
        int64_t most = 1;
        for (auto& c : w.course) most = std::max<int64_t>(most, what(c));
        p.sign(x, y + 10 * s, title, 12, kFaint), y += 16 * s;
        const float high = 78 * s, one = (e - x) / float(std::max<size_t>(1, w.course.size())), foot = y + high;
        for (size_t i = 0; i < w.course.size(); ++i) {
            const auto& c = w.course[i];
            const float h = std::max(1.5f * s, high * float(double(what(c)) / double(most))), a = x + one * float(i);
            const bool gone = q.ends >= 0 && c.month >= q.ends && what(c) * 3 < most;
            p.t.box(a, foot - h, a + one - 3 * s, foot, gone ? kRed : alpha(kInk, 0.45f));
            p.sign(a + (one - 3 * s) / 2, foot + 13 * s, std::string(calendar::monthName(dateOfMonth(c.month).month)).substr(0, 3), 10.5f, kFaint, Centre);
        }
        p.t.box(x, foot, e, foot + l, alpha(kInk, 0.5f)), y = foot + 24 * s;
    };
    auto rule = [&] { p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 6 * s; };
    auto lever = [&](Lever v) { if (y < r.y1 - 50 * s) y += leverRow(p, g, x, y, e, v) + 6 * s; };
    auto order = [&](Work::Kind kind, int what, int64_t amount, const std::string& id) { Work v; v.kind = kind, v.what = what, v.amount = amount; y += orderRow(p, g, x, y, e, id, v, "Order") + 6 * s; };
    auto go = [&](const char* word, const std::string& good, EcoPage page, int group) { button(p, {x, r.y1 - 26 * s, x + 168 * s, r.y1 - 2 * s}, word, 0, false, [this, good, page, group] { turnTo(page), works_.good = good; if (group >= 0) works_.group = group; }, kBlue, "lasts:go"); };
    auto design = [&](Kind kind) { int best = -1; for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].kind == kind && !d.designs[i].abroad && eco.from(i) <= eco.today() && (best < 0 || eco.policy.mix[i] > eco.policy.mix[best])) best = int(i); return best; };
    const Mat m = q.id == "petrol" ? Petrol : q.id == "diesel" ? Diesel : q.id == "avgas" ? Avgas : q.id == "fueloil" ? FuelOil : q.id == "bread" ? Grain : q.id == "coal" ? Coal : q.id == "ore" ? Ore : q.id == "steel" ? Steel : q.id == "copper" ? Copper : q.id == "aluminium" ? Aluminium : q.id == "rubber" ? Rubber : kMats;
    if (m != kMats) {
        std::vector<std::pair<std::string, std::string>> f{{tonnes_(m == Grain ? harvest(eco, w.course) / 12 : last.made[m]), m == Grain ? "harvested, a month of the year" : m == Coal ? "mined, a month" : "made, a month"}, {tonnes_(std::max<int64_t>(0, last.imported[m] - last.seized[m])), "bought, a month"}, {tonnes_(last.used[m]), "used, a month"}};
        if (last.seized[m] > 0) f.insert(f.begin() + 2, {tonnes_(last.seized[m]), "taken from others"});
        figures(f);
        course([&](const Month& c) { return c.stock[m]; }, "In store, if nothing changes");
    }
    if (q.id == "petrol" || q.id == "diesel" || q.id == "avgas" || q.id == "fueloil") {
        const int f = m - Avgas;
        int64_t all = 0;
        for (int64_t n : last.fuel[f]) all += n;
        if (all > 0) {                                          // who burns it
            static const char* const who[kClaims] = {"Army", "Air force", "Navy", "Home"};
            const uint32_t c[kClaims] = {alpha(kInk, 0.8f), alpha(kInk, 0.55f), alpha(kInk, 0.35f), rgb(0xcbb98f)};
            float a = x;
            for (int i = 0; i < kClaims; ++i) if (const float part = (e - x) * float(double(last.fuel[f][i]) / double(all)); part > 0.5f) {
                p.t.box(a, y, a + part - l, y + 12 * s, c[i]);
                if (part > 40 * s) p.sign(a + 1 * s, y + 26 * s, fits(p, std::string(who[i]) + say(" %d %%", int(last.fuel[f][i] * 100 / all)), 12, part - 2 * s), 12, kInk);
                a += part;
            }
            y += 38 * s;
        }
    }
    if (q.id == "petrol" || q.id == "diesel") {
        rule();
        Lever home = leverOf("petrol", "For farms and lorries at home", {"fuel.petrol.civil", "fuel.diesel.civil"}, 17);
        home.idle = "Everybody gets what they ask for today";
        lever(home);
        if (eco.capacity(Refinery) > eco.capacity(Synthetic) * 50) { Lever wells = leverOf("wells", "New wells and refineries", {"invest.refinery"}, 17); wells.note = "ready after nine months"; lever(wells); }
        else if (eco.capacity(Synthetic) > 1000000) { Lever works = leverOf("synthetic", "New synthetic oil plants", {"invest.synthetic"}, -1); works.note = "ready after a year and a half"; lever(works); }
        go("Buy more abroad", q.id, Trade, -1);
    } else if (q.id == "avgas") {
        rule();
        if (last.made[Avgas] > 0 && eco.policy.avgas > 0) { Lever spirit = leverOf("avgas", "Synthetic oil for the air force", {"avgas"}, -1); spirit.note = "the rest becomes petrol and diesel oil"; lever(spirit); }
        if (eco.capacity(Synthetic) > 1000000 && eco.capacity(Refinery) <= eco.capacity(Synthetic) * 50) { Lever works = leverOf("synthetic", "New synthetic oil plants", {"invest.synthetic"}, -1); works.note = "ready after a year and a half"; lever(works); }
        go("Buy more abroad", q.id, Trade, -1);
    } else if (q.id == "coal") {
        rule();
        if (cold >= 0) p.sign(x, y + 14 * s, "Homes go short from " + monthWords(cold) + ".", 14), y += 24 * s;
        lever(leverOf("coal:rail", "Wagons for coal", {"rail.coal"}, -1));
        Lever pits = leverOf("mines", "New coal mines", {"invest.mines"}, -1);
        pits.note = "ready after a year", lever(pits);
        go("Buy more abroad", "coal", Trade, -1);
    } else if (q.id == "fueloil" || q.id == "bread") {
        if (q.id == "bread") rule(), p.sign(x, y + 14 * s, last.ration >= 990 ? "Everybody gets what they need." : say("People get %d %% of what they need.", last.ration / 10), 14, last.ration < 930 ? kRed : kInk);
        go("Buy more abroad", q.id == "bread" ? "grain" : q.id, Trade, -1);
    } else if (m != kMats) {
        go("Buy more abroad", q.id, Trade, -1);
    } else if (q.id == "shells") {
        int64_t made = 0;
        for (int i = 0; i < kShells; ++i) made += last.shells[i];
        figures({{tonnes_(made), "made, a month"}, {tonnes_(fired), eco.peace() ? "used, a month" : "fired, a month"}, {say("%d days", heavy), "of battle on every front"}});
        course([&](const Month& c) { int64_t n = 0; for (int64_t v : c.shellStock) n += v; return n; }, "In store, if nothing changes");
        rule();
        order(Work::Store, 0, std::max<int64_t>(20, nice(double(made) * 1.5 / 1e6)) * 1000000, "shells");
        go("Make more shells", "", Production, kShellSort);
    } else if (q.id == "railway") {
        figures({{thousands(last.railDone) + ",000", "wagon loads a month"}, {thousands(std::max(0, last.railWant - last.railDone)) + ",000", "left standing"}});
        course([&](const Month& c) { return int64_t(c.railWant ? int64_t(c.railDone) * 1000 / c.railWant : 1000); }, "Of what waits, it carries");
        rule();
        if (const int v = design(Wagon); v >= 0) order(Work::Pieces, v, std::max<int64_t>(1000, nice(double(last.built[v] / 1000) * 5)) * 1000, "wagons");
        lever(leverOf("steel:rail", "Steel and factory space for the railway", {"steel.rail", "floor.rail"}, 8));
    } else if (q.id == "lorries") {
        int64_t made = 0;
        for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].kind == Truck || d.designs[i].kind == Tractor) made += last.built[i];
        figures({{about(lorries / 1000), "with the troops"}, {about((need[Truck] + need[Tractor]) / 1000), "needed"}, {about(made / 1000), "made, a month"}});
        rule();
        if (const int v = design(Truck); v >= 0) order(Work::Pieces, v, std::max<int64_t>(2000, nice(double(last.built[v] / 1000) * 5)) * 1000, "lorries");
        for (size_t i = 0; i < d.routes.size(); ++i) if (d.routes[i].id == "trucks_out" && d.routes[i].dial && eco.running(int(i))) lever(leverOf("trade:trucks_out", d.routes[i].name, {"route.trucks_out"}, -1));          // those that go to works, farms and towns
        go("Make more lorries", "", Production, 7);
    }
    // What it is about, as a photograph; the button at the foot keeps its place.
    std::string shows = q.id == "diesel" ? "petrol" : q.id == "fueloil" ? "sea" : q.id == "coal" ? "railway" : m != kMats && m != Grain && m != Petrol && m != Avgas ? "sea" : q.id;
    int sort = -1;
    if (q.id == "lorries") if (const int v = design(Truck); v >= 0) shows = d.designs[size_t(v)].id, sort = Truck;
    portrait(p, g, {x + 180 * s, y + 8 * s, e, r.y1}, shows, sort);
}
}  // namespace ui
