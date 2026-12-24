#version 460
#extension GL_GOOGLE_include_directive : require
#define RICE                                                        // rice, terraces, loess: the second chart
#define CLOSE                                                       // the tiles near the eye, where no pixel is wider than three metres
#define COUNTRY
#include "terrain_land.glsl"
