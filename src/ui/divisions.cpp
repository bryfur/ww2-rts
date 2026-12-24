// The kinds of division: what each is made of and what it can do, side by side; a new one raised, one that is there turned into it; and a drawing board on which he puts together a
// kind of his own (src/campaign/design.hpp). What stands here is what the war reckons with, and its companies are those that a battle has.
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace nation;
namespace {
constexpr int kOwn = 1000;                                      // works_.kind: from here on his own, by their place in Campaign::designs
struct ArmWords { const char *name, *one, *many; int step; };
const ArmWords kArms_[design::kArms] = {{"Infantry", "battalion", "battalions", 1}, {"Motorised infantry", "battalion", "battalions", 1}, {"Tanks", "battalion", "battalions", 1}, {"Field guns", "battery", "batteries", 1}, {"Heavy guns", "battery", "batteries", 1},
    {"Anti-tank guns", "company", "companies", 1}, {"Anti-aircraft guns", "company", "companies", 1}, {"Engineers", "company", "companies", 1}, {"Reconnaissance", "squadron", "squadrons", 1}};
std::string an(const std::string& noun) { return (std::string_view("AEIO").find(noun.empty() ? 'x' : noun[0]) != std::string_view::npos ? "an " : "a ") + noun; }
// At full strength and rested, by Campaign::power().
float punch(const campaign::Type& t, bool attack) { return float(t.men) / 1000 + float(t.guns) * 0.11f + float(t.tanks) * (attack ? 0.045f : 0.025f); }
// What the depots do not have of what one needs, the greatest want first.
std::string lacking(const Economy& e, const int* need) {
    struct Lot { int a, b; const char* what; };
    std::vector<std::pair<double, std::string>> out;
    for (auto& q : {Lot{LightTank, TankHunter, "tanks"}, {FieldGun, SiegeGun, "field guns"}, {AntiTank, AntiTank, "anti-tank guns"}, {FlakLight, FlakHeavy, "anti-aircraft guns"}, {Tractor, Truck, "lorries"}, {MachineGun, MachineGun, "machine guns"}, {Rifle, Rifle, "rifles"}}) {
        int64_t n = 0, have = 0;
        for (int i = q.a; i <= q.b; ++i) n += need[i];
        for (size_t i = 0; i < e.data->designs.size(); ++i) if (const int k = e.data->designs[i].kind; k >= q.a && k <= q.b) have += e.depot(int(i)) / 1000;
        if (n > have) out.push_back({double(n - have) / double(n), thousands(n - have) + " " + q.what});
    }
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.first > b.first; });
    std::string s;
    for (size_t i = 0; i < out.size() && i < 4; ++i) s += (i ? ", " : "") + out[i].second;
    return s;
}
}  // namespace

