// Recruitment: the men there are, the divisions that are forming, the kinds of division, what each is made of and can do, a new one raised, one that is there turned into another; the laws on
// who is called up; and a drawing board on which he puts together a kind of his own (src/campaign/design.hpp). What stands here is what the war reckons with, and its companies are those that a
// battle has. Never here: forced labour, prisoners, persecution (docs/economy.md); the sentence on "Our people" says whom the figures count.
#include "economy.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cstring>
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
        if (n > have) out.push_back({double(n - have) / double(n), thousands(n - have) + " " + (n - have == 1 && std::string_view(q.what).ends_with("s") ? (std::string_view(q.what) == "lorries" ? std::string("lorry") : std::string(q.what, std::strlen(q.what) - 1)) : std::string(q.what))});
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

// The laws on who is called up: in peace the autumn class, how long it serves, the short courses and the cadets; in a war so many a month, of which years, and whose work is wanted more.
std::vector<Ui::Lever> Ui::laws(const app::Game& g) const {
    const Economy& eco = booksOf(g)->economy;
    const Data& d = *eco.data;
    std::vector<Lever> can;
    static std::string words[3][5];                             // the words of a lever are pointers: these live on
    if (eco.peace()) {
        can.push_back(leverOf("callup", d.get("volunteers", 0) ? "Recruits for the army" : "Called up each October", {"callup.army"}, 13));
        Lever term;
        term.id = "term", term.title = "Length of service", term.aim = 13;
        const int64_t plan = eco.dial("term").second;
        term.keys = {{"term", {0, 0, 100, 0, 0}, {std::max<int64_t>(6, plan - 6), std::max<int64_t>(6, plan - 3), plan, std::min<int64_t>(36, plan + 6), std::min<int64_t>(36, plan + 12)}}};
        for (int i = 0; i < 5; ++i) words[0][i] = say("%d months", int(term.keys[0].value[size_t(i)])), term.words[size_t(i)] = words[0][i].c_str();
        can.push_back(term);
        Lever courses;
        courses.id = "courses", courses.title = "Ten-week courses", courses.aim = 15;
        const int64_t now = eco.dial("courses").second;
        courses.keys = {{"courses", {0, 0, 100, 0, 0}, {std::max<int64_t>(0, now - 20000), std::max<int64_t>(0, now - 10000), now, now + 10000, now + 20000}}};
        for (int i = 0; i < 5; ++i) words[1][i] = courses.keys[0].value[size_t(i)] ? thousands(courses.keys[0].value[size_t(i)]) + " a month" : "none", courses.words[size_t(i)] = words[1][i].c_str();
        courses.note = "Men who never served learn to use a rifle and join the reserve";
        can.push_back(courses);
        can.push_back(leverOf("cadets", "Officer cadets", {"cadets"}, -1));
        can.back().note = "Lieutenants after two years";
    } else {
        const Date t = dateOf(eco.today());
        can.push_back(leverOf("callup", "Called up each month", {"callup.army"}, 13));
        Lever years;
        years.id = "classes", years.title = "Ages that can be called up", years.aim = 13;
        const int64_t old = eco.dial("oldest").second, young = eco.dial("youngest").second;
        years.keys = {{"oldest", {0, 0, 100, 0, 0}, {old + 6, old + 3, old, old - 3, old - 6}}, {"youngest", {0, 0, 100, 0, 0}, {young - 1, young, young, young, young + 1}}};
        for (int i = 0; i < 5; ++i) words[0][i] = say("%d to %d", std::max(17, t.year - int(years.keys[1].value[size_t(i)])), t.year - int(years.keys[0].value[size_t(i)])), years.words[size_t(i)] = words[0][i].c_str();
        years.idle = "It matters when the men of these ages run out";
        can.push_back(years);
        Lever skilled;
        skilled.id = "protect", skilled.title = "Skilled workers kept from service", skilled.aim = 16;
        const int64_t kept = eco.dial("protect").second;
        skilled.keys = {{"protect", {0, 0, 100, 0, 0}, {std::max<int64_t>(0, kept - 300), std::max<int64_t>(0, kept - 150), kept, std::min<int64_t>(1000, kept + 100), std::min<int64_t>(1000, kept + 200)}}};
        for (int i = 0; i < 5; ++i) words[2][i] = say("%d %%", int(skilled.keys[0].value[size_t(i)] / 10)), skilled.words[size_t(i)] = words[2][i].c_str();
        skilled.idle = "While few men are called up, this changes little";
        can.push_back(skilled);
    }
    return can;
}

