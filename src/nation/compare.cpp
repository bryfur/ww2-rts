#include "nation/compare.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>

namespace nation {
namespace {
const char* const kMatId[kMats] = {"coal", "ore", "steel", "copper", "aluminium", "rubber", "explosive", "avgas", "petrol", "diesel", "fueloil", "grain"};
const std::map<std::string, std::pair<int, int>> kGroups = {{"kind.rifle", {Rifle, Rifle}}, {"kind.mg", {MachineGun, MachineGun}}, {"kind.field_gun", {FieldGun, FieldGun}}, {"kind.heavy_howitzer", {HeavyHowitzer, HeavyHowitzer}},
    {"kind.at_gun", {AntiTank, AntiTank}}, {"kind.flak_heavy", {FlakHeavy, FlakHeavy}}, {"kind.medium_tank", {MediumTank, MediumTank}}, {"kind.support_tank", {SupportTank, SupportTank}}, {"kind.assault_gun", {AssaultGun, AssaultGun}},
    {"kind.truck", {Truck, Truck}}, {"kind.tractor", {Tractor, Tractor}}, {"kind.fighter", {Fighter, Fighter}}, {"kind.bomber", {Bomber, Bomber}}, {"kind.dive_bomber", {DiveBomber, DiveBomber}}, {"kind.submarine", {Submarine, Submarine}},
    {"kind.locomotive", {Locomotive, Locomotive}}, {"kind.wagon", {Wagon, Wagon}}, {"tanks", {LightTank, TankHunter}}, {"aircraft", {Fighter, OtherPlane}}};
}  // namespace

std::string monthName(int m) { char b[32]; std::snprintf(b, sizeof b, "%04d-%02d", dateOfMonth(m).year, dateOfMonth(m).month); return b; }

bool atEnd(const std::string& s) { return s.rfind("stock.", 0) == 0 || s.rfind("people.", 0) == 0 || s.rfind("service.", 0) == 0 || s.rfind("held.", 0) == 0 || s == "divisions"; }

bool value(const Economy& e, const Month& m, const std::string& s, double& v) {
    const Data& d = *e.data;
    auto g = kGroups.find(s);
    v = 0;
    if (g != kGroups.end()) {
        for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].kind >= g->second.first && d.designs[i].kind <= g->second.second) v += double(m.built[i]) / 1000;
        return true;
    }
    size_t dot = s.find('.');
    const std::string a = s.substr(0, dot), b = dot == std::string::npos ? "" : s.substr(dot + 1);
    int mat = -1;
    for (int i = 0; i < kMats; ++i) if (b == kMatId[i]) mat = i;
    if (s == "held.tanks" || s == "held.fighting") {           // all tanks; the aircraft that fight
        const bool t = b == "tanks";
        for (size_t i = 0; i < d.designs.size(); ++i) if (const int k = d.designs[i].kind; t ? k >= LightTank && k <= TankHunter : k >= Fighter && k <= DiveBomber) v += double(m.held[i]) / 1000;
    } else if (s == "steel") v = double(m.made[Steel]) / 1e6;
    else if (s == "ammo") for (int64_t x : m.shells) v += double(x) / 1e6;
    else if (s == "shells") for (int64_t x : m.shellStock) v += double(x) / 1e6;
    else if (a == "made" && mat >= 0) v = double(m.made[mat]) / 1e6;
    else if (a == "used" && mat >= 0) v = double(m.used[mat]) / 1e6;
    else if (a == "imported" && mat >= 0) v = double(m.imported[mat]) / 1e6;
    else if (a == "stock" && mat >= 0) v = double(m.stock[mat]) / 1e6;
    else if (s == "civil.petrol") v = double(m.fuel[1][ClaimCivil]) / 1e6;
    else if (s == "people.german") for (int p = 0; p < kPools; ++p) v += double(m.men[p] + m.women[p]) / 1e6;
    else if (s == "people.women") for (int p = 0; p < kPools; ++p) v += double(m.women[p]) / 1e6;
    else if (s == "people.farm") v = double(m.men[Farm] + m.women[Farm]) / 1e6;
    else if (a == "service") v = double(m.service[b == "army" ? Army : b == "air" ? Air : Navy]) / 1e6;
    else if (s == "people.foreign") for (int p = 0; p < kPools; ++p) v += double(m.foreign[p]) / 1e6;
    else if (s == "called") v = double(m.called) / 1e3;
    else if (s == "comfort") v = m.comfort;
    else if (s == "ration") v = m.ration;
    else if (s == "food.taken") { for (int64_t x : m.food) v += double(x) / 1e6; }
    else if (s == "idle") v = double(m.idle) / 1e6;
    else if (s == "reserve") v = double(m.reserve) / 1e6;
    else if (s == "officers") v = double(m.officers) / 1e3;
    else if (s == "fit") v = double(m.fit) / 10;
    else if (s == "led") v = double(m.led) / 10;
    else if (s == "courses") v = double(m.courses) / 1e3;
    else if (s == "rationed") v = double(m.rationed);
    else if (s == "crude") {                                    // oil out of the ground or the ship, before it is refined
        for (int k = Avgas; k <= FuelOil; ++k) v += double(m.made[k]) / 1e6;
        v *= 1000.0 / double(std::max<int64_t>(1, d.get("refinery_avgas") + d.get("refinery_petrol") + d.get("refinery_diesel") + d.get("refinery_fueloil")));
    } else if (s == "homegoods") { for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].kind == CivilGoods) v += double(m.built[i]) / 1e6; }
    else if (s == "begun.submarine") { for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].kind == Submarine) v += double(m.begun[i]) / 1000; }
    else if (s == "ordered") v = double(m.ordered) / 1e6;
    else if (a == "work") {                                     // who works where, Germans and others
        static const char* const id[kPools] = {"farm", "base", "arms", "build", "transport", "civil"};
        for (int p = 0; p < kPools; ++p) if (b == id[p]) v = double(m.men[p] + m.women[p] + m.foreign[p]) / 1e6;
    } else if (a == "need") v = double(m.hands[b == "base"]) / 1e6;
    else if (s == "arrears") { for (int64_t x : m.arrears) v += double(x) / 1e6; }
    else if (s == "free") v = double(m.freeEarned) / 1e3;
    else if (s == "clearing") v = double(m.clearing) / 1e3;
    else if (s == "exports") v = double(m.earned) / 1e3;
    else if (s == "imports") { for (int64_t x : m.spent) v += double(x) / 1e3; }
    else if (s == "exchange") v = double(m.exchange) / 1e3;
    else if (s == "outlay") v = double(m.outlay) / 1e3;
    else if (s == "debt") v = double(m.debt) / 1e6;
    else if (s == "prices") v = double(m.prices) / 10;
    else if (s == "divisions") v = m.divisions;
    else if (s == "power") v = m.power;
    else if (s == "manned") v = m.manned / 10.0;
    else if (s == "armed") v = m.armed / 10.0;
    else if (s == "supplied") v = m.supplied / 10.0;
    else if (s == "drilled") v = m.drilled / 10.0;
    else if (s == "airpower") v = m.planes;
    else if (s == "machines") v = m.machines / 10.0;
    else if (s == "stores") v = m.stores / 10.0;
    else if (s == "short.petrol") v = double(m.fuelAsked[1][ClaimArmy] - m.fuel[1][ClaimArmy]) / 1e6;
    else if (s == "short.avgas") v = double(m.fuelAsked[0][ClaimAir] - m.fuel[0][ClaimAir]) / 1e6;
    else if (a == "held") { int i = d.design(b); if (i < 0) return false; v = double(m.held[i]) / 1000; }
    else return false;
    return true;
}

