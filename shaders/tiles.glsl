struct Tile {                                   // matches Drawn in src/render/terrain.hpp
    vec2 origin; float size; float reach;       // south-west corner from the camera; distance where the level ends
    ivec2 world;                                // south-west corner on the map, metres
    uint layer, parentLayer;
    vec2 parentOffset; float fade; uint level;
    uvec4 roofs;                                // of a city with houses of its own: tile and slate, the share of tile in the first's highest byte; its walls; 1 if there is one
};
layout(set = 1, binding = 0, std430) readonly buffer Tiles { Tile t[]; } tiles;
layout(set = 1, binding = 1, std430) readonly buffer Countries { vec4 colour[]; } countries;
