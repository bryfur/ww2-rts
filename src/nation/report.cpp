// The monthly report in plain words: what was made, what held it back, what it cost, and whose work and property it
// rested on.
#include "nation/nation.hpp"
#include "nation/compare.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>

namespace nation {
namespace {
const char* const kMonth[13] = {"", "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
std::string number(int64_t v) {                 // 1234567 as 1,234,567
    std::string s = std::to_string(v < 0 ? -v : v);
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return v < 0 ? "-" + s : s;
}
std::string kt(int64_t kg, int digits = 0) {
    char b[48];
    if (!digits && kg >= 50000 && kg < 1000000) digits = 1;       // a country that makes three hundred tonnes of steel does not make "0 thousand"
    if (digits) { std::snprintf(b, sizeof b, "%.*f", digits, double(kg) / 1e6); return b; }
    return number((kg + 500000) / 1000000);
}
std::string percent(int64_t thousandths) { return std::to_string((thousandths + 5) / 10) + " %"; }
std::string number(int64_t n);
std::string million(int64_t n) { if (n < 95000) return number(n / 100 * 100); char b[32]; std::snprintf(b, sizeof b, "%.1f million", double(n) / 1e6); return b; }
std::string low(std::string s) { if (!s.empty()) s[0] = char(std::tolower(static_cast<unsigned char>(s[0]))); return s; }
// Weapons and gold that belonged to others, added to a list of what was taken.
void booty(std::string& what, const int64_t* arms, int64_t gold, const Names& n, double rate) {
    for (int k = 0; k < kKinds; ++k) if (arms[k]) what += (what.empty() ? "" : ", ") + number(arms[k]) + " " + low(kKindName[k]);
    if (gold) what += (what.empty() ? "" : ", ") + std::string("gold and foreign currency worth ") + number(int64_t(double(gold / 1000) * rate)) + " million " + n.money;
}
template <class T> int64_t total(const T* v, int n) { int64_t s = 0; for (int i = 0; i < n; ++i) s += v[i]; return s; }
}  // namespace

std::vector<std::string> Economy::report(const Month& m) const {
    const Data& D = *data;
    const Names& N = D.names;
    const double rate = N.rate * 1000 / double(m.money);
    auto money = [&](int64_t thousands) { return number(int64_t(double(thousands) * rate / 1000)); };      // in millions, by the money of that month
    std::vector<std::string> out;
    auto say = [&](std::string s) { out.push_back(std::move(s)); };
    const int year = dateOfMonth(m.month).year, mon = dateOfMonth(m.month).month;
    const Month* before = month(m.month - 1);
    auto change = [&](int64_t now, int64_t then) -> std::string {
        if (!before || then <= 0) return "";
        int64_t c = (now - then) * 100 / then;
        return c == 0 ? " (as last month)" : " (" + std::string(c > 0 ? "+" : "") + std::to_string(c) + " %)";
    };

    say(std::string(kMonth[mon]) + " " + std::to_string(year));
    if (!N.weak.empty()) say(N.weak);
    say("Steel: " + kt(m.made[Steel]) + " thousand tonnes" + change(m.made[Steel], before ? before->made[Steel] : 0) + ". Held back by " + kLimitName[m.tightestPlant(Steelworks)]
        + ". Coal " + kt(m.made[Coal]) + ", ore in stock for " + std::to_string(m.used[Ore] ? m.stock[Ore] * m.days / m.used[Ore] : 0) + " days.");
    {
        std::string s = "It went to:";
        for (int u = 0; u < kUses; ++u) s += std::string(u ? ", " : " ") + kUseName[u] + " " + kt(m.steelTo[u]);
        say(s + ".");
    }
    // Whose works these are. The share of capacity stands for the share of output; how plants divide between regions is ours.
    if (m.occupied[Steelworks] + m.occupied[OreMines] + m.occupied[Mines] >= 10) {
        std::string whose;
        for (size_t r = 0; r < D.regions.size(); ++r) if (m.seizedWorks >> r & 1) whose += (whose.empty() ? "" : "; ") + D.regions[r].name + " (" + D.regions[r].taken + ")";
        say("Seized works: " + N.land + " has taken the mines and works of " + whose + ". About " + std::to_string(m.occupied[Steelworks] / 10) + " % of the steel, " + std::to_string(m.occupied[OreMines] / 10) + " % of the ore dug and " + std::to_string(m.occupied[Mines] / 10)
            + " % of the coal in this report come from them. Our estimate.");
    }
    if (m.robbed) {
        std::string what, whose;
        for (int k = 0; k < kMats; ++k) if (m.seized[k]) what += (what.empty() ? "" : ", ") + kt(m.seized[k], m.seized[k] < 20000000) + " thousand tonnes of " + low(kMatName[k]);
        if (m.wagons) what += (what.empty() ? "" : ", ") + number(m.wagons) + " goods wagons";
        if (m.locomotives) what += (what.empty() ? "" : ", ") + number(m.locomotives) + " locomotives";
        booty(what, m.arms, m.gold, D.names, rate);
        for (size_t i = 0; i < D.robbed.size(); ++i) if (m.robbed >> i & 1) whose += (whose.empty() ? "from " : ", and from ") + D.robbed[i];
        say("Plunder: this month " + N.land + " took " + whose + ": " + what + ". This is counted in the figures of this report.");
    }
    if (m.lootedWagons) say(N.land + " has taken " + number(m.lootedWagons) + " goods wagons and " + number(m.lootedLocomotives) + " locomotives from the railways of occupied countries since 1940. They carry much of what this report counts; without them the factories would have far less coal and ore. In part our estimate.");
    // The state's plan of the year, and how far it is met: what was made since January, beside as many twelfths of it.
    {
        std::string s;
        for (auto& t : D.targets) if (t.year == year) {
            double made = 0, v = 0;
            for (int k = m.month - mon + 1; k <= m.month; ++k) if (const Month* q = k == m.month ? &m : month(k); q && value(*this, *q, t.series, v)) made += v * t.scale;
            const int n = m.month - std::max(m.month - mon + 1, monthOf(D.begins)) + 1;
            s += (s.empty() ? "" : "; ") + t.words + " " + number(int64_t(t.value)) + (t.unit == "pieces" ? "" : " " + t.unit) + ", " + std::to_string(int(made * 1200 / std::max(1.0, t.value * n) + .5)) + " % of what was due by now";
        }
        if (!s.empty()) say("The plan for " + std::to_string(year) + ": " + s + ".");
    }
    say("Ammunition: " + kt(total(m.shells, kShells)) + " thousand tonnes made, " + kt(total(m.fired, kShells)) + " sent to the fronts, " + kt(total(m.shellStock, kShells)) + " in store. Held back by " + kLimitName[m.tightest(AmmoShop)] + ".");

    {                                                           // a store full of the wrong shells helps nobody
        std::string s;
        for (int c = 0; c < kShells; ++c) if (m.shellsAsked[c] > 0 && m.fired[c] * 100 < m.shellsAsked[c] * 95)
            s += (s.empty() ? "" : "; ") + std::string(kShellName[c]) + ": asked " + kt(m.shellsAsked[c], 1) + ", sent " + kt(m.fired[c], 1) + ", in store " + kt(m.shellStock[c], 1);
        if (!s.empty()) say("The fronts are short of shells, in thousand tonnes. " + s + ".");
    }

    std::map<int, std::pair<int64_t, int64_t>> kinds;           // built and lost, by kind
    for (size_t i = 0; i < D.designs.size(); ++i) kinds[D.designs[i].kind].first += m.built[i], kinds[D.designs[i].kind].second += m.lost[i];
    auto group = [&](int a, int b) { int64_t n = 0, l = 0; for (int k = a; k <= b; ++k) n += kinds[k].first, l += kinds[k].second; return std::pair{n / 1000, l / 1000}; };
    auto tanks = group(LightTank, TankHunter), planes = group(Fighter, OtherPlane), lorries = group(Truck, Truck), guns = group(InfantryGun, SiegeGun), flak = group(FlakLight, FlakHeavy);
    say("Built (lost): tanks and assault guns " + number(tanks.first) + " (" + number(tanks.second) + "), guns " + number(guns.first) + " (" + number(guns.second) + "), anti-aircraft guns " + number(flak.first)
        + ", lorries " + number(lorries.first) + " (" + number(lorries.second) + "), aircraft " + number(planes.first) + " (" + number(planes.second) + "), " + (N.german ? N.boats : low(N.boats)) + " " + number((kinds[Submarine].first + 500) / 1000)
        + ", locomotives " + number(kinds[Locomotive].first / 1000) + ", goods wagons " + number(kinds[Wagon].first / 1000) + ".");
    {
        std::string s;
        for (int h : {GunShop, TankShop, TruckShop, PlaneShop, Shipyard, RailShop}) if (m.tightest(Shop(h)) != ByFloor && m.tightest(Shop(h)) != ByOrders)
            s += (s.empty() ? "" : "; ") + std::string(kShopName[h]) + " by " + kLimitName[m.tightest(Shop(h))];
        if (!s.empty()) say("Held back by shortages: " + s + ".");
    }
    {
        bool sold = false;
        for (int k = Avgas; k <= FuelOil; ++k) sold |= m.imported[k] < 0;
        std::string s = std::string("Fuel, thousand tonnes made, bought") + (sold ? " (or sold: -)" : "") + ", taken from others, used, left:";
        for (int k = Avgas; k <= FuelOil; ++k) s += std::string(k > Avgas ? "; " : " ") + kMatName[k] + " " + kt(m.made[k]) + ", " + kt(m.imported[k] - m.seized[k]) + ", " + kt(m.seized[k]) + ", " + kt(m.used[k]) + ", " + kt(m.stock[k]);
        say(s + ".");
        int64_t asked = m.fuelAsked[1][ClaimArmy], got = m.fuel[1][ClaimArmy];
        if (asked > 0 && got * 100 < asked * 95) say("The army asked for " + kt(asked) + " thousand tonnes of petrol and got " + kt(got) + ".");
        if (int64_t a = m.fuelAsked[0][ClaimAir], g = m.fuel[0][ClaimAir]; a > 0 && g * 100 < a * 95) say("The air force asked for " + kt(a) + " thousand tonnes of aviation spirit and got " + kt(g) + ".");
    }
    {                                                           // what went out of the stores by contract or as a gift
        std::string s;
        for (auto& r : D.routes) if (const int64_t n = -r.month[mon - 1]; n > 0 && (r.design >= 0 ? m.shipped[r.design] : m.imported[r.mat]) < 0 && monthOf(std::max(r.from, 0)) <= m.month && r.until > dayOf(dateOfMonth(m.month))) {
            const int64_t due = r.scale.at.empty() ? n : n * r.scale(m.month) / 1000, all = -(r.design >= 0 ? m.shipped[r.design] : m.imported[r.mat]);
            if (due > 0) s += (s.empty() ? "" : "; ") + low(r.name) + " " + (r.design >= 0 ? number(std::min(due, all) / 1000) : kt(std::min(due, all)) + " thousand tonnes");
        }
        if (!s.empty()) say("Out of the stores went: " + s + ".");
    }
    say("Copper in store " + kt(m.stock[Copper], 1) + " thousand tonnes, rubber " + kt(m.stock[Rubber], 1) + ", aluminium " + kt(m.stock[Aluminium], 1) + ".");
    say("Railway: " + number(m.railDone) + " thousand wagon loads carried of " + number(m.railWant) + " wanted.");
    const bool trade = m.prices > 0 && m.wanted[FromFood] > 0, peace = trade && m.outlay > 0;       // the books hold trade, and before the war what the forces cost and men without work
    if (trade) {
        std::string bought, lacking;
        for (int k = 0; k < kAbroad; ++k) {
            bought += std::string(k ? "; " : " ") + low(kAbroadName[k]) + " " + money(m.spent[k]);
            if (m.spent[k] * 100 < m.wanted[k] * 93) lacking += (lacking.empty() ? "" : ", ") + low(kAbroadName[k]) + " " + std::to_string(100 - 100 * m.spent[k] / std::max<int64_t>(1, m.wanted[k]));
        }
        int64_t dear = 0, had = 0;
        for (int k = 0; k < kAbroad; ++k) dear += m.freeWanted[k], had += m.freeSpent[k];
        const std::string left = " The rest is " + std::string(N.german ? "goods against goods, land by land" : D.get("planned", 0) ? "goods against goods, by agreements between states" : "trade within its own money and with those who take goods for goods") + ".";
        say("Trade, million " + N.money + ": exports earned " + money(m.earned) + ", but only " + money(m.freeEarned) + " of it in currency that is accepted everywhere." + left + " It went to" + bought + ". In free currency " + money(dear) + " were requested and " + money(had)
            + " paid. " + N.bank + " has " + money(m.exchange) + " in gold and foreign money" + (m.clearing || N.german ? "; " + std::string(m.clearing >= 0 ? "other countries owe us " : "we owe other countries ") + money(std::llabs(m.clearing)) + " in clearing" : std::string()) + "." + (lacking.empty() ? "" : " Did not arrive, in % of what was wanted: " + lacking + "."));
    }
    if (peace) {
        say("The forces cost " + money(m.outlay) + " million " + N.money + ". Borrowed for them since the start, in bills and loans: " + number(int64_t(double(m.debt / 1000000) * N.rate)) + " thousand million. Prices stand at " + std::to_string(m.prices * 100 / m.money) + " % of the level at the start" + (N.german ? ", held down by decree." : "."));
        if (!N.german) say("The working week has " + std::to_string(m.week) + " hours." + (m.money != 1000 ? " The currency is worth " + percent(m.money) + " of the gold it was worth at the start." : ""));
        if (N.german && m.month >= monthOf(dayOf({1938, 4, 1}))) say("What the state and its helpers take from Jews in these months, the fine, the businesses, the savings of those who flee, is in no figure of this report. The real budget had it, and the arms it paid for were bought with it as well.");
        if (D.get("from_land", 0)) say("Nobody is counted as out of work: the villages give their people to the works and the building sites.");
        else say("Without work, by the count of the labour exchanges: " + million(m.idle) + (!N.german ? "." : ". Not in the count: " + number(m.labour) + " men in the labour service, " + number(m.courses) + " in the short courses of the army, and the soldiers; the women who gave up their work for a marriage loan; and the Jews who were driven out of theirs."));
        say("Men at home who can be called up: " + million(m.reserves[Served]) + " who have served, " + million(m.reserves[Half]) + " with ten weeks of training, " + million(m.reserves[Old]) + " veterans of the last war. The army has " + number(m.officers) + " officers, " + percent(m.led) + " of what the General Staff wants" + (m.led < 700 ? "; for want of them new divisions learn slowly." : ".") + " " + percent(m.fit) + " of the combat aircraft can fly.");
        std::string owed;
        for (int u = 0; u < kUses; ++u) if (m.quota[u] > 0 && m.arrears[u] * 4 > m.quota[u]) owed += (owed.empty() ? "" : ", ") + low(kUseName[u]) + " " + kt(m.arrears[u]);
        say(m.rationed ? (D.get("planned", 0) ? "The plan divides the steel, quarter by quarter." : "Steel is rationed by quota.") + (owed.empty() ? "" : " Promised and not delivered, thousand tonnes: " + owed + ".") : "Steel is not rationed yet: half of it goes to whoever orders it, whatever the plan says.");
    }
    say("Army " + million(m.service[Army]) + ", air force " + million(m.service[Air]) + ", navy " + million(m.service[Navy]) + "; " + number(m.divisions) + " divisions, " + number(m.forming) + " forming. Called up "
        + number(m.called) + (m.weak ? " (" + number(m.weak) + " of them under 19 or over 40, half of whom cannot go to the front)" : "") + ", killed or missing " + number(m.dead) + ", wounded " + number(m.hurt) + ".");
    if (!peace) say("The field army has " + percent(m.manned) + " of its men and " + percent(m.armed) + " of its weapons and vehicles, and got " + percent(m.supplied) + " of the shells and fuel it asked for. It has the strength of "
        + number(m.power) + " full divisions." + (m.waiting ? " " + number(m.waiting) + " divisions are trained and waiting for weapons." : ""));
    if (m.lacking > 0) say(number(m.replaced) + (peace ? " recruits joined their divisions; the army is still " : " replacements went to the fronts; the field army is still ") + number(m.lacking) + " men short.");
    if (m.machines < 900) say("Industry got " + percent(m.machines) + " of the machines, tools and repairs it needs: the factories are wearing out.");
    if (m.stores < 900) say("The forces and the arms factories got " + percent(m.stores) + " of the radios, optics, bearings, clothing and spare parts they need.");
    // Rations of a normal consumer in the first two years of the war: DHM. Later cuts follow the grain in this run.
    if (!N.german) say("Food and fodder stand at " + percent(m.ration) + " of peacetime consumption, the standard of living at " + percent(m.comfort) + " of 1938.");
    else say("A normal consumer's weekly ration: about " + number(2250 * m.ration / 1000 / 50 * 50) + " g of bread and " + number(500 * m.ration / 1000 / 25 * 25) + " g of meat. The standard of living is at " + percent(m.comfort) + " of 1938.");
    if (const int64_t food = total(m.food, kLands); food > 0) {
        std::string whose;
        for (size_t i = 0; i < D.lands.size(); ++i) if (m.food[i]) whose += (whose.empty() ? "" : ", ") + D.lands[i].name + " " + kt(m.food[i]);
        say("Food: " + N.land + " took from other countries, in thousand tonnes of grain or its worth in meat and fat: " + whose + ". That is " + std::to_string(100 * food / std::max<int64_t>(1, m.used[Grain])) + " % of what " + N.land + " and its forces ate this month; much of it the troops ate where they stood. In those lands people went hungry for it, and in the east and in the ghettos they starved. How the sum divides between lands is our estimate.");
    }
    // The scale of October 1942: BRECHER. It was raised in August 1944: GLAUNING.
    if (N.german && m.month >= monthOf(dayOf({1942, 10, 1})) && m.month < monthOf(dayOf({1944, 8, 1}))) say("A worker from the Soviet Union is to get 2,600 g of bread, 250 g of meat and 130 g of fat a week for a normal day's work. Many are given less, and most of them are hungry.");
    const int64_t german = total(m.men, kPools) + total(m.women, kPools), foreign = total(m.foreign, kPools);
    if (!N.german && !N.forced.empty() && foreign) say("At work: " + million(german) + " " + N.people + ", and " + million(foreign) + " " + N.forced + ". The total follows the historical figures, whatever is decided here.");
    else if (!N.german) say("At work: " + million(german) + " " + N.people + (foreign ? " and " + million(foreign) + " foreigners" : "") + ".");
    else say("At work: " + million(german) + " Germans and " + million(foreign) + (peace ? " foreigners, who came for wages." : " foreign workers and prisoners of war. Germany has brought most of the foreigners here by force. The total follows the historical figures, whatever is decided here."));
    // The share of hands stands for the share of the work. What the works would make without them no rule of ours can say.
    auto share = [&](int p) { return std::to_string(m.foreign[p] * 100 / std::max<int64_t>(1, m.men[p] + m.women[p] + m.foreign[p])); };
    if (!peace && N.german) say("Forced labour: Germany makes foreigners and prisoners do about " + share(Base) + " % of the hours worked in mines, steel and chemical works, " + share(Arms) + " % in the arms and metal factories, " + share(Build) + " % in building, " + share(Transport)
        + " % on the railways and " + share(Farm) + " % on farms. The coal, the steel, the weapons and the bread of this report rest on them in that measure. How they divide between trades is our estimate."
        + (year >= 1944 ? " By the official count 46 % of the people employed in farming were foreign in 1944; we count farm families as well." : ""));
    if (!N.german && !N.forced.empty() && foreign) say("Forced labour: " + N.holder + (N.holder.find(" and ") != std::string::npos ? " make" : " makes") + " them work on " + N.labour + ", for food and little else: about " + share(Build) + " % of the hours in building, " + share(Base) + " % of those in mines, steel and chemical works" + (share(Civil) == "0" ? "" : ", " + share(Civil) + " % in the trades, timber among them") + ". What this report counts as made rests on them in that measure. How they divide between trades is our estimate.");
    if (N.german && !D.camps.at.empty() && m.month >= D.camps.at.front().first) say("Not counted here: the prisoners of the concentration camps, about " + number(D.camps(m.month) / 1000 * 1000) + " at this time. The SS lends them to the factories of the army, to building firms and to private industry.");
    // What was done is told by the calendar of the real war, whatever this one has become.
    if (m.month < monthOf(day_)) {
        const auto told = record(D, m.month);
        say(m.month < kBase ? "From the record of these years as they were:" : "From the record of the war as it was:");
        auto tell = [&](bool others) { for (auto* f : told) if (f->own != others) say(nation::told(D, *f)); };
        tell(false);
        if (!N.german) say("This record is not complete.");
        else say(m.month < kBase ? "This record is not complete. In every month German officials, police, party men and SS persecuted, locked up and robbed people in their own country, and many others looked on or gained by it." : "This record is not complete. In every month of the war Germans murdered, starved, deported and robbed people in the lands they held.");
        if (std::any_of(told.begin(), told.end(), [](auto* f) { return !f->own; })) say(N.german ? "What the forces and the police of others did:" : "What others did:"), tell(true);
    }
    return out;
}

std::string kilotonnes(int64_t kg) { return kt(kg); }

// A source as a reader wants it: who and what. How we came by it, which chapters and what is disputed stands in the file and on the page of sources.
static std::string brief(std::string s) {
    size_t end = s.size();
    for (const char* stop : {"; ", " (", ". "}) {
        size_t at = s.find(stop, 24);
        while (at != std::string::npos && *stop == '.' && std::isupper(static_cast<unsigned char>(s[at - 1])) && (s[at - 2] == ' ' || s[at - 2] == '.')) at = s.find(stop, at + 1);      // "I. T. A. Wallace-Johnson"
        end = std::min(end, at);
    }
    s.resize(end);
    if (s.size() > 96) { s.resize(s.find_last_of(' ', 92)); while (!s.empty() && (s.back() == ',' || s.back() == ':')) s.pop_back(); s += " ..."; }
    return s;
}
std::string titles(const std::string& keys, const std::string& country, const std::string& common) {
    static std::map<std::string, std::map<std::string, std::string>> books;
    auto book = [](const std::string& folder) -> const std::map<std::string, std::string>& {
        auto [it, fresh] = books.try_emplace(folder);
        if (fresh) for (const char* file : {"/sources.tsv", "/sources_more.tsv"}) {
            std::ifstream in(folder + file);
            for (std::string line; std::getline(in, line);) if (!line.empty() && line[0] != '#') if (const size_t a = line.find('\t'); a != std::string::npos) it->second[line.substr(0, a)] = line.substr(a + 1, line.find('\t', a + 1) - a - 1);
        }
        return it->second;
    };
    const auto &own = book(country), &all = book(common);
    std::string out, one;
    for (std::istringstream in(keys); std::getline(in, one, ';');) {
        one.erase(0, one.find_first_not_of(' '));
        const size_t end = std::min(one.find(' '), one.size());
        const std::string key = one.substr(0, end);
        if (key.empty() || key == "ours" || key == "memory") continue;          // whoever reads has nothing of that
        const auto mine = own.find(key), it = mine != own.end() ? mine : all.find(key);
        out += (out.empty() ? "" : "; ") + (mine == own.end() && it == all.end() ? one : (mine != own.end() ? brief(it->second) : it->second) + one.substr(end));
    }
    return out;
}
std::string told(const Data& d, const Fact& f) {
    return (f.by.empty() || d.names.german ? "" : f.by + ". ") + f.text + (f.confidence.empty() || f.confidence == "high" ? "" : " (The figures are uncertain.)") + cited(d, f);
}
std::string cited(const Data& d, const Fact& f) {
    const std::string s = d.names.german ? f.source : d.record.empty() ? titles(f.source, d.folder + "/..", d.folder + "/../../../nation") : titles(f.source, d.record, d.record + "/../../nation");
    return s.empty() ? s : " [" + s + "]";
}

std::vector<std::string> reckoning(const Economy& e, bool others) {
    const Data& D = *e.data;
    std::vector<std::string> out;
    auto told = [&](const Fact& f) { return f.text + (f.confidence.empty() || f.confidence == "high" ? "" : " (The figures are uncertain.)") + cited(D, f); };
    if (others) {
        out.push_back(e.peace() ? "#What others did in these years" : "#What others did in the lands of this war");
        std::string whose;
        for (auto& f : D.facts) if (!f.own && (!e.peace() || f.month < kBase)) out.push_back(std::string(kMonth[dateOfMonth(f.month).month]) + " " + std::to_string(dateOfMonth(f.month).year) + ", " + f.by + ". " + told(f));
        return out;
    }
    int end = 0;
    for (auto& f : D.facts) end = std::max(end, f.month);
    out.push_back("#What " + D.names.land + (D.names.german ? " and its helpers did" : " did"));
    if (e.peace() || !D.names.german) {
        for (auto& f : D.facts) if (f.own && (!e.peace() || f.month < kBase)) out.push_back(std::string(kMonth[dateOfMonth(f.month).month]) + " " + std::to_string(dateOfMonth(f.month).year) + ". " + told(f));
        if (!e.peace()) { out.push_back("It is not complete."); return out; }
        out.push_back(std::string("It is not complete. ") + (D.names.german ? "In history a war followed that Germany began on 1 September 1939, and in it the murder of millions of people. That record is on the page Report." : "In history a war followed that Germany began on 1 September 1939."));
        return out;
    }
    for (auto* f : record(D, end)) if (f->own) out.push_back(told(*f));
    out.push_back("It is written month by month on the page Report. It is not complete.");
    // What this economy took, whoever led it.
    out.push_back("#What this war economy took");
    int64_t kg[kMats] = {}, foreign = 0, all = 0, most = 0, wagons = 0, engines = 0, whose = 0, arms[kKinds] = {}, gold = 0;
    for (auto& m : e.months()) {
        for (int k = 0; k < kMats; ++k) kg[k] += m.seized[k];
        for (int k = 0; k < kKinds; ++k) arms[k] += m.arms[k];
        gold += m.gold;
        const int64_t f = total(m.foreign, kPools);
        foreign += f, all += f + total(m.men, kPools) + total(m.women, kPools), most = std::max(most, f), whose |= m.robbed;
        wagons = m.lootedWagons, engines = m.lootedLocomotives;
    }
    out.push_back("Foreign workers and prisoners of war, most of them by force, did " + std::to_string(100 * foreign / std::max<int64_t>(1, all)) + " % of all the hours worked for it. At the highest there were " + million(most) + " of them. The prisoners of the concentration camps are not counted in this.");
    std::string what, from;
    for (int k = 0; k < kMats; ++k) if (kg[k]) what += (what.empty() ? "" : ", ") + kt(kg[k], kg[k] < 20000000) + " thousand tonnes of " + low(kMatName[k]);
    booty(what, arms, gold, D.names, D.names.rate * 1000 / double(e.policy.money));
    for (size_t i = 0; i < D.robbed.size(); ++i) if (whose >> i & 1) from += (from.empty() ? "from " : ", and from ") + D.robbed[i];
    if (!what.empty() || wagons) out.push_back("It took " + (from.empty() ? std::string("from the occupied countries") : from) + ": " + what + (wagons ? (what.empty() ? "" : ", ") + number(wagons) + " goods wagons and " + number(engines) + " locomotives" : std::string()) + ". Steel, coal and ore from works that Germany had seized come on top. In part our estimate.");
    int64_t food = 0, eaten = 0;
    for (auto& m : e.months()) food += total(m.food, kLands), eaten += m.used[Grain];
    if (food) out.push_back("It took from Poland, from the west and north of Europe and from the Soviet Union food worth " + number(food / 1000000000) + " million tonnes of grain, " + std::to_string(100 * food / std::max<int64_t>(1, eaten)) + " % of all that Germany and its forces ate. The people there went hungry for it, and in the east the Germans starved hundreds of thousands to death.");
    return out;
}

std::vector<const Fact*> recordOf(const Data& d, int year) {
    std::vector<const Fact*> out;
    for (auto& f : d.facts) if (dateOfMonth(f.month).year == year) out.push_back(&f);
    return out;
}

std::vector<Figure> yearly(const Economy& e, const Files& f, int year) {
    struct Line { const char *series, *name, *unit; double scale; int digits; bool sum, cost; };      // sum: over the year; else as it stood at the end
    static const Line lines[] = {
        {"steel", "Raw steel", "million t", 1e-3, 1, true, false}, {"made.oil", "Fuel made in Germany", "1,000 t", 1, 0, true, false}, {"ammo", "Shells", "1,000 t", 1, 0, true, false}, {"tanks", "Tanks", "", 1, 0, true, false},
        {"aircraft", "Aircraft", "", 1, 0, true, false}, {"begun.submarine", "Submarines laid down", "", 1, 0, true, false}, {"divisions", "Divisions", "", 1, 0, false, false}, {"power", "in full divisions", "", 1, 0, false, false},
        {"service.army", "Men in the army", "1,000", 1e3, 0, false, false}, {"officers", "Officers", "1,000", 1, 1, false, false}, {"reserve", "Trained men at home", "1,000", 1e3, 0, false, false},
        {"outlay", "Spent on the forces", "1,000 million RM", 1e-3, 1, true, true}, {"debt", "Owed for them by now", "1,000 million RM", 1, 1, false, true}, {"exchange", "Gold and currency left", "million RM", 1, 0, false, true}, {"imports", "Bought abroad", "million RM", 1, 0, true, true},
        {"exports", "Sold abroad", "million RM", 1, 0, true, true}, {"idle", "Without work", "1,000", 1e3, 0, false, true}, {"comfort", "Standard of living", "% of 1938", .1, 0, false, true}};
    const int first = monthOf(dayOf({year, 1, 1}));
    auto own = [&](const Line& l, int from, bool coin) {
        double v = 0;
        int n = 0;
        for (auto& m : e.months()) if (m.month >= from && m.month < from + 12 && (l.sum || m.month == from + 11)) {
            double x = 0;
            if (std::string_view(l.series) == "made.oil") { for (Mat k : {Petrol, Diesel, Avgas, FuelOil}) x += double(m.made[k]) / 1e6; } else value(e, m, l.series, x);
            v += coin && std::string_view(l.series) != "debt" ? x * 1000 / double(m.money) : x, ++n;
        }
        return n == (l.sum ? 12 : 1) ? v * l.scale : -1;
    };
    auto history = [&](const Line& l, bool coin) {                         // the narrowest line of the table for each month
        double v = 0;
        for (int m = l.sum ? first : first + 11; m < first + 12; ++m) {
            const Series* best = nullptr;
            for (auto& s : f.history) if (s.id == l.series && s.from <= m && s.to >= m && (l.sum || s.to - s.from < 3) && (!best || s.to - s.from < best->to - best->from)) best = &s;
            if (!best) return -1.0;
            v += coin && !e.data->money.at.empty() ? best->value * 1000 / double(e.data->money(m)) : best->value;
        }
        return v * l.scale;
    };
    std::vector<Figure> out;
    const Names& N = e.data->names;
    for (auto& l : lines) {
        std::string name = l.name, unit = l.unit;
        double k = 1;
        const bool coin = !N.german && unit.find("RM") != std::string::npos;
        if (coin) unit.replace(unit.find("RM"), 2, N.money), k = N.rate;          // each month in the money of that month
        if (!N.german && name == "Fuel made in Germany") name = "Fuel made at home";
        auto worth = [&](double v) { return v < 0 ? v : v * k; };
        out.push_back({name, unit, worth(own(l, first, coin)), worth(own(l, first - 12, coin)), worth(history(l, coin)), l.digits, l.cost});
    }
    return out;
}

}  // namespace nation
