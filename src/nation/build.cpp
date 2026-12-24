#include "nation/build.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace nation {
namespace {
int useOf(const Data& d, const Work& w) { return w.kind == Work::Pieces ? size_t(w.what) < d.designs.size() ? int(d.designs[size_t(w.what)].shop) : int(ForTanks) : w.kind == Work::Store ? int(ForAmmo) : w.kind == Work::Floor ? int(ForBuilding) : -1; }
bool steel(const Work& w) { return w.done < 0 && w.kind >= Work::Pieces && (w.kind != Work::Floor || w.made < w.amount); }
std::string number(int64_t v) {
    std::string t = std::to_string(std::llabs(v));
    for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ",");
    return t;
}
int64_t nice(double v, int64_t least) {                         // 1, 2 or 5 and noughts
    v = std::max(v, double(least));
    const double p = std::pow(10.0, std::floor(std::log10(v))), f = v / p;
    return int64_t(std::llround((f < 1.4 ? 1 : f < 3.2 ? 2 : f < 7 ? 5 : 10) * p));
}
std::string weeks(int days) { const int w = (days + 3) / 7; return w < 9 ? std::to_string(w) + (w == 1 ? " week" : " weeks") : std::to_string((days + 15) / 30) + " months"; }
}  // namespace

// ---- The rules ------------------------------------------------------------------------------------------------
int Economy::start(Work w) {
    const Data& D = *data;
    if (w.kind == Work::Pieces) for (auto& k : works_) if (k.done < 0 && k.kind == w.kind && k.what == w.what) { k.amount += w.amount; return k.id; }      // more of the same is the same order made longer
    if (w.kind == Work::Store) for (auto& k : works_) if (k.done < 0 && k.kind == Work::Store) { k.amount += w.amount; return k.id; }         // and the same tonnes are not counted twice
    if (running() >= kPlaces) return -1;
    w.id = works_.empty() ? 1 : 1 + std::max_element(works_.begin(), works_.end(), [](auto& a, auto& b) { return a.id < b.id; })->id;
    w.begun = day_, w.done = -1, w.made = 0, w.from = 0;
    if (w.kind == Work::Store) for (int64_t s : shells_) w.from += s;
    if (w.kind == Work::Raise) {
        Formation f;
        f.type = int16_t(w.what), f.pattern = int16_t(patternOf(D, w, day_)), f.number = int16_t(++raised_[w.what]), f.since = day_;
        w.formation = int(formations_.size()), formations_.push_back(f);
    } else if (w.kind == Work::Turn) {                          // it is at home already: refit() has been asked by whoever knows where it stands
        if (w.formation < 0 || size_t(w.formation) >= formations_.size()) return -1;
        Formation& f = formations_[size_t(w.formation)];
        if (f.stage != Formation::Refit) return -1;
        f.type = int16_t(w.what), f.pattern = int16_t(patternOf(D, w, day_)), f.number = int16_t(++raised_[w.what]), f.trained = 0;
        // What the new kind does not need goes back: men to those who wait for a division, weapons to the depots.
        const Pattern& to = D.patterns[size_t(f.pattern)];
        if (const int over = f.men - full(to); over > 0) f.men -= over, ready_ += over;
        for (int k = 0; k < kKinds; ++k) handBack(f, k, f.have[k] - int64_t(to.need[k]) * 1000);
    } else w.formation = -1;
    works_.push_back(w), arrange();
    return w.id;
}
void Economy::exchange(int fresh, int64_t most) {
    int64_t n = std::min(most, depot_[fresh]);
    for (int pass = -(1 << 30); n > 0;) {
        int best = -1, from = 1 << 30;
        for (size_t i = 0; i < data->designs.size(); ++i) if (auto& g = data->designs[i]; !g.own && g.kind == data->designs[size_t(fresh)].kind && fielded_[i] > 0 && g.from > pass && g.from < from) from = g.from, best = int(i);
        if (best < 0) return;
        const int64_t m = std::min(n, fielded_[best]);
        fielded_[best] -= m, depot_[best] += m, fielded_[fresh] += m, depot_[fresh] -= m, n -= m, pass = from;
    }
}
bool Economy::armed(const std::vector<int32_t>& mix) {
    size_t n = 0;
    for (size_t i = 0; i < data->designs.size(); ++i) if (data->designs[i].own) policy.mix[i] = n < mix.size() ? mix[n++] : 0;
    arrange();
    return std::all_of(works_.begin(), works_.end(), [&](auto& w) { return w.kind != Work::Pieces || size_t(w.what) < data->designs.size(); });
}
void Economy::stop(int id) {
    for (size_t i = 0; i < works_.size(); ++i) if (works_[i].id == id && works_[i].done < 0) {
        if (works_[i].kind == Work::Turn) return;               // its old weapons are handed in: it has to go through with it
        if (works_[i].kind == Work::Raise) {
            Formation& f = formations_[size_t(works_[i].formation)];
            for (int k = 0; k < kKinds; ++k) handBack(f, k, f.have[k]);
            disband(works_[i].formation);
        }
        // Halls and machines that have their steel are built all the same, and stay with their shop; his place is free.
        if (works_[i].kind == Work::Floor && works_[i].made > 0) works_[i].amount = works_[i].made, works_[i].done = day_, works_[i].promised = Work::kStruck;
        else works_.erase(works_.begin() + long(i));
        return arrange();
    }
}
void Economy::handBack(Formation& f, int kind, int64_t n) {
    n = std::min(n, f.have[kind]);
    for (int pass = 1 << 30; n > 0;) {                          // the newest first, as they were given out
        int best = -1, from = -(1 << 30);
        for (size_t i = 0; i < data->designs.size(); ++i) if (auto& g = data->designs[i]; g.kind == kind && fielded_[i] > 0 && g.from < pass && g.from > from) from = g.from, best = int(i);
        if (best < 0) break;
        const int64_t m = std::min(n, fielded_[best]);
        fielded_[best] -= m, depot_[best] += m, f.have[kind] -= m, n -= m, pass = from;
    }
    f.have[kind] -= std::max<int64_t>(0, n);                    // of these the army has none anywhere: the division never had them either
}
void Economy::rank(int id, int by) {
    std::vector<size_t> open;
    for (size_t i = 0; i < works_.size(); ++i) if (works_[i].done < 0) open.push_back(i);
    for (int k = 0; k < int(open.size()); ++k) if (works_[open[size_t(k)]].id == id) {
        for (const int to = std::clamp(k + by, 0, int(open.size()) - 1), d = to > k ? 1 : -1; k != to; k += d) std::swap(works_[open[size_t(k)]], works_[open[size_t(k + d)]]);
        break;
    }
    arrange();
}
// What is moved for his programmes is one thing: the steel that goes before the others' (twice what the word urgent gives a branch), and the toolmakers who lay out
// the shops anew, who are few. It is divided between those that need it: with three of them three, two and one parts in six. So the first is served best, and every one
// more makes all others slower. The sizes are ours; the steel, the floor and the men are the same as before, and everything else has less of them.
void Economy::arrange() {
    std::fill(std::begin(policy.first), std::end(policy.first), 0);
    int64_t n = 0, k = 0;
    for (auto& w : works_) n += steel(w), w.part = 0;
    if (!n) return;
    const int64_t all = data->get("urgent_share") * 2;
    for (auto& w : works_) if (steel(w)) w.part = int32_t((n - k) * 2000 / (n * (n + 1))), policy.first[useOf(*data, w)] += int(all * w.part / 1000), ++k;
}
int64_t Economy::weight(size_t i) const {
    int64_t more = 0;
    for (auto& w : works_) if (w.kind == Work::Pieces && w.done < 0 && size_t(w.what) == i) {        // the first alone: as much again as two thirds of its whole shop. Ours
        for (size_t k = 0; k < data->designs.size(); ++k) if (data->designs[k].shop == data->designs[i].shop && from(k) <= day_) more += policy.mix[k];
        more = std::max<int64_t>(1, more * 2 / 3 * w.part / 1000);
    }
    return policy.mix[i] + more;
}
void Economy::built(int design, int64_t n) {
    for (auto& w : works_) if (w.kind == Work::Pieces && w.done < 0 && w.what == design) { w.made += n; return; }
}
void Economy::worked() {
    int64_t shells = 0;
    for (int64_t s : shells_) shells += s;
    for (size_t i = 0; i < works_.size(); ++i) {
        Work& w = works_[i];
        if (w.done >= 0) continue;
        bool done = false;
        if (w.kind == Work::Raise || w.kind == Work::Turn) {
            const auto stage = formations_[size_t(w.formation)].stage;
            if (stage == Formation::Gone) { works_.erase(works_.begin() + long(i--)); continue; }
            done = stage == Formation::Field;
        } else if (w.kind == Work::Pieces) done = w.made >= w.amount;
        else if (w.kind == Work::Store) w.made = std::clamp<int64_t>(shells - w.from, 0, w.amount), done = w.made >= w.amount;
        else done = w.made >= w.amount && w.from > 0 && day_ + 1 >= w.from;
        if (done) w.done = day_ + 1;                            // the morning after
    }
}