// ---- Whom do we raise ---------------------------------------------------------------------------------------------
void Ui::recruitmentPage(Paint& p, app::Game& g, Rect r) {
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
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.545f), wide = mid - 22 * s;

    // ---- The head: the men ----
    const Month now = eco.now();
    struct Box { std::string number, what; bool bad = false; };
    std::vector<Box> top;
    const bool lacks_ = now.lacking > eco.trained();
    top.push_back({about(eco.trained()), lacks_ ? "trained; the divisions lack " + about(now.lacking) : "trained men at hand", lacks_});
    if (eco.peace()) {
        top.push_back({about((eco.policy.callup[Army] + eco.policy.callup[Air] + eco.policy.callup[Navy]) * 12), d.get("volunteers", 0) ? "enlist in a year" : "are called up each October"});
        top.push_back({millions(eco.reserve()), "trained reservists at home"});
    } else {
        top.push_back({about(eco.inTraining()), "in training"});
        top.push_back({about(eco.policy.callup[Army] + eco.policy.callup[Air] + eco.policy.callup[Navy]), "called up each month"});
        if (eco.inHospital() > 500) top.push_back({about(eco.inHospital()), "wounded who will return"});
    }
    top.push_back({millions(eco.strength(Army)), "in the whole army"});       // with its staffs, corps troops and depots: the page Army counts those in divisions
    const float bw = (r.x1 - r.x0 - 104 * s) / float(top.size());
    for (size_t i = 0; i < top.size(); ++i) {
        const float x = r.x0 + bw * float(i);
        if (i) p.t.box(x - 14 * s, r.y0 + 2 * s, x - 14 * s + l, r.y0 + 38 * s, alpha(kRule, 0.9f));
        p.sign(x, r.y0 + 19 * s, top[i].number, 22, top[i].bad ? kRed : kInk), p.sign(x, r.y0 + 36 * s, fits(p, top[i].what, 12.5f, bw - 22 * s), 12.5f, top[i].bad ? kRed : kFaint);
    }
    button(p, {r.x1 - 90 * s, r.y0 + 8 * s, r.x1, r.y0 + 32 * s}, "Our people", 0, false, [this] { works_.sheet = 1, sound::play(sound::Cue::Paper); }, kInk, "head:people");
    float y = r.y0 + 46 * s;
    p.t.box(r.x0, y, r.x1, y + l, alpha(kRule, 0.9f));

    // ---- Forming: his own first, then the staff's, by their day ----
    y += 24 * s;
    p.title(r.x0, y, "Forming", 20);
    const float head = y;
    y += 8 * s;
    struct Coming { int day; std::string name; float share; };
    std::vector<Coming> coming;
    for (auto& a : q.as.ready) if (!a.work && a.old) {
        const auto& f = eco.formations()[size_t(a.formation)];
        coming.push_back({a.day, unitName(d, f.type, f.number), std::clamp(float(f.trained) / float(std::max(1, d.types[size_t(f.type)].weeks * 7)), 0.05f, 1.0f)});
    }
    for (auto& e : weeks_) if (e.sign == Sign::Troops && !e.works) coming.push_back({e.day, e.text, -1});
    std::stable_sort(coming.begin(), coming.end(), [](auto& a, auto& b) { return a.day < b.day; });
    const float high = begunRows(p, g, r.x0, y, wide, y + 5 * 25 * s, true);
    y += high;
    int room = std::max(high > 0 ? 1 : 4, 5 - int(high / (25 * s)));
    if (int(coming.size()) > room) p.sign(wide, head, say("and %d more after these", int(coming.size()) - room), 12, kFaint, Right);
    for (size_t i = 0; i < coming.size() && room > 0; ++i, --room, y += 25 * s) {
        const auto& v = coming[i];
        std::string name = v.name;
        for (const char* cut_ : {" is ready", " are ready"}) if (const size_t at = name.find(cut_); at != name.npos) name = name.substr(0, at);
        p.sign(r.x0, y + 17 * s, fits(p, name, 14, wide - r.x0 - 250 * s), 14);
        if (v.share >= 0) p.t.box(wide - 236 * s, y + 9 * s, wide - 130 * s, y + 17 * s, alpha(kInk, 0.12f)), p.t.box(wide - 236 * s, y + 9 * s, wide - 236 * s + 106 * s * v.share, y + 17 * s, alpha(kInk, 0.55f));
        p.sign(wide, y + 17 * s, dayWords(v.day), 13.5f, kInk, Right);
    }
    if (coming.empty() && high <= 0) p.sign(r.x0, y + 17 * s, "No division is forming.", 14, kFaint), y += 25 * s;
    y += 10 * s;

    // ---- The kinds ----
    std::vector<int> kinds, raise;
    for (auto& w : wants(eco)) for (auto& o : w.of) if (o.kind == Work::Raise) raise.push_back(o.what);
    for (size_t i = 0; i < c.designs.size(); ++i) if (c.designs[i].nation == g.nation && c.designs[i].what >= 0) kinds.push_back(kOwn + int(i));
    for (size_t i = 0; i < d.types.size(); ++i) if (d.types[i].division && (d.types[i].id != "garrison" || !d.names.german) && (eco.divisions(int(i)) > 0 || std::find(raise.begin(), raise.end(), int(i)) != raise.end())) kinds.push_back(int(i));
    if (std::find(kinds.begin(), kinds.end(), q.kind) == kinds.end()) q.kind = [&] { for (int i : raise) if (design::typeOf(c, *k, i, eco.today()) >= 0) return i; return raise.empty() ? kinds.empty() ? -1 : kinds[0] : raise[0]; }();
    if (q.sheet == 1 && q.kind < 0) peopleSheet(p, g, r);
    if (q.kind < 0) return;
    auto patternAt = [&](int kind) -> const Pattern& { return d.patterns[size_t(kind >= kOwn ? std::max(0, c.patternOf(kind - kOwn)) : d.coming(kind, eco.today()))]; };
    p.t.box(r.x0, y, wide, y + l, alpha(kRule, 0.9f)), y += 20 * s;
    p.title(r.x0, y, "Kinds of division", 20);
    p.sign(wide - 306 * s, y, "strength", 12, kFaint), p.sign(wide - 172 * s, y, "we have", 12, kFaint, Right), p.sign(wide, y, "missing for a new one", 12, kFaint, Right), y += 7 * s;
    // Whoever stands in none of these books, overseas or at the border: so that this table and the page Army have the same number.
    std::vector<int> apart;
    for (size_t i = 0; i < c.units.size(); ++i) if (const auto& u = c.units[i]; u.nation == g.nation && !u.gone_() && u.formation < 0) apart.push_back(int(i));
    const std::string beside = apart.empty() ? "" : "Not raised here, and not in this table: " + c.tally(apart).words();
    const float row = std::min(32.0f * s, (r.y1 - y - (beside.empty() ? 0 : 16 * s)) / float(kinds.size()));
    for (int i : kinds) {
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + row - 1 * s};
        if (q.kind == i) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        int field = 0;
        for (auto& f : eco.formations()) {
            const bool own = !d.patterns[size_t(f.pattern)].title.empty();
            if (i >= kOwn ? !own || &d.patterns[size_t(f.pattern)] != &patternAt(i) : own || f.type != i) continue;
            field += f.stage == Formation::Field;
        }
        std::string name = i >= kOwn ? c.designs[size_t(i - kOwn)].name : noun(d, i);
        if (i < kOwn) if (const std::string& all = d.types[size_t(i)].name; all.find(", ") != all.npos) if (std::any_of(kinds.begin(), kinds.end(), [&](int o) { return o < kOwn && o != i && noun(d, o) == name; })) name = name.substr(0, name.rfind(' ')) + all.substr(all.rfind(", "));     // "Infantry, series B"
        const float ty = y + row / 2 + 4.5f * s;
        // How hard it hits, on one scale for all.
        int is = i >= kOwn ? -1 : design::typeOf(c, *k, i, eco.today());
        for (size_t j = 0; j < c.types.size() && i >= kOwn; ++j) if (c.types[j].own == i - kOwn) is = int(j);
        const Rect bar{wide - 306 * s, ty - 10 * s, wide - 226 * s, ty + 1 * s};
        if (is >= 0) p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * std::min(1.0f, punch(c.types[size_t(is)], true) / 36), bar.y1, alpha(kInk, 0.6f));
        p.sign(r.x0, ty, fits(p, name, 15, wide - 316 * s - r.x0), 15, q.kind == i ? kBlue : kInk);
        p.sign(wide - 172 * s, ty, field ? std::to_string(field) : "-", 15, field ? kInk : kFaint, Right);
        const bool can = i >= kOwn || std::find(raise.begin(), raise.end(), i) != raise.end();
        const std::string lack = can ? lacking(eco, patternAt(i).need) : "";
        p.sign(wide, ty, !can ? "not raised" : lack.empty() ? "nothing" : fits(p, lack.substr(0, lack.find(", ")) == lack ? lack : lack.substr(0, lack.find(", ")) + " ...", 13.5f, 156 * s), 13.5f, !can ? kFaint : lack.empty() ? kBlue : kInk, Right);
        hots_.push_back({at, [this, i] { works_.kind = i, sound::play(sound::Cue::Paper); }, {}, i >= kOwn ? say("kind:own%d", i - kOwn + 1) : "kind:" + d.types[size_t(i)].id});
        y += row;
    }

    if (!beside.empty()) p.sign(r.x0, y + 12 * s, fits(p, beside, 12.5f, wide - r.x0), 12.5f, kFaint);

    // ---- The one he looks at ----
    p.t.box(mid - 9 * s, r.y0 + 56 * s, mid - 9 * s + l, r.y1, alpha(kInk, 0.2f));
    const float x = mid + 6 * s, e = r.x1;
    const int own = q.kind >= kOwn ? q.kind - kOwn : -1, what = own >= 0 ? c.designs[size_t(own)].what : q.kind;
    int type = own >= 0 ? -1 : design::typeOf(c, *k, what, eco.today());
    for (size_t i = 0; i < c.types.size() && own >= 0; ++i) if (c.types[i].own == own) type = int(i);

    // The laws stand at the foot of the page, a line each.
    const std::vector<Lever> law = laws(g);
    float ly = r.y1 - float(law.size()) * 27 * s;
    p.t.box(x, ly - 27 * s, e, ly - 27 * s + l, alpha(kRule, 0.9f)), p.title(x, ly - 7 * s, "Who is called up", 20);
    const float laws_ = ly - 30 * s;
    for (auto& v : law) {
        const Rect at{x - 6 * s, ly, e + 4 * s, ly + 26 * s};
        if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.06f));
        const int step = std::clamp(eco.leaning(v.keys[0].key), 0, 5);
        p.sign(x, ly + 18 * s, v.title, 14.5f), p.sign(e - 82 * s, ly + 18 * s, v.words[size_t(step ? step - 1 : 2)], 13, step ? kBlue : kFaint, Right);
        stepper(p, g, e - 73 * s, ly + 13 * s, v, true, "");
        ly += 27 * s;
    }
    if (type < 0) {                                             // none of them is there yet, nor in the plan: what it takes, and the order
        y = r.y0 + 72 * s;
        p.sign(x, y, fits(p, noun(d, what), 21, e - x), 21), y += 24 * s;
        const std::string lack = lacking(eco, patternAt(q.kind).need);
        for (auto& t : p.lines("Takes " + outfit(patternAt(q.kind)) + ".", 13, e - x)) p.sign(x, y, t, 13), y += 17 * s;
        for (auto& t : p.lines(lack.empty() ? "The depots have everything for it today." : "Not in the depots today: " + lack + ".", 13, e - x)) p.sign(x, y, t, 13, lack.empty() ? kBlue : kRed), y += 17 * s;
        y += 2 * s, p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 5 * s;
        if (std::find(raise.begin(), raise.end(), what) != raise.end()) { Work v; v.kind = Work::Raise, v.what = what, v.place = q.towns.empty() ? -1 : q.towns[0]; orderRow(p, g, x, y, e, "raise", v, "Raise"); }
        if (q.sheet == 1) peopleSheet(p, g, r);
        return;
    }
    const campaign::Type& t = c.types[size_t(type)];
    const Pattern& w = patternAt(q.kind);
    y = r.y0 + 72 * s;
    p.sign(x, y, fits(p, own >= 0 ? t.name : noun(d, what), 21, e - x - 140 * s), 21);
    button(p, {e - 128 * s, y - 16 * s, e, y + 7 * s}, "Design a variant", 0, false, [this, type, &g] {
        auto& v = works_;
        v.drawing = true, v.from = type, v.count = design::count(v.yard, *g.war, type), v.naming = false;
        static const char* const names[] = {"Assault Division", "Breakthrough Division", "Light Division", "Heavy Division", "Pursuit Division", "Line Division", "Reserve Assault Division", "Field Division"};
        for (const char* n : names) if (v.name = n; std::none_of(g.war->designs.begin(), g.war->designs.end(), [&](auto& o) { return o.name == n; }) && std::none_of(g.war->books(g.nation)->files->data->types.begin(), g.war->books(g.nation)->files->data->types.end(), [&](auto& o) { return o.name.find(std::string(n).substr(0, std::string(n).find(' '))) != std::string::npos; })) break;
        sound::play(sound::Cue::Paper);
    }, kBlue, "design:new");
    y += 12 * s;
    // What is in it, a short line each; beside it men and machines of its kind.
    const design::Count n = design::count(q.yard, c, type);
    const float from = y + 2 * s;
    y += 10 * s;
    for (int a = 0; a < design::kArms; ++a) if (const int m = n[size_t(a)]) {
        p.sign(x + 18 * s, y + 5 * s, std::to_string(m), 14, kInk, Right), p.sign(x + 26 * s, y + 5 * s, std::string(m == 1 ? kArms_[a].one : kArms_[a].many) + " of " + [&] { std::string v = kArms_[a].name; v[0] = char(std::tolower(v[0])); return v; }(), 13.5f);
        y += 17.5f * s;
    }
    static const char* const sorts[] = {"infantry", "cavalry", "mountain", "motor", "panzer", "fortress"};
    y = std::max(y, from + 122 * s);
    const float tall = y - from - 2 * s;
    const std::string shows = std::string("division.") + sorts[std::min<size_t>(size_t(t.kind), 5)];
    pictured(p, g, {e - tall * 1.5f, from, e, from + tall}, shows);
    if (clips_[shows].empty()) portrait(p, g, {x, from, e, from + tall}, shows, t.kind == campaign::Type::Panzer ? LightTank : t.kind == campaign::Type::Motor ? Truck : Rifle);
    y += 4 * s;
    worth(p, g, x, y, e, t, nullptr, w.need);
    y += 8 * s;
    p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 5 * s;
    if (own >= 0 || std::find(raise.begin(), raise.end(), what) != raise.end()) {
        Work v;
        v.kind = Work::Raise, v.what = what, v.amount = own >= 0 ? 1 + c.patternOf(own) : 0, v.place = q.towns.empty() ? -1 : q.towns[0];
        y += orderRow(p, g, x, y, e, "raise", v, "Raise") + 2 * s;
        if (const auto o = q.orders.find("raise"); o != q.orders.end() && o->second.place >= 0 && y < laws_ - 16 * s) {
            const std::string town = "At " + c.townAt(o->second.place) + say(", %d weeks of training. Change town", d.types[size_t(what)].weeks);
            const Rect at{x, y - 4 * s, x + p.t.width(town, {13 * s, 0, 0, 0.012f, Text::Sign}), y + 14 * s};
            p.sign(x, y + 9 * s, town, 13, over(at) ? kBlue : kInk);
            hots_.push_back({at, [this] { auto& v2 = works_; int& now_ = v2.orders["raise"].place; auto i = std::find(v2.towns.begin(), v2.towns.end(), now_); now_ = i == v2.towns.end() || ++i == v2.towns.end() ? v2.towns[0] : *i, sound::play(sound::Cue::Pencil); }, {}, "raise:town"});
            y += 22 * s;
        }
    }
    // One that is there, behind the front: of several the next.
    std::vector<Work> turns;
    for (auto& u : c.turnable(g.nation, own)) if (own >= 0 || u.what == what) turns.push_back(u);
    if (!turns.empty() && y < laws_ - 60 * s) {
        p.t.box(x, y, e, y + l, alpha(kRule, 0.6f)), y += 5 * s;
        q.top = std::clamp(q.top, 0, int(turns.size()) - 1);
        y += orderRow(p, g, x, y, e, "turn", turns[size_t(q.top)], "Turn");
        if (turns.size() > 1 && y < laws_ - 14 * s) {
            const std::string other = say("%zu divisions could be converted. Another one", turns.size());
            const Rect at{x, y - 4 * s, x + p.t.width(other, {13 * s, 0, 0, 0.012f, Text::Sign}), y + 14 * s};
            p.sign(x, y + 9 * s, other, 13, over(at) ? kBlue : kInk);
            hots_.push_back({at, [this, m = int(turns.size())] { works_.top = (works_.top + 1) % m, sound::play(sound::Cue::Pencil); }, {}, "turn:next"});
            y += 20 * s;
        }
    } else if (own >= 0 && turns.empty() && y < laws_ - 24 * s) p.sign(x, y + 14 * s, "None can be converted now: they must be behind the front, by a railway.", 12.5f, kFaint), y += 22 * s;
    if (q.sheet == 1) peopleSheet(p, g, r);
}

