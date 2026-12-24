// Equipment, manpower, supplies and works: four pages of the economy (economy.cpp). Little of each: what there is, what is lacking, and what he can do about it with its price.
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace ui {
using namespace nation;
namespace {
std::string about(int64_t n) { const int64_t u = n >= 20000 ? 1000 : n >= 2000 ? 100 : n >= 200 ? 10 : 1; return thousands((n + u / 2) / u * u); }
std::string millions(int64_t n) { return n >= 1000000 ? say("%.1f million", double(n) / 1e6) : about(n); }
int64_t nice(double v) { const double p = std::pow(10.0, std::floor(std::log10(std::max(v, 1.0)))), f = v / p; return int64_t(std::llround((f < 1.4 ? 1 : f < 3.2 ? 2 : f < 7 ? 5 : 10) * p)); }

// The sorts of weapons as he looks at them. shop: whose steel; whole: they are all that shop makes, so there is nothing to shift within it. aim: the line of kGains (economy.cpp).
struct Sort { const char* head; const char* name; const char* one; Kind a, b; Shop shop; bool whole; int aim; bool order; };
const Sort kSorts[] = {
    {"Infantry", "Rifles", "rifle", Rifle, Rifle, GunShop, false, 10, false}, {"", "Machine guns", "machine gun", MachineGun, MachineGun, GunShop, false, 9, false}, {"", "Mortars, infantry guns", "mortar", Mortar, InfantryGun, GunShop, false, 18, false},
    {"Guns", "Field guns", "field gun", FieldGun, SiegeGun, GunShop, false, 1, true}, {"", "Anti-tank guns", "anti-tank gun", AntiTank, AntiTank, GunShop, false, 2, true}, {"", "Anti-aircraft guns", "anti-aircraft gun", FlakLight, FlakHeavy, GunShop, false, 3, true},
    {"Vehicles", "Tanks", "tank", LightTank, TankHunter, TankShop, true, 0, true}, {"", "Lorries and tractors", "lorry", Tractor, Truck, TruckShop, true, 4, true},
    {"Aircraft", "Fighters", "fighter", Fighter, Heavyfighter, PlaneShop, false, 5, true}, {"", "Bombers", "bomber", Bomber, DiveBomber, PlaneShop, false, 6, true}};
constexpr int kSortCount = int(std::size(kSorts));
bool of(const Sort& s, int kind) { return kind >= s.a && kind <= s.b; }
const char* const kShopId[] = {"ammo", "guns", "tanks", "trucks", "planes", "ships", "rail", "civil"};
}  // namespace

// What the works make: on the overview, so that it says something also while nothing has been begun. A bar for each month: the last ones in ink, those to come,
// as the works stand, pale.
void Ui::worksMake(Paint& p, app::Game& g, Rect r) {
    const campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const float s = p.s, l = std::max(1.0f, s);
    if (r.y1 - r.y0 < 150 * s) return;
    const auto& past = eco.months();
    const int behind = int(std::min<size_t>(past.size(), 6)), shown = std::min(12, behind + 11);        // the look ahead ends within its twelfth month
    p.title(r.x0, r.y0 + 16 * s, "What the works make", 22);
    p.t.box(r.x0, r.y0 + 26 * s, r.x1, r.y0 + 26 * s + l, alpha(kInk, 0.35f));
    const float bars = r.x1 - 118 * s, change = bars - 26 * s, month = change - 112 * s, step = std::min(27 * s, (r.y1 - r.y0 - 48 * s) / float(kSortCount));
    p.sign(month, r.y0 + 41 * s, "a month", 12, kFaint, Right), p.sign(change, r.y0 + 41 * s, "in half a year", 12, kFaint, Right), p.sign(r.x1, r.y0 + 41 * s, behind ? "months past and to come" : "the months to come", 12, kFaint, Right);
    float y = r.y0 + 46 * s;
    for (int i = 0; i < kSortCount; ++i, y += step) {
        const Sort& q = kSorts[i];
        std::array<double, 12> n{};
        double most = 0;
        for (int m = 0; m < shown; ++m) {
            for (size_t v = 0; v < d.designs.size(); ++v) if (of(q, d.designs[v].kind)) {
                if (m < behind) n[size_t(m)] += double(past[past.size() - size_t(behind - m)].built[v]) / 1000;
                else { const int j = std::min(m - behind + 1, Outlook::kMonths - 1); n[size_t(m)] += double(works_.as.built[j][v] - works_.as.built[j - 1][v]) / 1000; }       // each holds all that was made until its end
            }
            most = std::max(most, n[size_t(m)]);
        }
        const Rect at{r.x0 - 8 * s, y, r.x1 + 4 * s, y + step};
        if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f)), hint_ = "To the page Equipment";
        const double now = n[size_t(std::max(0, behind - 1))], then = n[size_t(std::min(shown - 1, std::max(0, behind - 1) + 6))];
        const float ty = y + step / 2 + 5 * s;
        p.sign(r.x0, ty, q.name, 14.5f), p.sign(month, ty, about(int64_t(now + 0.5)), 14.5f, kInk, Right);
        const int more = now > 0.5 ? int(std::lround((then / now - 1) * 100)) : 0;
        p.sign(change, ty, now <= 0.5 && then > 0.5 ? "new" : std::abs(more) < 3 ? "the same" : say("%+d %%", more), 14, std::abs(more) < 3 ? kFaint : more > 0 ? kWell : kRed, Right);
        const float wide = (r.x1 - bars) / 12, high = step - 9 * s;
        for (int m = 0; m < shown && most > 0; ++m) {
            const float h = std::max(1.5f * s, high * float(n[size_t(m)] / most));
            p.t.box(bars + float(m) * wide, y + step - 4 * s - h, bars + float(m + 1) * wide - 2 * s, y + step - 4 * s, alpha(kInk, m < behind ? 0.75f : 0.26f));
        }
        p.t.box(r.x0, y + step - l, r.x1, y + step, alpha(kRule, 0.6f));
        hots_.push_back({at, [this, i] { works_.group = i, turnTo(Equipment); }, {}, say("makes:%d", i + 1)});
    }
}

