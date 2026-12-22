// Governments without a map, on rough armies (rough.hpp): what they do, how often, and why.
//   states                               one world told as a diary: --seed S, --until 1941-12-31, --all (every protest and call-up too)
//   states --runs 400                    how often each thing happens and when, beside history (docs/prewar.md, sections 5.6 and 8); --threads T
//   states --why 1938-09-24              every sum of every open question on that day, and the urge of every act that is possible
//   states --road NAME                   a scripted player instead of the Chancellery: history, refuse, munich, strike38, noprague. With --runs too
//   states --leaning 0                   without the leaning towards history's months
//   states --start 1939-09-01            the other start
//   states --shake 8                      every aim moved by up to so many points, anew for each world: how much hangs on the fitting
//   states --even 20                      no fitting: every claim of the Chancellery has this same aim
#include "rough.hpp"
#include <array>
#include <atomic>
#include <cstdio>
#include <map>
#include <thread>
using namespace states;

namespace {
struct Marks { std::map<std::string, int> day; int first = -1; std::string foe; std::array<int, 24> lead{}; std::array<int, 24> purse{}, army{}; bool beaten = false; int end = 0; };

// ---- The scripted roads ---------------------------------------------------------------------------------------------------
struct Road {
    std::string name;
    // What the player answers when the Chancellery asks, and what he does by himself.
    void move(Rough& w, const std::vector<Act>& acts) const {
        if (name.empty() || name == "history") return;
        States& s = w.states;
        const Data& d = *w.data;
        for (auto& a : acts) if (a.what == What::Ask) {
            const std::string& id = d.acts[size_t(a.row)].id;
            const bool early = id == "rhineland" || id == "austria" || id == "legion" || (id == "sudetenland" && name != "refuse");
            if (name == "refuse" || (name == "munich" && !early) || (name == "noprague" && id == "prague")) s.answer(a.row, Reply::No);
        }
        const int q = d.question("sudetenland");
        if (name == "strike38" && s.crisis(q).stage >= States::Talks && s.crisis(q).stage <= States::Agreed && w.view.day >= calendar::dayOf(1938, 5, 1) && (s.crisis(q).stage > States::Talks || s.crisis(q).due - w.view.day <= 40)) s.force(q);
        if (name == "munich" && w.view.day == calendar::dayOf(1941, 5, 15)) s.claim(d.question("danzig"));      // and then it is ready, as it thinks
    }
};

Marks run(std::shared_ptr<const Data> d, int from, int until, uint64_t seed, const Road& road, int leaning, const int64_t (&s)[kPowers], const int64_t (&g)[kPowers], Rough* keep = nullptr) {
    Rough w;
    w.states.player = road.name.empty() ? -1 : d->power("DE"), w.states.leaning = leaning;
    w.begin(d, from, seed, s, g);
    Marks m;
    const int de = d->power("DE"), fr = d->power("FR"), gb = d->power("GB"), pl = d->power("PL"), cz = d->power("CZ");
    auto mark = [&](const std::string& id) { m.day.try_emplace(id, w.view.day); };
    while (w.view.day < until) {
        const int today = w.view.day;
        const auto acts = w.day();
        --w.view.day;                                           // marks bear the date of the morning
        for (auto& a : acts) {
            if (a.what == What::Told || a.what == What::Vouch) if (a.row >= 0) mark(d->acts[size_t(a.row)].id);
            if (a.what == What::March || a.what == What::Demand) mark("open:" + d->questions[size_t(a.question)].id);
            if (a.what == What::Settle) mark((w.states.crisis(a.question).fought ? "war:" : w.states.crisis(a.question).stage == States::Settled ? "settled:" : "taken:") + d->questions[size_t(a.question)].id), mark("held:" + d->questions[size_t(a.question)].id);
            if (a.what == What::General && a.question >= 0 && a.by != de) mark(d->powers[size_t(a.by)].id + " mobilises:" + d->questions[size_t(a.question)].id);
            if (a.what == What::Confer) mark("conference:" + d->questions[size_t(a.question)].id);
            if (a.what == What::CallOff) mark("called off:" + d->questions[size_t(a.question)].id);
            if (a.what == What::War) {
                mark("war:" + d->powers[size_t(a.by)].id + "-" + d->powers[size_t(a.about)].id);
                if (a.by == de || a.about == de) {
                    mark("war of Germany");
                    if ((a.by == fr || a.by == gb || a.about == fr || a.about == gb) && m.first < 0) m.first = today, m.foe = a.question >= 0 ? d->questions[size_t(a.question)].id : "?";
                }
            }
        }
        for (size_t o = 0; o < d->offers.size(); ++o) if (w.states.since(d->offers[o].id) == today) mark(d->offers[o].id);
        road.move(w, acts);
        if (const auto c = calendar::dateOf(today); c.day == 1 && c.month % 3 == 1) if (const int k = (c.year - 1936) * 4 + c.month / 3; k < 24) {
            // Its army against those who would most likely stand against it: France, Britain with its fleet, and whoever still stands of Poland and Czechoslovakia.
            const auto& v = w.view.side;
            const int64_t they = v[fr].day30 + v[gb].day30 + (v[pl].beaten ? 0 : v[pl].day30) + (v[cz].beaten ? 0 : v[cz].day30);
            m.lead[size_t(k)] = int(int64_t(v[de].day30) * 1000 / std::max<int64_t>(1, they)), m.purse[size_t(k)] = v[de].purse, m.army[size_t(k)] = v[de].day30 / 10;
        }
        ++w.view.day;
        m.beaten |= w.view.side[de].beaten;
    }
    m.end = w.view.side[de].day30;
    if (keep) *keep = w;
    return m;
}
std::string when(int day) { const auto d = calendar::dateOf(day); return std::string(calendar::monthName(d.month)).substr(0, 3) + " " + std::to_string(d.year % 100); }
std::string date(int day) { const auto d = calendar::dateOf(day); return std::to_string(d.day) + " " + when(day); }
}  // namespace

