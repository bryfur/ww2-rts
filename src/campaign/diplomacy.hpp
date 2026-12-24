// What a player sees of another country, and what he can do with its government: the words of src/ui/diplomacy.cpp. What governments think is reckoned in src/states
// (dealings.cpp); what an army looks like comes from our own reports. Nothing here changes the war.
#pragma once
#include "campaign.hpp"
namespace map { class Globe; }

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
// What he can do with it today, with the price and the likely answer before he signs. An act of "What we could do" that is about this country stands here too, and leads there.
struct Deed {
    std::string id, title, price;
    std::string group;                                          // "Help and trade": those of one group lie folded under its name
    std::string answer;                                         // "Probably no", and why, line by line; empty where nobody is asked
    std::vector<CountryPage::Line> why;
    std::string closed;                                         // why not today: "" it can be done
    bool asks = false, could = false, paper = false;            // could: it is one of campaign::could(). paper: it has proposed this itself; the id is that of the paper on his desk
};
std::vector<Deed> deeds(const Campaign& c, uint8_t nation);
bool undertake(Campaign& c, uint8_t nation, const std::string& id, std::string* why = nullptr);
// What others have answered him today, for a slip.
struct Heard { int id; uint8_t nation; bool yes; std::string text, why; };
std::vector<Heard> heard(const Campaign& c);
uint8_t landOf(const Campaign& c, const map::Globe& m, uint16_t realm, int era, bool master = false);       // the country of this war that a land of the globe is, 0: none. master: or the one that holds it
std::vector<states::Tie> ties(const Campaign& c, uint8_t nation);                // [country]: how each of them stands to this one, as everybody can see it
const char* words(states::Bond b);                              // "allied"
}  // namespace campaign