// ---- Equipment ---------------------------------------------------------------------------------------------------
void Ui::equipmentPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.49f), wide = mid - 24 * s;
    const Month* last = eco.months().empty() ? nullptr : &eco.months().back();
    // Needed: what the divisions in the field are to have, those that are being made up, and the squadrons.
    int64_t need[kKinds] = {}, have[kKinds] = {}, store[kKinds] = {}, made[kKinds] = {};
    eco.establishment(need);
    for (auto& f : eco.formations()) if (f.stage == Formation::Forming || f.stage == Formation::Refit) if (!(eco.peace() && d.types[size_t(f.type)].wave)) for (int i = 0; i < kKinds; ++i) need[i] += int64_t(d.patterns[size_t(f.pattern)].need[i]) * 1000;
    need[Fighter] = d.get("squadrons_fighters") * 1000, need[Heavyfighter] = d.get("squadrons_heavy_fighters") * 1000, need[Bomber] = d.get("squadrons_bombers") * 1000, need[DiveBomber] = d.get("squadrons_dive_bombers") * 1000;
    for (size_t i = 0; i < d.designs.size(); ++i) { const int q = d.designs[i].kind; have[q] += eco.fielded(int(i)), store[q] += eco.depot(int(i)), made[q] += last ? last->built[i] : 0; }
    auto sum = [&](const int64_t* v, const Sort& q) { int64_t n = 0; for (int i = q.a; i <= q.b; ++i) n += v[i]; return n / 1000; };
    works_.group = std::clamp(works_.group, 0, kSortCount - 1);

    p.sign(r.x0 + 330 * s, r.y0 + 10 * s, "with the troops", 12, kFaint, Right), p.sign(r.x0 + 420 * s, r.y0 + 10 * s, "in store", 12, kFaint, Right), p.sign(wide, r.y0 + 10 * s, "a month", 12, kFaint, Right);
    float y = r.y0 + 16 * s;
    for (int i = 0; i < kSortCount; ++i) {
        const Sort& q = kSorts[i];
        if (q.head[0]) y += 15 * s, p.sign(r.x0, y + 3 * s, q.head, 12, kFaint), p.t.box(r.x0 + 70 * s, y - 1 * s, wide, y - 1 * s + l, alpha(kRule, 0.8f)), y += 8 * s;
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + 38 * s};
        if (works_.group == i) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        const int64_t n = sum(need, q), h = sum(have, q);
        const double share = n > 0 ? std::min(1.0, double(h) / double(n)) : 1;
        const bool bad = share < 0.85;
        p.sign(r.x0, y + 24 * s, q.name, 15, works_.group == i ? kBlue : kInk);
        const Rect bar{r.x0 + 210 * s, y + 13 * s, r.x0 + 330 * s, y + 25 * s};
        p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(share), bar.y1, bad ? kRed : alpha(kInk, 0.65f));
        p.sign(r.x0 + 420 * s, y + 24 * s, about(sum(store, q)), 14, kInk, Right), p.sign(wide, y + 24 * s, last ? about(sum(made, q)) : "-", 14, kInk, Right);
        hots_.push_back({at, [this, i] { works_.group = i, sound::play(sound::Cue::Paper); }, {}, say("equip:%d", i + 1)});
        y += 39 * s;
    }

    // The one he looks at.
    p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
    const Sort& q = kSorts[works_.group];
    const float x = mid + 6 * s, e = r.x1;
    const int64_t n = sum(need, q), h = sum(have, q), st = sum(store, q), m = last ? sum(made, q) : 0;
    y = r.y0 + 18 * s;
    p.sign(x, y, q.name, 20);
    y += 20 * s;
    const std::string say1 = n <= 0 ? "None of our divisions uses them." : h >= n ? "The troops have all they need." : "The troops have " + about(h) + " of " + about(n) + "." + (h + st >= n ? " The rest is in store and on its way." : m > 0 ? " At this rate the gap closes in " + say("%d months.", int((n - h - st + m - 1) / m)) : "");
    for (auto& t : p.lines(say1, 13, e - x)) p.sign(x, y, t, 13), y += 17 * s;
    y += 6 * s;
    std::vector<std::string> mix;
    for (size_t i = 0; i < d.designs.size(); ++i) if (of(q, d.designs[i].kind) && !d.designs[i].abroad && eco.policy.mix[i] > 0) mix.push_back("mix." + d.designs[i].id);
    const std::string shop = kShopId[q.shop];
    if (!q.whole && !mix.empty()) y += leverRow(p, g, x, y, e, leverOf("mix:" + std::to_string(works_.group), q.shop == PlaneShop ? "What the aircraft factories build" : "What the gun factories make", mix, q.aim)) + 6 * s;
    y += leverRow(p, g, x, y, e, leverOf("steel:" + shop, std::string("Steel and factory space for ") + (q.shop == GunShop ? "guns" : q.shop == TankShop ? "tanks" : q.shop == TruckShop ? "lorries" : "aircraft"), {"steel." + shop, "floor." + shop}, q.aim)) + 8 * s;

    // Its models: what is made of each, an order of one that goes before the others, and the change to it.
    std::vector<int> models;
    for (size_t i = 0; i < d.designs.size(); ++i) if (const Design& v = d.designs[i]; of(q, v.kind) && !v.abroad && eco.from(i) <= eco.today() && (eco.policy.mix[i] > 0 || (last && last->built[i] > 0) || eco.from(i) > eco.today() - 730)) models.push_back(int(i));
    std::stable_sort(models.begin(), models.end(), [&](int a, int b) { return (last ? last->built[a] : 0) > (last ? last->built[b] : 0); });
    if (models.size() > 5) models.resize(5);
    if (models.empty()) { p.sign(x, y + 14 * s, "No factory makes them today.", 13, kFaint); return; }
    p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 4 * s;
    p.sign(e - 86 * s, y + 11 * s, "in service", 11.5f, kFaint, Right), p.sign(e, y + 11 * s, "a month", 11.5f, kFaint, Right), p.sign(x, y + 11 * s, models.size() > 1 ? "Models: choose one" : "Model", 11.5f, kFaint), y += 14 * s;
    int& chosen = works_.model.try_emplace(works_.group, models[0]).first->second;
    if (std::find(models.begin(), models.end(), chosen) == models.end()) chosen = models[0];
    for (int i : models) {
        const Rect at{x - 6 * s, y, e + 4 * s, y + 21 * s};
        if (i == chosen) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.1f)); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.05f));
        p.sign(x, y + 15 * s, fits(p, d.designs[size_t(i)].name, 13.5f, e - 170 * s - x), 13.5f, i == chosen ? kBlue : kInk);
        p.sign(e - 86 * s, y + 15 * s, about((eco.depot(i) + eco.fielded(i)) / 1000), 13, kInk, Right), p.sign(e, y + 15 * s, last ? about(last->built[i] / 1000) : "-", 13, kInk, Right);
        hots_.push_back({at, [this, i, group = works_.group] { works_.model[group] = i, sound::play(sound::Cue::Paper); }, {}, "model:" + d.designs[size_t(i)].id});
        y += 22 * s;
    }
    y += 6 * s;
    // Another one like it, drawn up by himself: arsenal.cpp.
    if (g.war->drafting && g.war->lab && g.war->science[g.nation] && (q.shop == TankShop || q.shop == PlaneShop)) {
        const std::string& id = d.designs[size_t(chosen)].id, land = g.war->lab.data->countries[size_t(g.war->science[g.nation] - 1)].id;
        const arsenal::Hull* hull = nullptr;
        const arsenal::Frame* frame = nullptr;
        for (auto& o : g.war->drafting->hulls) if (!hull && o.nation == land && o.design == id) hull = &o;
        for (auto& o : g.war->drafting->frames) if (!frame && o.nation == land && o.design == id) frame = &o;
        if (hull || frame) {
            const Rect at{x, y, x + 168 * s, y + 22 * s};
            button(p, at, "Design a better one", 0, false, [this, &g, hull, frame] { works_.open = false, draftOpen(g, hull ? 0 : 1); if (hull) draft_.tank = arsenal::usual(*g.war->drafting, *hull); else draft_.plane = arsenal::usual(*frame); if (!draft_.own) draft_.name.clear(); }, kBlue, "model:draft");
            y += 28 * s;
        }
    }
    if (q.order) {
        Work w;
        w.kind = Work::Pieces, w.what = chosen;
        const int64_t month = std::max<int64_t>(last ? last->built[chosen] / 1000 : 0, m / 8);
        w.amount = std::max<int64_t>(nice(double(month) * 4), q.shop == TruckShop ? 2000 : 100) * 1000;
        y += orderRow(p, g, x, y, e, "arms", w, "Order") + 4 * s;
    }
    // To make this one instead of the others of its sort in the same works.
    std::vector<std::pair<std::string, int>> others;
    int64_t all = 0;
    for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].shop == q.shop && d.designs[i].kind == d.designs[size_t(chosen)].kind && eco.policy.mix[i] > 0) { all += eco.policy.mix[i]; if (int(i) != chosen) others.push_back({"mix." + d.designs[i].id, 0}); }
    if (!others.empty() && y < r.y1 - 40 * s) {
        const std::string id = "mix." + d.designs[size_t(chosen)].id;
        const Trial& t = trial("change:" + id, [others, id, all](Economy& c) { for (auto& o : others) c.lean(o.first, 1, 0, 0); c.lean(id, 5, 0, all); return -1; });
        std::string text = "...";
        if (t.known) {
            int64_t mine = t.then.built[11][chosen] - works_.as.built[11][chosen], rest = 0;
            for (size_t i = 0; i < d.designs.size(); ++i) if (int(i) != chosen && d.designs[i].kind == d.designs[size_t(chosen)].kind) rest += t.then.built[11][i] - works_.as.built[11][i];
            text = "In a year " + about(std::llabs(mine / 1000)) + (mine >= 0 ? " more of it, " : " fewer of it, ") + about(std::llabs(rest / 1000)) + (rest <= 0 ? " fewer of the others. " : " more of the others. ") + "The factories have to be refitted first: two idle months.";
        }
        const Rect go{e - 104 * s, y, e, y + 22 * s};
        button(p, go, "Make only this", 0, false, [this, k, others, id, all, &g] { for (auto& o : others) k->economy.lean(o.first, 1, 0, 0); k->economy.lean(id, 5, 0, all); changed(), g.report("economy: only " + id), sound::play(sound::Cue::Stamp); }, kRed, "change:go");
        float ty = y + 14 * s;
        for (auto& w : p.lines(text, 12, go.x0 - x - 10 * s)) p.sign(x, ty, w, 12, kInk), ty += 15 * s;
        y = std::max(ty, go.y1 + 8 * s);
    } else if (eco.leaning("mix." + d.designs[size_t(chosen)].id) == 5 && y < r.y1 - 26 * s) {
        p.sign(x, y + 14 * s, "By your order the factories make only this one.", 12.5f, kBlue);
        button(p, {e - 104 * s, y, e, y + 22 * s}, "As planned", 0, false, [this, k, kind = d.designs[size_t(chosen)].kind] { for (auto& v : k->files->data->designs) if (v.kind == kind) k->economy.lean("mix." + v.id, 0, 0); changed(), sound::play(sound::Cue::Pencil); }, kInk, "change:back");
    }
}

