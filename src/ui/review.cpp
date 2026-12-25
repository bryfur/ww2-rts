// The end of a campaign and of a war, one sheet for every country: what he set out to do, what came of it, the days on which it turned, what it cost all sides with the dead first, and
// what his armies went through. Told out of the war's own books: Campaign::events, tolls, nations; the aims are aims.cpp's. It can be kept as a picture.
#include "ui.hpp"
#include "sound/cue.hpp"
#include <cmath>
#include <tuple>

namespace ui {
using namespace campaign;
namespace {
std::string dayMonth(int day) { std::string d = dateOf(day); return d.substr(0, d.rfind(' ')); }
std::string andList(const std::vector<std::string>& a) { std::string o; for (size_t i = 0; i < a.size(); ++i) o += (i ? i + 1 == a.size() ? " and " : ", " : "") + a[i]; return o; }
std::string counted(int n, const char* one, const char* more) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return (n >= 0 && n < 13 ? std::string(w[n]) : thousands(n)) + " " + (n == 1 ? one : more); }
std::string estimate(int64_t n) { return thousands(n < 5000 ? (n + 50) / 100 * 100 : n < 100000 ? (n + 500) / 1000 * 1000 : (n + 5000) / 10000 * 10000); }
}  // namespace

// Everything on the sheet, reckoned once when it is opened. foe: the campaign against one country; 0: his whole war.
void Ui::reviewOpen(app::Game& g, int foe) {
    const Campaign& c = *g.war;
    const uint8_t me = g.nation;
    const Nation& us = c.nations[me];
    Review r;
    r.foe = foe, r.whole = !foe;
    const bool over = !account_.open && account_.closed.end != Account::None;
    // When it began and ended.
    const Nations foes = foe ? Nations{foe} : (over ? account_.closed.foes : account_.foes) & ~c.kept();       // without the lands that others fight from
    r.from = over ? account_.closed.from : account_.from, r.until = c.hour;
    if (!foe && over) r.until = account_.closed.until;
    if (foe) for (auto& e : c.events) if (e.what == Event::War && ((e.nation == me && e.other == foe) || (e.nation == foe && e.other == me))) { r.from = std::max(r.from, e.hour); break; }
    if (r.from < 0) r.from = c.start;
    r.end = foe ? Account::Won : over ? account_.closed.end : Account::None;
    const std::string name = the(us.name);
    r.title = foe ? "The campaign against " + the(c.nations[size_t(foe)].name) : "The war of " + name;
    const int days = std::max(1, (r.until - r.from) / 24 + 1);
    r.dates = dayMonth(r.from / 24) + (calendar::dateOf(r.from / 24).year != calendar::dateOf(r.until / 24).year ? " " + std::to_string(calendar::dateOf(r.from / 24).year) : "") + " to " + dateOf(r.until / 24) + ", " + counted(days, "day", "days");

    // What came of it.
    int land = 0, held = 0, given = 0, won = 0;
    for (int k : c.ground->landCells) {
        const uint8_t home = c.ground->home[size_t(k)], by = c.owner[size_t(k)];
        if (home == me) { ++land; if (!c.law.empty() && c.law[size_t(k)] != me) ++given; else if (by != me && !c.friends(me, by)) ++held; }
        else if (by == me && home && home < 64 && foes.has(home)) ++won;
    }
    const int lostPart = land ? int(100.0 * (held + given) / land + 0.5) : 0;
    std::vector<std::string> theirs, friends;
    std::vector<int> size;                                      // by the day they came into the war with us or with an enemy of ours; of one day the greatest first
    std::map<int, int> came;
    for (auto& e : c.events) if (e.what == Event::War && e.other && e.hour >= r.from - 24) for (auto [a, b] : {std::pair{int(e.nation), int(e.other)}, {int(e.other), int(e.nation)}}) if (b == me || (b < 64 && foes.has(b))) came.emplace(a, e.hour / 24);
    for (size_t i = 1; i < c.nations.size() && i < 64; ++i) size.push_back(int(i));
    auto day = [&](int n) { const auto k = came.find(n); return k == came.end() ? 1 << 20 : k->second; };
    std::stable_sort(size.begin(), size.end(), [&](int a, int b) { return day(a) != day(b) ? day(a) < day(b) : c.nations[size_t(a)].start > c.nations[size_t(b)].start; });
    // An armistice ends friendships in the same hour: "We fought Germany and Italy alone", said France's sheet of July 1940. So also who went to war with one of them while we did, by the events.
    std::set<int> beside;
    if (!foe && over) for (auto& e : c.events) if (e.what == Event::War && e.other && e.hour <= r.until) for (auto [a, b] : {std::pair{int(e.nation), int(e.other)}, {int(e.other), int(e.nation)}}) if (a != me && a < 64 && b < 64 && foes.has(b) && !foes.has(a) && c.nations[size_t(a)].start >= 5000)
        for (auto& o : c.events) if (o.what == Event::War && ((o.nation == me && o.other == b) || (o.nation == b && o.other == me)) && e.hour >= o.hour - 10 * 24) { beside.insert(a); break; }
    for (int i : size) {
        if (i != me && foes.has(i)) theirs.push_back(the(c.nations[size_t(i)].name));
        else if (i != me && ((c.friends(me, uint8_t(i)) && c.nations[size_t(i)].warSince >= 0) || beside.count(i))) friends.push_back(the(c.nations[size_t(i)].name));
    }
    switch (r.end) {
    case Account::Fell: r.what = "We have laid down our arms."; break;
    case Account::Armistice: r.what = "We have signed an armistice."; break;
    case Account::Peace: r.what = "We have made peace."; break;
    case Account::Won: r.what = foe ? capital(the(c.nations[size_t(foe)].name)) + (c.nations[size_t(foe)].foes ? " has laid down its arms." : " has signed an armistice.") : std::string("We have no enemies left."); break;
    default: r.what = "The war goes on."; break;
    }
    // A lost war is reckoned by how long the country stood, and by what was brought out of it: the government, the men, the ships and the gold.
    if (!foe && r.end == Account::Fell) {
        int fell = r.until;
        for (auto& e : c.events) if (e.what == Event::Fallen && e.nation == me && e.hour >= r.from) { fell = e.hour; break; }
        const std::string stood = counted((fell - r.from) / 24 + 1, "day", "days");
        const peace::Exile* out = c.exileOf(me);
        const uint8_t host = out && out->host >= 0 ? c.cabinets.nation[size_t(out->host)] : uint8_t(0);
        const auto* books = c.books(me);
        const int64_t gold = books ? books->economy.gold() / 2790 : 0;          // thousands of Reichsmark; a kilogram of gold was 2,790 of them
        if (out && host) {
            int64_t men = out->men;
            int stand = 0;
            for (auto& u : c.units) if (u.nation == me && !u.gone_() && u.men > 0) men += u.men, ++stand;
            r.what = "The country is lost after " + stood + ". Its government fights on from " + english(c.city(host)) + ".";
            std::vector<std::string> with;
            if (men >= 1000) with.push_back(estimate(men) + " men");
            if (out->ships >= 20) with.push_back("merchant ships of " + thousands(out->ships) + ",000 tons");
            if (gold >= 1) with.push_back("gold and foreign money worth " + thousands(gold) + (gold == 1 ? " tonne of gold" : " tonnes of gold"));
            r.story.push_back(with.empty() ? "Hardly anybody and nothing of value came after it." : "Brought out: " + andList(with) + ".");
            if (stand) r.story.push_back(capital(counted(stand, "unit stands", "units stand")) + " under our flag again.");
        } else r.what = "The country is lost after " + stood + ". No government of ours fights on from abroad.";
    }
    if (!theirs.empty() && !foe) r.story.push_back("We fought " + andList(theirs) + (friends.empty() ? " alone." : ", with " + andList(friends) + " at our side."));
    if (lostPart) r.story.push_back(say("Foreign troops or treaties hold %d %% of our land.", lostPart));
    else if (land) r.story.push_back("All our own land is in our hands.");
    if (won > 20) r.story.push_back("Our armies stand on enemy soil.");
    if (foe) { r.story.clear(); std::vector<std::string> still; for (size_t i = 1; i < c.nations.size() && i < 64; ++i) if (c.enemies(me, uint8_t(i)) && !c.nations[i].fallen && !c.keeper(uint8_t(i))) still.push_back(the(c.nations[i].name)); r.story.push_back(still.empty() ? "Nobody else is at war with us." : "The war goes on: " + andList(still) + (still.size() > 1 ? " are" : " is") + " still at war with us."); }

    // The treaty it ended with, in its own words: the first three lines that are about more than prisoners.
    if (!foe && (r.end == Account::Peace || r.end == Account::Armistice)) if (const peace::Treaty* t = c.affairs.last(); t && c.cabinets && ((t->first | t->second).has(std::max(0, int(c.cabinets.power[me]))))) {
        std::string all;
        for (size_t i = 0, n = 0; i < t->lines.size() && n < 3; ++i) if (t->draft[i].kind != peace::Article::Captives) all += (n++ ? ". " : "") + t->lines[i];
        if (!all.empty()) r.story.push_back("The treaty: " + all + ".");
    }

    // The price: what had been lost before this war is taken off, day by day out of the tolls.
    auto before = [&](int n) { Review::Price p; p.nation = n; for (auto& t : c.tolls) if (t.nation == n && t.day * 24 + 23 < r.from) p.dead = t.dead, p.taken = t.prisoners + t.interned, p.tanks = t.tanks, p.planes = t.planes; return p; };
    auto price = [&](int n, bool ours) {
        const Review::Price b = before(n);
        const Nation& k = c.nations[size_t(n)];
        Review::Price p{n, k.dead - b.dead, int64_t(k.prisoners) + k.interned - b.taken, k.tanksLost - b.tanks, k.planesLost - b.planes, ours};
        if (n == me || p.dead + p.taken > 100) r.prices.push_back(p);
    };
    price(me, true);
    for (size_t i = 1; i < c.nations.size() && i < 64; ++i) if (int(i) != me && c.nations[i].warSince >= 0 && c.friends(me, uint8_t(i)) && (!foe || (c.nations[i].foes | c.nations[size_t(foe)].foes) & (foes | Nations{i}))) price(int(i), true);
    for (size_t i = 1; i < c.nations.size() && i < 64; ++i) if (int(i) != me && foes.has(i)) price(int(i), false);
    std::stable_sort(r.prices.begin(), r.prices.end(), [&](auto& a, auto& b) { return (a.nation == me) != (b.nation == me) ? a.nation == me : a.ours != b.ours ? a.ours : a.dead > b.dead; });
    if (r.prices.size() > 6) r.prices.resize(6);
    // Killed and wounded a day: his, and theirs.
    const int first = r.from / 24, last = r.until / 24;
    r.daily.assign(size_t(std::max(1, last - first + 1)), {});
    std::map<int, int64_t> had;
    for (auto& t : c.tolls) {
        const bool mine = t.nation == me, his = t.nation < 64 && foes.has(t.nation);
        if (!mine && !his) continue;
        const int64_t was = had.count(t.nation) ? had[t.nation] : 0;
        had[t.nation] = t.dead;
        if (t.day >= first && t.day <= last) (mine ? r.daily[size_t(t.day - first)].first : r.daily[size_t(t.day - first)].second) += std::max<int64_t>(0, t.dead - was);
    }

    // The days on which it turned.
    struct Turn { int hour, weight; std::string text; int mark; };
    std::vector<Turn> turns;
    std::map<std::tuple<int, int, int>, std::pair<std::vector<int>, int>> wars;       // [day, what it was, against whom]: who, and the hour
    std::map<std::pair<int, int>, int> gone;                    // [country, three days]: divisions lost
    for (auto& e : c.events) {
        if (e.hour < r.from - 24 || e.hour > r.until + 1 || !c.hears(me, e)) continue;
        const bool his = e.nation < 64 && foes.has(e.nation), about = !foe || int(e.nation) == foe || int(e.other) == foe || e.nation == me;
        if (e.what == Event::War && e.other && about) {         // several who do the same on one day are one line
            const bool attack = e.nation < 64 && e.text.find("eclares war") == e.text.npos, joins = e.other < 64 && foes.has(e.other);
            const int kind = e.other == me ? attack ? 0 : 1 : e.nation == me ? attack ? 5 : 2 : joins ? attack ? 6 : 3 : his ? 4 : -1;
            if (kind < 0) continue;
            auto& w = wars[{e.hour / 24, kind, kind <= 2 || kind == 5 ? 0 : kind == 4 ? int(e.nation) : int(e.other)}];          // 4: one who falls upon several in one night
            if (w.first.empty()) w.second = e.hour;
            const int one = kind == 2 || kind == 5 || kind == 4 ? e.other : e.nation;
            if (std::find(w.first.begin(), w.first.end(), one) == w.first.end()) w.first.push_back(one);
        } else if (e.what == Event::Fallen && e.nation != me && about && (his || c.nations[e.nation].start >= 5000)) turns.push_back({e.hour, 90, capital(the(c.nations[e.nation].name)) + " lays down its arms", his ? 1 : 2});
        else if (e.what == Event::TownFalls && e.cell >= 0 && c.ground->city[size_t(e.cell)] >= 0) {
            const City& t = c.ground->cities[size_t(c.ground->city[size_t(e.cell)])];
            const bool ours = c.friends(me, e.nation), involved = e.nation == me || t.country == me || (t.country < 64 && foes.has(t.country)) || (t.capital && c.friends(me, t.country));
            if (foe && t.country != foe && t.country != me) continue;
            if (involved && (t.capital || t.people >= 150)) turns.push_back({e.hour, t.capital ? 88 : 24 + std::min(20, t.people / 60), english(t.name) + (t.country == e.nation ? " is free again" : ours ? " is taken" : " is lost"), ours ? 1 : 2});
        } else if ((e.what == Event::Lost || e.what == Event::Interned) && e.weight > 0 && (e.nation == me || his)) ++gone[{e.nation, e.hour / 72}];
    }
    for (auto& [k, w] : wars) {
        std::vector<std::string> names;
        int away = 0;
        for (int i : size) if (std::find(w.first.begin(), w.first.end(), i) != w.first.end()) names.push_back(the(c.nations[size_t(i)].name));
        for (int i : w.first) if (i >= 64 && size_t(i) < c.nations.size() && !c.nations[size_t(i)].name.empty()) names.push_back(the(c.nations[size_t(i)].name)), ++away;       // and those beyond the chart
        if (names.empty()) continue;
        const int near = names.size() > size_t(away) ? 62 : 38;         // an army of our own lost weighs more than a declaration from over the ocean
        const auto [day_, kind, other] = k;
        const std::string a = andList(names), be = names.size() > 1 ? " are at war with " : " is at war with ", b = other ? the(c.nations[size_t(other)].name) : "";
        if (kind == 0) turns.push_back({w.second, 96, capital(a) + (names.size() > 1 ? " attack us" : " attacks us"), 2});
        else if (kind == 1) turns.push_back({w.second, 95, capital(a) + be + "us", 2});
        else if (kind == 2) turns.push_back({w.second, 94, "We are at war with " + a, 0});
        else if (kind == 5) turns.push_back({w.second, 94, "We attack " + a, 0});
        else if (kind == 6) turns.push_back({w.second, 62, capital(a) + (names.size() > 1 ? " attack " : " attacks ") + b, 1});
        else if (kind == 3) turns.push_back({w.second, near, capital(a) + be + b, 1});
        else turns.push_back({w.second, 50 + 14 * (names.size() > 1), capital(b) + " attacks " + a, 2});
    }
    for (auto& [k, n] : gone) if (n >= (k.first == me ? 3 : 4)) turns.push_back({k.second * 72 + 36, 40 + std::min(30, n * 2), k.first == me ? "We lose " + counted(n, "division", "divisions") + " in three days" : capital(counted(n, "", "")).substr(0, counted(n, "", "").size()) + people(c.nations[size_t(k.first)].name) + " divisions are destroyed or lay down their arms", k.first == me ? 2 : 1});
    // Of days that say the same twice, once; of the rest the weightiest.
    std::stable_sort(turns.begin(), turns.end(), [](auto& a, auto& b) { return a.weight > b.weight; });
    std::vector<Turn> best;
    for (auto& t : turns) if (best.size() < 9 && std::none_of(best.begin(), best.end(), [&](auto& b) { return b.text == t.text; })) best.push_back(t);
    std::stable_sort(best.begin(), best.end(), [](auto& a, auto& b) { return a.hour < b.hour; });
    for (auto& t : best) r.turns.push_back({t.hour, t.text, t.mark});

    // His armies and what they went through.
    std::vector<int> armies;
    for (size_t i = 0; i < c.hqs.size(); ++i) if (c.hqs[i].nation == me && c.hqs[i].level == 2) armies.push_back(int(i));
    auto armyOf = [&](int h) { for (int n = 0; h >= 0 && n < 8; ++n) { if (c.hqs[size_t(h)].level == 2) return h; h = c.hqs[size_t(h)].parent; } return -1; };
    std::map<int, Review::Army> all;
    std::set<int> there;                                        // who stood in that country
    for (auto& u : c.units) if (u.nation == me && !c.types.empty() && c.types[size_t(u.type)].men >= 3000) {
        const int a = armyOf(u.hq);
        if (a < 0) continue;
        if (foe && (u.gone_() ? u.endCell : u.cell) >= 0 && c.ground->home[size_t(u.gone_() ? u.endCell : u.cell)] == foe) there.insert(a);
        auto& k = all[a];
        ++k.divisions, k.lost += u.gone_() && u.state != State::Disbanded, k.men += std::max(0, u.start - std::max(0, u.men)), k.fought += int(u.start - u.men > u.start / 10);
    }
    if (foe) std::erase_if(all, [&](auto& k) { return !there.count(k.first); });
    for (auto& [h, k] : all) k.hq = h, k.name = c.hqs[size_t(h)].name, k.commander = c.hqs[size_t(h)].commander, r.armies.push_back(k);
    std::stable_sort(r.armies.begin(), r.armies.end(), [](auto& a, auto& b) { return a.men > b.men; });
    if (r.armies.size() > 5) r.armies.resize(5);

    r.aims = aimsAccount(g);
    if (r.aims.size() > 4) r.aims.resize(4);
    // What he believed of the enemy, and what was: the one he fought longest, of several the greatest, on the first, a middle and the last of the days on which it was written down.
    std::map<int, int> weight;
    for (auto& t : c.truths) if (t.hour >= r.from - 24 && t.hour <= r.until && (!foe || t.of == foe) && t.of < 64 && foes.has(t.of)) weight[t.of] += 100000 + t.were;
    if (!weight.empty()) {
        const int most = std::max_element(weight.begin(), weight.end(), [](auto& a, auto& b) { return a.second < b.second; })->first;
        std::vector<Review::Thought> l;
        for (auto& t : c.truths) if (t.of == most && t.hour >= r.from - 24 && t.hour <= r.until) l.push_back({t.hour, t.of, t.thought, t.were, t.placed, t.right});
        for (size_t i = 0; i < l.size(); ++i) if (i == 0 || i + 1 == l.size() || i == l.size() / 2) r.thoughts.push_back(l[i]);
    }
    const Ruse* worst = nullptr;
    for (auto& q : c.ruses) if (q.told && (q.on == me || c.friends(q.on, me)) && q.way != Ruse::Hearsay && q.since >= r.from - 24 * 60 && q.since <= r.until && (!foe || q.by == foe) && (!worst || q.most > worst->most)) worst = &q;
    if (worst) { const std::string at_ = c.place(worst->cell); r.deceived = "Deceived: " + counted(worst->most, "division", "divisions") + (at_.find(' ') == at_.npos ? " near " : " ") + at_ + " in " + calendar::monthName(calendar::dateOf(worst->since / 24).month) + " that were never there"; }
    Story s;                                                    // the photograph: what it came to
    pictureFor(g, s, r.end == Account::Won ? "arms prisoners road" : r.end == Account::Fell || r.end == Account::Armistice ? "prisoners empty arms" : "arms road", r.end == Account::Won && foe ? uint8_t(foe) : me);
    r.picture = s.picture;
    review_ = std::move(r);
    end_ = true, over_all_ = !foe, g.paused = true, wireAside(g), sound::play(sound::Cue::Paper);
    if (!foe) sound::event(review_.end == Account::Won || review_.end == Account::Peace ? sound::Event::Won : sound::Event::Lost);
    g.report(foe ? "the campaign in review" : "the account");
}

