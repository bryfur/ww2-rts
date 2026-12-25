// The ground inside a city (class City of map::Cover): what lies between its houses near by, and the city itself from where its houses are no longer drawn. After noise(), grain() and fieldAt().
float ends(float from, float half_, float foot) { return 1.0 - smoothstep(half_ - 0.5 * foot, half_ + 0.5 * foot, from); }       // 1 within half_ metres of a line, as much as shows in a pixel `foot` wide

vec3 pavement(ivec2 w, vec2 f, float road, float n2, float n3, float foot) {       // road: metres to the edge of the nearest street
    float fine = foot < 0.5 ? grain(w, f, foot) - 0.5 : 0.0;
    vec3 yard = mix(vec3(0.385, 0.37, 0.35), vec3(0.425, 0.40, 0.36), smoothstep(0.35, 0.70, n2)) * (0.86 + 0.24 * n3 + 0.30 * fine);            // cobbles, cinders, trodden earth
    vec3 flags = vec3(0.53, 0.52, 0.49) * (0.92 + 0.14 * n3 + 0.12 * fine);
    float kerb = smoothstep(0.35, 0.10, abs(road - 0.15)) * (1.0 - smoothstep(0.1, 0.4, foot));
    vec3 c = mix(yard, flags, 1.0 - smoothstep(2.9, 3.3 + foot, road));
    return srgb(c * (1.0 + 0.16 * kerb));
}

// A square or a quay: grey setts in fields of six metres with bands of paler flags between, a kerb where a street runs through.
vec3 setts(ivec2 w, vec2 f, float road, float n2, float n3, float foot) {
    vec2 p = vec2(w & 1023) + f, q = abs(fract(p / 6.0) - 0.5) * 6.0;
    float band = (1.0 - smoothstep(2.5 - foot, 2.6 + foot, max(q.x, q.y))) , grid = 1.0 - smoothstep(0.8, 3.0, foot);
    vec3 c = mix(vec3(0.555, 0.545, 0.515), mix(vec3(0.470, 0.462, 0.440), vec3(0.515, 0.503, 0.475), n2), mix(0.75, 0.55 + 0.45 * band, grid)) * (0.93 + 0.12 * n3);
    if (foot < 0.12) {                                              // the single stones, a hand wide, in rows
        vec2 s = p / vec2(0.18, 0.13); s.x += 0.5 * mod(floor(s.y), 2.0);
        vec2 e = abs(fract(s) - 0.5);
        c *= mix(1.0, 0.80 + 0.30 * unit(hash(ivec2(floor(s)), 59u)) - 0.30 * smoothstep(0.38, 0.48, max(e.x, e.y)), 1.0 - smoothstep(0.05, 0.12, foot));
    }
    float kerb = smoothstep(0.35, 0.10, abs(road - 0.15)) * (1.0 - smoothstep(0.1, 0.4, foot));
    return srgb(c * (1.0 + 0.16 * kerb));
}

// Roofs of plots 16 m wide, back to back round their yards, in blocks of 94 x 176 m with streets between, turned as the fields of country towns are: the true streets are drawn over them.
vec3 roofs(ivec2 w, vec2 f, float foot, float n1, float n2, float n0, int style) {
    const int SOUTH_ = 3, NORTH_ = 4, FRENCH_ = 1, POLISH_ = 2, RUSSIAN_ = 7;
    Field q = fieldAt(w, f, 2);
    vec2 at = q.at + vec2(47.0, 88.0), b = floor(at / vec2(94.0, 176.0)), in_ = at - b * vec2(94.0, 176.0) - vec2(47.0, 88.0);
    uint block = hash(ivec2(b), q.id_), lot = hash(ivec2(int(floor(in_.y / 16.0)), in_.x < 0.0 ? 1 : 2), block);
    float r = unit(lot), many = unit(block * 69069u), tiles = style == SOUTH_ ? 0.92 : style == FRENCH_ ? 0.10 : style == POLISH_ || style == RUSSIAN_ ? 0.13 : style == NORTH_ ? 0.35 : 0.55;
    tiles = clamp(tiles + 0.5 * (n1 - 0.5), 0.0, 1.0);
    vec3 dark = mix(vec3(0.33, 0.33, 0.335), vec3(0.42, 0.415, 0.41), fract(r * 7.3)), red = mix(vec3(0.43, 0.315, 0.265), vec3(0.49, 0.37, 0.30), fract(r * 5.1));
    vec3 mean = mix(vec3(0.375, 0.372, 0.37), vec3(0.46, 0.342, 0.283), tiles), c = mix(mean, r < tiles ? red : dark, 1.0 - smoothstep(3.0, 10.0, foot));
    float from = 40.0 - abs(in_.x);                                 // metres in from the street front
    float slope = clamp((from - 6.5) / 6.5, -1.0, 1.0);             // the front house has a ridge along the street
    float relief = 1.0 - smoothstep(3.0, 9.0, foot);
    c *= 1.0 + 0.10 * relief * sign(in_.x) * slope * float(from < 13.0);
    vec2 yard = vec2(from - 21.0, (fract(in_.y / 16.0) - (fract(r * 3.7) < 0.5 ? 0.36 : 0.64)) * 16.0);
    c *= 1.0 - 0.34 * ends(abs(yard.x), 8.0, foot) * ends(abs(yard.y), 4.6, foot) * (1.0 - smoothstep(3.5, 9.0, foot)) - 0.10 * smoothstep(3.5, 9.0, foot);      // the wells of the yards lie in shade
    float street = max(1.0 - ends(abs(in_.x), 40.0, foot), 1.0 - ends(abs(in_.y), 81.0, foot)) * (1.0 - smoothstep(16.0, 34.0, foot));
    c = mix(c, vec3(0.47, 0.455, 0.43), street * 0.55);
    if (many < 0.07) c = mix(c, vec3(0.37, 0.41, 0.24), 0.7 * (1.0 - street));      // a square with trees
    return srgb(c) * (0.86 + 0.28 * mix(n2, n0, smoothstep(10.0, 40.0, foot)));
}

