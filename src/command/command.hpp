// The supreme command: one sum for every country by which its fronts, its coasts, its allies and its home compete for the one army they all draw on. What it is shown goes in as Places, what it
// makes of them comes out as a Plan with a line for each. No map, files or clocks here (load.cpp alone reads the doctrine), whole numbers only, and no country is named: what differs between them is
// a row in data/command/doctrine.tsv. Why it is so: PLAN-strategy.md, section 2; how the war uses it: src/campaign/supreme.cpp, docs/campaign.md.
//
//   command::Plan p = command::make(doctrine, places, share, event);
//   p.lines[i].wants                                                     // strength that is to be at places[i]
//   command::because(p.lines[i], names)                                  // the sentence, made of the numbers of that line and of nothing else
//
// Points are kept in tenths, as in src/states. Strength is in whatever unit the caller has, one and the same for all.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace command {

// What a division is there for. Each has exactly one.
enum class Task : uint8_t { Keep, Hold, Prepare, Attack, Help, kTasks };          // Prepare: stands ready for an attack that has its day
// Home: what stays in the country, and the reserve. Front: an enemy. Gate: a neutral country he could come through. Watch: a neighbour at peace. Shore: an enemy across the water. Abroad: an ally's land over the sea.
enum class Kind : uint8_t { Home, Front, Gate, Watch, Shore, Abroad, kKinds };

struct Doctrine {                                               // data/command/doctrine.tsv
    std::string id, reason;                                     // "FR"; "*": whoever has no row
    int16_t safe = 110;                                         // per cent of what he could bring that has to stand at a place, ground and works counted, before its staff calls it held
    int16_t works = 100;                                        // per cent: how much it trusts ground, trenches and concrete
    int16_t home = 10;                                          // per cent of its divisions that stay in the country whatever happens
    int16_t ships = 100;                                        // per cent: how loath it is to send an army over the sea
};

struct Place {                                                  // a theatre, as the picture has it
    int16_t id = 0;
    Kind kind = Kind::Home;
    int16_t aim = 0, duty = 0;                                  // tenths of points: what it is worth to its government; what it has signed
    int32_t his = 0;                                            // what he could have there within some weeks. At home: what has to stay
    int16_t likely = 1000;                                      // thousandths: that he comes
    int32_t beside = 0;                                         // of friends, and of those who never leave (works' garrisons), ground counted
    int16_t ground = 100;                                       // per cent that ground, trenches and works make of whoever holds
    int32_t room = 1 << 28;                                     // more find no room there, or no bread
    int32_t here = 0, stays = 0;                                // ours there or on the way there; and those of them that cannot go: they attack, they have just come, their word is given
    int32_t takes = 0;                                          // an attack that is resolved there needs so much; 0: none is
    int32_t wish = 0;                                           // its government has a claim there that others may refuse: so much stands ready for it, if no front needs them more
    bool begun = false;                                         // it is on
    int16_t x = 0, y = 0;                                       // where, in squares of 8 km
    bool sea = false;                                           // only ships go there
};

struct Line {
    int16_t id = 0;
    Kind kind = Kind::Home;
    Task task = Task::Keep;
    int32_t here = 0, wants = 0, needs = 0;                     // as it is; as the plan has it; what would do
    int16_t aim = 0, duty = 0, threat = 0, worth = 0;           // of one more share there as the plan leaves it; worth 0: nobody else is needed
    int16_t ratio = 0;                                          // per cent: what he could bring against what holds there today, ground counted. At most 999
    int16_t with = -1;                                          // the place that most of what it gets comes from, or that most of what it gives goes to
    int32_t flow = 0;                                           // and how much of it that is
    int16_t next = -1;                                          // and the runner-up: who would have had the last share it gets
    int16_t turns = 0;                                          // per cent of what he has there now from which on more would go there; 0: not even at four times
};
struct Plan { std::vector<Line> lines; int32_t share = 0; int32_t moved = 0; };          // moved: strength that changes its place

constexpr int kChange = 80, kChangeAtOnce = 30;                 // what a move has to be better by than the plan that stands: always, and when something has happened

Plan make(const Doctrine& d, const std::vector<Place>& places, int32_t share, bool event = false);

// Could so much be brought together at that place, and what would it cost elsewhere?
struct Draw { bool can = false; int32_t has = 0; int16_t bare = 0, from = -1; };          // has: the most that could be there; bare: what the dearest share of it is worth where it stands, tenths; from: there
Draw draw(const Doctrine& d, const std::vector<Place>& places, int32_t share, size_t to, int32_t takes);

// ---- A shore in an enemy's hands, or in those of somebody one means to attack over the sea: the same for all, and for the one who has to guard it (shore.cpp, held against 1940 to 1944 by test_shores)
struct Coast {
    int16_t aim = 0, duty = 0;                                  // tenths of points: what it is worth to have it; what has been promised
    int32_t ours = 0, theirs = 0;                               // strength, in one unit for both: what is ashore after three days, and what it meets there by then, ground and works counted
    int32_t oursLater = 0, theirsLater = 0;                     // after a month: as many as can be brought and fed; whom he can send
    int16_t ships = 100, craft = 100;                           // per cent of what the first three days need that he has: steamers; landing craft, or a harbour that is entered by surprise
    int16_t sea = 0, sky = 0;                                   // 100 times the logarithm to the base of two of ours against theirs: warships that could be there, fighters that reach the place
    int16_t fed = 100;                                          // per cent of what those ashore need in the second week
    int16_t air = 0;                                            // per cent of the first three days that comes by air: no ship stops them
    int16_t hours = 24;                                         // at sea
    int16_t bare = 0, lost = 0;                                 // tenths: what the places are worth that it lays bare; thousandths of the men reckoned to be lost on the way
    bool surprise = false;                                      // he is not under arms, or nothing is known to him of it
};
struct Landing {                                                // tenths of points
    int16_t aim = 0, chance = 0, ships = 0, sea = 0, sky = 0, food = 0, surprise = 0, price = 0;
    int all() const { return aim + chance + ships + sea + sky + food + surprise + price; }
    static constexpr int kGoes = 600;                           // as for any attack
    bool goes() const { return all() >= kGoes; }
    enum What : uint8_t { Chance, Ships, Sea, Sky, Food, Worth, kWhat };
    What lacks() const;                                         // what speaks against it most: the one thing to be mended first
};
Landing shore(const Coast& c);

int log2of(int64_t a, int64_t b);                               // 100 times the logarithm to the base of two of a / b
int32_t needs(const Doctrine& d, const Place& p);               // strength of ours at which it is held
int worth(const Doctrine& d, const Place& p, int32_t there);    // of one more share when so much is there

// ---- In words (words.cpp) --------------------------------------------------------------------------------------------
struct Names {
    std::string foe, ally, through;                             // "Germany"; whom it helps; whose land lies between
    bool own = false;                                           // we, and not it
    bool capital = false;                                       // it lies close behind
    bool conquered = false;                                     // the land there is another's by right
    bool claim = false;                                         // its government asks something of whoever lives beyond
    bool safe = false;                                          // home: nobody can come there
};
std::string because(const Line& l, const Names& n);            // "Germany could bring twice what holds there, and the capital lies behind it"
std::string turn(const Line& l, const Names& n);               // "It would send more if Germany had half as many again there"; "" where they are moving already
std::string times(int percent);                                 // "one and a half times"
const char* words(Task t);

bool read(const std::string& file, std::vector<Doctrine>& out, std::string& error);        // load.cpp
const Doctrine& of(const std::vector<Doctrine>& all, const std::string& id);        // its row, or that of "*"
}  // namespace command
