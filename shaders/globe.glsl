// The whole earth from world.globe (tools/map/globe.py): where a place lies in its pictures, and the sea. GLOBE: the set they are bound in, if they are. After common.glsl.
// Places are unit vectors, as in src/map/ball.hpp, where the numbers come from.
const float BALL = 6371007.2, STRETCH = 1.00042539, BULGE = 0.00223923;
const vec3 MID = vec3(0.58014077, 0.21115397, 0.78667063), MID_EAST = vec3(-0.34202014, 0.93969262, 0.0), MID_NORTH = vec3(-0.73922859, -0.26905720, 0.61737291);
#ifdef GLOBE
layout(set = GLOBE, binding = 0) uniform texture2D farGround;       // height (128 + 127 x root of h / 9000), needles among the trees, how dry, rain forest
layout(set = GLOBE, binding = 1) uniform texture2D farCoast;        // kilometres to the shore, 128 + 127 / 40 a km, more on land
layout(set = GLOBE, binding = 2) uniform texture2D farShade;        // light on the relief, 128 where it is flat
#endif

// Asia's plane, and how far its middle lies east of its square's: map::ball::kPlanes.
const float ASIA_STRETCH = 1.00096268, ASIA_ADD = 640000.0;
const vec3 ASIA = vec3(-0.34754675, 0.86020839, 0.37316589), ASIA_EAST = vec3(-0.92718385, -0.37460659, 0.0), ASIA_NORTH = vec3(0.13979040, -0.34599339, 0.92776463);

// Of the chart that is drawn, metres from the middle of its square.
vec3 ofChart(vec2 p) {
    if (frame.sheet.z > 0.5) {
        vec2 q = vec2((p.x - ASIA_ADD) / ASIA_STRETCH, p.y * ASIA_STRETCH) / BALL;
        float r = min(dot(q, q), 3.9999), k = sqrt(1.0 - r / 4.0);
        return normalize(ASIA * (1.0 - r / 2.0) + (ASIA_EAST * q.x + ASIA_NORTH * q.y) * k);
    }
    vec2 q = vec2(p.x / STRETCH, p.y * STRETCH) / BALL;
    float r = min(dot(q, q), 3.9999), k = sqrt(1.0 - r / 4.0);
    return normalize(MID * (1.0 - r / 2.0) + (MID_EAST * q.x + MID_NORTH * q.y) * k);
}
vec2 toEurope(vec3 u) {
    float k = BALL * sqrt(2.0 / max(1.0 + dot(u, MID), 1e-6));
    return vec2(k * STRETCH * dot(u, MID_EAST), k / STRETCH * dot(u, MID_NORTH));
}
vec2 toChart(vec3 u) {
    if (frame.sheet.z < 0.5) return toEurope(u);
    float k = BALL * sqrt(2.0 / max(1.0 + dot(u, ASIA), 1e-6));
    return vec2(k * ASIA_STRETCH * dot(u, ASIA_EAST) + ASIA_ADD, k / ASIA_STRETCH * dot(u, ASIA_NORTH));
}
struct Spot { float lon, lat; vec2 uv, dx, dy; float lod, slant; }; // radians; lod: for a picture one texel wide
Spot spotAt(vec3 u, vec3 ux, vec3 uy) {                             // and how u changes to the next pixel, right and down
    Spot s;
    float r = max(dot(u.xy, u.xy), 1e-7), b = asin(clamp(u.z, -1.0, 1.0));
    s.lon = atan(u.y, u.x), s.lat = b + BULGE * sin(2.0 * b);
    s.uv = vec2(s.lon * 0.15915494 + 0.5, s.lat * 0.31830989 + 0.5);
    s.dx = vec2((u.x * ux.y - u.y * ux.x) / r * 0.15915494, ux.z / sqrt(r) * 0.31830989);
    s.dy = vec2((u.x * uy.y - u.y * uy.x) / r * 0.15915494, uy.z / sqrt(r) * 0.31830989);
    float p = max(length(s.dx * vec2(1.0, 0.5)), 1e-9), q = max(length(s.dy * vec2(1.0, 0.5)), 1e-9);
    s.lod = 0.5 * log2(p * q), s.slant = max(p, q) > 1.9 * min(p, q) ? 1.0 : 0.0;
    return s;
}
vec2 uvOf(vec3 u) {
    float b = asin(clamp(u.z, -1.0, 1.0));
    return vec2(atan(u.y, u.x) * 0.15915494 + 0.5, (b + BULGE * sin(2.0 * b)) * 0.31830989 + 0.5);
}
// `least`: the finest level that has come in; 0 once all have. Slanted pictures cost four times as much: only where it shows, to the rim of the ball and near the poles.
#define FAR(t, s, least) (s.slant < 0.5 || least > 0.0 ? textureLod(sampler2D(t, REPEAT), s.uv, max(least, s.lod + log2(float(textureSize(t, 0).x)))) : textureGrad(sampler2D(t, SLANTED), s.uv, s.dx, s.dy))
#define NEAR(t, uv, lod, least) textureLod(sampler2D(t, REPEAT), uv, max(least, lod + log2(float(textureSize(t, 0).x))))

float heightOf(float v) { float h = (v * 255.0 - 128.0) / 127.0; return h * abs(h) * 9000.0; }      // metres
// The sea from far up: pale over the shelves, dark over the deeps, with a little of the relief under it. The same on the chart and on the ball.
vec3 seaOf(float height, float lit) {
    float deep = clamp((128.0 / 255.0 - height) * 255.0 / 127.0, 0.0, 1.0);                         // the root of its share of 9,000 m
    vec3 c = mix(srgb(vec3(0.300, 0.455, 0.520)), srgb(vec3(0.225, 0.355, 0.435)), smoothstep(0.08, 0.22, deep));
    c = mix(c, srgb(vec3(0.155, 0.270, 0.365)), smoothstep(0.22, 0.72, deep));
    c = mix(c, srgb(vec3(0.110, 0.200, 0.290)), smoothstep(0.78, 0.98, deep));
    return c * mix(1.0, lit, 0.60);
}
float europeShare(vec2 uv) {                                        // 1 on Europe's chart, 0 from its edge on; in between some 220 km. As Terrain::prepare() has it
    vec2 q = uv * vec2(360.0, 180.0) - vec2(180.0, 90.0);
    vec2 far_ = vec2(60.0, 72.0) - q, e = min(q - vec2(-25.0, 34.0), far_), s = min(q - frame.sheet.yx, far_);       // Europe, and with the land south of it: map::ball::charted()
    return smoothstep(0.05, 2.0, max(min(e.x * 0.62, e.y), min(s.x * 0.62, s.y)));
}
// The same of the chart that is drawn; `p`: metres from the middle of its square. Asia's is the whole square, east of 60 E, or of 62 E north of 34 N: map::ball::within().
float chartShare(vec2 uv, vec2 p) {
    if (frame.sheet.z < 0.5) return europeShare(uv);
    float lat = uv.y * 180.0 - 90.0, lon = uv.x * 360.0 - 180.0;
    if (lon < -120.0) lon += 360.0;
    vec2 e = min(p + vec2(4096000.0, 3686400.0), vec2(4096000.0, 4505600.0) - p);
    return smoothstep(5000.0, 220000.0, min(min(e.x, e.y), (lon - 60.0 - 2.0 * smoothstep(33.0, 35.0, lat)) * 111195.0 * cos(lat * 0.01745329)));
}
