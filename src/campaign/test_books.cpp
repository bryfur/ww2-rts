// The books of the countries that begin in peace, in the campaign: every division is one of theirs, a month goes into them, a small war does not end their peace and a great one does,
// what the enemy rules comes no more, and all of it is saved. out/test_books [SU 1936-01-01]: one of them; without a word all, one after the other.
#include "campaign.hpp"
#include "chancellery.hpp"
#include "nation/build.hpp"
#include "nation/compare.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-100s %.0f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }
struct Case { const char *id, *name, *start, *small, *great, *shut; };
const Case kCases[] = {{"SU", "Soviet Union", "1936-01-01", "Finland", "Germany", ""}, {"SU", "Soviet Union", "1939-09-01", "Finland", "Germany", "germany_oil"}, {"IT", "Italy", "1936-01-01", "", "United Kingdom", "coal_britain"}, {"IT", "Italy", "1939-09-01", "", "France", ""},
    {"GB", "United Kingdom", "1936-01-01", "", "Germany", "trucks_out"}, {"ES", "Spain", "1939-09-01", "", "United Kingdom", "grain_plate"}};
}

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    for (const Case& k : kCases) if (argc < 3 || (!std::strcmp(argv[1], k.id) && !std::strcmp(argv[2], k.start))) {
        const std::string who = std::string(k.id) + " " + std::string(k.start, 4) + ": ";
        auto land = readGround(world, error);
        Campaign c;
        std::vector<std::string> notes;
        if (!land || !readStart(findFiles(argv[0]), world, land, c, error, notes, k.start, k.name)) { check(false, who + error, 0); continue; }
        for (auto& n : notes) if (n.find("no war economy") != std::string::npos || (n.find("links.tsv") != std::string::npos && n.find("no type") == std::string::npos)) check(false, who + n, 0);
        auto id = [&](const std::string& name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
        const uint8_t me = id(k.name);
        const Country* own = c.books(me);
        check(own && own->economy.peace() && own->economy.trades(), who + "it keeps books, and they are those of a peace: gold", own ? double(own->economy.now().exchange) / 1000 : 0);
        if (!own) continue;
        int linked = 0, all = 0;
        for (auto& u : c.units) if (u.nation == me && !u.gone_()) ++all, linked += u.formation >= 0;
        check(linked == all && all > 20, who + "every division of it is one of the books'", linked);
        while (c.since() < 32 * 24) c.step();
        const auto& eco = own->economy;
        for (size_t r = 0; r < own->files->data->regions.size(); ++r) if (eco.held(int(r)) < 1000) check(false, who + "it holds the whole of " + own->files->data->regions[r].name + " (thousandths)", eco.held(int(r)));
        double steel = 0;
        if (!eco.months().empty()) nation::value(eco, eco.months().front(), "steel", steel);
        check(steel > 10 && eco.peace(), who + "a month is in its books, and it is at peace: steel, thousand tonnes", steel);
        // What he buys and sells by a say of his own: of each such route half as much for a year is to be felt in stores, purse, bread or weapons.
        auto ahead = [&](const nation::Economy& e) { return nation::foresee(*own->files, e, own->following != 0, 365, {own->asked}); };
        const auto now = ahead(eco);
        int dull = 0, dials = 0;
        for (size_t i = 0; i < own->files->data->routes.size(); ++i) if (const auto& r = own->files->data->routes[i]; r.dial && eco.running(int(i)) && eco.asked(i, nation::monthOf(eco.today()))) {
            nation::Economy e = eco;
            e.lean("route." + r.id, 1, 50, 0);
            const auto then = ahead(e);
            int64_t was = 0, is = 0;
            if (r.design >= 0) was = now.built[11][r.design] + now.shipped[11][r.design], is = then.built[11][r.design] + then.shipped[11][r.design];
            const auto far = [](int64_t a, int64_t b) { return std::llabs(a - b) * 20000 > std::llabs(a); };
            if (is == was && !far(now.petrol, then.petrol) && !far(now.gold, then.gold) && now.ration == then.ration && now.comfort == then.comfort && !far(now.steel, then.steel)) ++dull, printf("      half as much of it for a year changes nothing: %s\n", r.id.c_str());
            ++dials;
        }
        check(dull * 5 <= dials, who + "what it buys and sells by a dial is felt within a year, but for a few small lots", dull);
        if (*k.small) {
            Campaign s = c;
            const int64_t men = s.books(me)->economy.strength(nation::Army);
            s.declare(me, id(k.small));
            while (s.since() < 42 * 24) s.step();
            check(s.books(me)->economy.peace() && s.books(me)->economy.strength(nation::Army) > men * 8 / 10, who + "a war with " + k.small + " does not end the peace of its books: thousand men", double(s.books(me)->economy.strength(nation::Army)) / 1000);
        }
        const int64_t men = eco.strength(nation::Army);
        Campaign w = c;
        w.declare(me, id(k.great));
        while (w.since() < 38 * 24) w.step();
        const auto& war = w.books(me)->economy;
        if (war.peace()) for (auto& e : w.events) if (e.hour > c.hour && (e.nation == me || e.nation == id(k.great))) printf("      %d  %s\n", (e.hour - c.hour) / 24, e.text.c_str());
        check(!war.peace() && war.strength(nation::Army) > men * 11 / 10, who + "a war with " + k.great + " does, and calls up its reserve: thousand men", double(war.strength(nation::Army)) / 1000);
        if (*k.shut) check(!war.running(w.books(me)->files->data->route(k.shut)), who + "and shuts what comes or goes there: " + k.shut, 1);
        // A game that was begun before this country had books.
        Campaign old = c, late = w;
        old.lands.clear();
        for (auto& u : old.units) if (u.nation == me) u.formation = -1;
        // Out of the file, saved and opened once more, it has to be the same war and go on as the same. (Against `old` itself it need not be: that running war still
        // remembers books which no old file has; src/research reckons with them, and opening puts it right.)
        const bool opens = late.load(old.save()), without = !late.books(me), twice = old.load(late.save()), same = late.hash() == old.hash();
        if (!opens || !without || !twice || !same) printf("      opens %d, without books %d, twice %d, the same %d\n", opens, without, twice, same);
        const bool on = opens && without && twice && same;
        for (int i = 0; i < 48; ++i) old.step(), late.step();
        check(on && late.hash() == old.hash(), who + "a game from before it had books opens, and goes on without", double(late.hour));
        Campaign again = c;
        check(again.load(w.save()) && again.hash() == w.hash(), who + "saved", double(w.save().size()) / 1000);
    }
    printf("%d failed\n", failures);
    return failures != 0;
}
