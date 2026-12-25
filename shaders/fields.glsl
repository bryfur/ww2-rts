// Fields: the land is divided into blocks, each cut into strips lying its own way. src/map/land.hpp plants hedges and
// walls along the same edges, so the two must stay alike.
const float FIELDS[6][5] = float[6][5](float[5](620, 16, 75, 170, 420), float[5](760, 45, 170, 180, 480), float[5](430, 55, 130, 90, 200), float[5](1500, 240, 620, 700, 1400), float[5](330, 13, 34, 26, 78), float[5](700, 14, 36, 130, 340));      // the last two are Asia's: paddy, and the narrow strips of the north
const ivec2 AROUND[9] = ivec2[9](ivec2(0, 0), ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1), ivec2(1, 1), ivec2(-1, 1), ivec2(1, -1), ivec2(-1, -1));
struct Field {
    uint id; float edge; vec2 at; uint id_;                     // number, metres to its edge, position across and along it; number of its block
    vec4 to; vec2 lie;                                          // metres to its four sides: across below, above, along below, above; which way across is
    uint other; vec2 mid, mid_;                                 // the next block; the place seen from the middle of either
};

float blockwise(vec2 r) { return max(abs(r.x), abs(r.y)) * 0.6 + length(r) * 0.4; }
float between(Field q) { return q.other == 0u ? 1e9 : blockwise(q.mid_) - blockwise(q.mid); }        // how much further the middle of the next block is than that of its own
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
    q.other = 0u, q.mid = r, q.mid_ = vec2(0);
    return q;
}
// The two blocks nearest to a place, and it seen from the middle of either: all one has to remember of a field to work it out again.
struct Blocks { uint id, other; vec2 mid, mid_; };
Blocks blocksAt(ivec2 w, vec2 f, int layout_) {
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
    return Blocks(id, other, mid, mid_);
}
Field fieldOf(Blocks b, int layout_) {
    Field q = stripAt(b.id, b.mid, layout_);
    q.other = b.other, q.mid_ = b.mid_;
    q.edge = min(q.edge, between(q) * 0.5);
    return q;
}
Field fieldAt(ivec2 w, vec2 f, int layout_) { return fieldOf(blocksAt(w, f, layout_), layout_); }
// Metres one can go this way (east, north) before the field ends.
float wayOut(Field q, vec2 go) {
    vec2 d = vec2(dot(q.lie, go), dot(vec2(-q.lie.y, q.lie.x), go));
    float s = min((d.x > 0.0 ? q.to.y : q.to.x) / max(abs(d.x), 1e-3), (d.y > 0.0 ? q.to.w : q.to.z) / max(abs(d.y), 1e-3));
    float left = between(q), nears = blockwise(q.mid + go) - blockwise(q.mid_ + go) + left;
    return nears > 1e-3 && q.other != 0u ? min(s, left / nears) : s;
}
// The place so many metres that way, in the same field: quicker than to ask anew.
Field slid(Field q, vec2 by) {
    vec2 d = vec2(dot(q.lie, by), dot(vec2(-q.lie.y, q.lie.x), by));
    q.at += d, q.to += vec4(d.x, -d.x, d.y, -d.y), q.mid += by, q.mid_ += by;
    q.edge = min(min(min(q.to.x, q.to.y), min(q.to.z, q.to.w)), between(q) * 0.5);
    return q;
}
// The same where another field may lie: in this block or in the next.
Field beyond(Field q, vec2 by, int layout_) {
    vec2 r = q.mid + by, r_ = q.mid_ + by;
    float d = blockwise(r), d_ = blockwise(r_);
    bool same = d <= d_ || q.other == 0u;
    Field n = stripAt(same ? q.id_ : q.other, same ? r : r_, layout_);
    n.other = same ? q.other : q.id_, n.mid_ = same ? r_ : r;
    n.edge = min(n.edge, between(n) * 0.5);
    return n;
}

