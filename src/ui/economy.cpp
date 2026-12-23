// The economy, a page for each matter: what holds us up, equipment, manpower, divisions, supplies, works. Each is to be read in five seconds and has one thing to do on it. Every
// price and every day is reckoned by the economy itself, a year run on with and without (nation::foresee); nothing here changes anything but by an order. The thirteen books lie
// behind one small button. Never on these pages: forced labour, plunder, persecution as a choice, a price or a gain (docs/economy.md); the books tell of them.
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using nation::Work;
namespace {
const char* const kPage[] = {"Overview", "Equipment", "Manpower", "Divisions", "Supplies", "Works"};
const char* const kPageId[] = {"overview", "equipment", "manpower", "divisions", "supplies", "works"};
std::string soften(int64_t n) { const int64_t u = n >= 20000 ? 1000 : n >= 2000 ? 100 : n >= 200 ? 10 : 1; return thousands((n + u / 2) / u * u); }

// What a year brings more or less of. least: in a hundred; weight: how much it matters beside the others.
struct Gain { const char* what; double least, weight; };
constexpr Gain kGains[] = {{"tanks", 2, 3}, {"field guns", 2, 2.5}, {"anti-tank guns", 3, 1.5}, {"anti-aircraft guns", 3, 1.5}, {"lorries", 2, 2}, {"fighters", 2, 2.5}, {"bombers", 2, 2.5}, {"submarines", 5, 1.5}, {"goods wagons", 3, 1.5}, {"machine guns", 3, 1}, {"rifles", 4, 0.8},
    {"t of shells", 2, 3}, {"t of steel a month", 1, 3}, {"men with the army", 1, 4}, {"trained men waiting", 8, 2}, {"men of the reserve", 3, 2}, {"hands in the arms works", 1, 2.5}, {"t of petrol in store", 8, 2}, {"mortars and infantry guns", 4, 0.8}};
constexpr int kGainCount = int(std::size(kGains));
double gain(const nation::Data& d, const nation::Outlook& o, int i) {
    constexpr int m = 11;                                       // so many whole months after this one
    auto made = [&](int a, int b) { int64_t n = 0; for (size_t k = 0; k < d.designs.size(); ++k) if (d.designs[k].kind >= a && d.designs[k].kind <= b) n += o.built[m][k]; return double(n) / 1000; };
    using namespace nation;
    switch (i) {
    case 0: return made(LightTank, TankHunter);
    case 1: return made(FieldGun, SiegeGun);
    case 2: return made(AntiTank, AntiTank);
    case 3: return made(FlakLight, FlakHeavy);
    case 4: return made(Tractor, Truck);
    case 5: return made(Fighter, Heavyfighter);
    case 6: return made(Bomber, DiveBomber);
    case 7: return made(Submarine, Submarine);
    case 8: return made(Wagon, Wagon);
    case 9: return made(MachineGun, MachineGun);
    case 10: return made(Rifle, Rifle);
    case 11: return double(o.shells[m]) / 1000;
    case 12: return double(o.steel) / 1000;
    case 13: return double(o.soldiers);
    case 14: return double(o.trained);
    case 15: return double(o.reserve);
    case 16: return double(o.arms);
    case 17: return double(o.petrol) / 1000;
    default: return made(Mortar, InfantryGun);
    }
}
// What the second year has more of than the first, and what less: the line he is after first, then what is moved most.
struct Balance { std::string more, less; };
Balance balance(const nation::Data& d, const nation::Outlook& a, const nation::Outlook& b, int aim) {
    std::vector<std::pair<double, std::string>> up, down;
    for (int i = 0; i < kGainCount; ++i) {
        const double x = gain(d, a, i), y = gain(d, b, i), part = (y - x) / std::max(x, 1.0) * 100;
        const int64_t n = std::llround(std::fabs(y - x));
        if (n < 3 || std::fabs(part) < (i == aim ? 0.3 : kGains[i].least)) continue;
        (part > 0 ? up : down).push_back({i == aim ? 1e9 : std::min(std::fabs(part), 60.0) * kGains[i].weight, soften(n) + " " + (i == 7 && d.names.german ? "U-boats" : kGains[i].what)});
    }
    if (const int n = (b.comfort - a.comfort) / 10; n) (n > 0 ? up : down).push_back({std::fabs(n) * 12.0, say("%d in a hundred of life at home", std::abs(n))});
    if (const int n = (b.drilled - a.drilled) / 10; std::abs(n) > 1) (n > 0 ? up : down).push_back({std::fabs(n) * 6.0, say("%d in a hundred of the army's drill", std::abs(n))});
    Balance out;
    for (auto* v : {&up, &down}) {
        std::stable_sort(v->begin(), v->end(), [](auto& p, auto& q) { return p.first > q.first; });
        std::string& t = v == &up ? out.more : out.less;
        for (size_t i = 0; i < v->size() && i < 3; ++i) t += (t.empty() ? "" : ", ") + (*v)[i].second;
    }
    return out;
}
}  // namespace

