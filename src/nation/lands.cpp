#include "nation/lands.hpp"
#include "nation/build.hpp"
#include "nation/table.hpp"
#include <array>
#include <mutex>

namespace nation {
namespace {
constexpr int kFirst = 0, kSecond = dayOf(1939, 9, 1);         // the days of the two rows: 1 January 1936 and 1 September 1939
constexpr int kOwn = 21, kBought = 32;                          // models of a book: with the three of everybody 56 of the 64 there is room for, so that eight are left for what a player draws up

const char* const kKinds_[kKinds] = {"rifle", "mg", "mortar", "infantry_gun", "at_gun", "field_gun", "heavy_howitzer", "siege_gun", "flak_light", "flak_heavy", "light_tank", "medium_tank",
    "support_tank", "heavy_tank", "assault_gun", "tank_hunter", "carrier", "tractor", "truck", "fighter", "heavy_fighter", "bomber", "dive_bomber", "transport_plane", "other_plane",
    "submarine", "warship", "locomotive", "wagon", "civil_goods"};
const char* const kShops_[kShops] = {"ammo", "guns", "tanks", "trucks", "planes", "ships", "rail", "civil"};
// What a piece of its kind costs and takes: thousands of Reichsmark, kilograms of steel, light metal and rubber, months. By likeness to the models of data/nation/designs.tsv.
struct Usual { double price; int steel, aluminium, rubber, build; Shop shop; };
constexpr Usual kUsual[kKinds] = {
    {0.07, 22, 0, 0, 0, GunShop}, {0.52, 110, 0, 0, 0, GunShop}, {0.65, 200, 0, 0, 0, GunShop}, {5, 1500, 0, 0, 0, GunShop}, {6.5, 2300, 0, 0, 0, GunShop}, {19, 10500, 0, 0, 0, GunShop},
    {46, 34000, 0, 0, 0, GunShop}, {90, 65000, 0, 0, 0, GunShop}, {16, 3500, 0, 10, 0, GunShop}, {40, 30000, 0, 100, 0, GunShop}, {42, 12000, 0, 60, 0, TankShop}, {80, 22000, 100, 100, 0, TankShop},
    {100, 38000, 200, 110, 0, TankShop}, {250, 85000, 300, 200, 0, TankShop}, {90, 30000, 200, 100, 0, TankShop}, {65, 17000, 50, 80, 0, TankShop}, {24, 7000, 0, 200, 0, TankShop}, {20, 7000, 0, 260, 0, TruckShop},
    {8, 4200, 0, 140, 0, TruckShop}, {80, 5000, 1100, 40, 0, PlaneShop}, {150, 9000, 3200, 90, 0, PlaneShop}, {210, 11000, 3400, 130, 0, PlaneShop}, {105, 7000, 2300, 60, 0, PlaneShop},
    {190, 10000, 5500, 130, 0, PlaneShop}, {42, 2800, 700, 30, 0, PlaneShop}, {4000, 1700000, 7000, 2000, 13, Shipyard}, {11000, 20000000, 25000, 5000, 13, Shipyard}, {190, 110000, 0, 0, 0, RailShop},
    {7, 9500, 0, 0, 0, RailShop}, {1, 1100, 3, 0, 0, CivilShop}};

struct Sheet {                                  // rows of one of the tables, read once
    Table t;
    bool good = false;
};
const Table* sheet(const std::string& path) {
    static std::mutex one;
    static std::map<std::string, Sheet> all;
    std::lock_guard<std::mutex> l(one);
    Sheet& s = all[path];
    if (!s.good) { std::string why; s.t.read(path, why), s.good = true; }
    return &s.t;
}
std::string text(double v) {
    char b[48];
    if (std::abs(v - std::llround(v)) < 1e-9 && std::abs(v) < 1e15) std::snprintf(b, sizeof b, "%lld", static_cast<long long>(std::llround(v)));
    else std::snprintf(b, sizeof b, "%.6g", v);
    return b;
}
std::string date(int day) { const Date d = dateOf(day); char b[16]; std::snprintf(b, sizeof b, "%04d-%02d-%02d", d.year, d.month, d.day); return b; }
std::string month(int m) { const Date d = dateOfMonth(m); char b[16]; std::snprintf(b, sizeof b, "%04d-%02d", d.year, d.month); return b; }

struct Rows {                                   // a table that is being written
    std::string s;
    explicit Rows(const char* head) { for (const char* p = head; *p; ++p) s += *p == ' ' ? '\t' : *p; s += '\n'; }
    template <class... T> void add(const T&... v) { bool first = true; ((s += (first ? "" : "\t") + cell(v), first = false), ...), s += '\n'; }
    static std::string cell(const std::string& v) { return v; }
    static std::string cell(const char* v) { return v; }
    static std::string cell(double v) { return text(v); }
    static std::string cell(int v) { return std::to_string(v); }
};

struct Arm { std::string id, name; Kind kind = Rifle; int from = 0; double made[2] = {}, had[2] = {}, price = 0; };
struct Way { std::string id, name, who, by; Mat mat = Coal; double year[2] = {}, price = 0; int free = 0; };

// Everything that is reckoned out of the row for one day; kilotonnes and millions of Reichsmark a month.
struct State {
    std::map<std::string, double> v;
    double operator[](const char* k) const { const auto at = v.find(k); return at == v.end() ? 0 : at->second; }
};

double between(double a, double b, int day) { return a + (b - a) * std::clamp(double(day - kFirst) / (kSecond - kFirst), 0.0, 1.0); }
double after(double a, double b, int day) { return std::max(0.0, a + (b - a) * std::clamp(double(day - kFirst) / (kSecond - kFirst), 0.0, 1.35)); }        // what was growing goes on for some months: 1.35 is the end of 1940

bool same(const LandKind& a, const LandKind& b) {
    auto near = [](int x, int y, double part) { return std::abs(x - y) <= std::max(4.0, std::max(x, y) * part); };
    return a.sort == b.sort && a.local == b.local && near(a.men, b.men, 0.22) && near(a.guns, b.guns, 0.4) && near(a.tanks, b.tanks, 0.6);
}
std::string titled(const std::string& id, const std::string& adjective) {       // "Polish infantry division, 1936": "Infantry division"
    std::string s = id.substr(0, id.find(", 1936"));
    if (s.rfind(adjective + " ", 0) == 0) s = s.substr(adjective.size() + 1);
    if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}
}  // namespace

const std::vector<Seller>& sellers(const std::string& countries) {
    static const std::vector<Seller> all = [&] {
        std::vector<Seller> v;
        const Table& t = *sheet(countries + "/lands_sellers.tsv");
        for (size_t i = 0; i < t.rows.size(); ++i) {
            Seller s{t.at(i, "design"), t.at(i, "name"), t.at(i, "seller"), t.at(i, "note")};
            const int k = kindOf(t.at(i, "kind"));
            s.shells = t.at(i, "kind") == "shells";
            if (k < 0 && !s.shells) continue;
            s.kind = s.shells ? CivilGoods : Kind(k), s.price = t.number(i, "price"), s.first = int(t.number(i, "first")), s.month = int(t.number(i, "month")), s.until = 1 << 20;
            readDate(t.at(i, "from"), s.from);
            if (!t.at(i, "until").empty()) readDate(t.at(i, "until"), s.until);
            v.push_back(std::move(s));
        }
        return v;
    }();
    return all;
}

bool hasLand(const std::string& countries, const std::string& nation, std::string* id) {
    const Table& t = *sheet(countries + "/lands_words.tsv");
    for (size_t i = 0; i < t.rows.size(); ++i) if (t.at(i, "nation") == nation) { if (id) *id = t.at(i, "id"); return true; }
    return false;
}

bool makeLand(const std::string& countries, const std::string& nation, int day, const LandForces& forces, LandBook& out, std::string& error) {
    std::string me;
    if (!hasLand(countries, nation, &me)) { error = "no row for " + nation; return false; }
    // ---- What the tables say ----
    const Table &eco = *sheet(countries + "/lands_economy.tsv"), &words = *sheet(countries + "/lands_words.tsv"), &arms = *sheet(countries + "/lands_arms.tsv"), &trade = *sheet(countries + "/lands_trade.tsv"), &places = *sheet(countries + "/lands_regions.tsv");
    int row[2] = {-1, -1}, word = -1;
    for (size_t i = 0; i < eco.rows.size(); ++i) if (eco.at(i, "id") == me) row[eco.at(i, "start") >= "1939"] = int(i);
    for (size_t i = 0; i < words.rows.size(); ++i) if (words.at(i, "id") == me) word = int(i);
    if (row[0] < 0 && row[1] < 0) { error = "lands_economy.tsv has no row for " + me; return false; }
    for (int k : {0, 1}) if (row[k] < 0) row[k] = row[1 - k];
    auto col = [&](const char* c, int when) { return between(eco.number(size_t(row[0]), c), eco.number(size_t(row[1]), c), when); };
    const std::string adjective = words.at(size_t(word), "adjective");

    std::vector<Arm> own;
    for (size_t i = 0; i < arms.rows.size() && own.size() < size_t(kOwn); ++i) if (arms.at(i, "id") == me) {
        Arm a;
        a.id = arms.at(i, "design"), a.name = arms.at(i, "name"), a.price = arms.number(i, "price");
        const int k = kindOf(arms.at(i, "kind"));
        if (arms.at(i, "from") < "1901") a.from = dayOf(1901, 1, 1);
        else if (k < 0 || !readDate(arms.at(i, "from"), a.from)) { error = arms.where(i) + ": unknown kind or bad date"; return false; }
        a.kind = Kind(k), a.made[0] = arms.number(i, "made36"), a.made[1] = arms.number(i, "made39"), a.had[0] = arms.number(i, "had36"), a.had[1] = arms.number(i, "had39");
        if (a.from > kSecond) a.made[0] = a.made[1];            // a model that is not ready yet: at that rate from its day on
        if (a.price <= 0) a.price = kUsual[k].price;
        own.push_back(std::move(a));
    }
    std::vector<Way> ways;
    static const char* const mats[kMats] = {"coal", "ore", "steel", "copper", "aluminium", "rubber", "explosive", "avgas", "petrol", "diesel", "fueloil", "grain"};
    for (size_t i = 0; i < trade.rows.size(); ++i) if (trade.at(i, "id") == me) {
        Way w{trade.at(i, "route"), trade.at(i, "name"), trade.at(i, "who"), trade.at(i, "by")};
        std::string left;                                       // its partners of that day
        std::istringstream who(w.who);
        for (std::string n; std::getline(who, n, ';');) if (std::find(forces.gone.begin(), forces.gone.end(), n) == forces.gone.end()) left += (left.empty() ? "" : ";") + n;
        w.who = left.empty() ? w.who : left;
        w.year[0] = trade.number(i, "y36"), w.year[1] = trade.number(i, "y39"), w.price = trade.number(i, "price"), w.free = int(trade.number(i, "free"));
        const std::string good = trade.at(i, "good");
        if (good == "oil") {                                    // one line of the table, four goods of the books
            static const struct { Mat mat; const char *of, *id; double part, dear; } kinds[] = {{Petrol, "petrol", "petrol", 0.36, 1.35}, {Diesel, "gas oil", "diesel", 0.22, 0.95}, {FuelOil, "fuel oil", "fueloil", 0.40, 0.68}, {Avgas, "aviation spirit", "avgas", 0.02, 2.2}};
            for (auto& k : kinds) {
                Way q = w;
                q.mat = k.mat, q.id += std::string("_") + k.id, q.price *= k.dear;
                const std::string of = k.of;
                q.name = w.name == "Oil" ? std::string(1, char(std::toupper(static_cast<unsigned char>(of[0])))) + of.substr(1) : w.name.rfind("Oil ", 0) == 0 ? std::string(1, char(std::toupper(static_cast<unsigned char>(of[0])))) + of.substr(1) + w.name.substr(3) : w.name + ": " + of;
                for (double& y : q.year) y *= k.part;
                ways.push_back(std::move(q));
            }
            continue;
        }
        int m = -1;
        for (int k = 0; k < kMats; ++k) if (good == mats[k]) m = k;
        if (m < 0) { error = trade.where(i) + ": unknown good"; return false; }
        w.mat = Mat(m), ways.push_back(std::move(w));
    }

    // ---- The divisions: kinds that are alike are one kind for the works, fifteen at most ----
    struct Group { LandKind like; int there = 0; };
    std::vector<Group> groups;
    out.kind.assign(forces.kinds.size(), -1);
    std::vector<size_t> order;
    for (int pass : {0, 1}) for (size_t i = 0; i < forces.kinds.size(); ++i) if ((forces.kinds[i].there > 0) == (pass == 0)) order.push_back(i);
    for (size_t i : order) {
        const LandKind& k = forces.kinds[i];
        int best = -1;
        for (size_t g = 0; g < groups.size() && best < 0; ++g) if (same(groups[g].like, k)) best = int(g);
        // What is not there today can be raised, but not the troops that it had later in somebody else's country.
        if (best < 0 && groups.size() < 13 && (k.there || (k.men >= 3000 && k.id.find(" in ") == k.id.npos))) best = int(groups.size()), groups.push_back({k});
        if (best < 0) for (size_t g = 0; g < groups.size(); ++g) if (best < 0 || std::abs(groups[g].like.men - k.men) + (groups[g].like.sort != k.sort) * 20000 < std::abs(groups[size_t(best)].like.men - k.men) + (groups[size_t(best)].like.sort != k.sort) * 20000) best = int(g);
        if (best >= 0) groups[size_t(best)].there += k.there;
        out.kind[i] = best;
    }
    if (groups.empty()) groups.push_back({LandKind{"Guards", "Guards", 1000, 50, 5, 0, 0, 0, 1, 5, true, 0}});
    // What one of a kind has. Men, guns, tanks and lorries are those of the chart; small arms by the head, as the armies of the time had them: ours.
    auto needs = [&](const LandKind& k) {
        std::array<int, kKinds> n{};
        const bool foot = k.sort == 0 || k.sort == 2 || k.sort == 5;
        n[Rifle] = int(k.men * (foot ? 0.64 : 0.52)), n[MachineGun] = int(k.men * 0.025), n[Mortar] = k.battalions * 5, n[AntiTank] = k.antiTank;
        n[HeavyHowitzer] = k.guns >= 30 ? k.guns / 5 : 0, n[FieldGun] = k.guns - n[HeavyHowitzer];
        n[LightTank] = k.tanks, n[Tractor] = k.trucks / 14, n[Truck] = k.trucks - n[Tractor], n[FlakLight] = k.men > 9000 && k.antiTank > 20 ? 4 : 0;
        return n;
    };
    std::array<double, kKinds> stand{};                         // with the troops
    for (auto& g : groups) { const auto n = needs(g.like); for (int k = 0; k < kKinds; ++k) stand[size_t(k)] += double(n[size_t(k)]) * g.there; }
    stand[Fighter] = forces.planes[0], stand[Bomber] = forces.planes[1], stand[DiveBomber] = forces.planes[2], stand[OtherPlane] = forces.planes[3], stand[TransportPlane] = forces.planes[4];
    // A kind that the divisions have and no row of the arms names: what they carry and a tenth more, and nobody makes it.
    auto has = [&](int k) { return std::any_of(own.begin(), own.end(), [&](auto& a) { return a.kind == k || (k == LightTank && a.kind == MediumTank) || (k == Bomber && a.kind == DiveBomber) || (k == Fighter && a.kind == Heavyfighter); }); };
    for (int k = 0; k < kKinds; ++k) if (stand[size_t(k)] >= 1 && !has(k) && own.size() < size_t(kOwn)) {
        Arm a;
        a.id = std::string(kKinds_[k]) + "_x", a.name = kKindName[k], a.kind = Kind(k), a.from = dayOf(1930, 1, 1), a.price = kUsual[k].price, a.had[0] = a.had[1] = std::ceil(stand[size_t(k)] * 1.1);
        if (!a.name.empty()) a.name[0] = char(std::toupper(static_cast<unsigned char>(a.name[0])));
        own.push_back(std::move(a));
    }

    // ---- What it makes, uses, buys and sells on a day ----
    auto steelOf = [&](const Arm& a) { return double(kUsual[a.kind].steel) * std::clamp(a.price / kUsual[a.kind].price, 0.5, 2.0); };
    auto made = [&](const Arm& a, int when) { return when < a.from ? 0 : after(a.made[0], a.made[1], when); };
    const double rm = 195;                                      // Reichsmark of work a hand does in a month
    auto state = [&](int when) {
        State s;
        auto& v = s.v;
        std::array<double, kMats> net{};                        // bought less sold
        double cost = 0, paid = 0, sales = 0, taken = 0;        // of all of these, and of that in free currency
        for (auto& w : ways) {
            const double kt = after(w.year[0], w.year[1], when) / 12, one = between(w.year[0], w.year[1], when) / 12, n = w.year[1] < 0 || w.year[0] < 0 ? one : std::max(0.0, kt), mrm = n * w.price / 1000;
            net[w.mat] += n;
            if (n > 0) cost += mrm, paid += mrm * w.free / 1000; else sales -= mrm, taken -= mrm * w.free / 1000;
        }
        const double active = col("active", when), metal = col("metal", when), steel = std::max(0.0, col("steel", when)) / 12;
        // The floor of the metal trades, and the arms on it.
        std::array<double, kShops> floor{}, metalFor{};
        double light = 0, rubber = 0;
        for (auto& a : own) {
            const double n = made(a, when);
            const Shop sh = kUsual[a.kind].shop;
            floor[sh] += n * a.price / 1000, metalFor[sh] += n * steelOf(a) / 1e6;      // MRM, kt
            light += n * kUsual[a.kind].aluminium / 1e6, rubber += n * kUsual[a.kind].rubber / 1e6;
        }
        const double ammo = std::max(0.0005, col("ammo", when)) * (forces.war ? 1.8 : 1.0);       // a second shift; whoever is at peace gets it with the war (war_shifts)
        floor[AmmoShop] = ammo * 3.3, metalFor[AmmoShop] = ammo * 3.4;
        const double locos = std::max(1.0, col("locos", when)), wagons = std::max(10.0, col("wagons", when));
        v["loco"] = locos * 0.0015, v["wagon"] = wagons * 0.0016;       // what replaces the worn out
        floor[RailShop] = v["loco"] * 0.19 + v["wagon"] * 0.007, metalFor[RailShop] = v["loco"] * 0.11 + v["wagon"] * 0.0095;
        double all = metal * rm / 1000, armed = 0;
        for (int k = 0; k < CivilShop; ++k) floor[size_t(k)] = floor[size_t(k)] * 1.12 + 0.004, armed += floor[size_t(k)];
        if (all < armed * 1.9) all = armed * 1.9;               // whoever makes so many arms has the hands for it
        floor[CivilShop] = all - armed;
        for (int k = 0; k < kShops; ++k) v[std::string("floor.") + kShops_[k]] = floor[size_t(k)];
        v["floor"] = all, v["metal"] = all * 1000 / rm;
        light += floor[CivilShop] * 0.003;                      // three kilograms in a thousand marks of goods
        // Steel: rolled out of its own works and bought; what is left over from arms, rails and building the trades turn into goods.
        const double rolled = std::max(0.05, steel * 0.76 + net[Steel]);
        double used = 0;
        for (int k = 0; k < CivilShop; ++k) used += metalFor[size_t(k)] *= 1.1;
        const double building = rolled * 0.24, upkeep = building * 0.4, rest = std::max(rolled * 0.16, rolled - used - building);
        for (int k = 0; k < CivilShop; ++k) v[std::string("steel.") + kShops_[k]] = metalFor[size_t(k)];
        v["steel.civil"] = rest, v["steel.building"] = building, v["rolled"] = rolled, v["upkeep"] = upkeep;
        v["steel"] = std::max(0.02, steel);
        v["civil_steel"] = std::clamp(rest / floor[CivilShop] * 1000, 40.0, 1400.0);     // kg to a thousand marks of goods
        // Coal.
        const double mines = col("coal", when) / 12, burnt = std::max(0.3, mines * 0.93 + net[Coal]), furnace = std::min(burnt * 0.55, steel * 1.5), left = burnt - furnace;
        v["mines"] = std::max(0.01, mines), v["miners"] = std::max(0.1, col("miners", when)), v["coal_steel"] = steel > 0.01 ? furnace / steel * 1000 : 1500;
        v["coal_rail"] = std::min(left * 0.3, locos * 0.075), v["coal_homes"] = left * 0.22, v["coal_power"] = left - v["coal_rail"] - v["coal_homes"];
        // Iron: ore of its own and bought, and as much scrap as its works melt besides.
        const double mined = col("ore", when) / 12, iron = std::max(0.0, mined + net[Ore]);
        const double part_ = steel > 0.01 ? iron / steel * 1000 * 0.99 : 0;            // below thirty in a thousand they melt what scrap they find at home
        v["ore_steel"] = part_ < 30 ? 1 : std::min(part_, 1050.0), v["ore"] = std::max({0.002, steel * 0.003, mined});
        // Oil.
        const double oil = col("oil", when) / 12, crude = col("crude", when) / 12;
        v["oil"] = oil, v["crude"] = std::max(0.002, crude);
        // The rest.
        v["copper"] = col("copper", when) / 12, v["aluminium"] = std::max(0.0005, col("aluminium", when) / 12);
        double arming = 0;
        for (int k = 0; k < CivilShop; ++k) if (k != AmmoShop) arming += metalFor[size_t(k)] / (k == RailShop ? 4 : 1);
        const double arms_ = (arming + rest / 4) * 0.0214 + ammo * 3.4 * 0.04;
        v["copper_civil"] = std::max(0.002, v["copper"] + net[Copper] - arms_) * rolled / (4 * rest),      // the engine reckons it by the steel that goods get, a quarter of all being usual v["copper_short"] = std::max(0.0, arms_ + 0.002 - v["copper"] - net[Copper]);
        v["rubber_civil"] = std::max(0.001, net[Rubber] - rubber * 1.1), v["rubber_short"] = std::max(0.0, rubber * 1.1 + 0.001 - net[Rubber]);
        v["light_short"] = std::max(0.0, light * 1.15 - v["aluminium"] - net[Aluminium]);
        v["powder"] = std::max(0.0002, ammo * 0.26 * 1.12), v["ammo"] = ammo;
        // Bread.
        v["harvest"] = col("harvest", when), v["grain"] = std::max(0.5, v["harvest"] / 12 + net[Grain]);
        // What it earns pays for what is in these lines and, with the rest, for cotton, metals, machines and all else.
        cost += v["copper_short"] * 0.46 + v["rubber_short"] * 0.85 + v["light_short"] * 1.1, paid += v["copper_short"] * 0.32 + v["rubber_short"] * 0.7 + v["light_short"] * 0.8;
        const double exports = col("exports", when) / 12, goods = std::max(exports * 0.12, exports - sales), free = col("free", when) / 1000, others = std::max(exports * 0.18, exports - cost);
        v["exports"] = goods, v["others"] = others, v["gap"] = goods + sales - cost - others;           // what is lacking comes by its ships, its emigrants and its loans
        const double open = goods * free + taken;
        v["free_rest"] = std::clamp((open - paid) / others, 0.08, 0.85);
        v["gap_free"] = paid + others * v["free_rest"] - open;  // to be found in free currency besides
        v["gap_bound"] = -v["gap"] - v["gap_free"];
        v["active"] = active, v["gold"] = col("gold", when), v["budget"] = col("budget", when) / 12;
        // Railways: so many loads as its wagons carry when nine in ten are asked for.
        const double loads = wagons / 7.6, coalLoads = v["mines"] * 1e6 / 30.4 * 0.7 / 18000 + v["steel"] * 1e6 / 30.4 * 4 / 18000;
        v["wagons"] = wagons, v["locos"] = locos, v["turn"] = coalLoads > loads * 0.55 ? wagons / (coalLoads / 0.55) : 7.6;
        const double can = wagons / v["turn"], free_ = std::max(can * 0.2, can * 0.86 - coalLoads) * 30.4;
        v["loads_industry"] = free_ * 0.58, v["loads_food"] = free_ * 0.42, v["loads_loco"] = can / locos * 1030;
        return s;
    };
    const State now = state(day);
    const bool war = forces.war;
    const int begins = monthOf(day), last = std::max(begins + 1, monthOf(dayOf(1940, 12, 1)));

    // ---- Models ----
    Rows designs("id name kind shop from price_rm steel_kg aluminium_kg rubber_kg build_months learn stock fielded abroad source note");
    std::array<double, kKinds> total{};
    auto had = [&](const Arm& a) { return std::max(0.0, day < a.from && a.had[0] <= 0 ? 0 : between(a.had[0], a.had[1], day)); };
    auto like = [&](int k) { return k == MediumTank ? int(LightTank) : k == Heavyfighter ? int(Fighter) : k; };
    for (auto& a : own) total[size_t(like(a.kind))] += had(a);
    // Dive bombers and bombers fill each other's places if only one of them is there.
    for (auto [a, b] : {std::pair{DiveBomber, Bomber}, {Bomber, DiveBomber}, {TransportPlane, OtherPlane}}) if (stand[a] > 0 && total[a] <= 0) stand[b] += stand[a], stand[a] = 0;
    std::vector<const Seller*> market;
    for (auto& s : sellers(countries)) if (!s.shells && s.until > day && market.size() < size_t(kBought) && std::none_of(market.begin(), market.end(), [&](auto* q) { return q->design == s.design; }) && std::none_of(own.begin(), own.end(), [&](auto& a) { return a.id == s.design; })) market.push_back(&s);
    for (auto& a : own) {
        const int k = like(a.kind);
        const double n = std::floor(had(a)), share = total[size_t(k)] > 0 ? std::min(1.0, stand[size_t(k)] / total[size_t(k)]) : 0, with = k >= Submarine ? n : std::floor(n * share);
        const Usual& u = kUsual[a.kind];
        const double size = std::clamp(a.price / u.price, 0.5, 2.0);
        designs.add(a.id, a.name, kKinds_[a.kind], kShops_[u.shop], date(a.from), a.price * 1000, u.steel * size, u.aluminium * size, u.rubber * size, u.build, 0, n - with, with, a.made[0] + a.made[1] > 0 ? 0 : 1, "table", "");      // what no works of its own ever made it can only buy
    }
    for (auto* s : market) { const Usual& u = kUsual[s->kind]; designs.add(s->design, s->name, kKinds_[s->kind], kShops_[u.shop], date(s->from), s->price * 1000, u.steel, u.aluminium, u.rubber, 0, 0, 0, 0, 1, "table", ""); }
    designs.add("loco", "Locomotive", "locomotive", "rail", "1930-01", 190000, 110000, 0, 0, 0, 0, 0, 0, 0, "rule", "");
    designs.add("wagon", "Goods wagon", "wagon", "rail", "1930-01", 7000, 9500, 0, 0, 0, 0, 0, 0, 0, "rule", "");
    designs.add("civil", "Goods for civilians", "civil_goods", "civil", "1930-01", 1000, now["civil_steel"], 3, 0, 0, 0, 0, 0, 0, "rule", "");
    out.shelf["designs.tsv"] = designs.s;

    // ---- Kinds of division ----
    Rows types("id name men horses weeks equipment start division service becomes turns offer since");
    int armoured = -1;
    for (size_t g = 0; g < groups.size(); ++g) if (groups[g].like.sort == 4 || (armoured < 0 && groups[g].like.sort == 3)) armoured = int(g);
    for (size_t g = 0; g < groups.size(); ++g) {
        const LandKind& k = groups[g].like;
        const auto n = needs(k);
        std::string gear;
        for (int i = 0; i < kKinds; ++i) if (n[size_t(i)] > 0) gear += (gear.empty() ? "" : " ") + std::string(kKinds_[i]) + "=" + std::to_string(n[size_t(i)]);
        static const int weeks[6] = {16, 20, 18, 20, 24, 10};
        types.add("t" + std::to_string(g), titled(k.id, adjective), k.men, k.horses, k.local ? 6 : weeks[std::clamp(k.sort, 0, 5)], gear, groups[g].there, k.men >= 1500 ? 1 : 0, "army", "",
            k.sort == 1 && armoured >= 0 ? "t" + std::to_string(armoured) : std::string(), k.local || k.sort == 5 || k.men < 3000 ? "" : k.sort == 3 || k.sort == 4 ? "armoured" : "infantry", "");
    }
    out.shelf["types.tsv"] = types.s;

    // ---- The first day ----
    Rows start("key value unit");
    auto put = [&](const std::string& k, double v, const char* unit = "") { start.add(k, v, unit); };
    const double active = now["active"], oil = now["oil"], ammo = now["ammo"];
    const double until = (8 - dateOf(day).month + 12) % 12 + (dateOf(day).month == 8 ? 12 : 0);     // months to the next harvest
    put("stock.coal", now["mines"] * 0.4 + (now["coal_rail"] + now["coal_power"]) * 0.8, "kt"), put("stock.ore", now["steel"] * now["ore_steel"] / 1000 * 2.5, "kt"), put("stock.steel", now["rolled"] * 1.0, "kt");
    put("stock.copper", (now["copper_civil"] + ammo * 0.14) * 4, "kt"), put("stock.aluminium", now["light_short"] * 5 + now["aluminium"] * 1.5, "kt"), put("stock.rubber", (now["rubber_civil"] + now["rubber_short"]) * 5, "kt"), put("stock.explosive", ammo * 1.6, "kt");
    put("stock.avgas", oil * 0.02 * 7 + 0.3, "kt"), put("stock.petrol", oil * 0.36 * 3, "kt"), put("stock.diesel", oil * 0.22 * 3, "kt"), put("stock.fueloil", oil * 0.40 * 3, "kt"), put("stock.grain", now["grain"] * (until + 0.8), "kt");
    // Shells laid by, to so many barrels: the measure of the rule is ours, by what Poland and France had; how far a country came up to it stands in its row.
    const double laid = col("store", day) / 1000;
    put("shells.small", total[Rifle] * 16e-6 * laid, "kt"), put("shells.light", total[FieldGun] * 14e-3 * laid, "kt"), put("shells.heavy", total[HeavyHowitzer] * 22e-3 * laid, "kt");
    put("shells.armour", (total[AntiTank] * 0.5e-3 + total[LightTank] * 0.12e-3) * laid, "kt"), put("shells.flak", (total[FlakHeavy] * 8e-3 + total[FlakLight] * 2e-3) * laid, "kt"), put("shells.bombs", (total[Bomber] + total[DiveBomber]) * 11e-3 * laid, "kt");
    put("capacity.mines", now["mines"], "kt"), put("capacity.oremines", now["ore"], "kt"), put("capacity.steelworks", now["steel"], "kt"), put("capacity.synthetic", 0.001, "kt"), put("capacity.refinery", now["crude"], "kt"), put("capacity.buna", 0.0001, "kt"), put("capacity.smelters", now["aluminium"], "kt"), put("capacity.powder", now["powder"], "kt");
    for (int k = 0; k < kShops; ++k) put(std::string("floor.") + kShops_[k], now[(std::string("floor.") + kShops_[k]).c_str()], "MRM");
    // Who works at what: the farms and the metal trades by the row, mines and works by what they make, the others share the rest.
    const double farm = active * col("farm", day) / 1000, women = col("women", day) / 1000, chemists = active * 0.006, base = now["miners"] + now["steel"] * 0.2 + chemists * 1.1, transport = active * 0.035, build = active * 0.045, idle = col("idle", day), army = double(forces.men) / 1000 * (war ? 1.12 : 1.06);
    const double civil = std::max(active * 0.08, active - farm - now["metal"] - base - transport - build - idle - (war ? 0.75 * army : 0));
    const double all = active * women, her[6] = {farm * std::min(0.5, women * 1.1), base * 0.02, now["metal"] * 0.07, build * 0.01, transport * 0.04, 0}, there = her[0] + her[1] + her[2] + her[3] + her[4], hers = std::clamp(all - there, civil * 0.1, civil * 0.6);
    const double pool[6] = {farm, base, now["metal"], build, transport, civil};
    static const char* const pools[6] = {"farm", "base", "arms", "build", "transport", "civil"};
    for (int k = 0; k < 6; ++k) { const double w = k == 5 ? hers : her[k]; put(std::string("men.") + pools[k], pool[k] - w, "thousand"), put(std::string("women.") + pools[k], w, "thousand"), put(std::string("foreign.") + pools[k], 0); }
    const double navy = std::min(30.0, 0.09 * total[Warship] + 0.05 * total[Submarine]), air = (total[Fighter] + total[Bomber] + total[OtherPlane] + total[DiveBomber]) * 0.012;
    put("service.army", army, "thousand"), put("service.air", air, "thousand"), put("service.navy", navy, "thousand");
    put("rm_per_worker", rm), put("shell_price", 3300), put("powder_per_shell", 260), put("copper_home", std::max(now["copper"], day < kSecond ? col("copper", kSecond) / 12 * 0.6 : 0), "kt"), put("copper_civil", now["copper_civil"], "kt"), put("rubber_civil", now["rubber_civil"], "kt");
    put("ore_per_steel", now["ore_steel"]), put("lean_ore", 1000), put("lean_loss", 0), put("rolled", 760), put("ore_flow", 0, "kt"), put("ore_days", 40), put("steel_returned", 700), put("steel_buffer_days", 35), put("export_steel", std::max(0.0001, now["rolled"] * 1e-4), "kt");
    put("synthetic_liquid", 833), put("refinery_avgas", 20), put("refinery_petrol", 300), put("refinery_diesel", 220), put("refinery_fueloil", 400), put("mines_own_coal", 70);
    put("coal_railway", now["coal_rail"], "kt"), put("coal_power", now["coal_power"], "kt"), put("coal_homes", now["coal_homes"], "kt"), put("coal_export", 0.001, "kt"), put("coal_per_steel", now["coal_steel"]), put("coal_per_oil", 4500);
    put("miners_per_mt", now["miners"] * 1e6 / now["mines"]), put("steelmen_per_mt", 200000), put("chemists", chemists * 1000), put("chemists_more", chemists * 50);
    put("wagons", now["wagons"]), put("locomotives", now["locos"]), put("wagon_turn", now["turn"] * 1000), put("loads_per_locomotive", now["loads_loco"]);
    put("loads_army", army * (war ? 60 : 22)), put("loads_industry", now["loads_industry"]), put("loads_food", now["loads_food"]), put("coal_by_rail", 700), put("front_turn", 4600), put("transport_workers", transport, "thousand"), put("wagon_wear", 1600), put("locomotive_wear", 1500), put("rail_metres_per_1000", 500), put("region_recovery", 80);
    put("avgas_reserve", 1400), put("diesel_reserve", 800), put("bomb_repair", 12), put("steel_per_builder", now["steel.building"] * 1e6 / (build * 1000)), put("upkeep_steel", now["upkeep"], "kt");
    static const std::pair<const char*, int> cost[] = {{"mines", 900}, {"oremines", 2500}, {"steelworks", 7000}, {"synthetic", 11000}, {"refinery", 3000}, {"buna", 45000}, {"smelters", 18000}, {"powder", 9000}, {"floor", 3300}}, lead[] = {{"mines", 12}, {"oremines", 10}, {"steelworks", 18}, {"synthetic", 18}, {"refinery", 9}, {"buna", 15}, {"smelters", 12}, {"powder", 10}, {"floor", 9}};
    for (auto& [k, v] : cost) put(std::string("cost_") + k, v);
    for (auto& [k, v] : lead) put(std::string("lead_") + k, v);
    put("floor_grow_most", 80), put("floor_grow_least", std::max(8.0, now["floor"] * 1.4)), put("floor_useful_most", 380), put("machine_wear", 22), put("machine_need", 50), put("stores_per_man", 9), put("parts_share", 420), put("floor_move_most", 90), put("floor_move_kept", 880), put("floor_move_months", 4), put("retool_months", 2), put("ships_under_construction", 420);
    put("comfort_floor", 600), put("civil_fuel_least", 190), put("civil_fuel_loss", 160), put("farm_diesel_least", 0), put("farm_diesel_loss", 0), put("armed_enough", 800), put("supplied_enough", 800), put("new_men", active * 0.16), put("farm_exempt", 560), put("farm_workers", farm, "thousand"), put("shells_wasted", 12), put("urgent_share", 500);
    put("grain_head", 29), put("foreign_peace", 0, "thousand"), put("foreign_food", 650), put("forces_food", 500), put("asked_over", 1150), put("training_months", 3), put("trades_need", 80);
    put("trained_reserve", war ? std::max(0.0, col("trained", day) - army) * 160 + army * 25 : army * 60), put("recruits_in_training", war ? army * 30 : 0), put("comb_to_base", 250), put("wounded_return", 700), put("wounded_discharged", 87), put("civil_workers", civil, "thousand"), put("civil_goods_1939", now["floor.civil"] * 700), put("cohort_fit", 430);
    put("grain_need", now["grain"] * 0.97, "kt"), put("harvest", now["harvest"], "kt"), put("nitrogen_to_powder", 0);
    const double home = oil * 0.05;
    put("petrol_home_army", home * (war ? 1.2 : 0.5), "kt"), put("diesel_home_army", home * (war ? 0.3 : 0.08), "kt"), put("petrol_air_force", home * 0.08, "kt"), put("avgas_training", oil * 0.013, "kt"), put("fueloil_navy", std::min(oil * 0.15, 0.05 * total[Warship]) * (war ? 1.8 : 1), "kt"), put("diesel_navy", 0.03 * total[Submarine], "kt");
    put("petrol_civil", oil * (war ? 0.22 : 0.33), "kt"), put("diesel_civil", oil * (war ? 0.16 : 0.205), "kt"), put("fueloil_civil", oil * (war ? 0.26 : 0.33), "kt"), put("avgas_per_sortie", 900), put("sorties_per_plane", 500);
    put("squadrons_fighters", stand[Fighter]), put("squadrons_heavy_fighters", 0), put("squadrons_bombers", stand[Bomber]), put("squadrons_dive_bombers", stand[DiveBomber]), put("squadrons_transports", stand[TransportPlane]);
    const double term = std::max(3.0, col("term", day)), births = col("births", day), klass = std::min(births * 0.43 * 0.85, army / term * 12);
    put("idle", idle, "thousand"), put("reserve", births * 0.45, "thousand"), put("reserve_served", std::max(1.0, col("trained", day) - (war ? army : 0)), "thousand"), put("officers", army * (war ? 28 : 46)), put("reserve_officers", col("trained", day) * 14), put("cadets", army * 1.6), put("officers_other", 0), put("officers_lost", army * 0.05), put("officers_of_class", 35), put("officers_joined", 29), put("officers_peace", 44), put("officers_war", 22);
    put("winter_build", 700), put("trades_hire", 35), put("aircraft_worn", 14), put("aircraft_retired", 8), put("fit_least", 450);
    double full = 0;
    for (auto& g : groups) full += double(g.like.men) * g.there;
    put("peace_strength", full > 0 ? std::clamp(double(forces.men) / full * 1000, 60.0, 1000.0) : 600), put("ration_at", 1300), put("winter_other", 18), put("hired_of", 9);
    put("export_free", col("free", day)), put("export_dumped", 800);
    for (const char* k : {"free_metals", "free_food", "free_fibres", "free_rest"}) put(k, now["free_rest"] * 1000);
    put("swap_dearer", 1200);
    for (auto& [k, v] : {std::pair{"swap_food", 700}, {"swap_fibres", 400}, {"swap_ore", 500}, {"swap_oil", 400}, {"swap_metals", 500}, {"swap_rubber", 200}, {"swap_rest", 800}}) put(k, v);
    put("class_serving", klass, "thousand"), put("class_age", dateOf(day).month >= 10 ? dateOf(day).month - 10 : dateOf(day).month + 2), put("class_before", term > 14 ? klass * 0.9 : 0.001, "thousand");
    put("exchange", std::max(1.0, now["gold"]), "MRM"), put("exchange_kept", std::max(0.3, now["gold"] * 0.55), "MRM"), put("abroad_metals", now["others"] * 0.08, "MRM"), put("abroad_food", now["others"] * 0.14, "MRM"), put("abroad_fibres", now["others"] * 0.33, "MRM"), put("abroad_rest", now["others"] * 0.45, "MRM"), put("abroad_grows", 0);
    double workshop = 0;
    for (int k = 0; k < Shipyard; ++k) workshop += now[(std::string("floor.") + kShops_[k]).c_str()];
    put("soldier_costs", std::clamp((now["budget"] - workshop) * 1000 / std::max(1.0, army + air + navy), 25.0, 160.0)), put("fort_costs", 200), put("credit", now["budget"] * 0.25, "MRM"), put("price_weight", 3e7 * std::clamp(active / 9000, 0.05, 2.0));
    put("norm.synthetic", 0.001, "kt"), put("norm.powder", now["powder"], "kt");
    if (war) put("at_war", 1);
    put("buys_in_war", 1), put("called_at", 21), put("called_most", col("trained", day) * 1.05, "thousand"), put("recall_ready", 1), put("stores_bought", 200), put("flight", now["gold"] * 0.05, "MRM"), put("home_prices", 1000), put("trucks_home", 60), put("gold_from", 60), put("trains_usual", war ? 60 : 10), put("by_region", 1);
    // Once war has come: the army on wheels and rails, less for everybody else.
    if (!war) {
        put("war.loads_army", std::max(army, col("trained", day) * 0.8) * 60), put("war.petrol_home_army", home * 1.2, "kt"), put("war.diesel_home_army", home * 0.3, "kt"), put("war.petrol_civil", oil * 0.22, "kt"), put("war.diesel_civil", oil * 0.16, "kt"), put("war.fueloil_civil", oil * 0.26, "kt"), put("war.fueloil_navy", std::min(oil * 0.15, 0.05 * total[Warship]) * 1.8, "kt"), put("war.avgas_training", oil * 0.015, "kt"), put("war.trains_usual", 60), put("war.shell_price", 3300), put("war_shifts", 1400);
    }
    out.shelf["start.tsv"] = start.s;

    // ---- Where it works ----
    Rows regions("id name mines oremines steelworks synthetic refinery buna smelters powder floor held working taken_from own_ore moves");
    out.regions.clear();
    double sums[3] = {};                                        // what none of its rows has stands where the workshops are
    static const char* const heavy[3] = {"mines", "ore", "steel"};
    for (size_t i = 0; i < places.rows.size(); ++i) if (places.at(i, "id") == me) for (int k = 0; k < 3; ++k) sums[k] += places.number(i, heavy[k]);
    for (size_t i = 0; i < places.rows.size(); ++i) if (places.at(i, "id") == me) {
        const double f = places.number(i, "floor");
        regions.add(places.at(i, "region"), places.at(i, "name"), sums[0] > 0 ? places.number(i, "mines") : f, sums[1] > 0 ? places.number(i, "ore") : f, sums[2] > 0 ? places.number(i, "steel") : f, f, places.number(i, "refinery"), f, f, f, f, 1000, 1000, "", 0, 0);
        LandRegion r{places.at(i, "region"), {}};
        std::istringstream towns(places.at(i, "towns"));
        for (std::string one; std::getline(towns, one, ';');) if (const size_t digit = one.find_first_of("-0123456789"); digit != std::string::npos) { double lon = 0, lat = 0; if (std::sscanf(one.c_str() + digit, "%lf %lf", &lon, &lat) == 2) r.towns.push_back({lon, lat}); }
        out.regions.push_back(std::move(r));
    }
    if (out.regions.empty()) regions.add("land", nation, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, "", 0, 0), out.regions.push_back({"land", {}});
    out.shelf["regions.tsv"] = regions.s;

    // ---- What comes and goes ----
    Rows routes("id name good from until jan feb mar apr may jun jul aug sep oct nov dec price free pay open sea blockade dial who by"), curves("id month value unit");
    auto route = [&](const std::string& id, const std::string& name, Mat m, double kt, double price, int free, const std::string& who, const std::string& by) {
        const std::string n = text(kt);
        routes.add(id, name, mats[m], "", "", n, n, n, n, n, n, n, n, n, n, n, n, price, free, 0, 1, "", "", 1, who, by);
    };
    for (auto& w : ways) {
        const double at = between(w.year[0], w.year[1], day) / 12;
        if (std::abs(w.year[0]) + std::abs(w.year[1]) < 1e-9) continue;
        const double most = std::abs(at) > 1e-6 ? at : w.year[1] / 12;
        route(w.id, w.name, w.mat, most, w.price, w.free, w.who, w.by);
        for (int m = begins; m <= last; m += 3) curves.add("route." + w.id, month(m), std::clamp(between(w.year[0], w.year[1], dayOf(dateOfMonth(m))) / 12 / most * 1000, 0.0, 9000.0), "");
    }
    const std::string overseas = "United States;United Kingdom;Belgium";
    const State soon = state(day + 365);                        // enough for a year in which the works grow, and what they sell with them
    auto more = [&](const char* k) { return std::max(now[k], soon[k]) > 0 ? std::max(now[k], soon[k]) * 1.25 : 0; };
    if (more("copper_short") > 0) route("copper_more", "Copper", Copper, more("copper_short"), 460, 700, overseas, "ship");
    if (more("rubber_short") > 0) route("rubber_more", "Rubber", Rubber, more("rubber_short"), 850, 850, "United Kingdom;Netherlands", "ship");
    if (more("light_short") > 0) route("light_more", "Light metal", Aluminium, more("light_short"), 1150, 700, "Switzerland;Germany;Norway", "");
    out.shelf["routes.tsv"] = routes.s;

    curves.add("productivity", month(begins), 1000, ""), curves.add("steel_shell", month(begins), 3400, ""), curves.add("copper_shell", month(begins), 40, ""), curves.add("copper_arms", month(begins), 21.4, ""), curves.add("foreign", month(begins), 0, "thousand"), curves.add("camps", month(begins), 0, "thousand"), curves.add("labour_service", month(begins), 0, "thousand"), curves.add("money", month(begins), 1000, "");
    static const int weather[12] = {860, 860, 960, 1000, 1000, 1000, 1000, 1000, 1000, 980, 960, 900};
    for (int m = begins; m <= begins + 96; ++m) curves.add("rail_weather", month(m), weather[dateOfMonth(m).month - 1], "");
    for (int y = dateOf(day).year; y <= std::max(1940, dateOf(day).year + 1); ++y) curves.add("harvest", std::to_string(y) + "-08", col("harvest", dayOf(y, 8, 1)) / now["harvest"] * 1000, "");
    for (int m = begins; m <= last; m += 3) {
        const State s = state(dayOf(dateOfMonth(m)));
        curves.add("exports", month(m), s["exports"], "MRM"), curves.add("invisibles_free", month(m), s["gap_free"], "MRM"), curves.add("invisibles", month(m), s["gap_bound"], "MRM"), curves.add("income", month(m), s["budget"] * 1.03, "MRM");
    }
    out.shelf["curves.tsv"] = curves.s;

    // ---- What grows by itself: mines and works that were being built ----
    Rows pipeline("plant month value unit");
    if (day < kSecond) {
        const State then = state(kSecond);
        const int n = std::min(22, monthOf(kSecond) - begins);
        static const std::pair<const char*, const char*> plants[] = {{"mines", "mines"}, {"oremines", "ore"}, {"steelworks", "steel"}, {"refinery", "crude"}, {"smelters", "aluminium"}, {"powder", "powder"}};
        for (auto& [plant, key] : plants) if (const double more = (then[key] - now[key]) * std::min(1.0, double(kSecond - day) / 700); more > now[key] * 0.02 && n > 1) for (int m = 1; m <= n; ++m) pipeline.add(plant, month(begins + m), more / n, "kt");
    }
    out.shelf["pipeline.tsv"] = pipeline.s;

    // ---- Men by the year they were born in ----
    Rows cohorts("born births serving");
    const int year = dateOf(day).year, youngest = year - 21;
    double classes = 0;
    auto born = [&](int y) { return births * (y >= 1915 && y <= 1919 ? 0.72 : y < 1900 ? 0.86 : 1.0); };
    for (int y = year - 41; y <= youngest; ++y) classes += born(y) * 0.43;
    const double learnt = std::min(0.9, (col("trained", day) + army) / std::max(1.0, classes));
    for (int y = year - 43; y <= year + 4; ++y) cohorts.add(y, born(y) * 1000, y <= youngest ? born(y) * 430 * learnt : 0);
    out.shelf["cohorts.tsv"] = cohorts.s;

    // ---- What it decides: as history had it, by the half-year ----
    Rows choices("date key value unit source note");
    auto say = [&](int when, const std::string& k, double v) { choices.add(date(when), k, v, "", "rule", ""); };
    static const char *const fuels[4] = {"avgas", "petrol", "diesel", "fueloil"}, *const claims[4] = {"army", "air", "navy", "civil"}, *const fronts[5] = {"east", "west", "north", "south", "home"}, *const missions[4] = {"superiority", "support", "interdiction", "strategic"};
    static const int issue[4][4] = {{0, 1000, 0, 0}, {200, 20, 0, 780}, {90, 0, 60, 850}, {0, 0, 250, 750}}, flown[2][4] = {{450, 250, 250, 50}, {1000, 0, 0, 0}};
    for (int k = 0; k < 4; ++k) for (int c = 0; c < 4; ++c) say(day, std::string("fuel.") + fuels[k] + "." + claims[c], issue[k][c]);
    for (int f = 0; f < 5; ++f) for (int m = 0; m < 4; ++m) say(day, std::string("air.") + fronts[f] + "." + missions[m], flown[f == 4][m]);
    for (int f = 0; f < 5; ++f) say(day, std::string("front.") + fronts[f], 200);
    for (auto& [k, v] : {std::pair{"release", 60}, {"avgas", 0}, {"petrol", 600}, {"rail.army", 400}, {"rail.coal", 250}, {"rail.industry", 200}, {"rail.food", 150}, {"railtroops", 5}, {"protect", 600}, {"courses", 0}, {"spares", 150}, {"week", 48}, {"money", 1000}, {"comb", 0},
        {"shells.small", 260}, {"shells.light", 380}, {"shells.heavy", 180}, {"shells.armour", 40}, {"shells.flak", 60}, {"shells.bombs", 80}, {"abroad.food", 170}, {"abroad.fibres", 200}, {"abroad.ore", 130}, {"abroad.oil", 170}, {"abroad.metals", 130}, {"abroad.rubber", 60}, {"abroad.rest", 110}, {"abroad.arms", 30},
        {"invest.mines", 160}, {"invest.oremines", 30}, {"invest.steelworks", 150}, {"invest.synthetic", 0}, {"invest.refinery", 20}, {"invest.buna", 0}, {"invest.smelters", 10}, {"invest.powder", 30}, {"invest.floor", 600}}) say(day, k, v);
    say(day, "freeexport", col("free", day)), say(day, "term", term), say(day, "cadets", army * 1.6);
    say(day, "callup.army", klass * 1000 / 12), say(day, "callup.air", klass * 20), say(day, "callup.navy", navy > 0 ? klass * 8 : 0), say(day, "youngest", war ? year - 20 : youngest), say(day, "oldest", year - (war ? 34 : 24));
    for (int y = year + 1; y <= std::max(1941, year + 1); ++y) say(dayOf(y, 9, 1), "youngest", y - (war ? 20 : 21));
    std::map<std::string, double> told;
    for (int when = day, n = 0; n < 12; ++n) {
        const State s = state(when);
        auto once = [&](const std::string& k, double v) { v = std::round(v); if (!told.count(k) || std::abs(told[k] - v) > std::max(1.0, told[k] * 0.02)) say(when, k, v), told[k] = v; };
        for (int k = 0; k < kShops; ++k) once(std::string("steel.") + kShops_[k], std::max(1.0, s[(std::string("steel.") + kShops_[k]).c_str()] / s["rolled"] * 100000)), once(std::string("floor.") + kShops_[k], std::max(1.0, s[(std::string("floor.") + kShops_[k]).c_str()] / s["floor"] * 100000));
        once("steel.building", s["steel.building"] / s["rolled"] * 100000), once("steel.export", std::max(20.0, 20 / s["rolled"]));
        // The models of a shop by what is made of them; where nobody makes any, the newest of each kind can be begun.
        std::array<double, kShops> sum{};
        for (auto& a : own) sum[kUsual[a.kind].shop] += made(a, when) * a.price;
        for (auto& a : own) once("mix." + a.id, sum[kUsual[a.kind].shop] > 0 ? made(a, when) * a.price / sum[kUsual[a.kind].shop] * 10000 : a.from <= when ? 100 : 0);
        if (when >= dayOf(1940, 12, 1)) break;
        const Date d = dateOf(when);
        when = d.month < 7 ? dayOf(d.year, 7, 1) : dayOf(d.year + 1, 1, 1);
    }
    say(day, "mix.loco", now["loco"] * 190), say(day, "mix.wagon", now["wagon"] * 7), say(day, "mix.civil", 1);
    out.shelf["choices_history.tsv"] = choices.s;

    Rows events("date key value unit needs from war");
    events.add("1949-12-31", "war", 1, "", "", "", ""), events.add(date(day), "need.home.petrol", army * 0.05, "", "", "", "");
    out.shelf["events_history.tsv"] = events.s;
    out.shelf["food.tsv"] = "id\tname\tregion\t1939\t1940\t1941\t1942\t1943\t1944\tworkers\tsince\n";
    out.shelf["history.tsv"] = "series\tfrom\tto\tper_month\tunit\tsource\tconfidence\tnote\n";

    Rows names("key text");
    const size_t w = size_t(word);
    names.add("land", nation), names.add("people", words.at(w, "people")), names.add("books", nation), names.add("money", words.at(w, "money")), names.add("bank", words.at(w, "bank")), names.add("rate", words.at(w, "rate")), names.add("boats", "Submarines"), names.add("builders", "Builders");
    names.add("office.army", words.at(w, "army")), names.add("office.arms", words.at(w, "arms")), names.add("office.fuel", words.at(w, "fuel"));
    names.add("weak", "These books are made by one rule for every country out of its yearbooks. Coal, ore, steel, oil, harvest, trade and gold have sources; hands, stores and what the arms works make are our estimates.");
    out.shelf["names.tsv"] = names.s;
    if (!eco.wrong.empty() || !trade.wrong.empty() || !arms.wrong.empty() || !places.wrong.empty()) { error = !eco.wrong.empty() ? eco.wrong : !trade.wrong.empty() ? trade.wrong : !arms.wrong.empty() ? arms.wrong : places.wrong; return false; }
    return true;
}
}  // namespace nation
