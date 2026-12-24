#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
#include "tiles.glsl"
#include "ground.glsl"
#include "globe.glsl"
layout(location = 0) out vec2 vP;
layout(location = 1) out vec3 vPos;
layout(location = 2) out float vMorph;
layout(location = 3) flat out uint vTile;
layout(location = 4) out vec2 vFar;
#ifndef SHADOW
layout(location = 5) out vec4 vWide;                                // wideAt()
layout(location = 6) out vec4 vSky;
#endif

void main() {
    Tile t = tiles.t[gl_InstanceIndex];
    ivec2 g = ivec2(gl_VertexIndex % (GRID + 3), gl_VertexIndex / (GRID + 3)) - 1;
    ivec2 c = clamp(g, ivec2(0), ivec2(GRID));
    bool skirt = any(notEqual(c, g));
    vec2 p;
    float blend;
    vec3 pos = corner(t, c, p, blend);
    if (skirt) pos.z -= t.size * 0.03;
    vP = p; vPos = pos; vMorph = blend; vTile = gl_InstanceIndex;
    vFar = frame.globe.y > 0.0 ? uvOf(ofChart(vec2(t.world - EAST) + p * t.size)) : vec2(0.0);
#ifndef SHADOW
    vWide = wideAt(t, vP, pos, vSky);
#endif
#ifdef SHADOW
    gl_Position = frame.sunView * vec4(pos, 1.0);
#else
    gl_Position = frame.viewProj * vec4(pos, 1.0);
#endif
}
