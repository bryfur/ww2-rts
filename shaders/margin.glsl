// How the map ends: like a printed one. Its land lies between two meridians and two parallels; sea and land grow pale towards them, there is a thin frame with
// the degrees, and outside of it bare paper as far as one can see. After common.glsl. Whoever draws the world beyond takes this file out: terrain.frag, sky.frag.
const vec4 SHEET = vec4(-25.0, 34.0, 60.0, 72.0);                   // west, south, east, north, degrees: tools/map/vectors.py
const vec3 INK = vec3(0.17, 0.145, 0.12);

// Degrees of a point of the map, metres from 52 N 20 E: src/map/world.cpp, unproject(), on the sphere of the same area; within a kilometre.
vec2 lonLat(vec2 p) {
    const float R = 6371007.2, S0 = 0.786671, C0 = 0.617373;          // sine and cosine of the middle's authalic latitude
    float r = max(length(p), 1.0), c = 2.0 * asin(min(1.0, r / (2.0 * R))), s = sin(c), k = cos(c);
    float b = asin(k * S0 + p.y * s * C0 / r);
    return vec2(20.0 + degrees(atan(p.x * s, r * C0 * k - p.y * S0 * s)), degrees(b + 0.002240 * sin(2.0 * b)));
}
// Metres to the nearest edge; outside below 0. `along`: the degree that runs along this edge.
float inside(vec2 deg, out float along) {
    const float D = 111195.0;
    vec2 a = (deg - SHEET.xy) * D, b = (SHEET.zw - deg) * D;
    float side = min(a.x, b.x) * cos(radians(clamp(deg.y, SHEET.y, SHEET.w))), end = min(a.y, b.y);
    along = side < end ? deg.y : deg.x;
    return min(side, end);
}
vec3 paperLight() { return min(frame.sunlit * 0.60 + frame.skylit * 0.95, vec3(1.10)); }
vec3 barePaper() { return srgb(vec3(0.800, 0.752, 0.640)) * paperLight(); }
// e: pixels outside of the edge; px: metres a pixel.
vec3 framed(float e, float along, float px, float fibre) {
    e /= max(1.0, frame.screen.y / 1080.0);
    vec3 c = barePaper() * (0.965 + 0.07 * fibre), ink = srgb(INK) * paperLight();
    float every = px > 700.0 ? 5.0 : px > 120.0 ? 1.0 : 0.25;
    float bar = step(0.5, fract(along / every * 0.5)) * smoothstep(1.4, 2.0, e) * (1.0 - smoothstep(6.4, 7.0, e));
    float lines = max(max(1.0 - smoothstep(0.7, 1.5, abs(e - 0.8)), 0.9 * (1.0 - smoothstep(0.3, 1.0, abs(e - 7.0)))), 1.0 - smoothstep(0.9, 1.7, abs(e - 11.5)));
    return mix(c, ink, 0.86 * max(bar, lines));
}