// Output of the works follows shares we fitted, imports and fuel made follow tables of the same sources. The rest comes out of the rules.
bool follows(const std::string& s) {
    for (const char* in : {"ammo", "tanks", "aircraft", "kind.", "imported.", "made.avgas", "made.petrol", "made.diesel", "civil.petrol", "service.", "held.", "divisions"}) if (s.rfind(in, 0) == 0) return false;
    return true;
}

Comparison compare(const Economy& e, const Files& f) {
    Comparison c;
    char b[256];
    std::string last;
    c.text = "The run beside the sourced figures: means by month, or the value at the end of the period for stocks and strengths.\n";
    for (auto& h : f.history) {
        const int ends = e.months().empty() ? h.from - 1 : e.months().back().month;
        int to = std::min(h.to, ends), from = atEnd(h.id) ? to : h.from;
        if (h.from < monthOf(e.data->begins) || (h.to > ends && (atEnd(h.id) || h.from > to))) continue;
        double sum = 0, v = 0;
        bool known = true;
        for (int m = from; m <= to && known; ++m) known = value(e, *e.month(m), h.id, v), sum += v;
        if (!known) { c.text += "no such series: " + h.id + "\n"; continue; }
        Row r{h.id, h.from, h.to, h.value, sum / std::max(1, to - from + 1), &h};
        c.rows.push_back(r);
        if (h.id != last) { std::snprintf(b, sizeof b, "\n%-22s %-16s %12s %12s %7s  %s\n", h.id.c_str(), h.unit.c_str(), "history", "run", "%", "source"); c.text += b, last = h.id; }
        std::string when = monthName(h.from) + (h.to != h.from ? ".." + monthName(h.to) : "");
        std::snprintf(b, sizeof b, "%-22s %-16s %12.2f %12.2f %+6.0f%%  %s%s\n", "", when.c_str(), r.history, r.run, r.history ? 100 * (r.run / r.history - 1) : 0.0, h.source.c_str(), h.confidence == "low" ? " (low confidence)" : "");
        c.text += b;
    }
    // What the score is worth: a figure we put in, or fitted shares until it came out, proves nothing.
    int in[3] = {}, all[3] = {};
    for (auto& r : c.rows) { const int k = r.source->source == "ours" ? 2 : follows(r.series) ? 1 : 0; ++all[k], in[k] += std::fabs(r.run / r.history - 1) <= .20; }
    std::snprintf(b, sizeof b, "\nWithin 20 %%: %d of %d figures that were put in or fitted; %d of %d that follow from the rules; %d of %d that are ours.\n", in[0], all[0], in[1], all[1], in[2], all[2]);
    c.text += b;
    return c;
}

