// Aims: that each can be reached and missed, that words and names in data/countries/*/aims.tsv are known, that a save keeps them, and that the war does not know of them.
//   test_aims                                       # needs the map: WW2_DATA or ~/ww2-data
//   test_aims --wars 16 [--days 40] [--country FR] [--seed 1] [--theatre] [--talk]     # so many wars that nobody leads: which aims are reached in them, and when
#include "aims.hpp"
#include "calendar.hpp"
#include "fights.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
using namespace campaign;

namespace {
int faults = 0;
void check(bool ok, const std::string& what, double got = 0) { printf("  %-4s %s (%g)\n", ok ? "ok" : "OFF", what.c_str(), got), faults += !ok; }
const std::map<std::string, std::string> names{{"DE", "Germany"}, {"FR", "France"}, {"GB", "United Kingdom"}, {"SU", "Soviet Union"}, {"IT", "Italy"}, {"ES", "Spain"}, {"PL", "Poland"}};
}  // namespace

int main(int argc, char** argv) {
    int wars = 0, days = 40;
    uint64_t seed = 1;
    std::string only;
    bool companies = true, talk = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--wars") && i + 1 < argc) wars = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--days") && i + 1 < argc) days = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--country") && i + 1 < argc) only = argv[++i];
        else if (!std::strcmp(argv[i], "--theatre")) companies = false;
        else if (!std::strcmp(argv[i], "--talk")) talk = true;
    }
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    const Files files = findFiles(argv[0]);
    std::vector<std::string> notes;
    // A war of its own ground: what a start and a war write into it does not reach the next.
    auto begin = [&](const std::string& id, Campaign& c, aims::Book& b, const std::string& start = "1939-09-01") {
        auto land = readGround(world, error);
        c = {}, b = {};
        if (!land || !readStart(files, world, land, c, error, notes, start, names.at(id))) return check(false, id + ": " + error), false;
        b.me = c.player;
        std::string errors;
        b.rows = aims::readRows(files.oob + "/../countries/" + id + "/aims.tsv", c, b.me, errors);
        if (!errors.empty()) check(false, errors);
        return true;
    };
    // The wars nobody leads, with everybody's aims beside them: here nobody has to choose.
    if (wars) {
        std::map<std::string, std::vector<int>> when;           // day of the war, below 0: missed
        std::vector<int64_t> price;                             // Germany's killed, wounded and missing when Poland had fallen
        for (int w = 0; w < wars; ++w) {
            Campaign c;
            std::vector<std::pair<std::string, aims::Book>> books;
            auto land = readGround(world, error);               // each war its own: what a start and a war write into the ground does not reach the next
            if (!land || !readStart(files, world, land, c, error, notes)) return printf("%s\n", error.c_str()), 1;
            for (auto& [id, name] : names) if (only.empty() || id == only) for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == name) {
                aims::Book b;
                std::string errors;
                b.me = uint8_t(i), b.rows = aims::readRows(files.oob + "/../countries/" + id + "/aims.tsv", c, b.me, errors);
                if (!errors.empty()) return printf("%s\n", errors.c_str()), 1;
                books.push_back({id, b});
            }
            c.seed = seed + uint64_t(w), c.companies = companies;
            battlefield::Layout layout;
            if (companies && !battlefield::readLayout(files.oob, c, layout, error)) return printf("%s\n", error.c_str()), 1;
            battlefield::Fights f(world, layout);
            const auto nation = [&](const char* n) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == n) return i; return size_t(0); };
            const size_t de = nation("Germany"), pl = nation("Poland");
            int saar = 0, west = 0, pomorze = 0;
            bool counted = false;
            for (int h = 0; h < days * 24; ++h) {
                const int day = c.hour / 24 - c.start / 24 + 1;
                for (auto& [id, b] : books) for (auto& o : b.offers(c)) if (std::none_of(b.all.begin(), b.all.end(), [&](auto& a) { return a.id == o.aim.id; })) { b.all.push_back(o.aim); if (talk) printf("%s %3d  offered: %s\n", id.c_str(), day, o.row.title.c_str()); }
                if (companies) f.until(c.hour * 60 + 60, 8);
                c.step();
                if (companies) f.hour(c);
                for (auto& [id, b] : books) {
                    if (h % 6 == 0) for (auto& a : b.all) for (auto& r : b.rows) if (r.id == a.id && !r.win.empty() && a.state == aims::Aim::Runs) for (auto& l : r.win) for (auto& t : l) {
                        int& most = t.kind == aims::Test::On ? saar : t.kind == aims::Test::West ? west : pomorze;
                        most = std::max(most, b.count(c, t, a));
                    }
                    for (size_t k : b.step(c)) {
                        const aims::Aim& a = b.all[k];
                        when[id + " " + a.id.substr(0, a.id.find(':'))].push_back((a.over / 24 - c.start / 24 + 1) * (a.state == aims::Aim::Reached ? 1 : -1));
                        if (talk) printf("%s %3d  %s: %s\n", id.c_str(), day, b.row(c, a).title.c_str(), b.verdict(c, a).c_str());
                    }
                }
                if (!counted && c.nations[pl].fallen) counted = true, price.push_back(c.nations[de].dead), printf("war %d: Poland fell on day %d, for %lld Germans killed, wounded or missing\n", w, day, static_cast<long long>(price.back()));
            }
            printf("war %d: at the most %d French divisions on German ground, %d German divisions come west, %d per cent of Army Pomorze cut off or out of the fight\n", w, saar, west, pomorze), fflush(stdout);
        }
        std::sort(price.begin(), price.end());
        if (!price.empty()) printf("one war in three costs Germany less than %lld\n", static_cast<long long>(price[price.size() / 3]));
        for (auto& [what, all] : when) {
            std::sort(all.begin(), all.end());
            printf("%-14s reached %2d of %2d; days, below nought where it was missed:", what.c_str(), int(std::count_if(all.begin(), all.end(), [](int d) { return d > 0; })), int(all.size()));
            for (int d : all) printf(" %d", d);
            puts("");
        }
    }
    if (wars) return 0;

    // ---- Each reached, and each missed ----
    // The war is set by hand to what an aim waits for: whether a war comes there by itself is what --wars is for.
    Campaign c;
    aims::Book b;
    auto nation = [&](const char* n) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
    auto cell = [&](const char* n) { for (auto& q : c.ground->cities) if (q.name == n) return q.cell; return -1; };
    auto sign = [&](const std::string& id) {
        for (auto& o : b.offers(c)) if (o.aim.id.starts_with(id)) return b.sign(c, o);
        return false;
    };
    using State = aims::Aim::State;
    // One case: from a fresh copy of the start, what he signs, what happens, and what is said.
    auto one = [&](const Campaign& from, const aims::Book& book, const std::string& id, const char* what, State wanted, auto&& happens) {
        c = from, b = book;
        c.ground = std::make_shared<Ground>(*from.ground);
        if (!sign(id)) return check(false, id + ": is not offered, " + what);
        const std::string before = b.how(c, b.all.back());
        if (!b.step(c).empty()) return check(false, id + ": decided at once, " + what);
        happens();
        const auto done = b.step(c);
        const aims::Aim& a = b.all.back();
        check(a.state == wanted && done.size() == (wanted == State::Runs ? 0u : 1u), id + ": " + what, a.state);
        printf("         %s\n         before: %s\n         after:  %s\n", b.row(c, a).title.c_str(), before.c_str(), a.state == State::Runs ? b.how(c, a).c_str() : b.verdict(c, a).c_str());
        const std::string said = b.verdict(c, a) + b.how(c, a) + before;
        check(said.find('{') == said.npos && said.find("  ") == said.npos && !before.empty(), "         its words are whole");
        if (wanted != State::Runs) check(b.step(c).empty() && !sign(id), "         it is told once, and not offered again");
    };
    auto until = [&](const char* day) { int d = 0; calendar::read(day, d), c.hour = d * 24; };
    Campaign start;
    aims::Book fresh;
    if (!begin("DE", start, fresh)) return 1;
    while (start.since() < 8) start.step();                     // the shooting has begun
    c = start;
    const uint8_t de = nation("Germany"), pl = nation("Poland"), su = nation("Soviet Union");
    check(fresh.offers(start).size() == 3, "DE: so many to choose from on the first morning", double(fresh.offers(start).size()));
    one(start, fresh, "warsaw", "Warsaw is ours", State::Reached, [&] { c.owner[size_t(cell("Warszawa"))] = de; });
    one(start, fresh, "warsaw", "the Red Army is there first", State::Missed, [&] { for (int k : c.ground->landCells) if (c.ground->home[size_t(k)] == pl) { c.owner[size_t(k)] = su; break; } });
    one(start, fresh, "warsaw", "both in one hour", State::Missed, [&] { c.owner[size_t(cell("Warszawa"))] = de; for (int k : c.ground->landCells) if (c.ground->home[size_t(k)] == pl) { c.owner[size_t(k)] = su; break; } });
    auto pomorze = [&](int parts) {                             // so many parts in a hundred of its men are cut off
        int64_t all = 0, cut = 0;
        const auto& men = b.all.back().units;
        for (int32_t i : men) all += c.units[size_t(i)].men;
        for (int32_t i : men) if (cut * 100 < all * parts) c.units[size_t(i)].cut = 5, cut += c.units[size_t(i)].men;
    };
    one(start, fresh, "corridor", "half of it cut off", State::Reached, [&] { pomorze(50); });
    one(start, fresh, "corridor", "a quarter of it cut off, and it goes on", State::Runs, [&] { pomorze(25); });
    one(start, fresh, "corridor", "too late", State::Missed, [&] { until("1939-09-06"), pomorze(25); });
    one(start, fresh, "saarbrucken", "Poland lays down its arms", State::Reached, [&] { c.nations[pl].fallen = true; });
    one(start, fresh, "saarbrucken", "the French are in it", State::Missed, [&] { c.owner[size_t(cell("Saarbrücken"))] = nation("France"); });
    // Those that grow out of the war.
    Campaign later = start;
    later.ground = std::make_shared<Ground>(*start.ground);
    later.owner[size_t(cell("Gleiwitz"))] = pl;
    { Event e; e.hour = later.hour, e.what = Event::TownFalls, e.nation = pl, e.cell = cell("Gleiwitz"), later.events.push_back(e); }
    one(later, fresh, "town:", "a town won back", State::Reached, [&] { c.owner[size_t(cell("Gleiwitz"))] = de; });
    one(later, fresh, "town:", "it is not", State::Missed, [&] { c.hour += 8 * 24; });
    int ours = -1;
    for (size_t i = 0; i < later.units.size() && ours < 0; ++i) if (auto& u = later.units[i]; u.nation == de && u.inField() && u.start > 12000 && u.cell >= 0) ours = int(i), u.cut = 30;
    one(later, fresh, "free:", "our own reached", State::Reached, [&] { c.units[size_t(ours)].cut = 0; });
    one(later, fresh, "free:", "they lay down their arms", State::Missed, [&] { c.units[size_t(ours)].state = campaign::State::Destroyed; });
    one(later, fresh, "free:", "nobody comes", State::Missed, [&] { c.hour += 6 * 24; });
    // A pocket, of two divisions that our staff has seen.
    std::vector<int> his;
    for (auto& s : later.sightings(de)) if (s.nation == pl && later.hour - s.hour < 24) if (auto& u = later.units[size_t(s.unit)]; u.start > 9000 && !u.gone_() && his.size() < 2 && (his.empty() || later.ground->apart(u.cell, later.units[size_t(his[0])].cell) <= 6)) his.push_back(s.unit);
    if (his.size() == 2) {
        for (int i : his) later.units[size_t(i)].cut = 30, later.units[size_t(i)].siege = 20;
        one(later, fresh, "pocket:", "both out of the fight", State::Reached, [&] { for (int i : his) c.units[size_t(i)].state = campaign::State::Destroyed; });
        one(later, fresh, "pocket:", "one gets away", State::Missed, [&] { c.units[size_t(his[0])].cut = 0; });
        one(later, fresh, "pocket:", "it lasts too long", State::Missed, [&] { c.hour += 11 * 24; });
    } else check(false, "no two Polish divisions seen beside each other", double(his.size()));

    // ---- Three at a time, put aside, kept in a save ----
    c = later, b = fresh;
    size_t signed_ = 0;
    for (auto& o : b.offers(c)) signed_ += b.sign(c, o);
    check(signed_ == 3 && b.running() == 3 && !b.offers(c).empty(), "three at a time, and no more", double(signed_));
    b.aside(c, 1);
    check(b.running() == 2 && b.all[1].state == aims::Aim::Aside, "one put aside", b.running());
    for (auto& o : b.offers(c)) check(o.aim.id != b.all[1].id, "what was put aside is not offered again: " + o.aim.id);
    aims::Book again = fresh;
    auto load = [&](const std::string& text) { size_t from = 0, n = 0; for (size_t e; (e = text.find('\n', from)) != text.npos; from = e + 1) n += again.load(text.substr(from, e - from), c); return n; };
    check(load(b.save()) == 3 && again.save() == b.save(), "a save keeps them", double(again.all.size()));
    check(!again.load(b.save().substr(0, b.save().find('\n')), c), "the same line twice is not taken twice");
    int taken = 0, broken = 0;
    for (std::string l : {"aim", "aim warsaw", "aim nobody 1 1 1 0 -1 0 0 0 0 0 0", "aim warsaw 1 1 1 9 -1 0 0 0 0 0 0", "aim warsaw 1 1 1 0 99999999 0 0 0 0 0 0", "aim warsaw 1 1 1 0 -1 0 0 0 0 0 2 1", "aim warsaw 1 1 1 0 -1 0 0 0 0 0 1 99999999", "aim warsaw 1 1 1 0 -1 0 0 0 0 0 99999999999", "aim warsaw x"})
        again = fresh, ++broken, taken += again.load(l, c) || !again.all.empty();
    check(!taken, "damaged lines are left out, of " + std::to_string(broken), taken);

    // ---- France ----
    Campaign french;
    aims::Book hers;
    if (!begin("FR", french, hers)) return 1;
    c = french;
    const uint8_t fr = nation("France"), germany = nation("Germany");
    while (french.since() < 96 && !french.enemies(fr, germany)) french.step();       // Paris declares war at five in the afternoon of the 3rd: at noon, where this stood, nobody could take Strasbourg from it
    check(french.enemies(fr, germany), "FR: it is at war, hours", french.since());
    c = french;
    check(hers.offers(french).size() >= 3, "FR: so many to choose from on 3 September", double(hers.offers(french).size()));
    one(french, hers, "word", "works of the Westwall are ours", State::Reached, [&] { for (int k : c.ground->landCells) if (c.ground->home[size_t(k)] == germany && c.fort(k) > 20) { c.owner[size_t(k)] = fr; break; } });
    one(french, hers, "word", "five divisions come from Poland", State::Reached, [&] { for (int k = 0; k < 5; ++k) c.units[size_t(b.all.back().units[size_t(k)])].cell = cell("Trier"); });
    one(french, hers, "word", "the day passes", State::Missed, [&] { until("1939-09-17"); });
    one(french, hers, "word", "Poland falls", State::Missed, [&] { c.nations[nation("Poland")].fallen = true; });
    auto cross = [&](int n) { for (auto& u : c.units) if (n && u.nation == fr && u.start > 12000 && !u.gone_() && u.cell >= 0) u.cell = cell("Trier"), --n; };
    one(french, hers, "saar", "eight divisions over the border", State::Reached, [&] { cross(8); });
    one(french, hers, "saar", "seven of them, and it goes on", State::Runs, [&] { cross(7); });
    one(french, hers, "saar", "the day passes", State::Missed, [&] { cross(7), until("1939-09-17"); });
    one(french, hers, "towns", "nothing lost until May", State::Reached, [&] { until("1940-05-01"); });
    one(french, hers, "towns", "Strasbourg is lost", State::Missed, [&] { c.owner[size_t(cell("Strasbourg"))] = germany; });
    one(french, hers, "towns", "in April it goes on", State::Runs, [&] { until("1940-04-30"); });

    // ---- The same war with aims and without ----
    {
        Campaign bare, with;
        aims::Book none, book;
        if (!begin("DE", bare, none) || !begin("DE", with, book)) return 1;
        bool same = bare.hash() == with.hash();
        for (int h = 0; h < 6 * 24; ++h) {
            bare.step(), with.step();
            for (auto& o : book.offers(with)) if (!book.sign(with, o) && h % 24 == 0) book.aside(with, 0);
            book.step(with);
            for (auto& a : book.all) (void)book.how(with, a), (void)book.verdict(with, a);
            same &= bare.hash() == with.hash();
        }
        check(same && bare.save() == with.save(), "six days hour by hour the same with aims and without; so many signed", double(book.all.size()));
    }
    return printf("%d failures\n", faults), faults > 0;
}
