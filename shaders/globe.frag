#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#define GLOBE 2
#include "globe.glsl"
#include "ball.glsl"
layout(set = 1, binding = 1, std430) readonly buffer Countries { vec4 colour[]; } countries;        // the chart's, by number
layout(set = 1, binding = 2, std430) readonly buffer Areas { uvec2 colour[]; } areas;               // the world's: whose land it is, and whose army holds it, or the same
layout(set = 2, binding = 3) uniform texture2D cover;               // wood, corn, bare, ice; the rest is grass
layout(set = 2, binding = 4) uniform utexture2D area;
layout(set = 2, binding = 5) uniform texture2DArray snows;          // by month
layout(set = 2, binding = 6) uniform utexture2D owners;             // of the chart, a kilometre fine
layout(set = 2, binding = 7) uniform texture2D noises;
layout(location = 0) in vec3 vPlace;
layout(location = 1) in vec2 vChart;
layout(location = 2) in vec3 vPos;
layout(location = 3) in vec3 vUp;
layout(location = 4) flat in uint vWhich;
layout(location = 0) out vec4 outColour;

// Land in the colours shaders/terrain.frag gives it from high up.
vec3 landOf(vec4 c, vec4 g, float metres, float month, float n) {
    float dry = g.b;
    vec3 green = mix(vec3(0.425, 0.450, 0.235), vec3(0.560, 0.505, 0.320), dry);
    float dead = clamp(1.0 - smoothstep(3.6, 5.0, month) + smoothstep(10.5, 12.0, month), 0.0, 1.0) * (1.0 - g.a);
    green = mix(green, mix(vec3(0.45, 0.42, 0.28), vec3(0.42, 0.45, 0.24), dry), dead * 0.75);
    green = mix(green, vec3(0.36, 0.47, 0.17), smoothstep(4.3, 5.2, month) * (1.0 - smoothstep(6.0, 7.3, month)) * 0.6 * (1.0 - dry));
    green = mix(green, vec3(0.36, 0.44, 0.18), g.a * (1.0 - dry) * 0.7);
    green = mix(green, vec3(0.46, 0.44, 0.31), smoothstep(1700.0, 3200.0, metres) * 0.6);
    vec3 grass = srgb(green);
    vec3 leafy = mix(vec3(0.25, 0.31, 0.14), mix(vec3(0.39, 0.275, 0.115), vec3(0.25, 0.31, 0.14), 1.0 - 0.75 * turned(month)), 1.0);
    leafy = mix(vec3(0.24, 0.215, 0.185), leafy, max(leaves(month), smoothstep(0.35, 0.7, dry)));
    vec3 wood = srgb(mix(mix(leafy, vec3(0.175, 0.245, 0.140), g.g), vec3(0.165, 0.265, 0.115), g.a)) * 0.95;
    float gold = smoothstep(6.4, 7.4, month) * (1.0 - smoothstep(10.0, 11.0, month)), sprout = smoothstep(3.8, 5.0, month) * (1.0 - gold);
    vec3 crop = srgb(mix(mix(vec3(0.44, 0.38, 0.27), vec3(0.42, 0.45, 0.22), max(sprout, 0.25)), mix(vec3(0.545, 0.495, 0.310), vec3(0.600, 0.515, 0.345), dry), max(gold, g.a * 0.5)));
    vec3 bare = srgb(mix(vec3(0.485, 0.465, 0.430), mix(vec3(0.660, 0.575, 0.440), vec3(0.725, 0.630, 0.470), n), dry));
    vec3 col = grass * max(1.0 - dot(c, vec4(1.0)), 0.0) + wood * c.r + crop * c.g + bare * c.b + vec3(0.86, 0.89, 0.93) * c.a;
    return col * (0.92 + 0.16 * n);
}

