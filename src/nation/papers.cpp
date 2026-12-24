#include "nation/papers.hpp"
#include "nation/compare.hpp"
#include <algorithm>
#include <cmath>

namespace nation {
namespace {
std::string number(int64_t v) {                                 // 1,234,567
    std::string t = std::to_string(std::llabs(v));
    for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ",");
    return v < 0 ? "-" + t : t;
}
int64_t round(double v) { const double a = std::fabs(v), u = a >= 20000 ? 1000 : a >= 2000 ? 100 : a >= 200 ? 10 : 1; return int64_t(std::llround(v / u) * int64_t(u)); }
int64_t get(const Policy& p, const Data& d, const std::string& key) { for (auto& x : list(p, d)) if (x.first == key) return x.second; return 0; }
constexpr int kEver = 1 << 30;

// What is different in the books after some days, in words: what there is more of first. Empty when nothing shows.
std::string beside(const Economy& a, const Economy& b, const std::string& when) {
    struct Line { const char* series; const char* what; double scale; double least; };
    static const Line lines[] = {{"ammo", "tonnes of shells a month", 1000, .04}, {"tanks", "tanks a month", 1, .04}, {"aircraft", "aircraft a month", 1, .04}, {"kind.truck", "lorries a month", 1, .04}, {"begun.submarine", "U-boats laid down a month", 1, .2},
        {"kind.field_gun", "field guns a month", 1, .06}, {"kind.wagon", "goods wagons a month", 1, .05}, {"steel", "tonnes of steel a month", 1000, .02}, {"stock.ore", "tonnes of iron ore in store", 1000, .25}, {"stock.rubber", "tonnes of rubber in store", 1000, .15},
        {"stock.copper", "tonnes of copper in store", 1000, .15}, {"stock.petrol", "tonnes of petrol in store", 1000, .15}, {"stock.aluminium", "tonnes of aluminium in store", 1000, .15},
        {"imports", "million Reichsmark of goods from abroad a month", 1, .02}, {"homegoods", "million Reichsmark of machines and goods for factories and shops a month", 1, .003}, {"divisions", "divisions", 1, .01}, {"led", "% of the officers it needs", 1, .04}, {"drilled", "% of full training", 1, .02}};
    std::string more, less;
    for (auto& l : lines) {
        double x = 0, y = 0;
        if (!value(a, a.months().back(), l.series, x) || !value(b, b.months().back(), l.series, y)) continue;
        const int64_t d = round((y - x) * l.scale);
        if (std::fabs(y - x) < l.least * std::max(std::fabs(x), 1e-9) || d == 0) continue;
        std::string& to = d > 0 ? more : less;
        to += (to.empty() ? "" : ", ") + number(std::llabs(d)) + " " + l.what;
    }
    double x = 0, y = 0;
    value(a, a.months().back(), "comfort", x), value(b, b.months().back(), "comfort", y);
    std::string life;
    if (const int d = int(std::lround((y - x) / 10)); d) life = "Standard of living " + std::to_string(std::abs(d)) + (std::abs(d) == 1 ? " point " : " points ") + (d > 0 ? "higher" : "lower");
    std::string s;
    if (!more.empty()) s = "More: " + more + ". ";
    if (!less.empty()) s += "Less: " + less + ". ";
    if (!life.empty()) s += life + ". ";
    return s.empty() ? s : when + " " + char(std::tolower(s[0])) + s.substr(1, s.size() - 2);
}
Economy after(const Economy& e, const Question::Answer& a, int days, const Demand& daily) {
    Policy p = e.policy;
    for (auto& k : a.keys) set(p, *e.data, k.first, k.second);
    return project(e, p, days, daily);
}
int cause(const Data& d, std::string_view w) { for (size_t i = 0; i < d.causes.size(); ++i) if (d.causes[i].word == w) return int(i); return -1; }
// Divisions of the plan that would be begun from one day to before another.
int due(const Economy& e, int from, int to) {
    int n = 0;
    const Data& d = *e.data;
    for (size_t i = 0; i < d.plan.size(); ++i) if (!d.plan[i].turns && !d.types[size_t(d.plan[i].type)].wave && e.begun(int(i)) < 0) if (const int day = e.due(int(i), false); day >= 0 && day < to && (day >= from || from <= e.today())) ++n;
    return n;
}
}  // namespace