// ---- The frame ------------------------------------------------------------------------------------------------
void Ui::worksOpen(app::Game& g) {
    if (!g.war || !g.front || !begun_ || (modal() && !works_.open)) return;
    if (works_.open) { works_.open = false, sound::play(sound::Cue::Slide); return; }
    works_ = {}, works_.open = true, g.paused = true, sound::play(sound::Cue::Paper);
    g.report("what we are building");
}
void Ui::turnTo(EcoPage page) { works_.page = page, works_.top = 0, sound::play(sound::Cue::Paper); }
bool Ui::worksKey(int k) {
    if (k == SDLK_RIGHT || k == SDLK_TAB || k == SDLK_LEFT) return turnTo(EcoPage((int(works_.page) + (k == SDLK_LEFT ? kDesks - 1 : 1)) % kDesks)), true;
    if (k >= int(SDLK_1) && k < int(SDLK_1) + kDesks) return turnTo(EcoPage(k - SDLK_1)), true;
    return false;
}
// The year as it stands. What anything more comes to is reckoned one matter in a picture: a year takes some hundredths of a second.
void Ui::worksAnew(app::Game& g) {
    campaign::Country& k = *booksOf(g);
    auto& w = works_;
    w.day = g.war->hour / 24, w.war = g.wars, w.as = ahead(k, k.economy, 365), w.takes.clear(), w.trials.clear();
    w.towns = g.war->depots(g.nation);
}
void Ui::worksReckon(app::Game& g) {
    campaign::Country& k = *booksOf(g);
    auto& w = works_;
    if (w.page == Overview) for (auto& r : k.economy.works()) if (r.done < 0 && !w.takes.count(r.id)) {
        nation::Economy e = k.economy;
        if (r.kind == Work::Turn) { w.takes[r.id] = ""; continue; }
        e.stop(r.id);
        w.takes[r.id] = nation::takes(k.economy, ahead(k, e, 365), w.as, r.id);
        return;
    }
    for (auto& [id, t] : w.trials) if (!t.known && t.seen) {
        nation::Economy e = k.economy;
        t.id = t.what(e), t.then = ahead(k, e, 365), t.known = true;
        if (t.id >= 0) {
            t.day = t.then.day(t.id), t.takes = nation::takes(e, w.as, t.then, t.id);
            for (auto& x : e.works()) if (x.id == t.id) t.alone = nation::itself(k.economy, w.as, x);
        }
        break;
    }
    for (auto& [id, t] : w.trials) t.seen = false;
}
const Ui::Trial& Ui::trial(const std::string& id, std::function<int(nation::Economy&)> what) {
    Trial& t = works_.trials[id];
    if (!t.what) t.what = std::move(what);
    t.seen = true;
    return t;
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
    p.type(e, y0 + 42 * s, calendar::words(g.war->hour / 24), 15, kFaint, Right);
    campaign::Country* k = booksOf(g);
    if (!k) {
        p.type(x, y0 + 44 * s, "Economy", 24), p.t.box(x, y0 + 60 * s, e, y0 + 60 * s + l, alpha(kInk, 0.7f));
        p.type(x, y0 + 100 * s, "The war economy of " + the(g.war->nations[g.nation].name) + " is not kept in this game yet, so nothing can be begun here.", 15);
        float y = y0 + 130 * s;
        for (auto& t : p.wrap("Its divisions get men back at a fixed rate a day when they are at rest and supplied, and no new tanks, guns or aircraft; shells and fuel reach them as far as the roads and railways carry.", 13.5f, 760 * s)) p.type(x, y, t, 13.5f, kFaint), y += 19 * s;
        button(p, away, "Put away", 0, false, shut, kInk, "build:away");
        return;
    }
    if (works_.day != g.war->hour / 24 || works_.war != g.wars) worksAnew(g); else worksReckon(g);
    // The pages, as tabs that stand on the line.
    float tx = x;
    for (int i = 0; i < kDesks; ++i) {
        const float tw = p.t.width(kPage[i], {17 * s, 0, 0, 0, Text::Typewriter}) + 24 * s;
        const Rect r{tx, y0 + 24 * s, tx + tw, y0 + 54 * s};
        const bool here = works_.page == i;
        if (here) p.t.box(r.x0, r.y0, r.x1, r.y1, kInk); else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.1f));
        p.type(tx + 12 * s, y0 + 44 * s, kPage[i], 17, here ? kPaper : kInk);
        hots_.push_back({r, [this, i] { turnTo(EcoPage(i)); }, {}, std::string("eco:") + kPageId[i]});
        tx += tw + 4 * s;
    }
    p.t.box(x, y0 + 54 * s, e, y0 + 54 * s + 2 * l, kInk);
    const Rect r{x, y0 + 68 * s, e, y0 + h - 54 * s};
    switch (works_.page) {
    case Overview: overviewPage(p, g, r); break;
    case Equipment: equipmentPage(p, g, r); break;
    case Manpower: manpowerPage(p, g, r); break;
    case Divisions: divisionsPage(p, g, r); break;
    case Supplies: suppliesPage(p, g, r); break;
    default: shopsPage(p, g, r);
    }
    button(p, {x, y0 + h - 44 * s, x + 110 * s, y0 + h - 18 * s}, "All the books", 0, false, [this, &g] { works_.open = false, g.books = 2, sound::play(sound::Cue::Paper); }, alpha(kInk, 0.75f), "build:books");
    button(p, away, "Put away", 0, false, shut, kInk, "build:away");
}

