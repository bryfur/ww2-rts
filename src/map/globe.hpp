// The whole earth, five to ten kilometres fine (world.globe, made by tools/map/globe.py, where its form stands), and whose land it is (data/world).
#pragma once
#include "source.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace map {

// A state, dominion, colony, mandate, warlord's land: a row of data/world/countries.tsv. [0]: on 1 January 1936, [1]: on 1 September 1939.
struct Realm {
    std::string id, name[2], native, kind[2], group, capital, government[2], note;
    uint16_t under[2] = {}, holder[2] = {};     // who holds it, and who in the end does; itself if nobody
    double lon = 0, lat = 0;                    // of the capital
    int64_t people[2] = {};
    uint32_t colour = 0, own = 0;               // 0xAABBGGRR: as drawn (a colony in a paler shade of its holder's), and as the table has it
};

class Globe {
public:
    struct Picture { std::string name; uint32_t width = 0, height = 0, channels = 1, levels = 1, layers = 1; };
    struct Chunk { uint32_t picture, level, row, rows; uint64_t at, bytes; };
    struct Line { uint16_t one, other; uint32_t first, count; };               // of borders: the areas on its two sides; of rivers: rank, 0; places in `points`
    struct Area { std::string unit; std::vector<std::string> cuts; uint16_t owner[2] = {}, holder[2] = {}; };       // holder: whose army stands there, the owner if nobody else's
    struct Label { std::string text; double lon, lat; float reach; uint16_t realm; };       // reach: metres of land round it

    bool open(const std::string& file);         // the tables; false without the file
    bool read(const Chunk& c, std::vector<uint8_t>& out) const;     // its bytes, whole; any thread

    std::vector<Picture> pictures;
    std::vector<Chunk> chunks;                  // in the order in which they are wanted
    std::vector<Realm> realms;                  // [0]: nobody
    std::vector<Area> areas;                    // [0]: nobody's
    std::vector<Line> borders, rivers;
    std::vector<int32_t> points;                // lon, lat in 1e-6 degrees
    std::vector<uint8_t> area;                  // the picture of that name, for asking: u16 each, row 0 at the south pole
    int era = 1;                                // which of the two days it stands at

    uint16_t realm(const std::string& id) const;
    uint16_t areaAt(double lon, double lat) const;          // 0 at sea far from land, or before the picture is there
    // Names over the land each realm holds on that day, or over a whole empire's part (British India, French West Africa). Needs `area`.
    std::vector<Label> labels(int era) const;
    struct Told { std::string label, text; };
    const Told* occupied(uint16_t area, int era) const;     // what is to be read where another's army stands; null: nothing

private:
    std::unique_ptr<Source> file_;
    struct Notice { std::string where; int era; Told told; };
    std::vector<Notice> told_;
};

}  // namespace map
