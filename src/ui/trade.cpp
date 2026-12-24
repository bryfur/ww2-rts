// Trade: each good we need from abroad, what of it is our own, what is bought and what is missing; and at the right who sells it to us, in whose ships and how safely it comes, and what other
// countries offer: how much, at what price, and what they would say (src/campaign/help.cpp, diplomacy.cpp). At the foot what we sell. data/countries/traders.tsv says who stands behind a route.
#include "economy.hpp"
#include "campaign/campaign.hpp"
#include "campaign/diplomacy.hpp"
#include "nation/lands.hpp"
#include "navy/navy.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace ui {
using namespace nation;
namespace {
struct Good { const char* id; const char* name; Mat mat; const char* money; };        // money: the dial of what is spent on it abroad, where the country has a purse for that
constexpr Good kGoods[] = {{"coal", "Coal", Coal, ""}, {"ore", "Iron ore", Ore, "ore"}, {"steel", "Steel", Steel, ""}, {"copper", "Copper", Copper, "metals"}, {"aluminium", "Aluminium", Aluminium, "metals"}, {"rubber", "Rubber", Rubber, "rubber"},
    {"petrol", "Petrol", Petrol, "oil"}, {"diesel", "Diesel oil", Diesel, "oil"}, {"avgas", "Aviation spirit", Avgas, "oil"}, {"fueloil", "Fuel oil", FuelOil, "oil"}, {"grain", "Grain", Grain, "food"}, {"arms", "Weapons", kMats, "arms"}};

// Who stands behind a route of an economy, and how it travels where its ships have no route of their own: "FR petrol" -> United States; Netherlands.
struct Behind { std::vector<std::string> who; bool ship = false; };
const Behind& behind(const std::string& books, const Route& way) {
    // A book made by the rule says it itself (src/nation/lands.hpp); the six great ones have the table.
    if (!way.who.empty()) { static std::map<std::string, Behind> own; Behind& b = own[books + " " + way.id]; b.who = way.who, b.ship = way.ship; return b; }
    const std::string& route = way.id;
    static const std::map<std::string, Behind> all = [] {
        std::map<std::string, Behind> m;
        std::ifstream in(countries() + "/traders.tsv");
        for (std::string line; std::getline(in, line);) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream row(line);
            std::string a, b, who, by;
            if (!std::getline(row, a, '\t') || !std::getline(row, b, '\t') || !std::getline(row, who, '\t')) continue;
            std::getline(row, by, '\t');
            Behind& q = m[a + " " + b];
            q.ship = by.starts_with("ship");
            std::istringstream names(who);
            for (std::string n; std::getline(names, n, ';');) q.who.push_back(n);
        }
        return m;
    }();
    static const Behind none;
    const auto at = all.find(books + " " + route);
    return at == all.end() ? none : at->second;
}
// Weapons that are sold abroad, by what they are for: a page has room for some six of them.
constexpr const char* kArms[] = {"Small arms", "Guns", "Against aircraft", "Tanks", "Aircraft", "Lorries", "Shells"};
int armsOf(const nation::Seller& q) { const Kind k = q.kind; if (q.shells) return 6; return k <= Mortar ? 0 : k <= SiegeGun ? 1 : k <= FlakHeavy ? 2 : k <= Carrier ? 3 : k <= Truck ? 5 : 4; }
}  // namespace

