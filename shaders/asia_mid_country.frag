#version 460
#extension GL_GOOGLE_include_directive : require
#define RICE                                                        // rice, terraces, loess: the second chart
#define LEAST_FOOT 2.8                                              // tiles in which every pixel is wider
#define COUNTRY
#include "terrain_land.glsl"
