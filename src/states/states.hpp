// Governments that decide. What each may know goes in as a View, what it does comes out as Acts; whoever runs the war carries them out.
// No graphics, files, clocks or map here, integers only, and nothing happens because its date has come: the same seed and the same views
// give the same acts. Rules and numbers: docs/prewar.md, section 5; the data: data/states/*.tsv, each with its reasons.
//
//   states::Data d;  states::read("data/states", d, error);            // load.cpp, the only part that touches files
//   states::States s;  s.begin(data, day, seed);
//   for (const Act& a : s.morning(view)) ...                            // once a day, at six
//   s.why(who, question)                                                // every sum behind a stand, for us; s.says() is the sentence for the player
//
// Points are kept in tenths. A government that is asked something adds up nine terms (Sum); that is `firm`, and firm decides what it does.
#pragma once
#include "bits.hpp"
#include "calendar.hpp"
#include <map>
#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace states {

constexpr int kPowers = 128;
constexpr int kQuestions = 256;
using Bits = Set<kPowers, struct OfPowers>;
using Held = Set<kQuestions, struct OfQuestions>;
constexpr Bits bit(int p) { return Bits{p}; }                    // -1: nobody

// ---- What never changes: data/states --------------------------------------------------------------------------------
// The governments that a saved war speaks of: the first so many, and the halves of split states, whose places are kept from kHalf on. So a half stays where it is however many powers the tables come to have.
constexpr int kHalf = kPowers - 8;
struct Seats {
    int table = 32, halves = 0;
    bool wide() const { return table > 32 || halves; }          // else it is written as it was when there was room for 32
    struct Each { const Seats* s; int n; int operator*() const { return n; } Each& operator++() { if (++n == s->table) n = s->halves ? kHalf : kPowers; else if (n == kHalf + s->halves) n = kPowers; return *this; } bool operator!=(const Each& o) const { return n != o.n; } };
    Each begin() const { return {this, 0}; }
    Each end() const { return {this, kPowers}; }
};
struct Power {
    std::string id, name;                                       // "FR"; the country's name on the map
    int will = 0, abroad = 0, dread = 0;                        // points: ready to fight for its own land, and for another's; fears a general war
    int weight = 0;                                             // tenths of a division: what sea, air and money add to it in others' eyes and its own
    int sees = 100;                                             // per cent: how its staff reckons others' strength
    int haste = 0;                                              // points a year by which it grows more impatient
    int attack = 0;                                             // how much its general staff would rather settle a war by an attack than wait
    int bold = 10;                                              // tenths: how much of the risk it is told of it takes to heart
    std::vector<std::pair<int, int>> wary;                      // power, points: what it has learnt of others by the start; of whoever is not named, 5
    std::vector<int> leans;                                     // the powers it looks to, the first most
};
struct Question {                                               // something one power can want of another
    std::string id, title;
    int claimant = -1, target = -1;                             // target -1: nobody lives there who could resist (the Rhineland)
    // March: troops walk in, and one sees who resists. Demand: talks with a day set, and force after it. Attack: war, no talks.
    enum Form : uint8_t { March, Demand, Attack } form = Demand;
    int days = 30;                                              // Demand: until the day it sets
    bool signs = false;                                         // an agreement over it bears others' signatures: breaking it is felt
    std::vector<std::string> gives;                             // areas of the map
    int stake[kPowers] = {}, word[kPowers] = {};                // points: what it is worth to whom; who has signed for it, where there is no target
    int limited = 0;                                            // 1: a war over it is over when he holds it. 2: then he has what he wanted, but nobody makes peace
    int zones = 0;                                              // days in which it is handed over
    int want = 0;                                               // points for the claimant when he has to choose between force and letting it be
};
struct Promise { int by, to, against, size; int needs = -1; }; // against -1: anybody; needs: a condition
// A condition: facts that must hold all together. A fact is read from words, and a word nobody knows is an error when the file is read.
struct Fact {
    enum Kind : uint8_t { Done, Chosen, Open, Tried, Settled, Held, Fought, Dropped, War, AtWar, Beaten, Losing, Lost, Broken, Word, Level, Short, Season, From, Bread, Trains, Petrol, Army, Wary, Stands, Said, Inside, Anew, Since, Siege, Exile } kind = Done;        // Inside ("within:ES"): two governments fight for it; Anew: another one governs it than the one it had, after such a war, by a treaty, or because its head of state is gone over what he gave away or lost (leaders.tsv); Since: so many months after a letter was answered
    bool no = false;                                            // it must not hold
    bool either = false;                                        // or the next one: "level:FR-3|level:GB-3"
    int16_t a = -1, b = -1;
};
using Facts = std::vector<Fact>;
struct Shift { std::string event; int power, about, alarm, will, dread; };       // what an event does to a government, points
struct Effect {
    enum Kind : uint8_t { Pace, Word, Press, Alarm, Will, Offer, Done, Call, Dial, Wait, Instead, Drill, Staff, Works, Send, Guard, Stake, Rest, Urge, Favour, Drop, Anew, Firm, Renounce, War, Pledge, Goods, Gold, Again, Troops, Strength, Within, Dig, Raise, Study, Landmark, Afield, kKinds } kind = Pace;
    int against = -1;                                           // Word: against whom, -1: anybody
    int in = 0;                                                 // quarters until it begins; below 0: days
    int a = -1, value = 0, quarters = 0;                    // Pace: of power a, per cent, so long. Word: ours to a. Press: a stands alone in talks. Alarm: of a at us. Will: ours. Offer: points. Done: a row of acts. Call: waves. Dial: of our economy. Of the middle answer to an act, Wait: put off by so many days; Instead: this in place of the act
    // Drill: its divisions learn, thousandths of experience. Staff: orders take so many per cent of the time they took. Works: field works along the border with a, thousandths. Send: so many divisions more for an ally over the sea. Guard: of us at a. Stake: what question a is
    // worth to us, points more. Rest: our government comes no more to row a by itself. Urge: points on its wish for row a. Favour: counts so many points with a whenever we ask it for something; key: what it was, after "we have". Drop: our claim to question a. Anew: a new
    // government, whose word is not judged by what the old one did with its own. Pledge: a gives us its word, points. Firm: the will of a, points. Renounce: our word to a, openly. War: on a, tomorrow
    // Within: what an answer does for a war inside the country, before it or in it; key: loyal, men, guns, militia, hours, skill (src/campaign/split.cpp, sways()).
    // Goods: thousands of tonnes of `key` that come at once, or go. Gold: millions of Reichsmark in gold and free currency. Both only where books are kept. Again: the letter `key` may be written again. Troops: so many of our divisions get their garrison at `key`, "LON LAT NAME", in peace. Strength: so many per cent of its men each of our divisions has with the colours, in peace. Dig: field works, thousandths, on our squares round a place, `key` "LON LAT KM NAME". Raise: a division more, `key` "LON LAT PLACE = ITS NAME = KIND", a kind of data/oob/division_types.tsv. Study: thousandths of the work on programme `key` (data/research) saved, or added below 0. Landmark: something that is seen on the map from then on, `key` "SIGN LON LAT NAME"; what it does stands beside it as another effect. `quarters`, too, counts days below 0
    // Afield: a war beyond the chart, key: strikes, called (per cent of what it would be, so long), halt (no attack, so long), oil (days of it in store, more or fewer): src/campaign/afield.cpp
    std::string key;                                        // Dial: as nation::set knows it, `value` per cent of what it is; with = before it, the value itself
    int by = -1;                                            // whose: set when it is done
    bool books() const { return kind == Dial || kind == Goods || kind == Gold; }
    static int days(int quarters) { return quarters < 0 ? -quarters : quarters * 91; }
};
struct Row {                                                    // an act a power may come to by itself: acts.tsv
    std::string id, text;
    int power = -1;
    enum Do : uint8_t { Mark, Claim, Vouch, Join, Choose } what = Mark;     // a fact and no more; opens a question; gives its word; goes to war; weighs offers
    std::vector<int> about;                                     // questions for Claim, a power for Vouch, one or more for Join
    int size = 0;                                               // Vouch: points of the word
    int against = -1;                                           // and against whom it holds; -1: anybody
    Facts needs, like;
    int month = 0;                                              // the likeliest, months of the calendar
    int aim = 0;
    bool told = false;                                          // a crime of the state ("deed"): it happens and is told. Nobody is asked, no player can order, hasten or prevent it
    bool hushed = false;                                        // of these: an order that only its own country hears of
    bool army = false;                                          // from decisions.tsv: what a government resolves about its own army
    int desk = 0;                                               // days a player who leads this state is asked, if it needs no lead
    bool middleBooks = false;                                   // that answer turns a dial: without an economy it is not offered
    std::string middleText;                                     // what is told of the act when it was done that way
    std::vector<Effect> middle;                                 // what the answer between yes and no does; empty: it is put off by three months
    std::vector<Effect> refuse;                                 // what a no does. Then it is an answer for good, and the act does not come back
    bool needsBooks = false;                                    // it does nothing but turn dials of the economy
    bool dated = false;                                         // it comes on its day like a deed, and is none: a war outside the map
    bool own = false;                                           // nobody comes to it by himself: only a player who leads this state can take it up (undertake)
    std::vector<Effect> effects;                                // what it does beside being a fact: of the player's state only
    int dice = 0;                                               // which throw is its own
    int lead = 0;                                               // days from the decision to the deed: so long it lies on the player's desk, if it is his state
    int step = -1;                                              // a step of a path, Data::steps: paths.cpp does it, and nobody else
};
struct Offer { std::string id, text; int row; int points; std::vector<std::pair<Facts, int>> more; };        // offers.tsv
struct Trouble { int power, from, until, size; std::string text; Facts needs; };          // days; elections, caretakers, strikes: calendars that are real
struct Data {
    std::vector<Power> powers;
    std::vector<Question> questions;
    std::vector<Promise> promises;
    std::vector<Facts> conditions;
    std::vector<Shift> shifts;
    std::vector<Row> acts;
    std::vector<Offer> offers;
    std::vector<Trouble> troubles;
    struct Text { std::string id, title, text; int power = -1; std::string yes, later, no; };               // papers.tsv: what lies on the player's desk, by the act, or "order.day", "order.offer", "order.back"
    std::vector<Text> papers;
    // What there is to decide in a quarter of a year, for whoever leads this state: data/countries/<ID>/questions.tsv has the text, effects.tsv what each answer does. An
    // answer without an effect is not there, and a question with less than two answers is not asked.
    struct Matter {
        int power = -1, from = 0;                               // the first day of its quarter
        std::string id, topic, text;
        Facts needs;
        struct Answer { std::string word, price; std::vector<Effect> effects; bool books = false; Facts when; std::string told, missing; };       // books: it does nothing but turn dials, and is offered only while an economy is kept for this state. when: a letter's, offered only while this holds, and what the letter says instead while it does not; told: in the diary
        std::vector<Answer> answers;
        int star = -1;                                          // what history chose, and what silence means. Never shown. -1: the text names none, and silence changes nothing
        // A letter: it has no quarter, and comes when what it needs is so (letters.txt, docs/questions.md, section 6). `star` is what silence means, whether history chose it or not.
        bool letter = false;
        bool other = false;                                     // it is written to the half that has broken away from `power` in a war inside the country ("half other" in letters.txt), and only while that war lasts
        int by = -1;                                            // the power that writes; its own: one of its offices. -1: a country that is no power of these tables, Washington or Lisbon
        std::string land;                                       // whose name the map has, if `by` is -1
        std::string writer, source, place, sign;                // who signs it; where it is known from; the town it is about, and what is drawn there: train, pit, bread
        double lon = 0, lat = 0;
        int dice = 0;                                           // which throw is its own: by its name, so that a new letter changes nobody else's
        int weight = 40, days = 14, again = 0;                  // points against the other letters that wait; days it lies on the desk; months after which it can be written again, 0: never
        std::vector<std::pair<Facts, int>> more;                // points on top while that holds
        std::vector<Effect> comes;                              // what is so from the day it comes, whatever he answers
        std::vector<std::pair<Facts, std::string>> recalls;     // a sentence more while that holds: what was answered years ago is not forgotten
    };
    std::vector<Matter> matters;
    struct Post { int least = 8, most = 16, days = 0; } post[kPowers], fights[kPowers], opening[kPowers], risen[kPowers], abroad[kPowers];     // days between two letters to each: in a war on the doorstep they come faster than in peace. fights: while it is at war itself; opening: in the first `days` days of this start, in peace and war: whoever has just sat down is not to wait for a month until somebody knocks; risen: to the half that has broken away from it
    // The long aims of a country and the steps that lead there: data/countries/<ID>/paths.tsv and steps.tsv, paths.cpp. One of them is what history did; it needs nobody to walk it.
    struct Ask { uint8_t kind = 0; int8_t to = -1; };           // Deal::Kind; -1: everybody it is at war with
    struct Step {
        std::string id, title, text, told, lost, page, leader, start, record;       // told: when it is done; lost: when it has failed; page: its front page (data/ui/pages.tsv); leader: who governs from then on; start: only in this one; record: what stands last in the record of a state that ends with it
        int path = -1, row = -1;                                // row: of acts, where it is done or not, and a fact that every condition can name
        int act = -1;                                           // it stands for that act of acts.tsv, begins and is done with it
        Facts when;                                             // or it is done once these hold, by whatever hand
        std::vector<std::pair<Facts, std::string>> needs;       // each with its words, or without: then States::said()
        int days = 0;
        std::vector<Effect> takes, gives;                       // on the day it is begun, and on the day it is done
        std::vector<Ask> asks;                                  // whoever has to say yes
        int enough = 0;                                         // how many of them; 0: all
        int odds = 100;                                         // per cent
        struct More { Facts when; int size; std::string text; };
        std::vector<More> more;                                 // and what changes them
        bool soft = false;                                      // a failure is a no, and can be tried again: the path goes on
        bool ends = false;                                      // the state that did what stands in the record is no more
        std::string source;
    };
    struct Path {
        std::string id, title, aim, text, wanted, won, picture;
        int power = -1, weight = 0;                             // points for a government the computer leads
        bool history = false, here = true;                      // here: some of it is of this start
        std::vector<int> steps, against;                        // against: paths that cannot be walked at the same time
        std::vector<std::pair<Facts, int>> more;
        std::vector<std::pair<Facts, std::string>> fails;
    };
    std::vector<Step> steps;
    std::vector<Path> paths;
    int step(const std::string& id) const, path(const std::string& id) const;
    // How a war can end before the last man, terms.tsv: what the stronger one is content with, and how low the other's firmness has to be for it.
    struct Ending {
        int victor = -1, loser = -1;                            // -1: anybody
        enum Kind : uint8_t { Title, Truce, Arms, Nothing } kind = Nothing;     // peace for the land that was asked for; an armistice, each stays where he stands; the army lays down its arms; there is nothing to be had
        Facts bound;                                            // what makes it harder to ask: the word given to an ally
        int less = 0;                                           // points off the price while that holds
        int question = -1, after = 0, price = 0;                // Title: over which; days of war before he is content with it; points
    };
    std::vector<Ending> endings;                                // the first that fits counts
    struct Ground { int power, about, size; bool wants; Facts needs; std::string text; };            // grounds.tsv: what lies between two countries from before
    std::vector<Ground> grounds;
    struct Leader { int power, from, until; std::string who; Facts needs = {}; int chance = 100, least = 0, most = 0; std::string told = {}; };  // leaders.tsv: for his page, and for nothing that is reckoned. needs: who comes only if that has come about in this world; power -1: in every country that has no such row
    std::vector<Leader> leaders;
    struct Begun { std::string fact; int day; };
    std::vector<Begun> done;                                    // what has happened already on the first day
    std::string start;                                          // "1936-01-01"
    std::string countries;                                      // the folder data/countries, where each state's own words lie
    // States that have split in two, rift.cpp: the powers from kHalf on, in this order; what lies between the table and them has no id and no country. `of`: the one it broke away from; will, stays: points of readiness to fight, its own and the old one's;
    // leader: "0 one|75 another", days after `since`. price: how far the firmness of either has to fall before it lays down its arms. Saved with the governments.
    struct Rift { std::string id, name, leader; int of = -1, since = 0, will = 0, stays = 0, price = 0, ended = 0; bool over = false, won = false, regime = false; };         // regime: it is the government that has just been overthrown, and not a new one
    std::vector<Rift> rifts;
    const Rift* rift(int a, int b) const;                       // whether these two are the halves of one, and still fight
    const std::string& home(int p) const;                       // whose folder of data/countries speaks for that power: its own, or that of the state it broke away from
    static int rifted(size_t i) { return kHalf + int(i); }      // the power that belongs to rifts[i]
    size_t tabled = 0;                                          // powers of the tables, once some state has split
    int own() const { return int(rifts.empty() ? powers.size() : tabled); }
    // Where a question stands never changes, because wars are saved with these numbers: first those of data/states and an open attack on each of its powers; from kOn on an attack on each power that came
    // later, by its number; from kLater on the questions that came later. What lies between has no id, no claimant and no target.
    static constexpr int kOn = 64, kLater = kOn + kPowers;
    size_t first = 0, table = 0;                                // powers and questions of data/states
    bool world = false;                                         // read data/world/states as well: set before read()
    std::vector<std::string> unread;                            // if not: the powers and questions of data/world that are missing here. A letter that names them is no mistake
    size_t beyond = 0;                                          // the powers from `first` to before this one lie beyond the chart
    bool far(int power) const { return size_t(power) >= first && size_t(power) < beyond; }
    std::vector<size_t> asked;                                  // all but the open attacks, in order
    bool attack(int question) const { return questions[size_t(question)].form == Question::Attack; }
    int on(int power) const { return size_t(power) < first ? int(table) + power : kOn + power; }
    bool room() const { return own() < kHalf; }
    int add(Power p);                                           // one more behind the others, with the attack on it: its number, -1: there is no room
    int half(Power p);                                          // the same for one that breaks away
    bool add(Question q);                                       // one more behind those of the tables
    int power(const std::string& id) const, question(const std::string& id) const, row(const std::string& id) const, offer(const std::string& id) const, letter(const std::string& id) const;
};
bool read(const std::string& folder, const std::string& start, Data& d, std::string& error);        // load.cpp. start: whose rows of promises and done facts count
bool roomFor(const Data& d);                                    // one more power
std::shared_ptr<const Data> divided(const Data& d, const Data::Rift& r);         // with one more; null: there is no room
bool parse(const Data& d, const std::string& text, Facts& out, std::string& error);
int less(int points);                                          // e^(-points / 10) in millionths: how much less likely the weaker of two is
bool effects(const Data& d, int power, const std::string& words, std::vector<Effect>& out, std::string& why);      // of that power
bool lettersNamed(const std::string& folder, Data& d, size_t from, std::string& error), lettersRead(const std::string& folder, Data& d, std::string& error);        // load_letters.cpp: names first, as with the paths
bool pathsNamed(const std::string& folder, Data& d, size_t from, std::string& error), pathsRead(const std::string& folder, Data& d, std::string& error);       // load_paths.cpp: first the rows, so that every table can name them; then all the rest