// Bars on one scale for all kinds, so that two can be compared; `beside`: a mark where that one stands.
void Ui::worth(Paint& p, app::Game& g, float x, float& y, float e, const campaign::Type& t, const campaign::Type* beside, const int* need) {
    const float s = p.s;
    struct Line { const char* name; double v, was, full; std::string text; };
    auto carries = [](const campaign::Type& q) { return double(campaign::shellLoad(q) + campaign::fuelLoad(q)) / 1e3; };
    const campaign::Type& b = beside ? *beside : t;
    const Line lines[] = {{"In attack", punch(t, true), punch(b, true), 36, say("%.0f", punch(t, true))}, {"In defence", punch(t, false), punch(b, false), 36, say("%.0f", punch(t, false))}, {"Against tanks", double(t.antiTank), double(b.antiTank), 140, say("%d guns", t.antiTank)},
        {"Speed", double(t.speed), double(b.speed), 140, say("%d km a day", t.speed)}, {"Supplies it carries", carries(t), carries(b), 1800, thousands(int64_t(carries(t))) + " t"}};
    for (auto& q : lines) {
        p.sign(x, y + 12 * s, q.name, 13);
        const Rect bar{x + 160 * s, y + 3 * s, e - 96 * s, y + 13 * s};
        p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f));
        const float at = bar.x0 + (bar.x1 - bar.x0) * float(std::clamp(q.v / q.full, 0.0, 1.0)), was = bar.x0 + (bar.x1 - bar.x0) * float(std::clamp(q.was / q.full, 0.0, 1.0));
        p.t.box(bar.x0, bar.y0, at, bar.y1, alpha(kInk, 0.65f));
        if (beside && std::fabs(at - was) > 1) p.t.box(std::min(at, was), bar.y0, std::max(at, was), bar.y1, at > was ? kBlue : alpha(kRed, 0.55f));
        p.sign(e, y + 12 * s, q.text, 13, kInk, Right);
        y += 19 * s;
    }
    y += 6 * s;
    int64_t lorries = need[Truck] + need[Tractor], guns = need[FieldGun] + need[HeavyHowitzer] + need[SiegeGun], tanks = 0;
    for (int i = LightTank; i <= TankHunter; ++i) tanks += need[i];
    std::string takes = "Takes " + thousands(t.men) + " men";
    for (auto& [n, what] : {std::pair<int64_t, const char*>{tanks, " tanks"}, {guns, " guns"}, {need[AntiTank], " anti-tank guns"}, {lorries, " lorries"}, {t.horses, " horses"}}) if (n) takes += ", " + thousands(n) + what;
    for (auto& w : p.lines(takes + ".", 12.5f, e - x)) p.sign(x, y + 10 * s, w, 12.5f), y += 16 * s;
    const Economy& eco = booksOf(g)->economy;
    const std::string lack = lacking(eco, need);
    for (auto& w : p.lines(lack.empty() ? "The depots have everything for it today." : "Not in the depots today: " + lack + ".", 12.5f, e - x)) p.sign(x, y + 10 * s, w, 12.5f, lack.empty() ? kBlue : kRed), y += 16 * s;
}

