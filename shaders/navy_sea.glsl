// What a ship does to the water: src/navy/layer/hulls.cpp fills it in.
struct Hull {
    V3 at; float heading;               // her middle on the water, from the eye; radians from east
    float long_, half_, speed, seed;    // as drawn; metres a second
    float side, house, foam, sunk;      // height of her side and of what stands on it; how much foam she makes; 0 afloat .. 1 on the bottom
    vec4 line[3];                       // half her breadth on the water at twelve places from stem to stern, closer together at the ends
};
layout(set = 1, binding = 0, std430) readonly buffer Hulls { Hull h[]; } hulls;
layout(set = 1, binding = 1, std430) readonly buffer Way { vec4 p[]; } way;         // STEPS for each: where, from the eye; metres behind her middle; how far the strip reaches to each side
CONSTANTS { uint firstHull, firstWay; };
const int STEPS = 40;