// ---- What a government may know -------------------------------------------------------------------------------------
enum class Level : uint8_t { Peace, Cover, Partial, General };  // called up
struct Side {                                                   // of one power, as things are: its neighbours see it through their own staffs
    int32_t day30 = 0;                                          // strength thirty days after an order, tenths of a division
    int32_t here = 0;                                           // of a power beyond the chart: those that have come to it. Not saved
    Level level = Level::Peace;
    Bits foes;                                              // at war with
    int16_t lost = 0;                                           // thousandths of its army lost in the war it is in
    int16_t land = 0;                                           // thousandths of its country in enemy hands
    bool capital = true;                                        // still holds it
    bool beaten = false;                                        // no army in the field
    bool away = false;                                          // but a government that fights on from a friend's land. Not saved: made anew with every view
    int16_t purse = 99;                                         // months until foreign currency is gone; its own government only
    // Of a country with the enemy in it; made anew with every view, not saved.
    int16_t refuge = 0;                                         // thousandths of its land that he cannot reach soon: a week's march and more away, or over water. 0: there is none where a government could stay
    int16_t help = 0;                                           // tenths of divisions of its friends that stand on its land or are on their way there
    bool siege = false;                                         // an enemy it knows of stands before the seat of its government
    int16_t bread = 100, trains = 100, petrol = 999;            // of a state whose books are kept: per cent of the bread its people need and get; of the loads for which there is a train; days of petrol in store. Not saved: made anew with every view
};
struct Outlook {                                                // what its staff says of an offensive against somebody it is at war with. Points, tenths: ten for each time it is twice as strong as what it would meet
    int8_t foe = -1;                                            // -1: there is none it could reach
    bool busy = false;                                          // such an attack is being prepared, or is under way
    int16_t around = 0, through = 0;                            // by way of the neutral countries beside him, and straight over the border
    int16_t ready = 1000;                                       // thousandths of what its divisions would be when whole
    int16_t time = 0;                                           // by how much both will be better in five months
};
// An attack over a border or a front that `by` shares with somebody it is at war with, as its staff lays it before its government (src/campaign/offensive.cpp). Points, tenths, where nothing else is said.
struct Push {
    int8_t by = -1, foe = -1;
    int16_t odds = -900, ready = 1000, fed = 1000, time = 0;    // as in Outlook; fed: thousandths of what its divisions would need there
    int16_t window = 0;                                         // by how much the odds are better today than when those of his would be back who are bound elsewhere
    int16_t lasts = 0, needs = 0;                               // days: until its divisions are worn, and to the first great thing beyond
    int16_t own = 0, relief = 0, claim = 0, asked = 0;          // what it is for: its own land, a friend who is hard pressed, land it claims, the word of an ally who asks
    int16_t stormed = 0, elsewhere = 0;                         // what it has to hold meanwhile; another attack of its own
    int16_t bare = 0;                                           // what bringing so many together would lay bare on its other fronts
    bool desert = false;                                        // no mud and no snow, and what road and wells can feed is the first question
    bool around = false;                                        // the way through neutral countries is better, and its government may go it
    int16_t bog = 0;                                            // per cent that the ground there takes from the pace of its columns today and for the next days
    int16_t frost = -1;                                         // the ground there is frozen hard and usually stays so for as long as the attack needs: tenths of points that winter costs it all the same, by how its army is dressed. -1: it is not
};
// Between which days of the year armies get on in a country, 0 for 1 January: from `thaw` on the ground dries, on `dry` it carries, from `mud` on it does not. The middle of Europe until somebody who
// knows the land says otherwise (src/campaign/sky.cpp).
struct Months { int16_t thaw = 45, dry = 115, mud = 280; };
// "Can we?" What the supreme command answers its government for each war that one thinks of (src/campaign/supreme.cpp).
struct Can {
    int8_t foe = -1;
    int16_t odds = 0;                                           // points, tenths, as in Outlook: what nobody else needs against what he has
    static constexpr int16_t kNoWay = -1000;                    // odds: neither by land nor over the sea would a soldier of ours get there: such a war is not begun
    int16_t bound = 0;                                          // thousandths of its strength that fight already, on other fronts than his
    int16_t ready = 1000;                                       // thousandths of what its divisions would be when whole
    int16_t gather = 0;                                         // days until as many as it takes stand at his border
    int16_t days = 0, left = 0;                                 // that the campaign would take; and that will be left of the summer once they stand there. days 0: no way there by land
};
struct View {
    int32_t day = 0;                                            // of the calendar
    Side side[kPowers];
    int32_t seen[kPowers][kPowers] = {};                        // [by][of]: day30 as by's reports have it; 0: from Side, by the eyes of Power::sees
    int16_t border[kPowers] = {};                               // tenths of divisions the player's state shows at each power's border
    Outlook outlook[kPowers];
    Bits near[kPowers] = {};                                    // who has a border with whom. Not saved: made anew with every view
    Bits stands[kPowers] = {};                                  // whose land or whose troops touch the land of each: Germany at the Pyrenees. Not saved either
    std::vector<Can> can[kPowers];                              // of each: what its supreme command says of the wars it thinks of. Not saved either
    const Can* answer(int by, int foe) const { for (auto& c : can[by]) if (c.foe == foe) return &c; return nullptr; }
    Held held;                                                  // questions whose land the claimant holds, by number
    // What decides how a war can end, src/peace: whether anybody has said so (else data/states/terms.tsv does, by name); of whom each wants the whole country and no government left there; who would never ask;
    // whose ships and lands over the sea would go on fighting beside another. Not saved.
    bool ruled = false;
    Bits whole[kPowers] = {}, silent, overseas;
    std::map<int, int> bled;                                    // by question, of a fight on a border: by how many per cent the claimant has lost more men than the others, or fewer. Not saved: made anew every day
    int8_t one[kPowers];                                        // with whom it has declared itself one state, -1
    View() { std::fill(std::begin(one), std::end(one), int8_t(-1)); }
};