// ---- Manpower ----------------------------------------------------------------------------------------------------
void Ui::manpowerPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const float s = p.s, l = std::max(1.0f, s);
    const Month now = eco.now();
    const Date t = dateOf(eco.today());
    const bool peace = eco.peace();
    int64_t dead = now.dead, all[kPools] = {}, whole = 0, forces = 0;
    for (auto& m : eco.months()) dead += m.dead;
    for (int i = 0; i < kPools; ++i) whole += all[i] = now.men[i] + now.women[i];
    for (int i = 0; i < kServices; ++i) forces += eco.strength(Service(i));
    // Six figures he should know, in one row.
    struct Box { std::string number, what; bool bad = false; };
    std::vector<Box> top;
    top.push_back({about(eco.trained()), now.lacking > eco.trained() ? "trained and available. The divisions lack " + about(now.lacking) : "trained and available", now.lacking > eco.trained()});
    if (peace) top.push_back({about((eco.policy.callup[Army] + eco.policy.callup[Air] + eco.policy.callup[Navy]) * 12), d.get("volunteers", 0) ? "enlist in a year" : "are called up each October"});
    else top.push_back({about(eco.inTraining()), "are being trained"});
    if (peace) top.push_back({millions(eco.reserve()), "trained reservists at home"});
    else top.push_back({about(eco.inHospital()), "wounded who will return to duty"});
    if (dead > 0) top.push_back({about(dead), "dead, missing or taken prisoner", true});
    const int turn = t.year - 20;                               // twenty this year
    top.push_back({about(eco.civilians(turn)), "turn twenty this year and have not been called up yet"});
    top.push_back({millions(eco.strength(Army)), "with the army"});
    const float bw = (r.x1 - r.x0) / float(top.size());
    for (size_t i = 0; i < top.size(); ++i) {
        const float x = r.x0 + bw * float(i);
        if (i) p.t.box(x - 10 * s, r.y0 + 4 * s, x - 10 * s + l, r.y0 + 58 * s, alpha(kRule, 0.9f));
        p.sign(x, r.y0 + 26 * s, top[i].number, 23, top[i].bad ? kRed : kInk);
        float y = r.y0 + 42 * s;
        for (auto& w : p.lines(top[i].what, 11.5f, bw - 20 * s)) p.sign(x, y, w, 11.5f, kFaint), y += 13 * s;
    }
    // Where our people work, one bar.
    float y = r.y0 + 84 * s;
    p.sign(r.x0, y, "Where our people work and serve", 15);
    y += 9 * s;
    struct Part { const char* name; int64_t n; uint32_t c; };
    const Part parts[] = {{"Farms", all[Farm], rgb(0x8a9a5b)}, {"Mines and steel", all[nation::Base], rgb(0x6d6a66)}, {"Arms factories", all[Arms], rgb(0xa8743d)}, {"Building", all[Build], rgb(0xb7a27a)}, {"Railways", all[Transport], rgb(0x7f8fa3)}, {"Shops, offices, other trades", all[Civil], rgb(0xcbb98f)}, {"Forces", forces, kBlue}};
    whole += forces;
    float x = r.x0;
    for (auto& q : parts) {
        const float w = (r.x1 - r.x0) * float(double(q.n) / double(std::max<int64_t>(1, whole)));
        const Rect at{x, y, x + w, y + 20 * s};
        p.t.box(at.x0, at.y0, at.x1 - l, at.y1, q.c);
        if (over(at)) hint_ = std::string(q.name) + ": " + millions(q.n);
        hots_.push_back({at, {}, {}, ""});
        std::string name = q.name;
        if (p.t.width(name, {11.5f * s, 0, 0, 0.012f, Text::Sign}) > w - 6 * s) name = name.substr(0, name.find(' '));
        if (w > 34 * s) p.sign(x + 2 * s, y + 33 * s, name, 11.5f, kInk), p.sign(x + 2 * s, y + 46 * s, fits(p, say("%.1f m", double(q.n) / 1e6), 11.5f, w), 11.5f, kFaint);
        x += w;
    }
    y += 66 * s;

    // What he can do.
    p.title(r.x0, y + 6 * s, "What we can do", 22), y += 18 * s;
    std::vector<Lever> can;
    if (peace) {
        can.push_back(leverOf("callup", d.get("volunteers", 0) ? "Recruits for the army" : "Called up each October", {"callup.army"}, 13));
        Lever term;
        term.id = "term", term.title = "Length of service", term.aim = 13;
        const int64_t plan = eco.dial("term").second;
        term.keys = {{"term", {0, 0, 100, 0, 0}, {std::max<int64_t>(6, plan - 6), std::max<int64_t>(6, plan - 3), plan, std::min<int64_t>(36, plan + 6), std::min<int64_t>(36, plan + 12)}}};
        static std::string words[5];                            // the words of a lever are pointers: these live on
        for (int i = 0; i < 5; ++i) words[i] = say("%d months", int(term.keys[0].value[size_t(i)])), term.words[size_t(i)] = words[i].c_str();
        words[2] = say("as planned: %d months", int(plan)), term.words[2] = words[2].c_str();
        can.push_back(term);
        Lever courses;
        courses.id = "courses", courses.title = "Ten-week courses", courses.aim = 15;
        const int64_t now_ = eco.dial("courses").second;
        courses.keys = {{"courses", {0, 0, 100, 0, 0}, {std::max<int64_t>(0, now_ - 20000), std::max<int64_t>(0, now_ - 10000), now_, now_ + 10000, now_ + 20000}}};
        static std::string many[5];
        for (int i = 0; i < 5; ++i) many[i] = courses.keys[0].value[size_t(i)] ? thousands(courses.keys[0].value[size_t(i)]) + " a month" : "none", courses.words[size_t(i)] = many[i].c_str();
        many[2] = "as planned", courses.words[2] = many[2].c_str();
        can.push_back(courses);
        can.push_back(leverOf("cadets", "Officer cadets", {"cadets"}, -1));
        can.back().note = "They become lieutenants after two years.";
        can[2].note = "For men who never served: they learn to use a rifle and join the reserve.";
    } else {
        can.push_back(leverOf("callup", "Called up each month", {"callup.army"}, 13));
        Lever years;
        years.id = "classes", years.title = "Ages that can be called up", years.aim = 13;
        const int64_t old = eco.dial("oldest").second, young = eco.dial("youngest").second;
        years.keys = {{"oldest", {0, 0, 100, 0, 0}, {old + 6, old + 3, old, old - 3, old - 6}}, {"youngest", {0, 0, 100, 0, 0}, {young - 1, young, young, young, young + 1}}};
        static std::string ages[5];
        for (int i = 0; i < 5; ++i) ages[i] = say("%d to %d years old", std::max(17, t.year - int(years.keys[1].value[size_t(i)])), t.year - int(years.keys[0].value[size_t(i)])), years.words[size_t(i)] = ages[i].c_str();
        years.idle = "There are enough men of these ages. It matters when they run out.";
        can.push_back(years);
        Lever skilled;
        skilled.id = "protect", skilled.title = "Skilled workers kept from service", skilled.aim = 16;
        const int64_t kept = eco.dial("protect").second;
        skilled.keys = {{"protect", {0, 0, 100, 0, 0}, {std::max<int64_t>(0, kept - 300), std::max<int64_t>(0, kept - 150), kept, std::min<int64_t>(1000, kept + 100), std::min<int64_t>(1000, kept + 200)}}};
        static std::string part[5];
        for (int i = 0; i < 5; ++i) part[i] = say("%d %%", int(skilled.keys[0].value[size_t(i)] / 10)), skilled.words[size_t(i)] = part[i].c_str();
        skilled.idle = "While few men are called up, this changes little.";
        can.push_back(skilled);
        can.push_back(leverOf("comb", "Moved from shops to arms factories", {"comb"}, 16));
    }
    const float half = (r.x1 - r.x0) / 2;
    for (size_t i = 0; i < can.size(); ++i) {
        const float cx = r.x0 + (i % 2 ? half + 16 * s : 0), cy = y + float(i / 2) * 112 * s;
        p.t.box(cx, cy, cx + half - 16 * s, cy + l, alpha(kRule, 0.9f));
        leverRow(p, g, cx, cy + 6 * s, cx + half - 16 * s, can[i]);
    }
    // Whose men these are.
    const std::string land = d.names.land;
    float fy = r.y1 - 22 * s;
    const std::string whose = "These figures count " + the(land) + "'s own people and those of the lands joined to it, men and women. " + (d.names.german ? "They do not count foreign workers, forced workers and prisoners. No order here concerns them; the monthly report tells of them." : !d.names.forced.empty() ? "They do not count the " + d.names.forced + ". No order here concerns them; the monthly report tells of them." : "They do not count workers from other countries and the empire.");
    for (auto& w : p.lines(whose, 11.5f, r.x1 - r.x0 - 130 * s)) p.sign(r.x0, fy, w, 11.5f, kFaint), fy += 14 * s;
    button(p, {r.x1 - 110 * s, r.y1 - 32 * s, r.x1, r.y1 - 8 * s}, "The report", 0, false, [this, &g] { works_.open = false, g.books = 3, sound::play(sound::Cue::Paper); }, kInk, "men:report");
}