// ---- What it will be ------------------------------------------------------------------------------------------
Outlook foresee(const Files& f, const Economy& e, bool following, int days, const std::vector<Demand>& daily, std::vector<Month>* course) {
    Outlook o;
    Economy c = e;
    o.from = e.today(), o.until = e.today() + days, o.first = monthOf(e.today());
    const Month here = e.now();
    for (int i = 0; i < days; ++i) {
        if (following) decide(f, c); else lapse(f, c);
        const Supply s = c.day(usual(c, daily[std::min(size_t(i), daily.size() - 1)]));
        for (auto& a : s.ready) if (const Type& t = c.data->types[size_t(a.type)]; !t.air && t.division) {
            const Work* w = c.workOf(a.formation);
            o.ready.push_back({c.today(), a.formation, a.type, w ? w->id : 0, size_t(a.formation) < e.formations().size()});
        }
    }
    if (course) course->assign(c.months().begin() + long(std::min(e.months().size(), c.months().size())), c.months().end());
    for (auto& w : c.works()) if (std::any_of(e.works().begin(), e.works().end(), [&](auto& x) { return x.id == w.id && x.done < 0; })) o.works.push_back({w.id, w.done});
    for (int m = 0; m < Outlook::kMonths; ++m) {                 // a month that is not over yet counts as far as it has come
        const Month now = c.now(), *k = c.month(o.first + m);
        if (!k && now.month == o.first + m) k = &now;
        if (m) o.shells[m] = o.shells[m - 1], std::copy(o.built[m - 1], o.built[m - 1] + kDesigns, o.built[m]), std::copy(o.shipped[m - 1], o.shipped[m - 1] + kDesigns, o.shipped[m]);
        if (!k) continue;
        for (int i = 0; i < kDesigns; ++i) o.built[m][i] += k->built[i] - (m ? 0 : here.built[i]), o.shipped[m][i] += k->shipped[i] - (m ? 0 : here.shipped[i]);
        for (int i = 0; i < kShells; ++i) o.shells[m] += k->shells[i] - (m ? 0 : here.shells[i]);
    }
    if (!c.months().empty()) o.comfort = c.months().back().comfort, o.ration = c.months().back().ration, o.gold = c.trades() ? c.months().back().exchange : 0, o.armed = c.months().back().armed, o.steel = c.months().back().made[Steel];
    const Month end = c.now();
    o.drilled = end.drilled, o.manned = end.manned, o.divisions = end.divisions, o.trained = c.trained(), o.soldiers = c.strength(Army), o.reserve = c.reserve(), o.officers = c.led(), o.petrol = c.stock(Petrol) + c.stock(Diesel), o.arms = end.men[Arms] + end.women[Arms];
    for (int i = 0; i < kPools; ++i) o.hands += end.men[i] + end.women[i];
    return o;
}
std::vector<Demand> soon(const Files& f, const Economy& e, const Demand& lately, int days) {
    if (e.peace() || days >= 45) return {lately};
    Economy c = e;
    Replay r(f);
    std::vector<Demand> all;
    const double part = std::pow(7.0 / 8, std::max(0, days));   // of the running mean of Campaign::account() so much is still nothing
    auto add = [&](auto& x, auto y) { x = std::decay_t<decltype(x)>(std::llround(double(x) * part + double(y))); };
    for (int i = 0; i < 180; ++i) {
        Demand d = r.day(c);
        c.day(d);
        for (int k = 0; k < kFronts; ++k) {
            auto& x = d.front[k];
            auto& y = lately.front[k];
            for (int j = 0; j < kShells; ++j) add(x.shells[j], y.shells[j]);
            for (int j = 0; j < 3; ++j) add(x.fuel[j], y.fuel[j]);
            for (int j = 0; j < kKinds; ++j) add(x.want[j], y.want[j]);
            for (int j = 0; j < kDesigns; ++j) add(x.lost[j], y.lost[j]), add(x.broken[j], y.broken[j]);
            add(x.men, y.men), add(x.dead, y.dead), add(x.hurt, y.hurt), add(x.trains, y.trains);
        }
        all.push_back(d);
    }
    return all;
}
int itself(const Economy&, const Outlook& a, const Work& w) {
    if (w.kind != Work::Pieces) return -1;
    const int64_t need = w.amount - w.made;
    for (int m = 0; m < Outlook::kMonths; ++m) if (a.built[m][w.what] >= need) {
        const int64_t before = m ? a.built[m - 1][w.what] : 0, first = m ? dayOf(dateOfMonth(a.first + m)) : a.from, last = dayOf(dateOfMonth(a.first + m + 1));
        return int(first + (last - first) * (need - before) / std::max<int64_t>(1, a.built[m][w.what] - before));
    }
    return -1;
}
std::string takes(const Economy& e, const Outlook& a, const Outlook& b, int but) {
    std::vector<std::pair<double, std::string>> all;            // how much it hurts, and the words
    const Data& d = *e.data;
    const Work* own = nullptr;
    for (auto& w : e.works()) if (w.id == but) own = &w;
    auto later = [&](int x, int y) { return x < 0 ? 0 : (y < 0 ? b.until : y) - x; };
    for (auto& w : a.works) if (w.id != but) if (const int n = later(w.day, b.day(w.id)); n >= 4)
        for (auto& k : e.works()) if (k.id == w.id) all.push_back({200 + n, title(d, k) + " " + weeks(n) + " later"});
    // Those that were begun when we looked are the same in both; of the others the first of a kind is laid beside the first.
    int slow = 0, most = 0;
    std::map<int, std::vector<int>> next[2];
    for (const Outlook* o : {&a, &b}) for (auto& r : o->ready) if (!r.work && !r.old) next[o == &b][r.type].push_back(r.day);
    auto count = [&](int n) { if (n >= 5) ++slow, most = std::max(most, n); };
    for (auto& r : a.ready) if (!r.work && r.old) {
        int day = -1;
        for (auto& q : b.ready) if (q.formation == r.formation) { day = q.day; break; }
        count(later(r.day, day));
    }
    for (auto& [type, days] : next[0]) for (size_t i = 0; i < days.size(); ++i) count(later(days[i], i < next[1][type].size() ? next[1][type][i] : -1));
    if (slow) all.push_back({80.0 + most, std::to_string(slow) + (slow == 1 ? " other division " : " other divisions up to ") + weeks(most) + " later"});
    // What is made until it is finished, or in half a year; its own model apart.
    const int end = own ? b.day(own->id) : -1, m = std::clamp((end < 0 ? monthOf(b.until) - 1 : monthOf(end)) - a.first, 1, Outlook::kMonths - 1);
    struct Line { Kind a, b; const char* what; int least; };
    static const Line lines[] = {{LightTank, TankHunter, "tanks", 5}, {FieldGun, SiegeGun, "field guns", 10}, {AntiTank, AntiTank, "anti-tank guns", 50}, {FlakLight, FlakHeavy, "anti-aircraft guns", 50}, {Truck, Truck, "lorries", 300}, {Fighter, OtherPlane, "aircraft", 10}, {Submarine, Submarine, "submarines", 1}, {Wagon, Wagon, "goods wagons", 100}, {CivilGoods, CivilGoods, "", 1}};
    for (auto& l : lines) {
        int64_t x = 0, y = 0;
        bool others = false;
        for (size_t i = 0; i < d.designs.size(); ++i) if (const Kind k = d.designs[i].kind; k >= std::min(l.a, l.b) && k <= std::max(l.a, l.b)) { if (own && own->kind == Work::Pieces && own->what == int(i)) others = true; else x += a.built[m][i], y += b.built[m][i]; }
        const int64_t n = (x - y) / 1000;
        if (x <= 0 || (x - y) * 100 < x || n < l.least) continue;
        const double part = double(x - y) / double(x);
        if (l.a == CivilGoods) { if (part >= 0.012) all.push_back({part * 500, std::to_string(int(std::lround(part * 100))) + " % less for shops and households"}); }
        else all.push_back({part * 300, number(n >= 2000 ? n / 100 * 100 : n >= 200 ? n / 10 * 10 : n) + (others ? " fewer other " : " fewer ") + (l.a == Submarine && d.names.german ? "U-boats" : l.what)});
    }
    if (const int64_t n = a.shells[m] - b.shells[m]; n * 100 >= a.shells[m] && n >= 1000000) all.push_back({300 * double(n) / double(a.shells[m]), number(n / 1000000 * 1000) + " tonnes of shells fewer"});
    if (a.armed - b.armed >= 10) all.push_back({double(a.armed - b.armed) * 1.5, "the armies' weapons from " + std::to_string(a.armed / 10) + " down to " + std::to_string(b.armed / 10) + " %"});
    std::stable_sort(all.begin(), all.end(), [](auto& x, auto& y) { return x.first > y.first; });
    std::string s;
    for (size_t i = 0; i < all.size() && i < 3; ++i) s += (s.empty() ? "" : ", ") + all[i].second;
    return s;
}