std::vector<Question> open(const Economy& e) {
    std::vector<Question> out;
    const Data& d = *e.data;
    const int today = e.today();
    const Date t = dateOf(today);
    auto lies = [&](Question::Kind k, int which, int came, int due) {
        Question q;
        q.kind = k, q.code = int(k) * 100000 + which, q.came = came, q.due = due;
        if (today >= came && today < due && !e.answered(q.code)) out.push_back(q);
    };
    // The steel of the next quarter, twelve days before it begins; not before there is something to divide.
    if (e.rationed() && !e.months().empty() && t.month % 3 == 0) {
        const int first = dayOf(t.month == 12 ? Date{t.year + 1, 1, 1} : Date{t.year, t.month + 1, 1});
        lies(Question::Steel, monthOf(first), first - 12, first);
    }
    if (!e.peace() || e.months().empty()) return out;
    // Twice a year, if the free purse was much too small in the month before.
    if (t.month == 2 || t.month == 8) {
        int64_t asked = 0, paid = 0;
        for (int k = 0; k < kAbroad; ++k) asked += e.months().back().freeWanted[k], paid += e.months().back().freeSpent[k];
        if (paid * 5 < asked * 4) lies(Question::Purse, monthOf(today), dayOf({t.year, t.month, 1}), dayOf({t.year, t.month, 22}));
    }
    // The autumn order is signed by 1 April.
    if (t.month == 3 && due(e, today, dayOf({t.year + 1, 1, 1})) > 0) lies(Question::Autumn, t.year, dayOf({t.year, 3, 1}), dayOf({t.year, 4, 1}));
    // Once: the great programme, and two years of service. Both are asked for when the border in the west is closed again, or at the latest in summer.
    const int zone = e.known(cause(d, "held:rhineland")), summer = dayOf({dateOf(d.begins).year, 7, 1});
    const int programme = std::min(zone >= 0 ? zone + 100 : kEver, summer);
    if (!e.policy.programme) lies(Question::Programme, 1, programme, programme + 45);
    if (e.policy.term < 24) lies(Question::Service, 1, programme + 48, programme + 69);
    return out;
}

