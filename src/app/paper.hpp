// Decisions of state, army and economy arrive as papers: who sends it, what each answer costs, until when, and what happens
// without one. One mechanism for all of them (docs/depth.md, "The desk").
//
// Whoever has something to decide keeps its open papers in Game::papers: adds them, changes their text, takes them away; and
// looks through Game::answers for its own, taking them out. It does so at a fixed hour or day of its own calendar, applies the
// standing answer itself when the day is over, and saves what it needs to write its papers again: the interface only shows
// them and passes answers on, so that nothing depends on who was looking.
// Never a paper about persecution, the treatment of prisoners or forced labour, and none whose answers do not differ in
// something the player can see later.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace app {

struct Paper {
    std::string id;                                             // "steel:1939-10"; never used twice in a war. What stands before the colon is whose it is
    // A question has answers. A notice is read and put away. The record says what the regime did, with the source under every
    // entry: it has no answers and never will.
    enum Kind : uint8_t { Question, Notice, Record } kind = Question;
    std::string from, title;                                    // "Army Ordnance Office"; "Steel for the fourth quarter"
    std::string text;                                           // what there is to decide, in a few sentences; a line break begins a paragraph
    int hour = 0, due = 0;                                      // of the war: when it came, and when the standing answer holds
    struct Sign { std::string text, country, hint; bool good = true; };          // what it does, as short as it goes: "+60,000 t wheat", "+4" beside the arms of a country; hint: the whole sentence
    struct Answer {
        std::string word;                                       // on the button, a few words: "Give it to the railway"
        std::string price;                                      // "40,000 t of steel, 900 lorries less by March". Never empty: an answer without a price is no decision
        std::vector<Sign> signs;                                // below it
    };
    std::vector<Answer> answers;                                // two to four; none for a notice and the record
    struct Entry { std::string text, source; bool placed = false; double x = 0, y = 0; };
    std::vector<Entry> entries;                                 // of a notice or the record: below the text, each with where it is known from and, if it is one place, where that lies
    int standing = 0;                                           // the answer that holds without one
    bool quiet = false;                                         // begun by himself: it waits in the tray and calls nobody
    bool state = false;                                         // war and peace: it stops the clock and lies on top. All others wait in the tray
    bool placed = false;                                        // it is about a place
    double x = 0, y = 0;                                        // map metres
    std::vector<Sign> stands;                                   // how we stand that day in what it is about, between the text and the answers
    std::string flag;                                           // of a letter from abroad: the country, as the map calls it
    std::string place, sign;                                    // its name, and what is drawn on the map there as long as nobody has answered: train, pit, bread
};
struct PaperAnswer { std::string id; int answer = 0; };

}  // namespace app