void Ui::divisionsPage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const campaign::Campaign& c = *g.war;
    auto& q = works_;
    if (!q.yard || q.yard.nation != g.nation || q.yard.day != eco.today()) {
        std::string error;
        if (!design::open(nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../oob", c, g.nation, q.yard, error)) p.sign(r.x0, r.y1, error, 12, kRed);
    }
    if (q.drawing) return drawingBoard(p, g, r);
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.43f), wide = mid - 24 * s;
    std::vector<int> kinds, raise;
    for (auto& w : wants(eco)) for (auto& o : w.of) if (o.kind == Work::Raise) raise.push_back(o.what);
    for (size_t i = 0; i < c.designs.size(); ++i) if (c.designs[i].nation == g.nation && c.designs[i].what >= 0) kinds.push_back(kOwn + int(i));
    for (size_t i = 0; i < d.types.size(); ++i) if (d.types[i].division && (d.types[i].id != "garrison" || !d.names.german) && (eco.divisions(int(i)) > 0 || std::find(raise.begin(), raise.end(), int(i)) != raise.end())) kinds.push_back(int(i));
    if (std::find(kinds.begin(), kinds.end(), q.kind) == kinds.end()) q.kind = raise.empty() ? kinds.empty() ? -1 : kinds[0] : raise[0];
    if (q.kind < 0) return;
    auto patternAt = [&](int kind) -> const Pattern& { return d.patterns[size_t(kind >= kOwn ? std::max(0, c.patternOf(kind - kOwn)) : d.coming(kind, eco.today()))]; };
    p.sign(wide - 74 * s, r.y0 + 10 * s, "we have", 12, kFaint, Right), p.sign(wide, r.y0 + 10 * s, "forming", 12, kFaint, Right), p.sign(wide - 150 * s, r.y0 + 10 * s, "in attack", 12, kFaint, Right);
    float y = r.y0 + 18 * s;
    const float row = std::min(38.0f * s, (r.y1 - y - 44 * s) / float(kinds.size()));
    for (int i : kinds) {
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + row - 2 * s};
        if (q.kind == i) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        int home = 0, field = 0;
        for (auto& f : eco.formations()) {
            const bool own = !d.patterns[size_t(f.pattern)].title.empty();
            if (i >= kOwn ? !own || &d.patterns[size_t(f.pattern)] != &patternAt(i) : own || f.type != i) continue;
            field += f.stage == Formation::Field, home += (f.stage == Formation::Forming || f.stage == Formation::Refit) && !(eco.peace() && d.types[size_t(f.type)].wave);
        }
        std::string name = i >= kOwn ? c.designs[size_t(i - kOwn)].name : noun(d, i);
        if (i < kOwn) if (const std::string& all = d.types[size_t(i)].name; all.find(", ") != all.npos) if (std::any_of(kinds.begin(), kinds.end(), [&](int o) { return o < kOwn && o != i && noun(d, o) == name; })) name = name.substr(0, name.rfind(' ')) + all.substr(all.rfind(", "));     // "Infantry, series B"
        const float ty = y + row / 2 + 4 * s;
        // How hard it hits, on one scale for all.
        int is = i >= kOwn ? -1 : design::typeOf(c, *k, i, eco.today());
        for (size_t j = 0; j < c.types.size() && i >= kOwn; ++j) if (c.types[j].own == i - kOwn) is = int(j);
        const Rect bar{wide - 230 * s, ty - 9 * s, wide - 150 * s, ty + 1 * s};
        if (is >= 0) p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * std::min(1.0f, punch(c.types[size_t(is)], true) / 36), bar.y1, alpha(kInk, 0.65f));
        p.sign(r.x0, ty, fits(p, name, 15, wide - 236 * s - r.x0), 15, q.kind == i ? kBlue : kInk);
        p.sign(wide - 74 * s, ty, field ? std::to_string(field) : "-", 15, field ? kInk : kFaint, Right), p.sign(wide, ty, home ? std::to_string(home) : "-", 15, home ? kInk : kFaint, Right);
        hots_.push_back({at, [this, i] { works_.kind = i, sound::play(sound::Cue::Paper); }, {}, i >= kOwn ? say("kind:own%d", i - kOwn + 1) : "kind:" + d.types[size_t(i)].id});
        y += row;
    }

    p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
    const float x = mid + 6 * s, e = r.x1;
    const int own = q.kind >= kOwn ? q.kind - kOwn : -1, what = own >= 0 ? c.designs[size_t(own)].what : q.kind;
    int type = own >= 0 ? -1 : design::typeOf(c, *k, what, eco.today());
    for (size_t i = 0; i < c.types.size() && own >= 0; ++i) if (c.types[i].own == own) type = int(i);
    if (type < 0) return;
    const campaign::Type& t = c.types[size_t(type)];
    const Pattern& w = patternAt(q.kind);
    y = r.y0 + 18 * s;
    p.sign(x, y, own >= 0 ? t.name : noun(d, what), 20);
    button(p, {e - 150 * s, r.y0 + 1 * s, e, r.y0 + 24 * s}, "Design a variant", 0, false, [this, type, &g] {
        auto& v = works_;
        v.drawing = true, v.from = type, v.count = design::count(v.yard, *g.war, type), v.naming = false;
        static const char* const names[] = {"Assault Division", "Breakthrough Division", "Light Division", "Heavy Division", "Pursuit Division", "Line Division", "Reserve Assault Division", "Field Division"};
        for (const char* n : names) if (v.name = n; std::none_of(g.war->designs.begin(), g.war->designs.end(), [&](auto& o) { return o.name == n; }) && std::none_of(g.war->books(g.nation)->files->data->types.begin(), g.war->books(g.nation)->files->data->types.end(), [&](auto& o) { return o.name.find(std::string(n).substr(0, std::string(n).find(' '))) != std::string::npos; })) break;
        sound::play(sound::Cue::Paper);
    }, kBlue, "design:new");
    y += 14 * s;
    // What is in it, two columns of short lines.
    const design::Count n = design::count(q.yard, c, type);
    float cx = x, cy = y + 10 * s;
    const float half = (e - x) / 2;
    for (int a = 0; a < design::kArms; ++a) if (const int m = n[size_t(a)]) {
        p.sign(cx + 22 * s, cy + 4 * s, std::to_string(m), 14, kInk, Right), p.sign(cx + 30 * s, cy + 4 * s, std::string(m == 1 ? kArms_[a].one : kArms_[a].many) + " of " + [&] { std::string v = kArms_[a].name; v[0] = char(std::tolower(v[0])); return v; }(), 13);
        if (cx > x) cx = x, cy += 18 * s; else cx = x + half;
    }
    if (cx > x) cy += 18 * s;
    y = cy + 4 * s;
    worth(p, g, x, y, e, t, nullptr, w.need);
    y += 10 * s;
    p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 6 * s;
    if (own >= 0 || std::find(raise.begin(), raise.end(), what) != raise.end()) {
        Work v;
        v.kind = Work::Raise, v.what = what, v.amount = own >= 0 ? 1 + c.patternOf(own) : 0, v.place = q.towns.empty() ? -1 : q.towns[0];
        y += orderRow(p, g, x, y, e, "raise", v, "Raise");
        if (const auto o = q.orders.find("raise"); o != q.orders.end() && o->second.place >= 0) {
            const std::string town = "At " + c.townAt(o->second.place) + say(", after %d weeks of training. Change town", d.types[size_t(what)].weeks);
            const Rect at{x, y - 6 * s, x + p.t.width(town, {13 * s, 0, 0, 0.012f, Text::Sign}), y + 12 * s};
            p.sign(x, y + 6 * s, town, 13, over(at) ? kBlue : kInk);
            hots_.push_back({at, [this] { auto& v2 = works_; int& now = v2.orders["raise"].place; auto i = std::find(v2.towns.begin(), v2.towns.end(), now); now = i == v2.towns.end() || ++i == v2.towns.end() ? v2.towns[0] : *i, sound::play(sound::Cue::Pencil); }, {}, "raise:town"});
            y += 22 * s;
        }
    }
    // One that is there, behind the front: of several the next.
    std::vector<Work> turns;
    for (auto& u : c.turnable(g.nation, own)) if (own >= 0 || u.what == what) turns.push_back(u);
    if (!turns.empty()) {
        p.t.box(x, y, e, y + l, alpha(kRule, 0.6f)), y += 6 * s;
        q.top = std::clamp(q.top, 0, int(turns.size()) - 1);
        y += orderRow(p, g, x, y, e, "turn", turns[size_t(q.top)], "Turn");
        if (turns.size() > 1) {
            const std::string other = say("%zu divisions could be converted. Another one", turns.size());
            const Rect at{x, y - 6 * s, x + p.t.width(other, {13 * s, 0, 0, 0.012f, Text::Sign}), y + 12 * s};
            p.sign(x, y + 6 * s, other, 13, over(at) ? kBlue : kInk);
            hots_.push_back({at, [this, m = int(turns.size())] { works_.top = (works_.top + 1) % m, sound::play(sound::Cue::Pencil); }, {}, "turn:next"});
            y += 20 * s;
        }
    } else if (own >= 0) p.sign(x, y + 14 * s, "None of our divisions can be converted now: they must be behind the front, by a railway.", 12.5f, kFaint), y += 22 * s;
    // Men and machines of its kind, where the page has room for a photograph.
    static const char* const sorts[] = {"infantry", "cavalry", "mountain", "motor", "panzer", "fortress"};
    if (const float high = std::min(r.y1 - 12 * s - y - 14 * s, 190 * s); high > 110 * s) pictured(p, g, {e - high * 1.5f, r.y1 - 12 * s - high, e, r.y1 - 12 * s}, std::string("division.") + sorts[std::min<size_t>(size_t(t.kind), 5)]);
}

