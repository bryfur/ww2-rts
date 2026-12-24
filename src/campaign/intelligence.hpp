#pragma once
// What a country knows of the others, and who tells it: the types of docs/intelligence.md. Stored state is whole numbers. Included by campaign.hpp alone.
#include <cstdint>
#include <string>
#include <vector>

namespace campaign {

// What a nation knows of a foreign division. Only sightings() should be shown to a player: it hides what is not known.
struct Report {
    int32_t cell = -1, hour = -1;                               // where and when last seen; before a war, a guess from peacetime
    int16_t power = 0, men = 0;                                 // tenths of a strength point; hundreds of men. Estimates
    int8_t heading = -1;
    uint8_t flags = 0;
    enum : uint8_t { Named = 1, Kind = 2, Peace = 4,            // its name is known; what kind it is; from peacetime files, not seen
                     Lie = 64,                                  // it stands elsewhere, and somebody wants us to believe this. Nobody who plans, and no page, may ask for it
                     Old = 128 };                               // kept on its card and no more: no army marches by it
    enum Source : uint8_t { Eyes, Aircraft, Attache, Wireless, Cipher, Letter, Prisoner, Rumour };      // three bits of flags. 0 is what every report of an older war has
    Source by() const { return Source(flags >> 3 & 7); }
    Report& from(Source s) { flags = uint8_t((flags & ~(7 << 3)) | s << 3); return *this; }
    bool fresh() const { return cell >= 0 && !(flags & Old); }
};

// ---- Sizes that never change: data/intelligence ----------------------------------------------------------------
struct Bureau {                                                 // services.tsv: one row a country, and "*" for whoever has none
    std::string id, name, police, truth, reason;                // what one calls its service; who hunts spies there; what that means for whoever is caught
    int16_t craft = 100;                                        // per cent: how well it finds out and judges
    int16_t guard = 100;                                        // how hard it is to find out anything there
    int16_t listens = 100;                                      // its wireless posts
    int16_t ruses = 0;                                          // per cent of its prepared attacks that it hides behind a deception
    int16_t agents = 1;                                         // how many it can lead at a time
};
struct Broken {                                                 // codes.tsv: whose cipher who could read when a war begins
    std::string by, of, name, text, source;
    int32_t from = 0, until = 0;                                // days
    int16_t reads = 0;                                          // thousandths of what is sent
};
struct Intelligence {
    std::vector<Bureau> bureaus;
    std::vector<Broken> codes;
    struct Name { std::string of, name; };                      // names.tsv: what an agent of that country is called; "*" for whoever has no list of its own
    std::vector<Name> names;
    const Bureau& of(const std::string& id) const { const Bureau* any = nullptr; for (auto& b : bureaus) { if (b.id == id) return b; if (b.id == "*") any = &b; } static const Bureau none; return any ? *any : none; }
};

// ---- State -------------------------------------------------------------------------------------------------------
// The whole of a foreign army as it is reckoned: tenths of Campaign::potential() and power(), and of divisions. Made anew once a month, every three days by whoever fights it.
struct Estimate { int32_t hour = -1, whole = 0, strength = 0, soon = 0, later = 0, coming = 0, divisions = 0, men30 = 0; };       // soon, later: ready in 30 and 150 days; coming: still being raised, till then; men30: as states::Side::day30
struct Haunt { int32_t cell = -1, weight = 0; };                // where the divisions of a country can be that nobody has found: ten thousandths of them

struct Agent {
    enum State : uint8_t { Coming, Writes, Turned, Shot, Home };        // Turned: he writes what the enemy dictates
    int32_t id = 0;
    uint8_t by = 0, of = 0;
    State state = Coming;
    bool known = false;                                         // his service knows what has become of him
    int16_t name = 0, letters = 0;
    int32_t cell = -1, since = -1, ready = -1, heard = -1, ended = -1;          // the town; hours: sent, first able to write, last letter, taken
};
struct Key {                                                    // the wireless of `of`, as `by` can read it
    uint8_t by = 0, of = 0;
    int8_t use = 1;                                             // 0: the supreme command alone hears of it; 1: armies are told; 2: everybody acts on it
    int16_t reads = 0, suspect = 0;                             // thousandths
    int32_t since = -1, dark = -1;                              // since when it is read; the hour of the last change of key
};
struct Ruse {                                                   // one side wants to be believed where it is not
    enum Way : uint8_t { Camp, Rumour, Hearsay };               // Hearsay: nobody has ordered it, somebody has heard lorries at night
    uint8_t by = 0, on = 0;
    Way way = Camp;
    bool told = false;                                          // whoever was deceived has been told
    int32_t cell = -1, since = -1, until = -1, seen = -1;       // seen: the hour the other saw through it
    int32_t hides = -1;                                         // the place it is to take his eyes from
    int32_t most = 0;                                           // the most divisions he believed there
    std::vector<int32_t> units, places;                         // whose names it borrows, and where they are to be
};
struct Massing {                                                // what a country believes to see at its border
    uint8_t by = 0, of = 0;                                     // who sees, and whose
    bool called = false;                                        // and has called up its covering troops for it
    int32_t usual = -1, now = 0;                                // tenths of divisions
    int32_t since = -1, told = -1, gone = -1;                   // hours
};
struct Letter { int32_t due = 0; uint8_t by = 0; int32_t unit = -1; Report r; };          // on its way
struct Flight { uint8_t by = 0; bool ordered = false; int32_t cell = -1, due = 0, asked = 0, done = -1; };      // to photograph a place; ordered: by the player, not by his service; done: the hour it was, and for three weeks nobody reckons with divisions there that were not on the plates
struct Envoy { uint8_t by = 0, of = 0; int32_t travels = -1, gone = -1; };                // an attaché: until when he travels the garrisons; since when there is none
struct Truth { int32_t hour = 0; uint8_t of = 0; int16_t thought = 0, were = 0, placed = 0, right = 0, lies = 0; };          // twice a month, for the review: divisions he believed in, that there were, that he had placed, placed rightly, and was deceived about
}  // namespace campaign
