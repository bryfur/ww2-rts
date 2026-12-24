// Who writes to a country (data/countries/<ID>/letters.txt), without a map: the rough world of src/states and the books of that country, side by side, two years in a second. From 1936 where it
// keeps books from then on, else from 1939; until its own war, or two years into the great one.
//   out/test_letters [ID]                    the checks, for every country that has letters, or that one, five to thirty seconds each; without an ID also the next
//   out/test_letters first [ID] [show]       the first ninety days of all six from both starts: how many papers, and the longest wait; two seconds
//   out/test_letters saves                   whatever anybody can sign, in every country and from both starts, is saved and opened again as it was: ten seconds
//   out/test_letters show [ID] [SEED] [N] [war]    every paper with its day, and how the bread stands; N: he always gives the Nth answer, 4: now this, now that, 0: he never answers; war: from September 1939, his own war too
#include "nation/compare.hpp"
#include "nation/lands.hpp"
#include "states/rough.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
using namespace states;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-100s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }
int64_t strong[kPowers] = {}, grows[kPowers] = {};

// The books of a country: its folder, or without one what the rule makes of its row, with thirty divisions such as they were in the smaller armies.
bool books(const std::string& folder, const std::string& name, nation::Files& f, std::string& error, const char* start = "1939-09-01") {
    if (std::filesystem::exists(folder + "/start.tsv")) return nation::load(folder, f, error, start);
    nation::LandForces forces;
    forces.kinds.push_back({"infantry", "Infantry Division", 15000, 5000, 60, 0, 40, 18, 9, 0, false, 30}), forces.men = 450000, forces.planes[0] = 150, forces.planes[1] = 80, forces.planes[3] = 100;
    nation::LandBook b;
    return nation::makeLand("data/countries", name, calendar::dayOf(std::atoi(start), std::atoi(start + 5), 1), forces, b, error) && nation::load("data/nation", f, error, start, &b.shelf);
}

