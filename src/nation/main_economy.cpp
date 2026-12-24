// The economy alone, from the day its files describe to May 1945.
//   out/economy                     run with the historical decisions and compare with the sourced figures
//   out/economy --report            print the report of every month;  --month 1940-05  only that one
//   out/economy --table             the main figures by month, tab-separated
//   out/economy --series A,B,...    any series of history.tsv or compare.cpp, such as power,manned,armed,supplied,airpower
//   out/economy --shops             factory floor by branch, its plan and what held each branch back, by month
//   out/economy --set KEY=VALUE     hold a decision at a value from the first day (repeatable);  --from YYYY-MM-DD  from that day
//   out/economy --tilt KEY=PERCENT  an answer from the desk: so much of what would hold, from --from on (repeatable; KEY==VALUE: a value of its own); prints what is different after --for months (6) and what it was without it
//   out/economy --conference        the steel conference of every quarter: what each office asks, gets and cannot do
//   out/economy --start 1936-01-01  begin there, with the files of data/nation/1936-01-01
//   out/economy --wait YYYY-MM-DD   from that day on nothing of history comes any more, no war and no new decision: Germany waits;
//                                   --orders N: with it, N infantry divisions more every autumn
//   out/economy --plan              every division of the army's plan: when it stood in history, when it was begun and stood here
//   out/economy --papers            every question it puts to the player, with its answers and prices;  --answer N: he always gives the Nth, 0 is the standing one
//   out/economy --until YYYY-MM-DD  stop early;  --keys  list what can be decided;  --data DIR
//   out/economy --fit               look for the shares of steel and floor that follow history, and write them to choices_history.tsv
#include "nation/compare.hpp"
#include "nation/papers.hpp"
#include <cstdio>
#include <cstring>
#include "nation/build.hpp"
#include <chrono>
#include <cmath>
#include <fstream>

using namespace nation;

namespace {
void table(const Economy& e) {
    std::printf("month\tcoal\tore_stock\tsteel\tammo\tshell_stock\ttanks\taircraft\tlorries\tuboats\tpetrol_stock\tavgas_stock\tdiesel_stock\tcopper_stock\trubber_stock\tarmy\tdivisions\tarms_workers\tcomfort\tration\trail\n");
    for (auto& m : e.months()) {
        auto v = [&](const char* id) { double x = 0; value(e, m, id, x); return x; };
        std::printf("%s\t%.0f\t%.0f\t%.0f\t%.1f\t%.0f\t%.0f\t%.0f\t%.0f\t%.1f\t%.0f\t%.0f\t%.0f\t%.0f\t%.1f\t%.2f\t%d\t%.2f\t%d\t%d\t%d\n", monthName(m.month).c_str(), v("made.coal"), v("stock.ore"), v("steel"), v("ammo"),
            v("shells"), v("tanks"), v("aircraft"), v("kind.truck"), v("kind.submarine"), v("stock.petrol"), v("stock.avgas"), v("stock.diesel"), v("stock.copper"), v("stock.rubber"), v("service.army"), m.divisions,
            double(m.men[Arms] + m.women[Arms] + m.foreign[Arms]) / 1e6, m.comfort, m.ration, m.railWant ? 1000 * m.railDone / m.railWant : 0);
    }
}
void shopTable(const Economy& e) {
    std::printf("month");
    for (auto n : kShopName) std::printf("\t%s", n);
    std::printf("\tworkers per 1000 needed\n");
    for (auto& m : e.months()) {
        std::printf("%s", monthName(m.month).c_str());
        int64_t all = 0;
        for (int s = 0; s < kShops; ++s) std::printf("\t%lld (%s)", static_cast<long long>(m.floor[s] / 1000), kLimitName[m.tightest(Shop(s))]), all += m.floor[s];
        std::printf("\t%lld\n", static_cast<long long>((m.men[Arms] + m.women[Arms] + m.foreign[Arms]) * e.data->get("rm_per_worker") / std::max<int64_t>(1, all)));
    }
}
}  // namespace