// ---- What comes out -------------------------------------------------------------------------------------------------
enum class What : uint8_t { Told, Protest, Cover, Partial, General, StandDown, Demand, March, Confer, Yield, Refuse, Settle, CallOff, Vouch, War, Ask, Again, Plea, Truce, LayDown, Decree, Word, Peace, Pass, Shut, Side, Order, Step, Seek };
// Word: something said between two governments, and no more. Peace: `by` and `about` fight no more, and each goes back behind its border. Pass, Shut: troops of `about` may cross the land of
// `by`, or not any more. Side: the two fight the same enemy and are allies from now on.
// Order: to whoever runs the war, text: drill, staff, works (along the border with about), send (to about); row: how much. Step: of a path, done or failed; row: which, due: 1 done, 0 not.
// Told: a row of acts.tsv without a deed of its own. Settle: land changes hands as `question` says. March: troops of `by` are to walk in.
// Plea: `by` asks `about`, the player's state, for terms; an answer by order(), and silence is yes. Truce: `by` fights no more, each stays where he stands.
// Seek: `by` asks `about` for terms and there are some to be had: they sit down at a table (src/peace), and what is signed there comes back by agreed().
// LayDown: the army of `by` goes into captivity; its government has gone abroad or gives way.
// Ask: the player's own state wants to do this row in Act::due days; answer() says yes, not yet or no, and silence is yes.
struct Act { int32_t day = 0; int8_t by = -1, about = -1; What what = What::Told; int16_t question = -1, row = -1; int32_t due = 0; std::string text; };
enum class Reply : uint8_t { None, Go, Later, No };