struct Home {
    Rough w;
    const nation::Files* f = nullptr;                           // nullptr: this country keeps no books yet
    nation::Economy e;
    int me = -1;
    std::map<int, int> came;                                    // letter, how often
    std::vector<int> days;                                      // of every paper
    std::set<std::pair<int, int>> asked;                        // questions of a crisis that lie there: which, and what kind
    void begin(std::shared_ptr<const Data> d, const nation::Files* files, int who, uint64_t seed) {
        me = who, f = files, w.states.player = me, w.states.books = f;
        int day = 0;
        calendar::read(d->start.c_str(), day);
        w.begin(d, day, seed, strong, grows);
        if (me == w.p("ES")) w.strength[me] = 9000;             // as on the map: 25 divisions with less than half of their men
        if (f) e.policy = f->start, e.begin(f->data);
    }
    // One day, as campaign/states.cpp and campaign/paths.cpp do it.
    void day(int answer, bool show) {
        Side& s = w.view.side[me];
        if (f) {
            nation::decide(*f, e);
            e.day({});
            const nation::Month m = e.months().empty() ? e.now() : e.months().back();
            if (m.ration > 0) s.bread = int16_t(m.ration / 10);
            if (m.railWant > 0) s.trains = int16_t(std::min(100, 100 * m.railDone / m.railWant));
            if (m.used[nation::Petrol] > 0) s.petrol = int16_t(std::min<int64_t>(999, e.stock(nation::Petrol) * std::max(1, m.days) / m.used[nation::Petrol]));
        }
        for (int p = 0; p < kPowers; ++p) w.view.stands[p] = {};
        if (const int fr = w.p("FR"), de = w.p("DE"); w.view.side[fr].beaten) w.view.stands[w.p("ES")] |= bit(de);
        const int before = w.states.before().matter;
        std::set<int> lay;
        for (auto& a : w.states.asks()) lay.insert(a.row);
        w.states.books = f;
        for (const Act& a : w.day()) {
            if (a.by != me) { if (show && (a.what == What::War || a.what == What::Truce || a.what == What::LayDown)) printf("%s        | %s\n", calendar::words(a.day).c_str(), a.text.c_str()); continue; }
            if (a.what == What::Decree && f) { if (a.text[0] == '=') nation::decree(e, a.text.substr(1), a.row, a.due); else nation::tilt(e, a.text, a.row, a.due); }
            if (a.what == What::Order && a.text == "strength") w.strength[me] = 20000 * a.row / 100;
            if (a.what == What::Order && a.text == "gold" && f) e.gain(int64_t(a.row) * 1000);
            if (a.what == What::Order && a.text == "goods:grain" && f) e.seize(nation::Grain, int64_t(a.row) * 1000000);
            if (a.what == What::Order && a.text == "goods:petrol" && f) e.seize(nation::Petrol, int64_t(a.row) * 1000000);
            if (show && a.what == What::Order && (a.text.starts_with("dig") || a.text.starts_with("landmark") || a.text.starts_with("study") || a.text.starts_with("raise") || a.text.starts_with("troops"))) printf("%s        # %s\n", calendar::words(a.day).c_str(), a.text.c_str());
            if (show && a.what != What::Order && a.what != What::Decree && a.what != What::Ask) printf("%s        > %s\n", calendar::words(a.day).c_str(), a.text.c_str());
        }
        auto line = [&](const std::string& who, const std::string& title) { days.push_back(w.view.day); if (show) printf("%-18s %-26s %-40s bread %d, trains %d, petrol %d days\n", calendar::words(w.view.day - 1).c_str(), who.c_str(), title.c_str(), s.bread, s.trains, s.petrol); };
        for (auto& a : w.states.asks()) if (!lay.count(a.row)) { line("own government", w.data->acts[size_t(a.row)].text); const int n = answer < 4 ? answer : answer == 5 ? (w.data->acts[size_t(a.row)].id == "esdemob" ? 3 : 1) : 1 + w.luck(a.row * 17 + 3) % 3; if (n == 2) w.states.middle(a.row); else if (n) w.states.answer(a.row, n == 3 ? Reply::No : Reply::Go); }
        std::set<std::pair<int, int>> ask;                      // and the steps before a war in a crisis of others
        for (auto& c : w.states.choices()) if (ask.insert({c.question, int(c.kind)}).second && !asked.count({c.question, int(c.kind)})) line("own government", w.data->questions[size_t(c.question)].title);
        asked = ask;
        const auto now = w.states.before();
        if (show && now.matter < 0 && !days.empty() && w.view.day - days.back() >= 40 && (w.view.day - days.back()) % 20 == 0) {          // nobody writes: is there anybody left?
            printf("%s        nobody has written for %d days; there are:", calendar::words(w.view.day).c_str(), w.view.day - days.back());
            for (size_t i = 0; i < w.data->matters.size(); ++i) if (const auto& m = w.data->matters[i]; m.letter && !m.other && m.power == me && w.states.answered(int(i)) < 0 && w.states.holds(m.needs)) printf(" %s", m.id.c_str());
            for (size_t q = 0; q < w.data->questions.size(); ++q) if (const auto& c = w.states.crisis(int(q)); c.stage >= States::Talks && c.stage <= States::Fighting) printf(" [%s: table %d brief %d mine %d rise %d]", w.data->questions[q].id.c_str(), c.table, c.brief, c.mine, c.rise);
            puts("");
        }
        if (now.matter < 0 || now.matter == before) return;
        const auto& q = w.data->matters[size_t(now.matter)];
        if (q.letter) ++came[now.matter];
        line(q.letter ? q.writer : "own cabinet", q.topic);
        if (!answer) return;
        std::vector<int> there;
        for (size_t i = 0; i < q.answers.size(); ++i) if (w.states.offered(now.matter, int(i))) there.push_back(int(i));
        int dice = 7;                                           // by its name and not by its place in the list: one letter more must not make other worlds of these
        for (char c : q.letter ? q.id : q.topic) dice = (dice * 33 + uint8_t(c)) & 0xffffff;
        int n = answer < 4 ? answer : 1 + w.luck(dice) % 3;                               // 4: now this, now that
        if (answer == 5) {                                      // 5: one who feeds his country out of London's hand, keeps his army, and offers himself to Berlin all the same
            auto worth = [&](int i) { int v = 0; for (auto& x : q.answers[size_t(there[size_t(i)])].effects) v += x.kind == Effect::Goods ? x.value * (x.key == "petrol" ? 3 : 1) : x.kind == Effect::Alarm && x.a == w.p("GB") ? -4 * x.value : 0; return v; };
            n = 1;
            if (q.id != "es_offer") for (int i = 1; i < int(there.size()); ++i) if (worth(i) > worth(n - 1)) n = i + 1;
        }
        w.states.settle(now.matter, there[size_t(std::min<int>(n, int(there.size())) - 1)]);
    }
};
// Those beyond the chart, Japan and China: their own war begins years before Europe's, so there is no peace to be looked at by itself. From either start to the summer of 1942, whatever they fight meanwhile.
int beyond(int me, const std::shared_ptr<const Data> (&starts)[2], bool show, int argc, char** argv) {
    const std::string id = starts[0]->powers[size_t(me)].id, folder = "data/countries/" + id + "/economy";
    const int first[2] = {0, calendar::dayOf(1939, 9, 1)}, until = calendar::dayOf(1942, 8, 1);
    nation::Files books[2];
    std::string none;
    bool kept[2];
    for (int k : {0, 1}) kept[k] = k ? nation::load(folder, books[k], none) : nation::load(folder, books[k], none, "1936-01-01");
    if (!kept[0] || !kept[1]) printf("      %s keeps no books%s: answers that only turn dials are not offered\n", id.c_str(), kept[0] ? " in 1939" : kept[1] ? " in 1936" : "");
    if (show) {
        const int k = argc > 5;                                 // "show JP 1 0 war": from September 1939
        Home h;
        h.begin(starts[k], kept[k] ? &books[k] : nullptr, me, argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1);
        while (h.w.view.day < until && !h.w.view.side[me].beaten) h.day(argc > 4 ? std::atoi(argv[4]) : 0, true);
        return 0;
    }
    std::set<int> all, came;
    for (size_t i = 0; i < starts[0]->matters.size(); ++i) if (const auto& m = starts[0]->matters[i]; m.letter && m.power == me) all.insert(int(i));
    int papers = 0, worst[2] = {}, worlds = 0, months = 0, empty = 0;
    std::string when[2];
    for (int k : {0, 1}) for (int answer = 0; answer < 5; ++answer) for (uint64_t seed = 1; seed <= (answer == 4 ? 8 : 2); ++seed) {
        Home h;
        h.begin(starts[k], kept[k] ? &books[k] : nullptr, me, seed);
        while (h.w.view.day < until && !h.w.view.side[me].beaten) h.day(answer, false);
        ++worlds, papers += int(h.days.size());
        for (auto& [i, n] : h.came) came.insert(starts[0]->letter(starts[k]->matters[size_t(i)].id));
        int last = first[k];
        for (size_t i = 0; i <= h.days.size(); ++i) {
            const int day = i < h.days.size() ? h.days[i] : h.w.view.day;
            if (day - last > worst[k]) worst[k] = day - last, when[k] = calendar::words(day) + ", seed " + std::to_string(seed) + ", answer " + std::to_string(answer);
            last = day;
        }
        for (int day = first[k]; day + 30 <= h.w.view.day; day += 30) ++months, empty += std::none_of(h.days.begin(), h.days.end(), [&](int x) { return x > day && x <= day + 30; });
    }
    check(came.size() == all.size(), id + ": letters that came in one of " + std::to_string(worlds) + " worlds, of " + std::to_string(all.size()), double(came.size()));
    for (int m : all) if (!came.count(m)) printf("      never: %s\n", starts[0]->matters[size_t(m)].id.c_str());
    for (int k : {0, 1}) check(worst[k] <= 150, id + (k ? ", from 1939" : ", from 1936") + ": the longest time without a paper, days (" + when[k] + ")", worst[k]);
    printf("      %s: %.1f papers a world; months with nothing to sign: %d of %d\n", id.c_str(), double(papers) / std::max(1, worlds), empty, months);
    for (int k : {0, 1}) {                                      // where nobody leads it nobody writes to it
        auto without = std::make_shared<Data>(*starts[k]);
        std::erase_if(without->matters, [](auto& m) { return m.letter; });
        Rough x, y;
        x.begin(starts[k], first[k], 3, strong, grows), y.begin(without, first[k], 3, strong, grows);
        int differ = 0;
        while (x.view.day < until) {
            const auto a = x.day(), b = y.day();
            differ += a.size() != b.size();
            for (size_t i = 0; i < a.size() && i < b.size(); ++i) differ += a[i].text != b[i].text || a[i].by != b[i].by;
        }
        check(!differ, id + ": nobody leads it: days on which the letters change anything", differ);
    }
    return 0;
}
}  // namespace