// The drawing board: left what is in it, more or less of each; right what comes of it, beside the kind it was made from.
void Ui::drawingBoard(Paint& p, app::Game& g, Rect r) {
    auto& q = works_;
    const campaign::Campaign& c = *g.war;
    campaign::Country* k = booksOf(g);
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.47f), wide = mid - 24 * s;
    if (q.from < 0 || size_t(q.from) >= c.types.size()) { q.drawing = false; return; }
    const campaign::Type& was = c.types[size_t(q.from)];
    const design::Count had = design::count(q.yard, c, q.from), most = design::most(q.yard);
    const campaign::Design made = design::draw(q.yard, c, q.from, q.count, q.name);
    int tanks = 0;
    for (int i = LightTank; i <= TankHunter; ++i) tanks += made.need[i];
    // Its name.
    const Rect field{r.x0, r.y0 + 2 * s, wide, r.y0 + 30 * s};
    if (q.naming || over(field)) p.t.box(field.x0, field.y0, field.x1, field.y1, alpha(kBlue, q.naming ? 0.12f : 0.06f));
    p.t.box(field.x0, field.y1, field.x1, field.y1 + l, q.naming ? kBlue : alpha(kInk, 0.5f));
    const float end = p.sign(r.x0 + 4 * s, r.y0 + 22 * s, q.name, 19, q.naming ? kBlue : kInk);
    (void)end;
    if (q.naming && std::fmod(time_, 1.0) < 0.55) { const float cx = r.x0 + 6 * s + p.t.width(q.name, {19 * s, 0, 0, 0.012f, Text::Sign}); p.t.box(cx, r.y0 + 7 * s, cx + 1.5f * l, r.y0 + 26 * s, kBlue); }
    p.sign(field.x1 - 4 * s, r.y0 + 21 * s, q.naming ? "Press Enter to finish" : "Rename", 12, kFaint, Right);
    hots_.push_back({field, [this] { works_.naming = !works_.naming; if (works_.naming) works_.name.clear(); sound::play(sound::Cue::Pencil); }, {}, "design:name"});
    float y = r.y0 + 44 * s;
    static const char* const heads[design::kArms] = {"Fighting units", "", "", "Guns", "", "", "", "Support", ""};
    for (int a = 0; a < design::kArms; ++a) {
        if (heads[a][0]) y += 14 * s, p.sign(r.x0, y, heads[a], 12, kFaint), p.t.box(r.x0 + 70 * s, y - 4 * s, wide, y - 4 * s + l, alpha(kRule, 0.8f)), y += 6 * s;
        const int n = q.count[size_t(a)];
        const bool there = most[size_t(a)] > 0;
        p.sign(r.x0, y + 20 * s, kArms_[a].name, 15, !there ? alpha(kFaint, 0.6f) : n ? kInk : kFaint);
        if (!there) { p.sign(wide, y + 20 * s, "none in our divisions", 12.5f, kFaint, Right), y += 34 * s; continue; }
        const float bx = r.x0 + 196 * s;
        auto by = [this, a](int more) { return [this, a, more] { works_.count[size_t(a)] += more, sound::play(sound::Cue::Pencil); }; };
        nib(p, {bx, y + 4 * s, bx + 24 * s, y + 26 * s}, 2, n > 0 ? std::function<void()>(by(-kArms_[a].step)) : nullptr, say("arm:less:%d", a + 1), "Fewer");
        p.sign(bx + 40 * s, y + 20 * s, std::to_string(n), 17, n != had[size_t(a)] ? kBlue : n ? kInk : kFaint, Centre);
        nib(p, {bx + 56 * s, y + 4 * s, bx + 80 * s, y + 26 * s}, 3, n < most[size_t(a)] ? std::function<void()>(by(kArms_[a].step)) : nullptr, say("arm:more:%d", a + 1), "More");
        // Each a small block, so that the whole can be seen: his own in blue, what was taken out as an empty one.
        const float room = (wide - bx - 92 * s) / 18;
        for (int i = 0; i < std::max(n, had[size_t(a)]) && i < 18; ++i) {
            const Rect b{bx + 92 * s + room * float(i), y + 9 * s, bx + 92 * s + room * float(i + 1) - 2 * s, y + 22 * s};
            if (i < n) p.t.box(b.x0, b.y0, b.x1, b.y1, i < had[size_t(a)] ? alpha(kInk, 0.6f) : kBlue); else p.t.frame(b.x0, b.y0, b.x1, b.y1, l, alpha(kRed, 0.7f));
        }
        const std::string all = a == design::Armour && tanks ? say("%d tanks", tanks) : a == design::Heavy && made.guns ? say("%d guns, field and heavy", made.guns) : a == design::AntiTank && made.antiTank ? say("%d guns in all its regiments", made.antiTank) : "";
        if (!all.empty()) p.sign(wide, y + 32 * s, all, 11.5f, kFaint, Right);
        y += 34 * s;
    }
    p.t.box(mid - 10 * s, r.y0, mid - 10 * s + l, r.y1, alpha(kInk, 0.25f));
    const float x = mid + 6 * s, e = r.x1;
    y = r.y0 + 18 * s;
    p.title(x, y, "The result", 22), y += 18 * s;
    p.sign(x, y, "Compared with the " + (was.own >= 0 ? was.name : noun(*k->files->data, k->kinds[size_t(q.from)].empty() ? 0 : k->kinds[size_t(q.from)][0])) + " it is based on: blue is more, red is less.", 12.5f, kFaint), y += 12 * s;
    campaign::Type t = was;
    t.men = made.men, t.horses = made.horses, t.trucks = made.trucks, t.tanks = made.tanks, t.guns = made.guns, t.antiTank = made.antiTank, t.speed = made.speed, t.motorised = made.motorised;
    worth(p, g, x, y, e, t, &was, made.need);
    y += 8 * s;
    std::vector<std::string> notes;
    if (made.motorised != was.motorised) notes.push_back(made.motorised ? "Fully motorised: it keeps up with the tanks." : "Partly on foot: the whole division moves at walking pace.");
    notes.push_back(say("It trains like %s: %d weeks.", an(noun(*k->files->data, made.what)).c_str(), k->files->data->types[size_t(made.what)].weeks));
    if (tanks && !made.motorised) notes.push_back("Its tanks move no faster than its infantry.");
    if (q.count[design::Engineers] != had[design::Engineers] || q.count[design::Scouts] != had[design::Scouts]) notes.push_back("Engineers and reconnaissance count in the battles you lead yourself. Elsewhere only the number of their men matters.");
    for (auto& n : notes) for (auto& w : p.lines(n, 12.5f, e - x)) p.sign(x, y + 12 * s, w, 12.5f, kInk), y += 16 * s;
    y += 16 * s;
    std::string wrong = design::wrong(q.count);
    if (wrong.empty() && q.name.empty()) wrong = "It needs a name.";
    if (wrong.empty() && std::any_of(c.designs.begin(), c.designs.end(), [&](auto& o) { return o.nation == g.nation && o.name == q.name; })) wrong = "That name is taken.";
    for (size_t i = 0; wrong.empty() && i < k->files->data->types.size(); ++i) if (noun(*k->files->data, int(i)) == q.name) wrong = "That name is taken.";
    if (wrong.empty() && q.count == had) wrong = "Nothing has been changed yet.";
    if (wrong.empty() && c.designs.size() >= 24) wrong = "There is room for twenty-four designs, and all are used.";
    if (!wrong.empty()) p.sign(x, y + 12 * s, wrong, 13, kRed);
    y += 22 * s;
    button(p, {x, y, x + 130 * s, y + 26 * s}, "Sign", 0, false, wrong.empty() ? std::function<void()>([this, made, &g] {
        const int n = g.war->draw(made);
        if (n < 0) return;
        works_.drawing = works_.naming = false, works_.kind = kOwn + n, works_.yard = {}, works_.orders.clear(), changed();
        g.report("a new kind of division: " + made.name), sound::play(sound::Cue::Stamp);
    }) : nullptr, kRed, "design:sign");
    button(p, {x + 142 * s, y, x + 242 * s, y + 26 * s}, "Discard", 0, false, [this] { works_.drawing = works_.naming = false, sound::play(sound::Cue::Slide); }, kInk, "design:away");
    p.sign(x + 256 * s, y + 17 * s, "Divisions can then be raised as this kind, or converted to it.", 12.5f, kFaint);
}
}  // namespace ui
