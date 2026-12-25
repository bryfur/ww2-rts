#version 460
#extension GL_GOOGLE_include_directive : require
#define THINGS
#include "common.glsl"
#include "models.glsl"
// The shadow of a tree far off, where its crown is a few texels of the sun's map: a hexagon that faces the sun, as wide and high as an egg in the crown's place looks from there. Six corners and
// nothing for the fragments instead of 21 and a look at the leaves for each: a wood has fifty thousand of them.
void main() {
    Thing t = things.t[gl_InstanceIndex];
    Shape m = shapes.s[model];
    vec3 at = vec3(origin + vec2(t.xy & 0xffffu, t.xy >> 16) / 65535.0 * size, t.z * frame.exag - frame.camZ), low = v3(m.lo), high = low + v3(m.ext);
    float k = float(t.look >> 16 & 0xffu) / 255.0, scale = float(t.look & 0xffu) / 128.0 * fit * clamp((frame.reach13 - length(at)) / (frame.reach13 * 0.18), 0.0, 1.0) * fade * (0.88 + 0.26 * fract(k * 7.3));       // as instanceOf() has it
    float tall = high.z - low.z, foot = tall > 3.0 ? low.z + 0.22 * tall : low.z, across = 0.195 * (high.x - low.x + high.y - low.y) * scale, up = 0.39 * (high.z - foot) * scale;        // four fifths of the crown: as dark as with the light that leaves let through
    vec3 side = normalize(vec3(-frame.sun.y, frame.sun.x, 1e-5)), over = cross(frame.sun, side);
    float a = (float(gl_VertexIndex) + k) * 1.0471976;
    vec3 p = at + vec3(0.0, 0.0, 0.5 * (high.z + foot) * scale) + side * (cos(a) * across) + over * (sin(a) * length(vec2(up * length(frame.sun.xy), across * frame.sun.z)));
    gl_Position = frame.sunView * vec4(p, 1.0);
}
