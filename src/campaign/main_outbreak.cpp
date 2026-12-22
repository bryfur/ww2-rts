// Wars that grow out of 1936, by themselves: one country attacks another on a certain day, the governments do what they do, and what has come of it is
// written down. For the numbers of the rule in assemble.cpp: the same seeds with other numbers.
//   outbreak [--seeds N] [--first S] [--days N] [--when 1938-09-01] [--enough 2.5] [--guard 0.33] [--threads N] [--wars 0-4]
#include "campaign.hpp"
#include "map/world.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
using namespace campaign;

int main(int argc, char** argv) {
    int seeds = 8, first = 1, days = 60, crew = 6, from = 0, last = -1, when = calendar::dayOf(1938, 9, 1);
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string a = argv[i], v = argv[i + 1];
        if (a == "--seeds") seeds = std::atoi(v.c_str()); else if (a == "--first") first = std::atoi(v.c_str()); else if (a == "--days") days = std::atoi(v.c_str()); else if (a == "--threads") crew = std::atoi(v.c_str());
        else if (a == "--wars") std::sscanf(v.c_str(), "%d-%d", &from, &last);
        else if (a == "--when") { if (!calendar::read(v.c_str(), when)) return fprintf(stderr, "bad date\n"), 2; }
        else if (a == "--enough") Campaign::enough = float(std::atof(v.c_str())); else if (a == "--guard") Campaign::guard = float(std::atof(v.c_str()));
        else return fprintf(stderr, "outbreak [--seeds N] [--first S] [--days N] [--when DATE] [--enough X] [--guard X] [--threads N]\n"), 2;
    }
    map::World world;
    std::string error, data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, start, error, notes, "1936-01-01")) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto id = [&](const std::string& name) { for (size_t i = 0; i < start.nations.size(); ++i) if (start.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    struct War { const char *by, *him, *third; };                // third: at war with the attacker three days before, for the other's sake
    std::vector<War> wars{{"Germany", "Poland", ""}, {"Germany", "Poland", "France"}, {"Germany", "Czechoslovakia", ""}, {"Germany", "Czechoslovakia", "France"}, {"Italy", "Yugoslavia", ""},
                          {"Soviet Union", "Finland", ""}, {"Soviet Union", "Poland", ""}, {"Soviet Union", "Romania", "Poland"}};
    if (last >= 0) wars.erase(wars.begin() + std::min<long>(last + 1, long(wars.size())), wars.end()), wars.erase(wars.begin(), wars.begin() + std::min<long>(from, long(wars.size())));
    std::vector<std::string> said(wars.size() * size_t(seeds));
    std::atomic<size_t> next{0};
    auto work = [&] { for (size_t k; (k = next++) < said.size();) {
        Campaign c = start;
        c.seed = uint64_t(first) + k % size_t(seeds);
        c.hour = when * 24;                                      // the armies of the start on a later day: what they raise until then is not in it
        const uint8_t by = id(wars[k / size_t(seeds)].by), him = id(wars[k / size_t(seeds)].him), third = id(wars[k / size_t(seeds)].third);
        c.callUp(by, 9), c.callUp(him, 9);
        Turn t;
        t.hour = (when + 20) * 24, t.nation = by, t.against = him, t.what = Turn::Enter, t.text = "Attacks", t.choice = 1;
        c.timeline.push_back(t);
        if (third) {
            c.callUp(third, 9);
            t.hour -= 72, t.nation = third, t.against = by, t.what = Turn::War, t.text = "Declares war";
            c.timeline.push_back(t), t.hour += 72;
        }
        while (c.hour < t.hour + 5) c.step();
        int over = -1, ten = 0, foreign = 0, in = 0, mine = 0;
        auto count = [&](uint8_t who, uint8_t of) { int n = 0; for (int q : c.ground->landCells) n += c.law[size_t(q)] == of && (who ? c.owner[size_t(q)] == who : c.enemies(c.owner[size_t(q)], of)); return n; };
        for (int h = 1; h <= days * 24; ++h) {
            c.step();
            if (over < 0 && c.nations[him].fallen) over = h / 24;
            if (h == 240) ten = count(by, him);
            if (h % 24 == 0) foreign = std::max(foreign, count(0, by));
        }
        for (int o = 1; o < kNations; ++o) in += o != him && c.enemies(by, uint8_t(o));
        for (auto& q : c.hqs) mine += q.nation == by && q.level == 2 && q.stance == Stance::Attack;
        char line[240];
        std::snprintf(line, sizeof line, "war\t%s-%s%s%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", wars[k / size_t(seeds)].by, wars[k / size_t(seeds)].him, third ? " and " : "", wars[k / size_t(seeds)].third, int(c.seed), ten, count(by, him), over, c.nations[by].dead, c.nations[him].dead, foreign, in);
        said[k] = line;
    } };
    std::vector<std::thread> pool;
    for (int i = 0; i < crew; ++i) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    printf("\twar\tseed\tsquares after 10 days\tafter %d\tday it was over\tdead of the attacker\tof the other\tmost squares lost at home\tothers against him\n", days);
    for (auto& s : said) fputs(s.c_str(), stdout);
    return 0;
}
