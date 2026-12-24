// What is signed at the desk stands on the real map afterwards. Needs the map: WW2_DATA. Seconds, each part by itself.
//   out/test_colours             Spain on 10 September 1939: its government asks what becomes of its army, and the answer is seen in the divisions
//   out/test_colours France      France of 1936: letters (data/countries/FR/letters.txt) whose answers dig, move and raise, and what is there a year later
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;

namespace {
// Letters answered on the second day; a year later the division, the works and the garrisons are where the paper said, and a file of that war has them.
int france(const Campaign& first) {
    int failures = 0;
    auto check = [&](bool ok, const char* what, double got) { printf("%s  %-90s %.1f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; };
    Campaign c = first;
    const uint8_t me = c.player;
    auto at = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return c.ground->cellAt(x, y); };
    auto near_ = [&](const Campaign& w, int cell, double km) { int n = 0; for (auto& u : w.units) n += u.nation == me && !u.gone_() && w.types[size_t(u.type)].kind != Type::Fortress && w.types[size_t(u.type)].men >= 6000 && w.ground->metres(u.camp >= 0 ? u.camp : u.cell, cell) < km * 1000; return n; };
    const int mourmelon = at(4.36, 49.13), sedan = at(4.94, 49.70), maubeuge = at(3.97, 50.28), mers = at(-0.72, 35.73), alps = at(6.64, 44.90), mareth = at(10.30, 33.63);
    const int before = near_(c, sedan, 25), alpine = near_(c, alps, 40);
    check(c.made(maubeuge, me) == 0 && c.made(sedan, me) == 0, "no works at Maubeuge and Sedan before", c.made(sedan, me));
    auto say_ = [&](const char* id, int answer) {
        for (int h = 0; h < 24; ++h) c.step();
        const int m = c.cabinets.data->letter(id);
        if (m >= 0) c.cabinets.states.lay(m);
        std::string paper;
        for (auto& x : memos(c)) if (x.id.starts_with("matter:" + std::string(id))) paper = x.id;
        check(!paper.empty() && sign(c, paper, answer), id, answer);
    };
    say_("fr_colonel", 0), say_("fr_maubeuge", 0), say_("fr_mers", 0), say_("fr_mareth", 0), say_("fr_sedan", 1), say_("fr_rome", 1);
    for (int h = 0; h < 24 * 45; ++h) c.step();
    check(near_(c, sedan, 25) >= before + 2, "divisions at Sedan after six weeks", near_(c, sedan, 25));
    check(near_(c, alps, 40) >= alpine + 2, "divisions round Briançon after six weeks", near_(c, alps, 40));
    for (int h = 0; h < 24 * 265; ++h) c.step();
    const Unit* tanks = nullptr;
    for (auto& u : c.units) if (u.nation == me && u.name == "1st Armoured Division" && !u.gone_()) tanks = &u;
    check(tanks && c.ground->metres(tanks->camp >= 0 ? tanks->camp : tanks->cell, mourmelon) < 30000 && c.types[size_t(tanks->type)].armoured, "the armoured division at Mourmelon: its tanks", tanks ? tanks->tanks : -1);
    check(c.made(maubeuge, me) >= 600, "works at Maubeuge, thousandths", c.made(maubeuge, me));
    check(mers >= 0 && c.law[size_t(mers)] == me && c.made(mers, me) >= 500, "works at Mers el-Kébir", mers >= 0 ? c.made(mers, me) : -1);
    check(mareth >= 0 && c.made(mareth, me) >= 500, "works at Mareth, in Tunisia", mareth >= 0 ? c.made(mareth, me) : -1);
    Campaign read = first;
    check(read.load(c.save()) && read.save() == c.save(), "saved and opened again it is the same war", 0);
    int again = 0;
    for (auto& u : read.units) again += u.name == "1st Armoured Division" && !u.gone_();
    check(again == 1 && read.made(maubeuge, me) >= 600, "with the division and the works", again);
    printf("      it is %s, and France is %s\n", dateOf(c.hour / 24).c_str(), c.war(me) ? "at war" : "at peace");
    return failures != 0;
}
}  // namespace

int main(int argc, char** argv) {
    const bool letters = argc > 1 && std::string(argv[1]) == "France";
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign first;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, first, error, notes, letters ? "1936-01-01" : "1939-09-01", letters ? "France" : "Spain")) return fprintf(stderr, "%s\n", error.c_str()), 1;
    first.seed = 7, first.cabinets.states.begin(first.cabinets.data, first.start / 24, first.seed);
    int failures = 0;
    Campaign::playerDecides = true;
    if (letters) return france(first);
    auto men = [](const Campaign& c) { int64_t have = 0, full = 0; for (auto& u : c.units) if (u.nation == c.player && !u.gone_() && c.types[size_t(u.type)].men >= 9000) have += u.men, full += c.types[size_t(u.type)].men; return double(have) * 100 / double(std::max<int64_t>(1, full)); };
    for (int answer = 0; answer < 3; ++answer) {
        Campaign c = first;
        std::string id;
        for (int h = 0; h < 24 * 20 && id.empty(); ++h) {
            c.step();
            if (c.hour % 24 == 7) for (auto& m : memos(c)) if (m.id.starts_with("act:esdemob")) id = m.id;
        }
        const double before = men(c);
        const bool signed_ = !id.empty() && sign(c, id, answer);
        for (int h = 0; h < 24 * 20; ++h) c.step();
        const double after = men(c), want[] = {50, 70, 95};
        const bool ok = signed_ && std::abs(after - want[answer]) < 6;
        failures += !ok;
        printf("%s  %s, answer %d: per cent of their men with the divisions, before %.0f, three weeks later %.0f; full divisions in a month %.1f\n", ok ? "ok  " : "FAIL", id.c_str(), answer + 1, before, after, c.view().side[c.cabinets.power[c.player]].day30 / 10.0);
    }
    return failures != 0;
}
