// Production: what our works make, whether it is enough and which way it goes; more or less of each, with what it costs the others; and at the right the one he looks at, its models, an
// order that goes first, a better one to draw. At the head what holds the works back, and new factories; both open a second sheet (docs/economy.md).
#include "economy.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace ui {
using namespace nation;
const Sort kSorts[] = {
    {"Rifles", Rifle, Rifle, GunShop, false, 10, false, false, "guns"}, {"Machine guns", MachineGun, MachineGun, GunShop, false, 9, false, false, "guns"}, {"Mortars, infantry guns", Mortar, InfantryGun, GunShop, false, 18, false, false, "guns"},
    {"Field guns", FieldGun, SiegeGun, GunShop, false, 1, true, true, "guns"}, {"Anti-tank guns", AntiTank, AntiTank, GunShop, false, 2, true, false, "guns"}, {"Anti-aircraft guns", FlakLight, FlakHeavy, GunShop, false, 3, true, false, "guns"},
    {"Tanks", LightTank, TankHunter, TankShop, true, 0, true, true, "tanks"}, {"Lorries and tractors", Tractor, Truck, TruckShop, true, 4, true, false, "lorries"},
    {"Fighters", Fighter, Heavyfighter, PlaneShop, false, 5, true, true, "aircraft"}, {"Bombers", Bomber, DiveBomber, PlaneShop, false, 6, true, false, "aircraft"},
    {"Shells", kKinds, kKinds, AmmoShop, true, 11, false, true, "shells"}, {"Ships", Submarine, Warship, Shipyard, true, 7, false, false, "ships"}};
const char* const kShopId[kShops] = {"ammo", "guns", "tanks", "trucks", "planes", "ships", "rail", "civil"};
const char* const kShopName[kShops] = {"Shell factories", "Gun factories", "Tank factories", "Lorry factories", "Aircraft factories", "Shipyards", "Railway workshops", "Civilian factories"};
namespace {
constexpr int kAim[kShops] = {11, 1, 0, 4, 5, 7, 8, -1};        // of kGains (economy.cpp)
enum Second { NoSheet, SteelSheet, FactorySheet };
int64_t sum(const int64_t* v, const Sort& q) { int64_t n = 0; for (int i = q.a; i <= q.b && i < kKinds; ++i) n += v[i]; return n / 1000; }
}  // namespace

// What stands between the works and more of everything: the steel, if more is asked for than there is; else what most of them lack.
Ui::Held Ui::heldBack(const Economy& eco) const {
    const Month& last = monthShown(eco);
    const Conference c = conference(eco, eco.policy);
    int64_t asked = 0, floor[kLimits] = {};
    for (auto& o : c.office) asked += o.asks;
    for (int i = 0; i < CivilShop; ++i) floor[last.tightest(Shop(i))] += eco.shopFloor(Shop(i));
    const int by = int(std::max_element(floor, floor + kLimits) - floor);
    if (asked * 100 > c.steel * 103 || by == BySteel) return {"Steel", thousands(c.steel / 1000000 * 1000) + " of " + thousands(asked / 1000000 * 1000) + " tonnes a month", asked ? double(c.steel) / double(asked) : 1};
    static const Mat mats[kLimits] = {kMats, Steel, Copper, Aluminium, Rubber, Explosive, Coal, kMats, Ore, kMats, kMats};
    if (by == ByFloor || by == ByOrders) return {"Nothing", by == ByOrders ? "the factories have no more orders" : "only new factories would make more", 2};
    std::string text = by == ByLabour ? "the factories lack hands" : by == ByRail ? "it cannot carry all that waits" : thousands(eco.stock(mats[by]) / 1000000 * 1000) + " tonnes in store";
    int64_t all = 0;
    for (int i = 0; i < CivilShop; ++i) all += eco.shopFloor(Shop(i));
    return {capital(by == ByRail ? "the railway" : kLimitName[by]), text, all ? 1 - double(floor[by]) / double(all) : 1};
}

