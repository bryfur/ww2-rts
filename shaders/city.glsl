// The ground inside a city (class City of map::Cover): what lies between its houses near by, and the city itself from where its houses are no longer drawn. After noise(), grain() and fieldAt().
float ends(float from, float half_, float foot) { return 1.0 - smoothstep(half_ - 0.5 * foot, half_ + 0.5 * foot, from); }       // 1 within half_ metres of a line, as much as shows in a pixel `foot` wide

vec3 pavement(ivec2 w, vec2 f, float road, float n2, float n3, float foot) {       // road: metres to the edge of the nearest street
    float fine = foot < 0.5 ? grain(w, f, foot) - 0.5 : 0.0;
    vec3 yard = mix(vec3(0.385, 0.37, 0.35), vec3(0.45, 0.415, 0.36), smoothstep(0.40, 0.62, n2)) * (0.86 + 0.24 * n3 + 0.30 * fine);            // cobbles, cinders, trodden earth
    vec3 flags = vec3(0.53, 0.52, 0.49) * (0.92 + 0.14 * n3 + 0.12 * fine);
    float kerb = smoothstep(0.35, 0.10, abs(road - 0.15)) * (1.0 - smoothstep(0.1, 0.4, foot));
    vec3 c = mix(yard, flags, 1.0 - smoothstep(2.9, 3.3 + foot, road));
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
    c *= 1.0 - 0.34 * ends(abs(yard.x), 8.0, foot) * ends(abs(yard.y), 4.6, foot) * (1.0 - smoothstep(6.0, 20.0, foot)) - 0.12 * smoothstep(6.0, 20.0, foot);      // the wells of the yards lie in shade
    float street = max(1.0 - ends(abs(in_.x), 40.0, foot), 1.0 - ends(abs(in_.y), 81.0, foot)) * (1.0 - smoothstep(16.0, 34.0, foot));
    c = mix(c, vec3(0.47, 0.455, 0.43), street * 0.55);
    if (many < 0.07) c = mix(c, vec3(0.37, 0.41, 0.24), 0.7 * (1.0 - street));      // a square with trees
    return srgb(c) * (0.86 + 0.28 * mix(n2, n0, smoothstep(10.0, 40.0, foot)));
}