// ---- More or less of something ----------------------------------------------------------------------------------
Ui::Lever Ui::leverOf(const std::string& id, const std::string& title, std::vector<std::string> keys, int aim) {
    Lever l;
    l.id = id, l.title = title, l.aim = aim;
    for (auto& k : keys) l.keys.push_back({k, {50, 75, 100, 133, 175}, {}});
    return l;
}
// The name, five steps with the one that holds, a button for each way, and what each way would bring and cost in a year. Gives the height it took.
float Ui::leverRow(Paint& p, app::Game& g, float x, float y, float e, const Lever& v) {
    campaign::Country* k = booksOf(g);
    nation::Economy& eco = k->economy;
    const nation::Data& d = *k->files->data;
    const float s = p.s, l = std::max(1.0f, s);
    if (v.keys.empty()) return 0;
    const int leans = eco.leaning(v.keys[0].key), at = leans ? std::clamp(leans, 1, 5) - 1 : 2;
    auto put = [keys = v.keys](nation::Economy& c, int step) { for (auto& q : keys) c.lean(q.key, step == 2 ? 0 : step + 1, q.per[size_t(step)], q.value[size_t(step)]); };
    p.type(x, y + 16 * s, v.title, 15);
    const float bx = e - 172 * s;
    for (int i = 0; i < 5; ++i) {
        const Rect r{bx + 24 * s + float(i) * 25 * s, y + 5 * s, bx + 47 * s + float(i) * 25 * s, y + 18 * s};
        if (i == at) p.t.box(r.x0, r.y0, r.x1, r.y1, at == 2 ? alpha(kInk, 0.65f) : kBlue);
        p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(kInk, i == 2 ? 0.8f : 0.35f));
    }
    auto go = [this, k, put, &g, id = v.id, words = v.words](int step) { return [this, k, put, step, &g, id, words] { put(k->economy, step), changed(), g.report("economy: " + id + " " + words[size_t(step)]), sound::play(sound::Cue::Pencil); }; };
    nib(p, {bx, y + 1 * s, bx + 22 * s, y + 22 * s}, 2, at > 0 ? std::function<void()>(go(at - 1)) : nullptr, "less:" + v.id, "Less");
    nib(p, {bx + 150 * s, y + 1 * s, bx + 172 * s, y + 22 * s}, 3, at < 4 ? std::function<void()>(go(at + 1)) : nullptr, "more:" + v.id, "More");
    p.sign(bx - 8 * s, y + 16 * s, v.words[size_t(at)], 12.5f, at == 2 ? kFaint : kBlue, Right);
    float yy = y + 33 * s;
    if (!v.note.empty()) for (auto& q : p.wrap(v.note, 11.5f, e - x)) p.type(x, yy, q, 11.5f, kFaint), yy += 14 * s;
    for (int way : {1, -1}) if (const int to = at + way; to >= 0 && to < 5) {
        const Trial& t = trial("lever:" + v.id + say(":%d", to), [put, to](nation::Economy& c) { put(c, to); return -1; });
        const float a = x + 42 * s;
        p.sign(x, yy, way > 0 ? "More:" : "Less:", 12.5f, kInk);
        if (!t.known) { p.sign(a, yy, "...", 12.5f, kFaint), yy += 16 * s; continue; }
        const Balance b = balance(d, works_.as, t.then, way > 0 ? v.aim : -1);
        const std::string plus = b.more.empty() ? "" : "+ " + b.more, minus = b.less.empty() ? "" : "\u2212 " + b.less;
        if (plus.empty() && minus.empty()) { p.sign(a, yy, "Nothing one could see in a year.", 12.5f, kFaint), yy += 16 * s; continue; }
        const float room = e - a, wide = p.t.width(plus + "   ", {12.5f * s, 0, 0, 0.012f, Text::Sign});
        const bool one = wide + p.t.width(minus, {12.5f * s, 0, 0, 0.012f, Text::Sign}) <= room;
        if (!plus.empty()) p.sign(a, yy, fits(p, plus, 12.5f, room), 12.5f, kBlue);
        if (!minus.empty() && !one && !plus.empty()) yy += 15 * s;
        if (!minus.empty()) p.sign(one && !plus.empty() ? a + wide : a, yy, fits(p, minus, 12.5f, room), 12.5f, kRed);
        yy += 16 * s;
    }
    return yy - y;
}

