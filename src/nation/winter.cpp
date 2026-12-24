// The quiet months of a war: what the works as they stand give a reason to ask, and what came of the answers. The questions are ours; what they turn on, and every price,
// comes out of the economy run on under each answer. An answer nobody could see the effect of is not offered. No question is about food taken from others, forced labour
// or persecution, and none could be: those are no dials (docs/economy.md).
#include "nation/build.hpp"
#include "nation/compare.hpp"
#include "nation/papers.hpp"
#include <algorithm>
#include <cmath>

namespace nation {
namespace {
struct Line { const char* series; const char* what; double scale, least; bool mean; };       // least: a change one can see, of what it is; mean: made in a month, so the months until then are laid together
constexpr Line kEchoed[] = {{"ammo", "tonnes of shells a month", 1000, .03, true}, {"tanks", "tanks a month", 1, .03, true}, {"aircraft", "aircraft a month", 1, .03, true}, {"kind.truck", "lorries a month", 1, .03, true}, {"kind.field_gun", "field guns a month", 1, .04, true},
    {"kind.wagon", "goods wagons a month", 1, .04, true}, {"steel", "tonnes of steel a month", 1000, .01, true}, {"stock.petrol", "tonnes of petrol in store", 1000, .05, false}, {"trained", "trained men waiting to replace losses", 1, .05, false}, {"service.army", "men with the army", 1000000, .01, false}, {"comfort", "% of the standard of living before the war", .1, .012, false},
    {"kind.fighter", "fighters a month", 1, .04, true}, {"kind.bomber", "bombers a month", 1, .04, true}, {"kind.flak_heavy", "heavy anti-aircraft guns a month", 1, .04, true}};
std::string number(int64_t v) {
    std::string t = std::to_string(std::llabs(v));
    for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ",");
    return v < 0 ? "-" + t : t;
}
int64_t round(double v) { const double a = std::fabs(v), u = a >= 20000 ? 1000 : a >= 2000 ? 100 : a >= 200 ? 10 : 1; return int64_t(std::llround(v / u) * int64_t(u)); }
double read(const Economy& e, int line, int from) {             // of the last month, or the mean of the months since `from`
    const Line& l = kEchoed[line];
    if (std::string_view(l.series) == "trained") return double(e.trained());
    double v = 0, all = 0;
    int n = 0;
    for (size_t i = e.months().size(); i-- > 0 && (l.mean || !n);) if (e.months()[i].month >= monthOf(from) || !n) { if (value(e, e.months()[i], l.series, v)) all += v, ++n; } else break;
    return n ? all / n : 0;
}
// The two lines that differ most, one better and one worse if there are both: the price, and what is looked at again when the day has come.
// aim: the line he asks for; if there is not plainly more of that, the answer is none.
void price(Question::Answer& a, const Economy& same, const Economy& then, int from, int day, int aim) {
    // First what changes plainly. Where that is all gain or all loss, the greatest change the other way is said too, however small; an answer that has none is no question.
    std::string more, less, small[2];
    double best[2] = {}, faint[2] = {};
    int which[2] = {-1, -1};
    for (int i = 0; i < int(std::size(kEchoed)); ++i) {
        const Line& l = kEchoed[i];
        const double x = read(same, i, from), y = read(then, i, from), part = (y - x) / std::max(std::fabs(x), 1e-9);
        const int64_t d = round((y - x) * l.scale);
        if (i == aim && (part < l.least || d < 3)) return;
        if (!d || (l.scale == 1 && std::llabs(d) < 2)) continue;
        if (std::fabs(part) < l.least) {
            if (std::fabs(part) / l.least > std::max(0.05, faint[d < 0])) faint[d < 0] = std::fabs(part) / l.least, small[d < 0] = std::string_view(l.series) == "comfort" ? "standard of living " + number(std::llabs(d)) + (std::llabs(d) == 1 ? " point" : " points") : number(std::llabs(d)) + " " + l.what;
            continue;
        }
        if (std::string_view(l.series) == "comfort") (d > 0 ? more : less) += std::string(((d > 0 ? more : less).empty() ? "" : ", ")) + "standard of living " + number(std::llabs(d)) + (std::llabs(d) == 1 ? " point" : " points");
        else (d > 0 ? more : less) += std::string(((d > 0 ? more : less).empty() ? "" : ", ")) + number(std::llabs(d)) + " " + l.what;
        const double weight = std::fabs(part) / l.least;
        if (weight > best[d < 0]) best[d < 0] = weight, which[d < 0] = i;
    }
    if (more.empty() && less.empty()) return;
    if (more.empty()) more = small[0];
    if (less.empty()) less = small[1];
    if (more.empty() || less.empty()) return;
    if (!more.empty()) a.price = "More: " + more + ".";
    if (!less.empty()) a.price += (a.price.empty() ? "" : " ") + std::string("Less: ") + less + ".";
    for (int i : which) if (i >= 0) { Echo k; k.line = i, k.day = day, k.with = std::llround(read(then, i, from) * 1000), k.without = std::llround(read(same, i, from) * 1000), a.echoes.push_back(k); }
}
}  // namespace