int main(int argc, char** argv) {
    std::string error;
    const std::string folder = "data/states";
    std::shared_ptr<const Data> starts[2];                      // 1936 and 1939
    for (int k : {0, 1}) {
        auto data = std::make_shared<Data>();
        data->world = !k;                                       // Washington, Ottawa and Canberra write too; and in the other start nobody stumbles where they are missing
        if (!read(folder, k ? "1939-09-01" : "1936-01-01", *data, error) || !Rough::numbers(folder, *data, strong, grows, error)) return printf("FAIL  %s\n", error.c_str()), 1;
        starts[k] = data;
    }
    if (argc > 1 && !std::strcmp(argv[1], "first")) {           // nobody sits for a month without somebody at the door
        for (int k : {0, 1}) for (const char* id : {"FR", "GB", "DE", "IT", "SU", "ES"}) {
            if (argc > 2 && std::strcmp(argv[2], id) && std::strcmp(argv[2], "show")) continue;
            const bool tell = !std::strcmp(argv[argc - 1], "show");
            nation::Files f;
            const std::string folder_ = !std::strcmp(id, "DE") ? "data/nation" : std::string("data/countries/") + id + "/economy";
            const bool books = nation::load(folder_, f, error, k ? "1939-09-01" : "1936-01-01");            // Spain of 1936 keeps none
            auto h_war = [](const std::string& n) { return n == "FR" || n == "GB" || n == "DE"; };         // at war from the first week
            for (int answer : {4, 0}) {
            int least = 1 << 30, wait = 0, all = 0, runs = 0;
            for (uint64_t seed = 1; seed <= 4; ++seed, ++runs) {
                Home h;
                h.begin(starts[k], books ? &f : nullptr, starts[k]->power(id), seed);
                const int first = h.w.view.day;
                if (tell && seed == 1) printf("---- %s %s, %s\n", id, k ? "1939" : "1936", answer ? "answering" : "silent");
                const int uk = starts[k]->power("GB");
                auto joined = [&] { return !(k && h_war(id)) && h.me != uk && h.w.view.side[h.me].foes.has(uk); };
                while (h.w.view.day < first + 90 && !h.w.view.side[h.me].beaten && !joined()) h.day(answer, tell && seed == 1);
                if (joined()) { --runs; continue; }                                  // its own first answer led it into the great war, and there the front writes
                int last = first, longest = 0;
                for (int d : h.days) longest = std::max(longest, d - last), last = d;
                longest = std::max(longest, first + 90 - last), wait = std::max(wait, longest), least = std::min(least, int(h.days.size())), all += int(h.days.size());
            }
            // Whoever answers on the day has the next paper within ten days or so; in the month of the Rhineland, in which nobody else writes, within four weeks. Whoever lets everything lie has fewer: what lies there keeps the others away until its day.
            check(runs > 1 && least >= (answer ? 8 : 5) && wait <= 29, std::string(id) + (k ? " 1939" : " 1936") + (answer ? ", answering" : ", silent") + ": the longest wait in the first ninety days " + std::to_string(wait) + " days; papers in the mean " + std::to_string(all / std::max(1, runs)) + ", the fewest", least);
            }
        }
        return failures != 0;
    }
    const bool show = argc > 1 && !std::strcmp(argv[1], "show");
    const char* only = argc > (show ? 2 : 1) ? argv[show ? 2 : 1] : nullptr;
    auto wide = std::make_shared<Data>();                       // 1939 with those beyond the chart
    wide->world = true;
    if (!read(folder, "1939-09-01", *wide, error)) return printf("FAIL  %s\n", error.c_str()), 1;
    const std::shared_ptr<const Data> whole_[2] = {starts[0], wide};
    std::set<int> who, afar;
    for (auto& m : starts[1]->matters) if (m.letter) who.insert(m.power);
    for (auto& m : wide->matters) if (m.letter && wide->far(m.power)) afar.insert(m.power);
    for (int me : afar) if (!only || starts[0]->powers[size_t(me)].id == only) beyond(me, whole_, show, argc, argv);
    check(!who.empty(), "countries with letters", double(who.size()));
    for (int me : who) {
        const std::string id = starts[1]->powers[size_t(me)].id, called = starts[1]->powers[size_t(me)].name;
        if (only && id != only) continue;
        nation::Files f;
        const std::string folder_ = id == "DE" ? "data/nation" : "data/countries/" + id + "/economy";
        const bool early = books(folder_, called, f, error, "1936-01-01");
        if (!early) f = {};
        if (!early && !books(folder_, called, f, error)) return printf("FAIL  %s\n", error.c_str()), 1;
        const std::shared_ptr<const Data> d = starts[!early];
        const int first = early ? 0 : calendar::dayOf(1939, 9, 1), until = calendar::dayOf(early ? 1939 : 1941, 9, 1);
        if (show) {
            Home h;
            nation::Files late;                                 // "show FR 2 1 war": from 1 September 1939 on, its own war too
            const bool own = argc > 5;
            if (own && !books(folder_, called, late, error)) return printf("FAIL  %s\n", error.c_str()), 1;
            h.begin(own ? starts[1] : d, own ? &late : &f, me, argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1);
            while (h.w.view.day < (own ? calendar::dayOf(1942, 1, 1) : until) && !h.w.view.side[me].beaten) h.day(argc > 4 ? std::atoi(argv[4]) : 0, true);
            for (auto& m : h.e.months()) printf("%s bread %d trains %d\n", nation::monthName(m.month).c_str(), m.ration / 10, m.railWant ? 100 * m.railDone / m.railWant : 0);
            continue;
        }
        std::set<int> all, letters, war, exile;                        // war: those that come only while it fights itself
        for (size_t i = 0; i < d->matters.size(); ++i) if (const auto& m = d->matters[i]; m.letter && !m.other && m.power == me && std::none_of(m.needs.begin(), m.needs.end(), [&](const Fact& f) { return f.kind == Fact::From && f.no && !f.either && f.a <= first; })) if (std::any_of(m.needs.begin(), m.needs.end(), [&](const Fact& f) { return f.kind == Fact::Exile && f.a == me && !f.no; })) exile.insert(int(i)); else (std::any_of(m.needs.begin(), m.needs.end(), [&](const Fact& f) { return (f.kind == Fact::AtWar && f.a == me && !f.no && !f.either) || (f.kind == Fact::From && f.a >= calendar::dayOf(1939, 8, 20) && !f.no && !f.either); }) ? war : letters).insert(int(i));
        int worst = 0, slow = 0, least = 1 << 30, papers = 0;
        double low[6] = {};
        int lasted = 0, months = 0, empty = 0;                  // months of peace in worlds that lasted, and those in which nothing came
        for (int answer = 0; answer < 6; ++answer) for (uint64_t seed = 1; seed <= (answer == 4 ? 28 : answer == 5 ? 10 : 3); ++seed) {
            Home h;
            h.begin(d, &f, me, seed);
            while (h.w.view.day < until && !h.w.view.side[me].beaten && !h.w.view.side[me].foes) {
                if (answer == 5 && seed > 4 && h.w.view.day > until - 400) {          // and a world in which Germany has lost
                    const int de = h.w.p("DE");
                    h.w.view.side[de].beaten = true, h.w.view.side[de].foes = {}, h.w.strength[de] = 0;
                    for (auto& o : h.w.view.side) o.foes &= ~Bits{de};
                }
                h.day(answer, false);
                if (answer && !h.days.empty() && h.w.view.day - h.days.back() == 100) for (size_t q = 0; q < d->questions.size(); ++q) if (const auto& c = h.w.states.crisis(int(q)); c.stage >= States::Talks && c.stage <= States::Fighting)       // what keeps everybody else away
                    printf("      %s, %s, seed %d, answer %d, 100 days without a paper: open is %s: stage %d, rise %d, table %d, brief %d, mine %d, asked by %s%s\n", id.c_str(), calendar::words(h.w.view.day).c_str(), int(seed), answer, d->questions[q].id.c_str(), int(c.stage), int(c.rise), int(c.table), int(c.brief), int(c.mine), c.claimant >= 0 ? d->powers[size_t(c.claimant)].id.c_str() : "-", c.claimant >= 0 && h.w.view.side[c.claimant].beaten ? ", who is beaten" : "");
            }
            const bool whole = h.w.view.day >= until;
            for (int day = first; day + 30 <= h.w.view.day; day += 30) ++months, empty += std::none_of(h.days.begin(), h.days.end(), [&](int x) { return x > day && x <= day + 30; });
            lasted += whole;
            for (auto& [k, n] : h.came) if (letters.count(k)) all.insert(k);
            for (size_t i = 1; i < h.days.size(); ++i) (answer ? worst : slow) = std::max(answer ? worst : slow, h.days[i] - h.days[i - 1]);
            for (size_t i = 1; i < h.days.size(); ++i) if (h.days[i] - h.days[i - 1] == std::max(answer ? worst : slow, 90)) printf("      %s: %d days before %s, seed %d, answer %d\n", id.c_str(), h.days[i] - h.days[i - 1], calendar::words(h.days[i]).c_str(), int(seed), answer);
            if (whole) least = std::min(least, int(h.days.size()));
            papers += int(h.days.size());
            int bread = 1000;
            for (auto& m : h.e.months()) bread = std::min(bread, m.ration);
            low[answer] += bread / 30.0;
        }
        // What can only come once others are at war, to a country that is not: in worlds of the later start, to the end of 1941.
        if (early && all.size() < letters.size()) if (nation::Files late; books(folder_, called, late, error)) for (uint64_t seed = 1; seed <= 20 && all.size() < letters.size(); ++seed) {
            Home h;
            h.begin(starts[1], &late, me, seed);
            while (h.w.view.day < calendar::dayOf(1942, 1, 1) && !h.w.view.side[me].beaten) h.day(int(1 + seed % 4), false);
            for (auto& [k, n] : h.came) if (letters.count(k)) all.insert(k);
        }
        check(all.size() == letters.size(), id + ": letters that came in one of 50 worlds, of " + std::to_string(letters.size()), double(all.size()));
        check(early || lasted > 30, id + ": worlds in which it stayed out of the war to the end", lasted);
        for (int m : letters) if (!all.count(m)) printf("      never: %s\n", d->matters[size_t(m)].id.c_str());
        check(slow <= 95, id + ": the longest time without a paper for whoever never answers, also where the great war is over early, days", slow);
        check(worst <= 135, id + ": and for whoever answers on the same day, in wars that went otherwise too", worst);
        check(least >= 20, id + ": papers in worlds without a war of its own, the fewest", least);
        printf("      %s: months with nothing to sign: %d of %d\n", id.c_str(), empty, months);
        printf("      %s: %.1f papers a world; the worst month's bread, per cent: silent %.1f, always the first answer %.1f, the second %.1f, the third %.1f\n", id.c_str(), papers / 50.0, low[0], low[1], low[2], low[3]);
        if (!war.empty()) {                                     // Its own war: from 1 September 1939 to the end of 1941, or until it is beaten.
            nation::Files late;
            if (!books(folder_, called, late, error)) return printf("FAIL  %s\n", error.c_str()), 1;
            std::set<int> came;
            int days = 0, silent = 0, longest = 0, got = 0;
            std::string when;
            for (int answer = 0; answer < 5; ++answer) for (uint64_t seed = 1; seed <= (answer == 4 ? 18 : 3); ++seed) {
                Home h;
                h.begin(starts[1], &late, me, seed);
                int last = h.w.view.day;
                size_t seen = 0;
                while (h.w.view.day < calendar::dayOf(1942, 1, 1) && !h.w.view.side[me].beaten) {
                    h.day(answer, false);
                    if (!h.w.view.side[me].foes || h.days.size() > seen) { got += int(h.days.size() - seen), seen = h.days.size(), last = h.w.view.day; continue; }
                    ++days, silent += h.w.view.day - last > 45;
                    if (h.w.view.day - last > longest) longest = h.w.view.day - last, when = calendar::words(h.w.view.day) + ", seed " + std::to_string(seed) + ", answer " + std::to_string(answer);
                }
                for (auto& [k, n] : h.came) came.insert(k);
            }
            int there = 0;
            for (int m : war) if (came.count(m)) ++there; else printf("      never in its war: %s\n", d->matters[size_t(m)].id.c_str());
            check(there == int(war.size()), id + ": letters in its own war that came in one of 30 worlds, of " + std::to_string(war.size()), there);
            check(longest <= 95 || id == "DE", id + ": the longest time in its own war without a paper" + (id == "DE" ? ", its papers about steel each quarter not counted" : "") + ", days (" + when + ")", longest);
            printf("      %s: %.1f papers in a world from September 1939 on; days of war that came after 45 without one, per cent: %.1f\n", id.c_str(), got / 30.0, 100.0 * silent / std::max(1, days));
        }
        if (!exile.empty()) {                                   // Lost, and fighting on from abroad: from three weeks of war to the end of 1941, in worlds of all kinds.
            nation::Files late;
            if (!books(folder_, called, late, error)) return printf("FAIL  %s\n", error.c_str()), 1;
            std::set<int> came;
            int got = 0;
            for (int answer = 1; answer < 5; ++answer) for (uint64_t seed = 1; seed <= 8; ++seed) {
                Home h;
                h.begin(starts[1], &late, me, seed);
                while (h.w.view.day < calendar::dayOf(1942, 1, 1)) {
                    if (h.w.view.day >= calendar::dayOf(1939, 9, 28)) h.w.view.side[me].beaten = h.w.view.side[me].away = true, h.w.view.side[me].foes = {}, h.w.strength[me] = 0;
                    const size_t had = h.days.size();
                    h.day(answer, false);
                    got += h.w.view.side[me].away ? int(h.days.size() - had) : 0;
                }
                for (auto& [k, n] : h.came) came.insert(k);
            }
            int there = 0;
            for (int m : exile) if (came.count(m)) ++there; else printf("      never to a government abroad: %s\n", d->matters[size_t(m)].id.c_str());
            check(there == int(exile.size()), id + ": letters to its government abroad that came in one of 32 worlds, of " + std::to_string(exile.size()), there);
            printf("      %s: %.1f papers in a world after the country is lost\n", id.c_str(), got / 32.0);
        }
        {   // Out of a file at any moment: the same war.
            Home a;
            a.begin(d, &f, me, 5);
            int differ = 0;
            while (a.w.view.day < until - 200) {
                a.day(1 + a.w.view.day % 3, false);
                if (a.w.view.day % 40) continue;
                States s;
                s.player = me;
                if (!s.load(a.w.states.save(), d)) { printf("FAIL  %s: a world that cannot be opened, %s\n", id.c_str(), calendar::words(a.w.view.day).c_str()), ++differ; break; }
                if (s.hash() != a.w.states.hash()) ++differ;
                s.player = a.w.states.player, a.w.states = s;
            }
            check(!differ, id + ": saved and opened again, moments that differ", differ);
        }
        {   // Where nobody leads this country nobody writes to it, and the world is the one without letters.
            auto without = std::make_shared<Data>(*d);
            std::erase_if(without->matters, [](auto& m) { return m.letter; });
            Rough x, y;
            x.begin(d, first, 3, strong, grows), y.begin(without, first, 3, strong, grows);
            int differ = 0;
            while (x.view.day < until) {
                const auto a = x.day(), b = y.day();
                differ += a.size() != b.size();
                for (size_t i = 0; i < a.size() && i < b.size(); ++i) differ += a[i].text != b[i].text || a[i].by != b[i].by;
            }
            check(!differ, id + ": nobody leads it: days on which the letters change anything", differ);
        }
    }
    if (show) return 0;
    {   // What a laboratory is asked for has to be a programme.
        std::set<std::string> known;
        std::ifstream in("data/research/programmes.tsv");
        for (std::string l; std::getline(in, l);) known.insert(l.substr(0, l.find('\t')));
        int strange = 0;
        for (auto& m : starts[0]->matters) for (auto& a : m.answers) for (auto& e : a.effects) if (e.kind == Effect::Study && !known.count(e.key)) ++strange, printf("FAIL  %s: no programme %s\n", m.id.c_str(), e.key.c_str());
        check(!strange, "programmes that a letter speaks of and nobody knows", strange);
    }
    // Whatever anybody can sign, in every country and from both starts: saved in the same hour and opened again it is the same world, byte for byte; and on the next morning, when the orders are out.
    for (auto& d : {starts[0], starts[1], whole_[1]}) if (!only || !std::strcmp(only, "saves")) {
        int signed_ = 0, differ = 0;
        int day = 0;
        calendar::read(d->start.c_str(), day);
        Rough w;
        w.begin(d, day, 11, strong, grows);
        for (int i = 0; i < 20; ++i) w.day();
        const States before = w.states;
        auto sign = [&](const std::vector<Effect>& l, int by, const std::string& what) {
            if (l.empty()) return;
            ++signed_;
            States a = before;
            a.player = by, a.suffer(l, by);
            for (int morning : {0, 1}) {
                if (morning) { View v = w.view; v.day += 1, a.morning(v); }
                const auto file = a.save();
                States b;
                if (b.load(file, d) && b.save() == file) continue;
                ++differ, printf("FAIL  %s: signed and saved, and it does not open as it was%s\n", what.c_str(), morning ? ", on the next morning" : "");
                return;
            }
        };
        for (auto& m : d->matters) { sign(m.comes, m.power, m.id); for (auto& a : m.answers) sign(a.effects, m.power, m.id + ": " + a.word); }
        for (auto& a : d->acts) sign(a.effects, a.power, a.id), sign(a.middle, a.power, a.id + ", the middle answer"), sign(a.refuse, a.power, a.id + ", refused");
        for (auto& s : d->steps) sign(s.takes, d->paths[size_t(s.path)].power, s.id + ", its price"), sign(s.gives, d->paths[size_t(s.path)].power, s.id);
        check(!differ, d->start + ": answers of letters, questions, acts and steps signed, saved and opened: " + std::to_string(signed_) + ", of which are another world then", differ);
    }
    printf(failures ? "%d failures\n" : "all right\n", failures);
    return failures != 0;
}