// ---- What there is to want ------------------------------------------------------------------------------------
std::string noun(const Data& d, int type) {
    std::string n = d.types[size_t(type)].name;
    n.resize(std::min(n.find(','), n.size()));
    bool first = true;
    for (char& c : n) { if (first && c >= 'a' && c <= 'z') c = char(c - 32); first = c == ' '; }
    for (const char* w : {" Or ", " Of ", " And ", " For "}) if (const size_t i = n.find(w); i != n.npos) n[i + 1] = char(n[i + 1] + 32);        // "Garrison or Brigade"
    return n;
}
std::string noun(const Data& d, const Work& w) { return w.amount > 0 && size_t(w.amount) <= d.patterns.size() && !d.patterns[size_t(w.amount) - 1].title.empty() ? d.patterns[size_t(w.amount) - 1].title : noun(d, w.what); }
static std::string nth(int n, const std::string& noun) {
    if (n <= 0) return noun;
    const int t = n % 100;
    return std::to_string(n) + (t >= 11 && t <= 13 ? "th" : n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th") + " " + noun;
}
std::string unitName(const Data& d, int type, int n) { return nth(n, noun(d, type)); }
std::string unitName(const Data& d, const Work& w) { return nth(w.number, noun(d, w)); }
std::string title(const Data& d, const Work& w) {
    static const char* const shop[kShops] = {"Shell factories", "Gun factories", "Tank factories", "Lorry factories", "Aircraft factories", "Shipyards", "Wagon factories", "Civilian factories"};
    switch (w.kind) {
    case Work::Raise: case Work::Turn: return unitName(d, w);
    case Work::Pieces: { std::string n = d.designs[size_t(w.what)].name; if (d.designs[size_t(w.what)].kind == Wagon) n = "goods wagons"; else if (d.designs[size_t(w.what)].kind == Truck) n = "lorries"; return number(w.amount / 1000) + (n[0] >= '0' && n[0] <= '9' ? " \u00d7 " : " ") + n; }
    case Work::Store: return number(w.amount / 1000000 * 1000) + " tonnes of shells in store";
    case Work::Floor: return shop[w.what] + std::string(", 10 % larger");
    }
    return "";
}
std::vector<int> turnsInto(const Data& d, int type, int day) {
    // The others' stand in the column `turns` of their types.tsv.
    static const char* const ways[][2] = {{"light", "panzer"}, {"motor", "panzer"}, {"infantry", "motor"}};
    std::vector<int> out;
    for (int t : d.types[size_t(type)].turns) if (d.types[size_t(t)].since <= day) out.push_back(t);
    if (d.names.german) for (auto& w : ways) if (d.types[size_t(type)].id == w[0]) {
        int t = d.type(w[1]);
        if (!std::strcmp(w[1], "panzer") && day >= dayOf(1940, 8, 1) && d.type("panzer41") >= 0) t = d.type("panzer41");
        if (t >= 0) out.push_back(t);
    }
    return out;
}
int64_t step(const Work& w) {
    if (w.kind == Work::Store) return 10000000;
    if (w.kind != Work::Pieces) return 0;
    const int64_t n = w.amount / 1000;
    return (n > 5000 ? 1000 : n > 1000 ? 500 : n > 200 ? 50 : 25) * 1000;
}
std::vector<Want> wants(const Economy& e) {
    const Data& d = *e.data;
    std::vector<Want> out;
    const int day = e.today();
    auto division = [&](const char* group, Type::Offer sort, std::initializer_list<const char*> ids) {
        Want w{group, {}};
        std::vector<int> kinds;
        if (d.names.german) { for (const char* id : ids) if (const int t = d.type(id); t >= 0 && std::strcmp(id, day >= dayOf(1940, 8, 1) ? "panzer" : "panzer41")) kinds.push_back(t); }
        else for (size_t t = 0; t < d.types.size(); ++t) if (d.types[t].offer == sort && d.types[t].since <= day) kinds.push_back(int(t));
        for (const int t : kinds) {
            if (e.peace() && d.types[size_t(t)].wave) continue;     // in peace only a store and a list of names
            Work k;
            k.kind = Work::Raise, k.what = t, w.of.push_back(k);
        }
        if (!w.of.empty()) out.push_back(w);
    };
    // Which kinds are offered is ours. Security divisions and divisions for guard duty are not: docs/economy.md.
    division("Armoured division", Type::Armoured, {"panzer", "panzer41"});
    division("Infantry division", Type::Infantry, {"infantry", "reserve", "motor", "mountain"});
    const Month* m = e.months().empty() ? nullptr : &e.months().back();
    auto pieces = [&](const char* group, std::initializer_list<Kind> kinds, int64_t least, double months) {
        Want w{group, {}};
        struct Model { int64_t made; long kind; Work work; };
        std::vector<Model> all;
        int64_t kind = 0;
        if (m) for (size_t i = 0; i < d.designs.size(); ++i) for (Kind k : kinds) if (d.designs[i].kind == k) kind += m->built[i] / 1000;
        for (Kind k : kinds) for (size_t i = 0; i < d.designs.size(); ++i) {
            auto& g = d.designs[i];
            if (g.kind != k || g.abroad || e.from(i) > day) continue;
            const int64_t made = m ? m->built[i] / 1000 : 0;
            if (!e.policy.mix[i] && !made && e.from(i) < d.begins - 200) continue;          // no longer built
            Work x;
            x.kind = Work::Pieces, x.what = int32_t(i), x.amount = nice(double(std::max(made, kind / 8)) * months, least) * 1000;
            all.push_back({made, long(std::find(kinds.begin(), kinds.end(), k) - kinds.begin()), x});
        }
        std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.kind != b.kind ? a.kind < b.kind : a.made > b.made; });
        for (auto& a : all) w.of.push_back(a.work);
        if (!w.of.empty()) out.push_back(w);
    };
    pieces("Tanks", {SupportTank, MediumTank, LightTank, HeavyTank, AssaultGun, TankHunter}, 100, 4);
    pieces("Guns", {FieldGun, HeavyHowitzer, AntiTank, FlakHeavy, FlakLight}, 100, 4);
    pieces("Aircraft", {Fighter, Bomber, DiveBomber, Heavyfighter}, 100, 4);
    pieces("Lorries", {Truck}, 2000, 5);
    pieces("Goods wagons", {Wagon}, 1000, 5);
    int64_t shells = 0;
    if (m) for (int64_t s : m->shells) shells += s;
    Work s;
    s.kind = Work::Store, s.amount = nice(double(shells) * 1.5 / 1e6, 20) * 1000000;
    out.push_back({"Shell reserves", {s}});
    Want f{"Factory space", {}};
    for (Shop k : {TankShop, AmmoShop, PlaneShop, GunShop, TruckShop}) {
        Work x;
        x.kind = Work::Floor, x.what = k, x.amount = e.shopFloor(k) / 10;
        if (x.amount > 0) f.of.push_back(x);
    }
    out.push_back(f);
    return out;
}
int share(const Economy& e, const Work& w) {
    if (w.done >= 0) return 1000;
    if (w.kind <= Work::Turn) {
        const Formation& f = e.formations()[size_t(w.formation)];
        const int weeks = f.stage == Formation::Refit ? std::min(6, e.data->types[size_t(f.type)].weeks) : e.data->types[size_t(f.type)].weeks;
        const int drill = std::min(1000, f.trained * 1000 / std::max(1, weeks * 7)), men = int(std::min<int64_t>(1000, int64_t(f.men) * 1250 / std::max(1, e.full(e.data->patterns[size_t(f.pattern)])))), arms = std::min(1000, f.quality * 1000 / 850);
        return std::min({(men + drill * 2) / 3, (arms + drill * 2) / 3});
    }
    if (w.kind == Work::Floor && w.made >= w.amount) return std::clamp(500 + int(500 - (w.from - e.today()) * 500 / std::max<int64_t>(1, e.data->get("lead_floor") * 30)), 500, 999);
    return int(w.made * (w.kind == Work::Floor ? 500 : 1000) / std::max<int64_t>(1, w.amount));
}
std::string outfit(const Data& d, int type, int day) { return outfit(d.patterns[size_t(d.coming(type, day))]); }
std::string outfit(const Pattern& p) {
    static const struct { Kind a, b; const char* many; } kinds[] = {{LightTank, TankHunter, " tanks"}, {FieldGun, SiegeGun, " guns"}, {AntiTank, AntiTank, " anti-tank guns"}, {Tractor, Truck, " lorries"}};
    std::string s;
    for (auto& k : kinds) { int64_t n = 0; for (int i = k.a; i <= k.b; ++i) n += p.need[i]; if (n) s += (s.empty() ? "" : ", ") + number(n) + k.many; }
    return s;
}
Lack lacks(const Economy& e, int formation) {
    const Formation& f = e.formations()[size_t(formation)];
    const Data& d = *e.data;
    const Pattern& p = d.patterns[size_t(f.pattern)];
    static const struct { Kind a, b; const char* one; const char* many; } kinds[] = {{LightTank, TankHunter, "tank", "tanks"}, {FieldGun, SiegeGun, "gun", "guns"}, {AntiTank, AntiTank, "anti-tank gun", "anti-tank guns"}, {FlakLight, FlakHeavy, "anti-aircraft gun", "anti-aircraft guns"}, {Tractor, Truck, "lorry", "lorries"}, {MachineGun, MachineGun, "machine gun", "machine guns"}, {Rifle, Rifle, "rifle", "rifles"}};
    std::vector<std::pair<int, std::string>> all;
    const int full = e.full(p);
    if (f.men * 100 < full * 97) all.push_back({f.men * 1000 / std::max(1, full), number((full - f.men) / 100 * 100) + " men"});
    for (auto& k : kinds) {
        int64_t need = 0, have = 0;
        for (int i = std::min(k.a, k.b); i <= std::max(k.a, k.b); ++i) need += int64_t(p.need[i]) * 1000, have += std::min(f.have[i], int64_t(p.need[i]) * 1000);
        if (need > 0 && have * 100 < need * 97) if (const int64_t n = (need - have + 999) / 1000) all.push_back({int(have * 1000 / need), number(n) + " " + (n == 1 ? k.one : k.many)});
    }
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first < b.first; });
    Lack out;
    for (size_t i = 0; i < all.size() && i < 3; ++i) out.text += (i ? ", " : "") + all[i].second, out.worst = std::min(out.worst, all[i].first);
    return out;
}
std::string dayWords(int day) {
    static const char* const m[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    const Date d = dateOf(day);
    return std::to_string(d.day) + " " + m[d.month - 1] + " " + std::to_string(d.year);
}
}  // namespace nation