std::vector<Question> winter(const Economy& e) {
    std::vector<Question> out;
    if (e.peace() || e.months().empty()) return out;
    const Data& d = *e.data;
    const int today = e.today(), month = monthOf(today);
    const Date t = dateOf(today);
    // One of each in three months, two or three in a month: which month is whose follows from the calendar, whether it is put from the books.
    auto lies = [&](Question::Kind k, int first, int turn, bool cause) {
        Question q;
        q.kind = k, q.code = int(k) * 100000 + month, q.came = dayOf({t.year, t.month, first}), q.due = q.came + 12;
        if (month % 3 == turn && cause && today >= q.came && today < q.due && today - d.begins > 25 && !e.answered(q.code)) out.push_back(q);
    };
    const Month& m = e.months().back();
    lies(Question::Trains, 8, 0, m.railWant > 0 && m.railDone * 1000 < int64_t(m.railWant) * 985 && (t.month <= 3 || t.month >= 11));          // January: frost and too few wagons
    lies(Question::Cities, 4, 0, true);
    lies(Question::Wings, 22, 1, true);
    lies(Question::Levy, 4, 1, e.policy.callup[Army] > 0);
    lies(Question::Reserves, 14, 1, e.policy.fuel[Petrol - Avgas][ClaimCivil] > 0 && e.policy.fuel[Petrol - Avgas][ClaimArmy] > 0);
    lies(Question::Hands, 5, 2, true);
    lies(Question::Tanks, 15, 2, true);
    if (t.month != 1) lies(Question::Trains, 18, 0, m.railWant > 0 && m.railDone * 1000 < int64_t(m.railWant) * 985);
    return out;
}
void writeWinter(Question& q, const Economy& e, const Demand& daily) {
    const Data& d = *e.data;
    const Month& m = e.months().back();
    const bool own = d.names.german, french = d.type("dlm") >= 0;
    q.answers.clear();
    const int until = q.due + 80, day = dayOf(dateOfMonth(monthOf(q.due) + (q.kind == Question::Levy || q.kind == Question::Hands ? 5 : 4)));         // it holds for so long; and on that day one looks at what came of it
    std::vector<int> aims;
    auto offer = [&](const char* word, std::vector<std::pair<std::string, int64_t>> keys, const char* aim = "") {
        int line = -1;
        for (int i = 0; i < int(std::size(kEchoed)); ++i) if (std::string_view(kEchoed[i].series) == aim) line = i;
        q.answers.push_back({word, "", std::move(keys), until, {}}), aims.push_back(line);
    };
    if (q.kind == Question::Trains) {
        q.from = own ? "The railway" : "The railways", q.title = "Too few wagons";
        q.text = std::string(own ? "The railway carries " : "The railways carry ") + std::to_string(m.railDone * int64_t(100) / std::max(1, m.railWant)) + " % of the goods waiting. Who goes first in the next months?";
        offer("Leave it as it is", {});
        offer("Coal for towns and factories", {{"rail.coal", 200}});
        offer("Steel and parts for the factories", {{"rail.industry", 200}});
        offer("The army's trains", {{"rail.army", 250}});
    } else if (q.kind == Question::Levy) {
        q.from = own ? "Armed Forces High Command" : french ? "Ministry of War" : "War Office", q.title = "Men for the army, or for the factories";
        q.text = number(e.policy.callup[Army] / 1000 * 1000) + " men are to be called up for the army in each of the next months. The factories want to keep theirs.";
        offer("Call them up", {});
        offer("Call up half of them", {{"callup.army", 50}});
        offer("Call up half as many again", {{"callup.army", 150}});
    } else if (q.kind == Question::Reserves) {
        double store = 0;
        value(e, m, "stock.petrol", store);
        q.from = own || french ? "Fuel office" : "Petroleum Department", q.title = "Petrol: burn it or save it";
        q.text = number(round(store * 1000)) + " tonnes of petrol are in store. An attack burns in a week what a quiet month brings in.";
        offer("Issue it as now", {});
        offer("Save it: a third less for farms and lorries at home", {{"fuel.petrol.civil", 65}, {"release", 150}}, "stock.petrol");
        offer("More for farms and lorries at home", {{"fuel.petrol.civil", 150}, {"release", 80}});
    } else if (q.kind == Question::Cities || q.kind == Question::Wings) {
        const bool guns = q.kind == Question::Cities;
        auto models = [&](std::initializer_list<Kind> kinds) {
            std::vector<std::pair<std::string, int64_t>> keys;
            for (size_t i = 0; i < d.designs.size(); ++i) if (std::find(kinds.begin(), kinds.end(), d.designs[i].kind) != kinds.end() && e.policy.mix[i] > 0) keys.push_back({"mix." + d.designs[i].id, 170});
            return keys;
        };
        q.from = guns ? (own ? "Army Ordnance Office" : french ? "Ministry of Armament" : "Ministry of Supply") : "Air Ministry", q.title = guns ? "Guns for the front, or for the cities" : "Fighters or bombers";
        q.text = guns ? "The same factories make them. The army asks for field guns; the cities ask who will shoot at the bombers." : "The factories can be refitted to make more of one kind. For two months they then make fewer of both.";
        offer("As planned", {});
        offer(guns ? "Field guns" : "Fighters", models(guns ? std::initializer_list<Kind>{FieldGun, HeavyHowitzer} : std::initializer_list<Kind>{Fighter, Heavyfighter}), guns ? "kind.field_gun" : "kind.fighter");
        offer(guns ? "Anti-aircraft guns" : "Bombers", models(guns ? std::initializer_list<Kind>{FlakHeavy} : std::initializer_list<Kind>{Bomber, DiveBomber}), guns ? "kind.flak_heavy" : "kind.bomber");
    } else if (q.kind == Question::Hands) {
        q.from = own ? "War Economy Staff" : "Ministry of Labour", q.title = "Workers for the arms factories";
        q.text = "Shops, offices and workshops still have people who could learn a trade in the arms factories within months.";
        offer("Move as many as now", {});
        offer("Move twice as many", {{"comb", 200}});
        offer("Leave them where they are", {{"comb", 25}});
    } else {
        q.from = own ? "Army Ordnance Office" : french ? "Ministry of Armament" : "Ministry of Supply", q.title = "Shells or tanks";
        q.text = "Both take the same steel and the same factory space. What is moved now shows in three months, not before.";
        offer("As planned", {});
        offer("Shells", {{"steel.ammo", 150}, {"floor.ammo", 150}}, "ammo");
        offer("Tanks", {{"steel.tanks", 160}, {"floor.tanks", 160}}, "tanks");
    }
    if (q.kind == Question::Hands && e.policy.comb <= 0) return q.answers.resize(1);
    auto after = [&](const Question::Answer* a) {
        Economy c = e;
        if (a) for (auto& k : a->keys) tilt(c, k.first, int(k.second), until);
        for (int i = e.today(); i < day; ++i) c.expire(), c.day(usual(c, daily));
        return c;
    };
    const Economy same = after(nullptr);
    q.answers[0].price = q.kind == Question::Levy ? number(round(double(same.trained()))) + " trained men will be waiting to replace losses in " + dayWords(day).substr(2) + "." : "Nothing changes.";
    for (size_t i = 1; i < q.answers.size(); ++i) price(q.answers[i], same, after(&q.answers[i]), e.today(), day, aims[i]);
    std::erase_if(q.answers, [](auto& a) { return a.price.empty(); });
}
void Economy::echo() {
    for (Echo& k : echoes_) if (k.came < 0 && day_ >= k.day && k.line >= 0 && k.line < int(std::size(kEchoed))) k.came = std::max<int64_t>(0, std::llround(read(*this, k.line, k.signedOn) * 1000));
}
std::string echoTitle(int code) {
    static const char* const m[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    static const char* const what[] = {"whom the railway carries first", "the call-up", "petrol", "workers for the arms factories", "shells or tanks", "guns for the front or for the cities", "fighters or bombers"};
    return std::string("What came of your decision in ") + m[dateOfMonth(code % 100000).month - 1] + " on " + what[std::clamp(code / 100000 - int(Question::Trains), 0, 6)] + ".";
}
std::string echoWords(const Data&, const Echo& k) {
    const Line& l = kEchoed[k.line];
    auto n = [&](int64_t v) { return number(round(double(v) / 1000 * l.scale)); };
    return n(k.came) + " " + l.what + ". Without your decision the staff had expected " + n(k.without) + ", with it " + n(k.with) + ".";
}
}  // namespace nation