int main(int argc, char** argv) {
    std::string folder = "data/states", start = "1936-01-01", why;
    int shake = 0, even = -1, runs = 0, threads = 4, until = calendar::dayOf(1942, 1, 1), leaning = 100;
    uint64_t seed = 1;
    bool all = false, series = false;
    Road road;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "--runs") runs = std::atoi(value().c_str());
        else if (a == "--threads") threads = std::max(1, std::atoi(value().c_str()));
        else if (a == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10);
        else if (a == "--until") { if (!calendar::read(value().c_str(), until)) return fprintf(stderr, "bad date\n"), 2; }
        else if (a == "--why") why = value();
        else if (a == "--road") road.name = value();
        else if (a == "--leaning") leaning = std::atoi(value().c_str());
        else if (a == "--start") start = value();
        else if (a == "--data") folder = value();
        else if (a == "--even") even = std::atoi(value().c_str());
        else if (a == "--shake") shake = std::atoi(value().c_str());
        else if (a == "--all") all = true;
        else if (a == "--series") series = true;
        else return fprintf(stderr, "states [--runs N [--threads T] [--series]] [--seed S] [--until DATE] [--why DATE] [--road history|refuse|munich|strike38|noprague] [--leaning P] [--shake N] [--even N] [--start ID] [--all] [--data DIR]\n"), 2;
    }
    auto data = std::make_shared<Data>();
    std::string error;
    int from = 0;
    int64_t strong[kPowers] = {}, grows[kPowers] = {};
    if (!calendar::read(start.c_str(), from) || !read(folder, start, *data, error) || !Rough::numbers(folder, *data, strong, grows, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (even >= 0) for (auto& a : data->acts) if (a.what == Row::Claim && a.power == data->power("DE")) a.aim = even;
    std::shared_ptr<const Data> d = data;

    if (!why.empty()) {
        int day = 0;
        if (!calendar::read(why.c_str(), day)) return fprintf(stderr, "bad date\n"), 2;
        Rough w;
        run(d, from, day + 1, seed, road, leaning, strong, grows, &w);
        printf("%s, seed %llu\n", calendar::words(day).c_str(), static_cast<unsigned long long>(seed));
        for (size_t q = 0; q < d->questions.size(); ++q) if (const auto& c = w.states.crisis(int(q)); c.stage >= States::Talks && c.stage < States::Settled) {
            printf("%s, day set %s, deed %d%s\n", d->questions[q].title.c_str(), date(c.due).c_str(), c.deed, c.pressed ? ", the target is pressed" : "");
            for (size_t p = 0; p < d->powers.size(); ++p) if (d->questions[q].stake[p] && int(p) != c.claimant) printf("  %s\n    %s\n", w.states.says(int(p), int(q)).c_str(), w.states.why(int(p), int(q)).c_str());
        }
        for (size_t p = 0; p < d->powers.size(); ++p) if (const Side& x = w.view.side[p]; x.foes || x.beaten) {
            printf("%s: %.1f divisions, lost %.1f %%%s%s, at war with", d->powers[p].name.c_str(), x.day30 / 10.0, x.lost / 10.0, x.capital ? "" : ", its capital too", x.beaten ? ", beaten" : "");
            for (size_t o = 0; o < d->powers.size(); ++o) if (x.foes >> o & 1) printf(" %s", d->powers[o].id.c_str());
            puts("");
        }
        puts("Acts that are possible:");
        for (size_t r = 0; r < d->acts.size(); ++r) if (const auto& a = d->acts[r]; w.states.holds(a.needs) && (a.what == Row::Claim ? w.states.crisis(a.about[0]).stage == States::Quiet || w.states.crisis(a.about[0]).stage == States::Dropped : w.states.since(a.id) < 0)) printf("  %s %s\n", d->powers[size_t(d->acts[r].power)].id.c_str(), w.states.whyRow(int(r)).c_str());
        return 0;
    }
    if (!runs) {
        Rough w;
        run(d, from, until, seed, road, leaning, strong, grows, &w);
        for (auto& a : w.diary) if (all || (a.what != What::Protest && a.what != What::Cover && a.what != What::Partial && a.what != What::StandDown)) printf("%-18s %s\n", calendar::words(a.day).c_str(), a.text.c_str());
        printf("state %016llx\n", static_cast<unsigned long long>(w.states.hash()));
        return 0;
    }
    std::vector<Marks> m(static_cast<size_t>(runs));
    std::atomic<int> next{0};
    std::vector<std::thread> crew;
    for (int t = 0; t < threads; ++t) crew.emplace_back([&] { for (int i; (i = next++) < runs;) {
        auto mine = d;
        if (shake) {
            auto x = std::make_shared<Data>(*d);
            uint64_t h = (seed + uint64_t(i)) * 0x9e3779b97f4a7c15ull;
            for (auto& a : x->acts) h ^= h >> 31, h *= 0xbf58476d1ce4e5b9ull, a.aim += int((h >> 33) % uint64_t(2 * shake + 1)) - shake;
            mine = x;
        }
        m[size_t(i)] = run(mine, from, until, seed + uint64_t(i), road, leaning, strong, grows);
    } });
    for (auto& t : crew) t.join();
    auto share = [&](auto f) { int n = 0; for (auto& x : m) n += f(x); return 100.0 * n / runs; };
    printf("%d worlds from %s, road: %s, leaning %d %%\n%-46s %6s  %-7s %-7s %-7s %s\n", runs, start.c_str(), road.name.empty() ? "the Chancellery's own" : road.name.c_str(), leaning, "", "in %", "10 %", "middle", "90 %", "history");
    static const std::pair<const char*, const char*> lines[] = {{"chamber", "27 Feb 36"}, {"open:rhineland", "7 Mar 36"}, {"held:rhineland", "Mar 36"}, {"FR mobilises:rhineland", "no"}, {"rising", "17 Jul 36"}, {"axis", "Oct 36"}, {"open:austria", "12 Mar 38"}, {"held:austria", "Mar 38"}, {"war:DE-AT", "no"}, {"open:sudetenland", "summer 38"},
        {"conference:sudetenland", "Sep 38"}, {"settled:sudetenland", "30 Sep 38"}, {"war:DE-CZ", "no"}, {"called off:sudetenland", "no"}, {"held:teschen", "2 Oct 38"}, {"held:southslovakia", "2 Nov 38"}, {"held:prague", "15 Mar 39"}, {"held:memel", "23 Mar 39"}, {"guarantee", "31 Mar 39"}, {"held:albania", "7 Apr 39"},
        {"open:danzig", "21 Mar 39"}, {"settled:danzig", "no"}, {"called off:danzig", "no"}, {"war:DE-PL", "1 Sep 39"}, {"moscow", "Aug 39"}, {"pactberlin", "23 Aug 39"}, {"alliance", "no"}, {"alone", "no"}, {"war:FR-DE", "3 Sep 39"}, {"war:GB-DE", "3 Sep 39"}, {"open:polandeast", "17 Sep 39"}, {"open:estonia", "24 Sep 39"}, {"open:karelia", "12 Oct 39"},
        {"war:SU-FI", "30 Nov 39"}, {"open:on:NO", "9 Apr 40"}, {"open:on:BE", "10 May 40"}, {"war:IT-FR", "10 Jun 40"}, {"open:baltics", "15 Jun 40"}, {"open:bessarabia", "26 Jun 40"}, {"open:transylvania", "Aug 40"}, {"open:on:GR", "28 Oct 40"}, {"open:on:YU", "6 Apr 41"}, {"war:SU-DE", "no"}, {"open:on:SU", "22 Jun 41"}};
    for (auto& [id, was] : lines) {
        std::vector<int> v;
        for (auto& x : m) if (auto i = x.day.find(id); i != x.day.end()) v.push_back(i->second);
        if (v.empty()) { printf("%-46s %6s  %-7s %-7s %-7s %s\n", id, "0", "", "", "", was); continue; }
        std::sort(v.begin(), v.end());
        auto at = [&](int k) { return when(v[std::min(v.size() - 1, v.size() * size_t(k) / 100)]); };
        printf("%-46s %6.1f  %-7s %-7s %-7s %s\n", id, 100.0 * double(v.size()) / runs, at(10).c_str(), at(50).c_str(), at(90).c_str(), was);
    }
    std::map<std::string, int> over;
    std::vector<int> first;
    for (auto& x : m) if (x.first >= 0) ++over[x.foe], first.push_back(x.first);
    std::sort(first.begin(), first.end());
    puts("\nThe first war of Germany with a Western power");
    for (auto& [k, n] : over) printf("  over %-41s %6.1f\n", k.c_str(), 100.0 * n / runs);
    auto between = [&](int a, int b) { return share([&](const Marks& x) { return x.first >= a && x.first < b; }); };
    const int y39 = calendar::dayOf(1939, 1, 1);
    printf("  before 1939                                   %6.1f   (6 to 15)\n", between(0, y39));
    printf("  April 1939 to May 1940                        %6.1f   (50 to 70)\n", between(calendar::dayOf(1939, 4, 1), calendar::dayOf(1940, 6, 1)));
    printf("  August to October 1939                        %6.1f   (25 or more)\n", between(calendar::dayOf(1939, 8, 1), calendar::dayOf(1939, 11, 1)));
    printf("  none by the end of 1941                       %6.1f   (4 to 12)\n", share([](const Marks& x) { return x.first < 0; }));
    if (!first.empty()) printf("  10 %%, middle, 90 %%: %s, %s, %s\n", when(first[first.size() / 10]).c_str(), when(first[first.size() / 2]).c_str(), when(first[first.size() * 9 / 10]).c_str());
    if (series) {
        puts("\nBy the quarter: Germany's army in thousandths of France, Britain, Poland and Czechoslovakia together (middle of the runs), months of currency left, divisions");
        for (int k = 0; k < 24; ++k) {
            std::vector<int> a, b, c;
            for (auto& x : m) if (x.lead[size_t(k)]) a.push_back(x.lead[size_t(k)]), b.push_back(x.purse[size_t(k)]), c.push_back(x.army[size_t(k)]);
            if (a.empty()) continue;
            std::sort(a.begin(), a.end()), std::sort(b.begin(), b.end()), std::sort(c.begin(), c.end());
            printf("  %d, %d. quarter %5d %5d %5d\n", 1936 + k / 4, k % 4 + 1, a[a.size() / 2], b[b.size() / 2], c[c.size() / 2]);
        }
    }
    return 0;
}