struct Sum {                                                    // tenths of points
    int will = 0, stake = 0, word = 0, alarm = 0, deed = 0, company = 0, fear = 0, trouble = 0, temper = 0;
    int firm() const { return will + stake + word + alarm + deed + company - fear - trouble + temper; }
};
struct Urge { int aim = 0, want = 0, chance = 0, fear = 0, unready = 0, burden = 0, leaning = 0, ground = 0, time = 0; int all() const { return aim + want + chance - fear - unready - burden + leaning + ground + time; } };        // ground: whether an army can march, and for how long; time: whether it works for it
// What there is between two governments, as everybody can see it, and what one thinks of another: dealings.cpp.
enum class Bond : uint8_t { None, Allied, Guaranteed, Friendly, Wary, Hostile, War, Held, kBonds };       // Held: the one has taken the other
struct Cause { int weight = 0; std::string text; bool common = false; };          // common: it holds for everybody in such a case, and stands last            // tenths of points: how much it draws the one to the other, below 0 how much it parts them
// What one government can propose to another, or do to it, beside the crises. Vouch, Leave, Warn and Renounce are done and need no answer; the others are asked, and answered in some days.
struct Deal {
    enum Kind : uint8_t { Vouch, AskWord, Alliance, Pact, Passage, Join, Peace, Leave, Warn, Renounce, Terms, kKinds } kind = Vouch;
    int8_t by = -1, to = -1;
    int8_t about = -1;                                          // Vouch, AskWord: against whom, -1 anybody. Join: against whom. Warn: whose land. Leave: whom we leave to it
    int16_t question = -1;                                      // Leave, Warn: over what, -1: an attack. Terms: the row of terms.tsv
    bool operator==(const Deal& o) const { return kind == o.kind && by == o.by && to == o.to && about == o.about && question == o.question; }
};
struct Answered {                                               // how somebody weighs a deal
    std::vector<Cause> terms;                                   // the heaviest first
    int sum = 0;                                                // tenths; from 0 on it says yes
    uint8_t sure = 0;                                           // of the forecast: as States::Report::Sure
    bool yes() const { return sum >= 0; }
};
struct Tie { Bond bond = Bond::None; std::string why; };
struct Pledge { int8_t to = -1, against = -1; int size = 0; };  // size below 0: bound not to act against `to`
struct Wish { int question = -1; bool aloud = false; };         // aloud: it has asked for it before the world. Else it is said to want it
constexpr int kProtest = 100, kCover = 250, kPartial = 420, kGeneral = 550, kFight = 600, kWar = 750;       // firm at which it does so

class States {
public:
    std::shared_ptr<const Data> data;
    int32_t player = -1;                                            // whose acts are asked for and not simply done; -1: nobody's
    int32_t leaning = 100;                                          // per cent of the leaning towards history's month. 0 in a test: the rules must carry it alone

