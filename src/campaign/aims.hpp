// Aims the player sets himself: what he may choose from today, how each stands, and whether it was reached or missed. The war is only read here: an aim gives nothing, takes nothing,
// and no rule of the war knows of it, so the same war is fought with aims and without. What he is told while one runs is what his staff knows; the verdict is what was true.
// data/countries/<ID>/aims.tsv has those of a country and a start; others grow out of the war as it went: a town lost, a pocket, troops of ours cut off. docs/aims.md.
//   Book b; b.me = me, b.rows = readRows(file, c, me, errors);
//   for (auto& o : b.offers(c)) ...                             // what he may choose from; b.sign(c, o) makes it his
//   b.step(c)                                                    // once an hour; the aims decided in it
//   b.save() / b.load(line, c)                                     // for the interface's part of a save
#pragma once
#include "campaign.hpp"
#include <string>
#include <vector>

namespace aims {
using campaign::Campaign;

struct Test {
    enum Kind : uint8_t { Hold, Entered, Fallen, Cut, Dead, On, Works, West, Towns, War, Gone, Loose, Supplied, Armed, Drilled, AtWar } kind = Hold;
    bool no = false;                                            // it must not be so
    int cell = -1;                                              // Hold: of a town
    int a = -1, b = -1;                                         // countries. Entered: a's troops on b's land. On, Works: b's land. West: divisions of a. War: with a
    int n = 0;                                                  // Armed: per cent of the guns and tanks our divisions should have. Drilled: divisions sent to manoeuvres since. Cut: per cent of an army's men. Dead: men. On, West: divisions
    std::string hq;                                             // Cut: Hq::id
    std::string word;                                           // as it was written
};
using Tests = std::vector<std::vector<Test>>;                   // one of these lines must hold, and in it everything

struct Row {
    std::string id, title, text, won, missed, source;
    int from = -(1 << 28), until = 1 << 28;                     // days of the calendar on which it is offered
    Tests offer, win, lose;                                     // empty offer: always
    int by = 0;                                                 // hour of the calendar; 0: no day is set
    bool keep = false;                                          // it is reached when the day comes and it has not been lost
};
struct Aim {
    enum State : uint8_t { Runs, Reached, Missed, Aside, kStates };
    std::string id;                                             // of its row; or "town:cell", "pocket:...", "free:...", "guard:...", "take:cell", "keep:day", "armed:percent:day", "drill:divisions:day", "peace:day"
    int32_t since = 0, by = 0, over = -1;                       // hours
    State state = Runs;
    int32_t cell = -1;                                          // of those that grew: the place
    int64_t dead = 0, prisoners = 0;                            // ours when he signed; afterwards what it cost
    int64_t men = 0;                                            // Cut: of that army when he signed
    int32_t west = 0, works = 0;                                // when it was decided: divisions come west, works of the enemy's ours or not. The slip says it later as well
    std::vector<int32_t> units;                                 // West: those that stood in the east; of those that grew: whom it is about
};
struct Offer { Aim aim; Row row; };                             // row: how it reads

class Book {
public:
    static constexpr int kMost = 3;                             // at a time
    uint8_t me = 0;
    std::vector<Row> rows;
    std::vector<Aim> all;                                       // in the order in which he signed them

    std::vector<Offer> offers(const Campaign& c) const;
    int running() const;
    bool sign(const Campaign& c, const Offer& o);               // false: he has three already, or has had this one
    void aside(const Campaign& c, size_t i);
    std::vector<size_t> step(const Campaign& c);                // which of them were decided in this hour
    Row row(const Campaign& c, const Aim& a) const;             // its words, also of one that grew
    std::string how(const Campaign& c, const Aim& a) const;     // one line: how it stands, as far as his staff knows
    std::string verdict(const Campaign& c, const Aim& a) const; // what became of it, the day and the price
    int count(const Campaign& c, const Test& t, const Aim& a) const;       // what On, West and Cut count, as it truly is
    std::string save() const;                                   // lines that begin with "aim "
    bool load(const std::string& line, const Campaign& c);       // one of them; false: damaged, or not of this war, and nothing is added
private:
    bool holds(const Campaign& c, const Tests& t, const Aim& a) const;
    bool holds(const Campaign& c, const Test& t, const Aim& a) const;
    bool had(const std::string& id) const;
    void close(const Campaign& c, Aim& a, Aim::State s);
};

// Tests in words: "hold:Warszawa", "entered:Soviet_Union>Poland", "fallen:Poland", "cut:pol_a_pom*50", "dead:45000", "on:Germany*8", "works:Germany", "west:Germany*5", "towns", "war:Poland",
// "no " before one turns it round, " | " stands between two ways to have it. False, and why, when a word or a name is not known.
bool parse(const std::string& words, const Campaign& c, uint8_t me, Tests& out, std::string& error);
std::vector<Row> readRows(const std::string& file, const Campaign& c, uint8_t me, std::string& errors);
}  // namespace aims