// ---- What holds us up --------------------------------------------------------------------------------------------
void Ui::overviewPage(Paint& p, app::Game& g, Rect r) {
    using namespace nation;
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.47f);
    const Month now = eco.now(), *last = eco.months().empty() ? nullptr : &eco.months().back();
    struct Row { const char* name; double share; std::string text; EcoPage page; };
    std::vector<Row> rows;
    const Conference c = conference(eco, eco.policy);
    int64_t asked = 0;
    for (auto& o : c.office) asked += o.asks;
    rows.push_back({"Steel", asked ? double(c.steel) / double(asked) : 1, thousands(c.steel / 1000000 * 1000) + " t a month, " + thousands(asked / 1000000 * 1000) + " are asked for." + (last && asked > c.steel ? std::string(" Held back by ") + kLimitName[last->tightestPlant(Steelworks)] + "." : ""), Works});
    const int64_t free = eco.trained() / 1000 * 1000;
    rows.push_back({"Men", now.manned / 1000.0, now.lacking > 2000 ? "The divisions lack " + soften(now.lacking) + ". " + (free ? thousands(free) + " are trained and free." : "Nobody trained is free.") : "The divisions are full. " + thousands(free) + " are trained and free.", Manpower});
    // The kinds of which most is missing, by what they are worth.
    int64_t need[kKinds] = {}, have[kKinds] = {};
    eco.establishment(need);
    for (size_t i = 0; i < d.designs.size(); ++i) have[d.designs[i].kind] += eco.fielded(int(i));
    struct Lot { int a, b; const char* what; };
    std::string lack;
    std::vector<std::pair<double, const char*>> gaps;
    for (auto& q : {Lot{LightTank, TankHunter, "tanks"}, {FieldGun, SiegeGun, "field guns"}, {AntiTank, AntiTank, "anti-tank guns"}, {FlakLight, FlakHeavy, "anti-aircraft guns"}, {Tractor, Truck, "lorries"}, {MachineGun, MachineGun, "machine guns"}}) {
        int64_t n = 0, m = 0;
        for (int i = q.a; i <= q.b; ++i) n += need[i], m += std::min(need[i], have[i]);
        if (n > 0 && m * 100 < n * 94) gaps.push_back({double(m) / double(n), q.what});
    }
    std::stable_sort(gaps.begin(), gaps.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (size_t i = 0; i < gaps.size() && i < 2; ++i) lack += (i ? ", " : "") + std::string(gaps[i].second) + say(" (%d in a hundred)", int(gaps[i].first * 100));
    rows.push_back({"Weapons", now.armed / 1000.0, say("The divisions have %d in a hundred of theirs.", now.armed / 10) + (lack.empty() ? "" : " Shortest of " + lack + "."), Equipment});
    double days = 1e9;
    std::string which;
    for (Mat m : {Petrol, Diesel, Avgas}) if (last && last->used[m] > 0) if (const double n = double(eco.stock(m)) * last->days / double(last->used[m]); n < days) days = n, which = m == Avgas ? "Aviation spirit" : m == Petrol ? "Petrol" : "Diesel oil";
    rows.push_back({"Fuel", which.empty() ? -1 : days / 180, which.empty() ? "How long it lasts is known when the first month is over." : which + " runs out first: " + (days > 700 ? "it lasts for years" : say("enough for %d days", int(days))) + " of last month's use.", Supplies});
    int64_t shells = 0, load = 0, fired = 0, wanted = 0;
    for (int i = 0; i < kShells; ++i) shells += eco.shells(Shell(i)), fired += last ? last->fired[i] : 0, wanted += last ? last->shellsAsked[i] : 0;
    for (auto& u : g.war->units) if (u.nation == g.nation && !u.gone_()) load += campaign::shellLoad(g.war->types[size_t(u.type)]);
    const double fills = double(shells) / double(std::max<int64_t>(1, load)), lasts = fired > 0 && last ? double(shells) * last->days / double(fired) : 1e9;
    if (!eco.peace() && wanted > 0) rows.push_back({"Shells", std::min(lasts / 120, double(fired) / double(wanted)), say("The guns get %d in a hundred of what they ask. ", int(fired * 100 / wanted)) + (lasts > 700 ? "There is enough for years like the last month." : say("In store for %d days like the last month's.", int(lasts))), Supplies});
    else rows.push_back({"Shells", fills / 15, thousands(shells / 1000000 * 1000) + say(" t in store: enough to fill the columns of every division %d times.", int(fills)), Supplies});
    int worst = 0;
    for (size_t i = 0; i < rows.size(); ++i) if (rows[i].share >= 0 && rows[i].share < rows[size_t(worst)].share) worst = int(i);

    p.type(r.x0, r.y0 + 16 * s, "What holds us up", 18);
    float y = r.y0 + 30 * s;
    const float step = 66 * s, wide = mid - 24 * s;
    for (size_t i = 0; i < rows.size(); ++i, y += step) {
        const Rect at{r.x0 - 8 * s, y, wide, y + step - 4 * s};
        if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash), hint_ = std::string("To the page ") + kPage[rows[i].page];
        const bool bad = rows[i].share >= 0 && (int(i) == worst || rows[i].share < 0.5);
        p.type(r.x0, y + 20 * s, rows[i].name, 16, bad ? kRed : kInk);
        const Rect bar{r.x0 + 92 * s, y + 9 * s, wide - 8 * s, y + 21 * s};
        p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f));
        if (rows[i].share > 0) p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(std::min(1.0, rows[i].share)), bar.y1, bad ? kRed : alpha(kInk, 0.65f));
        float ty = y + 37 * s;
        for (auto& t : p.wrap(rows[i].text, 12.5f, wide - bar.x0 - 4 * s)) p.type(bar.x0, ty, t, 12.5f, kInk), ty += 15 * s;
        hots_.push_back({at, [this, page = rows[i].page] { turnTo(page); }, {}, std::string("holds:") + rows[i].name});
    }
    // What the staff's plan brings by itself.
    y += 14 * s;
    p.type(r.x0, y + 10 * s, "What comes next without your word", 15), y += 30 * s;
    std::map<std::pair<int, int>, int> many;                    // [month, type]
    for (auto& q : works_.as.ready) if (!q.work) ++many[{monthOf(q.day), q.type}];
    int shown = 0;
    static const char* const month[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    for (auto& [key, n] : many) {
        if (y > r.y1 - 2 * s || ++shown > 5) break;
        const Date when = dateOfMonth(key.first);
        p.sign(r.x0, y, say("%s %d", month[when.month - 1], when.year), 13, kFaint), p.sign(r.x0 + 116 * s, y, n == 1 ? "1 " + noun(d, key.second) : say("%d ", n) + noun(d, key.second) + "s", 13), y += 18 * s;
    }
    if (many.empty()) p.sign(r.x0, y, "No new division within a year.", 13, kFaint);

    p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
    p.type(mid + 6 * s, r.y0 + 16 * s, "What we are building", 18);
    p.sign(r.x1, r.y0 + 16 * s, eco.running() ? "The first is served first" : "", 13, kFaint, Right);
    begunList(p, g, {mid + 6 * s, r.y0 + 26 * s, r.x1, r.y1 - 26 * s});
    std::string done;
    shown = 0;
    std::vector<Work> old;
    for (auto& w : eco.works()) if (w.done >= 0 && w.promised != Work::kStruck) old.push_back(w);
    std::stable_sort(old.begin(), old.end(), [](auto& a, auto& b) { return a.done > b.done; });
    for (size_t i = 0; i < old.size() && shown < 3; ++i, ++shown) done += (done.empty() ? "Finished: " : "; ") + title(d, old[i]) + ", " + dayWords(old[i].done);
    if (!done.empty()) p.sign(mid + 6 * s, r.y1 - 6 * s, fits(p, done, 13, r.x1 - mid - 6 * s), 13, kBlue);
}
}  // namespace ui
