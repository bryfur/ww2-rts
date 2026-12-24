#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "globe.glsl"
#include "ball.glsl"
CONSTANTS { uint which; };
layout(location = 0) out vec3 vPlace;
layout(location = 1) out vec2 vChart;
layout(location = 2) out vec3 vPos;
layout(location = 3) out vec3 vUp;
layout(location = 4) flat out uint vWhich;
const int ROUND = 160, RINGS = 90;              // as in src/render/globe.cpp
const float REACH = 1.75;                       // radians: beyond any horizon, and short of the place opposite Europe, where the chart is torn: a triangle over that would lie under the whole picture
void main() {
    Ball b = balls.b[which];
    int j = gl_VertexIndex / (ROUND + 1), k = gl_VertexIndex % (ROUND + 1);
    float a = float(k % ROUND) * 6.2831853 / float(ROUND), t = j == 0 ? 0.0 : b.eye.w * pow(REACH / b.eye.w, float(j - 1) / float(RINGS - 1));
    vec3 u = normalize(b.c.xyz * cos(t) + (b.e.xyz * sin(a) + b.n.xyz * cos(a)) * sin(t));
    vPlace = u, vWhich = which;
    vPos = placeOn(b, u, vChart, vUp);
    gl_Position = frame.viewProj * vec4(vPos, 1.0);
    gl_Position.z = BEHIND * gl_Position.w;
}