    States() { forgetAfter(); }
    void begin(std::shared_ptr<const Data> d, int day, uint64_t seed);
    std::vector<Act> morning(const View& v);
    void answer(int row, Reply r, int days = 0);                // of the player to an Ask
    struct Paper { int row; int32_t due; };
    // An act that is a choice between offers (Moscow, August 1939): what lies on the table, and which of them his government would take. choose() before answer(Go).
    std::vector<int> offers(int row) const;
    int more(int power) const;                                  // per cent that answers of the player add to its pace today
    int pointsOf(int offer) const;                                // what speaks for it today
    int pledged(int by, int to, int against) const;             // what was signed, whatever it is worth today
    int would(int row) const;
    void choose(int row, int offer);
    void befall(int row) { if (done_[size_t(row)] < 0) carry(row); }           // it comes today, whatever anybody thinks: for tests
    void shelve(int row) { if (asked_[size_t(row)] >= 0 && data->acts[size_t(row)].power != player) asked_[size_t(row)] = -1, wait_[size_t(row)] = last_.day + 60; }        // its staff has nobody to send: not in the next two months
    std::vector<Paper> prepares(int power) const;               // what any government has resolved and is getting ready for, and the day: its own staff knows it, nobody else
    std::vector<Paper> asks() const;                            // what lies on his desk unanswered: rows of acts.tsv, and the day on which it is done, silence being yes
    // The player's own hand in a crisis of his state: the day set is moved, the claim dropped, force used at once. What governments do about it follows.
    void set(int question, int32_t day);                        // not before three days from now
    void drop(int question);
    // Steps of a crisis of his state that are his to decide, from some days before. Without an order the Chancellery does what `force` says.
    struct Choice {
        int question = -1;
        enum Kind : uint8_t { Day, Offer, Back, Terms, Stand, Raise, Host, Sue, Case, Answer } kind = Day;    // the day he set has come: attack, or let it rest; a conference offers less than all: attack all the same, or sign; somebody demands that the troops go back: stay, or go; an enemy asks for terms: fight on, or accept; somebody else attacks, and his government has come to the point of war over it: declare it, or stay out; in a crisis of others his government would call men up (Choice::rung), or a conference; his own government would ask the enemy for terms: ask, or fight on; a crisis of others that concerns him has begun, and his government goes no further than Choice::rung: he can; a demand is made on him, or a conference lays its terms before him, or troops walk in and his government would let them: refuse, or give way
        int8_t with = -1;                                       // whom it is about: the target, the host, the one who demands it
        int32_t due = 0;
        bool force = false;
        uint8_t rung = 0;                                       // Raise: 3 a part of the reservists, 4 the whole army, as Crisis::did
    };
    std::vector<Choice> choices() const;
    bool summoned(int question) const;                           // the player's own country has to answer a demand, and has not yet
    // Stand can be put off once, by three days: whoever was promised something remembers it. And while somebody else's war or march lasts he can order either without having been asked.
    void wait(int question);
    // Of his own accord. An act of his state that is possible today lies on his desk from now on and is done on its day; never a crime of the state. And in a crisis of
    // others he can go further than his government would: call up a part (3) or the whole army (4). Whoever judges the case sees it.
    // The question of the quarter that lies before him: at most one, two weeks long, and none while a crisis of his own is open or another was asked within two weeks.
    struct Before { int matter = -1; int32_t due = -1; };
    Before before() const { return {matter_, matterDue_}; }
    void middle(int row);                                       // the middle answer to an act: another course, or a delay
    void settle(int matter, int answer);                        // at once. -1: it is left as it is
    void lay(int matter) { const auto& m = data->matters[size_t(matter)]; matter_ = matter, matterDue_ = last_.day + m.days, lastAsked_ = last_.day; }      // that paper lies on his desk now, whatever it needs: for a test that wants to see it
    void suffer(const std::vector<Effect>& l, int by) { for (auto& e : l) effect(e, by); }        // all of that, now: for a test of what follows from it
    bool offered(int matter, int answer) const { const auto& a = data->matters[size_t(matter)].answers[size_t(answer)]; return (books || !a.books) && holds(a.when, last_); }          // some wait for the books of a country that has none yet, or for the world to be so
    bool askable(int matter) const;
    void carry(const std::vector<Effect>& l) { if (player >= 0) for (auto& e : l) effect(e, player); }        // what he has set going on the map himself
    bool awaits(Effect::Kind k) const { for (auto& [day, e] : later_) if (e.kind == k && e.by == player) return true; return false; }        // something of his that is under way
    int whole(int p) const { for (size_t i = 0; i < data->rifts.size(); ++i) if (!data->rifts[i].over && Data::rifted(i) == p) return data->rifts[i].of; return -1; }        // of a half that has broken away: from whom; else -1
    bool his(const Data::Matter& m) const { return m.other ? whole(player) == m.power : m.power == player; }
    int answered(int matter) const { const int s = settled_[size_t(matter)]; return s == kLeft ? s - 1 : (s & (kAgain - 1)) - 1; }         // the last time, -1: not yet
    static constexpr uint8_t kAgain = 64, kLeft = 255;          // in settled_: it may be put again; left as it is, for good
    bool closed(int matter) const { const uint8_t s = settled_[size_t(matter)]; return s && (s == kLeft || !(s & kAgain)); }
    bool books = false;                                         // is an economy kept for the player's state? Told by whoever runs the war, every morning
    std::vector<int> may() const;
    bool undertake(int row);
    void stop(int row) { if (asked_[size_t(row)] >= 0 && own(row)) asked_[size_t(row)] = -1, wait_[size_t(row)] = last_.day + 60; }        // what he has begun himself. He may begin it again any day; his government leaves it alone for two months
    bool asksFor(int row) const { return asked_[size_t(row)] >= 0 && !own(row); }                  // his government has asked for it
    bool own(int row) const { return signed_for_[size_t(row)] == 2; }        // he has taken it up himself, nobody has asked him
    std::vector<std::pair<int, uint8_t>> steps() const;         // question, rung
    bool step(int question, uint8_t rung);
    int leadOf(int row) const;                                  // days from the decision to the deed
    bool vouched(int p, int question, int by) const;            // has it given its word to whom `by` asks?
    bool waited(int question) const { return crises_[size_t(question)].mine & 8; }
    void order(int question, Choice::Kind kind, bool force);    // for this one step; it is off his desk then, and carried out on its day
    void force(int question);
    // Somebody attacked somebody, and it was not this library's doing: the player's state, or a war the map brought about. Who stands by the victim follows.
    void attacked(int by, int target);
    void refused(int by, int target);                           // the player does not want what was planned against this one: whatever is open between them rests
    void show(const View& v) { last_ = v; }                     // for questions between two mornings
    const View& view() const { return last_; }
    // After a war has been opened: what a view has and no file keeps, of today. Without it Germany and Belgium are "far apart" until the next morning.
    void renew(const View& v) { for (int p = 0; p < kPowers; ++p) last_.near[p] = v.near[p], last_.stands[p] = v.stands[p], last_.can[p] = v.can[p], last_.whole[p] = v.whole[p]; last_.ruled = v.ruled, last_.silent = v.silent, last_.overseas = v.overseas; }
    std::vector<int> wouldFight(int by, int target) const;      // who would, for the target, if it were attacked now: nobody's temper is known
    // Would it take up arms if it were attacked now, or give way within hours as Denmark did?
    bool resists(int p, int against) const;
    // How firmly it goes on fighting him, tenths: as firm as it was when it was attacked, and what the war has done to it since, to be taken off.
    Sum endures(int p, int against) const;
    int stays(int p) const;                                     // what speaks for going on from what is left, against giving up: tenths of points
    int worn(int p) const;
    bool joined(int p, int with, int against) const;            // by an act of its own that goes to war at his side: italyenters, "war:DE-FR"
    bool stands(int p, int with, int against) const { return with != against && (joined(p, with, against) || joined(with, p, against) || promised(p, with, against) >= 12 || promised(with, p, against) >= 12 || stake(p, data->on(with)) >= 250); }      // are they on one side against him?
    int word(int p, int to, int against) const { return p == to ? 0 : std::max(promised(p, to, against), stake(p, data->on(to)) / 10); }        // how firmly it is bound to help him, points: what it has signed, or what he is worth to it
    // He can also begin one himself, whatever the Chancellery thinks. What has to be so still has to be so.
    bool claim(int question);
    std::array<Months, kPowers> months{};                       // by power, of its country. Of the map, not saved
    int32_t daySet(int question, int32_t from) const;           // which day would be set if the demand were made on that one

    bool holds(const Facts& f) const { return holds(f, last_); }
    bool holds(const Fact& f) const { return holds(f, last_); }
    int will(int of) const { return will_[of]; }
    int alarm(int by, int of) const { return alarm_[by][of]; }
    void startle(int by, int of, int points);                   // more alarm at once, for a deed that no table has: a ship beyond a treaty
    bool sees(int by, int of, int size);                        // his troops at its border that were not there before, tenths of divisions: once a week. Did its alarm rise?
    int pace(int power) const;                                  // per cent at which it runs its programmes: 70 to 150
    Sum sum(int power, int question) const;                     // as it stands today
    Urge urge(int row) const;
    Urge offensive(const Push& a) const;
    bool dares(int power, int foe, int urge) const;             // once a week: does its government resolve it?
    int gained(int power) const;                                // the day of its last gain, or the first of all
    int pressure(int last) const;                               // of a war in which nothing happens on whoever is blockaded, tenths
    int chance(int urge) const;                                 // of a week, in millionths
    int expected(int power, int question, int deed, bool pressed, const View& v);        // the firmness an outsider would reckon with in such a case, tenths: for tests
    // What our diplomats report of it: nobody abroad knows its temper, so it is said how sure they are. This is what a player may see.
    struct Report { uint8_t stand = 0; enum Sure : uint8_t { Guess, Likely, Certain } sure = Guess; std::string text, does; std::vector<std::string> why; };       // stand: as Crisis::stand
    Report report(int power, int question) const;
    Report forecast(int power, int question, bool force = false) const;        // before a claim is made: what it would do if the player's state went at it now; with `force` not by a demand but by an attack
    std::string the(int power) const;                           // "the Soviet Union"
    std::string The(int power) const;
    std::string says(int power, int question) const;            // "France waits for Britain; a caretaker cabinet"
    std::string why(int power, int question) const;             // every term
    std::string whyRow(int row) const;                          // of an act: its urge, and for a claim who would come in
    enum Stage : uint8_t { Quiet, Asked, Talks, Conference, Agreed, Marched, Fighting, Settled, Taken, Dropped };
    struct Crisis {
        Stage stage = Quiet;
        uint8_t deed = 0;                                       // 0 a demand; 1 a day set, or a march nobody resists; 2 force; 3 force in spite of an accepted offer
        int8_t claimant = -1;                                   // who asks: of the question, or whoever attacks
        int8_t host = -1;                                       // who called the conference
        uint8_t pressed = 0, warned = 0, fought = 0, called = 0, order = 0;
        uint8_t mine = 0;                                       // of the player where he is neither claimant nor target: 1 his government wants war and he has been asked, 2 he stands by it, 3 he stays out; +8 he has put it off. Where he is the target: 4 he refuses, 5 he gives way, 0 his government answers
        int32_t mineDue = -1;
        uint8_t rise = 0, limit = 0;                            // of the player in a crisis of others: the rung his government wants to go to and has asked him for; and one more than the highest he allows, 0: any
        uint8_t brief = 0;                                      // the player has been told of this crisis of others, 2: and has answered
        uint8_t floor = 0;                                      // what he has done of his own accord: he is seen to stand there at least
        uint8_t table = 0;                                      // the conference he could call: 1 he has been asked, 2 he does not want it, 3 he does
        int32_t riseDue = -1, tableDue = -1;       // the target's friends ask it to give way; the claimant has been told to go back by a day
        int32_t opened = -1, due = -1, moved = -1;              // moved: the day of the last change of stage
        int32_t from = 0;                                       // it may not begin again before this day
        uint32_t news = 0;                                      // what everybody last judged by
        uint8_t stand[kPowers] = {}, first[kPowers] = {}, did[kPowers] = {};       // 0 nothing .. 5 war: what each is ready for, what it had seen of the others when it decided, and what it has done
    };
    const Crisis& crisis(int question) const { return crises_[size_t(question)]; }
    int since(const std::string& fact) const;                   // the day a row or an offer came true, -1