void Ui::endSheet(Paint& window, app::Game& g) {
    Paint p = window;                                           // as large as the window lets it be, like the front page
    const Campaign& c = *g.war;
    const Review& r = review_;
    if (r.title.empty()) { end_ = false; return; }
    p.s *= std::clamp(std::min((p.v.h / p.s - 30) / 646, (p.v.w / p.s - 40) / 980), 1.0f, 1.32f);
    const float s = p.s, l = std::max(1.0f, std::floor(s)), w = 980 * s, h = std::min(646 * s, p.v.h - 16 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x100d0a, 130));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 13);
    p.sheet({x0, y0, x0 + w, y0 + h}, 13);
    const float x = x0 + 36 * s, e = x0 + w - 36 * s;
    float y = y0 + 50 * s;
    p.emblem(x + 17 * s, y - 9 * s, 17 * s, c.nations[g.nation].name);
    p.title(x + 46 * s, y, r.title, 30, kInk, (e - x) * 0.55f);
    p.type(e, y, r.dates, 13, kFaint, Right);
    y += 16 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 27 * s;
    const bool lost = r.end == Account::Fell || r.end == Account::Armistice;
    p.type(x, y, r.what, 17, lost ? kRed : kInk), y += 22 * s;
    std::string told;
    for (auto& t : r.story) told += (told.empty() ? "" : " ") + t;
    for (auto& q : p.wrap(told, 13.5f, e - x)) p.type(x, y, q, 13.5f), y += 18 * s;
    const float top = y + 8 * s, a1 = x + 286 * s, b0 = a1 + 30 * s, b1 = b0 + 268 * s, c0 = b1 + 30 * s;

    // Left: a photograph, and what was meant.
    y = top;
    if (!r.picture.empty()) photograph(p, {x, y, x + 286 * s, y + 190.7f * s}, r.picture, kInk, rgb(0xf4eedd), true), y += 206 * s;
    y += 12 * s, p.sign(x, y, "Objectives", 13, kFaint), y += 7 * s;
    if (r.aims.empty()) p.t.box(x, y, a1, y + l, kRule), y += 17 * s, p.type(x, y, "No objectives were set.", 13, kFaint), y += 7 * s;
    for (auto& [title, what] : r.aims) {
        p.t.box(x, y, a1, y + l, kRule), y += 17 * s;
        std::string t = title;
        while (t.size() > 4 && p.t.width(t, {13 * s, 0, 0, 0, Text::Typewriter}) > 172 * s) chop(t);
        p.type(x, y, t + (t.size() < title.size() ? "..." : ""), 13), p.type(a1, y, what, 12.5f, what.starts_with("achieved") ? kBlue : what == "open" ? kFaint : kRed, Right), y += 7 * s;
    }

    if (!r.armies.empty() && y < y0 + h - 150 * s) {
        y += 20 * s, p.sign(x, y, "Our armies", 13, kFaint), p.sign(a1, y, "men short", 11.5f, kFaint, Right), y += 7 * s;
        for (auto& a : r.armies) {
            if (y > y0 + h - 92 * s) break;
            p.t.box(x, y, a1, y + l, kRule), y += 16 * s;
            p.sign(x, y, a.name, 13), p.type(a1, y, thousands(a.men), 12.5f, kInk, Right), y += 14 * s;
            p.sign(x, y, a.lost && a.lost == a.divisions ? a.lost == 1 ? std::string("its only division destroyed") : a.lost == 2 ? std::string("both divisions destroyed") : "all " + counted(a.lost, "", "divisions") + " destroyed" : counted(a.divisions, "division", "divisions") + (a.lost ? ", " + counted(a.lost, "", "").substr(0, counted(a.lost, "", "").size() - 1) + " destroyed" : ""), 12, a.lost ? kRed : kFaint), y += 6 * s;
        }
    }

    // Middle: the days on which it turned.
    y = top + 4 * s;
    p.sign(b0, y, "Turning points", 13, kFaint), y += 21 * s;
    const float line = b0 + 4 * s, begin = y - 5 * s;
    for (auto& t : r.turns) {
        const auto words = p.wrap(t.text, 13, b1 - b0 - 18 * s);
        p.t.disc(line, y - 4 * s, 3.4f * s, t.mark == 2 ? kRed : t.mark == 1 ? kBlue : kInk, kPaper);
        p.sign(b0 + 18 * s, y, dateOf(t.hour / 24), 12, kFaint), y += 15 * s;
        for (auto& q : words) p.type(b0 + 18 * s, y, q, 13), y += 15 * s;
        y += 6 * s;
        if (y > y0 + h - 78 * s) break;
    }
    if (r.turns.empty()) p.type(b0 + 18 * s, y, "No single day decided it.", 13, kFaint);
    else p.t.box(line - l / 2, begin, line + l / 2, y - 24 * s, alpha(kInk, 0.35f));

    // Right: the price, the dead first.
    y = top + 4 * s;
        const float k0 = e - 134 * s, k1 = e - 66 * s;
    p.sign(c0, y, "What it cost", 13, kFaint), p.sign(k0, y, "killed", 11.5f, kFaint, Right), p.sign(k1, y, "wounded", 11.5f, kFaint, Right), p.sign(e, y, "prisoners", 11.5f, kFaint, Right), y += 7 * s;
    bool side = true;
    int64_t tanks[2] = {}, planes[2] = {};
    for (auto& q : r.prices) {
        if (side && !q.ours) y += 5 * s, side = false;
        p.t.box(c0, y, e, y + l, kRule), y += 17 * s;
        auto n = [&](int64_t v) { return v <= 0 ? std::string("-") : q.nation == g.nation ? thousands(v) : v < 100 ? std::string("few") : estimate(v); };        // of others, our allies too, nobody knows it to the man
        const int64_t killed = q.dead / 3;                      // the books hold killed and wounded in one figure; one in three of them does not live, as in economy.cpp
        p.sign(c0, y, c.nations[size_t(q.nation)].name, 13, q.ours ? kInk : kRed), p.type(k0, y, n(killed), 13, kInk, Right), p.type(k1, y, n(q.dead - killed), 13, kInk, Right), p.type(e, y, n(q.taken), 13, kInk, Right), y += 7 * s;
        if (q.nation == g.nation || !q.ours) tanks[!q.ours] += q.tanks, planes[!q.ours] += q.planes;
    }
    p.t.box(c0, y, e, y + l, kRule), y += 16 * s;
    auto machines = [&](const char* what, const int64_t* v) { return say("%s: %s of ours, %s of theirs", what, v[0] > 0 ? thousands(v[0]).c_str() : "none", v[1] >= 100 ? ("about " + estimate(v[1])).c_str() : v[1] > 0 ? "a few" : "none"); };
    p.sign(c0, y, machines("Tanks lost", tanks), 12, kFaint), y += 15 * s, p.sign(c0, y, machines("Aircraft lost", planes), 12, kFaint), y += 16 * s;
    // Day by day: ours upwards, theirs downwards.
    int64_t most = 1;
    for (auto& d : r.daily) most = std::max({most, d.first, d.second});
    const float know = r.thoughts.empty() ? 0 : (30 + 17 * float(r.thoughts.size()) + (r.deceived.empty() ? 0 : 16)) * s;
    const float gh = std::clamp((y0 + h - 100 * s - y - know) / 2, 26 * s, 100 * s), mid = y + 13 * s + gh, step = (e - c0) / float(r.daily.size());
    if (most > 20) {
        p.sign(c0, y + 6 * s, "Killed and wounded, day by day: ours above, the enemy's below", 11.5f, kFaint);
        for (size_t i = 0; i < r.daily.size(); ++i) {
            const float gx = c0 + float(i) * step, gw = std::max(step * 0.8f, 0.7f);
            const float up = gh * float(r.daily[i].first) / float(most), down = gh * float(r.daily[i].second) / float(most);
            if (up > 0) p.t.box(gx, mid - up, gx + gw, mid, alpha(kBlue, 0.85f));
            if (down > 0) p.t.box(gx, mid + l, gx + gw, mid + l + down, alpha(kRed, 0.85f));
        }
        p.t.box(c0, mid, e, mid + l, alpha(kInk, 0.6f)), y = mid + gh + 20 * s;
    }
    if (know > 0 && y + know < y0 + h - 44 * s) {               // where we were wrong
        const float k0 = e - 150 * s, k1 = e - 82 * s;
        p.sign(c0, y, c.adjective(uint8_t(r.thoughts[0].of)) + " divisions", 13, kFaint), p.sign(k0, y, "we thought", 11.5f, kFaint, Right), p.sign(k1, y, "there were", 11.5f, kFaint, Right), p.sign(e, y, "in their place", 11.5f, kFaint, Right), y += 7 * s;
        for (auto& t : r.thoughts) p.t.box(c0, y, e, y + l, kRule), y += 15 * s, p.sign(c0, y, dayMonth(t.hour / 24), 12.5f), p.type(k0, y, std::to_string(t.thought), 12.5f, kInk, Right), p.type(k1, y, std::to_string(t.were), 12.5f, std::abs(t.thought - t.were) * 6 > t.were ? kRed : kInk, Right), p.type(e, y, say("%d of %d", t.right, t.placed), 12.5f, kInk, Right), y += 2 * s;
        if (!r.deceived.empty()) y += 14 * s, p.sign(c0, y, fits(p, r.deceived, 12, e - c0), 12, kRed);
    }
    const float by = y0 + h - 44 * s;
    if (!g.keep.file.empty()) return;                           // the picture is being taken: without buttons
    if (r.whole && r.end != Account::None) button(p, {x, by, x + 140 * s, by + 26 * s}, "New war", 0, false, [this, &g] { reviewClose(g), toStarts(g); }, kInk, "over:anew");
