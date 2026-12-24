#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 2, binding = 0) uniform texture2D hdr;
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColour;
vec3 tone(vec3 x) { x *= 1.12; return clamp((x * (2.2 * x + 0.10)) / (x * (2.0 * x + 0.72) + 0.12), 0.0, 1.0); }
CONSTANTS { float fine; };                      // 1: the picture has fewer pixels than the screen

// One look for the field: greens quietened, lights a little warm and shadows a little cool, and a soft shoulder in the middle. It fades as one rises to the map, which has its own.
vec3 graded(vec3 c) {
    float near_ = (1.0 - smoothstep(5000.0, 24000.0, frame.dist)) * (1.0 - frame.night.x);
    if (near_ <= 0.0) return c;
    float l = dot(c, vec3(0.25, 0.65, 0.10));
    vec3 g = mix(vec3(l), c, 0.93 - 0.16 * smoothstep(0.0, 0.10, c.g - max(c.r, c.b)));
    float low = (1.0 - smoothstep(0.14, 0.50, frame.sun.z)) * (1.0 - 0.8 * frame.cloud) * (frame.sun.x > 0.0 ? 0.45 : 1.0);        // gold and blue while the sun is low, above all in the evening
    g *= mix(mix(vec3(0.985, 0.995, 1.035), vec3(0.925, 0.985, 1.115), low), mix(vec3(1.035, 1.0, 0.95), vec3(1.085, 1.005, 0.865), low), smoothstep(0.02, 0.42, l));
    float k = sqrt(max(l, 1e-4)), s = k + (0.32 + 0.16 * smoothstep(0.50, 0.80, frame.sun.z) * (1.0 - frame.cloud)) * k * (1.0 - k) * (2.0 * k - 0.92);          // of what the eye takes for half
    return mix(c, g * square(s / k), near_);
}
// At night the eye sees little colour, and what there is is blue; lamps and fires keep theirs.
vec3 seen(vec2 uv) {
    vec3 c = textureLod(sampler2D(hdr, SMOOTH), uv, 0.0).rgb;
    if (any(equal(floatBitsToUint(c) & uvec3(0x7f800000u), uvec3(0x7f800000u)))) c = vec3(0.10);        // no number: a speck of haze, not a black square
    c = graded(tone(c));
    if (frame.night.x > 0.0) {                                      // on the map woods and fields come closer together, so that signs and names lead
        float l = max(dot(c, vec3(0.25, 0.60, 0.15)), 0.01), k = 0.42 * frame.night.x * smoothstep(9000.0, 40000.0, frame.dist) * (1.0 - smoothstep(0.30, 0.55, l));
        c *= mix(l, 0.215, k) / l;
    }
    if (frame.night.x > 0.0) c = mix(c, dot(c, vec3(0.25, 0.60, 0.15)) * vec3(0.56, 0.82, 1.42), 0.62 * frame.night.x * (1.0 - smoothstep(0.40, 0.70, max(c.r, max(c.g, c.b)))) * (1.0 - smoothstep(0.09, 0.22, c.r - c.b)));
    return c;
}
// Catmull and Rom's curve through 4 x 4 pixels, by five looks between them, the corners left out. It overshoots at edges: held
// between the darkest and the brightest of the five, so that roofs and rifles get no halo.
vec3 fined(vec2 uv) {
    vec2 size = vec2(textureSize(hdr, 0)), at = uv * size, mid = floor(at - 0.5) + 0.5, f = at - mid;
    vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w3 = f * f * (-0.5 + 0.5 * f), w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w12 = 1.0 - w0 - w3;
    vec2 a = (mid - 1.0) / size, b = (mid + w2 / w12) / size, c = (mid + 2.0) / size;
    vec3 o = seen(b), n = seen(vec2(b.x, a.y)), e = seen(vec2(c.x, b.y)), u = seen(vec2(b.x, c.y)), l = seen(vec2(a.x, b.y));
    vec4 sum = vec4(o, 1.0) * w12.x * w12.y + vec4(n, 1.0) * w12.x * w0.y + vec4(l, 1.0) * w0.x * w12.y + vec4(e, 1.0) * w3.x * w12.y + vec4(u, 1.0) * w12.x * w3.y;
    vec3 lo = min(o, min(min(n, e), min(u, l))), hi = max(o, max(max(n, e), max(u, l)));
    return clamp(sum.rgb / sum.w, lo, hi);
}
void main() {
    vec3 c = fine > 0.5 ? fined(vUv) : seen(vUv);
    vec2 v = vUv - 0.5;
    outColour = vec4(c * (1.0 - 0.28 * dot(v, v)), 1.0);
}