// What is bought and sold by routes he has a say in (Route::dial), one line for each kind of goods and each way, the greatest first by what it is worth.
namespace {
struct Traffic { std::string id, title, note; std::vector<std::string> keys; double worth = 0; int64_t amount = 0; bool fuel = false; };
std::vector<Traffic> traffic(const Economy& eco) {
    static const char* const goods[kMats] = {"Coal", "Ore and scrap", "Steel", "Copper", "Aluminium", "Rubber", "Explosives", "Oil", "Oil", "Oil", "Oil", "Grain"};
    static const double mark[kMats] = {24, 35, 150, 449, 1100, 800, 900, 130, 62, 46, 30, 95};             // a tonne, where a route has no price of its own
    const Data& d = *eco.data;
    const int month = monthOf(eco.today());
    std::vector<Traffic> all;
    for (size_t i = 0; i < d.routes.size(); ++i) if (const Route& r = d.routes[i]; r.dial && eco.running(int(i))) {
        const int64_t n = eco.asked(i, month);
        if (!n) continue;
        const bool out = n < 0, arms = r.design >= 0;
        const Kind kind = arms ? d.designs[size_t(r.design)].kind : Rifle;
        const std::string title = arms ? (kind == Truck && out ? "Lorries for trade and farms" : out ? "Weapons for others" : kind == Truck ? "Lorries from abroad" : "Weapons from abroad") : std::string(goods[r.mat]) + (out ? " sold abroad" : " from abroad");
        auto at = std::find_if(all.begin(), all.end(), [&](auto& t) { return t.title == title; });
        if (at == all.end()) all.push_back({"trade:" + r.id, title, "", {}, 0, 0, !arms && r.mat >= Avgas && r.mat <= FuelOil}), at = all.end() - 1;
        at->keys.push_back("route." + r.id), at->amount += std::llabs(n), at->worth += double(std::llabs(n)) * (arms ? double(d.designs[size_t(r.design)].price) / 1e6 : (r.price ? double(r.price) : mark[r.mat]) / 1e6);
        at->note = arms ? thousands(std::max<int64_t>(1, at->amount / 1000)) + " a month" : thousands(std::max<int64_t>(1, at->amount / 1000000) * 1000) + " tonnes a month";
    }
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.worth > b.worth; });
    return all;
}
}  // namespace

