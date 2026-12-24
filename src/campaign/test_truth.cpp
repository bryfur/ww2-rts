// One truth for each number: what the pages and papers of a country say of its army and its stores on one morning comes from one count (tally.cpp), and that count agrees with the staffs, the
// books and the governments. Six countries, two starts, half a minute; out/test_truth France: one of them; out/test_truth torn: only the last. What stands on the pages themselves is compared by tools/dev/truth-test.txt.
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <filesystem>
using namespace campaign;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()), failures += !ok; }
std::string n_(int64_t v) { return std::to_string(v); }
}
int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    for (const char* start : {"1939-09-01", "1936-01-01"}) for (const char* who : {"France", "United Kingdom", "Germany", "Italy", "Soviet Union", "Spain"}) {
        if (argc > 1 && std::strcmp(argv[1], start) && std::strcmp(argv[1], who)) continue;
        auto land = readGround(world, error);
        Campaign c;
        std::vector<std::string> notes;
        const std::string of = std::string(who) + " " + std::string(start, 4) + ": ";
        if (!land || !readStart(findFiles(argv[0]), world, land, c, error, notes, start, who)) { check(false, of + error); continue; }
        const uint8_t me = c.player;
        const int p = c.cabinets.power[me];
        const Tally all = c.tally(me);
        printf("      %s%s, %s men of %s (%d %%); ready %d %d %d %d\n", of.c_str(), all.words().c_str(), n_(all.men).c_str(), n_(all.full).c_str(), all.percent(), c.fields(me, 0), c.fields(me, 4), c.fields(me, 14), c.fields(me, 30));
        // The staffs: whoever stands under one of them, and whoever stands under none, are all there are.
        std::vector<int> under, loose;
        for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && !u.gone_()) (u.hq >= 0 ? under : loose).push_back(int(i));
        const Tally a = c.tally(under), b = c.tally(loose);
        check(a.divisions + b.divisions == all.divisions && a.smaller + b.smaller == all.smaller && a.men + b.men == all.men, of + "the lists of the staffs add up to the whole");
        // The books: each division of theirs stands on the map, so that the table of Recruitment and the page Army have one number.
        if (const Country* k = c.books(me)) {
            int books = 0, there = 0, apart = 0, beyond = 0;    // beyond: a garrison that stands where the map has no land, Aden
            for (auto& f : k->economy.formations()) books += k->files->data->types[size_t(f.type)].division && f.stage == nation::Formation::Field;
            for (auto& u : c.units) if (u.nation == me && !u.gone_()) ++(u.formation >= 0 ? there : apart);
            for (size_t i = 0; i < k->economy.formations().size(); ++i) if (const auto& f = k->economy.formations()[i]; k->files->data->types[size_t(f.type)].division && f.stage == nation::Formation::Field && std::none_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == me && !u.gone_() && u.formation == int(i); }))
                printf("      in the books and not on the map: %s, number %d\n", k->files->data->types[size_t(f.type)].id.c_str(), f.number), beyond += k->files->data->types[size_t(f.type)].id == "garrison";
            check(books == there + beyond && there + apart == all.bodies(), of + n_(books) + " in the books, " + n_(there) + " of them on the map, " + n_(apart) + " in no book, " + n_(all.bodies()) + " in all");
        }
        const auto& v = c.view();
        check(c.fields(me, 30) == v.side[p].day30, of + "thirty days after the order: the page and the government have " + n_(c.fields(me, 30) / 10) + " and " + n_(v.side[p].day30 / 10));
        // What we believe of the others is of the size of what they have: a tenth of it stood on the page once.
        for (const char* o : {"Germany", "France", "Soviet Union"}) for (size_t n = 1; n < c.nations.size(); ++n) if (c.nations[n].name == o && uint8_t(n) != me) {
            const int is = c.fields(uint8_t(n), 30) / 10, say = c.reckons(me, uint8_t(n));
            if (is >= 5) check(say * 2 >= is && say <= is * 2 + 5, of + "we reckon with " + n_(say) + " full divisions of " + o + ", which has " + n_(is));
        }
        if (const int su = [&] { for (size_t q = 0; q < c.cabinets.data->powers.size(); ++q) if (c.cabinets.data->powers[q].id == "SU") return int(q); return -1; }(); su >= 0 && std::string(who) == "France" && !std::strcmp(start, "1939-09-01"))
            check(c.cabinets.states.tie(p, su).bond != states::Bond::Friendly, of + "Moscow, bound to Berlin by a pact, is no friend on the day on which Poland is attacked: " + c.cabinets.states.tie(p, su).why);
        check(c.fields(me, 0) <= c.fields(me, 4) && c.fields(me, 4) <= c.fields(me, 14) && c.fields(me, 14) <= c.fields(me, 30), of + "with every day more of them, and never fewer");
    }
    // A file that cannot be read ends the start, and says which and where.
    if (argc < 2 || !std::strcmp(argv[1], "torn")) {
        namespace fs = std::filesystem;
        const Files real = findFiles(argv[0]);
        const fs::path copy = fs::temp_directory_path() / ("ww2-torn-" + n_(long(std::hash<std::string>{}(at) % 100000)));
        std::error_code e;
        fs::remove_all(copy, e), fs::create_directories(copy, e);
        for (auto& d : fs::directory_iterator(fs::path(real.own) / "..")) if (d.path().filename() != "countries" && d.path().filename() != "states") fs::create_directory_symlink(fs::canonical(d.path()), copy / d.path().filename(), e);
        fs::copy(fs::path(real.own) / ".." / "states", copy / "states", fs::copy_options::recursive, e);        // "states/../countries" is to lead into the copy
        fs::copy(fs::path(real.own) / ".." / "countries", copy / "countries", fs::copy_options::recursive, e);
        Files torn = real;
        torn.own = (copy / "campaign").string();
        // The folder of data/campaign is a link: "own/../states" would lead out of the copy, so it is copied too.
        fs::remove(copy / "campaign", e), fs::copy(real.own, copy / "campaign", fs::copy_options::recursive, e);
        const auto letters = copy / "countries" / "FR" / "letters.txt";
        int line = 0;
        { std::ifstream in(letters); for (std::string s; std::getline(in, s);) ++line; }
        { std::ofstream out(letters, std::ios::app); out << "\nletter fr_torn\nfrom FR\nwriter Nobody\nwants everything\n"; }
        auto land = readGround(world, error);
        Campaign c;
        std::vector<std::string> notes;
        error.clear();
        const bool began = land && readStart(torn, world, land, c, error, notes, "", "France");
        printf("      %s\n", error.c_str());
        check(!began && error.find("letters.txt:" + n_(line + 5)) != error.npos, "a letter that cannot be read: no war without politics, and the file and the line are named");
        fs::remove_all(copy, e);
    }
    printf("%d failed\n", failures);
    return failures != 0;
}