Economy run(const Files& f, int until, const std::function<void(Economy&)>& each) {
    Economy e;
    e.policy = f.start;
    e.begin(f.data);
    Replay r(f);
    while (e.today() < until) {
        Demand d = r.day(e);
        if (each) each(e);
        e.day(d);
    }
    return e;
}

// ---- Finding the historical shares ----------------------------------------------------------------------------
// The archives give what was produced, not how factory floor was shared out. So: try, compare each branch with its
// series, correct the share some months earlier, and repeat. Everything else in the file is left alone.
bool fit(const std::string& folder, const Files& f) {
    static const char* const uses[kUses] = {"ammo", "guns", "tanks", "trucks", "planes", "ships", "rail", "civil", "building", "export"};
    const Data& D = *f.data;
    int end = monthOf(dayOf({1945, 5, 1}));                 // or the month of the row fit_until, year times a hundred and month
    for (auto& [key, v] : D.tune) if (key == "fit_until") end = monthOf(dayOf({int(v / 100), int(v % 100), 1}));
    const int first = monthOf(D.begins), months = end - first;     // the lists below begin with the first month
    // What each branch should turn out in a month, in thousands of marks: pieces of the series times prices.
    std::vector<std::vector<double>> want(kShops, std::vector<double>(size_t(months), 0)), steelWant = want;
    auto series = [&](const char* id, int m) { m += first; double v = -1; for (auto& h : f.history) if (h.id == id && m >= h.from && m <= h.to) v = h.value; return v; };
    auto shell = [&](int m) { return D.get("shell_price") * D.steelShell(first + m) / D.steelShell(kBase); };        // thousands of marks for a thousand tonnes
    std::vector<Policy> mixes{size_t(months)};
    { Policy p = f.start; size_t c = 0; for (int m = 0; m < months; ++m) { for (; c < f.choices.size() && monthOf(f.choices[c].day) <= first + m; ++c) set(p, D, f.choices[c].key, f.choices[c].value); mixes[size_t(m)] = p; } }
    for (int m = 0; m < months; ++m) {
        double ammo = series("ammo", m);
        // 1944 has one figure for the year. Shells follow steel, so the year is spread half by the sourced steel of each month: ours.
        if (const double steel = series("steel", m); ammo > 0 && steel > 0 && first + m >= monthOf(dayOf({1944, 1, 1})) && first + m <= monthOf(dayOf({1944, 12, 1}))) {
            double year = 0;
            for (int k = monthOf(dayOf({1944, 1, 1})) - first, i = 0; i < 12; ++i) year += series("steel", k + i) / 12;
            ammo *= .5 + .5 * steel / std::max(1.0, year);
        }
        want[AmmoShop][size_t(m)] = (ammo < 0 ? 100 : ammo) * double(shell(m));
        steelWant[AmmoShop][size_t(m)] = (ammo < 0 ? 100 : ammo) * 1e6 * double(D.steelShell(first + m)) / 1000;
        for (int s = GunShop; s <= RailShop; ++s) {             // the mix rows are already thousands of marks a month
            double rm = 0, steel = 0;
            for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s) rm += mixes[size_t(m)].mix[i], steel += double(mixes[size_t(m)].mix[i]) * 1000 / double(D.designs[i].price) * double(D.designs[i].steel);
            // New models weigh more in the mix than their price, for the extra work; over the period of a series its pieces count.
            for (auto& h : f.history) if (h.id == (s == TankShop ? "tanks" : s == PlaneShop ? "aircraft" : "") && first + m >= h.from && first + m <= h.to) {
                double pieces = 0;
                for (int k = h.from - first; k <= std::min(h.to - first, months - 1); ++k) for (size_t i = 0; i < D.designs.size(); ++i)
                    if (D.designs[i].shop == s && (s == PlaneShop || (D.designs[i].kind >= LightTank && D.designs[i].kind <= TankHunter))) pieces += double(mixes[size_t(k)].mix[i]) * 1000 / double(D.designs[i].price) / (h.to - h.from + 1);
                if (pieces > 0) rm *= h.value / pieces, steel *= h.value / pieces;
            }
            want[size_t(s)][size_t(m)] = rm, steelWant[size_t(s)][size_t(m)] = steel;
        }
    }
    std::vector<std::vector<double>> push(kShops, std::vector<double>(size_t(months), 1)), more = push;        // of floor, of steel
    std::vector<Policy> plan(size_t(months), f.start), best;
    std::vector<int64_t> comb(size_t(months), 40000), bestComb;
    double least = 1e9;
    std::vector<double> total(size_t(months), 1.2e6), under(size_t(months), 6e6), made(size_t(months), 1.4e9);
    const int lead = int(D.get("floor_move_months"));
    Economy e;
    for (int round = 0; round < 40; ++round) {
        for (int m = 0; m < months; ++m) {
            Policy& p = plan[size_t(m)];
            const size_t now = size_t(m), then = size_t(std::min(months - 1, m + lead));
            double used = 0;
            for (int s = 0; s <= RailShop; ++s) {               // growing takes months, giving floor up does not
                double floor = 0;
                for (size_t k = now; k <= then; ++k) floor = std::max(floor, want[size_t(s)][k] * push[size_t(s)][k] / (double(D.productivity(first + int(k))) / 1000));
                p.floor[s] = int(std::lround(std::clamp(floor / total[now] * 1000, 1.0, 600.0))), used += p.floor[s];
            }
            // The civilian branch must at least keep the machines and the forces' own stores going.
            const double keep = std::clamp(1150 * (total[now] * double(D.get("machine_need")) / 1000 + under[now] * double(D.get("stores_per_man")) / 1000) / (double(D.productivity(first + m)) / 1000) / total[now], 60.0, 500.0);
            if (used > 1000 - keep) for (int s = 0; s <= RailShop; ++s) p.floor[s] = int(p.floor[s] * (1000 - keep) / used);
            p.floor[CivilShop] = int(std::max(keep, 1000 - used));
            double steel = 0;
            for (int s = 0; s <= RailShop; ++s) p.steel[s] = int(std::lround(std::clamp(steelWant[size_t(s)][now] * 1.05 * more[size_t(s)][now] / made[now] * 1000, 3.0, 600.0))), steel += p.steel[s];
            const double rest = std::max(150.0, 1000 - steel);
            // Machines, tools and parts need their steel before anything is built or sold.
            const auto& goods = *std::find_if(D.designs.begin(), D.designs.end(), [](const Design& g) { return g.shop == CivilShop; });
            const double parts = keep / 1000 * total[now] * double(D.productivity(first + m)) * double(goods.steel) / double(goods.price) * 1000 / made[now];
            p.steel[ForCivil] = int(std::max(rest * .4, std::min(parts, 300.0)));
            const double left = std::max(0.0, rest - p.steel[ForCivil]);
            p.steel[ForExport] = int(std::min(double(D.get("export_steel")) / made[now] * 1000, left * .4)), p.steel[ForBuilding] = int(left) - p.steel[ForExport];
            int all = 0;
            for (int x : p.steel) all += x;
            for (int& x : p.steel) x = int(int64_t(x) * 1000 / std::max(1, all));
        }
        e = run(f, dayOf(dateOfMonth(end)), [&](Economy& x) {
            const int m = std::min(months - 1, monthOf(x.today()) - first);
            auto& p = plan[size_t(m)];
            std::copy(p.steel, p.steel + kUses, x.policy.steel), std::copy(p.floor, p.floor + kShops, x.policy.floor), x.policy.comb = comb[size_t(m)];
        });
        double worst = 0, off = 0;
        for (int m = 0; m < months; ++m) {
            auto& b = *e.month(first + m);
            double all = 0;
            for (int64_t x : b.floor) all += double(x);
            under[size_t(m)] = double(b.service[0] + b.service[1] + b.service[2]), total[size_t(m)] = all, made[size_t(m)] = double(b.made[Steel]) * double(D.get("rolled")) / 1000;
            int64_t hands = b.men[Arms] + b.women[Arms] + b.foreign[Arms], need = int64_t(all * 1000 / double(D.get("rm_per_worker")) * 1.05);
            size_t before = size_t(std::max(0, m - 2));
            comb[before] = std::clamp<int64_t>(comb[before] + (need - hands) / 12, 0, 160000);
            comb[before] = comb[before] / 5000 * 5000;
            for (int s = 0; s <= RailShop; ++s) {
                double got = 0;
                if (s == AmmoShop) { for (int64_t x : b.shells) got += double(x) / 1e6 * double(shell(m)); }
                else for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s) got += double(s == Shipyard ? b.begun[i] : b.built[i]) / 1000 * double(D.designs[i].price) / 1000;
                double q = std::clamp(want[size_t(s)][size_t(m)] / std::max(1.0, got), .6, 1.6);
                if (m > 6 && m < 60) worst = std::max(worst, std::fabs(q - 1)), off += std::fabs(q - 1) / 53 / (RailShop + 1);
                push[size_t(s)][size_t(m)] = std::clamp(push[size_t(s)][size_t(m)] * std::pow(q, .4), .4, 2.2);
                // Where steel holds a branch back, floor does not help it.
                more[size_t(s)][size_t(m)] = std::clamp(more[size_t(s)][size_t(m)] * std::pow(q, b.tightest(Shop(s)) == BySteel && q > 1 ? .5 : q < 1 ? .3 : 0), .4, 2.0);
            }
        }
        if (off < least) least = off, best = plan, bestComb = comb;
        if (round % 10 == 0 || round == 39) std::printf("round %d: the branches are %.1f %% off in the mean, %.0f %% at worst (60 is the most this counts)\n", round + 1, off * 100, worst * 100);
    }
    plan = best, comb = bestComb;
    std::printf("kept the best round: %.1f %% off in the mean\n", least * 100);
    // Rewrite the file: everything but the old fitted rows, then the new ones, a value only where it changes.
    std::ifstream in(folder + "/choices_history.tsv");
    std::vector<std::string> keep;
    for (std::string s; std::getline(in, s);) if (s.find("\tfit\t") == std::string::npos && s.rfind("# Fitted", 0) != 0) keep.push_back(s);
    in.close();
    std::ofstream out(folder + "/choices_history.tsv");
    if (!out) { std::fprintf(stderr, "cannot write to %s\n", folder.c_str()); return false; }
    for (auto& s : keep) out << s << "\n";
    out << "# Fitted by out/economy --fit\n";
    std::map<std::string, int64_t> was;
    for (int m = 0; m < months; ++m) {
        auto put = [&](const std::string& key, int64_t v) { auto w = was.find(key); if (w != was.end() && w->second == v) return; was[key] = v; out << monthName(first + m) << "-01\t" << key << "\t" << v << "\t\tfit\t\n"; };
        for (int u = 0; u < kUses; ++u) put(std::string("steel.") + uses[u], plan[size_t(m)].steel[u]);
        for (int s = 0; s < kShops; ++s) put(std::string("floor.") + uses[s], plan[size_t(m)].floor[s]);
        put("comb", comb[size_t(m)]);
    }
    return true;
}

}  // namespace nation
