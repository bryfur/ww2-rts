#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(push_constant, scalar) uniform Push { Frame frame; Tiles tiles; };
layout(set = 0, binding = 1) uniform sampler2DArray heights;
layout(location = 0) out vec2 vP;
layout(location = 1) out vec3 vPos;
layout(location = 2) out float vMorph;
layout(location = 3) flat out uint vTile;

const int GRID = 64;            // quads along a tile; one more ring of vertices hangs down as a skirt
float heightAt(uint layer, vec2 p) {
    return textureLod(heights, vec3((p * 256.0 + 1.5) / 259.0, layer), 0.0).r * 6553.5 - 500.0;
}
void main() {
    Tile t = tiles.t[gl_InstanceIndex];
    ivec2 g = ivec2(gl_VertexIndex % (GRID + 3), gl_VertexIndex / (GRID + 3)) - 1;
    ivec2 c = clamp(g, ivec2(0), ivec2(GRID));
    bool skirt = any(notEqual(c, g));
    vec2 q = vec2(c);
    vec2 p = q / GRID;
    float d = length(vec3(t.origin + p * t.size, heightAt(t.layer, p) * frame.exag - frame.camZ));
    float m = clamp((d / t.reach - 0.84) / 0.15, 0.0, 1.0);
    if (t.level == 0) m = 0.0;
    p = (q - mod(q, 2.0) * m) / GRID;                               // odd vertices slide onto their neighbours
    float h = heightAt(t.layer, p);
    float blend = t.level == 0 ? 0.0 : max(m, 1.0 - t.fade);
    if (blend > 0.0) h = mix(h, heightAt(t.parentLayer, t.parentOffset + p * 0.5), blend);
    vec3 pos = vec3(t.origin + p * t.size, h * frame.exag - frame.camZ);
    if (skirt) pos.z -= t.size * 0.03;
    vP = p; vPos = pos; vMorph = blend; vTile = gl_InstanceIndex;
#ifdef SHADOW
    gl_Position = frame.sunView * vec4(pos, 1.0);
#else
    gl_Position = frame.viewProj * vec4(pos, 1.0);
#endif
}