void Ui::productionPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    auto& w = works_;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.565f), wide = mid - 22 * s;
    const Month& last = monthShown(eco);

    // ---- The head: what holds us back, and what is being built ----
    const Held held = heldBack(eco);
    float y = r.y0;
    p.sign(r.x0, y + 11 * s, "Holds us back", 12, kFaint);
    const float after = r.x0 + p.sign(r.x0, y + 33 * s, held.what, 19, held.share < 0.995 ? kRed : kInk);
    float tx = after + 16 * s;
    if (held.share <= 1) {
        const Rect bar{tx, y + 20 * s, tx + 150 * s, y + 32 * s};
        p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(std::clamp(held.share, 0.0, 1.0)), bar.y1, held.share < 0.995 ? kRed : alpha(kInk, 0.65f));
        tx = bar.x1 + 14 * s;
    }
    p.sign(tx, y + 32 * s, fits(p, held.text, 14, wide - 124 * s - tx), 14);
    button(p, {wide - 112 * s, y + 12 * s, wide, y + 36 * s}, "Share out steel", 0, false, [this] { works_.sheet = SteelSheet, sound::play(sound::Cue::Paper); }, kInk, "head:steel");
    const float rx = mid + 6 * s;
    std::string more;
    for (auto& q : eco.works()) if (q.kind == Work::Floor && q.done < 0) { const int day = w.as.day(q.id); more = std::string(kShopName[q.what]) + (day < 0 ? "" : ", " + dayWords(day)); break; }
    p.sign(rx, y + 11 * s, "New factories", 12, kFaint);
    p.sign(rx, y + 32 * s, fits(p, more.empty() ? "None are being built" : more, 15, r.x1 - rx - 90 * s), 15, more.empty() ? kInk : kBlue);
    button(p, {r.x1 - 78 * s, y + 12 * s, r.x1, y + 36 * s}, "Build", 0, false, [this] { works_.sheet = FactorySheet, sound::play(sound::Cue::Paper); }, kRed, "head:factories");
    y += 46 * s;
    p.t.box(r.x0, y, r.x1, y + l, alpha(kRule, 0.9f));

    // ---- What is made, a line each ----
    int64_t need[kKinds] = {}, have[kKinds] = {}, store[kKinds] = {}, made[kKinds] = {};
    eco.establishment(need);                                    // what the divisions in the field are to have, those that are being made up, and the squadrons
    for (auto& f : eco.formations()) if (f.stage == Formation::Forming || f.stage == Formation::Refit) if (!(eco.peace() && d.types[size_t(f.type)].wave)) for (int i = 0; i < kKinds; ++i) need[i] += int64_t(d.patterns[size_t(f.pattern)].need[i]) * 1000;
    need[Fighter] = d.get("squadrons_fighters") * 1000, need[Heavyfighter] = d.get("squadrons_heavy_fighters") * 1000, need[Bomber] = d.get("squadrons_bombers") * 1000, need[DiveBomber] = d.get("squadrons_dive_bombers") * 1000;
    for (size_t i = 0; i < d.designs.size(); ++i) { const int q = d.designs[i].kind; have[q] += eco.fielded(int(i)), store[q] += eco.depot(int(i)), made[q] += last.built[i]; }
    int64_t fired = 0, wanted = 0, filled = 0;
    for (int i = 0; i < kShells; ++i) fired += last.fired[i], wanted += last.shellsAsked[i], filled += last.shells[i];
    w.group = std::clamp(w.group, 0, kSortCount - 1);
    auto share = [&](int i) { if (i == kShellSort) return !eco.peace() && wanted > 0 ? double(fired) / double(wanted) : -1.0; const int64_t n = i == kShipSort ? 0 : sum(need, kSorts[i]); return n > 0 ? double(std::min(n, sum(have, kSorts[i]))) / double(n) : -1.0; };
    int worst = -1;
    for (int i = 0; i < kSortCount; ++i) if (const double q = share(i); q >= 0 && q < 0.95 && (worst < 0 || q < share(worst))) worst = i;

    const auto& past = eco.months();
    const int behind = int(std::min<size_t>(past.size(), 4)), shown = std::min(12, behind + 11);
    const float steps = wide - 73 * s, change = steps - 22 * s, bars = change - 172 * s, month = bars - 22 * s, bar0 = r.x0 + 178 * s, bar1 = bar0 + 96 * s;
    p.sign(bar0, y + 18 * s, "of what is needed", 12, kFaint), p.sign(month, y + 18 * s, "a month", 12, kFaint, Right), p.sign(change, y + 18 * s, "in half a year", 12, kFaint, Right), p.sign(wide, y + 18 * s, "less, more", 12, kFaint, Right);
    y += 24 * s;
    const float row = std::min(38 * s, (r.y1 - y - 4 * 7 * s) / float(kSortCount));
    for (int i = 0; i < kSortCount; ++i, y += row) {
        const Sort& q = kSorts[i];
        if (q.apart) y += 3 * s, p.t.box(r.x0, y, wide, y + l, alpha(kRule, 0.6f)), y += 4 * s;
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + row - 1 * s};
        const bool on = w.group == i;
        if (on) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        hots_.push_back({at, [this, i] { works_.group = i, sound::play(sound::Cue::Paper); }, {}, say("make:%d", i + 1)});
        const float ty = y + row / 2 + 5 * s, by = y + row / 2 - 6 * s;
        p.sign(r.x0, ty, q.name, 15.5f, on ? kBlue : kInk);
        if (const double n = share(i); n >= 0) {
            const bool bad = i == worst;
            p.t.box(bar0, by, bar1, by + 12 * s, alpha(kInk, 0.12f)), p.t.box(bar0, by, bar0 + (bar1 - bar0) * float(std::min(1.0, n)), by + 12 * s, bad ? kRed : alpha(kInk, 0.65f));
            p.sign(bar1 + 40 * s, ty, say("%d %%", int(std::floor(n * 100 + 0.001))), 13, bad ? kRed : n >= 1 ? kFaint : kInk, Right);
        }
        if (i == kShipSort) {                                   // the yards keep their own books: yards.cpp
            yardsNow(g, false);
            int slips = 0, quay = 0;
            for (auto& v : yards_.docks.keels) slips += v.state == campaign::Keel::OnSlip, quay += v.state == campaign::Keel::Afloat;
            p.sign(bar0, ty, slips || quay ? say("%d on the slips, %d being fitted out", slips, quay) : "none is being built", 13.5f, slips || quay ? kInk : kFaint);
        } else {
            std::array<double, 12> n{};
            double most = 0;
            for (int m = 0; m < shown; ++m) {
                const int j = std::min(m - behind + 1, Outlook::kMonths - 1);
                if (i == kShellSort) { if (m < behind) for (int v = 0; v < kShells; ++v) n[size_t(m)] += double(past[past.size() - size_t(behind - m)].shells[v]) / 1000; else n[size_t(m)] = double(w.as.shells[j] - w.as.shells[j - 1]) / 1000; }
                else for (size_t v = 0; v < d.designs.size(); ++v) if (of(q, d.designs[v].kind)) n[size_t(m)] += m < behind ? double(past[past.size() - size_t(behind - m)].built[v]) / 1000 : double(w.as.built[j][v] - w.as.built[j - 1][v]) / 1000;       // each holds all that was made until its end
                most = std::max(most, n[size_t(m)]);
            }
            p.sign(month, ty, i == kShellSort ? thousands(filled / 1000000 * 1000) + " t" : about(sum(made, q)), 15, kInk, Right);
            const double now = n[size_t(std::max(0, behind - 1))], then = n[size_t(std::min(shown - 1, std::max(0, behind - 1) + 6))];
            const int by_ = now > 0.5 ? int(std::lround((then / now - 1) * 100)) : 0;
            p.sign(change, ty, now <= 0.5 ? then > 0.5 ? "new" : "" : std::abs(by_) < 3 ? "the same" : by_ > 400 ? say("%d times", int(std::lround(then / now))) : say("%+d %%", by_), 13.5f, std::abs(by_) < 3 ? kFaint : by_ > 0 ? kBlue : kInk, Right);
            const float one = 100 * s / 12, high = row - 13 * s;
            for (int m = 0; m < shown && most > 0; ++m) {
                const float h = std::max(1.5f * s, high * float(n[size_t(m)] / most));
                p.t.box(bars + float(m) * one, y + row - 6 * s - h, bars + float(m + 1) * one - 2 * s, y + row - 6 * s, alpha(kInk, m < behind ? 0.75f : 0.3f));
            }
        }
        if (Lever v = leverFor(g, i); !v.keys.empty()) stepper(p, g, wide - 73 * s, y + row / 2, v, true, "row:");
    }
    productionDetail(p, g, {mid + 6 * s, r.y0 + 56 * s, r.x1, r.y1}, sum(need, kSorts[w.group]), sum(have, kSorts[w.group]), sum(store, kSorts[w.group]), sum(made, kSorts[w.group]));
    p.t.box(mid - 9 * s, r.y0 + 56 * s, mid - 9 * s + l, r.y1, alpha(kInk, 0.2f));
    if (w.sheet == SteelSheet) steelSheet(p, g, r);
    if (w.sheet == FactorySheet) factorySheet(p, g, r);
}

