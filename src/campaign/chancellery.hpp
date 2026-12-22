// What the player's own government wants of him, as papers: an act it means to do (Campaign::asks), and in a crisis of its own making the day
// set, the conference's offer and whether to go back (states::States::choices). The texts of what is asked are data (data/states/papers.tsv);
// what is reckoned here is what army and works say to it. Nothing here decides or changes anything but sign().
#pragma once
#include "campaign.hpp"

namespace campaign {

struct Memo {
    std::string id, title, text;                                // "act:rhineland:75"; never used twice in a war
    int32_t due = 0;                                            // hour from which the standing answer holds
    int standing = 0;                                           // what the Chancellery does without him
    struct Answer { std::string word, price; };
    std::vector<Answer> answers;                                // none where the player is told and not asked: Campaign::playerDecides
};
std::vector<Memo> memos(const Campaign& c);                     // all that lie open today. Reckons a quarter of a year ahead: once a day is enough
bool sign(Campaign& c, const std::string& id, int answer);      // false: no such paper any more

}  // namespace campaign
