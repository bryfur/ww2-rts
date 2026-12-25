// The mesh of the land: where a corner of a tile's 64 x 64 squares stands. After land.glsl and tiles.glsl.
const int GRID = 64;            // quads along a tile; one more ring of vertices hangs down as a skirt
float heightAt(uint layer, vec2 p) {
    return textureLod(sampler2DArray(heights, SMOOTH), vec3((p * 256.0 + 1.5) / 259.0, layer), 0.0).r * 6553.5 - 500.0;
}
vec3 corner(Tile t, ivec2 c, out vec2 p, out float blend) {
    vec2 q = vec2(c);
    p = q / GRID;
    float d = length(vec3(t.origin + p * t.size, heightAt(t.layer, p) * frame.exag - frame.camZ));
    float m = clamp((d / t.reach - 0.84) / 0.15, 0.0, 1.0);
    if (t.level == 0) m = 0.0;
    p = (q - mod(q, 2.0) * m) / GRID;                               // odd vertices slide onto their neighbours
    float h = heightAt(t.layer, p);
    blend = t.level == 0 ? 0.0 : max(m, 1.0 - t.fade);
    if (blend > 0.0) h = mix(h, heightAt(t.parentLayer, t.parentOffset + p * 0.5), blend);
    return vec3(t.origin + p * t.size, h * frame.exag - frame.camZ);
}

#ifndef SHADOW
// What changes over hundreds of metres and more is worked out at the corners of the mesh; the fragments use it from near by (terrain.frag, `foot` below 3).
float broadly(vec2 p, float cell, vec2 s) { return textureLod(sampler2D(noises, REPEAT), fract((p + s) / (cell * 256.0)), 0.0).r; }
vec4 wideAt(Tile t, vec2 p, vec3 pos, out vec4 sky) {               // noise with knots of 5,200, 211 and 31,000 metres, the shade of clouds; and the weather there: snow, mud, frost, rain
    sky = vec4(0);
    if (t.size > 70000.0) return vec4(1);                           // seen from too far for that: the fragments ask themselves
    vec2 at = vec2(t.world) + p * t.size;
    float drift = broadly(at, 31000.0, vec2(42) * vec2(7919, 4241));
    vec2 stray = vec2(broadly(at, 90000.0, vec2(41) * vec2(7919, 4241)) + 0.5 * drift, broadly(at, 90000.0, vec2(43) * vec2(7919, 4241)) + 0.5 * broadly(at, 31000.0, vec2(44) * vec2(7919, 4241))) - 0.75;
    sky = textureLod(sampler2D(skies, SMOOTH), (at - vec2(MAP_ORIGIN)) / 8192000.0 + stray * 0.03, 0.0);
    return vec4(broadly(at, 5200.0, vec2(4) * vec2(7919, 4241)), broadly(at, 211.0, vec2(1) * vec2(7919, 4241)), drift, cloudShade(pos));
}
#endif