// More or less of one sort: out of its own works where these make several, else with other branches' steel.
Ui::Lever Ui::leverFor(const app::Game& g, int sort) const {
    const campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const Sort& q = kSorts[sort];
    std::vector<std::string> mix;
    if (!q.whole) for (size_t i = 0; i < d.designs.size(); ++i) if (of(q, d.designs[i].kind) && !d.designs[i].abroad && eco.policy.mix[i] > 0) mix.push_back("mix." + d.designs[i].id);
    if (!mix.empty()) return leverOf("mix:" + std::to_string(sort), std::string(q.name) + " instead of others", mix, q.aim);
    const std::string shop = kShopId[q.shop];
    return leverOf("steel:" + shop, std::string("Steel and floor for ") + q.steel, {"steel." + shop, "floor." + shop}, q.aim);
}

// The one he looks at.
void Ui::productionDetail(Paint& p, app::Game& g, Rect r, int64_t n, int64_t h, int64_t st, int64_t m) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const Month& last = monthShown(eco);
    const float s = p.s, l = std::max(1.0f, s), x = r.x0, e = r.x1;
    const Sort& q = kSorts[works_.group];
    float y = r.y0 + 16 * s;
    p.sign(x, y, q.name, 21);
    const std::string shop = kShopId[q.shop];
    if (works_.group == kShipSort) {
        button(p, {e - 100 * s, y - 16 * s, e, y + 8 * s}, "To the yards", 0, false, [this] { works_.open = false, seaPage_ = true, seaTab_ = 4, sound::play(sound::Cue::Paper); }, kBlue, "make:yards");
        y += 22 * s;
        y += leverRow(p, g, x, y, e, leverFor(g, works_.group)) + 8 * s;
        yardsNow(g, true);
        std::vector<std::pair<int, const campaign::Keel*>> next;
        for (size_t i = 0; i < yards_.docks.keels.size() && i < yards_.ahead.size(); ++i) if (yards_.docks.keels[i].state != campaign::Keel::Waits && yards_.ahead[i].done > 0) next.push_back({yards_.ahead[i].done, &yards_.docks.keels[i]});
        std::stable_sort(next.begin(), next.end(), [](auto& a, auto& b) { return a.first < b.first; });
        p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 15 * s;
        p.sign(x, y, next.empty() ? "No ship is under construction." : "Next to be finished", 12, kFaint), y += 4 * s;
        for (size_t i = 0; i < next.size() && i < 9 && y < r.y1 - 20 * s; ++i, y += 24 * s) p.sign(x, y + 16 * s, fits(p, keelName(g, *next[i].second), 14, e - x - 130 * s), 14), p.sign(e, y + 16 * s, dayWords(next[i].first), 13.5f, kInk, Right);
        return;
    }
    y += 19 * s;
    if (works_.group == kShellSort) {
        int64_t fired = 0, wanted = 0;
        for (int i = 0; i < kShells; ++i) fired += last.fired[i], wanted += last.shellsAsked[i];
        p.sign(x, y, !eco.peace() && wanted > 0 ? say("The guns get %d %% of the shells they ask for.", int(fired * 100 / wanted)) : "In peace they go into store.", 13.5f), y += 10 * s;
        y += leverRow(p, g, x, y, e, leverFor(g, works_.group)) + 8 * s;
        p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 15 * s;
        p.sign(x, y, "For", 11.5f, kFaint), p.sign(e, y, "tonnes a month", 11.5f, kFaint, Right), y += 3 * s;
        static const char* const names[kShells] = {"Rifles and mortars", "Field guns", "Heavy guns", "Tanks and anti-tank guns", "Anti-aircraft guns", "Bombs"};
        for (int i = 0; i < kShells; ++i, y += 23 * s) p.sign(x, y + 16 * s, names[i], 14), p.sign(e, y + 16 * s, thousands(last.shells[i] / 1000000 * 1000), 14, kInk, Right);
        button(p, {x, y + 10 * s, x + 168 * s, y + 33 * s}, "How long they last", 0, false, [this] { turnTo(Supplies), works_.good = "shells"; }, kBlue, "make:supply");
        begunRows(p, g, x, y + 48 * s, e, r.y1, false);
        return;
    }
    const std::string say1 = n <= 0 ? "None of our divisions uses them." : h >= n ? "The troops have all they need. " + about(st) + " in store." : "The troops have " + about(h) + " of " + about(n) + "." + (h + st >= n ? " The rest is in store and on its way." : m > 0 ? " At this rate the gap closes in " + say("%d months.", int((n - h - st + m - 1) / m)) : "");
    for (auto& t : p.lines(say1, 13.5f, e - x)) p.sign(x, y, t, 13.5f), y += 17 * s;
    y -= 6 * s;
    const Lever first = leverFor(g, works_.group);
    if (!first.keys.empty()) y += leverRow(p, g, x, y, e, first) + 4 * s;
    if (!q.whole && first.id.starts_with("mix")) y += leverRow(p, g, x, y, e, leverOf("steel:" + shop, std::string("Steel and floor for ") + (q.shop == PlaneShop ? "all aircraft" : "all guns"), {"steel." + shop, "floor." + shop}, q.aim)) + 4 * s;

    // Its models: what is made of each, an order of one that goes before the others, and the change to it.
    std::vector<int> models;
    for (size_t i = 0; i < d.designs.size(); ++i) if (const Design& v = d.designs[i]; of(q, v.kind) && !v.abroad && eco.from(i) <= eco.today() && (eco.policy.mix[i] > 0 || last.built[i] > 0 || eco.from(i) > eco.today() - 730)) models.push_back(int(i));
    std::stable_sort(models.begin(), models.end(), [&](int a, int b) { return last.built[a] > last.built[b]; });
    if (models.size() > 5) models.resize(5);
    p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 4 * s;
    if (models.empty()) { p.sign(x, y + 16 * s, "No factory makes them today.", 13.5f, kFaint), begunRows(p, g, x, y + 34 * s, e, r.y1, false); return; }
    p.sign(e - 86 * s, y + 11 * s, "in service", 11.5f, kFaint, Right), p.sign(e, y + 11 * s, "a month", 11.5f, kFaint, Right), p.sign(x, y + 11 * s, models.size() > 1 ? "Models" : "Model", 11.5f, kFaint), y += 14 * s;
    int& chosen = works_.model.try_emplace(works_.group, models[0]).first->second;
    if (std::find(models.begin(), models.end(), chosen) == models.end()) chosen = models[0];
    for (int i : models) {
        const Rect at{x - 6 * s, y, e + 4 * s, y + 21 * s};
        if (i == chosen) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.1f)); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.05f));
        p.sign(x, y + 15.5f * s, fits(p, d.designs[size_t(i)].name, 14, e - 170 * s - x), 14, i == chosen ? kBlue : kInk);
        p.sign(e - 86 * s, y + 15.5f * s, about((eco.depot(i) + eco.fielded(i)) / 1000), 13.5f, kInk, Right), p.sign(e, y + 15.5f * s, about(last.built[i] / 1000), 13.5f, kInk, Right);
        hots_.push_back({at, [this, i, group = works_.group] { works_.model[group] = i, sound::play(sound::Cue::Paper); }, {}, "model:" + d.designs[size_t(i)].id});
        y += 22 * s;
    }
    y += 7 * s;
    // To make this one instead of the others of its sort in the same works; and another one like it, drawn up by himself: arsenal.cpp.
    float bx = x;
    std::vector<std::string> others;
    int64_t all = 0;
    const std::string id = "mix." + d.designs[size_t(chosen)].id;
    for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].shop == q.shop && d.designs[i].kind == d.designs[size_t(chosen)].kind && eco.policy.mix[i] > 0) { all += eco.policy.mix[i]; if (int(i) != chosen) others.push_back("mix." + d.designs[i].id); }
    if (!others.empty()) {
        const Rect at{bx, y, bx + 118 * s, y + 23 * s};
        button(p, at, "Make only this", 0, false, [this, k, others, id, all, &g] { for (auto& o : others) k->economy.lean(o, 1, 0, 0); k->economy.lean(id, 5, 0, all); changed(), g.report("economy: only " + id), sound::play(sound::Cue::Stamp); }, kRed, "change:go");
        if (over(at)) {
            const Trial& t = trial("change:" + id, [others, id, all](Economy& c) { for (auto& o : others) c.lean(o, 1, 0, 0); c.lean(id, 5, 0, all); return -1; });
            Signs l_;
            if (t.known) {
                int64_t mine = (t.then.built[11][chosen] - works_.as.built[11][chosen]) / 1000, rest = 0;
                for (size_t i = 0; i < d.designs.size(); ++i) if (int(i) != chosen && d.designs[i].kind == d.designs[size_t(chosen)].kind) rest += t.then.built[11][i] - works_.as.built[11][i];
                l_.push_back({(mine >= 0 ? "+" : "-") + about(std::llabs(mine)) + " in a year", "", "", mine >= 0}), l_.push_back({(rest > 0 ? "+" : "-") + about(std::llabs(rest / 1000)) + " of the others", "", "", rest > 0}), l_.push_back({"two idle months while the factories are refitted", "", "", false});
            }
            tip(at, "Only " + d.designs[size_t(chosen)].name, l_, t.known);
        }
        bx = at.x1 + 8 * s;
    } else if (eco.leaning(id) == 5) {
        button(p, {bx, y, bx + 118 * s, y + 23 * s}, "As planned", 0, false, [this, k, kind = d.designs[size_t(chosen)].kind] { for (auto& v : k->files->data->designs) if (v.kind == kind) k->economy.lean("mix." + v.id, 0, 0); changed(), sound::play(sound::Cue::Pencil); }, kInk, "change:back");
        bx += 126 * s;
    }
    if (g.war->drafting && g.war->lab && g.war->science[g.nation] && (q.shop == TankShop || q.shop == PlaneShop)) {
        const std::string& his = d.designs[size_t(chosen)].id, land = g.war->lab.data->countries[size_t(g.war->science[g.nation] - 1)].id;
        const arsenal::Hull* hull = nullptr;
        const arsenal::Frame* frame = nullptr;
        for (auto& o : g.war->drafting->hulls) if (!hull && o.nation == land && o.design == his) hull = &o;
        for (auto& o : g.war->drafting->frames) if (!frame && o.nation == land && o.design == his) frame = &o;
        if (hull || frame) button(p, {bx, y, bx + 148 * s, y + 23 * s}, "Design a better one", 0, false, [this, &g, hull, frame] { works_.open = false, draftOpen(g, hull ? 0 : 1); if (hull) draft_.tank = arsenal::usual(*g.war->drafting, *hull); else draft_.plane = arsenal::usual(*frame); if (!draft_.own) draft_.name.clear(); }, kBlue, "model:draft"), bx += 156 * s;
    }
    if (bx > x) y += 34 * s;
    if (q.order) {
        p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 5 * s;
        Work v;
        v.kind = Work::Pieces, v.what = chosen;
        const int64_t month = std::max<int64_t>(last.built[chosen] / 1000, m / 8);
        v.amount = std::max<int64_t>(nice(double(month) * 4), q.shop == TruckShop ? 2000 : 100) * 1000;
        y += orderRow(p, g, x, y, e, "arms", v, "Order") + 6 * s;
    }
    begunRows(p, g, x, y, e, r.y1, false);
}

