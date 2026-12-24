// A whole war in one piece: its ground, its divisions, the battles that are being fought, its clock. One is always made aside, from the files of a start or out of
// a saved game, and is whole and checked before anybody sees it; the program then puts it in the place of the last one at once (src/campaign/layer/theatre.cpp). So a
// file that is refused, or a start that cannot be read, changes nothing. No graphics here: test_war.cpp.
#pragma once
#include "fights.hpp"
#include "savefile.hpp"

namespace battlefield {

struct War {
    std::string start, country;                     // which: an id of data/starts.tsv and the map's name of his country; empty: the usual ones
    std::shared_ptr<const campaign::Ground> ground;
    std::shared_ptr<const Layout> layout;           // how divisions unfold into companies; what is below points into it
    std::unique_ptr<campaign::Campaign> campaign;   // never null; its address stays the same
    std::unique_ptr<Fights> fights;                 // null where there is no layout: then no battle of companies comes out of this war
    std::shared_ptr<const std::vector<uint8_t>> first;      // the war as it began, for fighting it again
    std::vector<std::string> notes;                 // what could not be read
    // As the file had it; a new war begins on its eve.
    int seconds = 0;                                // of the calendar, to where it has been brought
    bool eve = false;                               // the first battle, Mokra, lies ready, and the war has not begun
    int table = 0;                                  // the battle that lay on the table: Fight::id, 0 for none

    bool same(const std::string& s, const std::string& c) const { return s == start && c == country; }
};

struct Asked { std::string start, country; uint64_t seed = 0; bool companies = false; };        // seed 0: the start's own
// `like`: another war, which may be going on; if it is of the same start and country its ground and layout serve this one too. Neither changes it, or the world.
// base: the ground as the map has it.
std::unique_ptr<War> begin(map::World& world, const campaign::Files& files, const campaign::Ground& base, const Asked& a, const War* like, std::string& error);
// A further chart: its squares as its map has them, and the globe that says whose they are. ready(): they lie ready for this war (Campaign::atlas), so that it can wake there; false: it has no globe. Some tenths of a second.
struct Far { std::shared_ptr<const campaign::Ground> ground; std::shared_ptr<const map::Globe> globe; std::shared_ptr<const map::Weather> sky; };       // sky: null: it is always a fine day there
bool ready(campaign::Campaign& c, const campaign::Files& files, const Far& far, std::vector<std::string>& notes);
// far: may be asked for when the war in the file has woken there.
std::unique_ptr<War> open(map::World& world, const campaign::Files& files, const campaign::Ground& base, const savefile::File& f, const War* like, std::string& error, const std::function<const Far*()>& far = {});
void save(const War& w, savefile::File& f);         // no fields may be in the making: Fights::busy()

}  // namespace battlefield
