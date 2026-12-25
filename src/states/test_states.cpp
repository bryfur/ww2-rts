// Checks the governments: the worked cases of docs/prewar.md, the same world on any thread and out of a file at any moment, nobody who changes his
// mind when nothing has changed, a leaning that dies when the world has gone another way, and the marks of section 8 over many worlds.
#include "rough.hpp"
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <thread>
using namespace states;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-92s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }
int64_t strong[kPowers] = {}, grows[kPowers] = {};
Rough world(std::shared_ptr<const Data> d, uint64_t seed, int from = 0, int leaning = 100, int player = -1) {
    Rough w;
    w.states.leaning = leaning, w.states.player = player, w.begin(d, from, seed, strong, grows);
    return w;
}
}  // namespace

// What governments have proposed to one another is a part of its own in the campaign's save.
struct Bytes {
    std::vector<uint8_t> all;
    size_t at = 0;
    bool ok = true, reading = false;
    states::Seats powers;
    template <class T> void number(T& v) { auto* p = reinterpret_cast<uint8_t*>(&v); if (!reading) all.insert(all.end(), p, p + sizeof v); else if (at + sizeof v > all.size()) ok = false; else std::copy_n(all.begin() + long(at), sizeof v, p), at += sizeof v; }
};
// out/test_states data/states quick: the rules alone, in seconds. Without "quick" the marks over hundreds of worlds too: minutes, only with the owner's leave.
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);                         // what was found stays readable when it is stopped
    const bool quick = argc > 2 && std::string(argv[2]) == "quick";
    std::string folder = argc > 1 ? argv[1] : "data/states", error;
    auto peace = std::make_shared<Data>(), war = std::make_shared<Data>();
    if (!read(folder, "1936-01-01", *peace, error) || !read(folder, "1939-09-01", *war, error) || !Rough::numbers(folder, *peace, strong, grows, error)) return printf("FAIL  %s\n", error.c_str()), 1;
    std::shared_ptr<const Data> d = peace, d39 = war;
    auto p = [&](const char* id) { return d->power(id); };
    auto q = [&](const char* id) { return d->question(id); };
    {   // Words nobody knows stop the program.
        Facts f;
        check(!parse(*d, "held:rhinland", f, error) && !parse(*d, "war:DE-XX", f, error) && !parse(*d, "chambre", f, error) && !parse(*d, "from:1936-13-01", f, error), "a misspelt fact is refused", 1);
        check(parse(*d, "held:rhineland,!war:DE-FR,season:4-9,lost:PL-40,from:1936-04-01", f, error) && f.size() == 5 && f[1].no, "and a right one is read", double(f.size()));
        int named = 0;
        for (size_t k : d->asked) named += d->questions[k].target >= 0 && d->questions[k].stake[d->questions[k].target] == 0;
        check(!named, "whoever is asked for something has a stake in it: questions where not", named);
        for (auto& s : d->shifts) if (s.power < 0) named += s.about < 0;
        check(!named, "whom an event is about is said", named);
    }
    {   // Whoever goes to war has somebody against him, and just those whom the news names: Italy with France and Britain, or with the one that still fights.
        int both = 0, one = 0, wrong = 0;
        for (const char* me : {"", "IT", "GB"}) for (uint64_t s = 1; s <= 8; ++s) {
            Rough w = world(d39, s, calendar::dayOf(1939, 9, 1), 100, *me ? p(me) : -1);
            while (w.view.day < calendar::dayOf(1940, 12, 1)) {
                bool named[2] = {}, war[2] = {};
                for (auto& a : w.day()) if (a.what == What::War && a.by == p("IT")) {
                    if (a.text.find("France and Britain") != std::string::npos) named[0] = named[1] = true, ++both;
                    else if (a.row < 0 && a.question < 0 && a.about == p("GB") && a.text.find("declare") != std::string::npos) ++one;
                    war[0] |= a.about == p("FR"), war[1] |= a.about == p("GB");
                }
                wrong += (named[0] && !war[0]) || (named[1] && !war[1]) || (war[0] && !war[1] && w.view.side[p("GB")].foes.has(p("DE")));
            }
        }
        check(!wrong && both > 3, "Italy goes to war with those whom it names: worlds with both " + std::to_string(both) + ", with Britain alone " + std::to_string(one) + "; with others than it says", wrong);
    }
    {   // The worked cases of section 5.1, without tempers. The world is made to order; the sums are the rules'.
        struct Case { const char* what; int day; const char* question; const char* who; int deed; bool pressed; int want; std::function<void(Rough&)> make; };
        auto put = [&](Rough& w, const std::vector<Data::Begun>& done) { auto x = std::make_shared<Data>(*d); x->done = done; w.states.begin(x, w.view.day, w.seed), w.data = x; };
        const int march36 = calendar::dayOf(1936, 3, 7), march38 = calendar::dayOf(1938, 3, 12), september = calendar::dayOf(1938, 9, 15), august = calendar::dayOf(1939, 9, 1);
        const std::vector<Data::Begun> to38 = {{"chamber", 57}, {"held:rhineland", march36}, {"rising", 200}, {"legion", 210}, {"axis", 300}, {"purge", 530}};
        std::vector<Data::Begun> toMunich = to38, to39;
        toMunich.push_back({"held:austria", march38});
        for (auto& b : war->done) to39.push_back(b);
        const std::vector<Case> cases = {
            {"France, soldiers in the zone", march36, "rhineland", "FR", 1, false, 40, [&](Rough& w) { put(w, {{"chamber", 57}}); }},
            {"Austria, March 1938, left alone by Italy", march38, "austria", "AT", 2, false, 45, [&](Rough& w) { put(w, to38), w.strength[0] = 59000; }},
            {"Britain, demand for the Sudetenland", september, "sudetenland", "GB", 0, false, 21, [&](Rough& w) { put(w, toMunich), w.strength[0] = 72000, w.strength[size_t(p("FR"))] = 81000, w.strength[size_t(p("CZ"))] = 40000; }},
            {"France, the same, Britain giving way", september, "sudetenland", "FR", 0, false, 46, [&](Rough& w) { put(w, toMunich), w.strength[0] = 72000, w.strength[size_t(p("FR"))] = 81000, w.strength[size_t(p("CZ"))] = 40000; }},
            {"Prague, border land, pressed by its partners", september, "sudetenland", "CZ", 0, true, 50, [&](Rough& w) { put(w, toMunich), w.strength[0] = 72000, w.strength[size_t(p("FR"))] = 81000, w.strength[size_t(p("CZ"))] = 40000; }},
            {"France, attack in spite of an accepted offer", september, "sudetenland", "FR", 3, false, 81, [&](Rough& w) { put(w, toMunich), w.strength[0] = 72000, w.strength[size_t(p("FR"))] = 81000, w.strength[size_t(p("CZ"))] = 40000; }},
            {"Britain, Poland attacked, after Prague and a guarantee", august, "danzig", "GB", 2, false, 126, [&](Rough& w) { put(w, to39), w.strength[0] = 103000, w.strength[size_t(p("FR"))] = 86000; }},
        };
        for (auto& c : cases) {
            Rough w = world(d, 1);
            w.view.day = c.day;
            c.make(w);
            w.show();
            w.states.data = w.data;
            const int firm = w.states.expected(p(c.who), q(c.question), c.deed, c.pressed, w.view);
            check(std::abs(firm - c.want * 10) <= 120, std::string(c.what) + ": points, the design has " + std::to_string(c.want), firm / 10.0);
        }
    }
    {   // Same seed, same world: alone, beside others, and out of a file at every step of a crisis.
        for (int start : {0, 1339}) {
            auto x = start ? d39 : d;
            Rough a = world(x, 7, start);
            std::vector<uint64_t> h;
            for (int i = 0; i < 1500; ++i) a.day(), h.push_back(a.states.hash());
            std::vector<uint64_t> of(6);
            std::vector<std::thread> crew;
            for (size_t t = 0; t < of.size(); ++t) crew.emplace_back([&, t] { Rough b = world(x, 7, start); for (int i = 0; i < 1500; ++i) b.day(); of[t] = b.states.hash(); });
            for (auto& t : crew) t.join();
            check(std::all_of(of.begin(), of.end(), [&](uint64_t v) { return v == h.back(); }), std::string("the same world on six threads, from ") + x->start, 6);
            Rough b = world(x, 7, start);
            int crises = 0;
            bool same = true, refused = true;
            for (int i = 0; i < 1500; ++i) {
                b.day();
                bool open = false;
                for (size_t k = 0; k < x->questions.size(); ++k) open |= b.states.crisis(int(k)).stage >= States::Talks && b.states.crisis(int(k)).stage < States::Settled;
                if (open || i % 50 == 0) { auto bytes = b.states.save(); States s; same &= s.load(bytes, x) && s.save() == bytes; bytes.resize(bytes.size() - 3), refused &= !s.load(bytes, x); Bytes w; b.states.visitDealings(w), w.reading = true, s.visitDealings(w), same &= w.ok && w.at == w.all.size() && s.soundDealings(), b.states = s, ++crises; }
                same &= b.states.hash() == h[size_t(i)];
            }
            check(same && refused, "    and saved and opened again on every day of a crisis: days", crises);
        }
    }
    {   // An order given in the afternoon and a game saved in the evening: next morning it is carried out in the opened one too.
        int ordered = 0, lost = 0;
        for (uint64_t s = 1; s <= 20; ++s) for (const bool march : {true, false}) {
            Rough w = world(d, s, 0, 100, p("DE"));
            const int k = q("sudetenland");
            while (w.view.day < 1300 && w.states.crisis(k).stage != States::Talks) w.day();
            if (w.view.day >= 1300) continue;
            march ? w.states.force(k) : w.states.drop(k);
            States opened;
            if (!opened.load(w.states.save(), d)) { ++lost; continue; }
            View next = w.view;
            ++next.day;
            const auto a = w.states.morning(next), b = opened.morning(next);
            bool same = a.size() == b.size(), there = false;
            for (size_t i = 0; same && i < a.size(); ++i) same = a[i].what == b[i].what && a[i].by == b[i].by && a[i].about == b[i].about && a[i].question == b[i].question && a[i].due == b[i].due && a[i].text == b[i].text;
            for (auto& x : b) there |= x.what == (march ? What::War : What::CallOff);
            ++ordered, lost += !same || !there;
        }
        check(ordered > 20 && !lost, "ordered by day, saved by night, carried out in the morning: orders, " + std::to_string(lost) + " lost", ordered);
    }
    {   // Nothing changes on the map: nobody changes his mind. Twenty days of the same picture in the middle of the talks.
        int moved = 0, looked = 0;
        for (uint64_t s = 1; s <= 40; ++s) {
            Rough w = world(d, s);
            const int k = q("sudetenland");
            while (w.view.day < 1300 && !(w.states.crisis(k).stage == States::Talks && w.states.crisis(k).due - w.view.day == 45)) w.day();
            if (w.view.day >= 1300) continue;
            for (int i = 0; i < 3; ++i) w.day();                // what was still on its way
            uint8_t was[kPowers];
            std::copy(std::begin(w.states.crisis(k).stand), std::end(w.states.crisis(k).stand), was);
            View still = w.view;
            for (int i = 0; i < 4; ++i) { ++still.day; w.states.morning(still); }
            ++looked;
            for (int i = 0; i < kPowers; ++i) moved += w.states.crisis(k).stage == States::Talks && w.states.crisis(k).stand[i] != was[i];
        }
        check(looked > 10 && !moved, "nothing changes, nobody changes his mind: worlds looked at, " + std::to_string(moved) + " minds changed", looked);
    }
    {   // Something to decide in every quarter, for each of the six and from either start: silent, with the books each country really has (data/countries/economies.tsv), and in every world until 1941 ends or his state is beaten.
        const auto list = [&](const Data& x, const char* me, bool books, int start, std::shared_ptr<const Data> other = nullptr) {
            std::map<std::string, int> empty;                   // quarter, in how many of the worlds
            int quarters = 0, papers = 0;
            for (uint64_t s = 1; s <= 3; ++s) {
                Rough w = world(other ? other : start ? d39 : d, s, start, 100, x.power(me));
                std::set<int> had, all;
                std::set<std::string> seen_;
                while (w.view.day < calendar::dayOf(1942, 1, 1) && !w.view.side[x.power(me)].beaten) {
                    w.states.books = books, w.day();
                    const auto t = calendar::dateOf(w.view.day - 1);
                    const int k = t.year * 4 + (t.month - 1) / 3;
                    all.insert(k);
                    if (const auto b = w.states.before(); b.matter >= 0) had.insert(k), seen_.insert("m" + std::to_string(b.matter));
                    for (auto& a : w.states.asks()) had.insert(k), seen_.insert("a" + std::to_string(a.row));
                    for (auto& c : w.states.choices()) had.insert(k), seen_.insert("c" + std::to_string(c.question * 16 + c.kind));
                }
                quarters += int(all.size()), papers += int(seen_.size());
                for (int k : all) if (!had.count(k)) ++empty[std::to_string(k / 4) + "Q" + std::to_string(k % 4 + 1)];
            }
            int n = 0;
            std::string where;
            for (auto& [q, k] : empty) n += k, where += " " + q + (k > 1 ? "x" + std::to_string(k) : "");
            printf("      %s from %s, three worlds: %d papers, %d of %d quarters without one:%s\n", me, x.start.c_str(), papers, n, quarters, where.c_str());
            return me[0] == 'D' ? 0 : n * 100 / std::max(1, quarters);          // Berlin has a paper about its steel each quarter beside these (src/nation/papers.cpp)
        };
        int worst = 0;
        for (const char* me : {"DE", "FR", "GB", "SU", "IT", "ES"}) for (int start : {0, 1339}) if (start || std::string(me) != "ES") worst = std::max(worst, list(start ? *d39 : *d, me, me[0] == 'D' || me[0] == 'F' || (start && me[0] == 'G'), start));
        check(worst <= 35, "quarters in which nothing lies before him, the worst of the six, per cent", worst);
        // And those beyond the chart whose folder has something to say, in a world that has them.
        std::shared_ptr<const Data> far[2];
        for (int k : {0, 1}) { auto x = std::make_shared<Data>(); x->world = true; if (!read(folder, k ? "1939-09-01" : "1936-01-01", *x, error)) return printf("FAIL  %s\n", error.c_str()), 1; far[k] = x; }
        std::set<int> who;
        for (auto& m : far[0]->matters) if (far[0]->far(m.power)) who.insert(m.power);
        worst = 0;
        for (int m : who) for (int k : {0, 1}) worst = std::max(worst, list(*far[k], far[0]->powers[size_t(m)].id.c_str(), true, k ? 1339 : 0, far[k]));
        check(worst <= 35, "    and of those beyond the chart, " + std::to_string(who.size()), worst);
    }
    {   // A demand on the player's own country: silence is what his government would say, a refusal is never an agreement, and whoever gives way has no war over it.
        const std::pair<const char*, const char*> asked_[] = {{"CZ", "sudetenland"}, {"PL", "danzig"}, {"AT", "austria"}, {"RO", "bessarabia"}, {"FI", "karelia"}, {"EE", "estonia"}, {"DK", "on:DK"}};
        int asked = 0, silent = 0, wrong = 0, runs = 0, fought = 0, dropped = 0, gave = 0;
        for (auto [me, id] : asked_) for (uint64_t s = 1; s <= 8; ++s) {
            const int who = p(me), k = q(id);
            const bool late = std::string(id) == "bessarabia" || std::string(id) == "karelia" || std::string(id) == "estonia" || id[0] == 'o';
            auto run = [&](int player, int answer, int& papers) {       // how the first round of it ends: the stage, 100 more after a shot
                Rough w = world(late ? d39 : d, s, late ? calendar::dayOf(1939, 9, 1) : 0, 100, player);
                bool begun = false;
                while (w.view.day < calendar::dayOf(1941, 6, 1)) {
                    for (auto& c : w.states.choices()) if (c.kind == States::Choice::Answer && c.question == k) if (++papers, answer >= 0) w.states.order(k, c.kind, answer);
                    if (answer >= 0) for (auto& c : w.states.choices()) wrong += c.kind == States::Choice::Answer && c.question == k;       // answered, and off his desk
                    w.day();
                    const auto& c = w.states.crisis(k);
                    begun |= c.stage >= States::Talks && c.stage < States::Settled;
                    if (c.stage == States::Fighting) return 100;
                    if (begun && c.stage >= States::Settled) return int(c.stage);
                }
                return -1;
            };
            int none = 0, papers = 0, more = 0;
            const int alone = run(-1, -1, none);
            if (alone < 0) continue;
            const int quiet = run(who, -1, papers), no = run(who, 1, more), yes = run(who, 0, more);
            if (!papers) continue;                              // attacked at once, by one it would have fought anyway
            ++runs, asked += papers, silent += quiet == alone, wrong += none;
            fought += no == 100, dropped += no == int(States::Dropped), gave += yes != 100;
            wrong += no == int(States::Settled);
            if (no != 100 && no != int(States::Dropped)) printf("      %s, seed %d: refused, and stage %d (alone %d)\n", id, int(s), no, alone);
            if (yes == 100) printf("      %s, seed %d: gave way, and there is war\n", id, int(s));
        }
        check(runs > 20 && silent * 10 >= runs * 9 && !wrong && fought > 3 && gave * 10 >= runs * 9, "a demand on the player's own country, worlds: " + std::to_string(runs) + "; silent, the same as without him " + std::to_string(silent) + "; refused, war " + std::to_string(fought) + ", the claim dropped " + std::to_string(dropped) + "; given way, no war " + std::to_string(gave), wrong);
    }
    {   // Who gives land away without a fight may be gone, and who follows is data (leaders.tsv): the day is told once, and never before the land is signed away.
        int gave = 0, gone = 0, told = 0, wrong = 0;
        const int ro = p("RO");
        for (uint64_t s = 1; s <= 40; ++s) {
            Rough w = world(d39, s, calendar::dayOf(1939, 9, 1), 100, ro);
            bool both = false, fell = false;
            while (w.view.day < calendar::dayOf(1941, 4, 1)) {
                for (auto& c : w.states.choices()) if (c.kind == States::Choice::Answer) w.states.order(c.question, c.kind, false);
                w.day();
                const auto &a = w.states.crisis(q("bessarabia")), &b = w.states.crisis(q("transylvania"));
                both |= a.stage == States::Settled && b.stage == States::Settled && !a.fought && !b.fought && w.view.day - std::max(a.moved, b.moved) > 15;
                if (!w.states.succession(ro).empty()) ++told, fell = true;
                wrong += fell != (w.states.successor(ro) != nullptr) || (fell && w.states.leader(ro).find("Antonescu") == std::string::npos);
            }
            gave += both, gone += fell;
        }
        check(gave > 5 && gone >= gave / 2 && gone <= gave && told == gone && !wrong, "Romania gives up Bessarabia and Transylvania without a fight, worlds: " + std::to_string(gave) + "; the king is gone in " + std::to_string(gone) + ", told " + std::to_string(told), wrong);
    }
    if (quick) return printf("%s\n", failures ? "FAILED" : "all right, the marks over many worlds not looked at"), failures != 0;
    {   // The leaning dies when the world has gone another way: an agreement kept and no new claim, and Britain does not bind itself to Poland.
        int bound = 0, kept = 0;
        for (uint64_t s = 1; s <= 200; ++s) {
            Rough w = world(d, s, 0, 100, p("DE"));
            const int until = calendar::dayOf(1939, 6, 30);
            while (w.view.day < until) for (auto& a : w.day()) if (a.what == What::Ask) { const std::string& id = d->acts[size_t(a.row)].id; if (id == "prague" || id == "danzig" || id == "memel") w.states.answer(a.row, Reply::No); }
            if (w.states.crisis(q("sudetenland")).stage != States::Settled) continue;
            ++kept, bound += w.states.since("guarantee") >= 0;
        }
        check(kept > 60 && bound * 100 < kept * 25, "an agreement kept and no new claim: a British guarantee to Poland by June 1939, per cent of " + std::to_string(kept), 100.0 * bound / std::max(1, kept));
    }
    {   // His own state's steps in a crisis are the player's: what he orders is done, whatever the Chancellery would do. Before he asks for anything his missions tell him what to expect.
        int seen[3] = {}, wrong = 0, lone = 0;
        for (uint64_t s = 1; s <= 150; ++s) for (const bool force : {false, true}) {
            Rough w = world(d, s, 0, 100, p("DE"));
            std::vector<std::pair<States::Choice, uint8_t>> given;     // and the stage it was given at
            while (w.view.day < calendar::dayOf(1940, 1, 1)) {
                for (auto& c : w.states.choices()) if (c.kind <= States::Choice::Back) w.states.order(c.question, c.kind, force), ++seen[c.kind], given.push_back({c, w.states.crisis(c.question).stage});
                for (auto& c : w.states.choices()) wrong += c.kind <= States::Choice::Back;    // answered, and off his desk
                w.day();
                std::erase_if(given, [&](auto& g) {             // carried out on its day, not before
                    const auto now = w.states.crisis(g.first.question).stage;
                    const int left = g.first.due - (w.view.day - 1);
                    if (now == g.second && left > 0) return false;
                    const bool went = g.first.kind == States::Choice::Back ? now != States::Dropped : now == States::Marched || now == States::Fighting;
                    // The other side may give way before the day; then there is nothing left to order.
                    if (now == States::Agreed || now == States::Conference || (g.first.kind == States::Choice::Day && left > 0)) return true;
                    ++lone, wrong += went != force;
                    return true;
                });
            }
        }
        check(seen[0] > 100 && seen[1] > 20 && seen[2] > 0 && lone > 50 && !wrong, "steps of his own state ordered by the player (day set " + std::to_string(seen[0]) + ", conference " + std::to_string(seen[1]) + ", ultimatum " + std::to_string(seen[2]) + " days open): done otherwise", wrong);
        Rough w = world(d, 5, 0, 100, p("DE"));
        while (w.view.day < calendar::dayOf(1938, 4, 1)) w.day();
        for (const char* x : {"CZ", "FR", "GB", "SU"}) for (const bool force : {false, true}) printf("      %s\n", w.states.forecast(p(x), q("sudetenland"), force).text.c_str());
    }
    {   // Letting a claim rest is one thing, by whichever door: the reservists go home, the others remember it, and it comes back after some months.
        int let = 0, home = 0, wrong = 0;
        for (uint64_t s = 1; s <= 80; ++s) {
            Rough w = world(d, s, 0, 100, p("DE"));
            const int k = q("sudetenland");
            while (w.view.day < calendar::dayOf(1940, 1, 1) && !(w.states.crisis(k).stage == States::Talks && w.states.crisis(k).called)) w.day();
            if (w.view.day >= calendar::dayOf(1940, 1, 1)) continue;
            const int before = w.states.alarm(p("FR"), p("DE"));
            uint32_t up = 1u << p("DE"), down = 0;
            for (int i = 0; i < int(d->powers.size()); ++i) if (w.states.crisis(k).did[i] >= 2) up |= 1u << i;
            w.states.drop(k), ++let;
            wrong += w.states.alarm(p("FR"), p("DE")) != before + 20 || w.states.crisis(k).stage != States::Dropped || w.states.crisis(k).from < w.view.day + 118 || w.states.crisis(k).from > w.view.day + 270;
            for (auto& a : w.day()) if (a.what == What::StandDown) down |= 1u << a.by;
            home += down == up;
        }
        check(let > 30 && home == let && !wrong, "a claim let go by the player with reservists called up, everybody sends them home: worlds of " + std::to_string(let), home);
    }
    {   // Whoever has laid down his arms asks for nothing more, and a peace over a province ends that war.
        int late = 0, peaces = 0, on = 0;
        for (uint64_t s = 1; s <= 60; ++s) {
            Rough w = world(d39, s, calendar::dayOf(1939, 9, 1), 100, p("DE"));
            Bits gone;
            while (w.view.day < calendar::dayOf(1941, 6, 1)) for (auto& a : w.day()) {
                if (a.what == What::LayDown || a.what == What::Truce) gone.add(a.by);
                if (a.what == What::Plea) late += gone.has(a.by);
                if (a.what == What::Settle && a.about >= 0 && w.states.crisis(a.question).fought && w.states.crisis(a.question).stage == States::Settled) ++peaces, on += w.view.side[a.by].foes.has(a.about);
            }
        }
        check(peaces > 3 && !on && !late, "peaces over a province " + std::to_string(peaces) + ", after which they fight on or the beaten ask again", on + late);
    }
    {   // A player who leads one of those who gave their word: silence is what his government would have done, on its day; he can put it off once, or stay out.
        const int day0 = calendar::dayOf(1939, 9, 1);
        for (const char* me : {"FR", "GB"}) {
            const int who = p(me), other = p(me[0] == 'F' ? "GB" : "FR");
            int same = 0, asked = 0, later = 0, out = 0, alone = 0, runs = 0;
            auto when = [&](uint64_t s, int player, int answer, bool& other_) {
                Rough w = world(d39, s, day0, 100, player);
                int at = -1;
                while (w.view.day < day0 + 40) {
                    for (auto& c : w.states.choices()) if (c.kind == States::Choice::Stand) {
                        ++asked;
                        if (answer == 1) w.states.wait(c.question);
                        if (answer == 2) w.states.order(c.question, c.kind, false);
                    }
                    for (auto& x : w.day()) if (x.what == What::War && x.by == who && x.about == p("DE")) at = w.view.day - 1;
                }
                other_ = w.view.side[other].foes.has(p("DE"));
                return at;
            };
            for (uint64_t s = 1; s <= 40; ++s) {
                bool with = false, now = false;
                const int by_itself = when(s, -1, 0, with);
                if (by_itself < 0) continue;
                ++runs, asked = 0;
                same += when(s, who, 0, now) == by_itself && asked > 0;
                later += when(s, who, 1, now) == by_itself + 3;
                out += when(s, who, 2, now) < 0, alone += now;
            }
            check(runs > 30 && same == runs && later == runs && out == runs, std::string("a player for ") + me + " in 1939: war on its government's day if he is silent, three days later if he waits (" + std::to_string(later) + "), none if he stays out (" + std::to_string(out) + "; the other fights all the same in " + std::to_string(alone) + "): worlds of " + std::to_string(runs), same);
        }
    }
    {   // The steps before war in a crisis of others are his too: calling men up, and the conference. Silent, much the same Europe comes of it; refused, it does not happen.
        for (const char* me : {"FR", "GB"}) {
            const int who = p(me);
            int asked[2] = {}, wrong = 0, settled[2] = {}, hosted[2] = {}, war[2] = {};
            for (uint64_t s = 1; s <= 150; ++s) for (int led = 0; led < 3; ++led) {                // nobody, silent, refusing
                Rough w = world(d, s, 0, 100, led ? who : -1);
                bool table = false;
                while (w.view.day < calendar::dayOf(1940, 1, 1)) {
                    if (led) for (auto& c : w.states.choices()) if (c.kind == States::Choice::Raise || c.kind == States::Choice::Host) {
                        ++asked[c.kind == States::Choice::Host];
                        if (led == 2) w.states.order(c.question, c.kind, false);
                    }
                    for (auto& a : w.day()) {
                        if (a.what == What::Confer && a.by == who) table = true, wrong += led == 2;
                        if (led == 2 && a.by == who && (a.what == What::Partial || a.what == What::General) && a.question >= 0) wrong += w.states.crisis(a.question).stage < States::Fighting;
                    }
                }
                if (led < 2) settled[led] += w.states.crisis(q("sudetenland")).stage == States::Settled, hosted[led] += table, war[led] += w.view.side[who].foes.has(p("DE"));
            }
            printf("      %s: asked to call men up %d times, to call a conference %d; nobody leads it / a silent player, of 150: border lands settled %d / %d, its conference %d / %d, at war with Germany by 1940 %d / %d\n", me, asked[0], asked[1], settled[0], settled[1], hosted[0], hosted[1], war[0], war[1]);
            check(asked[0] > 50 && (me[0] == 'F' || asked[1] > 20) && !wrong && std::abs(settled[0] - settled[1]) < 15 && std::abs(hosted[0] - hosted[1]) < 15 && std::abs(war[0] - war[1]) < 15, std::string("the steps before war of a player who leads ") + me + ": refused, and done all the same", wrong);
        }
    }
    {   // Of his own accord: an act he takes up is done on its day and not again; and an army called up over the border lands is seen in Berlin.
        int begun = 0, done = 0, twice = 0, crimes = 0, march[2] = {}, cases = 0, fought = 0, dropped = 0;
        for (uint64_t s = 1; s <= 60; ++s) {
            Rough w = world(d, s, 0, 100, p("SU"));
            while (w.view.day < calendar::dayOf(1939, 1, 1)) {
                w.day();
                if (w.view.day % 60) continue;
                const auto l = w.states.may();
                for (int r : l) crimes += d->acts[size_t(r)].told;
                if (l.empty()) continue;
                const int r = l[size_t(s) % l.size()], days = w.states.leadOf(r);
                const bool ok = w.states.undertake(r), again = w.states.undertake(r);
                begun += ok, twice += again;
                bool told = false;
                for (int k = 0; k <= days; ++k) for (auto& a : w.day()) told |= a.row == r;
                done += told;
            }
        }
        check(begun > 40 && done >= begun * 9 / 10 && !twice && !crimes, "acts a player takes up himself: " + std::to_string(begun) + ", done on their day " + std::to_string(done) + ", begun twice or a crime among them", twice + crimes);
        for (uint64_t s = 1; s <= 200; ++s) {
            const int k = q("sudetenland");
            bool both = true;
            int went[2] = {}, shot = 0, let = 0;
            for (int firm = 0; firm < 2; ++firm) {
                Rough w = world(d, s, 0, 100, p("FR"));
                while (w.view.day < calendar::dayOf(1940, 1, 1) && w.states.crisis(k).stage != States::Talks) w.day();
                if (w.view.day >= calendar::dayOf(1940, 1, 1)) { both = false; break; }
                if (firm) for (int i = 0; i < 40 && !w.states.step(k, 4) && w.states.crisis(k).stage < States::Agreed; ++i) w.day();
                for (int i = 0; i < 200 && w.states.crisis(k).stage < States::Fighting; ++i) w.day();
                if (firm) shot = w.states.crisis(k).stage == States::Fighting, let = w.states.crisis(k).stage == States::Dropped;
                went[firm] = w.states.crisis(k).stage == States::Settled || w.states.crisis(k).stage == States::Taken;
            }
            if (both) ++cases, fought += shot, dropped += let, march[0] += went[0], march[1] += went[1];
        }
        check(cases > 100 && march[1] < march[0] * 8 / 10, "the border lands given up of " + std::to_string(cases) + ": " + std::to_string(march[0]) + " with a silent player for France, and if he mobilises as soon as they are asked for (then war " + std::to_string(fought) + ", the claim let go " + std::to_string(dropped) + ")", march[1]);
    }
    {   // His own government would ask the enemy for terms: silent, as without him; if he fights on, France goes on until it has no army.
        int unled = 0, silent = 0, on = 0, asked = 0;
        for (uint64_t s = 1; s <= 60; ++s) for (int led = 0; led < 3; ++led) {
            Rough w = world(d39, s, calendar::dayOf(1939, 9, 1), 100, led ? p("FR") : -1);
            bool truce = false;
            while (w.view.day < calendar::dayOf(1941, 1, 1)) {
                for (auto& c : w.states.choices()) if (c.kind == States::Choice::Sue) { ++asked; if (led == 2) w.states.order(c.question, c.kind, false); }
                for (auto& a : w.day()) truce |= a.what == What::Truce && a.by == p("FR");
            }
            (led == 0 ? unled : led == 1 ? silent : on) += truce;
        }
        check(unled > 30 && std::abs(unled - silent) < 8 && !on && asked, "an armistice with France by the end of 1940, of 60: nobody leads it " + std::to_string(unled) + ", a silent player " + std::to_string(silent) + ", one who fights on", on);
    }
    {   // The questions of the quarter. Silence is the world as it is reckoned; every other answer makes another one, and it can be seen within thirty days in what governments reckon with
        // or in a dial of the economy; within the years, for those without a dial, in what becomes of Europe.
        for (size_t p1 = 0; p1 < d->powers.size(); ++p1) {
            int all = 0, dead = 0, asked = 0, longest = 0;
            for (size_t m = 0; m < d->matters.size(); ++m) if (d->matters[m].power == int(p1)) for (size_t a = 0; a < d->matters[m].answers.size(); ++a) {
                if (d->matters[m].answers[a].effects.empty()) continue;
                bool differs = false, came = false;
                for (uint64_t s = 1; s <= 12 && !differs; ++s) {
                    const bool war = d->matters[m].from >= calendar::dayOf(1939, 7, 1);
                    Rough w = war ? world(d39, s, calendar::dayOf(1939, 9, 1), 100, int(p1)) : world(d, s, 0, 100, int(p1));
                    Rough o = w;
                    size_t mine = m;                            // the same question in the other start's list
                    if (war) for (mine = 0; mine < d39->matters.size() && d39->matters[mine].id != d->matters[m].id;) ++mine;
                    int left = -1;
                    bool dial = false;
                    while (w.view.day < calendar::dayOf(1941, 1, 1) && left != 0) {
                        w.states.books = o.states.books = true;
                        if (w.states.before().matter == int(mine)) came = true, left = 31 + 91 * [&] { int n = 0; for (auto& e : d->matters[m].answers[a].effects) n = std::max(n, e.in); return n; }(), w.states.settle(int(mine), int(a)), o.states.settle(int(mine), d->matters[m].star);
                        for (auto& x : w.day()) dial |= x.what == What::Decree;
                        o.day(), left -= left > 0;
                    }
                    bool other = dial || w.states.will(int(p1)) != o.states.will(int(p1));
                    for (int x = 0; x < int(d->powers.size()); ++x) {
                        other |= w.states.pace(x) != o.states.pace(x);
                        for (int y = 0; y < int(d->powers.size()); ++y) other |= w.states.alarm(x, y) != o.states.alarm(x, y) || w.states.pledged(x, y, -1) != o.states.pledged(x, y, -1);
                    }
                    for (size_t r = 0; r < d->acts.size(); ++r) if (d->acts[r].what == Row::Choose && left == 0) for (int f : w.states.offers(int(r))) other |= w.states.pointsOf(f) != o.states.pointsOf(f);
                    differs = came && other;
                }
                ++all, dead += !differs;
                if (!differs) printf("      %s, answer %zu: %s\n", d->matters[m].id.c_str(), a + 1, came ? "changes nothing" : "was never asked in twelve worlds");
            }
            if (!all) continue;
            for (uint64_t s = 1; s <= 8; ++s) {
                Rough w = world(d, s, 0, 100, int(p1));
                int last = w.view.day, had = -1;
                while (w.view.day < calendar::dayOf(1939, 9, 1) && !w.view.side[p1].foes) {
                    w.states.books = true, w.day();
                    const bool lies = w.states.before().matter >= 0 || !w.states.asks().empty() || !w.states.choices().empty();
                    if (lies && had != 1) ++asked, longest = std::max(longest, w.view.day - last);
                    if (lies) last = w.view.day;
                    had = lies;
                }
            }
            check(!dead, "answers of " + d->powers[p1].name + " to the questions of the quarter: " + std::to_string(all) + "; without effect", dead);
            printf("      with books from 1936 on, eight worlds until war or September 1939: %.1f papers in each, the longest time without one %d days\n", asked / 8.0, longest);
        }
    }
    {   // He says no, and it stays no (FINDINGS2, 1 to 4 and 6).
        int marches = 0, demands = 0, asked = 0, again = 0, called = 0, invited = 0, sat = 0, held = 0, late = 0;
        for (uint64_t s = 1; s <= 400; ++s) {
            Rough w = world(d, s, 0, 100, p("FR"));             // France, 1936 to 1939: every mobilisation refused
            std::set<int> no;
            while (w.view.day < calendar::dayOf(1939, 9, 1)) {
                for (auto& c : w.states.choices()) if (c.kind == States::Choice::Raise) { again += no.count(c.question); if (c.rung >= 4) { w.states.order(c.question, c.kind, false), no.insert(c.question), ++asked, marches += w.states.crisis(c.question).stage == States::Marched; } }
                for (auto& a : w.day()) if (a.by == p("FR") && a.question >= 0 && no.count(a.question) && w.states.crisis(a.question).stage < States::Fighting) demands += a.what == What::Refuse, called += a.what == What::Partial || a.what == What::General;
                std::erase_if(no, [&](int k) { const auto st = w.states.crisis(k).stage; return st < States::Talks || st >= States::Fighting; });
            }
        }
        check(asked > 20 && marches > 5 && !demands && !again && !called, "France refuses to mobilise " + std::to_string(asked) + " times, " + std::to_string(marches) + " of them against a march: demands to go back, asked again, called up", demands + again + called);
        for (uint64_t s = 1; s <= 120; ++s) {
            Rough w = world(d, s, 0, 100, p("GB"));             // Britain invites, and mobilises the same day
            while (w.view.day < calendar::dayOf(1939, 9, 1) && invited == sat) {
                bool now = false;
                for (auto& c : w.states.choices()) if (c.kind == States::Choice::Host && !now) now = true, w.states.order(c.question, c.kind, true), w.states.step(c.question, 4);
                if (!now) { w.day(); continue; }
                ++invited;
                for (int i = 0; i < 2 && invited != sat; ++i) for (auto& a : w.day()) sat += a.what == What::Confer && a.by == p("GB");
                break;
            }
        }
        check(invited > 20 && sat == invited, "invitations signed on a day of mobilisation: " + std::to_string(invited) + ", sent", sat);
        for (uint64_t s = 1; s <= 60; ++s) {
            Rough w = world(d, s, 0, 100, p("SU"));             // an act refused, and taken up by himself a week later
            while (w.view.day < calendar::dayOf(1939, 1, 1) && w.states.asks().empty()) w.day();
            if (w.states.asks().empty()) continue;
            const int r = w.states.asks()[0].row;
            w.states.answer(r, Reply::No);
            for (int i = 0; i < 7; ++i) w.day();
            if (!w.states.undertake(r)) continue;
            ++held;
            bool done = false;
            for (int i = 0; i <= w.states.leadOf(r); ++i) for (auto& a : w.day()) done |= a.row == r;
            late += !done;
        }
        check(held > 20 && !late, "acts refused and then taken up by himself: " + std::to_string(held) + ", not done on their day", late);
        Rough w = world(d39, 1, calendar::dayOf(1939, 9, 1));
        check(w.states.pledged(p("FR"), p("PL"), p("DE")) >= 20 && w.states.pledged(p("GB"), p("PL"), p("DE")) >= 20 && !w.states.pledged(p("FR"), p("PL"), p("SU")) && !w.states.pledged(p("GB"), p("PL"), p("SU")), "the word to Poland holds against Germany, not against the Soviet Union", w.states.pledged(p("GB"), p("PL"), p("SU")));
    }
    {   // Acts only a player takes up: no government comes to them by itself, each makes another world, and there is something to take up in a quiet year.
        int all = 0, dead = 0, alone = 0, quarters = 0, bare = 0;
        for (uint64_t s = 1; s <= 40; ++s) { Rough w = world(d, s); while (w.view.day < calendar::dayOf(1940, 1, 1)) for (auto& a : w.day()) alone += a.row >= 0 && d->acts[size_t(a.row)].own; }
        for (size_t r = 0; r < d->acts.size(); ++r) if (d->acts[r].own && d->acts[r].step < 0) {
            const int who = d->acts[r].power;
            bool differs = false;
            for (uint64_t s = 1; s <= 12 && !differs; ++s) {
                Rough w = world(d, s, 0, 100, who), o = w;
                bool begun = false, dial = false;
                for (int left = -1; w.view.day < calendar::dayOf(1939, 9, 1) && left != 0; left -= left > 0) {
                    w.states.books = o.states.books = true;
                    const auto l = w.states.may();
                    if (!begun && std::find(l.begin(), l.end(), int(r)) != l.end()) begun = w.states.undertake(int(r)), left = w.states.leadOf(int(r)) + 30;
                    for (auto& x : w.day()) dial |= x.what == What::Decree;
                    o.day();
                }
                differs = dial;
                for (int x = 0; x < int(d->powers.size()); ++x) {
                    differs |= w.states.pace(x) != o.states.pace(x);
                    for (int y = 0; y < int(d->powers.size()); ++y) differs |= w.states.alarm(x, y) != o.states.alarm(x, y) || w.states.pledged(x, y, p("DE")) != o.states.pledged(x, y, p("DE"));
                }
                differs &= begun;
            }
            ++all, dead += !differs;
            if (!differs) printf("      %s changes nothing\n", d->acts[r].id.c_str());
        }
        for (uint64_t s = 1; s <= 20; ++s) {
            Rough w = world(d, s, 0, 100, p("FR"));
            while (w.view.day < calendar::dayOf(1938, 1, 1)) {
                w.states.books = true, w.day();
                const auto t = calendar::dateOf(w.view.day);
                if (t.year == 1937 && t.day == 15 && t.month % 3 == 2) ++quarters, bare += w.states.may().empty();
            }
        }
        check(all > 5 && !dead && !alone && !bare, "acts only a player takes up: " + std::to_string(all) + "; without effect, done by a government, quarters of 1937 in which France has none (of " + std::to_string(quarters) + ")", dead + alone + bare);
    }
    {   // Every answer of every question can be saved and opened the moment it is signed; and what it does goes the way the paper says, against the same world with silence.
        int signed_ = 0, lost = 0, wrong = 0, looked = 0;
        for (size_t m = 0; m < d->matters.size(); ++m) for (int a = -1; a < int(d->matters[m].answers.size()); ++a) for (uint64_t s = 1, came = 0; s <= 6 && !came; ++s) {
            const bool war = d->matters[m].from >= calendar::dayOf(1939, 7, 1);
            const auto& data = war ? d39 : d;
            size_t mine = 0;
            while (mine < data->matters.size() && data->matters[mine].id != d->matters[m].id) ++mine;
            Rough w = world(data, s, war ? calendar::dayOf(1939, 9, 1) : 0, 100, d->matters[m].power), o = w;
            while (w.view.day < calendar::dayOf(1940, 6, 1) && w.states.before().matter != int(mine)) w.states.books = o.states.books = true, w.day(), o.day();
            if (w.states.before().matter != int(mine)) continue;
            came = 1, ++signed_;
            w.states.settle(int(mine), a), o.states.settle(int(mine), data->matters[mine].star);
            const auto bytes = w.states.save();
            States again;
            lost += !again.load(bytes, data) || again.hash() != w.states.hash();
            if (a < 0) continue;
            std::vector<Effect> sent;
            int most = 0;
            for (auto& e : data->matters[mine].answers[size_t(a)].effects) most = std::max(most, e.in);
            for (int i = 0; i < 2 + most * 91; ++i) {
                w.states.books = o.states.books = true, o.day();
                for (auto& x : w.day()) if (x.what == What::Decree) { Effect e; e.kind = Effect::Dial, e.key = x.text, e.value = x.row; sent.push_back(e); }
            }
            for (auto& e : data->matters[mine].answers[size_t(a)].effects) {
                ++looked;
                bool good = true;
                if (e.kind == Effect::Pace) good = w.states.more(e.a) - o.states.more(e.a) == e.value;
                if (e.kind == Effect::Word) good = w.states.pledged(e.a == d->matters[m].power ? 0 : d->matters[m].power, e.a, e.against) >= e.value;
                if (e.kind == Effect::Will) good = (w.states.will(d->matters[m].power) - o.states.will(d->matters[m].power)) * e.value > 0;
                if (e.kind == Effect::Alarm) good = (w.states.alarm(e.a, d->matters[m].power) - o.states.alarm(e.a, d->matters[m].power)) * e.value > 0;
                if (e.kind == Effect::Offer) for (size_t k = 0; k < data->offers.size(); ++k) if (data->offers[k].id == data->offers[size_t(e.a)].id) good &= w.states.pointsOf(int(k)) - o.states.pointsOf(int(k)) == e.value;
                if (e.kind == Effect::Dial) good = std::any_of(sent.begin(), sent.end(), [&](auto& x) { return x.key == e.key && x.value == e.value; });
                wrong += !good;
                if (!good) printf("      %s, answer %d: an effect that goes another way or nowhere\n", d->matters[m].id.c_str(), a + 1);
            }
        }
        check(signed_ > 30 && !lost && !wrong, "answers saved and opened right after they were signed: " + std::to_string(signed_) + "; effects looked at " + std::to_string(looked) + ", lost or going another way than the paper says", lost + wrong);
        // A word broken is gone, also one that was given louder than the treaty (50); what is put off comes back on its day (52); what is dated comes on it (54).
        int broken = 0, held = 0, off = 0, back = 0, late = 0;
        const int fr = p("FR"), cz = p("CZ");
        for (uint64_t s = 1; s <= 120; ++s) {
            Rough w = world(d, s, 0, 100, fr);
            bool said = false, given = false;
            int due = -1, row_ = -1;
            while (w.view.day < calendar::dayOf(1940, 1, 1)) {
                w.states.books = true;
                if (const auto b = w.states.before(); b.matter >= 0 && d->matters[size_t(b.matter)].topic == "What the word to Prague is worth") w.states.settle(b.matter, 0), said = true;
                if (due < 0) for (auto& a : w.states.asks()) { row_ = a.row, due = w.view.day - 1 + 60, w.states.answer(a.row, Reply::Later, 60), ++off; break; }
                for (auto& a : w.day()) { if (d->acts.size() && a.row >= 0 && d->acts[size_t(a.row)].id == "ethiopia") late += w.view.day - 1 != calendar::dayOf(1936, 5, 5); if (a.what == What::Settle && a.question == q("sudetenland")) given = said; }
                if (due >= 0 && w.view.day - 1 == due) { bool there = false; for (auto& a : w.states.asks()) there |= a.row == row_; back += there || !w.states.holds(d->acts[size_t(row_)].needs); }
                if (given && w.states.crisis(q("sudetenland")).did[fr] < 4) { ++broken, held += w.states.pledged(fr, cz, p("DE")) > 0; given = said = false; }
            }
        }
        check(broken > 20 && !held && off > 60 && back == off && !late, "words to Prague broken " + std::to_string(broken) + ", still counted " + std::to_string(held) + "; acts put off " + std::to_string(off) + ", back on their day " + std::to_string(back) + "; dated, and on another day", late);
    }
    {   // The marks of section 8. Ranges are set around history and are never a target for one world.
        constexpr int kRuns = 400;
        struct Marks { bool zone = false, france = false, austria = false, border = false, czech = false, pact = false, chose = false; int west = -1; bool poland = false; };
        std::vector<Marks> m(kRuns);
        std::vector<std::thread> crew;
        std::atomic<int> next{0};
        for (int t = 0; t < 5; ++t) crew.emplace_back([&] {
            for (int i; (i = next++) < kRuns;) {
                Rough w = world(d, uint64_t(1000 + i));
                Marks& x = m[size_t(i)];
                const int de = p("DE"), fr = p("FR"), gb = p("GB"), cz = p("CZ"), pl = p("PL");
                while (w.view.day < calendar::dayOf(1942, 1, 1)) {
                    const int today = w.view.day;
                    for (auto& a : w.day()) {
                        if (a.what == What::Settle && a.question == q("rhineland")) x.zone = true;
                        if (a.what == What::General && a.by == fr && a.question == q("rhineland")) x.france = true;
                        if (a.what == What::Settle && a.question == q("austria") && today < calendar::dayOf(1939, 1, 1)) x.austria = true;
                        if (a.what == What::Settle && a.question == q("sudetenland") && w.states.crisis(a.question).stage == States::Settled) x.border = true;
                        if (a.what == What::War && a.by == de && a.about == cz) x.czech = true;
                        if (a.what == What::War && a.by == de && a.about == pl && x.west < 0) x.poland = true;
                        if (a.what == What::War && x.west < 0 && ((a.about == de && (a.by == fr || a.by == gb)) || (a.by == de && (a.about == fr || a.about == gb)))) x.west = today, x.poland = a.question == q("danzig") || a.question == q("on:PL");
                    }
                }
                x.pact = w.states.since("pactberlin") >= 0, x.chose = w.states.since("moscow") >= 0 || w.states.since("moscow2") >= 0;
            }
        });
        for (auto& t : crew) t.join();
        auto share = [&](auto f) { int n = 0; for (auto& x : m) n += f(x); return 100.0 * n / kRuns; };
        auto mark = [&](const char* what, double got, double lo, double hi) { char s[120]; snprintf(s, sizeof s, "%s, %% (%.0f to %.0f)", what, lo, hi); check(got >= lo && got <= hi, s, got); };
        auto between = [&](int a, int b) { return share([&](const Marks& x) { return x.west >= a && x.west < b; }); };
        mark("the Rhineland entered and kept", share([](auto& x) { return x.zone; }), 88, 100);
        mark("France mobilises over it", share([](auto& x) { return x.france; }), 1, 8);
        mark("Austria annexed by the end of 1938", share([](auto& x) { return x.austria; }), 80, 97);
        mark("the Czech border land by settlement", share([](auto& x) { return x.border; }), 60, 80);
        mark("war over Czechoslovakia, with or without the West", share([](auto& x) { return x.czech; }), 12, 28);
        mark("the first war with a Western power is over Poland", share([](auto& x) { return x.west >= 0 && x.poland; }), 55, 75);
        mark("and begins between April 1939 and May 1940", between(calendar::dayOf(1939, 4, 1), calendar::dayOf(1940, 6, 1)), 50, 70);
        const double pact = share([](auto& x) { return x.pact; }) / std::max(1.0, share([](auto& x) { return x.chose; })) * 100;
        mark("a pact between Moscow and Berlin, where Moscow has chosen", pact, 55, 75);
        mark("war with a Western power before 1939", between(0, calendar::dayOf(1939, 1, 1)), 4, 15);
        mark("none by the end of 1941", share([](auto& x) { return x.west < 0; }), 4, 14);
    }
    {   // No hidden script: without the leaning and with the same aims, later perhaps, but every event keeps its likeliest outcome.
        int austria = 0, border = 0, force = 0, poland = 0, other = 0, none = 0;
        for (int i = 0; i < 200; ++i) {
            Rough w = world(d, uint64_t(5000 + i), 0, 0);
            std::string over;
            while (w.view.day < calendar::dayOf(1942, 1, 1)) for (auto& a : w.day()) {
                if (a.what == What::War && a.by == p("DE") && a.about == p("CZ")) ++force;
                if (a.what == What::War && over.empty() && a.question >= 0 && (a.about == p("DE")) && (a.by == p("FR") || a.by == p("GB"))) over = d->questions[size_t(a.question)].id;
            }
            const auto stage = [&](const char* id) { return w.states.crisis(q(id)).stage; };
            austria += stage("austria") == States::Taken, border += stage("sudetenland") == States::Settled;
            (over == "danzig" ? poland : over.empty() ? none : other)++;
        }
        check(austria > 100 && border > force && poland > other, "without the leaning: Austria " + std::to_string(austria / 2) + " %, the border land settled " + std::to_string(border / 2) + " and fought for " + std::to_string(force / 2) + ", war over Poland " + std::to_string(poland / 2) + ", over others " + std::to_string(other / 2) + ", none", none / 2.0);
    }
    {   // From 1939 on: what the others did, by the state of the war and not by its dates.
        std::map<std::string, std::vector<int>> when;
        constexpr int kRuns = 120;
        for (int i = 0; i < kRuns; ++i) {
            Rough w = world(d39, uint64_t(3000 + i), 1339);
            while (w.view.day < calendar::dayOf(1940, 12, 31)) { const int today = w.view.day; for (auto& a : w.day()) if (a.what == What::March || a.what == What::Demand || a.what == What::War) when[(a.what == What::War ? "war " + d39->powers[size_t(a.by)].id + "-" + d39->powers[size_t(a.about)].id : d39->questions[size_t(a.question)].id)].push_back(today); }
        }
        auto middle = [&](const char* id, int y, int mo, int da, int days, int least) {
            auto& v = when[id];
            std::sort(v.begin(), v.end());
            const int mid = v.empty() ? -1 : v[v.size() / 2], off = mid - calendar::dayOf(y, mo, da);
            check(int(v.size()) * 100 >= kRuns * least && std::abs(off) <= days, std::string(id) + ": in " + std::to_string(int(v.size()) * 100 / kRuns) + " %, the middle " + (mid < 0 ? "never" : calendar::words(mid)) + "; days from history's", off);
        };
        middle("war FR-DE", 1939, 9, 3, 2, 90), middle("war GB-DE", 1939, 9, 3, 2, 90), middle("polandeast", 1939, 9, 17, 12, 85), middle("estonia", 1939, 9, 24, 45, 85);
        middle("war SU-FI", 1939, 11, 30, 60, 60), middle("on:BE", 1940, 5, 10, 40, 70), middle("war IT-FR", 1940, 6, 10, 40, 60);
    }
    {   // Germany weighs the France it wants to get at, not Belgium alone: twice as strong a one puts the attack off.
        Rough w = world(d39, 3, calendar::dayOf(1939, 9, 1));
        while (w.view.day < calendar::dayOf(1940, 4, 20)) w.day();
        const int row = d39->row("west"), equal = w.states.urge(row).all();
        w.strength[size_t(p("FR"))] *= 2, w.show(), w.states.show(w.view);
        check(equal - w.states.urge(row).all() >= 40, "a France twice as strong takes tenths of points off the attack in the west", equal - w.states.urge(row).all());
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
