// Landmarks (map::World::landmarks) beyond the houses: from where the things of the map end to where they are a speck. Within that they are things
// like others, so that what a battle does to a house it does to them.
#pragma once
#include "models.hpp"
#include "terrain.hpp"

namespace render {
void marks(Models& models, const Terrain& terrain, const map::World& world, const Camera& cam, float pixel);        // after Terrain::prepare, between Models::begin and end
}
