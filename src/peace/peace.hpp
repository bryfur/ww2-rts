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
    std::string fate;                                           // what became of the minorities there when it changed hands, as history had it: told, never offered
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
    std::string text, stays;                                    // stays: what it means for those who live there if it is left in office
};
struct Deed { int8_t by = -1, of = -1; int32_t after = 0; int16_t points = 0; std::string text; };        // occupiers.tsv: what an occupier did there, and how much it made the people resist
struct Good { int8_t from = -1; uint8_t mat = 0; int32_t tons = 0, price = 0; std::string text; };        // goods.tsv: what one can buy of whom by treaty, a month. mat: as nation::Mat
struct Source { int8_t power = -1; std::string books, route; };                                               // sources.tsv: where a route of an economy comes from
struct Union { int8_t a = -1, b = -1; states::Facts needs; };         // unions.tsv: two states that have declared themselves one
struct Data {
    std::vector<Union> unions;
    std::vector<Good> goods;
    std::vector<Source> sources;
    std::vector<Land> lands;
    std::vector<Deed> deeds;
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
    int8_t with = -1;                                           // one state with this one, whose land is not lost: that one speaks for both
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
    Bits gone = 0;                                              // powers whose country does not exist by right today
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
    std::vector<int> unsaid(const Draft& d) const;              // countries in the hands of the other side of which the draft says nothing
    int goes(const Piece& k, const Draft& d) const;             // whose it is when this is signed
    // Somebody lays a draft on the table: one exchange. True: everybody who has to has signed.
    bool lay(int by, const Draft& d);
    Answer reply(int power, const Draft& d) const;
    Draft meet(int power, const Draft& mine, const Draft& asked) const;          // his own draft, with as much of what is asked as he can bear
    bool must(int power) const;                                 // without him there is no treaty: the chair, and the strongest who still fights on the other side
    bool step(bool& all);                                       // one exchange in which the chair writes in what it can bear of what was asked; all: everybody who has to would sign. False: nothing is left to say
    void settle();                                              // the chair answers for itself: up to kRounds exchanges, then signed or broken
    void leave(int power);                                      // he gets up and goes
    void grant(const Answer& a, Draft& d) const { if (a.strike) strike(d, a.ask); else put(d, a.ask); }         // what he asks for is written in

    // ---- In words, as they stand on the sheet
    std::string line(const Article& a) const;                   // "Alsace and Lorraine go to Germany"
    std::string most(int power) const, never(int power) const;  // what it wants most; what it will not bear
    std::string signsIf(const Answer& a) const;                 // "Belgrade signs if ..."; with a draft before him
    std::string holds(int power) const, threatens(int power) const, tired(int power) const;       // for the page
    std::string without() const;                                // "Signed without Slovakia, which stays at war."
    std::string rules(int power, const Draft& d) const;         // what it means who governs there after this draft
    std::string people(const Piece& k) const;                   // how many live there, and who
    std::string means(const Piece& k, int to) const;            // what it means for them if it goes to this one
    int player() const { return words ? words->player : -1; }
    const Piece* piece(int land) const { for (auto& k : view.pieces) if (k.land == land) return &k; return nullptr; }
    int people(int power) const;                                // thousands, of the lands that are its own

private:
    int own(int power, const Piece& k) const;                   // tenths: what a land of its own is worth to it
    std::string does(int p, const std::string& rest) const;
    std::string who(int p) const { return words->us(p); }       // "us", where something is done to him
    std::string he(int p) const { return words->we(p); }        // "we", where he does it
    std::string in(int p) const { return p == player() ? "our country" : words->the(p); }
    std::string of(const char* what, int p) const { return p == player() ? std::string("our ") + what : std::string("the ") + what + " of " + words->the(p); }       // "our fleet", "the fleet of France"
    std::string asks(const Answer& a) const;                    // "It asks for an army of 20 divisions"
};
// What was signed, and lives on: after.cpp.
struct Treaty {
    int32_t id = 0, day = 0, over = -1;                         // over: the day it was broken, or another took its place
    bool armistice = false;
    int8_t chair = -1, broke = -1;                              // who drafted it; who broke it
    Bits first = 0, second = 0;                                 // who signed: the chair's side, and the other
    Draft draft;
    int16_t cost[kPowers] = {};                                 // what it took from each, tenths of points: 0 and less where it brought more
    std::vector<std::string> lines;                             // as it was written: the player's country is "us"
    int hardest() const { int m = 0; for (auto c : cost) m = std::max<int>(m, c); return m; }
};
Treaty signedBy(const Table& t, int32_t id);

