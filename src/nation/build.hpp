// "What we are building": the player's programmes (nation::Work), what can be begun today, when each is finished, and what it takes from everything else.
// The days come out of the economy itself, run on under the decisions that hold. No text here is about forced labour or plunder, and no programme is.
#pragma once
#include "nation/nation.hpp"

namespace nation {
// What the economy will bring if nothing else is decided: history's decisions of the coming months are in it as long as they are followed.
struct Outlook {
    int from = 0, until = 0;                                    // days
    struct Done { int id, day; };                               // the programmes that run; day -1: not by then
    std::vector<Done> works;
    struct Ready { int day, formation, type, work; bool old; };  // divisions, his (work: the programme's id) and those of the plan; old: it was there, or begun, when we looked
    std::vector<Ready> ready;
    static constexpr int kMonths = 14;
    int first = 0;                                              // the month of the first of these; each holds what was made to its end, from the day we looked
    int64_t built[kMonths][kDesigns] = {}, shipped[kMonths][kDesigns] = {}, shells[kMonths] = {};       // thousandths of a piece and kilograms; shipped: from abroad, below nothing if it went there
    int comfort = 0, armed = 0, ration = 0;                     // in the last month, thousandths
    int64_t gold = 0;                                           // and free currency, thousands of Reichsmark; 0 where the books hold no trade
    int drilled = 0, manned = 0, divisions = 0;                 // the same; and how many stand
    int64_t trained = 0, soldiers = 0, reserve = 0, officers = 0, steel = 0, petrol = 0, arms = 0, hands = 0;      // on the last day: men waiting to be sent out, with the army, of the reserve; thousandths of the officers it needs; steel of the last month; petrol and diesel oil in store; hands in the arms works; all who are at work at home, without those from other lands
    int day(int id) const { for (auto& w : works) if (w.id == id) return w.day; return -1; }
};
Outlook foresee(const Files& f, const Economy& e, bool following, int days, const std::vector<Demand>& daily, std::vector<Month>* course = nullptr);        // of each day; the last goes on. course: the months that end until then
inline Outlook foresee(const Files& f, const Economy& e, bool following, int days, const Demand& daily) { return foresee(f, e, following, days, std::vector<Demand>{daily}); }
// What the fronts will ask for in a day. Their own running mean begins at nothing with the war; in its first weeks what is missing of it is what those
// days asked for in history, half a year on. days: since the war began.
std::vector<Demand> soon(const Files& f, const Economy& e, const Demand& lately, int days);
// One line, or two: what the first has that the second has not. `but`: the programme it is about. "" when nothing shows.
std::string takes(const Economy& e, const Outlook& without, const Outlook& with, int but);
int itself(const Economy& e, const Outlook& without, const Work& w);      // the day on which the same would be there with nothing put first; -1: not by then, or it does not come by itself

struct Want { std::string group; std::vector<Work> of; };       // "Tanks": one of these, the usual one first
std::vector<Want> wants(const Economy& e);                      // of divisions the campaign knows town and number
int64_t step(const Work& w);                                    // by which its amount is made greater or smaller
std::string title(const Data& d, const Work& w);                // "150 Panzer III", "100,000 t of shells in store"
std::string unitName(const Data& d, int type, int number);      // "28th Panzer Division"
std::string unitName(const Data& d, const Work& w);             // the same of a programme, after his own drawing too
std::string noun(const Data& d, const Work& w);
inline int patternOf(const Data& d, const Work& w, int day) { return w.amount > 0 && size_t(w.amount) <= d.patterns.size() ? int(w.amount) - 1 : d.coming(w.what, day); }      // of a division
int kindOf(std::string_view id);                                // "at_gun"; -1
std::string noun(const Data& d, int type);                      // "Panzer Division"
std::vector<int> turnsInto(const Data& d, int type, int day);   // types
struct Lack { std::string text; int worst = 1000; };            // what it waits for, and the thousandths of that it has
Lack lacks(const Economy& e, int formation);
std::string outfit(const Pattern& p);
std::string outfit(const Data& d, int type, int day);           // "224 tanks, 36 guns, 1,900 lorries": what a new one takes out of the depots
int share(const Economy& e, const Work& w);                     // thousandths done
std::string dayWords(int day);                                  // "14 March 1940"
}  // namespace nation