// ---- Supplies -----------------------------------------------------------------------------------------------------
void Ui::suppliesPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor((r.x0 + r.x1) / 2), left = mid - 22 * s, x2 = mid + 6 * s;
    const Month* last = eco.months().empty() ? nullptr : &eco.months().back();
    p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
    auto store = [&](float x, float y, float e, const char* name, double share, const std::string& text) {
        const bool bad = share >= 0 && share < 0.35;
        p.sign(x, y + 14 * s, name, 16, bad ? kRed : kInk);
        const Rect bar{x + 150 * s, y + 4 * s, e, y + 16 * s};
        p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f));
        if (share > 0) p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(std::min(1.0, share)), bar.y1, bad ? kRed : alpha(kInk, 0.65f));
        p.sign(x + 150 * s, y + 31 * s, fits(p, text, 12.5f, e - x - 150 * s), 12.5f, kInk);
    };
    float y = r.y0 + 16 * s;
    p.title(r.x0, y, "Fuel", 22), p.sign(left, y, "full bar: half a year at last month's rate", 12, kFaint, Right), y += 12 * s;
    for (Mat m : {Petrol, Diesel, Avgas, FuelOil}) {
        static const char* const names[] = {"Aviation spirit", "Petrol", "Diesel oil", "Fuel oil"};
        const double days = last && last->used[m] > 0 ? double(eco.stock(m)) * last->days / double(last->used[m]) : -1;
        store(r.x0, y, left, names[m - Avgas], days < 0 ? -1 : days / 180, thousands(eco.stock(m) / 1000000 * 1000) + " tonnes" + (days < 0 ? "" : days > 700 ? ", for years" : say(", for %d days", int(days))) + (last ? ". Produced and bought " + about((last->made[m] + last->imported[m] - last->seized[m]) / 1000) + (last->seized[m] ? ", taken from occupied countries " + about(last->seized[m] / 1000) : "") + ", used " + about(last->used[m] / 1000) : ""));
        y += 44 * s;
    }
    y += 6 * s;
    Lever home = leverOf("petrol", "Fuel for farms and lorries at home", {"fuel.petrol.civil", "fuel.diesel.civil"}, 17);
    home.idle = "Everybody gets what they ask for today. It matters when there is less.";
    y += leverRow(p, g, r.x0, y, left, home) + 8 * s;
    std::vector<Traffic> trade = traffic(eco);
    auto carry = [&](const Traffic& t, float x, float e) { Lever v = leverOf(t.id, t.title, t.keys, t.fuel ? 17 : -1); v.note = t.note + "."; y += leverRow(p, g, x, y, e, v) + 8 * s; };
    for (auto& t : trade) if (t.fuel) carry(t, r.x0, left);
    if (eco.trades() && trade.empty()) { Lever oil = leverOf("oil", "Oil bought abroad", {"abroad.oil"}, 17); oil.note = "Money spent on oil cannot buy food, ore and wool."; y += leverRow(p, g, r.x0, y, left, oil) + 8 * s; }
    if (eco.capacity(Refinery) > eco.capacity(Synthetic) * 50) { Lever wells = leverOf("wells", "New wells and refineries", {"invest.refinery"}, 17); wells.note = "Finished after nine months. They take steel from everything else that is built."; y += leverRow(p, g, r.x0, y, left, wells) + 8 * s; }
    else if (eco.capacity(Synthetic) > 1000000) { Lever works = leverOf("synthetic", "New synthetic oil plants", {"invest.synthetic"}, -1); works.note = "They are finished after a year and a half, and take steel from everything else that is built."; y += leverRow(p, g, r.x0, y, left, works) + 8 * s; }
    if (last && last->made[Avgas] > 0 && eco.policy.avgas > 0) {
        Lever spirit = leverOf("avgas", "Synthetic oil for the air force", {"avgas"}, -1);
        spirit.note = "What does not become aviation spirit becomes petrol and diesel oil.", spirit.idle = "The plants are small: nothing noticeable within a year.";
        y += leverRow(p, g, r.x0, y, left, spirit) + 8 * s;
    }
    // What is not fuel: here below as much as there is room for, the rest on the right.
    trade.erase(std::remove_if(trade.begin(), trade.end(), [](auto& t) { return t.fuel; }), trade.end());
    size_t rest = 0;
    const char* more = "Bought and sold";
    if (!trade.empty() && y < r.y1 - 100 * s) {
        y += 8 * s, p.t.box(r.x0, y, left, y + l, alpha(kRule, 0.9f)), y += 22 * s;
        p.title(r.x0, y, more, 22), y += 6 * s, more = "Bought and sold as well";
        for (; rest < trade.size() && y < r.y1 - 60 * s; ++rest) carry(trade[rest], r.x0, left);
    }

    y = r.y0 + 16 * s;
    int64_t shells = 0, fired = 0, wanted = 0, made = 0, load = 0;
    for (int i = 0; i < kShells; ++i) shells += eco.shells(Shell(i)), fired += last ? last->fired[i] : 0, wanted += last ? last->shellsAsked[i] : 0, made += last ? last->shells[i] : 0;
    for (auto& u : g.war->units) if (u.nation == g.nation && !u.gone_()) load += campaign::shellLoad(g.war->types[size_t(u.type)]);
    p.title(x2, y, "Shells", 22), y += 12 * s;
    const double fills = double(shells) / double(std::max<int64_t>(1, load)), lasts = fired > 0 && last ? double(shells) * last->days / double(fired) : 1e9;
    store(x2, y, r.x1, "In store", !eco.peace() && fired > 0 ? lasts / 120 : fills / 15, thousands(shells / 1000000 * 1000) + " tonnes. " + (eco.peace() || !fired ? say("Enough to fill every division %d times", int(fills)) : lasts > 700 ? std::string("Enough for years at last month's rate") : say("Enough for %d days at last month's rate", int(lasts))) + (last ? ". Produced " + about(made / 1000) + " a month" : ""));
    y += 42 * s;
    if (!eco.peace() && wanted > 0) p.sign(x2, y, say("The guns get %d %% of the shells they ask for.", int(fired * 100 / wanted)), 12.5f, fired * 100 < wanted * 80 ? kRed : kInk), y += 8 * s;
    auto order = [&](Work::Kind kind, int what, int64_t amount, const std::string& id) { Work w; w.kind = kind, w.what = what, w.amount = amount; y += orderRow(p, g, x2, y, r.x1, id, w, "Order") + 4 * s; };
    order(Work::Store, 0, std::max<int64_t>(20, nice(double(made) * 1.5 / 1e6)) * 1000000, "shells");
    y += leverRow(p, g, x2, y, r.x1, leverOf("steel:ammo", "Steel and factory space for shells", {"steel.ammo", "floor.ammo"}, 11)) + 8 * s;
    auto design = [&](Kind kind) { int best = -1; for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].kind == kind && !d.designs[i].abroad && eco.from(i) <= eco.today() && (best < 0 || eco.policy.mix[i] > eco.policy.mix[best])) best = int(i); return best; };
    p.t.box(x2, y, r.x1, y + l, alpha(kRule, 0.9f)), y += 22 * s;
    p.title(x2, y, "Railway and lorries", 22), y += 12 * s;
    const double carried = last && last->railWant > 0 ? double(last->railDone) / last->railWant : -1;
    store(x2, y, r.x1, "The railway", carried, carried < 0 ? "Known after the first month." : carried > 0.995 ? "Carries everything there is to carry." : say("Carries %d %% of the goods waiting.", int(carried * 100)));
    y += 42 * s;
    if (const int w = design(Wagon); w >= 0) order(Work::Pieces, w, std::max<int64_t>(1000, nice(double(last ? last->built[w] / 1000 : 0) * 5)) * 1000, "wagons");
    if (const int w = design(Truck); w >= 0) order(Work::Pieces, w, std::max<int64_t>(2000, nice(double(last ? last->built[w] / 1000 : 0) * 5)) * 1000, "lorries");
    if (rest < trade.size()) {
        y += 8 * s, p.t.box(x2, y, r.x1, y + l, alpha(kRule, 0.9f)), y += 22 * s;
        p.title(x2, y, more, 22), y += 6 * s;
        for (; rest < trade.size() && y < r.y1 - 74 * s; ++rest) carry(trade[rest], x2, r.x1);
    }
}