void main() {
    Ball b = balls.b[vWhich];
    vec3 u = normalize(vPlace);
    Spot s = spotAt(u, dFdx(vPlace), dFdy(vPlace));
    vec2 chart = vChart;
    float ball = 1.0 - b.n.w, foot = max(b.look.z, 1.0), under = chartShare(s.uv);
    bool onChart = under > 0.0 && all(lessThan(abs(vChart), vec2(5.0e6)));
    if (onChart && under * frame.globe.x > 0.996) { outColour = vec4(0.0, 0.0, 0.0, 1.0); return; }     // the chart comes over it
    float foot_ = max(length(dFdx(vPlace)), length(dFdy(vPlace))) * BALL, thin = min(length(dFdx(vPlace)), length(dFdy(vPlace))) * BALL;       // metres to a pixel here, along and across the slope
    vec4 g = FAR(farGround, s, b.least.x);
    float km = (FAR(farCoast, s, b.least.y).r * 255.0 - 128.0) * 40.0 / 127.0;
    float shade = FAR(farShade, s, b.least.z).r * 255.0 / 128.0;
    vec4 c = FAR(cover, s, b.least.w);
    float n = texture(sampler2D(noises, REPEAT), s.uv * vec2(2.0, 1.0) * 3.0).r * 0.6 + texture(sampler2D(noises, REPEAT), s.uv * vec2(2.0, 1.0) * 13.0 + 0.37).r * 0.4;
    float metres = heightOf(g.r);
    float dryland = smoothstep(-0.6, 0.6, km * 1000.0 / max(sqrt(foot_ * thin), 300.0));

    float month = b.look.y, there = s.lat < 0.0 ? month + 6.0 : month;             // south of the line it is winter in July
    if (there >= 13.0) there -= 12.0;
    vec3 ground = landOf(c, g, metres, there, n);
    float at = month - 1.5, m0 = floor(at), white = 0.0;
    if (abs(s.lat) > 0.30) white = mix(textureLod(sampler2DArray(snows, SMOOTH), vec3(s.uv, mod(m0 + 12.0, 12.0) + 0.01), 0.0).r, textureLod(sampler2DArray(snows, SMOOTH), vec3(s.uv, mod(m0 + 13.0, 12.0) + 0.01), 0.0).r, at - m0);
    white *= smoothstep(0.35, 0.50, abs(s.lat) + 0.15 * step(0.0, metres) * smoothstep(1500.0, 4000.0, metres));
    float lying = smoothstep(0.10, 0.42, white + 0.10 * (n - 0.5) + 0.05 * smoothstep(500.0, 2500.0, metres) * step(0.05, white));
    ground = mix(ground, vec3(0.80, 0.83, 0.88), lying * (0.95 - 0.55 * c.r));

    // The light of a printed relief; the ball itself is lit from its upper left, and as bright in the middle as the chart was.
    float relief = mix(shade, 1.0 + (shade - 1.0) * 1.35, smoothstep(4000.0, 12000.0, foot));
    vec3 light = frame.sunlit * vec3(0.62, 0.64, 0.69) * relief + frame.skylit;
    vec3 up = normalize(vUp), to = normalize(vec3(-0.42, 0.50, 0.86));
    light *= mix(1.0, clamp(0.34 + 0.66 * max(dot(up, to), 0.0) / to.z, 0.0, 1.12), ball);
    vec3 col = ground * light;
    vec3 seaLight = frame.sunlit * vec3(0.62, 0.64, 0.69) + frame.skylit;
    seaLight *= mix(1.0, clamp(0.34 + 0.66 * max(dot(up, to), 0.0) / to.z, 0.0, 1.12), ball);
    vec3 sea = seaOf(g.r, relief) * (0.45 + 0.55 * seaLight) * mix(1.0, clamp(0.34 + 0.66 * max(dot(up, to), 0.0) / to.z, 0.0, 1.12), ball * 0.6);
    // Pack ice: floes that close up to the north.
    float floes = 0.5;
    if (white > 0.1 && metres < 0.0) floes = textureLod(sampler2D(noises, REPEAT), s.uv * vec2(2.0, 1.0) * 41.0, max(log2(foot * 0.0021), 0.0)).r;
    float ice = smoothstep(0.0, 0.30, white - 0.30 + 0.35 * (floes - 0.5)) * smoothstep(1.00, 1.16, abs(s.lat)) * step(metres, 0.0);
    sea = mix(sea, vec3(0.62, 0.68, 0.74) * light, ice * 0.80);

    // Whose land. Colours of the time's atlases, laid thinly over the relief; another's army on it: stripes of his colour.
    vec3 nation = vec3(0);
    float owned = 0.0;
    if (onChart) {
        ivec2 cell = ivec2((chart - vec2(MAP_ORIGIN)) * 0.001);
        uint own = texelFetch(owners, clamp(cell, ivec2(0), ivec2(8191)), 0).r;
        if (own != 0u && own != 255u) nation = srgb(countries.colour[own].rgb), owned = 1.0;
    } else {
        ivec2 size = textureSize(area, 0), cell = ivec2(floor(s.uv * vec2(size)));
        uvec2 v = texelFetch(area, ivec2((cell.x % size.x + size.x) % size.x, clamp(cell.y, 0, size.y - 1)), 0).rg;
        uvec2 k = areas.colour[v.r + (v.g << 8)];
        if (k.x != 0u) {
            nation = srgb(unpackUnorm4x8(k.x).rgb), owned = 1.0;
            if (k.y != k.x) {
                float every = exp2(ceil(log2(foot * 9.0))), way = (s.lat + s.lon * cos(s.lat)) * BALL * 0.7071 / every;
                nation = mix(nation, srgb(unpackUnorm4x8(k.y).rgb), smoothstep(0.42, 0.52, abs(fract(way) - 0.5) * 2.0));
            }
        }
    }
    float lum = dot(col, vec3(0.3, 0.6, 0.1));
    nation = mix(vec3(dot(nation, vec3(0.3, 0.6, 0.1))), nation, mix(1.0, 0.82, ball));
    vec3 wash = b.look.w > 0.5 ? nation * (0.62 + 0.5 * min(lum, 0.6)) : nation * (0.35 + 2.1 * lum);
    col = mix(col, wash, owned * b.look.x * 0.5 * smoothstep(180.0, 900.0, foot));

    col = mix(sea, col, dryland);
    // The shore in ink, finer than a border.
    float px = sqrt(foot_ * thin) / 1000.0;
    float shore = 1.0 - smoothstep(0.35, 1.25, abs(km) / max(px, 0.3));
    col = mix(col, srgb(vec3(0.10, 0.13, 0.15)), shore * 0.50 * smoothstep(1500.0, 6000.0, foot));
    // Every fifteen degrees a hair line, on the sea alone.
    vec2 deg = vec2(s.lon, s.lat) * 57.2957795 / 15.0, line = abs(fract(deg - 0.5) - 0.5) / max(vec2(length(vec2(s.dx.x, s.dy.x)) * 24.0, length(vec2(s.dx.y, s.dy.y)) * 12.0), vec2(1e-6));
    float net = max(1.0 - smoothstep(0.3, 1.1, line.y), (1.0 - smoothstep(0.3, 1.1, line.x)) * step(abs(s.lat), 1.3963));
    col = mix(col, col * 1.0 + 0.055, net * ball * (1.0 - dryland) * 0.75);

    // Thin air: haze as over the chart while it is flat, a blue rim once it is round.
    vec3 seen = normalize(-vPos);
    float rim = 1.0 - max(dot(up, seen), 0.0);
    vec3 round_ = mix(col, srgb(vec3(0.50, 0.66, 0.80)) * clamp(0.25 + 0.9 * dot(up, to), 0.05, 1.0), 0.62 * pow(rim, 2.6));
    outColour = vec4(mix(haze(col, vPos), round_, ball), 1.0);
}