    // ---- dealings.cpp: one government and another. All of it out of what is reckoned with, in words for whoever leads the player's state.
    std::vector<Cause> regards(int by, int of) const;           // what `by` thinks of `of`, the heaviest cause first
    int regard(int by, int of) const;                           // all of it together
    bool greater(int p, int than) const;
    Tie tie(int a, int b) const;                                // the same from both ends
    std::vector<Pledge> pledges(int by) const;
    std::vector<Wish> wishes(int p) const;
    int dreads(int p, int next = 0, bool all = false) const;    // whom it fears most, -1; next 1: and after that one. all: also whoever lies beyond the sea and is not at war with it: for its page
    std::vector<std::pair<int, int>> fightsFor(int p) const;    // whom it would fight for, by what an outsider reckons, and against whom: each against the one he has most to fear from
    bool pact(int a, int b) const;                              // they have signed not to attack each other, and it holds
    std::string leader(int p) const;
    // Who governs because of what has happened, and not by the calendar: a head of state who gave land away without a fight, or lost a war, may be gone. A function of the world and its seed, nothing is saved.
    // day: since when.
    const Data::Leader* successor(int p, int* day = nullptr) const;
    bool mayFall(int p) const;                                  // for land given away without a fight, as far as anybody can tell beforehand
    std::string succession(int p) const;                        // told on the morning on which it happens; "" on every other
    // What can be done, how it would be answered, and doing it. The same rules for every government; `by` is the player's in what he does, and whoever has a mind to it else.
    static constexpr int kAnswer = 3, kLies = 10, kOnce = 90;   // days until an answer; that a proposal lies on the player's desk; and in which the same question has the same answer. Ours
    std::vector<Deal> deals(int by, int to) const;              // that would change anything today
    Answered weigh(const Deal& d, bool quiet) const;            // how d.to weighs it; quiet: as whoever stands outside reckons it, without its temper
    std::string asked(const Deal& d) const;                     // why it cannot be asked today: it lies there, or has been answered and nothing has changed. "": it can
    bool propose(const Deal& d);                                // or do it, where it needs no answer
    struct Talk { Deal deal; int32_t id = 0, day = 0, due = 0, sum = 0; uint8_t said = 0; };          // said: 0 it lies there, 1 yes, 2 no, 3 no word came, or what it was about is over
    const std::vector<Talk>& talks() const { return talks_; }
    struct Signed { int kind, a, b; };                          // of treaties: kind as in Treaty
    std::vector<Signed> treaties() const { std::vector<Signed> l; for (auto& t : treaties_) l.push_back({t.kind, t.a, t.b}); return l; }
    void sign(const Deal& d);                                   // it is agreed: what follows. Asks nobody
    bool atPeace(int p, int with) const;                        // they have made peace alone within a year: p does not take up arms against him again over what others fight about
    bool reply(int id, bool yes);                               // of the player to what was proposed to him
    struct Mind { int wants = 0, hopes = 0; };                  // tenths: from 60 on d.by wants it enough to ask; what it expects d.to to think of it
    Mind mind(const Deal& d) const;
    bool mute = false;                                          // nobody but the player proposes anything: for measuring. Not saved
    std::vector<Cause> reasons(const Deal& d) const;            // why d.by wants it: what it said when it asked
    std::string asks(const Deal& d) const;                      // "offers us an alliance"
    std::string titleOf(const Deal& d) const, costOf(const Deal& d) const;           // in words for the player, whoever proposes it
    bool warned(int by, int to, int about) const;
    int heldBy(int p) const;                                    // who has it in his hands, -1
    // ---- rift.cpp: a state splits in two, and is one again
    int divide(const Data::Rift& r);                            // the new power, -1: there is no room
    void unite(size_t rift, bool won, const std::vector<int>& helpers);         // won: the one that broke away is left. helpers: powers that helped whoever has won
    // ---- after.cpp: how a war ends, and what was signed
    bool tables = false;                                        // there is a table to sit down at: whoever runs the war says so. Not saved
    Data::Ending ending(int loser, int victor) const;           // what the victor is content with: by the rule where the view has it, else by the row of terms.tsv
    struct Signing { Bits first = {}, second; int chair = -1; bool armistice = false; int cost[kPowers] = {}; std::vector<int> given; Bits lonely = {}, elects; int8_t governs[kPowers]; Signing() { std::fill(std::begin(governs), std::end(governs), int8_t(-1)); } };      // cost: tenths of points, what it took from each; given: questions whose land goes over; lonely: who gives up his allies; elects: who gets another government by a vote; governs: who chooses the government of whom
    void agreed(const Signing& a);
    void governed(int p, int by) { governs_[p] = int8_t(by); }  // -1: by itself again
    void refusedTerms(int p, int days) { pled_[p] = last_.day + days; }          // it does not ask again so soon
    bool rests(int p) const { return last_.day < pled_[p]; }    // it has just been refused, or nothing came of it: not before that day again
    void seated(int p) { std::erase_if(pleas_, [&](const Plea& x) { return x.by == p; }), refusedTerms(p, 14); }          // they sit at the table already
    void anger(int by, int of, int size) { if (by >= 0 && of >= 0 && by != of) alarm_[by][of] = int16_t(std::clamp(alarm_[by][of] + size, 0, 800)); }      // tenths; below 0: it trusts it more
    int32_t warSince(int p) const { return atWar_[p]; }
    int32_t replaced(int p) const { return replaced_[p]; }      // the day a treaty put another government in the place of its old one, -1: never. That one claims nothing and commits none of its deeds
    bool afterwards() const { return std::any_of(std::begin(governs_), std::end(governs_), [](int8_t g) { return g >= 0; }) || std::any_of(std::begin(replaced_), std::end(replaced_), [](int32_t d) { return d >= 0; }); }
    template <class A> void visitAfter(A& a) { for (int p : a.powers) if (auto& g = governs_[p]; true) { a.number(g); if (g < -1 || g >= kPowers) a.ok = false, g = -1; } for (int p : a.powers) a.number(replaced_[p]); }
    void forgetAfter() { std::fill(std::begin(governs_), std::end(governs_), int8_t(-1)), std::fill(std::begin(replaced_), std::end(replaced_), int32_t(-1)); }
    bool bound(int p, int to) const;                            // by a pact not to act against him, whatever he does to others
    int trusts(int by, int of) const;                           // below 0: how little the word of `of` counts with it, for what it has done
    int hollow(int p) const { return hollow_[p]; }              // warnings it did not follow
    template <class A> void visitDealings(A& a);                // a part of its own in the save of the campaign, and only if there is something in it
    bool dealt() const;
    // ---- paths.cpp: long aims, one step after another.
    struct Walk { enum State_ : uint8_t { Open, Taken, Done, Failed, Left } state = Open; int32_t since = -1, moved = -1; int8_t why = -1; };          // moved: the day of the last step, or of its end; why: which of Path::fails, -1: a step failed
    struct Stride { enum : uint8_t { Nothing, Going, Asking, Refused, Lost } state = Nothing; int32_t due = -1, from = -1; };          // from: the day it was begun, or asked
    const Walk& walk(int path) const { return walks_[size_t(path)]; }
    const Stride& stride(int step) const { return strides_[size_t(step)]; }
    bool here(int step) const { const auto& s = data->steps[size_t(step)]; return s.start.empty() || data->start.starts_with(s.start); }       // of this start
    int doneOn(int row) const { return done_[size_t(row)]; }    // the day, -1
    void begun(int row) { if (row >= 0 && done_[size_t(row)] < 0) done_[size_t(row)] = last_.day; }        // it is so from today on, and nothing else follows: for tests
    bool skirmish(int question) const { const int by = crises_[size_t(question)].claimant; return by >= 0 && data->far(by) && (data->questions[size_t(question)].limited == 1 || colony(question)); }        // troops have gone in where two are not at war, and may shoot at one another for weeks: Campaign::affrays
    void marches(int q) { Crisis& c = crises_[size_t(q)]; c = {}, c.claimant = data->questions[size_t(q)].claimant, c.stage = Marched, c.moved = c.opened = last_.day, c.called = 1, c.warned = 2, c.due = last_.day + 20; }       // tests: its troops have gone in today, as strike() has it for a fight on a border
    bool stepped(int step) const;                               // it is done, by whatever hand
    int next(int path) const;                                   // the step that would come now, -1: none is left
    // Why it cannot be begun today: "" it can. barred: the path it is on is shut for good, or by another
    std::string shut(int step) const;
    std::string barred(int path) const;
    bool begin(int step);                                       // of the player
    bool leave(int path);                                       // another course
    int odds(int step) const;                                   // per cent, today
    Deal deal(int p, const Data::Ask& a) const;                 // what would be asked; kind kKinds: it cannot be
    bool granted(int p, const Data::Ask& a) const;              // it is so already
    std::vector<Data::Ask> asked(int step) const;               // everybody it would ask
    Answered answers(int step, const Data::Ask& a) const;       // what he would say, if all of them were asked today
    bool keepsTo = false;                                       // governments led by the computer keep to history's path, for measuring. Not saved
    int course(int p) const { return course_[p]; }              // the path a government led by the computer has chosen, -1: history's
    std::string said(const Fact& f, int p, bool no) const;      // a condition in words
    int ended(int p) const;                                     // the day since which a state that did what the record tells is no more, -1
    template <class A> void visitPaths(A& a, bool reads = false);
    bool walked() const;
    bool soundPaths() const;
    void forgetPaths();
    bool soundDealings() const;
    void forgetDealings() { talks_.clear(), treaties_.clear(), warnings_.clear(), talked_ = 0, std::fill(std::begin(hollow_), std::end(hollow_), uint8_t(0)); }
    std::string us(int p) const { return p == player ? "us" : the(p); }
    std::string we(int p) const { return p == player ? "we" : the(p); }
    std::string our(int p) const { return p == player ? "our" : "its"; }