void Ui::tradePage(Paint& p, app::Game& g, Rect r) {
    campaign::Country* k = booksOf(g);
    const Economy& eco = k->economy;
    const Data& d = *k->files->data;
    const campaign::Campaign& c = *g.war;
    auto& w = works_;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(r.x0 + (r.x1 - r.x0) * 0.50f), wide = mid - 22 * s;
    const Month& last = monthShown(eco);
    const int month = monthOf(eco.today());

    // Every way by which something comes or goes, with how much of it the ships bring.
    struct Way { size_t route; int64_t amount; int share; };
    auto ways = [&](int mat, bool out) {
        std::vector<Way> all;
        for (size_t i = 0; i < d.routes.size(); ++i) if (const Route& q = d.routes[i]; eco.running(int(i)) && (q.design >= 0 ? int(kMats) : int(q.mat)) == mat) {
            const int64_t n = eco.asked(i, month);
            if (n && (n < 0) == out) all.push_back({i, std::llabs(n), q.sea.empty() || !eco.sailed(int(i)) ? 1000 : std::clamp(c.sea.flow(q.sea), 0, 1000)});
        }
        std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.amount > b.amount; });
        return all;
    };
    struct Line { const Good* good; int64_t need, own, bought, taken; bool offers; };
    std::vector<Line> lines;
    for (auto& q : kGoods) {
        if (q.mat == kMats) {
            int64_t n = 0;
            for (auto& v : ways(kMats, false)) n += v.amount;
            for (size_t i = 0; i < d.designs.size(); ++i) n = std::max<int64_t>(n, last.shipped[i]);
            lines.push_back({&q, n, 0, n, 0, true});
            continue;
        }
        const int64_t taken = last.seized[q.mat], bought = std::max<int64_t>(0, last.imported[q.mat] - taken), need = std::max(last.used[q.mat], int64_t(0));
        const bool offered = c.affairs && std::any_of(c.affairs.data->goods.begin(), c.affairs.data->goods.end(), [&](auto& v) { return v.mat == q.mat && size_t(v.from) < c.cabinets.nation.size() && c.cabinets.nation[size_t(v.from)] != g.nation; });
        if (need <= 0 && bought <= 0 && ways(q.mat, false).empty()) continue;
        lines.push_back({&q, need, q.mat == Grain ? harvest(eco, w.course) / 12 : last.made[q.mat], bought, taken, offered});
    }
    // Which of them will be gone first: what is used and neither made nor bought comes out of the store, and is missing if the store will not last the year.
    int worst = -1, first = 1 << 30;
    auto gap = [](const Line& q) { return q.good->mat == kMats ? int64_t(0) : std::max<int64_t>(0, q.need - q.own - q.bought - q.taken); };
    // The month in which its store is gone, -1: the same as on Supply. Ore and steel are used as they come, and their heaps are always small by spring: they count only for whoever buys them.
    auto gone = [&](const Line& q) { const Mat m = q.good->mat; return m == kMats || q.need <= 0 || ((m == Ore || m == Steel) && q.bought * 20 < q.need) ? -1 : runsOut(w.course, m); };
    auto missing = [&](const Line& q) { return gap(q) * 20 > q.need && gone(q) >= 0; };
    for (size_t i = 0; i < lines.size(); ++i) if (const int m = gone(lines[i]); m >= 0 && m < first) first = m, worst = int(i);
    if (std::none_of(lines.begin(), lines.end(), [&](auto& q) { return q.good->id == w.good; })) {
        size_t at = worst >= 0 ? size_t(worst) : 0;            // the one that runs short, else the one that costs most
        static constexpr double mark[kMats] = {24, 35, 150, 449, 1100, 800, 900, 130, 62, 46, 30, 95};         // a tonne, about 1938
        if (worst < 0) for (size_t i = 0; i < lines.size(); ++i) if (lines[i].good->mat != kMats && double(lines[i].bought) * mark[lines[i].good->mat] > (lines[at].good->mat == kMats ? 0 : double(lines[at].bought) * mark[lines[at].good->mat])) at = i;
        w.good = lines[at].good->id;
    }

    // ---- The head: what it is paid with, and how much of it comes ----
    float hx = r.x0;
    auto head = [&](const std::string& what, const std::string& number, const std::string& note, bool bad) {
        p.sign(hx, r.y0 + 11 * s, what, 12, kFaint);
        const float a = p.sign(hx, r.y0 + 33 * s, number, 19, bad ? kRed : kInk);
        const float b = note.empty() ? 0 : p.sign(hx + a + 10 * s, r.y0 + 32 * s, note, 13.5f, bad ? kRed : kFaint) + 10 * s;
        hx += std::max(a + b, p.t.width(what, {12 * s, 0, 0, 0.012f, Text::Sign})) + 40 * s;
    };
    const int purse = eco.trades() ? eco.currency() : 99;
    if (eco.trades()) head("Gold and foreign money", about(std::llround(double(last.exchange) / 1000 * d.names.rate)) + " million " + d.names.money, purse >= 60 ? "enough" : say("for %d months at this rate", purse), purse < 9);
    int64_t plan = 0, comes = 0;
    bool spoken = false;                                        // before the first night nobody has reckoned yet what the seas are like
    for (size_t i = 0; i < d.routes.size(); ++i) spoken |= !d.routes[i].sea.empty() && eco.sailed(int(i));
    for (auto& q : kGoods) for (auto& v : ways(q.mat, false)) if (q.mat != kMats && !d.routes[v.route].sea.empty()) plan += v.amount, comes += v.amount * v.share / 1000;
    if (plan > 0) head("Comes by sea", tonnes(comes) + " t a month", !spoken ? "" : comes * 100 >= plan * 97 ? "all of it arrives" : say("%d %% of what is bought arrives", int(comes * 100 / plan)), comes * 100 < plan * 70);
    float y = r.y0 + 46 * s;
    p.t.box(r.x0, y, r.x1, y + l, alpha(kRule, 0.9f));
    // The key to the bars.
    const float bar0 = r.x0 + 126 * s, bar1 = wide - 138 * s;
    y += 18 * s;
    float kx = bar0;
    const bool takes_ = std::any_of(lines.begin(), lines.end(), [](auto& q) { return q.taken > 0; });
    const bool misses = std::any_of(lines.begin(), lines.end(), missing), stores = std::any_of(lines.begin(), lines.end(), [&](auto& q) { return gap(q) * 50 > q.need && !missing(q); });
    constexpr uint32_t kBought = rgb(0x5f80bd), kTaken = rgb(0x7a3b2e);
    struct Key { const char* name; uint32_t ink; bool on; };
    for (auto [name, ink, on] : {Key{"our own", alpha(kInk, 0.6f), true}, {"bought", kBought, true}, {"taken from others", kTaken, takes_}, {"out of the store", alpha(kInk, 0.2f), stores}, {"missing", alpha(kRed, 0.5f), misses}}) if (on) p.t.box(kx, y - 9 * s, kx + 9 * s, y, ink), kx += p.sign(kx + 13 * s, y, name, 12, kFaint) + 28 * s;
    p.sign(wide, y, "needed, tonnes a month", 12, kFaint, Right), y += 6 * s;
    const int on_order = int(std::count_if(c.orders.begin(), c.orders.end(), [&](auto& o) { return o.to == g.nation && !o.over; }));
    const auto sold = [&] { std::vector<Way> all; for (int m = 0; m <= kMats; ++m) for (auto& v : ways(m, true)) if (d.routes[v.route].id != "trucks_out") all.push_back(v); return all; }();         // the lorries for our own trades stand on Supply
    const float row = std::min(37 * s, (r.y1 - y) / float(lines.size()));
    for (int i = 0; i < int(lines.size()); ++i, y += row) {
        const Line& q = lines[size_t(i)];
        const bool on = w.good == q.good->id, bad = i == worst;
        const Rect at{r.x0 - 8 * s, y, wide + 6 * s, y + row - 1 * s};
        if (on) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        hots_.push_back({at, [this, id = q.good->id] { works_.good = id, sound::play(sound::Cue::Paper); }, {}, std::string("good:") + q.good->id});
        const float my = y + row / 2;
        p.sign(r.x0, my + 5 * s, q.good->name, 15.5f, bad ? kRed : on ? kBlue : kInk);
        if (q.good->mat == kMats) { p.sign(bar0, my + 5 * s, q.bought > 0 ? about(q.bought / 1000) + " a month from abroad" : on_order ? on_order == 1 ? std::string("an order under way") : say("%d orders under way", on_order) : "none are bought", 13.5f, q.bought > 0 || on_order ? kInk : kFaint); continue; }
        // What is made beyond the need goes into store: the bar ends at the need.
        const double whole = double(std::max<int64_t>(1, q.need));
        double a = 0;
        p.t.box(bar0, my - 7 * s, bar1, my + 7 * s, missing(q) ? alpha(kRed, 0.5f) : alpha(kInk, 0.2f));
        for (auto [n, ink] : {std::pair{q.own, alpha(kInk, 0.6f)}, {q.bought, kBought}, {q.taken, kTaken}}) { const double z = std::min(1.0, a + double(n) / whole); if (z > a) p.t.box(bar0 + (bar1 - bar0) * float(a), my - 7 * s, bar0 + (bar1 - bar0) * float(z), my + 7 * s, kPaper), p.t.box(bar0 + (bar1 - bar0) * float(a), my - 7 * s, bar0 + (bar1 - bar0) * float(z), my + 7 * s, ink); a = z; }
        p.sign(wide, my + 5 * s, tonnes(q.need), 15, bad ? kRed : kInk, Right);
    }
    p.t.box(mid - 9 * s, r.y0 + 56 * s, mid - 9 * s + l, r.y1, alpha(kInk, 0.2f));

    // ---- The good he looks at: from whom ----
    const Good& good = *std::find_if(std::begin(kGoods), std::end(kGoods), [&](auto& q) { return q.id == w.good; });
    const float x = mid + 6 * s, e = r.x1;
    y = r.y0 + 72 * s;
    p.sign(x, y, good.name, 21);
    if (good.mat != kMats) {
        const auto line = std::find_if(lines.begin(), lines.end(), [&](auto& q) { return q.good == &good; });
        const int ends = line == lines.end() ? -1 : gone(*line);
        p.sign(e, y, tonnes(eco.stock(good.mat)) + " t in store" + (ends >= 0 ? std::string(good.mat == Coal ? ", too little from " : ", gone in ") + calendar::monthName(dateOfMonth(ends).month) : ""), 13.5f, ends >= 0 && worst >= 0 && lines[size_t(worst)].good == &good ? kRed : kFaint, Right);
    }
    y += 10 * s;
    const std::string books = idOf(c, g.nation);
    auto seller = [&](const std::vector<std::string>& who, float yy) { float a = x + 9 * s; if (who.empty()) return 0.0f; for (size_t i = 0; i < who.size() && i < 3; ++i) p.emblem(a, yy, 8.5f * s, who[i]), a += 13 * s; return std::max(0.0f, a - x - 13 * s) + 16 * s; };
    auto traffic = [&] {
        const auto all = ways(good.mat, false);
        size_t shown = 0;
        for (auto& v : all) {
            if (y > r.y1 - 150 * s && shown) { p.sign(x, y + 14 * s, say("and %zu more", all.size() - shown), 12.5f, kFaint), y += 20 * s; break; }
            const Route& q = d.routes[v.route];
            const Rect at{x - 6 * s, y, e + 4 * s, y + 38 * s};
            if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.05f));
            const auto& [who, ship] = behind(books, q);
            const float tx = who.empty() ? x : x + seller(who, y + 19 * s);
            // In whose ships, and how much of it comes through.
            std::string way = !q.sea.empty() || ship ? "by ship" : "overland";
            if (!q.sea.empty() && c.sea) for (auto& o : c.sea.book->routes) if (o.id == q.sea) {
                way.clear();
                for (size_t i = 0; i < o.flags.size() && i < 3; ++i) if (o.flags[i] < c.nations.size()) way += (way.empty() ? "in " : i + 1 == std::min<size_t>(3, o.flags.size()) ? " and " : ", ") + people(c.nations[o.flags[i]].name);
                way = way.empty() ? "by ship" : way + " ships";
            }
            const std::string much = q.design >= 0 ? about(v.amount / 1000) + " a month" : tonnes(v.amount) + " t";
            const float right = q.dial ? e - 82 * s : e;
            p.sign(tx, y + 16 * s, fits(p, q.name, 14.5f, right - 96 * s - tx), 14.5f), p.sign(right, y + 16 * s, much, 14.5f, kInk, Right);
            p.sign(tx, y + 31 * s, way + (q.sea.empty() || !eco.sailed(int(v.route)) ? "" : v.share >= 985 ? ", safe" : say(", %d %% comes through", v.share / 10)), 12, v.share < 700 ? kRed : kFaint);
            if (q.price > 0) { const double cost = double(v.amount) * double(q.price) / (q.design >= 0 ? 1e3 : 1e6) / 1e6* d.names.rate; if (eco.trades() && cost >= 0.5) p.sign(right, y + 31 * s, about(std::llround(cost)) + " million " + d.names.money, 12, kFaint, Right); }
            if (q.dial) stepper(p, g, e - 73 * s, y + 19 * s, leverOf("trade:" + q.id, q.name, {"route." + q.id}, good.mat >= Avgas && good.mat <= FuelOil ? 17 : -1), true, "");
            y += 40 * s, ++shown;
        }
        return shown;
    };
    const size_t buys = traffic();
    if (good.mat != kMats && c.affairs) for (auto& b : c.affairs.deals) if (b.to == g.nation && !b.over && c.affairs.data->goods[size_t(b.good)].mat == good.mat) {
        const auto& o = c.affairs.data->goods[size_t(b.good)];
        const float tx = x + seller({c.nations[b.from].name}, y + 19 * s);
        p.sign(tx, y + 16 * s, o.text, 14.5f), p.sign(e, y + 16 * s, tonnes(int64_t(o.tons) * 1000) + " t", 14.5f, kInk, Right), p.sign(tx, y + 31 * s, "by treaty since " + dayWords(b.since), 12, kBlue);
        y += 40 * s;
    }
    size_t ordered = 0;
    if (good.mat == kMats) for (auto& o : c.orders) if (o.to == g.nation && (!o.over || !o.way.empty())) {       // weapons that he has ordered: how many have come, and the day of the next
        const float tx = x + seller({c.nations[o.from].name}, y + 19 * s), right = e;
        int32_t next = o.sent < o.pieces ? o.next : 1 << 30;
        for (auto& t : o.way) next = std::min(next, t.day);
        p.sign(tx, y + 16 * s, fits(p, thousands(o.pieces) + (o.design == "shells" ? " t of shells" : " " + o.name), 14.5f, right - 130 * s - tx), 14.5f), p.sign(right, y + 16 * s, o.came ? std::to_string(o.came) + " have come" : "none has come yet", 13.5f, o.came ? kBlue : kFaint, Right);
        p.sign(tx, y + 31 * s, "the next on " + dayWords(std::max(next, c.hour / 24 + 1)) + (o.lost ? say(", %d lost on the way", o.lost) : ""), 12, kFaint);
        p.t.box(tx, y + 35 * s, tx + (right - tx) * float(std::clamp(double(o.came) / std::max(1, o.pieces), 0.0, 1.0)), y + 37 * s, kBlue);
        y += 42 * s, ++ordered;
    }
    if (!buys && !ordered && y < r.y0 + 84 * s) p.sign(x, y + 16 * s, "Nothing is bought abroad.", 14, kFaint), y += 24 * s;
    if (good.money[0] && eco.trades() && good.mat != kMats && std::none_of(d.routes.begin(), d.routes.end(), [&](auto& q) { return q.dial; })) {       // one purse for all of a kind, no say in the single way
        static const std::map<std::string, const char*> said{{"oil", "Money for oil"}, {"ore", "Money for ore"}, {"metals", "Money for copper and other metals"}, {"rubber", "Money for rubber"}, {"food", "Money for food"}};
        y += leverRow(p, g, x, y, e, leverOf(good.money, said.at(good.money), {std::string("abroad.") + good.money}, std::string_view(good.money) == "oil" ? 17 : -1)) + 6 * s;
    }
    // ---- What others offer ----
    y += 8 * s, p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 22 * s;
    p.title(x, y, "Offers", 20);
    offersTell(g, good.mat);
    if (good.mat == kMats && k->rule) {
        float at = e;
        for (int i = 6; i >= 0; --i) {
            const float wide_ = p.t.width(kArms[i], {13 * s, 0, 0, 0.012f, Text::Sign});
            const Rect at_{at - wide_ - 6 * s, y - 14 * s, at + 2 * s, y + 7 * s};
            const bool on = w.armsSort == i;
            p.sign(at, y, kArms[i], 13, on ? kBlue : over(at_) ? kInk : kFaint, Right);
            if (on) p.t.box(at - wide_, y + 4 * s, at, y + 4 * s + l, kBlue);
            hots_.push_back({at_, [this, i] { works_.armsSort = i, sound::play(sound::Cue::Paper); }, {}, "arms:" + std::to_string(i)});
            at -= wide_ + 13 * s;
        }
    }
    y += 6 * s;
    size_t shown = 0;
    const float foot = r.y1 - 40 * s - (sold.empty() || good.mat == kMats ? 0 : (44 + 26 * float(std::min<size_t>(sold.size(), 3))) * s);         // what we sell keeps its place
    for (auto& o : w.offers) {
        if (y > foot) { p.sign(e, y + 10 * s, say("and %zu more", w.offers.size() - shown), 12.5f, kFaint, Right); break; }
        const Rect at{x - 6 * s, y, e + 4 * s, y + 44 * s};
        if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.05f)), hint_ = o.why;
        hots_.push_back({at, {}, {}, "offer:" + o.id});
        p.emblem(x + 9 * s, y + 21 * s, 9.5f * s, c.nations[o.from].name);
        p.sign(x + 28 * s, y + 15 * s, fits(p, o.name, 14.5f, e - x - 200 * s), 14.5f), p.sign(e - 74 * s, y + 15 * s, o.word, 13, o.yes ? kBlue : kRed, Right);
        Signs all;
        for (auto& t : o.gives) all.push_back({t, "", "", true});
        for (auto& t : o.takes) all.push_back({t, "", "", false});
        signs(p, all, x + 28 * s, y + 22 * s, e - x - 110 * s, true, mx_, my_, nullptr);
        button(p, {e - 62 * s, y + 9 * s, e, y + 33 * s}, "Sign", 0, false, !o.yes || !decides() ? std::function<void()>{} : [this, &g, o] {
            std::string why;
            const bool ok = campaign::undertake(*g.war, o.from, o.id, &why);
            works_.said = ok ? "" : why, works_.offersDay = -1;
            if (ok) did("deed"), changed();
            g.report((ok ? "deed " : "no deed ") + o.id), sound::play(ok ? sound::Cue::Stamp : sound::Cue::Slide);
        }, kRed, "buy:" + o.id);
        y += 47 * s, ++shown;
    }
    if (w.offers.empty()) p.sign(x, y + 15 * s, "Nobody offers us any today.", 14, kFaint), y += 24 * s;

    // ---- What we sell, and to whom ----
    if (!sold.empty() && good.mat != kMats && y < r.y1 - 58 * s) {
        y += 10 * s, p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), y += 22 * s;
        p.title(x, y, "We sell", 20), y += 5 * s;
        size_t told = 0;
        for (auto& v : sold) {
            const Route& q = d.routes[v.route];
            if (y + 26 * s > r.y1 + 2 * s) break;
            if (y + 52 * s > r.y1 + 2 * s && sold.size() - told > 1) { p.sign(x, y + 17 * s, say("and %zu more", sold.size() - told), 13, kFaint); break; }
            const float tx = x + seller(behind(books, q).who, y + 13 * s), right = q.dial ? e - 82 * s : e;
            p.sign(tx, y + 18 * s, fits(p, q.name + (q.price > 0 ? "" : ", not paid for"), 14, right - 90 * s - tx), 14), p.sign(right, y + 18 * s, q.design >= 0 ? about(v.amount / 1000) + " a month" : tonnes(v.amount) + " t", 14, kInk, Right);
            if (q.dial) stepper(p, g, e - 73 * s, y + 13 * s, leverOf("trade:" + q.id, q.name, {"route." + q.id}, -1), true, "");
            y += 26 * s, ++told;
        }
    }
    static const std::map<std::string, const char*> shows{{"coal", "railway"}, {"petrol", "petrol"}, {"diesel", "petrol"}, {"avgas", "avgas"}, {"grain", "bread"}};
    const auto show = shows.find(w.good);
    portrait(p, g, {x, y + 14 * s, e, r.y1 - (w.said.empty() ? 0 : 20 * s)}, show == shows.end() ? "sea" : show->second);
    if (!w.said.empty()) p.sign(x, r.y1 - 2 * s, fits(p, w.said, 13, e - x), 13, kRed);
}

