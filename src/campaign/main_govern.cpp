// Governments in the real war: when they went to war, asked for land or gave way, over many wars, beside history. Theatre's rules, no window.
//   govern [--runs N] [--seed S] [--days D] [--threads T] [--start ID] [--old] [--leaning P] [--log] [--why DAY] [--west DAY] [--country NAME] [--papers] [--mute]
// --mute: no government proposes anything to another. --old: without governments, by the dates of timeline.tsv and answers.tsv. --log: one war told. --why DAY: every sum on that day of it.
// --west DAY: the player attacks in the west so many days after the start (without it Germany only does what it began with).
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <set>
using namespace campaign;

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", start, country;
    int runs = 1, days = 100, threads = 5, leaning = 100, why = -1, west = -1;
    uint64_t seed = 1;
    bool log = false, old = false, papers = false, mute = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return std::string(i + 1 < argc ? argv[++i] : "0"); };
        if (a == "--runs") runs = std::atoi(value().c_str()); else if (a == "--days") days = std::atoi(value().c_str()); else if (a == "--threads") threads = std::max(1, std::atoi(value().c_str()));
        else if (a == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10); else if (a == "--start") start = value(); else if (a == "--country") country = value(); else if (a == "--papers") papers = true; else if (a == "--mute") mute = true; else if (a == "--old") old = true;
        else if (a == "--leaning") leaning = std::atoi(value().c_str()); else if (a == "--log") log = true; else if (a == "--why") why = std::atoi(value().c_str()), log = true; else if (a == "--west") west = std::atoi(value().c_str());
        else return fprintf(stderr, "govern [--runs N] [--seed S] [--days D] [--threads T] [--start ID] [--old] [--leaning P] [--log] [--why DAY] [--west DAY] [--country NAME] [--papers]\n"), 2;
    }
    if (old) setenv("WW2_NO_STATES", "1", 1);
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign first;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, first, error, notes, start, country)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    for (auto& n : notes) if (n.find("overnment") != std::string::npos || n.find("questions.tsv") != std::string::npos) printf("note: %s\n", n.c_str());
    if (!old && !first.cabinets) return fprintf(stderr, "no governments\n"), 1;
    auto id = [&](uint8_t n) { return first.cabinets && first.cabinets.power[n] >= 0 ? first.cabinets.data->powers[size_t(first.cabinets.power[n])].id : first.nations[n].name; };
    auto find = [&](const char* name) { for (size_t i = 0; i < first.nations.size(); ++i) if (first.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    std::map<std::string, std::vector<int>> when;
    std::mutex mutex;
    std::atomic<int> next{0};
    std::vector<std::thread> crew;
    double toll[4] = {};
    for (int t = 0; t < threads; ++t) crew.emplace_back([&] {
        for (int r; (r = next++) < runs;) {
            Campaign c = first;
            c.seed = seed + uint64_t(r);
            c.cabinets.states.leaning = leaning;
            if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed), c.cabinets.states.mute = mute;
            std::map<std::string, int> mine;
            uint64_t foes[kNations] = {};
            size_t told = 0;
            std::vector<uint8_t> stage(c.cabinets ? c.cabinets.data->questions.size() : 0);
            for (size_t q = 0; q < stage.size(); ++q) stage[q] = c.cabinets.states.crisis(int(q)).stage;       // what was so on the first day
            const uint8_t poland = find("Poland");
            std::set<std::string> seen;
            int lastPaper = 0, gap = 0, count = 0;
            while (c.since() < days * 24) {
                // --papers: what lies on the desk of whoever leads this country; nobody answers. And how long he has nothing to sign.
                if (papers && c.hour % 24 == 7) for (auto& m : memos(c)) if (seen.insert(m.id).second) {
                    ++count, gap = std::max(gap, c.since() / 24 - lastPaper), lastPaper = c.since() / 24;
                    printf("%s  %s\n", dateOf(c.hour / 24).c_str(), m.title.c_str());
                    if (log) { printf("      %s\n", m.text.c_str()); for (auto& x : m.answers) printf("        - %s: %s\n", x.word.c_str(), x.price.c_str()); }
                }
                if (west >= 0 && c.since() == west * 24) for (const char* n : {"Belgium", "Netherlands", "Luxembourg"}) c.declare(c.player, find(n));
                c.step();
                for (int a = 1; a < kNations; ++a) if (const uint64_t fresh = c.nations[size_t(a)].foes & ~foes[a]) {
                    for (int b = a + 1; b < kNations; ++b) if (fresh >> b & 1) mine.try_emplace("war " + id(uint8_t(a)) + "-" + id(uint8_t(b)), c.since());
                    foes[a] |= fresh;
                }
                for (size_t q = 0; q < stage.size(); ++q) {
                    const auto& k = c.cabinets.states.crisis(int(q));
                    const uint8_t now = k.stage;
                    if (now == stage[q]) continue;
                    const std::string& what = c.cabinets.data->questions[q].id;
                    if (stage[q] < states::States::Talks && now >= states::States::Talks) mine.try_emplace("asks " + what, c.since());
                    if (now == states::States::Settled || now == states::States::Taken) mine.try_emplace((now == states::States::Settled ? "given " : "taken ") + what, c.since());
                    stage[q] = now;
                }
                for (auto& x : c.acts) if (x.by >= 0) {
                    const std::string& who = c.cabinets.data->powers[size_t(x.by)].id;
                    if (x.what == states::What::Side) mine.try_emplace("allies " + who + "-" + (x.about >= 0 ? c.cabinets.data->powers[size_t(x.about)].id : ""), c.since());
                    if (x.what == states::What::Peace) mine.try_emplace("peace alone " + who + "-" + (x.about >= 0 ? c.cabinets.data->powers[size_t(x.about)].id : ""), c.since());
                    if (x.what == states::What::Truce) mine.try_emplace("armistice " + who, c.since());
                    if (x.what == states::What::LayDown) mine.try_emplace("lays down arms " + who, c.since());
                    if (x.what == states::What::Plea) mine.try_emplace("asks for terms " + who, c.since());
                }
                for (auto& x : c.acts) if (x.what == states::What::Ask && x.row >= 0) mine.try_emplace("paper " + c.cabinets.data->acts[size_t(x.row)].id, c.since());      // on the player's desk
                if (c.nations[poland].fallen) mine.try_emplace("Poland falls", c.since());
                if (log) for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; e.what == Event::War || e.what == Event::Note || e.what == Event::Fallen || e.what == Event::Demand) printf("%-18s %02d:00 %d %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.weight, e.text.c_str());
                if (why >= 0 && c.since() == why * 24 + 7) {
                    const auto& s = c.cabinets.states;
                    const auto v = c.view();
                    for (size_t p = 0; p < c.cabinets.nation.size(); ++p) if (c.cabinets.nation[p]) printf("  %s %5.1f divisions in thirty days, called up %d, lost %d%s%s\n", s.data->powers[p].id.c_str(), v.side[p].day30 / 10.0, int(v.side[p].level), v.side[p].lost, v.side[p].capital ? "" : ", capital gone", v.side[p].beaten ? ", beaten" : "");
                    for (size_t q = 0; q < s.data->questions.size(); ++q) if (s.crisis(int(q)).stage >= states::States::Talks && s.crisis(int(q)).stage < states::States::Settled) for (size_t p = 0; p < s.data->powers.size(); ++p) if (s.data->questions[q].stake[p] && int(p) != s.crisis(int(q)).claimant) printf("  %s\n    %s\n", s.says(int(p), int(q)).c_str(), s.why(int(p), int(q)).c_str());
                    for (size_t a = 0; a < s.data->acts.size(); ++a) if (s.holds(s.data->acts[a].needs)) printf("  %s\n", s.whyRow(int(a)).c_str());
                }
            }
            if (papers) printf("%d papers in %d days, the longest time without one %d days; %zu things he could do on the last day\n", count, days, std::max(gap, days - lastPaper), could(c).size());
            if (papers) for (auto& x : could(c)) { printf("could do: %s, %d days\n", x.title.c_str(), x.days); if (log) printf("      %s\n      -> %s\n", x.text.c_str(), x.price.c_str()); }
            std::lock_guard l(mutex);
            for (auto& [k, h] : mine) when[k].push_back(h);
            toll[0] += c.nations[c.player].dead, toll[1] += c.nations[poland].dead, toll[2] += c.nations[poland].prisoners;
        }
    });
    for (auto& t : crew) t.join();
    if (log) return 0;
    static const std::map<std::string, const char*> history = {{"war FR-DE", "3 Sep 39, 17:00"}, {"war GB-DE", "3 Sep 39, 11:00"}, {"war SU-PL", "17 Sep 39"}, {"war PL-SU", "17 Sep 39"}, {"Poland falls", "6 Oct 39"}, {"asks estonia", "24 Sep 39"}, {"asks karelia", "12 Oct 39"}, {"war SU-FI", "30 Nov 39"}, {"war FI-SU", "30 Nov 39"},
        {"war IT-FR", "10 Jun 40"}, {"war FR-IT", "10 Jun 40"}, {"asks baltics", "15 Jun 40"}, {"asks bessarabia", "26 Jun 40"}, {"asks transylvania", "Aug 40"}, {"asks on:GR", "28 Oct 40"}};
    printf("%d wars from %s, %d days, %s, seeds from %llu; Germany %.0f dead and wounded, Poland %.0f and %.0f prisoners\n%-28s %5s  %-22s %-22s %-22s history\n", runs, dateOf(first.start / 24).c_str(), days, old ? "by the timeline" : ("governments, leaning " + std::to_string(leaning) + " %").c_str(), static_cast<unsigned long long>(seed), toll[0] / runs, toll[1] / runs, toll[2] / runs, "", "in %", "10 %", "middle", "90 %");
    std::vector<std::pair<int, std::string>> order;
    for (auto& [k, v] : when) std::sort(v.begin(), v.end()), order.push_back({v[v.size() / 2], k});
    std::sort(order.begin(), order.end());
    for (auto& [mid, k] : order) {
        auto& v = when[k];
        auto at = [&](int pc) { const int h = v[std::min(v.size() - 1, v.size() * size_t(pc) / 100)]; char s[40]; snprintf(s, sizeof s, "%s, %02d:00", dateOf((first.midnight() + h) / 24).c_str(), h % 24); return std::string(s); };
        auto was = history.find(k);
        printf("%-28s %5.0f  %-22s %-22s %-22s %s\n", k.c_str(), 100.0 * double(v.size()) / runs, at(10).c_str(), at(50).c_str(), at(90).c_str(), was == history.end() ? "" : was->second);
    }
    return 0;
}