#ifndef __EMSCRIPTEN__
    const float px = r.whole && r.end != Account::None ? x + 152 * s : x;
    if (kept_.empty()) button(p, {px, by, px + 160 * s, by + 26 * s}, "Save as a picture", 0, false, [this, &g, r = Rect{x0, y0, x0 + w, y0 + h}] {
        kept_ = g.folder() + "/" + "review-" + std::to_string(g.war->hour / 24) + "-" + idOf(*g.war, g.nation) + ".png";
        g.keep = {kept_, r.x0, r.y0, r.x1, r.y1}, sound::play(sound::Cue::Paper), g.report("kept as a picture: " + kept_);
    }, kInk, "over:keep");
    else p.sign(px, by + 17 * s, "Saved: " + kept_, 12, kFaint);
#endif
    const Rect on{e - 150 * s, by, e, by + 26 * s};
    const char* const word = lost && r.whole ? c.exileOf(g.nation) ? "Fight on" : "Watch the war" : "Continue";
    button(p, on, word, 0, false, [this, &g] { reviewClose(g); }, kRed, "over:on"), stamp(p, on, word, kRed);
}
void Ui::reviewClose(app::Game&) {
    end_ = false, kept_.clear(), review_ = {};
    sound::eventOver();
}
}  // namespace ui
