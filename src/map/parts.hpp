// Bridges, works and airfields as lists of parts, for models that are made once and set up many times.
// Each model is made at the nominal size below and stretched to the size asked for.
#pragma once
#include "world.hpp"
#include <functional>
#include <vector>

namespace map {

enum class PartKind : uint8_t {
    // Bridges. x along the bridge, z = 0 the top of the deck, origin at the middle of the span.
    SpanSlab, SpanStone, SpanTimber, SpanGirder, SpanTruss, SpanConcrete, RailSpanStone, RailSpanGirder, RailSpanTruss,
    PierStone, PierTimber,              // z = 0 its top, the underside of the deck; it goes down
    AbutmentStone, AbutmentTimber,      // z = 0 the top of the deck; the bridge begins at x = 0 and goes to +x; the abutment lies towards -x
    Charge,                             // a box of explosive under the deck, z = 0 its top
    Pontoon, PontoonRamp,               // z = 0 the water: one boat with its bay of deck; z = 0 the bank: the way down to it, towards -x
    // Works and airfields. z = 0 the ground, origin at the middle, doors towards -y.
    BlastFurnace, Stack, HallBay, Tank, Column, WindingTower, EngineHouse, Heap, Office, Hangar, ControlTower, Hut, FuelTank,
    Smoke,                              // nothing to see but the smoke from here: sx how wide, sy how dark (0..1)
    kKinds
};
// Ruin: burnt out or collapsed; of a pier, its stump. Holed: a span with a hole one lane wide. Fallen: a span down in the water.
enum class PartState : uint8_t { Whole, Holed, Fallen, Ruin };

struct PartType { const char* name; float x, y, z; };       // model name and nominal size, metres: along, across, high
const PartType& partType(PartKind k);

struct Part {
    PartKind kind = PartKind::Hut;
    PartState state = PartState::Whole;
    uint8_t variant = 0;                // any number
    float x = 0, y = 0, z = 0;          // metres from the middle of the thing: east, north, up (bridges: up from the deck; others: above sea level)
    float turn = 0;                     // radians from east
    float sx = 1, sy = 1, sz = 1;       // stretch against the nominal size
    float along = 0, across = 0, high = 0;              // the size it is to have, metres. For `known`, whose nominal size only the model knows
    const Landmark* known = nullptr;    // spans and piers of a bridge with models of its own
    std::string name() const;           // of the model, without state and number: SpanTruss, or SpanKierbedz
};

std::vector<Part> parts(const Bridge& b);
// `ground` gives the height above sea level at a place, metres east and north of the middle. `yards`: World::yards(w).
std::vector<Part> parts(const Work& w, const std::vector<WorkYard>& yards, const std::function<float(float, float)>& ground);
// The layout as the tables have it, whatever the ground is like; World::yards() begins with it.
std::vector<WorkYard> plainYards(const Work& w);
std::vector<Part> parts(const Base& airfield, const std::function<float(float, float)>& ground);       // empty for ports

}  // namespace map
