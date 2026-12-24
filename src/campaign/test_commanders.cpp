// Commanders (people.cpp, docs/commanders.md): both starts have their men in their posts; relieve and appoint, with the price and the hole; the account; a staff that is no more; saved and opened;
// an older war without them; and on one small case what each dial changes. Needs the map: WW2_DATA. Seconds.
//   test_commanders --list NATION [START]          who sits where, and whom the general staff would propose for each army
#include "calendar.hpp"
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, const std::string& got = "") { printf("%s  %-112s %s\n", ok ? "ok  " : "FAIL", what.c_str(), got.c_str()), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
int staff(const Campaign& c, const char* nation, const std::string& name) { for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == id(c, nation) && c.hqs[h].name.rfind(name, 0) == 0) return int(h); return -1; }
int man(const Campaign& c, const char* key) { const auto it = c.roll->byId.find(key); return it == c.roll->byId.end() ? -1 : it->second; }
std::string name(const Campaign& c, int m) { return m < 0 ? "nobody" : c.titled(m); }
void hours(Campaign& c, int n) { for (int i = 0; i < n; ++i) c.step(); }
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto begin = [&](const char* country, const char* start) {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, start, country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        for (auto& n : notes) if (n.find("characters") != n.npos || n.find("commanders") != n.npos) check(false, n);
        return c;
    };
    if (argc > 2 && std::string(argv[1]) == "--list") {
        Campaign c = begin(argv[2], argc > 3 ? argv[3] : "1939-09-01");
        c.setPersons(true);
        for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == c.player && q.cell >= 0) {
            printf("%d %-34s %s (%d)\n", q.level, q.name.c_str(), name(c, c.leader(int(h))).c_str(), c.ageOf(c.leader(int(h))));
            if (q.level > 1) for (int m : c.candidates(int(h), size_t(argc > 4 ? atoi(argv[4]) : 4))) printf("       %-46s %s, %d days\n", name(c, m).c_str(), c.postOf(m).c_str(), c.considerPosting(int(h), m).days);
        }
        return 0;
    }

    if (argc > 1 && std::string(argv[1]) == "--war") {          // one war, everybody led by his staff: what becomes of the men, and of the war with them and without. --war [DAYS [START [SEED]]]
        const int days = argc > 2 ? atoi(argv[2]) : 30;
        for (int with = 1; with >= 0; --with) {
            Campaign c = begin("Germany", argc > 3 ? argv[3] : "1939-09-01");
            if (argc > 4) c.seed = uint64_t(atoi(argv[4]));
            c.setPersons(with);
            size_t heard = 0;
            for (int i = 0; i < days * 24; ++i) {
                c.step();
                for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.what == Event::Person || e.what == Event::Fallen || (e.what == Event::TownFalls && e.weight >= 3)) printf("  %s  %s: %s\n", calendar::words(e.hour / 24).c_str(), c.nations[e.nation].name.c_str(), e.text.c_str());
            }
            for (int n : {int(id(c, "Germany")), int(id(c, "Poland")), int(id(c, "France"))}) printf("%s: %s %d killed and wounded, %d prisoners\n", with ? "with commanders" : "without", c.nations[size_t(n)].name.c_str(), c.nations[size_t(n)].dead, c.nations[size_t(n)].prisoners);
        }
        return 0;
    }

    Campaign c = begin("Germany", "1939-09-01");
    const Campaign plain = c;
    c.setPersons(true);
    // Everybody at his post: what the files of that day say, army by army.
    for (auto [nation, post, who] : {std::tuple{"Germany", "10th Army", "cdr_ger_von_reichenau"}, {"Germany", "XIX Corps", "cdr_ger_guderian"}, {"Germany", "Army Group South", "cdr_ger_von_rundstedt"}, {"Poland", "Army Poznań", "cdr_pol_kutrzeba"}, {"France", "7th Army", "cdr_fra_giraud"}, {"United Kingdom", "War Office", "cdr_uk_ironside"}}) {
        const int h = staff(c, nation, post);
        check(h >= 0 && c.leader(h) >= 0 && c.leader(h) == man(c, who), std::string("1 September 1939, ") + post, h < 0 ? "no such post" : name(c, c.leader(h)));
    }
    int posts = 0, led = 0, ranks = 0;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.cell >= 0) { ++posts, led += c.leader(int(h)) >= 0, ranks += !c.rankOf(c.leader(int(h))).empty(); }
    check(led * 10 >= posts * 7, "most staffs of Europe have a man", std::to_string(led) + " of " + std::to_string(posts) + ", " + std::to_string(ranks) + " with a rank");
    check(c.postOf(man(c, "cdr_ger_von_manstein")) == "without a field command", "Manstein has no command on that day", c.postOf(man(c, "cdr_ger_von_manstein")));

    // Appoint and relieve: the price is said before, and holds.
    const int army = staff(c, "Germany", "10th Army"), corps = staff(c, "Germany", "XIX Corps"), heinz = man(c, "cdr_ger_guderian"), walter = c.leader(army);
    const auto price = c.considerPosting(army, heinz);
    check(price && price.hole == corps && price.days >= 3 && price.out == walter, "Guderian for the 10th Army: days, and the corps he leaves", std::to_string(price.days) + " days");
    check(!c.considerPosting(army, man(c, "cdr_pol_kutrzeba")), "nobody of another country");
    check(!c.considerPosting(army, walter), "not whoever commands there already");
    const auto list = c.candidates(army);
    check(!list.empty() && std::find(list.begin(), list.end(), walter) == list.end(), "somebody sensible is proposed", list.empty() ? "" : name(c, list[0]));
    const int bold = c.dial(army, Dial::Obedience);
    check(c.appoint(army, heinz) && c.leader(army) == heinz && c.leader(corps) < 0 && c.vacant(corps) && c.hqs[size_t(army)].settled == c.hour + price.days * 24, "appointed: the staff settles in, and his chief of staff leads the corps");
    check(c.officers[size_t(walter)].state == Officer::Free && c.officers[size_t(walter)].past.size() == 1, "the one before him is free", c.postOf(walter));
    check(c.dial(army, Dial::Obedience) == -2 && bold == 0 && c.dial(corps, Dial::Obedience) == 1, "the dials are the man's, and a chief of staff asks");
    check(c.relieve(army) && c.vacant(army) && c.appoint(army, walter) && c.leader(army) == walter, "relieved, and the old one called back");

    {                                                           // one grade below the post: two days more, and a promotion that the post asks for, once in half a year
        Campaign b = c;
        const int erich = man(b, "cdr_ger_von_manstein"), h = staff(b, "Germany", "XV Corps");
        const auto q = b.considerPosting(h, erich);
        check(q && q.lacks == 1 && q.days == b.considerPosting(h, walter).days + 2 && b.appoint(h, erich), "a Generalleutnant for a corps: two days more", std::to_string(q.days) + " days");
        std::string why;
        const bool up = b.promote(erich), again_ = b.mayPromote(erich, &why);
        check(up && !again_ && b.rankOf(erich).starts_with("General der "), "promoted, and not twice", b.titled(erich) + ": " + why);
    }
    {                                                           // for whoever makes staffs in the middle of a war; and a man goes with his troops
        Campaign b = c;
        const int h = b.raise(id(b, "Poland"), "A new one", b.hqs[size_t(staff(b, "Poland", "Army Poznań"))].cell), m = man(b, "cdr_pol_maczek");
        check(b.installs("cdr_pol_maczek", h) && b.leader(h) == m && !b.installs("cdr_pol_nobody", h), "installed at the head of a new staff", b.postOf(m));
        b.hqs[size_t(h)].nation = id(b, "France"), b.careers();
        check(b.officers[size_t(m)].nation == id(b, "France"), "its troops change sides, and he with them");
    }
    // Saved and opened, with the same bytes and the same war after it.
    {
        Campaign b = plain;
        const bool ok = b.load(c.save());
        check(ok && b.persons && b.hash() == c.hash() && b.leader(army) == walter && b.vacant(corps), "saved and opened: the same men");
        Campaign a = c;
        hours(a, 30), hours(b, 30);
        check(ok && a.hash() == b.hash(), "and the same war thirty hours later");
        int deeds = 0;
        for (auto& o : a.officers) deeds += o.all.lost > 0;
        for (uint8_t n : {id(a, "Germany"), id(a, "Poland")}) {  // no more than the country has lost in all, and about as much
            int64_t of = 0, all = a.nations[n].dead + a.nations[n].prisoners + a.nations[n].scattered - c.nations[n].dead - c.nations[n].prisoners - c.nations[n].scattered;
            for (size_t k = 0; k < a.hqs.size(); ++k) if (a.hqs[k].nation == n && a.hqs[k].parent < 0 && a.leader(int(k)) >= 0 && a.officers[size_t(a.leader(int(k)))].hq == int(k)) of += a.officers[size_t(a.leader(int(k)))].all.lost;
            check(of > 0 && of <= all + all / 10, "the account of those at the top is the country's own", std::to_string(of) + " of " + std::to_string(all));
        }
        check(deeds > 10, "their account is written", std::to_string(deeds) + " with losses");
    }
    // A war from before: it opens, has no men, and gets those of its files.
    {
        Campaign old = plain, b = plain;
        hours(old, 5);
        const auto bytes = old.save();
        Campaign had = c;
        check(had.load(bytes) && !had.persons && had.hash() == old.hash(), "a war without commanders opens over one that had them");
        had.setPersons(true);
        check(had.leader(corps) == heinz, "and has the men of its files", name(had, had.leader(corps)));
        hours(b, 24), had = plain, hours(had, 24);
        check(b.hash() == had.hash(), "a war nobody plays is what it was");
    }
    // The last division of a staff is no more: its commander is lost, and nobody else is.
    {
        Campaign b = c;
        const int h = staff(b, "Poland", "Army Łódź"), was = b.leader(h);
        const size_t before = b.events.size();
        for (auto& u : b.units) for (int k = u.hq, n = 0; k >= 0 && n < 8; k = b.hqs[size_t(k)].parent, ++n) if (k == h && !u.gone_()) { u.state = State::Destroyed, u.endHour = b.hour, u.lost = u.men; break; }
        b.careers();
        std::string said;
        for (size_t i = before; i < b.events.size(); ++i) if (b.events[i].what == Event::Person && b.events[i].hq == h) said = b.events[i].text;
        check(was >= 0 && b.vacant(h) && b.officers[size_t(was)].all.gone > 0 && !said.empty(), "an army destroyed: its commander", said);
    }
    // What the dials change, on the same staff at the same hour, the man exchanged: nothing else.
    {
        Campaign b = c;
        const Hq& q = b.hqs[size_t(army)];
        auto as = [&](const char* who) { b = c; for (auto& o : b.officers) if (o.hq == army) o.state = Officer::Free, o.hq = -1; Officer& o = b.officers[size_t(man(b, who))]; o.state = Officer::Serves, o.hq = int16_t(army), o.other = -1, o.unit = -1, b.seat(); };
        as("cdr_ger_guderian");
        const float dares = b.venture(army);
        const int quick = b.paced(q, 24);
        as("cdr_ger_von_kluge");
        const float careful = b.venture(army);
        const int usual = b.paced(b.hqs[size_t(army)], 24);
        check(dares < 1 && careful > 1, "risk: the odds he asks for", std::to_string(dares) + " against " + std::to_string(careful));
        check(quick < usual && usual == 24, "pace: hours to the order", std::to_string(quick) + " against " + std::to_string(usual));
        // Craft: the same courses, weighed by two men.
        hours(c, 40);
        auto weigh = [&](const char* who) { as(who); std::string s; int best = -999; for (auto& o : b.weigh(army)) if ((o.plan == Hq::Trap || o.plan == Hq::Drive) && o.score > best) best = o.score, s = o.name; return std::pair{best, s}; };
        const auto tanks = weigh("cdr_ger_guderian"), other = weigh("cdr_ger_von_schwedler");
        check(tanks.first > other.first, "craft: what an armoured course is worth to him", std::to_string(tanks.first) + " against " + std::to_string(other.first) + ", " + tanks.second);
    }
    // Asks, or goes on: the same attack out of the same front, led by two men, until the way before the fast ones is open.
    {
        double x, y;
        auto cell = [&](double lon, double lat) { map::project(lon, lat, x, y); return plain.ground->cellAt(x, y); };
        for (const char* who : {"cdr_ger_von_reichenau", "cdr_ger_guderian"}) {
            Campaign b = plain;
            b.waits = true, b.setPersons(true);
            if (b.leader(army) != man(b, who)) b.installs(who, army);
            hours(b, 24);
            Directive d;
            d.stance = Stance::Hold, d.against = Nations{id(b, "Poland")}, d.from = cell(17.9, 51.5), d.to = cell(18.6, 50.6);
            for (auto& k : b.stretch(b.player, d)) d.from = k.front(), d.to = k.back();
            b.direct(army, d), b.direct(staff(b, "Germany", "8th Army"), d);
            hours(b, 48);
            d.stance = Stance::Attack, d.objective = cell(21.15, 51.4), d.price = Directive::Steady;
            b.direct(army, d);
            const size_t before = b.events.size();
            std::string asked, acted;
            int i = 0;
            for (; i < 12 * 24 && asked.empty() && acted.empty(); ++i) {
                b.step();
                if (const Hq& q = b.hqs[size_t(army)]; q.phase == Hq::Goes && q.wants != Hq::Nothing) asked = q.said;
                for (size_t k = before; k < b.events.size(); ++k) if (b.events[k].what == Event::Person && b.events[k].hq == army) acted = b.events[k].text;
            }
            const bool his = std::string(who) == "cdr_ger_guderian";
            check(his ? !acted.empty() && asked.empty() : !asked.empty(), his ? "one who goes his own way acts, and reports it" : "one of average obedience asks", (his ? acted : asked) + " (" + std::to_string(i) + " h)");
            if (!his) continue;
            const bool again_ = b.pause(army), halted = again_ || b.pause(army);
            check(halted && b.hqs[size_t(army)].phase == Hq::Halted, "and halts at the second word", again_ ? "at the first" : b.events.back().text);
        }
    }
    // The other start.
    {
        Campaign b = begin("Germany", "1936-01-01");
        b.setPersons(true);
        const int h = staff(b, "Germany", "Group Command 1"), kiev = staff(b, "Soviet Union", "Kiev Military District"), yakir = b.leader(kiev);
        int n = 0;
        for (size_t k = 0; k < b.hqs.size(); ++k) n += b.leader(int(k)) >= 0;
        check(n > 25, "1 January 1936: staffs with a man", std::to_string(n) + (h >= 0 ? ", " + name(b, b.leader(h)) : ""));
        check(b.hash() == [&] { Campaign d = b; d.load(b.save()); return d.hash(); }(), "saved and opened");
        const size_t before = b.events.size();                  // the purge: told as what it was, and on its day whoever plays
        b.hour = calendar::dayOf(1937, 6, 12) * 24 + 9, b.careers();
        check(yakir >= 0 && b.leader(kiev) != yakir && b.officers[size_t(yakir)].state == Officer::Purged && !b.considerPosting(kiev, yakir), "12 June 1937", b.events.size() > before ? b.events[before].text : "nothing said");
    }
    printf(failures ? "%d wrong\n" : "all well\n", failures);
    return failures != 0;
}