// What stands on a field in a month, and how high, metres. The same numbers as tilth() in src/map/land.hpp and tilled() in src/render/cover.cpp: change all three.
const int F_EARTH = 0, F_YOUNG = 1, F_CORN = 2, F_STUBBLE = 3, F_SKIMMED = 4, F_POTATOES = 5, F_BEET = 6, F_CLOVER = 7, F_FALLOW = 8;
const int F_FLOOD = 9, F_RICE = 10, F_PADDY = 11;                   // under water and bare; rice from the planting to the harvest, `cut` says how far: 0 planted, 1 closed, 2 ripe; its stubble
struct Grown { int kind; float high, m, cut, v, wet; };             // m: the month by this field's own calendar; cut: when its corn was, or will be; v: its lot; wet: how much of a plot is a mirror
Grown grownOn(uint id, float month, int style) {
    float u = unit(id), v = unit(id * 7919u), r = unit(id * 53u);
    Grown g = Grown(F_EARTH, 0.0, month + (style == 3 ? 0.8 : style == 4 ? -0.6 : 0.0) + 0.5 * (v - 0.5), 0.0, v, 0.0);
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

// ---- Asia: data/world/farming_asia.tsv. rice() and dry() in src/map/land.hpp have the same numbers: change both.
float turned12(float m) { return m < 1.0 ? m + 12.0 : m >= 13.0 ? m - 12.0 : m; }
// A plot of rice in a month. Water comes to a whole block of plots at once, so its lot moves the calendar more than the plot's own.
Grown riceOn(uint id, uint block, float month, int water) {
    float v = unit(id * 7919u), late = 1.0 * (unit(block * 5647u) - 0.5) + 0.45 * (v - 0.5);
    Grown g = Grown(F_PADDY, 0.05, 12.0, 0.0, v, 0.0);
    float m = turned12(month - late - (water == 3 ? 5.0 : 0.0));
    // Ploughed under water, planted, closed over it, ripe, cut.
    float flood = 5.6, plant = 6.3, close = 7.8, ripe = 9.6, cut = 10.3;
    if (water == 1) { if (m < 6.6) flood = 2.7, plant = 3.4, close = 4.7, ripe = 6.1, cut = 6.6; else flood = 6.6, plant = 7.2, close = 8.5, ripe = 10.3, cut = 10.9; }
    else if (water >= 2) flood = 6.2, plant = 7.2, close = 8.8, ripe = 11.2, cut = 12.1;
    if (m >= flood && m < plant) g.kind = F_FLOOD, g.wet = smoothstep(flood, flood + 0.15, m), g.high = 0.0;
    else if (m >= plant && m < cut) {
        g.kind = F_RICE, g.cut = m < close ? (m - plant) / (close - plant) : 1.0 + clamp((m - close) / (ripe - close), 0.0, 1.0);
        g.high = 0.16 + 0.80 * smoothstep(0.0, 1.0, g.cut), g.wet = 0.72 * (1.0 - smoothstep(0.05, 0.80, g.cut));
    } else if (water == 0 && unit(id * 6151u) < 0.42) {             // wheat or rape on it in winter
        g.m = turned12(m + 2.4), g.cut = 7.9;
        if (m > 10.9 || m < 3.0) g.kind = F_YOUNG, g.m = 4.0, g.high = 0.08;
        else if (m < 5.5) g.kind = F_CORN, g.high = 0.12 + 0.85 * smoothstep(3.0, 4.6, m);
        else g.kind = F_EARTH, g.high = 0.0;
    } else if (water >= 2 && m > 1.5 && m < flood) g.kind = unit(id * 911u) < 0.4 ? F_EARTH : F_PADDY;           // the hot season: grey stubble and cracked earth
    return g;
}
// Dry land: the north of China (`tropic` false), and India's and Burma's.
Grown dryOn(uint id, float month, bool tropic) {
    float u = unit(id), v = unit(id * 7919u);
    Grown g = Grown(F_EARTH, 0.0, 0.0, 0.0, v, 0.0);
    float m = turned12(month - 0.5 * (v - 0.5));
    if (tropic) {
        if (u < 0.55) {                                             // millet, cotton, maize with the rains
            if (m >= 6.8 && m < 11.0) g.kind = m < 7.4 ? F_YOUNG : F_CORN, g.high = 1.3 * smoothstep(6.8, 8.8, m) + 0.06, g.m = m < 7.4 ? 4.6 : m - 3.3, g.cut = 7.9;
            else if (m >= 11.0 || m < 2.0) g.kind = F_STUBBLE, g.m = 11.5, g.high = 0.12;
        } else if (u < 0.85) {                                      // wheat and gram in winter
            if (m >= 11.2 || m < 1.6) g.kind = F_YOUNG, g.m = 4.6, g.high = 0.12;
            else if (m < 4.0) g.kind = F_CORN, g.high = 0.3 + 0.5 * smoothstep(1.6, 2.6, m), g.m = m + 4.0, g.cut = 7.9;
            else if (m < 5.5) g.kind = F_STUBBLE, g.m = 11.5, g.high = 0.10;
        } else g.kind = F_FALLOW, g.high = 0.15, g.m = m > 6.8 && m < 11.0 ? 7.0 : 2.0;
    } else if (u < 0.52) {                                          // wheat in winter; on half of it soya or maize after it
        if (m >= 10.4 || m < 3.2) g.kind = F_YOUNG, g.m = m > 10.4 ? 3.9 : 4.2, g.high = 0.06;
        else if (m < 6.4) g.kind = F_CORN, g.high = 0.12 + 0.85 * smoothstep(3.2, 5.2, m), g.m = m + 1.4, g.cut = 7.9;
        else if (m < 6.9) g.kind = F_STUBBLE, g.m = 11.5, g.high = 0.12;
        else if (m < 9.6 && unit(id * 311u) < 0.6) g.kind = m < 7.5 ? F_YOUNG : F_BEET, g.high = 0.50 * smoothstep(6.9, 8.0, m), g.m = 7.0;
    } else if (u < 0.9) {                                           // kaoliang, over a man's head from July on, and millet
        bool tall = unit(id * 4211u) < 0.55;
        if (m >= 5.0 && m < 9.4) g.kind = m < 6.0 ? F_YOUNG : F_CORN, g.high = 0.08 + (tall ? 2.6 : 1.1) * smoothstep(5.2, 7.6, m), g.m = m < 6.0 ? 4.6 : m - 1.8, g.cut = 7.9;
        else if (m >= 9.4 && m < 10.8) g.kind = F_STUBBLE, g.m = 11.5, g.high = 0.14;
    } else if (m > 5.2 && m < 10.2) g.kind = F_POTATOES, g.m = 7.0, g.high = 0.45 * smoothstep(5.4, 7.0, m);       // cotton
    return g;
}
Grown grownAt(Field q, float month, int style, int layout_, int water, float most) {
    if (layout_ < 4 && water < 0) return grownOn(q.id, month, style);
    if (layout_ == 4 && unit(q.id_ * 88339u) < most) return riceOn(q.id, q.id_, month, water);
    return dryOn(q.id, month, water != 0 || layout_ == 2);
}
// On a slope the plots are steps along it, a wall or a bank of earth below each. `high`: metres above the sea; `rise`: metres a metre, east and north.
void terrace(inout Field q, float high, vec2 rise, float wander) {
    float s = length(rise), step_ = exp2(floor(log2(clamp(s * 11.0, 0.4, 5.0)) + 0.5)), h = high / step_ + wander, k = floor(h), up = h - k, wide = step_ / s;
    vec2 along = vec2(-rise.y, rise.x) / s;
    float x = dot(q.mid, along) / 42.0 + unit(hash(ivec2(int(k), int(q.id_ & 0xffffu)), 13u)), c = floor(x);
    x -= c;
    q.lie = rise / s, q.at = vec2(up * wide, x * 42.0), q.to = vec4(up * wide, (1.0 - up) * wide, x * 42.0, (1.0 - x) * 42.0);
    q.id = hash(ivec2(int(k), int(c)), q.id_), q.edge = min(min(q.to.x, q.to.y), min(q.to.z, q.to.w));
}