// ---- A land under foreign troops: hold.cpp. One for each country and whoever holds it; thousandths where nothing else is said.
struct Hold {
    enum Rule : uint8_t { Army, Commissioner, Offices, Chosen, kRules } rule = Army;           // a military administration; a civil commissioner; its own offices, watched; a government of the occupier's choice
    int8_t by = -1, of = -1;
    int32_t since = 0;                                          // the day it began
    int16_t anger = 0, order = 1000;                            // resistance; and how far his troops are enough for it
    int16_t trains = 1000, works = 1000;                        // what runs behind his front
    int16_t need = 0, there = 0;                                // tenths of divisions
    int16_t hope = 0;                                           // what of the anger comes from outside
    int32_t cuts = 0, lost = 0;                                 // lines blown up, men of his killed so far
    bool asked = false;                                         // the player has been told that it is his to decide
};
struct Around {                                                 // what surrounds it today
    int32_t people = 0;                                         // thousands, in the part he holds
    int32_t front = 100000;                                     // kilometres to the nearest army that fights him
    int16_t odds = 0;                                           // of that side against his, tenths: 100 for twice as strong
    bool voice = false;                                         // a government of its own speaks from abroad
    int16_t there = 0;                                          // his divisions there that are not at the front, tenths
};
void day(Hold& h, const Around& a, const Data& d, int today);
int outrage(const Data& d, int by, int of, int days);           // points, tenths, of what he has done there by then
int blows(const Hold& h);                                       // of a million: that a line is cut or a store burns today
const char* words(Hold::Rule r);                                // "a military administration"
const char* mood(const Hold& h);                                // "quiet", "uneasy", "unsafe", "in revolt"

// Whoever fights on from abroad: a government, or some who would not sign.
struct Exile {
    int8_t power = -1, host = -1;
    int32_t since = 0, men = 0;                                 // men who have come after it, not in divisions yet
    int32_t ships = 0;                                          // tons of merchant ships that sail for it, thousands
    bool lawful = true;                                         // the government itself. Else its country has one at home, and these do not follow it
    Bits lands = 0;                                             // not used yet
    int16_t raised = 0;                                         // divisions of its own that stand again
};
template <class A> void visit(A& a, Hold& h) { auto all = [&](auto&... v) { (a.number(v), ...); }; all(h.rule, h.by, h.of, h.since, h.anger, h.order, h.trains, h.works, h.need, h.there, h.hope, h.cuts, h.lost, h.asked); if (h.rule >= Hold::kRules || h.by < 0 || h.by >= kPowers || h.of < 0 || h.of >= kPowers) a.ok = false, h = {}, h.by = h.of = 0; }
template <class A> void visit(A& a, Exile& e) { auto all = [&](auto&... v) { (a.number(v), ...); }; all(e.power, e.host, e.since, e.men, e.ships, e.lawful, e.lands, e.raised); if (e.power < 0 || e.power >= kPowers || e.host < -1 || e.host >= kPowers) a.ok = false, e = {}, e.power = 0; }

// How hard a treaty was to him, tenths of points, in a word: for the sheet, the front page and the memory of it.
const char* hardness(int cost);

// ---- To and out of a file. A is a writer or a reader with number() and text(): the campaign's, src/campaign/save.cpp.
template <class A, class V, class F> void every(A& a, V& v, F each) { auto n = uint32_t(v.size()); a.number(n); if (n > 5000) { a.ok = false; return; } v.resize(n); for (auto& e : v) each(e); }
template <class A> void visit(A& a, Article& x) { a.number(x.kind), a.number(x.by), a.number(x.to), a.number(x.land), a.number(x.size), a.number(x.years); if (x.kind >= Article::kKinds || x.by < -1 || x.by >= kPowers || x.to < -1 || x.to >= kPowers) a.ok = false, x = {}; }
template <class A> void visit(A& a, Treaty& t) {
    auto all = [&](auto&... v) { (a.number(v), ...); };
    all(t.id, t.day, t.over, t.armistice, t.chair, t.broke, t.first, t.second);
    for (auto& c : t.cost) all(c);
    every(a, t.draft, [&](Article& x) { visit(a, x); });
    every(a, t.lines, [&](std::string& l) { a.text(l); });
}
template <class A> void visit(A& a, Table& t, int version) {
    auto all = [&](auto&... v) { (a.number(v), ...); };
    all(t.state, t.id, t.until, t.chair, t.last, t.round, t.away, t.view.day, t.view.armistice);
    every(a, t.view.parties, [&](Party& p) { all(p.power, p.side, p.fallen, p.exile, p.capital, p.votes, p.hunts, p.busy, p.rival, p.sea, p.firm, p.odds, p.lost, p.land, p.taken, p.strength, p.before, p.days, p.ships, p.captive, p.word); if (version >= 2) all(p.with); for (auto& f : p.fears) all(f); if (p.power < 0 || p.power >= kPowers) a.ok = false, p.power = 0; });
    every(a, t.view.pieces, [&](Piece& k) { all(k.land, k.owner, k.holder, k.was, k.seat, k.near); });
    every(a, t.view.wants, [&](Want& w) { all(w.kind, w.by, w.of, w.land, w.size); });
    every(a, t.draft, [&](Article& x) { visit(a, x); });
    every(a, t.notes, [&](Note& n) { all(n.power, n.round), a.text(n.text); });
    auto answer = [&](Answer& r) { all(r.power, r.says, r.sum, r.needs, r.strike), a.text(r.why), a.text(r.wish), visit(a, r.ask), every(a, r.terms, [&](Cause& c) { all(c.weight, c.common), a.text(c.text); }); };
    every(a, t.answers, answer), every(a, t.refused, answer);
}
}  // namespace peace
