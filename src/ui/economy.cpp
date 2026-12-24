// The economy in four menus, each with one question: Production (production.cpp), Recruitment (recruitment.cpp), Supply (supply.cpp), Trade (trade.cpp). Here is what they share: the paper they lie
// on, more or less of something, and what that brings and costs. Every price and every day is reckoned by the economy itself, a year run on with and without (nation::foresee); nothing here changes
// anything but by an order. The accountant's books lie behind the small word Ledger on Production. Never on these pages: forced labour, plunder, persecution as a choice, a price or a gain
// (docs/economy.md); the books tell of them.
#include "economy.hpp"
#include "campaign/campaign.hpp"
#include "nation/build.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <fstream>
#include <set>
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace ui {
using nation::Work;
std::string about(int64_t n) { const int64_t u = n >= 20000 ? 1000 : n >= 2000 ? 100 : n >= 200 ? 10 : 1; return thousands((n + u / 2) / u * u); }
std::string millions(int64_t n) { return n >= 1000000 ? say("%.1f million", double(n) / 1e6) : about(n); }
std::string tonnes(int64_t kg) {
    if (kg >= 10000000000) return say("%.1f million", double(kg) / 1e9);
    const int64_t t = kg / 1000;
    return thousands(t >= 20000 ? (t + 500) / 1000 * 1000 : t >= 1000 ? (t + 50) / 100 * 100 : (t + 5) / 10 * 10);
}
int runsOut(const nation::Month& last, const std::vector<nation::Month>& course, nation::Mat m) {
    if (last.used[m] <= 0 || ((m == nation::Ore || m == nation::Steel) && std::max<int64_t>(0, last.imported[m] - last.seized[m]) * 20 < last.used[m])) return -1;
    for (auto& c : course) {
        // Coal is burnt as it comes out of the pits, and its heap is small every spring: it runs out when the works stand still for want of it.
        if (m == nation::Coal) { int days = 0; for (auto& shop : c.limit) days += shop[nation::ByCoal]; if (days * 4 >= c.days * int(nation::kShops)) return c.month; }
        else if (c.used[m] > 0 && c.stock[m] * 4 < c.used[m]) return c.month;
    }
    return -1;
}
int64_t nice(double v) { const double p = std::pow(10.0, std::floor(std::log10(std::max(v, 1.0)))), f = v / p; return int64_t(std::llround((f < 1.4 ? 1 : f < 3.2 ? 2 : f < 7 ? 5 : 10) * p)); }
Signs costs(const std::string& t) {
    Signs all;
    for (size_t i = 0; i < t.size();) { const size_t n = std::min(t.find(", ", i), t.size()); all.push_back({t.substr(i, n - i), "", "", false}), i = n + 2; }
    return all;
}
namespace {
const char* const kPage[] = {"Production", "Recruitment", "Supply", "Trade"};
constexpr int kYear = 366;                                      // days: twelve months end within them, whatever day it is, and one of them has the harvest
constexpr float kTop = 60;                                      // under the buttons: they stay in sight, and lead from one menu to the next
std::string soften(int64_t n) { return about(n); }

// What a year brings more or less of. least: in a hundred; weight: how much it matters beside the others.
struct Gain { const char* what; double least, weight; };
constexpr Gain kGains[] = {{"tanks", 2, 3}, {"field guns", 2, 2.5}, {"anti-tank guns", 3, 1.5}, {"anti-aircraft guns", 3, 1.5}, {"lorries", 2, 2}, {"fighters", 2, 2.5}, {"bombers", 2, 2.5}, {"submarines", 5, 1.5}, {"goods wagons", 3, 1.5}, {"machine guns", 3, 1}, {"rifles", 4, 0.8},
    {"tonnes of shells", 2, 3}, {"tonnes of steel a month", 1, 3}, {"men with the army", 1, 4}, {"trained men waiting", 8, 2}, {"men in the reserve", 3, 2}, {"workers in arms factories", 1, 2.5}, {"tonnes of petrol and diesel oil in store", 4, 2}, {"mortars and infantry guns", 4, 0.8}, {"people at work", 0.4, 3}};
constexpr int kGainCount = int(std::size(kGains));
double gain(const nation::Data& d, const nation::Outlook& o, int i) {
    constexpr int m = 11;                                       // so many whole months after this one
    auto made = [&](int a, int b) { int64_t n = 0; for (size_t k = 0; k < d.designs.size(); ++k) if (d.designs[k].kind >= a && d.designs[k].kind <= b) n += o.built[m][k] + o.shipped[m][k]; return double(n) / 1000; };       // what he has of it: also what is bought, less what is given away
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
    case 19: return double(o.hands);
    default: return made(Mortar, InfantryGun);
    }
}
// What the second year has more of than the first, and what less: the line he is after first, then what is moved most.
Signs balance(const nation::Data& d, const nation::Outlook& a, const nation::Outlook& b, int aim) {
    std::vector<std::pair<double, std::string>> up, down, faint[2];
    for (int i = 0; i < kGainCount; ++i) {
        const double x = gain(d, a, i), y = gain(d, b, i), part = (y - x) / std::max(x, 1.0) * 100;
        const int64_t n = std::llround(std::fabs(y - x));
        if (n < 3 || (i == 14 && std::fabs((y - x) - (gain(d, b, 13) - gain(d, a, 13))) < double(n) * 0.05)) continue;          // in peace whoever is with the army is waiting too: not twice
        const std::string words = soften(n) + " " + (i == 7 && d.names.german ? "U-boats" : kGains[i].what);
        if (std::fabs(part) < (i == aim ? 0.3 : kGains[i].least)) { if (std::fabs(part) > kGains[i].least / 20 && i != 12 && i != 14 && i != 17) faint[part < 0].push_back({std::fabs(part) / kGains[i].least, words}); continue; }
        (part > 0 ? up : down).push_back({i == aim ? 1e9 : std::min(std::fabs(part), 60.0) * kGains[i].weight, words});
    }
    if (const int n = (b.comfort - a.comfort) / 10; n) (n > 0 ? up : down).push_back({std::fabs(n) * 12.0, say("%d %% on the standard of living", std::abs(n))});
    if (const int n = (b.ration - a.ration) / 10; n) (n > 0 ? up : down).push_back({std::fabs(n) * 12.0, say("%d %% on the bread ration", std::abs(n))});
    if (const int64_t n = b.gold - a.gold; a.gold > 0 && std::llabs(n) * 40 > a.gold) (n > 0 ? up : down).push_back({std::min(30.0, 100.0 * double(std::llabs(n)) / double(a.gold)), soften(std::llround(double(std::llabs(n)) / 1000 * d.names.rate)) + " million " + d.names.money + " in gold"});
    if (const int n = (b.drilled - a.drilled) / 10; std::abs(n) > 1) (n > 0 ? up : down).push_back({std::fabs(n) * 6.0, say("%d %% on the army's training", std::abs(n))});
    // Where all is gain, or all is loss, the greatest change the other way is said too, however small: nothing here is for nothing.
    if (!up.empty() || !down.empty()) for (const bool loss : {false, true}) if (auto& v = loss ? down : up; v.empty() && !faint[loss].empty()) v.push_back(*std::max_element(faint[loss].begin(), faint[loss].end()));
    Signs out;
    for (auto* v : {&up, &down}) {
        std::stable_sort(v->begin(), v->end(), [](auto& p, auto& q) { return p.first > q.first; });
        for (size_t i = 0; i < v->size() && i < 3; ++i) out.push_back({(v == &up ? "+" : "-") + (*v)[i].second, "", "", v == &up});
    }
    return out;
}
}  // namespace