// ---- Works ---------------------------------------------------------------------------------------------------------
void Ui::shopsPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.52f), wide = mid - 24 * s;
    const Month* last = eco.months().empty() ? nullptr : &eco.months().back();
    static const char* const names[kShops] = {"Shells", "Guns", "Tanks", "Lorries", "Aircraft", "Shipyards", "Railway works", "Civilian goods"};
    static const char* const full[kShops] = {"Shell factories", "Gun factories", "Tank factories", "Lorry factories", "Aircraft factories", "Shipyards", "Railway workshops", "Civilian factories"};
    int64_t most = 1, all = 0;
    for (int i = 0; i < kShops; ++i) most = std::max(most, i == CivilShop ? 1 : eco.shopFloor(Shop(i))), all += eco.shopFloor(Shop(i));
    p.sign(r.x0 + 330 * s, r.y0 + 10 * s, "size", 12, kFaint, Right), p.sign(wide, r.y0 + 10 * s, "held back by", 12, kFaint, Right);
    float y = r.y0 + 18 * s;
    works_.shop = std::clamp(works_.shop, 0, kShops - 1);
    for (int i = 0; i < kShops; ++i) {
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + 46 * s};
        if (works_.shop == i) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        p.sign(r.x0, y + 28 * s, names[i], 15.5f, works_.shop == i ? kBlue : kInk);
        const Rect bar{r.x0 + 150 * s, y + 15 * s, r.x0 + 330 * s, y + 31 * s};
        const float len = (bar.x1 - bar.x0) * float(std::min(1.0, double(eco.shopFloor(Shop(i))) / double(most))), hurt = len * float(eco.bombed(Shop(i))) / 1000;
        p.t.box(bar.x0, bar.y0, bar.x0 + len, bar.y1, alpha(kInk, 0.65f));
        if (i == CivilShop && eco.shopFloor(Shop(i)) > most) p.sign(bar.x1 + 6 * s, y + 28 * s, say("%d times as large", int(eco.shopFloor(Shop(i)) / most)), 12, kFaint);
        if (hurt > 0) p.t.box(bar.x0 + len - hurt, bar.y0, bar.x0 + len, bar.y1, kRed);
        const Limit by = last ? last->tightest(Shop(i)) : ByFloor;
        p.sign(wide, y + 28 * s, !last ? "-" : by == ByFloor ? "their size" : by == ByOrders ? "nothing on order" : kLimitName[by], 13.5f, last && by != ByFloor && by != ByOrders ? kRed : kInk, Right);
        hots_.push_back({at, [this, i] { works_.shop = i, sound::play(sound::Cue::Paper); }, {}, say("shop:%d", i + 1)});
        y += 48 * s;
    }
    y += 16 * s;
    // What the bombers have done, to works and shops together.
    std::string hurt;
    static const char* const plant[kPlants] = {"the coal mines", "the ore mines", "the steelworks", "the synthetic oil plants", "the refineries", "the rubber plants", "the smelters", "the powder factories"};
    for (int i = 0; i < kShops; ++i) if (const int n = eco.bombed(Shop(i)) / 10) { std::string w = full[i]; w[0] = char(std::tolower(w[0])); hurt += (hurt.empty() ? "" : ", ") + ("the " + w) + say(" (%d %%)", n); }
    for (int i = 0; i < kPlants; ++i) if (const int n = eco.bombed(Plant(i)) / 10) hurt += (hurt.empty() ? "" : ", ") + std::string(plant[i]) + say(" (%d %%)", n);
    p.sign(r.x0, y, "Bombed", 15, hurt.empty() ? kFaint : kRed), y += 18 * s;
    for (auto& t : p.lines(hurt.empty() ? "No plant is idle because of bombing." : "Knocked out: " + hurt + say(". Repairs make good %d %% of the damage every day.", std::max(1, int(eco.data->get("bomb_repair") / 10))), 12.5f, wide - r.x0)) p.sign(r.x0, y, t, 12.5f, hurt.empty() ? kFaint : kInk), y += 16 * s;

    p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
    const float x = mid + 6 * s, e = r.x1;
    const Shop shop = Shop(works_.shop);
    y = r.y0 + 18 * s;
    p.sign(x, y, full[shop], 20), y += 20 * s;
    const Limit by = last ? last->tightest(shop) : ByFloor;
    const double part = double(eco.shopFloor(shop)) * 100 / double(std::max<int64_t>(1, all));
    std::string text = part < 1 ? "Less than 1 % of our metal industry. " : say("%d %% of our metal industry. ", int(std::lround(part)));
    if (last) text += by == ByFloor ? "They work at full capacity: larger factories would make more." : by == ByOrders ? "They have no more orders." : std::string("They could make more, but lack ") + kLimitName[by] + ". Larger factories would not help.";
    for (auto& t : p.lines(text, 13, e - x)) p.sign(x, y, t, 13), y += 17 * s;
    y += 10 * s;
    if (shop != CivilShop && shop != Shipyard && shop != RailShop && eco.shopFloor(shop) > 0) {
        Work w;
        w.kind = Work::Floor, w.what = shop, w.amount = eco.shopFloor(shop) / 10;
        y += orderRow(p, g, x, y, e, "floor", w, "Build") + 14 * s;
    }
    static const int aim[kShops] = {11, 1, 0, 4, 5, 7, 8, -1};
    y += leverRow(p, g, x, y, e, leverOf(std::string("steel:") + kShopId[shop], "Steel and factory space", {std::string("steel.") + kShopId[shop], std::string("floor.") + kShopId[shop]}, aim[shop])) + 16 * s;
    p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 22 * s;
    p.sign(x, y, "Where the steel goes", 15), y += 10 * s;
    int64_t steel = 0, top = 1;
    for (int i = 0; i < kUses; ++i) steel += eco.policy.steel[i], top = std::max<int64_t>(top, eco.policy.steel[i]);
    for (int i = 0; i < kUses; ++i) {
        p.sign(x, y + 12 * s, i < kShops ? names[i] : i == ForBuilding ? "Building" : "Exports", 12.5f, i == shop ? kBlue : kInk);
        const Rect bar{x + 120 * s, y + 3 * s, e - 50 * s, y + 13 * s};
        p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(double(eco.policy.steel[i]) / double(top)), bar.y1, i == shop ? kBlue : alpha(kInk, 0.5f));
        p.sign(e, y + 12 * s, say("%d %%", int(std::lround(double(eco.policy.steel[i]) * 100 / double(std::max<int64_t>(1, steel))))), 12.5f, kInk, Right);
        y += 18 * s;
    }
}
}  // namespace ui
