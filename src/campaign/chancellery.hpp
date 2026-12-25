// What the player's own government wants of him, as papers: an act it means to do (Campaign::asks), and in a crisis of its own making the day
// set, the conference's offer and whether to go back (states::States::choices). The texts of what is asked are data (data/states/papers.tsv);
// what is reckoned here is what army and works say to it. Nothing here decides or changes anything but sign().
#pragma once
#include "campaign.hpp"

namespace campaign {

struct Memo {
    std::string id, title, text;                                // "act:rhineland:75"; never used twice in a war
    std::string flag;                                           // the country it comes from, another than ours
    std::string from, place, sign;                              // who writes, if it is not his own government; of a letter about a place its name, and what is drawn there while it lies open: train, pit, bread
    int32_t due = 0;                                            // hour from which the standing answer holds
    int standing = 0;                                           // what the Chancellery does without him
    struct Sign { std::string text, country, hint; bool good = true; };          // what an answer does, as short as it goes: "+60,000 t wheat"; with the country it is about, and the whole sentence
    struct Answer { std::string word, price; std::vector<Sign> signs; };
    std::vector<Sign> stands;                                   // how we stand on that day in what the letter is about: bread, petrol, divisions
    bool quiet = false;                                         // he has begun it himself: it waits in the tray until its day, and stops no clock
    bool calm = false;                                          // it can wait a day: it is announced, and does not hold the clock
    bool waits = false;                                         // it rings, and lies in the tray: it is not for him to stop everything for
    bool placed = false;                                        // whether it is about a place, and where: metres on the map
    double x = 0, y = 0;
    std::vector<Answer> answers;                                // none where the player is told and not asked: Campaign::playerDecides
};
struct Dispatch { std::vector<std::string> names; std::vector<int> ashore; std::string who, way; };        // divisions for an ally over the sea: who, the day each is reckoned to be ashore; in sentences: who goes and stays, by which way
Dispatch dispatch(const Campaign& c, uint8_t ally, int many);
std::vector<Memo> memos(const Campaign& c);                     // all that lie open today. Reckons a quarter of a year ahead: once a day is enough
// What he could begin himself today, without having been asked: acts of his state that are possible, and going further than his government in somebody else's
// crisis. Finished words, prices as his staffs know them. What he has begun lies on the desk as a Memo until its day, and can be called off there.
struct Could { std::string id, title, text, price; int days = 0; bool open = true; std::string why; bool point = false; std::vector<Memo::Sign> signs = {}; std::string word = {}; };        // word: of the answer that does it, "Have it counted"; point: he has to point at a place first; its square goes behind the id, "place:4:12345"
std::vector<Could> could(const Campaign& c);
std::string outcome(const Campaign& c, int row);                // what an act he took up himself does, for the diary: ""
bool undertake(Campaign& c, const std::string& id, std::string* why = nullptr);         // false: not any more, and why
struct Consequence { std::string text; bool good = true; };       // good: for us, as the rules reckon; no judgement
std::vector<Consequence> effectsSaid(const Campaign& c, const std::vector<states::Effect>& l);         // one sentence each, with its size, for whoever reads a step of a path. In brackets: points, as governments weigh
bool placeOf(const Campaign& c, int question, double& x, double& y);      // the middle of the land a claim is about, else the capital of whoever it is asked of
bool sign(Campaign& c, const std::string& id, int answer);      // false: no such paper any more

}  // namespace campaign