// A suburb or a village from where its houses are no longer drawn: rows of roofs, 34 m from row to row, with gardens and yards between; two fifths of the ground are roofs and streets.
vec3 suburb(ivec2 w, vec2 f, float foot, float n1, float n2, float n3, int style, out float garden) {       // garden: how much of it is that, to be added by the caller
    // Quarters some 500 m across with wandering edges, each with its rows its own way: a tenth of what fieldAt() costs, and this lies under every pixel of a town.
    vec2 p = vec2(w & 511) + f + 260.0 * (vec2(n1, n2) - 0.5);
    float a = 3.1416 * unit(hash((w >> 9) + ivec2(floor(p / 512.0)), 53u)), row, r;
    vec2 q = mat2(cos(a), -sin(a), sin(a), cos(a)) * (vec2(w & 4095) + f);
    row = floor(q.x / 34.0), r = unit(hash(ivec2(int(row), int(floor(q.y / 13.0))), 54u));
    float lane = fract(q.y / 150.0 + 0.37 * fract(row * 0.5) * 2.0) * 150.0;        // lanes cut the rows, shifted from one pair of rows to the next
    float tiles = style == 3 ? 0.95 : style == 1 ? 0.45 : style == 2 || style == 7 ? 0.30 : style == 4 ? 0.45 : 0.75;       // as in roofs(): south, French, Polish and Russian, northern
    vec3 grey = vec3(0.37, 0.365, 0.355), red = vec3(0.47, 0.335, 0.275);
    float fine = 1.0 - smoothstep(6.0, 16.0, foot), there = ends(abs(q.x - (row + 0.5) * 34.0), 7.0, foot) * step(r, 0.74) * (1.0 - ends(abs(lane - 75.0), 5.0, foot));
    vec3 roof = srgb(mix(mix(grey, red, tiles), fract(r * 9.7) < tiles ? red : grey, fine) * (1.0 + 0.36 * fine * (fract(r * 31.3) - 0.5)));
    float built = mix(0.42, there, fine), light = 0.92 + 0.16 * mix(n2, n3, 0.5);
    garden = 0.55 * (1.0 - built) * light;
    return (0.45 * (1.0 - built) * srgb(vec3(0.42, 0.41, 0.33)) + built * roof) * light;                // and yards and lanes that are neither grass nor gravel
}