// What others would sell of it by treaty, once a day and for one good: what they would answer is asked of their governments.
void Ui::offersTell(app::Game& g, int mat) {
    auto& w = works_;
    const auto& c = *g.war;
    const int sort = mat == kMats ? kMats + 1 + w.armsSort : mat;
    if (w.offersDay == c.hour / 24 && w.offersFor == sort && w.offersWar == g.wars) return;
    if (w.offersWar != g.wars) w.armsSort = -1;
    w.offersDay = c.hour / 24, w.offersWar = g.wars, w.offers.clear();
    const campaign::Country* k = booksOf(g);
    w.offersFor = sort;
    if (!c.affairs || !c.cabinets || !k || c.cabinets.power[g.nation] < 0) return;
    const Data& d = *k->files->data;
    auto weigh = [](Offer& o, const std::vector<states::Cause>& l) {
        int n = 0;
        for (auto& t : l) n += t.weight;
        o.yes = n >= 0, o.sum = n, o.word = n >= 0 ? "will say yes" : "says no";
        for (auto& t : l) if ((t.weight > 0) == o.yes) { o.why = t.text + "."; break; }
    };
    // Before the first night nobody has reckoned yet what the seas are like.
    bool spoken = false;
    for (size_t i = 0; i < d.routes.size(); ++i) spoken |= !d.routes[i].sea.empty() && k->economy.sailed(int(i));
    auto travels = [&](Offer& o, const campaign::Campaign::Lane& a) { if (!a.sea) o.gives.push_back("by rail"); else if (!spoken) o.gives.push_back("by ship"); else if (a.safe >= 985) o.gives.push_back("by ship, safe"); else o.takes.push_back(say("%d in 100 do not arrive", (1000 - a.safe) / 10)); };
    for (size_t i = 0; i < c.affairs.data->goods.size(); ++i) if (const auto& q = c.affairs.data->goods[i]; q.mat == mat) {
        const uint8_t from = c.cabinets.nation[size_t(q.from)];
        if (!from || from == g.nation || c.nations[from].fallen || c.enemies(from, g.nation) || c.embargoed(from, g.nation) || c.embargoed(g.nation, from)) continue;
        if (std::any_of(c.affairs.deals.begin(), c.affairs.deals.end(), [&](auto& b) { return b.good == int(i) && b.to == g.nation && !b.over; })) continue;
        const auto a = c.laneTo(from, g.nation);
        if (!a.days) continue;
        Offer o;
        o.from = from, o.id = "buy:" + std::to_string(i), o.name = q.text;
        weigh(o, c.wouldSell(int(i), g.nation));
        o.gives.push_back("+" + thousands(q.tons) + " t a month"), travels(o, a);
        o.takes.insert(o.takes.begin(), "-" + about(std::max<int64_t>(1, std::llround(double(q.tons) * double(q.price) / 1e6 * d.names.rate))) + " million " + d.names.money + " a month");
        w.offers.push_back(std::move(o));
    }
    if (mat == kMats && c.afar) for (auto what : {campaign::Help::Guns, campaign::Help::Aircraft}) for (auto& b : *c.afar) {      // over the sea arms are bought, in peace too
        const uint8_t from = b.nation;
        if (!from || c.cabinets.power[from] < 0 || !c.mayHelp(from, g.nation, what)) continue;
        Offer o;
        o.from = from, o.id = "ask:" + std::to_string(int(what)) + ":" + std::to_string(int(campaign::Help::Sold)), o.name = what == campaign::Help::Guns ? "Guns" : "Aircraft";
        weigh(o, c.wouldGive(from, g.nation, what, campaign::Help::Sold));
        if (!o.yes) continue;                                   // so many could sell them that whoever would not need not stand here
        o.gives.push_back(what == campaign::Help::Guns ? "+40 guns every ten days" : "+12 aircraft every ten days"), o.takes.push_back("paid in foreign money"), travels(o, c.laneTo(from, g.nation));
        w.offers.push_back(std::move(o));
    }
    // And in Europe by the model, from the works that sold them (data/countries/lands_sellers.tsv): half a year's work of theirs, or what the first payment can be found for.
    if (mat == kMats && k->rule) {
        const auto& all = nation::sellers(c.countries);
        int64_t need[kKinds] = {}, have[kKinds] = {};
        k->economy.establishment(need);
        for (size_t i = 0; i < d.designs.size(); ++i) have[d.designs[i].kind] += k->economy.fielded(int(i)) + k->economy.depot(int(i));
        auto gap = [&](Kind q) { const int64_t want = need[q] > 0 ? need[q] : q == MediumTank ? need[LightTank] : 0; return want > 0 ? std::max<int64_t>(0, want - have[q] - (q == MediumTank ? have[LightTank] : 0)) * 1000 / want : -1; };
        if (w.armsSort < 0) {
            int64_t most = -2;
            for (auto& q : all) if (!q.shells && gap(q.kind) > most) most = gap(q.kind), w.armsSort = armsOf(q);
        }
        std::map<uint8_t, std::vector<states::Cause>> asked;
        std::vector<std::pair<int64_t, Offer>> list;
        for (size_t i = 0; i < all.size(); ++i) if (const uint8_t from = c.sellerOf(int(i)); from) {
            const nation::Seller& q = all[i];
            if (armsOf(q) != w.armsSort) continue;
            int64_t n = std::min<int64_t>(q.month * 6, int64_t(double(k->economy.gold()) / q.price / 2.5));
            const int64_t nice = n >= 1000 ? 500 : n >= 100 ? 50 : n >= 20 ? 10 : 1;
            n = n / nice * nice;
            if (n < 1 || !c.mayOrder(int(i), g.nation, int(n))) continue;
            Offer o;
            o.from = from, o.id = "arms:" + std::to_string(i) + ":" + std::to_string(n), o.name = q.name;
            const auto [at, fresh] = asked.try_emplace(from);
            if (fresh) at->second = c.wouldArm(from, g.nation);
            weigh(o, at->second);
            o.gives.push_back("+" + thousands(int(n)) + (q.shells ? " t" : "") + say(", the first in %d months", q.first));
            const double sum = double(n) * q.price * 1e3 * d.names.rate;         // in its own money
            const int64_t ten = sum >= 1e6 ? 100000 : sum >= 1e5 ? 10000 : 1000;
            o.takes.push_back("-" + (sum >= 1e7 ? about(std::llround(sum / 1e6)) + " million " : thousands(std::max<int64_t>(ten, std::llround(sum / double(ten)) * ten)) + " ") + d.names.money);
            list.push_back({q.shells ? 0 : gap(q.kind), std::move(o)});
        }
        // What the troops lack most stands first.
        std::stable_sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.first > b.first; });
        for (auto& [lacks, o] : list) o.sum += int(std::clamp<int64_t>(lacks, -1, 1000)) * 10, w.offers.push_back(std::move(o));
    }
    w.offersFor = mat == kMats ? kMats + 1 + w.armsSort : mat;
    std::stable_sort(w.offers.begin(), w.offers.end(), [](auto& a, auto& b) { return a.yes != b.yes ? a.yes : a.sum > b.sum; });
}
}  // namespace ui