void write(Question& q, const Economy& e, const Demand& daily) {
    if (q.kind >= Question::Trains) return writeWinter(q, e, daily);
    const Data& d = *e.data;
    const Month& m = e.months().back();
    auto thousand = [](int64_t kg) { const int64_t u = kg < 100000000 ? 1000000 : 10000000; return number((kg + u / 2) / u * (u / 1000)); };       // tonnes, rounded
    q.answers.clear();
    if (q.kind == Question::Steel) {
        const Conference c = conference(e, e.policy);
        int64_t asked = 0;
        for (auto& o : c.office) asked += o.asks;
        q.from = "War Economy Staff", q.title = "Steel for the " + std::string(dateOf(q.due).month == 1 ? "first" : dateOf(q.due).month == 4 ? "second" : dateOf(q.due).month == 7 ? "third" : "fourth") + " quarter";
        q.text = "The services and ministries request " + thousand(asked) + " tonnes a month. " + thousand(c.steel) + " will be available.";
        // The two that go shortest, the civilians apart: theirs is what the others take.
        std::vector<std::pair<int64_t, int>> lack;
        for (int o = 0; o < kOffices; ++o) if (o != OfPeople) if (const int64_t n = c.office[o].asks - c.office[o].gets; n * 8 > c.office[o].asks && n > 3000000) lack.push_back({n * 1000 / c.office[o].asks, o});
        std::sort(lack.rbegin(), lack.rend());
        std::string shorts;
        for (auto& [n, o] : lack) shorts += (shorts.empty() ? "" : "; ") + std::string(kOfficeName[o]) + " asks for " + thousand(c.office[o].asks) + " and gets " + thousand(c.office[o].gets);
        if (!shorts.empty()) q.text += " " + shorts + ".";
        q.answers.push_back({"As proposed", "Civilians get " + thousand(std::min(c.office[OfPeople].gets, c.office[OfPeople].asks)) + " tonnes of the " + thousand(c.office[OfPeople].asks) + " they ask for.", {}, 0});
        // Whoever is not short can still be put first: shells for the army, if nobody else has a claim.
        for (int o : {int(OfArmy), int(OfAir), int(OfBuilding)}) if (lack.size() < 4 && std::none_of(lack.begin(), lack.end(), [&](auto& x) { return x.second == o; })) lack.push_back({0, o});
        const Economy same = project(e, e.policy, 182, daily);
        for (size_t i = 0; i < lack.size() && q.answers.size() < 3; ++i) {
            const int o = lack[i].second;
            const int64_t more = std::min(std::max(c.office[o].asks - c.office[o].gets, c.office[o].gets / 4), c.steel / 12);
            int64_t give[kOffices], rest = 0;
            for (int k = 0; k < kOffices; ++k) if (k != o) rest += c.office[k].gets;
            for (int k = 0; k < kOffices; ++k) give[k] = k == o ? c.office[o].gets + more : c.office[k].gets - int64_t(double(more) * double(c.office[k].gets) / double(std::max<int64_t>(1, rest)));
            const Policy p = allot(e, e.policy, give);
            static const char* const word[kOffices] = {"The army first", "The air force first", "The navy first", "The railway first", "Exports first", "Building first", ""};
            Question::Answer a{word[o], "", {}, dateOf(q.due).month == 10 ? dayOf({dateOf(q.due).year + 1, 1, 1}) : dayOf({dateOf(q.due).year, dateOf(q.due).month + 3, 1})};
            for (auto& k : list(p, d)) if (k.first.rfind("steel.", 0) == 0 || k.first.rfind("floor.", 0) == 0) a.keys.push_back(k);
            if (a.price = beside(same, after(e, a, 182, daily), "In half a year"); a.price.empty()) continue;
            a.price = number(round(double(more) / 1000)) + " tonnes a month more, taken from all the others. " + a.price;
            q.answers.push_back(a);
        }
    } else if (q.kind == Question::Purse) {
        int64_t asked = 0, paid = 0;
        for (int k = 0; k < kAbroad; ++k) asked += m.freeWanted[k], paid += m.freeSpent[k];
        q.from = "Foreign Exchange Office", q.title = "How to spend the free currency";
        q.text = "Last month goods worth " + number(asked / 1000) + " million Reichsmark were requested that only free currency can buy; we had " + number(paid / 1000) + " million. The Reichsbank's gold and foreign currency: " + number(m.exchange / 1000) + " million.";
        const int until = q.due + 200;
        auto shares = [&](std::initializer_list<const char*> up) {
            std::vector<std::pair<std::string, int64_t>> keys;
            for (const char* k : {"food", "fibres", "ore", "oil", "metals", "rubber", "rest"}) { const std::string id = std::string("abroad.") + k; keys.push_back({id, get(e.policy, d, id) * (std::any_of(up.begin(), up.end(), [&](const char* x) { return id == std::string("abroad.") + x; }) ? 3 : 1)}); }
            return keys;
        };
        q.answers.push_back({"Keep the present shares", "Nobody gets all they ask for.", {}, 0});
        q.answers.push_back({"Fats and fodder first", "", shares({"food"}), until});
        q.answers.push_back({"Ore, metals and rubber first", "", shares({"ore", "metals", "rubber"}), until});
        const int64_t now = get(e.policy, d, "freeexport");
        q.answers.push_back({"Sell more for free currency", "", {{"freeexport", now + 80}}, until});
        const Economy same = project(e, e.policy, 182, daily);
        for (size_t i = 1; i < q.answers.size(); ++i) q.answers[i].price = beside(same, after(e, q.answers[i], 182, daily), "In half a year");
        std::erase_if(q.answers, [](auto& a) { return a.price.empty(); });
        if (q.answers.back().word == "Sell more for free currency") q.answers.back().price = "Sold below cost, the goods bring in half their worth. " + q.answers.back().price;
    } else if (q.kind == Question::Autumn) {
        const int year = dateOf(q.due).year, end = dayOf({year + 1, 1, 1});
        const int all = due(e, 0, end), next = due(e, end, dayOf({year + 2, 1, 1}));
        int begun = 0;
        for (size_t i = 0; i < d.plan.size(); ++i) begun += !d.plan[i].there && !d.plan[i].turns && !d.types[size_t(d.plan[i].type)].wave && e.begun(int(i)) >= 0 && dateOf(e.begun(int(i))).year == year;
        q.from = "Army General Staff", q.title = "The autumn order of " + std::to_string(year);
        q.text = "The plan is to raise " + std::to_string(all) + (all == 1 ? " new division" : " new divisions") + " this year. Each takes officers and sergeants from the existing ones; the army has " + std::to_string(e.led() / 10) + " % of the officers it needs.";
        q.answers.push_back({all == 1 ? "Raise the one planned" : "Raise the " + std::to_string(all) + " planned", "", {}, 0});
        if (all > 1) q.answers.push_back({"Raise half of them", "", {{"plan.most", begun + (all + 1) / 2}}, end});
        if (next > 0) q.answers.push_back({"Raise next year's as well", "", {{"plan.ahead", std::min<int64_t>(24, e.policy.ahead + 12)}}, kEver});
        const Economy same = project(e, e.policy, end - e.today(), daily);
        q.answers[0].price = std::to_string(same.now().divisions) + " divisions at the end of the year, at " + std::to_string(same.months().back().drilled / 10) + " % of full training.";
        for (size_t i = 1; i < q.answers.size(); ++i) q.answers[i].price = beside(same, after(e, q.answers[i], end - e.today(), daily), "By New Year");
        std::erase_if(q.answers, [](auto& a) { return a.price.empty(); });
    } else if (q.kind == Question::Programme) {
        const int need = cause(d, "augustprogramme");
        int more = 0, waves = 0;
        for (auto& p : d.plan) if (std::find(p.causes.begin(), p.causes.end(), need) != p.causes.end() && !p.turns) ++(d.types[size_t(p.type)].wave ? waves : more);
        q.from = "Commander-in-Chief of the Army", q.title = "The army of October 1939";
        q.text = "The staff has worked out an army of 102 divisions for the war, ready on 1 October 1939: " + std::to_string(more) + " divisions more in peacetime, with tanks and lorries, and weapons in store for " + std::to_string(waves) + " of the reserve.";
        // Fromm to Fritsch, August 1936 (data/oob/growth_1936_1939.tsv and decisions.tsv).
        q.answers.push_back({"Build it", "8.9 thousand million Reichsmark a year from 1937, instead of the 3.6 expected. General Fromm writes that such an army must be used after 1940, or cut down.", {{"programme", 1}}, 0});
        q.answers.push_back({"Keep to the law", "36 infantry divisions and three of tanks. The factories of the weapons programme have less to do.", {{"programme", 0}}, kEver});
    } else {
        const int64_t year = e.policy.callup[Army] * 12;
        q.from = "Army Personnel Office", q.title = "One year of service, or two";
        q.text = "A class of " + number(year / 1000 * 1000) + " men comes each October. If it serves for two years, two classes are under arms at a time.";
        q.answers.push_back({"Two years", number(year / 1000 * 1000) + " men more under arms from next October, and better trained. None goes home that autumn: no new reservists for a year.", {{"term", 24}}, 0});
        q.answers.push_back({"One year", number(year * 95 / 100 / 1000 * 1000) + " trained men go home each autumn. The divisions start again with recruits every time.", {{"term", 12}}, kEver});
    }
}

void answer(Economy& e, const Question& q, int which) {
    if (which < 0 || size_t(which) >= q.answers.size()) return;
    const auto& a = q.answers[size_t(which)];
    e.settle(q.code);
    if (q.kind >= Question::Trains) {                           // so much more or less of what would hold: his programmes and history's plan go on under it
        for (auto& k : a.keys) tilt(e, k.first, int(k.second), a.until);
        for (auto k : a.echoes) k.code = q.code, k.answer = which, e.expect(k);
        return;
    }
    for (auto& k : a.keys) {
        if (which > 0) decree(e, k.first, k.second, a.until);   // history's decision for it does not count so long
        else e.rule(k.first, k.second);
    }
}
}  // namespace nation
