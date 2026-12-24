// Tanks. What a drawing changes in a hull that is known: docs/arsenal.md. Every size without a source beside it is ours; what they are set by are the tanks that were really changed: the
// Panzer IV from 30 to 80 mm and to the long gun, the Sturmgeschütz, the Marder, the T-34 with 85 mm, the Panther (test_arsenal).
#include "arsenal.hpp"
#include "sim/duel.hpp"
#include <algorithm>
#include <cmath>

namespace arsenal {
namespace {
constexpr double kHour = 290.0 / 208;                           // Reichsmark of work an hour: data/nation/start.tsv, rm_per_worker, and a month of 48 hours a week
struct As { double road, cross, bears, weight, price, side, soft; };
//                            road  cross bears weight price side soft
constexpr As kAs[kPurposes] = {{1.00, 1.00, 1.00, 0.00, 1.00, 0.3, 1.0}, {0.90, 0.95, 1.06, 0.02, 0.98, 0.5, 1.1}, {1.10, 1.08, 0.96, -0.02, 1.03, 0.15, 1.0}, {0.98, 0.95, 1.02, -0.09, 0.88, 0.15, 1.0}};
double loads(int men) { return men <= 1 ? 0.62 : men == 2 ? 0.85 : 1.0; }          // one man who commands, lays, loads and fires
const Engine* own(const Data& d, const Hull& h) { for (auto& e : d.engines) if (e.nation == h.nation && e.hp == h.hp) return &e; return nullptr; }
bool turreted(const Hull& h, const TankDraft& t) { return h.ring > 0 && t.purpose != AntiTank; }
bool seats(const Hull& h, const Gun& g, int men) {              // beside the breech
    return men <= 1 || (men == 2 ? h.ring >= 1100 && (h.ring >= g.ring + 60 || h.ring >= 1180) : h.ring >= 1500 || (h.ring >= 1300 && h.ring >= g.ring + 80));
}
std::string metres(int mm) { char s[24]; std::snprintf(s, sizeof s, "%.2f m", mm / 1000.0); return s; }
}  // namespace

TankDraft usual(const Data& d, const Hull& h) {
    TankDraft t;
    const Engine* e = own(d, h);
    t.hull = h.id, t.gun = h.gun, t.engine = e ? e->id : "", t.front = int16_t(h.front), t.purpose = h.purpose, t.men = uint8_t(h.turret);
    return t;
}
int thicker(const Hull& h, int front, int by) {
    std::vector<int> v(std::begin(kFronts), std::end(kFronts));
    std::erase_if(v, [&](int x) { return std::abs(x - h.front) < 4; });       // its own takes the place of the one beside it
    v.push_back(h.front), std::sort(v.begin(), v.end());
    if (by > 0) { for (int x : v) if (x > front) return x; return v.back(); }
    for (size_t i = v.size(); i-- > 0;) if (v[i] < front) return v[i];
    return v.front();
}
std::vector<const Engine*> engines(const Data& d, const Hull& h) {
    std::vector<const Engine*> all;
    for (auto& e : d.engines) if (e.nation == h.nation && e.hp <= h.bay && e.hp * 10 >= h.hp * 7) all.push_back(&e);
    std::stable_sort(all.begin(), all.end(), [](auto* a, auto* b) { return a->hp < b->hp; });
    if (all.size() > 3) all.erase(all.begin(), all.end() - 3);
    return all;
}
bool fits(const Hull& h, const Gun& g, bool turret) { return turret ? h.ring >= g.ring : h.width * 1000 >= float(g.ring) * 1.35f; }

Tank tank(const Data& d, std::string_view nation, const TankDraft& t) {
    Tank m;
    const Hull* H = d.hull(nation, t.hull);
    const Gun *G = d.gun(nation, t.gun), *G0 = H ? d.gun(nation, H->gun) : nullptr;
    if (!H || !G || !G0) return m;
    const Hull& h = *H;
    const Engine *e = d.engine(nation, t.engine), *e0 = own(d, h);
    if (!e) e = e0;
    const As &a = kAs[t.purpose < kPurposes ? t.purpose : 0], &a0 = kAs[h.purpose];
    m.turret = turreted(h, t);
    const bool had = h.ring > 0;
    const int men = m.turret ? t.men : h.turret;
    // Plates: of the front with the turret's, and of the sides and the back, square metres; a millimetre on a square metre is 7.85 kg.
    const double frontArea = h.width * h.height * 0.60, sideArea = 1.75 * h.length * h.height * 0.58;
    m.front = t.front, m.side = int(std::lround(h.side * std::max(0.55, 1 + a.side * (double(t.front) / h.front - 1))));
    const double plates = 7.85 * (frontArea * (m.front - h.front) + sideArea * (m.side - h.side));
    const double engine = e && e0 ? e->kg - e0->kg : 0;
    m.kg = int(std::lround(h.kg * (1 + a.weight - a0.weight + (t.gear ? 0.04 : 0)) + plates + (G->kg - G0->kg) * 1.15 + engine + (men - h.turret) * 180));
    m.hp = e ? e->hp : h.hp, m.crew = std::max(2, h.crew + men - h.turret - (had && !m.turret && h.turret > 2 ? 1 : 0)), m.calibre = G->calibre;
    const double weight = double(m.kg) / h.kg, power = double(m.hp) / h.hp / weight;       // a heavier tank loses less on the road than its horsepower a tonne says: its gears were the limit
    m.road = int(std::lround(std::min(double(h.gear), h.road * std::pow(power, power < 1 ? 0.35 : 0.5) * a.road / a0.road * (t.gear ? 0.97 : 1))));
    m.cross = int(std::lround(std::min(m.road * 0.85, h.cross * std::pow(power, 0.6) * std::pow(weight, -0.25) * a.cross / a0.cross * (t.gear ? 1.15 : 1))));
    std::copy(G->pierce, G->pierce + 3, m.pierce);
    m.shots = int(std::lround(G->shots * 100 * loads(men) / loads(h.turret) * (had && !m.turret ? 0.9 : 1)));         // with the gun in the hull the whole vehicle has to turn
    m.hit = int(std::lround(G->hit * 1000 * std::sqrt(loads(men) / loads(h.turret)) * (t.radio ? 1.06 : 1)));
    m.soft = int(std::lround(G->soft * 10000 * a.soft / a0.soft * std::sqrt(loads(men) / loads(h.turret))));
    const double bears = h.bears * a.bears / a0.bears * (t.gear ? 1.18 : 1);
    m.load = int(std::lround(m.kg * 1000.0 / bears));
    m.stands = int(std::clamp(std::lround(h.frail * std::pow(m.load / (h.kg * 1000.0 / h.bears), 4) * std::pow(double(m.hp) / h.hp, 0.4)), 2l, 90l));
    m.litres = int(std::lround(h.litres * std::pow(weight, 0.7) * std::pow(double(m.hp) / h.hp, 0.3) / 5)) * 5;
    double more = plates * 1.9 + (G->price - G0->price) + (m.hp - h.hp) * 30.0 + (men - h.turret) * 1500 + (t.radio ? 1600 : 0);
    more += (h.price + more) * (a.price / a0.price * (t.gear ? 1.03 : 1) - 1);
    m.price = h.price + int(std::lround(more / 100)) * 100;
    m.steel = h.steel + int(std::lround((m.kg - h.kg) * 1.75 / 100)) * 100;
    m.hours = int(std::lround(m.price / kHour / 100)) * 100;
    const TankDraft was = usual(d, h);
    const bool gun = t.gun != was.gun, front = t.front != was.front, other = e != e0, casemate = had && !m.turret;
    double days = 60 + (gun ? 75 : 0) + (front ? 30 : 0) + (other ? 90 : 0) + (t.gear ? 45 : 0) + (men != h.turret ? 45 : 0) + (t.radio ? 10 : 0) + (casemate ? 60 : t.purpose != was.purpose ? 20 : 0);
    m.days = int(std::lround(days * std::pow(h.kg / 20000.0, 0.15)));
    const bool tight = gun && m.turret && h.ring - G->ring < 40;
    m.risk = std::clamp(int(50 + (gun ? 30 : 0) + (front ? 20 : 0) + (other ? 70 : 0) + (t.gear ? 20 : 0) + (casemate ? 20 : 0) + (tight ? 60 : 0) + std::max(0, m.load - 1000)), 50, 700);
    m.from = std::max({h.from, G == G0 ? -kNever : G->from, e && e != e0 ? e->from : -kNever});            // what the hull is built with is there with it
    return m;
}
std::vector<std::string> needs(const Data& d, std::string_view nation, const TankDraft& t) {
    std::vector<std::string> v;
    auto add = [&](const std::string& s) { if (!s.empty() && std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s); };
    if (auto* h = d.hull(nation, t.hull)) add(h->needs);
    if (auto* g = d.gun(nation, t.gun)) add(g->needs);
    if (auto* e = d.engine(nation, t.engine)) add(e->needs);
    return v;
}
std::string wrong(const Data& d, std::string_view nation, const TankDraft& t, const Tank& m) {
    const Hull* h = d.hull(nation, t.hull);
    const Gun* g = d.gun(nation, t.gun);
    if (!h || !g) return "It has no hull or no gun.";
    if (!fits(*h, *g, m.turret)) return m.turret ? "The " + g->name + " needs a turret ring of " + metres(g->ring) + ". The " + h->name + " has " + metres(h->ring) + (fits(*h, *g, false) ? ". In the hull, without a turret, it would fit." : ", and its hull is too narrow for it as well.") : "The " + g->name + " is too great for this hull, even without a turret.";
    if (m.turret && !seats(*h, *g, t.men)) return std::string(t.men == 2 ? "Two" : "Three") + " men have no room beside that gun.";
    if (m.load > 1100) return "It would break its springs: " + std::to_string((m.load - 1000) / 10) + " % more than they were made for.";
    if (t == usual(d, *h)) return "This is the " + h->name + " as it is. Change something.";
    return "";
}

int through(const int32_t (&q)[3], int plate) {
    if (q[0] < plate) return 0;
    if (q[1] < plate) return 100 + 400 * (q[0] - plate) / std::max(1, q[0] - q[1]);
    if (q[2] < plate) return 500 + 500 * (q[1] - plate) / std::max(1, q[1] - q[2]);
    return std::min(2000, 1000 + 500 * (q[2] - plate) / std::max(1, q[1] - q[2]));
}
namespace {
// Tanks that one puts out of the fight in a minute, on average, at that distance: seen, moving about, three shots in four on the front.
double kills(double shots, double hit, const int* p, double front, double side, float metres) {
    const float through = 0.75f * sim::goesThrough(sim::pierces(float(p[0]), float(p[1]), float(p[2]), metres), float(front)) + 0.25f * sim::goesThrough(sim::pierces(float(p[0]), float(p[1]), float(p[2]), metres), float(side));
    return shots * std::min<double>(sim::kMostHits, hit * sim::farther(metres)) * 0.5 * through * sim::kStops;
}
double his(const Foe& f, const Tank& t, float metres) { return kills(f.shots, f.hit, f.pierce, t.front, t.side, metres); }
double ours(const Tank& t, const Foe& f, float metres) { return kills(t.shots / 100.0, t.hit / 1000.0, t.pierce, std::max(8, f.front), std::max(8, f.side ? f.side : f.front * 6 / 10), metres); }
}  // namespace
Duel duel(const Tank& t, const Foe& f, int metres) {
    double a = 10, b = 10;
    const double x = ours(t, f, float(metres)), y = his(f, t, float(metres));
    Duel r;
    int step = 0;
    for (; step < 80 && a > 3 && b > 3; ++step) { const double da = b * y / 4, db = a * x / 4; a -= da, b -= db; }
    r.ours = int(std::lround(std::max(0.0, a))), r.theirs = int(std::lround(std::max(0.0, b))), r.minutes = std::max(1, (step + 2) / 4);
    return r;
}
int worth(const Tank& t, const Tank& o, const Foe& f) {
    auto mean = [&](auto each) { return (each(300.0f) + each(500.0f) + each(800.0f)) / 3; };
    const double hits = mean([&](float d) { return ours(t, f, d); }), were = mean([&](float d) { return ours(o, f, d); }), least = 0.004;
    const double hurt = mean([&](float d) { return his(f, t, d); }), was = mean([&](float d) { return his(f, o, d); });
    const double v = std::pow(std::clamp((hits + least) / (were + least), 0.25, 4.0), 0.35) * std::pow(std::clamp((was + least) / (hurt + least), 0.25, 4.0), 0.35) * std::pow((t.soft + 500.0) / (o.soft + 500.0), 0.2) *
        std::pow(double(t.cross) / std::max(1, o.cross), 0.1) * (200.0 - t.stands) / (200.0 - o.stands);          // half of those that fall out are there again by the evening
    return std::clamp(int(std::lround((v - 1) * 170)), -150, 180);
}
}  // namespace arsenal