    // For how many powers there is room in what is written: 32 as long as there are no more, else as many as there are. had: of the war that was opened last.
    Seats width() const { return !data || (data->own() <= 32 && data->rifts.empty()) ? Seats{} : Seats{data->own(), int(data->rifts.size())}; }
    Seats had;
    std::vector<uint8_t> save() const;
    bool load(const std::vector<uint8_t>& bytes, std::shared_ptr<const Data> d, std::string* why = nullptr);        // also of a program whose tables had fewer rows, or others. why: what a player can be told when it is a later one's, else empty
    int standsNow(int row) const { return row < 0 || size_t(row) >= moved_.size() ? row < 0 ? row : -1 : moved_[size_t(row)]; }
    uint64_t hash() const;

private:
    template <class A> void visit(A& a);
    std::vector<uint32_t> rowsNamed(int which) const;           // 0 acts, 1 offers, 2 matters, 3 paths, 4 steps: their names as numbers
    std::vector<int> rowsOf(const std::vector<uint32_t>& saved, int which, bool names) const;
    std::vector<int> moved_;                                    // of the war that was opened last: where each of its rows of acts stands now
    uint32_t roll(int who, int purpose, int k = 0) const;       // a function of seed, arguments and nothing else
    int spread(int who, int purpose, int k, int size) const;    // normal, tenths
    bool holds(const Facts& f, const View& v) const;
    bool holds(const Fact& f, const View& v) const;
    int seen(int by, int of) const;                             // tenths of divisions
    int fear(int by, int of, Bits with) const;
    // Whether `p` stands in the sums of `by`. An ocean lies between the powers of the chart and those beyond it: one of these counts for one of those once they are at war, and not before. Among themselves
    // everybody counts, and for those beyond everybody of the chart too.
    bool counts(int by, int p) const { return !data->far(p) || data->far(by) || last_.side[by].foes.has(p); }
    int promised(int by, int to, int against) const;
    int stake(int power, int question) const;
    int trouble(int power) const;
    std::string because(int p, int q) const;
    std::string over(int q) const;
    std::string does(int p, const std::string& rest) const;     // "Germany" + " drops its claim", and of the player's own state "We drop our claim"
    std::string told(const std::string& text) const;    // a sentence of the tables, as the player's state reads it
    struct Speech { std::string does; std::vector<std::string> why; };          // " will fight for Poland", {"it gave Poland its word", "it no longer trusts Germany"}: the reasons are joined by phrase.hpp
    Speech speech(int power, int question, const Sum& s, const Crisis& c, int sure = Report::Certain, bool ahead = false) const;
    std::string words(int power, const Speech& t) const;
    Sum sum(int power, int question, const Crisis& c, int deed, const uint8_t* stands, bool quiet) const;       // quiet: without its temper, which nobody outside knows
    void judge(int question, const Crisis& c, int deed, bool quiet, uint8_t* first, uint8_t* stands, int* firm) const;
    void expect(int question, const Crisis& c, bool asking, uint8_t* first, uint8_t* stands, int* firm) const;
    uint32_t news(int question) const;
    void event(const std::string& id, int about);
    void act(What w, int by, int about, int question, int row, std::string text, int due = 0);
    void open(int question, int claimant, int row);
    void go(int question);                                      // a crisis, one day on
    void look(int question);
    void mine(int question);                                    // the player's state in a war of others
    void letDown(int power, int question);                      // it had promised more than it does
    bool fights(int question, int deed);
    void strike(int question, int deed);
    // Fights far from the chart that make no war between two states: a border fight (`limited` 1) that a power beyond it begins, and what such a power wants of a colony whose master sits in Europe.
    // On its day it is decided by what stands there: the claimant has a fifth of his army for it, the other all of his, and half of those to whom it matters as much as a buffer does. Ours
    bool colony(int question) const { const auto& k = data->questions[size_t(question)]; const int by = crises_[size_t(question)].claimant; return by >= 0 && k.target >= 0 && data->far(by) && !data->far(k.target) && k.form != Question::Attack; }
    bool prevails(int question) const;
    void yield(int question);
    void home(int question);
    void callOff(int question);
    void taken(int question);
    void war(int by, int against, int question, const std::string& text);
    bool chosen(int question, Choice::Kind kind, bool force);
    int nerve(int question, bool offered) const;                // of the claimant, tenths: from kFight on he uses force
    int risk(int claimant, int question, bool asking) const;    // what he is told he would meet, tenths: if he puts his demand, or if he goes at it
    int heeds(int claimant, int risk) const;
    int unready(int claimant, int question, Bits whole = {}) const;        // whole: whom it is made to get at
    int calm(int by, int of) const;
    struct Plea { int32_t due = 0; int8_t by = -1, to = -1; uint8_t ending = 0, order = 0; };
    // dealings.cpp
    struct Treaty { uint8_t kind = 0; int8_t a = -1, b = -1; int32_t day = 0; };         // kind: 0 a pact not to attack, 1 troops of b may cross the land of a, 2 an old pact between them is over, 3 they are allies, 4 they have made peace while others fought on
    struct Warning { int8_t by = -1, to = -1, about = -1; uint8_t over = 0; int32_t day = 0, due = -1; };            // due: the day by which it has to be followed; over: 1 followed, 2 not, 3 nothing came of it
    void dealing();                                             // once a day
    void minds();
    int endingOf(int loser, int victor) const;                  // the row of terms.tsv that counts between them, -1
    void put(const Deal& d);                                    // a question goes out: the answer comes in some days
    void close(Talk& t, bool yes);                              // the answer, and what follows
    void renounce(int by, int to);
    void hush(int a, int b);                                    // what was signed between them is over: war, or one of them is gone
    std::vector<Talk> talks_;                                   // those that lie open, and what was answered in the last year
    std::vector<Treaty> treaties_;
    std::vector<Warning> warnings_;
    uint8_t hollow_[kPowers] = {};
    int32_t talked_ = 0;                                        // numbers for them
    void ends();                                                // who can fight no longer asks for terms
    void conclude(int by, int to, const Data::Ending& e);
    std::string plight(int p, int against) const;
    bool aims(const Row& a) const;
    void row(int r);
    void carry(int r);