// ---- The frame ------------------------------------------------------------------------------------------------
void Ui::worksOpen(app::Game& g, EcoPage page) {
    if (!g.war || !g.front || !begun_ || (modal() && !works_.open) || lab_.open || seaPage_ || !open_.empty()) return;          // a drawing board or the yards may lie over a menu
    if (works_.open && works_.page != page) { turnTo(page), g.report(std::string("the page ") + kPage[page]); return; }
    if (works_.open) { works_.open = false, sound::play(sound::Cue::Slide); return; }
    works_ = {}, works_.open = true, works_.page = page, g.paused = true, sound::play(sound::Cue::Paper);
    g.report(std::string("the page ") + kPage[page]);
    if (page == Production) g.report("what we are building");
}
void Ui::turnTo(EcoPage page) { works_.page = page, works_.top = works_.sheet = 0, works_.drawing = works_.naming = false, works_.good.clear(), works_.said.clear(), sound::play(sound::Cue::Paper); }
bool Ui::worksKey(int k) {
    auto& w = works_;
    if (w.drawing && w.naming) {                                // his name for it: letters, as a typewriter has them
        if (k == SDLK_RETURN || k == SDLK_ESCAPE) w.naming = false;
        else if (k == SDLK_BACKSPACE) { if (!w.name.empty()) w.name.pop_back(); }
        else if (w.name.size() < 28 && ((k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') || k == ' ' || k == '-')) w.name += k >= 'a' && k <= 'z' && (w.name.empty() || w.name.back() == ' ' || (SDL_GetModState() & SDL_KMOD_SHIFT)) ? char(k - 32) : char(k), sound::play(sound::Cue::Typewriter, 0.6f);
        return true;
    }
    if (w.drawing && k == SDLK_ESCAPE) return w.drawing = false, true;
    if (w.sheet && (k == SDLK_ESCAPE || k == SDLK_RETURN)) return w.sheet = 0, sound::play(sound::Cue::Slide), true;
    if (k == SDLK_RIGHT || k == SDLK_LEFT) return turnTo(EcoPage((int(works_.page) + (k == SDLK_LEFT ? kDesks - 1 : 1)) % kDesks)), true;
    if (k >= int(SDLK_1) && k < int(SDLK_1) + kDesks) return turnTo(EcoPage(k - SDLK_1)), true;
    return false;
}
// The year as it stands. What anything more comes to is reckoned one matter in a picture: a year takes some hundredths of a second.
void Ui::worksAnew(app::Game& g) {
    campaign::Country& k = *booksOf(g);
    auto& w = works_;
    w.day = g.war->hour / 24, w.war = g.wars, w.as = ahead(k, k.economy, kYear, &w.course), w.takes.clear(), w.trials.clear();
    w.towns = g.war->depots(g.nation);
}
void Ui::worksReckon(app::Game& g) {
    campaign::Country& k = *booksOf(g);
    auto& w = works_;
    for (auto& [id, t] : w.trials) if (!t.known && t.seen) {
        nation::Economy e = k.economy;
        t.id = t.what(e), t.then = ahead(k, e, kYear), t.known = true;
        if (t.id >= 0) {
            t.day = t.then.day(t.id), t.takes = nation::takes(e, w.as, t.then, t.id);
            for (auto& x : e.works()) if (x.id == t.id) t.alone = nation::itself(k.economy, w.as, x);
        }
        for (auto& [i, q] : w.trials) q.seen = false;
        return;
    }
    for (auto& [id, t] : w.trials) t.seen = false;
    for (auto& r : k.economy.works()) if (r.done < 0 && !w.takes.count(r.id)) {
        nation::Economy e = k.economy;
        if (r.kind == Work::Turn) { w.takes[r.id] = ""; continue; }
        e.stop(r.id);
        w.takes[r.id] = nation::takes(k.economy, ahead(k, e, kYear), w.as, r.id);
        return;
    }
}
// The last month whose books are closed; before there is one, the first as the staff expects it.
const nation::Month& Ui::monthShown(const nation::Economy& e) const {
    static const nation::Month none = [] { nation::Month m; m.days = 30; return m; }();
    return !e.months().empty() ? e.months().back() : !works_.course.empty() ? works_.course.front() : none;
}
const Ui::Trial& Ui::trial(const std::string& id, std::function<int(nation::Economy&)> what) {
    Trial& t = works_.trials[id];
    if (!t.what) t.what = std::move(what);
    t.seen = true;
    return t;
}


void Ui::worksSheet(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1256 * s, p.v.w - 24 * s), h = !booksOf(g) ? (works_.page == Supplies && !g.war->inStore(g.nation).empty() ? 330 : 150) * s : std::min(700 * s, p.v.h - (kTop + 8) * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = kTop * s;
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    hudBar(p, g);                                               // over the shade
    const Laid laid = lay(p, 41 + int(works_.page));
    p.sheet({x0, y0, x0 + w, y0 + h}, 41);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 34 * s, e = x0 + w - 34 * s;
    auto shut = [this] { works_.open = false, sound::play(sound::Cue::Slide); };
    campaign::Country* k = booksOf(g);
    const std::string title = kPage[works_.page];
    p.title(x, y0 + 40 * s, title, 32), p.emblem(x + p.headWidth(title, 32) + 24 * s, y0 + 29 * s, 12 * s, g.war->nations[g.nation].name);
    button(p, {e - 84 * s, y0 + 16 * s, e, y0 + 41 * s}, "Close", 0, false, shut, kInk, "build:away");
    p.sign(e - 98 * s, y0 + 34 * s, calendar::words(g.war->hour / 24), 14.5f, kFaint, Right);
    p.t.box(x, y0 + 50 * s, e, y0 + 50 * s + l, alpha(kInk, 0.7f));
    if (!k) { withoutBooks(p, g, {x, y0 + 62 * s, e, y0 + h - 18 * s}); return; }
    if (works_.day != g.war->hour / 24 || works_.war != g.wars) worksAnew(g); else worksReckon(g);
    if (works_.page == Production) {
        const float a = p.t.width("Ledger", {13 * s, 0, 0, 0.012f, Text::Sign}), lx = e - 232 * s;
        const Rect r{lx - a - 6 * s, y0 + 18 * s, lx + 6 * s, y0 + 40 * s};
        p.sign(lx, y0 + 34 * s, "Ledger", 13, over(r) ? kBlue : kFaint, Right), p.t.box(lx - a, y0 + 37 * s, lx, y0 + 37 * s + l, alpha(kFaint, 0.6f));
        if (over(r)) hint_ = "All the figures of the economy, as an accountant keeps them";
        hots_.push_back({r, [this, &g] { works_.open = false, g.books = 2, sound::play(sound::Cue::Paper); }, {}, "build:books"});
    }
    tip_ = {};
    const Rect r{x, y0 + 62 * s, e, y0 + h - 18 * s};
    switch (works_.page) {
    case Production: productionPage(p, g, r); break;
    case Recruitment: recruitmentPage(p, g, r); break;
    case Supplies: supplyPage(p, g, r); break;
    default: tradePage(p, g, r);
    }
    drawTip(p);
}
// Whoever leads a country whose ministries keep their own books sees what is true for its troops.
void Ui::withoutBooks(Paint& p, app::Game& g, Rect r) {
    const float s = p.s;
    const std::string land = the(g.war->nations[g.nation].name);
    static const char* const who[] = {"run its factories", "call up its men and raise its divisions", "share out its fuel and shells", "buy and sell for it"};
    const auto lies = g.war->inStore(g.nation);                // a side of a civil war lives out of its depots
    static const char* const what[][4] = {{"No new tanks, guns or aircraft reach its divisions.", "Divisions that are at rest and in supply receive a steady flow of new men.", "Shells and fuel reach the divisions as far as roads and railways can carry.", "What it can ask of other countries stands on Diplomacy."},
        {"Whoever is at rest and in supply gets guns out of the depots: Supply says what lies there.", "Whoever is at rest and in supply gets men out of the depots, and what is left over is raised anew.", "Shells and bread reach the divisions as far as roads and railways can carry.", "What it can ask of other countries stands on Diplomacy."}};
    p.sign(r.x0, r.y0 + 26 * s, "The ministries of " + land + " " + who[works_.page] + ". You command its forces.", 16);
    p.sign(r.x0, r.y0 + 52 * s, what[!lies.empty()][works_.page], 14.5f, kFaint);
    if (works_.page != Supplies) return;
    float y = r.y0 + 98 * s;
    if (!lies.empty()) {
        p.title(r.x0, y, "Our depots", 22), y += 26 * s;
        for (auto& t : lies) { for (auto& q : p.lines(t, 15, 760 * s)) p.sign(r.x0, y, q, 15), y += 21 * s; y += 6 * s; }
    }
}
// A second sheet over the page, for what is needed seldom; it closes with a click beside it. Gives the room under its heading.
Rect Ui::second(Paint& p, Rect page, const char* title, float w, float h) {
    const float s = p.s, l = std::max(1.0f, s), x0 = std::floor((page.x0 + page.x1 - w) / 2), y0 = std::floor(page.y0 + (page.y1 - page.y0 - h) * 0.45f);
    const Rect all{page.x0 - 34 * s, page.y0 - 12 * s, page.x1 + 34 * s, page.y1 + 18 * s};
    tip_ = {}, hint_.clear();
    p.t.box(all.x0, all.y0, all.x1, all.y1, rgb(0x2c2822, 70));
    auto shut = [this] { works_.sheet = 0, sound::play(sound::Cue::Slide); };
    hots_.push_back({all, shut, {}, "second:beside"});
    p.sheet({x0, y0, x0 + w, y0 + h}, 44);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    p.title(x0 + 28 * s, y0 + 36 * s, title, 24), p.t.box(x0 + 28 * s, y0 + 46 * s, x0 + w - 28 * s, y0 + 46 * s + l, alpha(kInk, 0.6f));
    const Rect off{x0 + w - 34 * s, y0 + 8 * s, x0 + w - 8 * s, y0 + 34 * s};
    p.cross((off.x0 + off.x1) / 2, (off.y0 + off.y1) / 2, 4.6f * s, 1.7f * s, over(off) ? kRed : kInk);
    hots_.push_back({off, shut, {}, "second:away"});
    return {x0 + 28 * s, y0 + 58 * s, x0 + w - 28 * s, y0 + h - 22 * s};
}

// Our own models, taken on open ground: tools/pictures/arms. A weapon that has none is shown by another of its kind; what nobody has taken is not shown.
std::string Ui::pictured(const app::Game& g, const std::string& what, int kind) const {
    // By the list and not by the files: a browser has a picture only once somebody has asked for it (src/render/photos.cpp).
    static const std::set<std::string> there = [] { std::set<std::string> l; std::ifstream f(pictureFolder() + "/all.txt"); for (std::string n; std::getline(f, n);) if (!n.empty() && n[0] != '#') l.insert(n); return l; }();
    auto is = [](const std::string& name) { return there.count(name) > 0; };
    std::string land = idOf(*g.war, g.nation), name;
    for (char& c : land) c = char(std::tolower(static_cast<unsigned char>(c)));
    for (const std::string& n : {"arm-" + land + "-" + what, "arm-any-" + what, what}) if (name.empty() && is(n)) name = n;
    if (const campaign::Country* k = booksOf(g); name.empty() && kind >= 0 && k) {
        // Another of its sort, if we have any: no picture of what is not flying or driving yet.
        const auto& all = k->files->data->designs;
        auto take = [&](auto&& fits) { for (size_t i = 0; i < all.size() && name.empty(); ++i) if (fits(all[i].kind) && k->economy.fielded(int(i)) > 0 && is("arm-" + land + "-" + all[i].id)) name = "arm-" + land + "-" + all[i].id; };
        take([&](int o) { return o == kind; });
        for (int i = 0; i < 10 && name.empty(); ++i) if (of(kSorts[i], kind)) take([&](int o) { return of(kSorts[i], o); });
    }
    return name;
}
bool Ui::portrait(Paint& p, const app::Game& g, Rect room, const std::string& what, int kind) {
    const std::string name = pictured(g, what, kind);
    const float s = p.s, high = std::min({room.y1 - room.y0, 236 * s, (room.x1 - room.x0) / 1.5f});
    if (name.empty() || high < 84 * s) return false;
    const Rect r{std::floor(room.x1 - high * 1.5f), std::floor(room.y1 - high), room.x1, room.y1};
    p.t.paper(r.x0, r.y0, r.x1, r.y1, rgb(0xf4eedd), 7 * s, s, 34), photograph(p, r, name, kInk, rgb(0xf4eedd), true);
    return true;
}

// ---- More or less of something ----------------------------------------------------------------------------------
Ui::Lever Ui::leverOf(const std::string& id, const std::string& title, std::vector<std::string> keys, int aim) {
    Lever l;
    l.id = id, l.title = title, l.aim = aim;
    for (auto& k : keys) l.keys.push_back({k, {50, 75, 100, 133, 175}, {}});
    return l;
}
// What a click would do, said at the pointer before it is done: gains in blue, losses in red.
void Ui::tip(Rect at, const std::string& head, const std::vector<app::Paper::Sign>& l, bool known) { tip_ = {at, head, l, known, true}; }
void Ui::drawTip(Paint& p) {
    if (!tip_.on) return;
    const float s = p.s, room = 330 * s, head = p.t.width(tip_.head, {13.5f * s, 0, 0, 0.012f, Text::Sign});
    float wide = head;
    if (!tip_.known) wide = std::max(wide, 60 * s);
    float line = 0;
    for (auto& q : tip_.signs) { const float a = p.t.width(q.text, {12 * s, 0, 0, 0.012f, Text::Sign}) + 17 * s; line = line + a > room ? a : line + a, wide = std::max(wide, line); }
    wide = std::min(std::max(wide, head), std::max(room, head));
    const float high = tip_.signs.empty() ? 16 * s : signs(p, tip_.signs, 0, 0, wide + 2 * s, false, 0, 0, nullptr), w = wide + 24 * s, h = high + 36 * s;
    const float x = std::floor(std::clamp((tip_.at.x0 + tip_.at.x1) / 2 - w / 2, 8 * s, p.v.w - w - 8 * s)), y = std::floor(tip_.at.y1 + h + 8 * s < p.v.h ? tip_.at.y1 + 5 * s : tip_.at.y0 - h - 5 * s);
    p.t.paper(x, y, x + w, y + h, rgb(0xf5edd8), 9 * s, s, 46), p.t.frame(x, y, x + w, y + h, std::max(1.0f, s), alpha(kInk, 0.35f));
    p.sign(x + 12 * s, y + 18 * s, tip_.head, 13.5f);
    if (tip_.signs.empty()) p.sign(x + 12 * s, y + 35 * s, tip_.known ? "Nothing noticeable within a year" : "...", 12.5f, kFaint);
    else signs(p, tip_.signs, x + 12 * s, y + 25 * s, wide + 2 * s, true, 0, 0, nullptr);
}
// Less, five steps with the one that holds, more. small: for a line of a list, the step as a number: 0 as planned, +1, -2. Whoever points at a way is told what it would bring and cost in a year.
void Ui::stepper(Paint& p, app::Game& g, float x, float my, const Lever& v, bool small, const std::string& mark) {
    campaign::Country* k = booksOf(g);
    nation::Economy& eco = k->economy;
    const float s = p.s, l = std::max(1.0f, s);
    if (v.keys.empty()) return;
    const int leans = eco.leaning(v.keys[0].key), at = leans ? std::clamp(leans, 1, 5) - 1 : 2;
    auto put = [keys = v.keys](nation::Economy& c, int step) { for (auto& q : keys) c.lean(q.key, step == 2 ? 0 : step + 1, q.per[size_t(step)], q.value[size_t(step)]); };
    const float nibs = (small ? 20 : 22) * s, one = (small ? 6.6f : 25) * s, wide = (small ? 4.6f : 23) * s, high = (small ? 5.5f : 6.5f) * s;
    for (int i = 0; i < 5; ++i) {
        const Rect r{x + nibs + float(i) * one, my - high, x + nibs + float(i) * one + wide, my + high};
        if (small) break;
        if (i == at) p.t.box(r.x0, r.y0, r.x1, r.y1, at == 2 ? alpha(kInk, 0.6f) : kBlue);
        p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(kInk, i == 2 ? 0.8f : 0.35f));
    }
    if (small) p.sign(x + nibs + 2.5f * one, my + 5 * s, at == 2 ? "0" : say("%+d", at - 2), at == 2 ? 13 : 15, at == 2 ? alpha(kFaint, 0.8f) : at > 2 ? kBlue : kRed, Centre);
    auto go = [this, k, put, &g, id = v.id, words = v.words](int step) { return [this, k, put, step, &g, id, words] { put(k->economy, step), changed(), g.report("economy: " + id + " " + words[size_t(step)]), sound::play(sound::Cue::Pencil); }; };
    const Rect less{x, my - 10.5f * s, x + nibs, my + 10.5f * s}, more{x + nibs + 5 * one, my - 10.5f * s, x + 2 * nibs + 5 * one, my + 10.5f * s};
    nib(p, less, 2, at > 0 ? std::function<void()>(go(at - 1)) : nullptr, mark + "less:" + v.id, "Less");
    nib(p, more, 3, at < 4 ? std::function<void()>(go(at + 1)) : nullptr, mark + "more:" + v.id, "More");
    for (int way : {-1, 1}) if (const int to = at + way; to >= 0 && to < 5 && over(way < 0 ? less : more)) {
        const Trial& t = leverTrial(v, to);
        tip(way < 0 ? less : more, v.title + ": " + v.words[size_t(to)], leverSigns(*k->files->data, t, way > 0 ? v.aim : -1), t.known), hint_.clear();
    }
}
const Ui::Trial& Ui::leverTrial(const Lever& v, int to) { return trial("lever:" + v.id + say(":%d", to), [keys = v.keys, to](nation::Economy& c) { for (auto& q : keys) c.lean(q.key, to == 2 ? 0 : to + 1, q.per[size_t(to)], q.value[size_t(to)]); return -1; }); }
std::vector<app::Paper::Sign> Ui::leverSigns(const nation::Data& d, const Trial& t, int aim) const { return t.known ? balance(d, works_.as, t.then, aim) : Signs{}; }
// The name, the steps, and below them in signs what each way would bring and cost. Gives the height it took.
float Ui::leverRow(Paint& p, app::Game& g, float x, float y, float e, const Lever& v) {
    campaign::Country* k = booksOf(g);
    const nation::Economy& eco = k->economy;
    const float s = p.s;
    if (v.keys.empty()) return 0;
    const int leans = eco.leaning(v.keys[0].key), at = leans ? std::clamp(leans, 1, 5) - 1 : 2;
    p.sign(x, y + 17 * s, fits(p, v.title, 14.5f, e - 180 * s - x - p.t.width(v.words[size_t(at)], {12.5f * s, 0, 0, 0.012f, Text::Sign}) - 10 * s), 14.5f);
    p.sign(e - 180 * s, y + 17 * s, v.words[size_t(at)], 12.5f, at == 2 ? kFaint : kBlue, Right);
    stepper(p, g, e - 169 * s, y + 12 * s, v, false, "");
    float yy = y + 27 * s;
    bool shown = false;
    for (int way : {1, -1}) if (const int to = at + way; to >= 0 && to < 5) {
        const Trial& t = leverTrial(v, to);
        const Signs all = leverSigns(*k->files->data, t, way > 0 ? v.aim : -1);
        if (t.known && all.empty()) continue;
        p.sign(x, yy + 12.5f * s, way > 0 ? "More" : "Less", 12.5f, kFaint);
        if (t.known) yy += signs(p, all, x + 38 * s, yy, e - x - 38 * s, true, 0, 0, nullptr) + 4 * s; else p.sign(x + 38 * s, yy + 12.5f * s, "...", 12.5f, kFaint), yy += 21 * s;
        shown = true;
    }
    if (!shown) p.sign(x, yy + 12 * s, v.idle, 12.5f, kFaint), yy += 18 * s;
    if (!v.note.empty() && over({x, y, e, yy})) hint_ = v.note;
    return yy - y;
}

int64_t harvest(const nation::Economy& e, const std::vector<nation::Month>& course) {
    int64_t n = 0;
    int months = 0;
    for (auto& m : course) if (months < 12) n += m.made[nation::Grain], ++months;
    for (size_t i = e.months().size(); i-- > 0 && months < 12; ++months) n += e.months()[i].made[nation::Grain];
    return months ? n * 12 / months : 0;
}
// How bread will stand before the next harvest is in, thousandths of what people need: the books run on to the end of June, once a day.
int breadAhead(const app::Game& g, const campaign::Country& k, int& year) {
    using namespace nation;
    static struct { const void* war = nullptr; int day = -1, then = 1000, year = 0; } last;
    const Economy& e = k.economy;
    if (last.war != g.war || last.day != e.today()) {
        const Date t = dateOf(e.today());
        last.war = g.war, last.day = e.today(), last.year = t.year + (t.month > 5);
        last.then = foresee(*k.files, e, k.following != 0, dayOf({last.year, 7, 1}) - e.today(), usual(e, k.asked)).ration;
    }
    return year = last.year, last.then;
}

}  // namespace ui
