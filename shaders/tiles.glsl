struct Tile {                                   // matches Drawn in src/render/terrain.hpp
    vec2 origin; float size; float reach;       // south-west corner from the camera; distance where the level ends
    ivec2 world;                                // south-west corner on the map, metres
    uint layer, parentLayer;
    vec2 parentOffset; float fade; uint level;
};
layout(set = 1, binding = 0, std430) readonly buffer Tiles { Tile t[]; } tiles;
layout(set = 1, binding = 1, std430) readonly buffer Countries { vec4 colour[]; } countries;
