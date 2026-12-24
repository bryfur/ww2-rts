// How a war ends: everybody who fought sits at one table, one treaty of few articles lies on it, and each adds up what it costs him and brings him against what fighting on would.
// No map, files or clock here, whole numbers only; whoever runs the war says how things stand (View) and carries out what was signed. Rules and sizes: docs/peace.md.
//
//   peace::Data d;  peace::read("data/peace", governments, d, error);        // load.cpp, the only part that touches files
//   Table t;  t.open(d, states, view, chair);
//   t.lay(power, draft)                                                     // somebody lays a draft on the table: everybody answers
//   t.settle()                                                              // nobody plays: the whole of it at once
//
// Points are kept in tenths, as in src/states.
#pragma once
#include "states/states.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace peace {
using states::Bits;
using states::Cause;
using states::kPowers;
constexpr Bits bit(int p) { return p < 0 ? 0 : Bits(1) << p; }

// ---- What never changes: data/peace ----------------------------------------------------------------------------------
struct Land {                                                   // an area of the map that changes hands as a whole: lands.tsv
    std::string name, say, who;                                 // as in data/map/areas.tsv; in a sentence: "the Sudetenland"; who lives there, a sentence without its full stop
    bool many = false;                                          // "Alsace and Lorraine go"
    int8_t of = -1;                                             // a colony, a mandate or a protectorate of this power
    int32_t people = 0, jews = 0;                               // thousands
    std::vector<std::pair<int8_t, int16_t>> folk;               // power, per cent of those who live there who speak its language
    int part(int p) const { for (auto& f : folk) if (f.first == p) return f.second; return 0; }
};
struct Want {                                                   // what a government is known to want of another: wants.tsv
    enum Kind : uint8_t { Whole, Some, Empty } kind = Some;     // the whole country, and no government left there; this land; no soldiers of the other there
    int8_t by = -1, of = -1;
    int16_t land = -1, size = 0;                                // points
    states::Facts needs;
    std::string text;
};
struct Regime {                                                 // regimes.tsv: the first row that holds counts
    int8_t power = -1;
    bool asks = true, votes = false;                            // would it ever ask for terms; is it a government that was elected
    bool hunts = false;                                         // it persecutes the Jews: told, and never reckoned with
    states::Facts needs;
    std::string text;
};
struct Data {
    std::vector<Land> lands;
    std::vector<Want> wants;
    std::vector<Regime> regimes;
    int land(const std::string& name) const { for (size_t i = 0; i < lands.size(); ++i) if (lands[i].name == name) return int(i); return -1; }
};
bool read(const std::string& folder, const states::Data& powers, Data& d, std::string& error);

// ---- How things stand on the day they sit down ------------------------------------------------------------------------
struct Party {
    int8_t power = -1;
    uint8_t side = 0;                                           // 0 or 1
    bool fallen = false, exile = false, capital = true;         // no army in the field; its government sits abroad; holds its capital
    bool votes = false, hunts = false;                          // of its regime
    bool busy = false;                                          // a war of its own goes on whatever is signed here
    int8_t rival = -1;                                          // and with whom, the strongest of them
    bool sea = false;                                           // whom it cannot reach by land
    int16_t firm = 750;                                         // tenths: how firmly it would go on fighting, States::endures less worn
    int16_t odds = 0;                                           // tenths: 100 for twice as strong as the other side
    int16_t lost = 0, land = 0;                                 // thousandths: of its army; of its country in the hands of the other side
    int16_t taken = 0;                                          // thousandths of the other side's land that it holds
    int32_t strength = 0, before = 0;                           // tenths of divisions, thirty days after an order; and when the war began
    int16_t days = 0;                                           // of war
    int16_t ships = 0;                                          // its fleet, 100: as the British one
    int16_t captive = 0;                                        // thousandths of its army that are prisoners of the other side
    int16_t fears[kPowers] = {};                                // alarm, tenths
    Bits word = 0;                                              // whom it has promised to help
};
struct Piece {                                                  // a land that is spoken of at this table
    int16_t land = -1;
    int8_t owner = -1, holder = -1, was = -1;                   // by right today; by arms; and before anybody took it
    bool seat = false;                                          // a capital lies in it
    Bits near = 0;                                              // powers whose own land touches it
};
struct View {
    int32_t day = 0;
    bool armistice = false;                                     // an ally of the beaten side fights on: no land by right
    std::vector<Party> parties;
    std::vector<Piece> pieces;                                  // all lands of all parties, and what one of them has taken from others
    std::vector<Want> wants;                                    // those whose facts hold
};

// ---- What is written down ---------------------------------------------------------------------------------------------
struct Article {
    enum Kind : uint8_t { Give, Army, Empty, Rule, Money, Stay, Fleet, Pact, Captives, kKinds } kind = Give;
    // Give: `land` of `by` goes to `to`; land -1: the whole country `by`; by == to: it is a free country again. Army: `by` keeps `size` divisions. Empty: no soldiers of `by` in `land`.
    // Rule: of `by`: size 0 it stays, 1 elections, 2 the exile comes home, 3 one of `to`'s choice. Money: `by` pays `to` `size` per cent of what it earns for `years`. Stay: troops of `to` in the
    // country of `by`: size 1 where they stand, 2 the coast and the capital as well, 3 everywhere, for `years`; 0: until there is peace. Fleet of `by`: size 1 laid up, 2 handed over to `to`.
    // Pact: `by` leaves its allies and attacks none of the other side; `to` keeps the paper. Captives: size 1 all go home, 0 they stay where they are.
    int8_t by = -1, to = -1;
    int16_t land = -1, size = 0, years = 0;
    bool same(const Article& o) const { return kind == o.kind && (kind == Captives || (by == o.by && land == o.land)) && ((kind != Money && kind != Stay) || to == o.to); }      // speaks of the same thing
    bool operator==(const Article&) const = default;
};
using Draft = std::vector<Article>;