// Where everybody is, and whose men these are.
void Ui::peopleSheet(Paint& p, app::Game& g, Rect page) {
    const Economy& eco = booksOf(g)->economy;
    const Data& d = *eco.data;
    const float s = p.s, l = std::max(1.0f, s);
    const Rect r = second(p, page, "Our people", 860 * s, 300 * s);
    const Month now = eco.now();
    int64_t dead = now.dead, all[kPools] = {}, whole = 0, forces = 0;
    for (auto& m : eco.months()) dead += m.dead;
    for (int i = 0; i < kPools; ++i) whole += all[i] = now.men[i] + now.women[i];
    for (int i = 0; i < kServices; ++i) forces += eco.strength(Service(i));
    float y = r.y0 + 14 * s;
    p.sign(r.x0, y, "Where they work and serve", 15), y += 9 * s;
    struct Part { const char* name; int64_t n; uint32_t c; };
    const Part parts[] = {{"Farms", all[Farm], rgb(0x8a9a5b)}, {"Mines and steel", all[nation::Base], rgb(0x6d6a66)}, {"Arms factories", all[Arms], rgb(0xa8743d)}, {"Building", all[Build], rgb(0xb7a27a)}, {"Railways", all[Transport], rgb(0x7f8fa3)}, {"Shops, offices, other trades", all[Civil], rgb(0xcbb98f)}, {"Forces", forces, kBlue}};
    whole += forces;
    float x = r.x0;
    for (auto& q : parts) {
        const float w = (r.x1 - r.x0) * float(double(q.n) / double(std::max<int64_t>(1, whole)));
        const Rect at{x, y, x + w, y + 24 * s};
        p.t.box(at.x0, at.y0, at.x1 - l, at.y1, q.c);
        if (over(at)) hint_ = std::string(q.name) + ": " + millions(q.n);
        hots_.push_back({at, {}, {}, ""});
        std::string name = q.name;
        if (p.t.width(name, {12 * s, 0, 0, 0.012f, Text::Sign}) > w - 6 * s) name = name.substr(0, name.find(' '));
        if (w > 34 * s) p.sign(x + 2 * s, y + 38 * s, fits(p, name, 12, w), 12, kInk), p.sign(x + 2 * s, y + 52 * s, fits(p, say("%.1f m", double(q.n) / 1e6), 12, w), 12, kFaint);
        x += w;
    }
    y += 82 * s;
    const int turn = dateOf(eco.today()).year - 20;             // twenty this year
    p.sign(r.x0, y, about(eco.civilians(turn)) + " turn twenty this year and have not been called up yet.", 14), y += 20 * s;
    if (dead > 0) p.sign(r.x0, y, about(dead) + " are dead, missing or taken prisoner.", 14, kRed), y += 20 * s;
    const std::string whose = "These figures count " + the(d.names.land) + "'s own people and those of the lands joined to it, men and women. " + (d.names.german ? "They do not count foreign workers, forced workers and prisoners. No order here concerns them; the monthly report tells of them." : !d.names.forced.empty() ? "They do not count the " + d.names.forced + ". No order here concerns them; the monthly report tells of them." : "They do not count workers from other countries and the empire.");
    y = r.y1 - 30 * s;
    for (auto& w : p.lines(whose, 12.5f, r.x1 - r.x0 - 130 * s)) p.sign(r.x0, y, w, 12.5f, kFaint), y += 15 * s;
    button(p, {r.x1 - 104 * s, r.y1 - 24 * s, r.x1, r.y1}, "The report", 0, false, [this, &g] { works_.open = false, g.books = 3, sound::play(sound::Cue::Paper); }, kInk, "men:report");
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
