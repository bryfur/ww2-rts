#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 2, binding = 0) uniform texture2D hdr;
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColour;
vec3 tone(vec3 x) { x *= 1.12; return clamp((x * (2.2 * x + 0.10)) / (x * (2.0 * x + 0.72) + 0.12), 0.0, 1.0); }
CONSTANTS { float fine; };                      // 1: the picture has fewer pixels than the screen

vec3 seen(vec2 uv) { return tone(textureLod(sampler2D(hdr, SMOOTH), uv, 0.0).rgb); }
// Catmull and Rom's curve through 4 x 4 pixels, by five looks between them, the corners left out. It overshoots at edges: held
// between the darkest and the brightest of the four around, so that roofs and rifles get no halo.
vec3 fined(vec2 uv) {
    vec2 size = vec2(textureSize(hdr, 0)), at = uv * size, mid = floor(at - 0.5) + 0.5, f = at - mid;
    vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w3 = f * f * (-0.5 + 0.5 * f), w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w12 = 1.0 - w0 - w3;
    vec2 a = (mid - 1.0) / size, b = (mid + w2 / w12) / size, c = (mid + 2.0) / size;
    vec3 centre = seen(b);
    vec4 sum = vec4(centre, 1.0) * w12.x * w12.y + vec4(seen(vec2(b.x, a.y)), 1.0) * w12.x * w0.y + vec4(seen(vec2(a.x, b.y)), 1.0) * w0.x * w12.y
             + vec4(seen(vec2(c.x, b.y)), 1.0) * w3.x * w12.y + vec4(seen(vec2(b.x, c.y)), 1.0) * w12.x * w3.y;
    ivec2 p = ivec2(mid), last = ivec2(size) - 1;
    vec3 lo = vec3(1.0), hi = vec3(0.0);
    for (int i = 0; i < 4; ++i) {
        vec3 t = tone(texelFetch(hdr, clamp(p + ivec2(i & 1, i >> 1), ivec2(0), last), 0).rgb);
        lo = min(lo, t), hi = max(hi, t);
    }
    return clamp(sum.rgb / sum.w, lo, hi);
}
void main() {
    vec3 c = fine > 0.5 ? fined(vUv) : seen(vUv);
    vec2 v = vUv - 0.5;
    outColour = vec4(c * (1.0 - 0.28 * dot(v, v)), 1.0);
}
