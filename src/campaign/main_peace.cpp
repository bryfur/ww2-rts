// A start before the war on the real map, run without a window: what the files say that the program cannot use, how the army and the economy go on
// month by month, who goes to war, how long a day takes, and whether a saved peace goes on the same. Germany's staff decides; nobody plays.
//   peace [--start 1936-01-01] [--until 1936-07-01] [--seed S] [--notes N] [--events] [--units] [--papers] [--answer N] [--told] [--armies] [--why] [--country NAME] [--books] [--west DATE]
// --papers shows what the own government lays on the player's desk; --answer gives the same answer to all of it (1 the first), otherwise nobody
// answers; --told: he is told and not asked. --armies: every quarter who has how many
// divisions, and what he could have thirty days after an order;
// --west DATE: that morning Germany goes to war with Belgium, the Netherlands and Luxembourg; nobody else begins the campaign of 1940 here.
// --why: how much the own government wants what. --country: who plays; --books: what the economy made, month by month.
// --slow SECONDS: which day took longer than that, and where the time of the next one goes: addresses for addr2line -Cfe out/peace.
#include "campaign.hpp"
#include "chancellery.hpp"
#include "nation/compare.hpp"
#include "map/world.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <numeric>
#include <set>
#if __has_include(<execinfo.h>)
#include <csignal>
#include <execinfo.h>
#include <sys/time.h>
#include <unistd.h>
#endif
using namespace campaign;