// ---- Second sheets ------------------------------------------------------------------------------------------------
// Where the steel goes, and with it the floor of the factories: a line for every use, more or less of each.
void Ui::steelSheet(Paint& p, app::Game& g, Rect page) {
    const Economy& eco = booksOf(g)->economy;
    const float s = p.s;
    const Rect r = second(p, page, "Who gets the steel", 640 * s, 474 * s);
    const Conference c = conference(eco, eco.policy);
    int64_t asked = 0, steel = 0, top = 1;
    for (auto& o : c.office) asked += o.asks;
    p.sign(r.x1, r.y0 - 20 * s, thousands(c.steel / 1000000 * 1000) + " tonnes a month, " + thousands(asked / 1000000 * 1000) + " asked for", 13.5f, kFaint, Right);
    for (int i = 0; i < kUses; ++i) steel += eco.policy.steel[i], top = std::max<int64_t>(top, eco.policy.steel[i]);
    static const char* const names[kUses] = {"Shells", "Guns", "Tanks", "Lorries", "Aircraft", "Shipyards", "Railway", "Homes and trades", "New buildings", "Sold abroad"};
    float y = r.y0 + 2 * s;
    for (int i = 0; i < kUses; ++i, y += 32 * s) {
        const Rect at{r.x0 - 8 * s, y, r.x1 + 8 * s, y + 31 * s};
        if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.06f));
        p.sign(r.x0, y + 20 * s, names[i], 15);
        const Rect bar{r.x0 + 140 * s, y + 9 * s, r.x1 - 150 * s, y + 21 * s};
        p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(double(eco.policy.steel[i]) / double(top)), bar.y1, alpha(kInk, 0.6f));
        p.sign(r.x1 - 98 * s, y + 20 * s, say("%d %%", int(std::lround(double(eco.policy.steel[i]) * 100 / double(std::max<int64_t>(1, steel))))), 14, kInk, Right);
        if (i < kShops) stepper(p, g, r.x1 - 73 * s, y + 15 * s, leverOf(std::string("steel:") + kShopId[i], std::string("Steel and floor: ") + names[i], {std::string("steel.") + kShopId[i], std::string("floor.") + kShopId[i]}, kAim[i]), true, "use:");
    }
    y += 6 * s, p.t.box(r.x0, y, r.x1, y + std::max(1.0f, s), alpha(kRule, 0.9f)), y += 4 * s;
    if (!eco.peace()) leverRow(p, g, r.x0, y, r.x1, leverOf("comb", "Workers moved from shops to arms factories", {"comb"}, 16));
}

