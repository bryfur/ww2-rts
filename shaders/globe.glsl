// The whole earth from world.globe (tools/map/globe.py): where a place lies in its pictures, and the sea. GLOBE: the set they are bound in, if they are. After common.glsl.
// Places are unit vectors, as in src/map/ball.hpp, where the numbers come from.
const float BALL = 6371007.2, STRETCH = 1.00042539, BULGE = 0.00223923;
const vec3 MID = vec3(0.58014077, 0.21115397, 0.78667063), MID_EAST = vec3(-0.34202014, 0.93969262, 0.0), MID_NORTH = vec3(-0.73922859, -0.26905720, 0.61737291);
#ifdef GLOBE
layout(set = GLOBE, binding = 0) uniform texture2D farGround;       // height (128 + 127 x root of h / 9000), needles among the trees, how dry, rain forest
layout(set = GLOBE, binding = 1) uniform texture2D farCoast;        // kilometres to the shore, 128 + 127 / 40 a km, more on land
layout(set = GLOBE, binding = 2) uniform texture2D farShade;        // light on the relief, 128 where it is flat
#endif

vec3 ofChart(vec2 p) {
    vec2 q = vec2(p.x / STRETCH, p.y * STRETCH) / BALL;
    float r = min(dot(q, q), 3.9999), k = sqrt(1.0 - r / 4.0);
    return normalize(MID * (1.0 - r / 2.0) + (MID_EAST * q.x + MID_NORTH * q.y) * k);
}
vec2 toChart(vec3 u) {
    float k = BALL * sqrt(2.0 / max(1.0 + dot(u, MID), 1e-6));
    return vec2(k * STRETCH * dot(u, MID_EAST), k / STRETCH * dot(u, MID_NORTH));
}
struct Spot { float lon, lat; vec2 uv, dx, dy; float lod; };        // radians; lod: for a picture one texel wide
Spot spotAt(vec3 u, vec3 ux, vec3 uy) {                             // and how u changes to the next pixel, right and down
    Spot s;
    float r = max(dot(u.xy, u.xy), 1e-7), b = asin(clamp(u.z, -1.0, 1.0));
    s.lon = atan(u.y, u.x), s.lat = b + BULGE * sin(2.0 * b);
    s.uv = vec2(s.lon * 0.15915494 + 0.5, s.lat * 0.31830989 + 0.5);
    s.dx = vec2((u.x * ux.y - u.y * ux.x) / r * 0.15915494, ux.z / sqrt(r) * 0.31830989);
    s.dy = vec2((u.x * uy.y - u.y * uy.x) / r * 0.15915494, uy.z / sqrt(r) * 0.31830989);
    s.lod = log2(max(max(length(s.dx * vec2(1.0, 0.5)), length(s.dy * vec2(1.0, 0.5))), 1e-9));
    return s;
}
Spot spotOf(vec3 u, float foot) {                                   // on land that lies flat, `foot` metres to a pixel
    float a = foot / BALL, r = sqrt(max(1.0 - u.z * u.z, 1e-6));
    return spotAt(u, vec3(-u.y, u.x, 0.0) / r * a, vec3(-u.z * u.xy / r, r) * a);
}
// `least`: the finest level that has come in; 0 once all have.
#define FAR(t, s, least) (least > 0.0 ? textureLod(sampler2D(t, REPEAT), s.uv, max(least, s.lod + log2(float(textureSize(t, 0).x)))) : textureGrad(sampler2D(t, SLANTED), s.uv, s.dx, s.dy))

float heightOf(float v) { float h = (v * 255.0 - 128.0) / 127.0; return h * abs(h) * 9000.0; }      // metres
// The sea from far up: pale over the shelves, dark over the deeps, with a little of the relief under it. The same on the chart and on the ball.
vec3 seaOf(float height, float km, float lit) {
    float deep = clamp((128.0 / 255.0 - height) * 255.0 / 127.0, 0.0, 1.0);                         // the root of its share of 9,000 m
    vec3 c = mix(srgb(vec3(0.300, 0.455, 0.520)), srgb(vec3(0.225, 0.355, 0.435)), smoothstep(0.08, 0.22, deep));
    c = mix(c, srgb(vec3(0.155, 0.270, 0.365)), smoothstep(0.22, 0.72, deep));
    c = mix(c, srgb(vec3(0.110, 0.200, 0.290)), smoothstep(0.78, 0.98, deep));
    c *= 1.0 + 0.10 * exp(min(km, 0.0) / 14.0);
    return c * mix(1.0, lit, 0.60);
}
float chartShare(float lon, float lat) {                            // 1 on Europe's chart, 0 from its edge on
    vec2 q = vec2(lon, lat) * 57.2957795;
    vec2 e = min(q - vec2(-25.0, 34.0), vec2(60.0, 72.0) - q);
    return smoothstep(0.02, 1.1, min(e.x * 0.7, e.y));
}
