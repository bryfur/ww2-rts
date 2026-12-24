// "If it came to war tonight": what could march at once, in four days, in two weeks and in a month, beside what the others could; and what is
// missing. Counted unit by unit as the order to mobilise would bring them (Campaign::callUp); of the others rounded to five, as our staff
// reckons them. Whoever would stand by one of them, our diplomats say. Nothing here is a forecast of a war.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>

namespace ui {
using namespace campaign;
constexpr int kDays[] = {0, 4, 14, 30};
struct Could { float by[4] = {}; float all = 0; };

static float share(const Campaign& c, const Unit& u) { const int men = c.types[size_t(u.type)].men; return men >= 9000 ? 1.0f : std::clamp(float(men) / 9000, 0.1f, 0.5f); }        // two brigades count as one, a regiment as what it is
// Who has been called up comes when he is ready; the waves that have not would begin tonight.
static Could army(const Campaign& c, uint8_t n) {
    Could o;
    std::vector<const Wave*> waves;
    for (auto& w : c.waves) if (w.nation == n) waves.push_back(&w);
    std::vector<int> size(waves.size()), at(waves.size());
    auto waits = [&](const Unit& u) { return u.nation == n && !u.gone_() && u.ready >= Campaign::kNever && u.wave >= 0 && size_t(u.wave) < waves.size(); };
    for (auto& u : c.units) if (waits(u)) ++size[size_t(u.wave)];
    for (auto& u : c.units) if (u.nation == n && !u.gone_() && !c.types[size_t(u.type)].local) {
        int days = 0;
        if (waits(u)) { const Wave& w = *waves[size_t(u.wave)]; days = (w.first + (w.last - w.first) * at[size_t(u.wave)]++ / std::max(1, size[size_t(u.wave)] - 1) + 1) / 2; }
        else if (u.ready >= Campaign::kNever) days = 999;
        else if (u.ready > c.hour) days = (u.ready - c.hour + 23) / 24;
        const float s = share(c, u);
        o.all += s;
        for (int k = 0; k < 4; ++k) if (days <= kDays[k]) o.by[k] += s;
    }
    // Divisions that are only lists of names until the call, by the same count as the governments' own (Campaign::view).
    for (int k = 0; k < 4; ++k) o.by[k] += float(c.listed(n, kDays[k])) / 15000;
    o.all += float(c.listed(n, 999)) / 15000;
    return o;
}
// What a store is good for: "enough to fill the whole army once, and half of it again".
static std::string enough(double times, const std::string& whom) {
    static const char* const word[] = {"", "once", "twice", "three times", "four times", "five times", "six times", "seven times", "eight times", "nine times", "ten times"};
    if (times < 0.95) return "enough to fill " + std::to_string(std::max(1, int(times * 20 + 0.5) * 5)) + " % of " + whom;
    const int whole = int(times + 0.25);
    if (whole > 10) return "enough to fill " + whom + " more than ten times";
    return "enough to fill " + whom + " " + word[whole] + (times - whole >= 0.25 ? ", and half of it again" : "");
}
void Ui::tonightSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = 620 * s;
    const Could we = army(c, g.nation);
    // Our neighbours, the great powers and whoever is at war with us; the strongest first.
    struct Row { uint8_t nation; Could could; };
    std::vector<Row> others;
    std::vector<uint8_t> beside(c.nations.size());
    for (int k : c.ground->landCells) if (c.owner[size_t(k)] == g.nation) for (int d = 0; d < 8; ++d) if (const int q = c.ground->step(k, d); q >= 0 && c.owner[size_t(q)] < beside.size()) beside[c.owner[size_t(q)]] = 1;
    for (size_t n = 1; n < c.nations.size(); ++n) if (int(n) != g.nation && !c.nations[n].fallen && !c.keeper(uint8_t(n)) && (beside[n] || c.enemies(g.nation, uint8_t(n)) || c.nations[n].name == "United Kingdom" || c.nations[n].name == "Soviet Union" || c.nations[n].name == "Germany" || c.nations[n].name == "France")) if (const Could o = army(c, uint8_t(n)); o.all > 0) others.push_back({uint8_t(n), o});
    std::stable_sort(others.begin(), others.end(), [](auto& a, auto& b) { return a.could.by[2] > b.could.by[2]; });
    if (others.size() > 8) others.resize(8);
    float most = we.all;
    for (auto& o : others) most = std::max(most, o.could.all);
    // Who would fight for them, asked once an hour.
    if (helpsAt_ != c.hour) {
        helpsAt_ = c.hour, helps_.clear();
        for (auto& o : others) if (!c.enemies(g.nation, o.nation) && !c.friends(g.nation, o.nation)) {
            std::string who;
            const auto all = c.wouldFight(g.nation, o.nation);
            for (size_t i = 0; i < all.size(); ++i) who += (i == 0 ? "" : i + 1 == all.size() ? " and " : ", ") + the(c.nations[all[i]].name);
            if (!who.empty()) helps_[o.nation] = "Attack it, and " + who + (all.size() == 1 ? " goes" : " go") + " to war with us as well.";
        }
    }
    // What is missing, by number.
    std::vector<std::pair<std::string, std::string>> lacks;
    int64_t men = 0, full = 0, load = 0, petrol = 0;
    int tanks = 0, broken = 0, fit = 0, planes = 0;
    for (auto& u : c.units) if (u.nation == g.nation && !u.gone_()) { const Type& t = c.types[size_t(u.type)]; men += u.men, full += std::max(u.start, u.men), tanks += u.tanks, broken += u.broken, load += shellLoad(t), petrol += fuelLoad(t); }
    for (auto& a : c.wings) if (a.nation == g.nation) fit += a.ready, planes += a.planes;
    if (full >= men + 100) lacks.push_back({"Men", thousands((full - men) / 100 * 100) + " missing from a full strength of " + thousands(full / 100 * 100)});
    if (tanks + broken) lacks.push_back({"Tanks", thousands(tanks) + " ready" + (broken ? ", " + thousands(broken) + " under repair" : "")});
    if (planes) lacks.push_back({"Aircraft", thousands(fit) + " of " + thousands(planes) + " ready to fly"});
    if (c.home.files && c.home.nation == g.nation && load > 0) {
        int64_t shells = 0;
        for (int k = 0; k < nation::kShells; ++k) if (k != nation::Bombs && k != nation::Flak) shells += c.home.economy.shells(nation::Shell(k));
        const int64_t fuel = c.home.economy.stock(nation::Petrol) + c.home.economy.stock(nation::Diesel);
        lacks.push_back({"Shells", "in the depots, " + enough(double(shells) / double(load), "the whole army")});
        if (petrol > 0) lacks.push_back({"Petrol", "in the stores, " + enough(double(fuel) / double(petrol), "every vehicle")});
    }
    const float row = 25 * s, h = (152 + 2) * s + float(others.size() + 1) * row + float(lacks.size()) * 19 * s + 74 * s + float(helps_.size()) * 15 * s;
    const float x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(std::max(8 * s, p.v.h / 2 - h / 2));
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 45));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 17);
    p.sheet({x0, y0, x0 + w, y0 + h}, 17);
    const float x = x0 + 34 * s, e = x0 + w - 34 * s;
    float y = y0 + 48 * s;
    const bool war = c.war(g.nation);
    p.title(x, y + 2 * s, war ? "Divisions ready to march" : "If war came tonight", 30), p.sign(e, y, dateOf(c.hour / 24), 13, kFaint, Right);
    p.sign(x, y + 20 * s, "Divisions in the field after the order to mobilise; two brigades count as one", 13, kFaint);
    y += 32 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 24 * s;
    const float from = x + 150 * s, col = (e - from) / 4;
    static const char* const heads[] = {"tonight", "day 4", "day 14", "day 30"};
    for (int k = 0; k < 4; ++k) p.sign(from + float(k) * col, y, heads[k], 12, kFaint);
    y += 8 * s;
    auto line = [&](const std::string& name, const Could& o, bool about, uint32_t ink) {
        p.emblem(x + 8 * s, y + 11 * s, 7.5f * s, name), p.sign(x + 22 * s, y + 16 * s, name, 14, ink);
        for (int k = 0; k < 4; ++k) {
            const float bx = from + float(k) * col, room = col - 44 * s, v = o.by[k];
            const int n = about ? (v < 8 ? int(v + 0.5f) : int(v / 5 + 0.5f) * 5) : int(v + 0.5f);
            p.gauge({bx, y + 8 * s, bx + room, y + 16 * s}, v / most, alpha(ink, about ? 0.55f : 0.85f));
            p.sign(bx + room + 32 * s, y + 16.5f * s, n ? (about ? "~" : "") + std::to_string(n) : "-", 14, ink, Right);
        }
        y += row;
    };
    line(c.nations[g.nation].name, we, false, kBlue);
    p.t.box(x, y + 4 * s, e, y + 4 * s + l, kRule), y += 8 * s;
    for (auto& o : others) {
        line(c.nations[o.nation].name, o.could, true, c.enemies(g.nation, o.nation) ? kRed : kInk);
        if (auto it = helps_.find(o.nation); it != helps_.end()) p.sign(x + 12 * s, y + 7 * s, it->second, 12, kRed), y += 15 * s;
    }
    p.sign(x, y + 14 * s, "Figures for other countries are estimates. Whoever has not mobilised would begin tonight.", 12, kFaint), y += 34 * s;
    p.t.box(x, y - 10 * s, e, y - 10 * s + l, kRule);
    for (auto& [what, how] : lacks) p.sign(x, y + 8 * s, what, 13.5f), p.sign(from, y + 8 * s, how, 13), y += 19 * s;
    button(p, {e - 100 * s, y0 + h - 44 * s, e, y0 + h - 18 * s}, "Close", 0, false, [this] { sound::play(sound::Cue::Slide), tonight_ = false; }, kInk, "tonight:away");
}
}  // namespace ui
