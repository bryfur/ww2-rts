#pragma once
// Commanders as people: docs/commanders.md. Who they were comes from data/oob and never changes; what becomes of them is this war's. Stored state is whole numbers.
// Included by campaign.hpp alone.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace campaign {

enum class Dial : uint8_t { Risk, Pace, Obedience, Craft, kDials };
enum class Craft : uint8_t { None, Armour, Plan, Defence, Mountains, kCrafts };        // the values of the last dial: the kind of plan he prefers

struct Man {                                                    // a row of commanders.tsv, or no more than a name out of the files of a start
    std::string id, name;
    uint8_t nation = 0;
    bool known = false;                                         // he has a row
    std::string rank[4];                                        // in January 1936, September 1939, May 1940, and the last he had; empty: not found
    int8_t grade[4] = {-1, -1, -1, -1};                         // of these in ranks.tsv
    int32_t born = 0, died = 0;                                 // days of the calendar, below 0 before 1936; 0: not known
    bool bornYear = false;                                      // only the year or the month is known
    std::vector<int32_t> posts;                                 // the days on which history has him in a command in the field
    int32_t taken = 1 << 29;                                    // the day his own state took him from his post, and what the news of it says: data/oob/purged.tsv
    std::string fate;
    std::string verdict, note, source;                          // verdict: what a court or an official body decided, in one word of tools/oob/wip/README.md
    struct Trait { int8_t value = 0; std::string why, source; } dial[int(Dial::kDials)];        // characters.tsv; no why: average, nothing is documented
    bool average() const { for (auto& d : dial) if (!d.why.empty()) return false; return true; }
};
struct People {
    std::vector<Man> men;
    struct Grade { std::string rank; std::vector<std::string> all; };           // the rank one is promoted to, and all of that grade
    std::map<std::pair<uint8_t, int>, Grade> ladder;            // [nation, grade]
    std::map<std::pair<uint8_t, int>, int> due;                 // [nation, Hq::level; 0 a division]: the grade that post asks for
    std::map<std::string, std::string> at;                      // [id of a staff or a division]: who has it in the files of this start
    std::map<std::pair<uint8_t, std::string>, int> byName;      // other spellings too
    std::map<std::string, int> byId;
    int named(uint8_t nation, const std::string& name) const { const auto it = byName.find({nation, name}); return it == byName.end() ? -1 : it->second; }
    int gradeOf(uint8_t nation, const std::string& rank) const;
    int dueFor(uint8_t nation, int level) const { const auto it = due.find({nation, level}); return it == due.end() ? -1 : it->second; }
};

struct Deeds {                                                  // out of the campaign's own account
    int32_t lost = 0, gone = 0;                                 // men killed, wounded and taken; divisions that are no more
    int32_t taken = 0, given = 0;                               // squares
    int32_t won = 0, beaten = 0;                                // battles, by who had the place in the end
    bool any() const { return lost || gone || taken || given || won || beaten; }
};
struct Officer {                                                // a man in this war, by his place in People::men
    enum State : uint8_t { Free, Serves, Fallen, Taken, Purged, kStates } state = Free;     // Purged: killed by his own state
    int16_t hq = -1, other = -1;                                // his post, and one he holds beside it
    int32_t unit = -1;                                          // or his division
    int8_t grade = -1;                                          // -1: his rank is not known
    uint8_t nation = 0;                                         // whom he serves; he goes with his troops when they change sides
    int32_t since = -1, raised = -1;                            // hours: in this post; when he was last promoted in this war
    Deeds all, here;                                            // in this war; in this post
    struct Past { std::string what; int32_t from = -1, until = -1; uint8_t how = 0; };           // how: Campaign::How
    std::vector<Past> past;
    struct Town { int32_t cell = -1, hour = 0; };
    std::vector<Town> towns;                                    // that his troops have taken, the last eight
};
struct Chair {                                                  // the post, by its place in Campaign::hqs
    bool had = false;                                           // somebody has led it in this war: else nobody is missed there
    int32_t empty = -1;                                         // the hour it lost him; -1: it has not
    int32_t seen = -1, seenAt = -1;                             // of a foreign one: whom the player's country believes there, and since when
};
}  // namespace campaign
