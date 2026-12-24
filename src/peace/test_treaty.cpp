// The peace table on situations made to order: who signs what, and why; that history's endings come out where the same things are true, and others where they are not.
//   out/test_treaty [data] [show]      show: every sheet with everybody's sum
#include "peace.hpp"
#include <cstdio>
#include <cstring>
using namespace peace;

namespace {
int faults = 0;
bool show = false;
void check(bool ok, const std::string& what, double got = 0) { printf("%s  %-96s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), faults += !ok; }
void print(const Table& t) {
    if (!show) return;
    printf("      ---- %s, %d exchanges, laid down by %s\n", t.state == Table::Signed ? "signed" : t.state == Table::Broken ? "broken off" : "open", t.round, t.words->the(t.last).c_str());
    for (auto& a : t.draft) printf("      | %s\n", t.line(a).c_str());
    for (auto& p : t.view.parties) {
        const auto* a = t.answer(p.power);
        printf("      %-16s %s. %s  [%s %s %s]\n", t.words->the(p.power).c_str(), t.most(p.power).c_str(), t.never(p.power).c_str(), t.holds(p.power).c_str(), t.threatens(p.power).c_str(), t.tired(p.power).c_str());
        printf("         sum %d of %d: %s. %s\n", a->sum, a->needs, t.signsIf(*a).c_str(), a->why.c_str());
        for (auto& c : a->terms) printf("            %5d %s\n", c.weight, c.text.c_str());
    }
}
struct Room {
    std::shared_ptr<const states::Data> powers;
    Data data;
    states::States s;
    View v;
    int p(const char* id) const { return powers->power(id); }
    int land(const char* name) const { const int l = data.land(name); if (l < 0) printf("no land %s\n", name); return l; }
    Party& sit(const char* id, int side, int firm, int odds, int strength) {
        Party q;
        q.power = int8_t(p(id)), q.side = uint8_t(side), q.firm = int16_t(firm), q.odds = int16_t(odds), q.strength = strength * 10, q.before = strength * 10;
        for (auto& r : data.regimes) if (r.power == q.power) { q.votes = r.votes, q.hunts = r.hunts; if (r.hunts || r.votes) break; }
        v.parties.reserve(16), v.parties.push_back(q);          // whoever holds a reference to one of them keeps it
        return v.parties.back();
    }
    void lie(const char* name, const char* owner, const char* holder = nullptr, const char* was = nullptr, bool seat = false, std::initializer_list<const char*> near = {}) {
        Piece k;
        k.land = int16_t(land(name)), k.owner = int8_t(p(owner)), k.holder = int8_t(p(holder ? holder : owner)), k.was = int8_t(p(was ? was : owner)), k.seat = seat;
        for (auto* n : near) k.near |= bit(p(n));
        v.pieces.push_back(k);
    }
    void wants() { for (auto& w : data.wants) if (w.needs.empty()) v.wants.push_back(w); }
};
}  // namespace

int main(int argc, char** argv) {
    const std::string folder = argc > 1 ? argv[1] : "data";
    show = argc > 2 && !std::strcmp(argv[2], "show");
    std::string error;
    auto d = std::make_shared<states::Data>();
    if (!states::read(folder + "/states", "1939-09-01", *d, error)) return printf("FAIL  %s\n", error.c_str()), 1;
    Room empty;
    empty.powers = d;
    if (!read(folder + "/peace", *d, empty.data, error)) return printf("FAIL  %s\n", error.c_str()), 1;
    empty.s.begin(d, d->start == "1939-09-01" ? 1339 : 0, 1);
    printf("%zu lands, %zu wants, %zu regimes\n", empty.data.lands.size(), empty.data.wants.size(), empty.data.regimes.size());

    auto finland = [&](int days, int lost, int firm) {
        Room r = empty;
        auto& su = r.sit("SU", 0, 780, 160, 120);
        su.days = int16_t(days), su.lost = int16_t(lost), su.taken = 60;
        auto& fi = r.sit("FI", 1, firm, -160, 14);
        fi.days = int16_t(days), fi.lost = 250, fi.land = 60, fi.fears[r.p("SU")] = 300;
        r.lie("Soviet Union", "SU", nullptr, nullptr, true), r.lie("Finland", "FI", nullptr, nullptr, true, {"SU"}), r.lie("Karelia and the land ceded in 1940", "FI", "SU", nullptr, false, {"SU"});
        r.wants();
        return r;
    };
    {   // March 1940: the border near Leningrad, and no more.
        Room r = finland(102, 250, 590);
        Table t;
        t.open(r.data, r.s, r.v, r.p("SU")), t.settle(), print(t);
        bool karelia = false, more = false;
        for (auto& a : t.draft) { if (a.kind == Article::Give) (a.land == r.land("Karelia and the land ceded in 1940") ? karelia : more) = true; more |= a.kind == Article::Rule; }
        check(t.state == Table::Signed && karelia && !more, "Finland, March 1940: Karelia goes, the country and its government stay", t.round);
        // As firm as in December it signs nothing.
        Room early = finland(20, 50, 740);
        t.open(early.data, early.s, early.v, early.p("SU")), t.settle(), print(t);
        check(t.state == Table::Broken, "and in December it signs nothing of the kind", t.round);
    }
    auto france = [&](bool fleet) {
        Room r = empty;
        auto& de = r.sit("DE", 0, 900, 180, 150);
        de.days = 290, de.lost = 60, de.taken = 400, de.busy = de.sea = true, de.rival = int8_t(r.p("GB")), de.fears[r.p("FR")] = 150;
        auto& fr = r.sit("FR", 1, 400, -180, 45);
        fr.before = 1000, fr.days = 290, fr.lost = 420, fr.land = 420, fr.capital = false, fr.captive = 300, fr.ships = fleet ? 45 : 0, fr.fears[r.p("DE")] = 500, fr.fears[r.p("IT")] = 200, fr.word = bit(r.p("GB")) | bit(r.p("PL"));
        auto& it = r.sit("IT", 0, 760, 100, 60);
        it.days = 12, it.busy = true, it.rival = de.rival, it.lost = 5, it.fears[r.p("FR")] = 80;
        r.lie("France", "FR", "DE", nullptr, true, {"DE", "BE", "IT"}), r.lie("Alsace and Lorraine", "FR", "DE", nullptr, false, {"DE"}), r.lie("Nice, Mentone and the Alpine border", "FR", nullptr, nullptr, false, {"IT"}), r.lie("Tunisia", "FR", nullptr, nullptr, false, {"IT"});
        r.wants(), r.v.armistice = true;
        return r;
    };
    {   // June 1940: an armistice. No land by right; part of the country held, a small army, the fleet at anchor.
        Room r = france(true);
        Table t;
        t.open(r.data, r.s, r.v, r.p("DE")), t.settle(), print(t);
        bool land = false, fleet = false, over = false, all = false, some = false;
        for (auto& a : t.draft) land |= a.kind == Article::Give, fleet |= a.kind == Article::Fleet && a.size == 1, over |= a.kind == Article::Fleet && a.size == 2, some |= a.kind == Article::Stay && a.size < 3, all |= a.kind == Article::Stay && a.size == 3;
        check(t.state == Table::Signed && !land && fleet && !over && some && !all, "France, June 1940: part of the country, the fleet at anchor, no land by right", t.round);
    }
    {   // A peace after a German defeat in 1940: the four of them, and Poland at the table without an army. Moscow took its share of Poland and stands outside.
        Room r = empty;
        auto& fr = r.sit("FR", 0, 800, 150, 110);
        fr.days = 400, fr.lost = 200, fr.fears[r.p("DE")] = 500, fr.word = bit(r.p("GB")) | bit(r.p("PL")) | bit(r.p("BE")), fr.taken = 300;
        auto& gb = r.sit("GB", 0, 800, 150, 40);
        gb.days = 400, gb.lost = 120, gb.fears[r.p("DE")] = 450, gb.fears[r.p("SU")] = 200, gb.word = bit(r.p("FR")) | bit(r.p("PL")) | bit(r.p("BE")), gb.ships = 100;
        auto& pl = r.sit("PL", 0, 300, 0, 0);
        pl.fallen = pl.exile = true, pl.land = 1000, pl.capital = false, pl.fears[r.p("DE")] = 700, pl.word = bit(r.p("FR")) | bit(r.p("GB"));
        auto& de = r.sit("DE", 1, 200, -150, 50);
        de.before = 1500, de.lost = 550, de.land = 350, de.days = 400, de.fears[r.p("SU")] = 250, de.ships = 20, de.captive = 100;
        r.lie("France", "FR", nullptr, nullptr, true), r.lie("Alsace and Lorraine", "FR"), r.lie("Germany", "DE", nullptr, nullptr, true, {"FR", "PL"}), r.lie("Demilitarised Rhineland", "DE", "FR", nullptr, false, {"FR", "BE"});
        r.lie("Austria", "DE", nullptr, "AT", true), r.lie("Sudetenland", "DE", nullptr, "CZ"), r.lie("Bohemia and Moravia", "DE", nullptr, "CZ", true), r.lie("Danzig", "DE", nullptr, "DZ");
        for (auto* n : {"Posen", "Corridor and Pomerelia", "Polish Upper Silesia"}) r.lie(n, "PL", "DE");
        r.lie("Central Poland", "PL", "DE", nullptr, true);
        r.wants(), r.v.gone = bit(r.p("AT")) | bit(r.p("CZ")) | bit(r.p("DZ"));
        Table t;
        t.open(r.data, r.s, r.v, r.p("FR")), t.settle(), print(t);
        bool poland = false;
        for (auto& a : t.draft) poland |= a.kind == Article::Give && a.land < 0 && a.by == r.p("PL") && a.to == r.p("PL");
        check(t.state == Table::Signed && poland, "Germany beaten in 1940: Poland is free again", t.round);
        check(t.hopes(r.p("DE")) >= 0 && t.softer({Article::Stay, int8_t(r.p("DE")), int8_t(r.p("FR")), -1, 1, 5}, poland).kind == Article::Stay, "a milder form of an article is one of its kind");
        // The sum does not change when nothing does, and more taken from him never pleases him more.
        const int before = t.worth(r.p("DE"), t.draft);
        Draft more = t.draft;
        Table::put(more, {Article::Give, int8_t(r.p("DE")), int8_t(r.p("FR")), int16_t(r.land("Demilitarised Rhineland"))});
        check(t.worth(r.p("DE"), t.draft) == before && t.worth(r.p("DE"), more) < before, "what is taken from him costs him", t.worth(r.p("DE"), more) - before);
    }
    {   // Two that have declared themselves one state: whoever has lost its land does not speak a second time.
        Room r = france(true);
        r.v.armistice = false;
        auto& gb = r.sit("GB", 1, 700, -100, 60);
        gb.fears[r.p("DE")] = 500, gb.word = bit(r.p("FR")), gb.ships = 100, gb.days = 290;
        for (auto& q : r.v.parties) if (q.power == r.p("FR")) q.fallen = q.exile = true, q.with = int8_t(r.p("GB"));
        Table t;
        t.open(r.data, r.s, r.v, r.p("DE")), t.lay(r.p("DE"), t.first(r.p("DE"))), print(t);
        const auto *a = t.answer(r.p("FR")), *b = t.answer(r.p("GB"));
        check(a->says == b->says && a->sum == b->sum && t.must(r.p("GB")) && !t.must(r.p("FR")), "one state has one voice at the table", a->sum);
    }
    printf("%d faults\n", faults);
    return faults != 0;
}