    int32_t begins_ = 0;
    uint64_t seed_ = 1;
    View last_;
    std::vector<int32_t> done_;                                 // [row]: the day it happened last, -1
    std::vector<int32_t> chosen_;                               // [offer]
    std::vector<int32_t> asked_, wait_;                         // [row]: the day an Ask is due; not before this day
    std::vector<int32_t> picks_;                                // [row]: the offer the player has taken, -1
    std::vector<uint8_t> signed_for_;                           // [row]: the player has said yes to it
    std::vector<Crisis> crises_;
    int16_t alarm_[kPowers][kPowers] = {}, will_[kPowers] = {}, dread_[kPowers] = {};
    int16_t word_[kPowers][kPowers] = {};                       // given since the start
    int8_t wordAgainst_[kPowers][kPowers] = {};                 // and against whom, -1: anybody
    int32_t slow_[kPowers] = {};                                // the day it kept somebody waiting who had its word
    int32_t backed_[kPowers] = {};                              // the day it last let somebody down
    Bits released_[kPowers] = {};                               // those whose old alliance with it is worth nothing any more
    uint8_t broken_[kPowers] = {};                              // signatures broken
    int32_t signed_[kPowers] = {};              // the day of the last agreement it signed over a claim of its own, until it breaks it
    int32_t atWar_[kPowers] = {}, pled_[kPowers] = {};          // the day its war began, -1; it does not ask again before this day
    struct Boost { int8_t power = 0; int16_t percent = 0; int32_t until = 0; };
    void matters();                                             // asks the next one, or takes silence for an answer
    std::vector<int> joinsAgainst(const Row& a) const;          // a state joins a war (Row::Join): whom it has against it today
    bool stillJoins(const Row& a) const;                        // and whether it does so at all, on the day for which it was prepared
    void effect(const Effect& e, int by);
    // paths.cpp
    void paths(), chooses(int p), strideOn(int p, int path), done(int step), lose(int path, int why, const std::string& text);
    bool start(int step);
    std::vector<Walk> walks_;                                   // [path]
    std::vector<Stride> strides_;                               // [step]
    int8_t course_[kPowers] = {};
    struct Weight { int8_t of = 0, to = -1; int16_t what = 0, size = 0; std::string text; };      // what: a question, for stakes_; a row, for urges_
    std::vector<Weight> stakes_, urges_, favours_;
    std::vector<std::pair<int32_t, Effect>> later_;             // what an answer does from a later day on
    std::vector<uint8_t> again_;                                // [row]: put off to the day in wait_, and comes back then
    int32_t matter_ = -1, matterDue_ = -1, lastAsked_ = -1000;
    std::vector<uint8_t> settled_;                              // [matter]: answer + 1
    std::vector<int16_t> extra_;                                // [offer]: points it has been given
    std::vector<Boost> boosts_;                                 // of the pace at which powers raise their armies
    int32_t replaced_[kPowers];
    int8_t governs_[kPowers];                                   // who chooses its government, -1: itself. Part 21 of the campaign's save
    Bits alone_;                                            // those whom the player's state has told to give way
    std::vector<Plea> pleas_;                                   // what lies before the player
    std::vector<Act> out_;
};
template <class A> void States::visitPaths(A& a, bool reads) {
    auto list = [&](auto& v, auto each) { auto n = uint32_t(v.size()); a.number(n); if (n > 100000) { a.ok = false; return; } v.resize(n); for (auto& e : v) each(e); };
    auto all = [&](auto&... v) { (a.number(v), ...); };
    // By their names, as the acts: paths and steps may have been added since.
    std::vector<uint32_t> names[2] = {rowsNamed(3), rowsNamed(4)};
    for (auto& l : names) list(l, [&](uint32_t& x) { all(x); });
    list(walks_, [&](Walk& w) { auto s = uint8_t(w.state); all(s, w.since, w.moved, w.why), w.state = decltype(w.state)(std::min<uint8_t>(s, Walk::Left)); });
    list(strides_, [&](Stride& t) { auto s = uint8_t(t.state); all(s, t.due, t.from), t.state = decltype(t.state)(std::min<uint8_t>(s, Stride::Lost)); });
    const auto toPath = rowsOf(names[0], 3, true), toStep = rowsOf(names[1], 4, true);
    if (walks_.size() == toPath.size() && strides_.size() == toStep.size()) {        // the same tables: nothing moves
        std::vector<Walk> w(data->paths.size());
        std::vector<Stride> t(data->steps.size());
        for (size_t i = 0; i < toPath.size(); ++i) if (toPath[i] >= 0) w[size_t(toPath[i])] = walks_[i];
        for (size_t i = 0; i < toStep.size(); ++i) if (toStep[i] >= 0) t[size_t(toStep[i])] = strides_[i];
        walks_ = std::move(w), strides_ = std::move(t);
    } else a.ok = false;
    for (int p : a.powers) if (auto& c = course_[p]; true) { all(c); if (c >= 0) c = int8_t(size_t(c) < toPath.size() ? toPath[size_t(c)] : -1); }
    for (auto* l : {&stakes_, &urges_, &favours_}) list(*l, [&](Weight& w) {
        all(w.of, w.to, w.what, w.size);
        if (l == &urges_ && !moved_.empty() && reads) w.what = int16_t(standsNow(w.what));
        auto n = uint32_t(w.text.size());
        all(n);
        if (n > 1000) { a.ok = false; return; }
        w.text.resize(n);
        for (char& c : w.text) all(c);
    });
}
// A is a writer or a reader with number(): the campaign's, src/campaign/save.cpp.
template <class A> void States::visitDealings(A& a) {
    auto list = [&](auto& v, auto each) { auto n = uint32_t(v.size()); a.number(n); if (n > 100000) { a.ok = false; return; } v.resize(n); for (auto& e : v) each(e); };
    auto all = [&](auto&... v) { (a.number(v), ...); };
    all(talked_);
    for (int p : a.powers) all(hollow_[p]);
    list(talks_, [&](Talk& t) { all(t.deal.kind, t.deal.by, t.deal.to, t.deal.about, t.deal.question, t.id, t.day, t.due, t.sum, t.said); });
    list(treaties_, [&](Treaty& t) { all(t.kind, t.a, t.b, t.day); });
    list(warnings_, [&](Warning& w) { all(w.by, w.to, w.about, w.over, w.day, w.due); });
}
}  // namespace states
