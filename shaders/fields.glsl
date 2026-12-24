// Fields: the land is divided into blocks, each cut into strips lying its own way. src/map/land.hpp plants hedges and
// walls along the same edges, so the two must stay alike.
const float FIELDS[4][5] = float[4][5](float[5](620, 16, 75, 170, 420), float[5](760, 45, 170, 180, 480), float[5](430, 55, 130, 90, 200), float[5](1500, 240, 620, 700, 1400));
const ivec2 AROUND[9] = ivec2[9](ivec2(0, 0), ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1), ivec2(1, 1), ivec2(-1, 1), ivec2(1, -1), ivec2(-1, -1));
struct Field {
    uint id; float edge; vec2 at; uint id_;                     // number, metres to its edge, position across and along it; number of its block
    vec4 to; vec2 lie;                                          // metres to its four sides: across below, above, along below, above; which way across is
    uint other; vec2 mid, mid_; float best, next;               // the next block; the place seen from the middle of either; how far each is, as blocks are measured
};

float blockwise(vec2 r) { return max(abs(r.x), abs(r.y)) * 0.6 + length(r) * 0.4; }
// The strip of block `id` that lies `r` metres from its middle.
Field stripAt(uint id, vec2 r, int layout_) {
    Field q;
    float a = unit(id * 69069u) * 3.1416, turn = unit(id * 9973u) * 6.2832;
    q.lie = vec2(cos(a), sin(a));
    vec2 rel = vec2(dot(q.lie, r), dot(vec2(-q.lie.y, q.lie.x), r));
    // No plough goes by the ruler: the borders sway by a metre or so, and the rows with them.
    rel += vec2(0.9 * sin(rel.y * 0.041 + turn) + 0.35 * sin(rel.y * 0.127 + 2.0 * turn), 0.8 * sin(rel.x * 0.057 + turn) + 0.3 * sin(rel.x * 0.171 + 3.0 * turn));
    float wide = mix(FIELDS[layout_][1], FIELDS[layout_][2], pow(unit(id * 40503u), 1.7)), len = mix(FIELDS[layout_][3], FIELDS[layout_][4], unit(id * 30011u));
    float x = rel.x / wide, sx = floor(x);
    float y = rel.y / len + unit(hash(ivec2(int(sx), int(id & 0xffffu)), 9u)) * 0.6, sy = floor(y);
    x -= sx, y -= sy;
    q.to = vec4(x * wide, (1.0 - x) * wide, y * len, (1.0 - y) * len);
    q.id = hash(ivec2(int(sx) + int(id & 0xfffu) * 64, int(sy)), id), q.id_ = id, q.at = rel;
    q.edge = min(min(q.to.x, q.to.y), min(q.to.z, q.to.w));
    q.other = 0u, q.mid = r, q.mid_ = vec2(0), q.best = 0.0, q.next = 0.0;
    return q;
}
Field fieldAt(ivec2 w, vec2 f, int layout_) {
    int C = int(FIELDS[layout_][0]);
    ivec2 c = ivec2(floor(vec2(w) / float(C))), over = w - c * C;       // floorDiv without a division of whole numbers
    c += ivec2(greaterThanEqual(over, ivec2(C))) - ivec2(lessThan(over, ivec2(0)));
    vec2 p = vec2(w - c * C) + f;
    float best = 1e9, next = 1e9; uint id = 0u, other = 0u; vec2 mid = vec2(0), mid_ = vec2(0);
    for (int k = 0; k < 9; ++k) {                                   // the middle one first, then only those that can still come nearer than the second best
        int i = AROUND[k].x, j = AROUND[k].y;
        vec2 least = max(vec2(i, j) * float(C) + 0.1 * float(C) - p, p - vec2(i, j) * float(C) - 0.9 * float(C));
        if (max(least.x, least.y) >= next) continue;
        uint h = hash(c + ivec2(i, j), 7u);
        vec2 r = p - (vec2(i, j) + vec2(unit(h), unit(h * 1664525u + 1013904223u)) * 0.8 + 0.1) * float(C);
        float d = blockwise(r);
        if (d < best) { next = best, other = id, mid_ = mid; best = d, id = h, mid = r; } else if (d < next) next = d, other = h, mid_ = r;
    }
    Field q = stripAt(id, mid, layout_);
    q.edge = min(q.edge, (next - best) * 0.5), q.other = other, q.mid = mid, q.mid_ = mid_, q.best = best, q.next = next;
    return q;
}
// Metres one can go this way (east, north) before the field ends.
float wayOut(Field q, vec2 go) {
    vec2 d = vec2(dot(q.lie, go), dot(vec2(-q.lie.y, q.lie.x), go));
    float s = min((d.x > 0.0 ? q.to.y : q.to.x) / max(abs(d.x), 1e-3), (d.y > 0.0 ? q.to.w : q.to.z) / max(abs(d.y), 1e-3));
    float nears = blockwise(q.mid + go) - q.best + q.next - blockwise(q.mid_ + go);
    return nears > 1e-3 ? min(s, (q.next - q.best) / nears) : s;
}
// The place so many metres that way, in the same field: quicker than to ask anew.
Field slid(Field q, vec2 by) {
    vec2 d = vec2(dot(q.lie, by), dot(vec2(-q.lie.y, q.lie.x), by));
    q.at += d, q.to += vec4(d.x, -d.x, d.y, -d.y), q.mid += by, q.mid_ += by, q.best = blockwise(q.mid), q.next = blockwise(q.mid_);
    q.edge = min(min(min(q.to.x, q.to.y), min(q.to.z, q.to.w)), (q.next - q.best) * 0.5);
    return q;
}
// The same where another field may lie: in this block or in the next.
Field beyond(Field q, vec2 by, int layout_) {
    vec2 r = q.mid + by, r_ = q.mid_ + by;
    float d = blockwise(r), d_ = blockwise(r_);
    bool same = d <= d_ || q.other == 0u;
    Field n = stripAt(same ? q.id_ : q.other, same ? r : r_, layout_);
    n.other = same ? q.other : q.id_, n.mid_ = same ? r_ : r, n.best = min(d, d_), n.next = same ? d_ : d;
    n.edge = min(n.edge, (n.next - n.best) * 0.5);
    return n;
}