namespace {
// A look at the stack a hundred times a second of computing. Only for whoever asks with --slow.
constexpr int kLooks = 6000, kDeep = 24;
void* stacks[kLooks][kDeep];
int deep[kLooks], looks = 0;
#if __has_include(<execinfo.h>)
void look(int) { if (looks < kLooks) deep[looks] = backtrace(stacks[looks], kDeep), ++looks; }
void watch(bool on) {
    void* warm[4];
    backtrace(warm, 4);                                         // loads what it needs before a signal does
    struct sigaction a = {};
    a.sa_handler = look, a.sa_flags = SA_RESTART;
    sigaction(SIGPROF, &a, nullptr);
    itimerval t = {};
    t.it_interval.tv_usec = t.it_value.tv_usec = on ? 10000 : 0;
    setitimer(ITIMER_PROF, &t, nullptr);
    if (on) { looks = 0; return; }
    for (int i = 0; i < looks; ++i) { printf("stack"); fflush(stdout); char** s = backtrace_symbols(stacks[i], deep[i]); for (int k = 2; s && k < deep[i]; ++k) if (const char* o = std::strchr(s[k], '+')) printf(" %.*s", int(std::strcspn(o, ")")), o); printf("\n"); free(s); }
}
#else
void watch(bool) {}
#endif
}  // namespace

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", start = "1936-01-01", country;
    int until = calendar::dayOf(1936, 7, 1), notes = 12, west = -1;
    double slow = 0;
    uint64_t seed = 1;
    bool events = false, list = false, papers = false, armies = false, why = false, books = false;
    int reply = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return std::string(i + 1 < argc ? argv[++i] : ""); };
        if (a == "--start") start = value();
        else if (a == "--until") { if (!calendar::read(value().c_str(), until)) return fprintf(stderr, "bad date\n"), 2; }
        else if (a == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10);
        else if (a == "--notes") notes = std::atoi(value().c_str());
        else if (a == "--events") events = true;
        else if (a == "--units") list = true;
        else if (a == "--papers") papers = true;
        else if (a == "--armies") armies = true;
        else if (a == "--why") why = true;
        else if (a == "--country") country = value();
        else if (a == "--books") books = true;
        else if (a == "--slow") slow = std::atof(value().c_str());
        else if (a == "--west") { if (!calendar::read(value().c_str(), west)) return fprintf(stderr, "bad date\n"), 2; }
        else if (a == "--answer") reply = std::atoi(value().c_str());
        else if (a == "--told") Campaign::playerDecides = false;
        else return fprintf(stderr, "peace [--start ID] [--until DATE] [--seed S] [--notes N] [--events] [--units] [--papers] [--answer N] [--told] [--armies] [--why] [--country NAME] [--books] [--west DATE]\n"), 2;
    }
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign c;
    c.seed = seed;
    std::vector<std::string> said;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, said, start, country)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    std::map<std::string, int> kinds;                           // by their first words
    for (auto& n : said) ++kinds[n.substr(0, n.find(' ', n.find(':') == std::string::npos ? 0 : n.find(':') + 2))];
    printf("%s: %zu divisions and brigades of %d countries, %zu headquarters, %zu air groups; economy %s, governments %s; %zu notes\n", dateOf(c.start / 24).c_str(), c.units.size(),
        int(std::count_if(c.nations.begin(), c.nations.end(), [&](auto& n) { return n.start > 0; })), c.hqs.size(), c.wings.size(), c.home ? "yes" : "NO", c.cabinets ? "yes" : "NO", said.size());
    for (int i = 0; i < notes && size_t(i) < said.size(); ++i) printf("  note: %s\n", said[size_t(i)].c_str());
    auto one = [&](const Campaign& x) {
        std::map<int, int> state;
        int64_t men = 0, full = 0;
        int linked = 0, all = 0;
        for (auto& u : x.units) if (u.nation == x.player) { ++state[int(u.state)]; if (!u.gone_()) ++all, men += u.men, full += u.start, linked += u.formation >= 0; }
        int wars = 0;
        for (auto& n : x.nations) wars += bool(n.foes);
        const Country& own = x.books(x.player) ? *x.books(x.player) : x.home;
        const auto& e = own.economy;
        printf("%-18s %d of the player's on the map (%d in his economy, which has %d), %lld of %lld men; states", dateOf(x.hour / 24).c_str(), all, linked, x.home ? e.now().divisions : 0, static_cast<long long>(men), static_cast<long long>(full));
        static const char* const name[] = {"mobilising", "ready", "withdrawing", "routed", "away", "on a train", "on a ship", "destroyed", "captured", "interned", "disbanded"};
        for (auto& [s, n] : state) printf(" %s %d", name[s], n);
        printf("; at war %d countries; %s\n", wars, x.home ? e.peace() ? "peace" : "MOBILISED" : "");
        if (books) for (auto& n : x.nations) if (n.foes || x.books(uint8_t(&n - x.nations.data()))) {      // the armies in the field, and what they shoot with
            int64_t men = 0, full = 0, guns = 0, tanks = 0, fed = 0;
            int div = 0;
            for (auto& u : x.units) if (u.nation == &n - x.nations.data() && !u.gone_()) ++div, men += u.men, full += u.start, guns += u.guns, tanks += u.tanks, fed += u.ammo;
            if (div) printf("army %s %s: %d, men %lld of %lld, guns %lld, tanks %lld, shells %lld, dead %d\n", n.name.c_str(), dateOf(x.hour / 24).c_str(), div, static_cast<long long>(men), static_cast<long long>(full), static_cast<long long>(guns), static_cast<long long>(tanks), static_cast<long long>(fed / div), n.dead);
        }
        if (!armies || calendar::dateOf(x.hour / 24).month % 3 != 1) return;
        std::map<int, std::pair<int, int>> most;                // on the map now, and thirty days after an order as the governments reckon it
        for (auto& u : x.units) if (!u.gone_()) ++most[u.nation].first;
        const auto v = x.view();
        for (size_t p = 0; p < x.cabinets.nation.size(); ++p) if (x.cabinets.nation[p]) most[x.cabinets.nation[p]].second = v.side[p].day30;
        printf("   ");
        for (auto& [n, k] : most) if (k.second >= 50) printf(" %s %d/%d", x.nations[size_t(n)].name.c_str(), k.first, k.second / 10);
        printf("\n");
        if (why) {
            const auto& m = e.months().empty() ? e.now() : e.months().back();
            printf("    exchange %lld, free wanted %lld spent %lld, purse %d\n", static_cast<long long>(m.exchange), static_cast<long long>(std::accumulate(m.freeWanted, m.freeWanted + nation::kAbroad, int64_t(0))), static_cast<long long>(std::accumulate(m.freeSpent, m.freeSpent + nation::kAbroad, int64_t(0))), v.side[x.cabinets.power[x.player]].purse);
            const auto& d = *x.cabinets.data;
            for (size_t r = 0; r < d.acts.size(); ++r) if (d.acts[r].power == x.cabinets.power[x.player] && d.acts[r].what == states::Row::Claim && x.cabinets.states.holds(d.acts[r].needs)) printf("    %s\n", x.cabinets.states.whyRow(int(r)).c_str());
        }
    };
    one(c);
    auto roll = [&] { for (auto& u : c.units) if (u.nation == c.player) printf("  %-10s %-45s %6d/%d men %3d tanks, formation %d, %s\n", u.id.c_str(), u.name.c_str(), u.men, u.start, u.tanks, u.formation, c.types[size_t(u.type)].id.c_str()); };
    if (list) roll();
    std::set<std::string> seen;
    double longest = 0;
    auto march = [&](Campaign& x) {
        if (x.hour != west * 24) return;
        auto id = [&](const char* name) { for (size_t i = 0; i < x.nations.size(); ++i) if (x.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
        for (const char* n : {"Belgium", "Netherlands", "Luxembourg"}) x.declare(id("Germany"), id(n));
    };
    auto desk = [&](Campaign& x, bool aloud) {
        if (x.hour % 24 != 7 || (!papers && !reply)) return;
        const auto t = std::chrono::steady_clock::now();
        const auto lie = memos(x);
        longest = std::max(longest, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
        for (auto& m : lie) {
            if (aloud && papers && seen.insert(m.id).second) {
                printf("  ---- %s, until %s: %s\n", m.id.c_str(), dateOf(m.due / 24).c_str(), m.title.c_str());
                std::string text = "\n" + m.text;
                for (size_t k = 0; (k = text.find('\n', k)) != std::string::npos; k += 8) text.replace(k, 1, "\n       ");
                printf("%s\n", text.c_str() + 1);
                for (size_t k = 0; k < m.answers.size(); ++k) printf("       %c %s: %s\n", int(k) == m.standing ? '*' : ' ', m.answers[k].word.c_str(), m.answers[k].price.c_str());
            }
            if (reply && !m.answers.empty()) sign(x, m.id, std::min(reply, int(m.answers.size())) - 1);
        }
    };
    size_t told = 0;
    Campaign half;
    const int mid = (c.start / 24 + until) / 2;
    auto begun = std::chrono::steady_clock::now();
    int days = 0;
    while (c.hour < until * 24) {
        const clock_t before = clock();                             // of computing: others may be busy on this machine
        static double today = 0;
        static bool watched = false;
        march(c), c.step(), desk(c, true);
        if (slow > 0 && (today += double(clock() - before) / CLOCKS_PER_SEC, c.hour % 24 == 0)) {
            if (watched) return watch(false), 0;
            if (today > slow) printf("the day before %s took %.1f s\n", dateOf(c.hour / 24).c_str(), today), fflush(stdout), watched = true, watch(true);
            today = 0;
        }
        if (c.hour == mid * 24) { if (!half.ground) half = c; }
        for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; events || e.weight >= 3 || e.what == Event::War) printf("  %s %02d:00  %s: %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, c.nations[e.nation].name.c_str(), e.text.c_str());
        if (c.hour % 24 == 0) if (++days; calendar::dateOf(c.hour / 24).day == 1) one(c);
    }
    if (list) roll();
    auto ledger = [&](const Country& k) {
        for (auto& m : k.economy.months()) {
            printf("books %s %s", c.nations[k.nation].name.c_str(), nation::monthName(m.month).c_str());
            for (const char* w : {"steel", "ammo", "tanks", "aircraft", "kind.submarine", "stock.petrol", "service.army", "divisions"}) { double v = 0; nation::value(k.economy, m, w, v); printf("  %s %.1f", w, v); }
            printf("\n");
        }
    };
    if (books) { ledger(c.home); for (auto& k : c.lands) ledger(k); }
    const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - begun).count();
    printf("%d days in %.1f s: %.0f ms a day\n", days, took, took * 1000 / std::max(1, days));
    if (papers) printf("%zu papers; the longest took %.1f ms to write\n", seen.size(), longest);
    // The same from the middle on, out of a file.
    Campaign again = half;
    const bool read = again.load(half.save());
    while (read && again.hour < until * 24) march(again), again.step(), desk(again, false);
    const bool same = read && again.hash() == c.hash();
    printf("%s\n", same ? "ok    saved in the middle it goes on the same" : read ? "FAIL  saved in the middle it goes another way" : "FAIL  a saved peace is not read");
    return !same;
}