struct Answer {
    int8_t power = -1;
    enum Says : uint8_t { Silent, Signs, Asks, Refuses } says = Silent;
    int16_t sum = 0, needs = 0;                                 // what the draft is worth to him; and what it has to be worth
    std::vector<Cause> terms;                                   // the heaviest first
    std::string why, wish;                                      // in a sentence; and what he asks for: "It asks for an army of 20 divisions."
    Article ask;                                                // the change: takes the place of the article that is `same`, or comes to the others
    bool strike = false;                                        // or this article goes
};
// One line of the sheet about a beaten country: what can be written there, the mildest first; before all of them `none`, and no article.
struct Topic { const char* head; const char* none; std::vector<Article> some; };
struct Note { int8_t power = -1; uint8_t round = 0; std::string text; };       // the minutes

class Table {
public:
    static constexpr int kRounds = 6;                           // exchanges, and then it is signed or not
    enum State : uint8_t { Closed, Open, Signed, Broken } state = Closed;
    int32_t id = 0, until = 0;                                  // it stands open until this day
    int8_t chair = -1, last = -1;                               // who drafts; who laid down what lies there
    uint8_t round = 0;
    View view;
    Draft draft;                                                // what lies on the table
    std::vector<Answer> answers;                                // by party
    std::vector<Note> notes;
    std::vector<Answer> refused;                                // what was asked for and not given
    Bits away = 0;                                              // who would not sign and has gone
    const Data* data = nullptr;                                 // these two are given anew after loading
    const states::States* words = nullptr;                      // for names and "we" only

    void open(const Data& d, const states::States& w, View v, int chair_);
    const Party* party(int power) const { for (auto& p : view.parties) if (p.power == power) return &p; return nullptr; }
    const Answer* answer(int power) const { for (auto& a : answers) if (a.power == power) return &a; return nullptr; }
    int side(int power) const { const Party* p = party(power); return p ? p->side : -1; }
    // The sum of one of them. Every term is an article of the draft, or one that is missing.
    std::vector<Cause> weigh(int power, const Draft& d) const;
    int worth(int power, const Draft& d) const { int s = 0; for (auto& c : weigh(power, d)) s += c.weight; return std::clamp(s, -3000, 3000); }
    int value(int power, const Article& a, std::string* why = nullptr) const;
    int needs(int power, std::string* why = nullptr) const;     // what a draft has to be worth to him
    int hopes(int power) const;                                 // all he could want out of this war
    std::vector<Article> wants(int power) const;                // what he would write, the dearest to him first
    std::vector<Topic> topics(int about) const;                 // what can be written about this one at all, for the sheet on which a player chooses
    Article softer(const Article& a, bool& strike) const;       // the next milder form of it; strike: it goes
    Draft first(int power) const;                               // what he would lay down
    static void put(Draft& d, const Article& a);                // in place of the one that speaks of the same
    static void strike(Draft& d, const Article& a);
    static const Article* find(const Draft& d, const Article& a) { for (auto& x : d) if (x.same(a)) return &x; return nullptr; }
    int goes(const Piece& k, const Draft& d) const;             // whose it is when this is signed
    // Somebody lays a draft on the table: one exchange. True: everybody who has to has signed.
    bool lay(int by, const Draft& d);
    Answer reply(int power, const Draft& d) const;
    bool must(int power) const;                                 // without him there is no treaty: the chair, and the strongest who still fights on the other side
    void settle();                                              // the chair answers for itself: up to kRounds exchanges, then signed or broken
    void leave(int power);                                      // he gets up and goes
    void grant(const Answer& a, Draft& d) const { if (a.strike) strike(d, a.ask); else put(d, a.ask); }         // what he asks for is written in

    // ---- In words, as they stand on the sheet
    std::string line(const Article& a) const;                   // "Alsace and Lorraine go to Germany"
    std::string most(int power) const, never(int power) const;  // what it wants most; what it will not bear
    std::string signsIf(const Answer& a) const;                 // "Belgrade signs if ..."; with a draft before him
    std::string holds(int power) const, threatens(int power) const, tired(int power) const;       // for the page
    std::string people(const Piece& k) const;                   // how many live there, and who
    std::string means(const Piece& k, int to) const;            // what it means for them if it goes to this one
    int player() const { return words ? words->player : -1; }
    const Piece* piece(int land) const { for (auto& k : view.pieces) if (k.land == land) return &k; return nullptr; }
    int people(int power) const;                                // thousands, of the lands that are its own

private:
    int own(int power, const Piece& k) const;                   // tenths: what a land of its own is worth to it
    std::string does(int p, const std::string& rest) const;
    std::string who(int p) const { return words->us(p); }
    std::string asks(const Answer& a) const;                    // "It asks for an army of 20 divisions"
};
// How hard a treaty was to him, tenths of points, in a word: for the sheet, the front page and the memory of it.
const char* hardness(int cost);
}  // namespace peace