// What stands on a field in a month, and how high, metres. The same numbers as tilth() in src/map/land.hpp and tilled() in src/render/cover.cpp: change all three.
const int F_EARTH = 0, F_YOUNG = 1, F_CORN = 2, F_STUBBLE = 3, F_SKIMMED = 4, F_POTATOES = 5, F_BEET = 6, F_CLOVER = 7, F_FALLOW = 8;
struct Grown { int kind; float high, m, cut, v; };                  // m: the month by this field's own calendar; cut: when its corn was, or will be; v: its lot
Grown grownOn(uint id, float month, int style) {
    float u = unit(id), v = unit(id * 7919u), r = unit(id * 53u);
    Grown g = Grown(F_EARTH, 0.0, month + (style == 3 ? 0.8 : style == 4 ? -0.6 : 0.0) + 0.5 * (v - 0.5), 0.0, v);
    if (g.m >= 13.0) g.m -= 12.0;
    float m = g.m;
    if (u < 0.44) {                                                 // rye and wheat, sown in autumn; its stubble is skimmed on one field in three
        g.cut = 7.9;
        if (m >= 9.3 + 0.7 * unit(id * 71u)) g.kind = m > 10.7 ? F_YOUNG : F_EARTH, g.high = 0.06;
        else if (m >= 7.9) g.kind = m > 8.3 + 0.7 * r && unit(id * 311u) < 0.33 ? F_SKIMMED : F_STUBBLE, g.high = 0.12;
        else g.kind = m < 5.0 ? F_YOUNG : F_CORN, g.high = 0.10 + 1.0 * smoothstep(4.0, 6.0, m);
    } else if (u < 0.64) {                                          // oats, barley, buckwheat, lupins: the last of it stands into September
        g.cut = 8.2 + 1.1 * r;
        if (m >= g.cut + 0.3 + 0.6 * unit(id * 71u) || m < 4.6) g.kind = F_EARTH;
        else if (m >= g.cut) g.kind = F_STUBBLE, g.high = 0.12;
        else g.kind = m < 5.4 ? F_YOUNG : F_CORN, g.high = 0.85 * smoothstep(4.6, 6.4, m);
    } else if (u < 0.86) {
        float grown = smoothstep(5.8, 6.9, m) * (1.0 - smoothstep(9.9, 10.5, m));
        g.kind = grown < 0.1 ? F_EARTH : unit(id * 104729u) < 0.35 ? F_BEET : F_POTATOES, g.high = grown * (g.kind == F_BEET ? 0.42 : 0.48);
    } else {
        float alive = smoothstep(3.8, 5.2, m) * (1.0 - smoothstep(10.6, 11.8, m));
        g.kind = u < 0.94 ? F_CLOVER : F_FALLOW, g.high = (g.kind == F_CLOVER ? 0.24 : 0.34) * alive;
    }
    return g;
}