// The same town by its true streets: houses in a row along each, yards with their wings behind, another row across the yard. d: metres to the edge of the nearest street;
// to: the way to it, east and north; known: how much of that is known here, for further than eight cells from a street nobody has measured; dense: 1 in the paved inside, 0 among gardens.
// Where the houses themselves stand it is not drawn: it is what they look like from further off, and until they have come.
vec3 blocks(ivec2 w, vec2 f, float foot, float d, vec2 to, float dense, float n1, float n2, int style, uvec4 own, out float garden, out float paving) {        // garden, paving: how much of it is that, to be added by the caller
    const int SOUTH_ = 3, NORTH_ = 4, FRENCH_ = 1, POLISH_ = 2, RUSSIAN_ = 7;
    float turn = floor(atan(to.y, to.x) * (16.0 / 6.2831853) + 0.5), a = turn * (6.2831853 / 16.0);
    vec2 p = vec2(w & 255) + f, along = vec2(-sin(a), cos(a));                     // a lot is some 15 m of street front
    float s = dot(p, along) / mix(19.0, 15.0, dense), one = fract(s);
    uint lot = hash(ivec2(int(floor(s)), int(turn)), hash(w >> 8, 57u));
    float r = unit(lot), r1 = unit(lot * 69069u + 7u), r2 = unit(lot * 31u + 11u);
    float tiles = style == SOUTH_ ? 0.92 : style == FRENCH_ ? mix(0.55, 0.16, dense) : style == POLISH_ || style == RUSSIAN_ ? mix(0.30, 0.16, dense) : style == NORTH_ ? 0.38 : mix(0.80, 0.58, dense);
    tiles = clamp(tiles + 0.4 * (n1 - 0.5), 0.0, 1.0);
    // Of a city with houses of its own the colours are measured on the models themselves.
    bool mine = (own.w & 1u) != 0u;
    float share = mine ? float(own.x >> 24) * (1.0 / 255.0) : tiles;
    #define WALL (mine ? unpackUnorm4x8(own.z).rgb : vec3(0.70, 0.65, 0.56))
    #define MOST (mine ? 0.80 * mix(unpackUnorm4x8(own.y).rgb, unpackUnorm4x8(own.x).rgb, share) + 0.20 * unpackUnorm4x8(own.z).rgb : mix(vec3(0.430, 0.422, 0.412), vec3(0.535, 0.395, 0.310), tiles))
    float fine = 1.0 - smoothstep(5.0, 11.0, foot), front = mix(4.0, 2.4, dense), deep = mix(10.0, 13.0, dense);
    float row = ends(abs(d - front - deep * 0.5), deep * 0.5, foot) * mix(step(r2, 0.80) * ends(abs(one - 0.5) * 19.0, 6.5, foot), 1.0, dense);
    float back = front + deep + 12.0, in_ = d < back ? d - back : mod(d - back, 24.0), rear = ends(abs(in_ - 5.5), 5.5, foot) * step(r2, 0.80) * dense;            // and so on, row behind row, into the middle of a great block
    float wing = ends(abs(d - front - deep - 6.0), 6.0, foot) * (1.0 - smoothstep(0.40 - 0.04 * foot, 0.40 + 0.04 * foot, one)) * step(r1, 0.8) * dense;
    float built = max(row, max(rear, wing));
    // One side of a roof lies in the sun; behind the house, away from it, there is shade.
    vec2 day_ = normalize(frame.sun.xy + vec2(1e-4));
    float facing = dot(to, day_), side = row > 0.5 ? (d < front + deep * 0.5 ? 1.0 : -1.0) : in_ < 5.5 ? 1.0 : -1.0;
    vec3 c = mine ? unpackUnorm4x8(r < share ? own.x : own.y).rgb * (0.90 + 0.20 * r1) : r < share ? mix(vec3(0.46, 0.31, 0.24), vec3(0.60, 0.44, 0.335), r1) : mix(vec3(0.34, 0.34, 0.345), vec3(0.52, 0.51, 0.49), r1);
    c *= 1.0 + 0.24 * side * facing;
    float walls = (1.0 - smoothstep(1.0, 4.0, foot)) * ends(abs(d - front - 0.4), 0.7, foot) * row;
    c = mix(c, WALL, 0.5 * walls);
    vec3 yard = srgb(vec3(0.40, 0.38, 0.345)) * (0.70 + 0.3 * n2);
    float walk = 1.0 - smoothstep(front - 0.5 * foot, front + 0.5 * foot, d), open_ = fine * (1.0 - built);         // the pavement before the houses, in their shade if the sun stands behind them
    float mean = (1.0 - fine) * (0.90 + 0.2 * n2), full = mix(0.56, 0.93, dense);
    garden = open_ * (1.0 - walk) * (1.0 - dense) * (0.86 - 0.22 * step(d, front + deep + 5.0) * step(front + deep, d) * (0.5 + 0.5 * facing)) + mean * (1.0 - full);
    paving = open_ * walk * mix(1.0, 0.68, clamp(0.5 - 0.9 * facing, 0.0, 1.0));
    return fine * built * srgb(c) + (open_ * (1.0 - walk) * dense + mean * full * 0.25) * yard + mean * full * 0.75 * srgb(MOST);
}