int main(int argc, char** argv) {
    std::string folder = findData(argv[0]), only, series, start = "1939-09-01";
    bool report = false, rows = false, look = false, keys = false, shops = false, steel = false, plan = false, papers = false, wanted = false, winters = false;
    int until = dayOf({1945, 5, 8}), from = 0, wait = 1 << 30, orders = 0, reply = 0, span = 6;
    std::vector<std::pair<std::string, int64_t>> tilts;
    std::vector<std::pair<std::string, int64_t>> held;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "--report") report = true;
        else if (a == "--month") only = next(), report = true;
        else if (a == "--table") rows = true;
        else if (a == "--series") series = next();
        else if (a == "--fit") look = true;
        else if (a == "--shops") shops = true;
        else if (a == "--conference") steel = true;
        else if (a == "--keys") keys = true;
        else if (a == "--plan") plan = true;
        else if (a == "--papers") papers = true;
        else if (a == "--winter") winters = true;            // the questions of the quiet months until --until, with their prices; --answer N: he always gives the same, and what came of it
        else if (a == "--wants") wanted = true;              // on the day of --until: what a player could begin, when it is finished, and what it takes
        else if (a == "--answer") reply = std::atoi(next().c_str());
        else if (a == "--data") folder = next();
        else if (a == "--start") start = next();
        else if (a == "--until") { if (!readDate(next(), until)) { std::fprintf(stderr, "bad date\n"); return 2; } }
        else if (a == "--from") { if (!readDate(next(), from)) { std::fprintf(stderr, "bad date\n"); return 2; } }
        else if (a == "--wait") { if (!readDate(next(), wait)) { std::fprintf(stderr, "bad date\n"); return 2; } }
        else if (a == "--for") span = std::atoi(next().c_str());
        else if (a == "--tilt") {
            const std::string s = next();
            const size_t eq = s.find('=');
            if (eq == std::string::npos) { std::fprintf(stderr, "--tilt KEY=PERCENT\n"); return 2; }
            const bool own = s.compare(eq, 2, "==") == 0;
            tilts.push_back({(own ? "=" : "") + s.substr(0, eq), std::atoll(s.c_str() + eq + (own ? 2 : 1))});
        }
        else if (a == "--orders") orders = std::atoi(next().c_str());
        else if (a == "--set") {
            std::string s = next();
            size_t eq = s.find('=');
            if (eq == std::string::npos) { std::fprintf(stderr, "--set KEY=VALUE\n"); return 2; }
            held.push_back({s.substr(0, eq), std::atoll(s.c_str() + eq + 1)});
        } else { std::fprintf(stderr, "unknown option %s; see the top of src/nation/main_economy.cpp\n", a.c_str()); return 2; }
    }
    Files f;
    std::string error;
    if (!load(folder, f, error, start)) { std::fprintf(stderr, "%s\n", error.c_str()); return 1; }
    for (auto& h : held) { Policy p; if (!set(p, *f.data, h.first, h.second)) { std::fprintf(stderr, "unknown decision %s; --keys lists them\n", h.first.c_str()); return 2; } }
    if (keys) { for (auto& k : list(f.start, *f.data)) std::printf("%s\t%lld\n", k.first.c_str(), static_cast<long long>(k.second)); return 0; }
    if (look) return fit(std::ifstream(folder + "/" + start + "/choices_history.tsv") ? folder + "/" + start : folder, f) ? 0 : 1;
    if (wait < 1 << 30) {                                       // what trade and markets brought until then they go on bringing: the curves of the last month of peace
        std::erase_if(f.events, [&](auto& c) { return c.day >= wait; }), std::erase_if(f.choices, [&](auto& c) { return c.day >= wait; });
        const int infantry = f.data->type("infantry");
        for (int y = dateOf(wait).year; orders > 0 && infantry >= 0 && y < 1946; ++y) if (const int d = dayOf({y, 8, 1}); d >= wait) f.choices.push_back({d, "raise." + f.data->types[size_t(infantry)].id, orders, "ours", ""});
    }

    if (!tilts.empty()) {
        const int first = from > f.data->begins ? from : f.data->begins + 1, last = dayOf(dateOfMonth(monthOf(first) + span));
        const auto play = [&](bool with) { return run(f, last, [&](Economy& x) { if (with && x.today() == first) for (auto& [key, v] : tilts) { if (key[0] == '=') decree(x, key.substr(1), v, last + 1); else tilt(x, key, int(v), last + 1); } }); };
        const Economy a = play(false), b = play(true);
        for (auto& [key, v] : tilts) if (dial(a, key[0] == '=' ? key.substr(1) : key).first < 0) std::printf("no such dial: %s\n", key.c_str());
        static const char* const sums[] = {"steel", "made.coal", "ammo", "tanks", "aircraft", "kind.at_gun", "kind.field_gun", "kind.heavy_howitzer", "kind.flak_heavy", "kind.truck", "kind.wagon", "kind.fighter", "kind.bomber", "begun.submarine", "homegoods", "imports", "exports", "called"};
        static const char* const ends[] = {"stock.coal", "stock.grain", "stock.petrol", "stock.fueloil", "stock.avgas", "stock.rubber", "stock.copper", "exchange", "clearing", "service.army", "ration", "comfort", "led", "fit", "work.farm", "work.arms", "divisions"};
        const auto line = [&](const char* k, double x, double y) { if (std::fabs(y - x) > 1e-9 && std::fabs(y - x) >= .02 * std::max(std::fabs(x), 1e-9)) std::printf("  %-22s %12.4g %12.4g %+6.0f %%\n", k, x, y, x ? 100 * (y / x - 1) : 0.0); };
        for (const char* k : sums) { double x = 0, y = 0, v = 0; for (int m = monthOf(first); m < monthOf(last); ++m) value(a, *a.month(m), k, v), x += v, value(b, *b.month(m), k, v), y += v; line(k, x, y); }
        for (const char* k : ends) { double x = 0, y = 0; value(a, a.months().back(), k, x), value(b, b.months().back(), k, y), line(k, x, y); }
        for (size_t i = 0; i < f.data->designs.size(); ++i) line(("held." + f.data->designs[i].id).c_str(), double(a.months().back().held[i]) / 1000, double(b.months().back().held[i]) / 1000);
        return 0;
    }
    if (winters) {
        Economy x;
        x.policy = f.start, x.begin(f.data);
        Replay r(f);
        while (x.today() < until) {
            const Demand last = r.day(x);
            x.day(last);
            for (auto q : winter(x)) {
                write(q, x, last);
                if (q.answers.size() < 2) { x.settle(q.code), std::printf("%s  %s: not put\n", dayWords(x.today()).c_str(), q.title.c_str()); continue; }
                std::printf("%s  %s: %s\n  %s\n", dayWords(x.today()).c_str(), q.from.c_str(), q.title.c_str(), q.text.c_str());
                for (auto& a : q.answers) std::printf("  - %s: %s\n", a.word.c_str(), a.price.c_str());
                answer(x, q, std::min(reply, int(q.answers.size()) - 1));
            }
            for (auto& k : x.echoes()) if (k.came >= 0 && k.day == x.today()) std::printf("%s  came of question %d: %s\n", dayWords(k.day).c_str(), k.code, echoWords(*f.data, k).c_str());
        }
        return 0;
    }
    if (wanted) {
        Economy x;
        x.policy = f.start, x.begin(f.data);
        Replay r(f);
        Demand last;
        while (x.today() < until) last = r.day(x), x.day(last);
        const auto t0 = std::chrono::steady_clock::now();
        const Outlook as = foresee(f, x, true, 365, last);
        for (int k : {LightTank, MediumTank, SupportTank, FieldGun, HeavyHowitzer, AntiTank, Truck, MachineGun}) {
            int64_t depot = 0, out = 0;
            for (size_t i = 0; i < f.data->designs.size(); ++i) if (f.data->designs[i].kind == k) depot += x.depot(int(i)), out += x.fielded(int(i));
            std::printf("kind %d: %lld in the depots, %lld with the troops, %lld made in the last month\n", k, static_cast<long long>(depot / 1000), static_cast<long long>(out / 1000), static_cast<long long>([&] { int64_t n = 0; if (!x.months().empty()) for (size_t i = 0; i < f.data->designs.size(); ++i) if (f.data->designs[i].kind == k) n += x.months().back().built[i]; return n / 1000; }()));
        }
        std::printf("a year ahead in %.1f ms; %zu divisions come by themselves\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 1e3, as.ready.size());
        for (auto& w : wants(x)) if (w.of[0].kind == Work::Raise) for (auto& k : w.of) {        // five of a kind side by side: does it hurt?
            Economy y = x;
            std::vector<int> ids;
            for (int i = 0; i < kPlaces; ++i) ids.push_back(y.start(k));
            const Outlook o = foresee(f, y, true, 365, last);
            std::printf("five times %s:", title(*f.data, k).c_str());
            for (int id : ids) std::printf(" %s;", o.day(id) < 0 ? "not in a year" : dayWords(o.day(id)).c_str());
            std::printf(" armies' weapons %d against %d, trained men %lld\n", o.armed, as.armed, static_cast<long long>(x.trained()));
        }
        {                                                       // one of each, side by side, against each alone
            Economy y = x;
            std::vector<std::pair<int, Work>> ids;
            for (auto& w : wants(x)) if (w.of[0].kind >= Work::Pieces && y.running() < kPlaces) ids.push_back({y.start(w.of[0]), w.of[0]});
            const Outlook o = foresee(f, y, true, 365, last);
            for (auto& [id, k] : ids) { Economy z = x; const int one = z.start(k); std::printf("side by side: %s %s, alone %s\n", title(*f.data, k).c_str(), dayWords(o.day(id)).c_str(), dayWords(foresee(f, z, true, 365, last).day(one)).c_str()); }
        }
        for (auto& w : wants(x)) for (auto& k : w.of) {
            Economy y = x;
            const int id = y.start(k);
            const Outlook o = foresee(f, y, true, 365, last);
            const int day = o.day(id);
            const int alone = itself(x, as, k);
            std::printf("%-18s %-38s %-18s %-22s takes: %s\n", w.group.c_str(), title(*f.data, k).c_str(), day < 0 ? "not in a year" : dayWords(day).c_str(), alone < 0 ? "" : ("alone " + dayWords(alone)).c_str(), takes(y, as, o, id).c_str());
        }
        return 0;
    }
    Economy e = run(f, until, [&](Economy& x) { if (x.today() >= from) for (auto& h : held) set(x.policy, *f.data, h.first, h.second);
        if (papers || reply) for (auto& q : open(x)) if (q.came == x.today() || x.today() == q.due - 1) {
            const bool first = q.came == x.today();
            if (!first && !reply) continue;
            write(q, x, usual(x, {}));
            if (q.answers.size() < 2) continue;
            const Date t = dateOf(q.came), u = dateOf(q.due);
            if (papers && first) { std::printf("%d-%02d-%02d  %s: %s (until %d-%02d-%02d)\n  %s\n", t.year, t.month, t.day, q.from.c_str(), q.title.c_str(), u.year, u.month, u.day, q.text.c_str()); for (auto& o : q.answers) std::printf("  [ ] %s. %s\n", o.word.c_str(), o.price.c_str()); std::printf("\n"); }
            if (reply && first) answer(x, q, std::min(reply, int(q.answers.size()) - 1));
        }
        if (steel && quarterBegins(x.today())) {
            const Conference c = conference(x, x.policy);
            int64_t all = 0;
            for (auto& o : c.office) all += o.asks;
            std::printf("%s: %lld t of steel a month, %lld asked\n", monthName(monthOf(x.today())).c_str(), static_cast<long long>(c.steel / 1000), static_cast<long long>(all / 1000));
            for (int o = 0; o < kOffices; ++o) std::printf("  %-10s asks %7lld gets %7lld  %s\n", kOfficeName[o], static_cast<long long>(c.office[o].asks / 1000), static_cast<long long>(c.office[o].gets / 1000), c.office[o].without.c_str());
        }
    });
    if (steel || papers) return 0;
    if (plan) {
        auto day = [](int d) { char b[40]; if (d < 0) return std::string("-"); const Date t = dateOf(d); std::snprintf(b, sizeof b, "%04d-%02d-%02d", t.year, t.month, t.day); return std::string(b); };
        std::printf("id\ttype\tstep\thistory\tbegun\tstands\tquality\tparents\n");
        for (size_t i = 0; i < f.data->plan.size(); ++i) {
            const Planned& p = f.data->plan[i];
            const Formation* q = nullptr;
            for (auto& x : e.formations()) if (x.plan == int(i)) q = &x;
            std::string parents;
            for (int k : p.parents) parents += (parents.empty() ? "" : ",") + f.data->plan[size_t(k)].id;
            std::printf("%s\t%s\t%s\t%s\t%s\t%s\t%d\t%s\n", p.id.c_str(), f.data->types[size_t(p.type)].id.c_str(), p.step.c_str(), day(p.history).c_str(), day(e.begun(int(i))).c_str(),
                !q ? "" : p.there ? "first day" : q->stage == Formation::Field ? day(q->since).c_str() : "at home", q ? q->quality : 0, parents.c_str());
        }
        return 0;
    }
    if (!series.empty()) {
        std::vector<std::string> ids;
        for (size_t i = 0; i <= series.size();) { size_t c = std::min(series.find(',', i), series.size()); ids.push_back(series.substr(i, c - i)), i = c + 1; }
        std::printf("month");
        for (auto& i : ids) std::printf("\t%s", i.c_str());
        for (auto& m : e.months()) { std::printf("\n%s", monthName(m.month).c_str()); for (auto& i : ids) { double v = 0; if (!value(e, m, i, v)) { std::fprintf(stderr, "no series %s\n", i.c_str()); return 2; } std::printf("\t%.4g", v); } }
        std::printf("\n");
        return 0;
    }
    if (rows) { table(e); return 0; }
    if (shops) { shopTable(e); return 0; }
    if (report) {
        for (auto& m : e.months()) if (only.empty() || only == monthName(m.month)) { for (auto& s : e.report(m)) std::printf("%s\n", s.c_str()); std::printf("\n"); }
        return 0;
    }
    std::printf("%s", compare(e, f).text.c_str());
    std::printf("state %016llx after %d days\n", static_cast<unsigned long long>(e.hash()), e.today());
    return 0;
}
