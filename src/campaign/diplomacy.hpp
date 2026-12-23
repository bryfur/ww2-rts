// What a player sees of another country, and what he can do with its government: the words of src/ui/diplomacy.cpp. What governments think is reckoned in src/states
// (dealings.cpp); what an army looks like comes from our own reports. Nothing here changes the war.
#pragma once
#include "campaign.hpp"

namespace campaign {

struct CountryPage {
    uint8_t nation = 0;
    int power = -1;                                             // -1: it has no government in this game
    std::string name, leader;
    states::Tie tie;                                            // with the player's country
    struct Line { std::string text; int tone = 0; };            // tone: 1 draws it to us, -1 parts us
    struct Part { std::string head; std::vector<Line> lines; };
    std::vector<Part> parts;
};
CountryPage country(const Campaign& c, uint8_t nation);
std::vector<states::Tie> ties(const Campaign& c, uint8_t nation);                // [country]: how each of them stands to this one, as everybody can see it
const char* words(states::Bond b);                              // "allied"
}  // namespace campaign
