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
