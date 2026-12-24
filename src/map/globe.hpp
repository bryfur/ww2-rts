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
    std::string id, name[2], native, kind[2], group, capital[2], government[2], note;
    uint16_t under[2] = {}, holder[2] = {};     // who holds it, and who in the end does; itself if nobody
    double lon[2] = {}, lat[2] = {};            // of the capital
    int64_t people[2] = {};
    uint32_t colour = 0, own = 0;               // 0xAABBGGRR: as drawn (a colony in a paler shade of its holder's), and as the table has it
};

class Globe {
public:
    struct Picture { std::string name; uint32_t width = 0, height = 0, channels = 1, levels = 1, layers = 1; };
    struct Chunk { uint32_t picture, level, row, rows; uint64_t at, bytes; };
    struct Line { uint16_t one, other; uint32_t first, count; };               // of borders: the areas on its two sides; of rivers: rank, 0; places in `points`
    struct Area { std::string unit; std::vector<std::string> cuts; uint16_t owner[2] = {}, holder[2] = {}; };       // holder: whose army stands there, the owner if nobody else's
    struct Label {
        enum Kind : uint8_t { Land, Whole, Held, Sea } kind = Land;       // Whole: over several lands (French West Africa); Held: land under another's army
        std::string text, under;                // under: a second, smaller line: who holds it
        double lon = 0, lat = 0;
        float reach = 0;                        // metres of land round it
        uint16_t realm = 0;
        std::string group;                      // of a Land: the Whole it belongs to
        bool held = false;                      // another's army stands there, and the second line says so: it is always read
        bool edge = false;                      // the chart has a part of it, and writes its name there while one is near
    };
    struct Town { double lon, lat; int64_t people; uint8_t rank; bool capital[2] = {}, great[2] = {}; std::string name[2]; };        // rank: 0 the greatest. great: the capital of a great power, or of China

    bool open(const std::string& file);         // the tables; false without the file
    bool read(const Chunk& c, std::vector<uint8_t>& out) const;     // its bytes, whole; any thread

    std::vector<Picture> pictures;
    std::vector<Chunk> chunks;                  // in the order in which they are wanted
    std::vector<Realm> realms;                  // [0]: nobody
    std::vector<Area> areas;                    // [0]: nobody's
    uint64_t areaSum = 0;                       // of the file's list of them (FNV-1a): a chart's file of areas goes with one list only
    std::vector<Line> borders, rivers;
    std::vector<int32_t> points;                // lon, lat in 1e-6 degrees
    std::vector<uint16_t> south;                // by kilometres of the chart's plane, 8,192 to a row from its south-west corner: areas between 20 and 34 N; 65535: not there
    std::vector<Town> towns;                    // beyond the chart, the greatest first
    bool land(double lon, double lat) const;    // by the shores, twenty kilometres fine; false before their picture is there
    std::vector<uint8_t> shore;                 // of the picture `coast`, 2,048 wide: over 127 is land
    std::vector<uint8_t> area;                  // the picture of that name, for asking: u16 each, row 0 at the south pole
    int era = 1;                                // which of the two days it stands at

    uint16_t realm(const std::string& id) const;
    uint16_t areaAt(double lon, double lat) const;          // 0 at sea far from land, or before the picture is there
    // Names over the land each realm holds on that day, over an empire's parts, over what is occupied, and on the seas; the greatest first. Needs `area`; any thread, 0.3 s.
    std::vector<Label> labels(int era) const;
    struct Told { std::string label, line, text; };     // line: short, for the map
    const Told* occupied(uint16_t area, int era) const;     // what is to be read where another's army stands; null: nothing

private:
    std::unique_ptr<Source> file_;
    struct Notice { std::string where; int era; Told told; };
    struct Whole { std::string id, name; uint16_t under; double lon, lat; int since; };      // since: 19360101 for all but Italian East Africa
    std::vector<Whole> wholes_;
    std::vector<Label> seas_;
    std::vector<Notice> told_;
};

}  // namespace map
