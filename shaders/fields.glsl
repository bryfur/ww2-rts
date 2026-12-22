// Fields: the land is divided into blocks, each cut into strips lying its own way. src/map/land.hpp plants hedges and
// walls along the same edges, so the two must stay alike.
const float FIELDS[4][5] = float[4][5](float[5](620, 16, 75, 170, 420), float[5](760, 45, 170, 180, 480), float[5](430, 55, 130, 90, 200), float[5](1500, 240, 620, 700, 1400));
const ivec2 AROUND[9] = ivec2[9](ivec2(0, 0), ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1), ivec2(1, 1), ivec2(-1, 1), ivec2(1, -1), ivec2(-1, -1));
struct Field { uint id; float edge; vec2 at; uint id_; };           // number, metres to its edge, position across and along it; number of its block

Field fieldAt(ivec2 w, vec2 f, int layout_) {
    int C = int(FIELDS[layout_][0]);
    ivec2 c = ivec2(floor(vec2(w) / float(C))), over = w - c * C;       // floorDiv without a division of whole numbers
    c += ivec2(greaterThanEqual(over, ivec2(C))) - ivec2(lessThan(over, ivec2(0)));
    vec2 p = vec2(w - c * C) + f;
    float best = 1e9, next = 1e9; uint id = 0u; vec2 rel = vec2(0);
    for (int k = 0; k < 9; ++k) {                                   // the middle one first, then only those that can still come nearer than the second best
        int i = AROUND[k].x, j = AROUND[k].y;
        vec2 least = max(vec2(i, j) * float(C) + 0.1 * float(C) - p, p - vec2(i, j) * float(C) - 0.9 * float(C));
        if (max(least.x, least.y) >= next) continue;
        uint h = hash(c + ivec2(i, j), 7u);
        vec2 q = (vec2(i, j) + vec2(unit(h), unit(h * 1664525u + 1013904223u)) * 0.8 + 0.1) * float(C);
        vec2 r = p - q;
        float d = max(abs(r.x), abs(r.y)) * 0.6 + length(r) * 0.4;
        if (d < best) { next = best; best = d; id = h; rel = r; } else next = min(next, d);
    }
    float a = unit(id * 69069u) * 3.1416;
    rel = mat2(cos(a), -sin(a), sin(a), cos(a)) * rel;
    float wide = mix(FIELDS[layout_][1], FIELDS[layout_][2], pow(unit(id * 40503u), 1.7)), len = mix(FIELDS[layout_][3], FIELDS[layout_][4], unit(id * 30011u));
    float x = rel.x / wide, sx = floor(x);
    float y = rel.y / len + unit(hash(ivec2(int(sx), int(id & 0xffffu)), 9u)) * 0.6, sy = floor(y);
    float ex = min(fract(x), 1.0 - fract(x)) * wide, ey = min(fract(y), 1.0 - fract(y)) * len;
    return Field(hash(ivec2(int(sx) + int(id & 0xfffu) * 64, int(sy)), id), min(min(ex, ey), (next - best) * 0.5), rel, id);
}
