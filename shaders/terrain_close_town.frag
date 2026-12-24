#version 460
#extension GL_GOOGLE_include_directive : require
#define CLOSE                                                       // the tiles near the eye, where no pixel is wider than three metres
#define TOWN
#include "terrain_land.glsl"
