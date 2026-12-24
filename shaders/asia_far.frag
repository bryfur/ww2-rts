#version 460
#extension GL_GOOGLE_include_directive : require
#define RICE                                                        // rice, terraces, loess: the second chart
#define LEAST_FOOT 20.0                                             // tiles in which every pixel is wider: no single field shows any more
#include "terrain_land.glsl"