// A tenth more floor for one shop; what holds each of them back says whether that would help.
void Ui::factorySheet(Paint& p, app::Game& g, Rect page) {
    const Economy& eco = booksOf(g)->economy;
    const Month& last = monthShown(eco);
    const float s = p.s, l = std::max(1.0f, s);
    const Rect r = second(p, page, "New factories", 860 * s, 432 * s);
    const float mid = r.x0 + (r.x1 - r.x0) * 0.56f, wide = mid - 20 * s;
    int64_t most = 1, all = 0;
    for (int i = 0; i < kShops; ++i) most = std::max(most, i == CivilShop ? 1 : eco.shopFloor(Shop(i))), all += eco.shopFloor(Shop(i));
    p.sign(r.x0 + 142 * s, r.y0 + 8 * s, "size", 12, kFaint), p.sign(wide, r.y0 + 8 * s, "held back by", 12, kFaint, Right);
    works_.shop = std::clamp(works_.shop, 0, kShops - 1);
    float y = r.y0 + 14 * s;
    for (int i = 0; i < kShops; ++i, y += 34 * s) {
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + 33 * s};
        if (works_.shop == i) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        p.sign(r.x0, y + 21 * s, kShopName[i], 15, works_.shop == i ? kBlue : kInk);
        const Rect bar{r.x0 + 142 * s, y + 10 * s, r.x0 + 282 * s, y + 22 * s};
        const float len = (bar.x1 - bar.x0) * float(std::min(1.0, double(eco.shopFloor(Shop(i))) / double(most))), hurt = len * float(eco.bombed(Shop(i))) / 1000;
        p.t.box(bar.x0, bar.y0, bar.x0 + len, bar.y1, alpha(kInk, 0.6f));
        if (hurt > 0) p.t.box(bar.x0 + len - hurt, bar.y0, bar.x0 + len, bar.y1, kRed);
        const Limit by = last.tightest(Shop(i));
        p.sign(wide, y + 21 * s, by == ByFloor ? "their size" : by == ByOrders ? "no orders" : kLimitName[by], 13.5f, by == ByFloor ? kBlue : kInk, Right);
        hots_.push_back({at, [this, i] { works_.shop = i, sound::play(sound::Cue::Paper); }, {}, say("shop:%d", i + 1)});
    }
    // What the bombers have done, to works and plants together.
    std::string hurt;
    static const char* const plant[kPlants] = {"coal mines", "ore mines", "steelworks", "synthetic oil plants", "refineries", "rubber plants", "smelters", "powder factories"};
    for (int i = 0; i < kShops; ++i) if (const int n = eco.bombed(Shop(i)) / 10) { std::string t = kShopName[i]; t[0] = char(std::tolower(t[0])); hurt += (hurt.empty() ? "" : ", ") + t + say(" %d %%", n); }
    for (int i = 0; i < kPlants; ++i) if (const int n = eco.bombed(Plant(i)) / 10) hurt += (hurt.empty() ? "" : ", ") + std::string(plant[i]) + say(" %d %%", n);
    y += 14 * s;
    if (!hurt.empty()) for (auto& t : p.lines("Bombed: " + hurt + say(". %d %% of it is repaired every day.", std::max(1, int(eco.data->get("bomb_repair") / 10))), 12.5f, wide - r.x0)) p.sign(r.x0, y, t, 12.5f, kRed), y += 16 * s;
    p.t.box(mid - 4 * s, r.y0, mid - 4 * s + l, r.y1, alpha(kInk, 0.2f));
    const float x = mid + 14 * s, e = r.x1;
    const Shop shop = Shop(works_.shop);
    const Limit by = last.tightest(shop);
    y = r.y0 + 18 * s;
    p.sign(x, y, kShopName[shop], 20), y += 20 * s;
    const double part = double(eco.shopFloor(shop)) * 100 / double(std::max<int64_t>(1, all));
    p.sign(x, y, part < 1 ? "Less than 1 % of our metal industry" : say("%d %% of our metal industry", int(std::lround(part))), 13.5f, kFaint), y += 24 * s;
    for (auto& t : p.lines(by == ByFloor ? "They work at full capacity: larger ones would make more." : by == ByOrders ? "They have no more orders." : std::string("They lack ") + kLimitName[by] + ". Larger ones would not help today.", 14, e - x)) p.sign(x, y, t, 14, by == ByFloor ? kBlue : kInk), y += 18 * s;
    y += 6 * s;
    if (shop != CivilShop && shop != Shipyard && shop != RailShop && eco.shopFloor(shop) > 0) {
        Work v;
        v.kind = Work::Floor, v.what = shop, v.amount = eco.shopFloor(shop) / 10;
        orderRow(p, g, x, y, e, "floor", v, "Build");
    } else p.sign(x, y + 14 * s, shop == CivilShop ? "Civilian factories are not enlarged by order." : "Their size follows the plan.", 13.5f, kFaint);
}
}  // namespace ui
