// The shapes of trees, hedges, walls and buildings, made in code. x runs along the street, y away from it, z is up; metres.
#pragma once
#include "map/world.hpp"
#include "view.hpp"
#include <functional>
#include <vector>

struct ShapeVertex {            // matches Vertex in shaders/things.vert
    Vec3 p, n, c;               // colour; for buildings: material, then metres along the wall and up it (or down the roof)
    float sway;                 // how much the wind moves it; below 0: part of a building
};
struct ShapeRange { uint32_t first, count; };
// Fills `out` with every kind at two levels of detail.
void makeShapes(std::vector<ShapeVertex>& out, ShapeRange (&range)[map::kThingKinds][2]);
// One bridge, already turned its way: x east, y north, z up from the deck, around the middle of the deck.
void makeBridge(const map::Bridge& b, std::vector<ShapeVertex>& out, float down = 1);     // down: of a blown one, how far its spans have fallen, 0 to 1
// A works with its halls, stacks and smoke around (0, 0); `ground` gives the height at a place, metres from the middle of the works.
void makeWork(const map::Work& w, const std::function<float(float, float)>& ground, std::vector<ShapeVertex>& out);
// The sheds, tower and huts of an airfield, along its northern edge.
void makeAirfield(const map::Base& f, const std::function<float(float, float)>& ground, std::vector<ShapeVertex>& out);
