// What a meadow is like from place to place, for the ground (terrain.frag) and for what grows on it (cover.vert). After noise(). The tussocks
// and the path are worked out in src/render/cover.cpp too, and must stay alike.
vec2 damp(ivec2 w, vec2 f, float foot) {                            // how wet it is, and how dry, each 0 to 1
    float at = noise(w, f, 89, 50u, foot) * 0.45 + noise(w, f, 23, 51u, foot) * 0.37 + noise(w, f, 6, 52u, foot) * 0.18;
    return vec2(smoothstep(0.50, 0.72, at), smoothstep(0.50, 0.30, at));
}
float tussock(ivec2 w, vec2 f) {                                    // thicker grass in clumps, one at most in each square of 3 m: 1 in its middle
    ivec2 c = ivec2(floorDiv(w.x, 3), floorDiv(w.y, 3));
    uint h = hash(c, 63u);
    vec2 to = vec2(w - c * 3) + f - (0.9 + 1.2 * vec2(unit(h * 1664525u), unit(h * 69069u)));
    return max(0.0, 1.0 - length(to) / (0.35 + 0.75 * unit(h))) * step(0.35, unit(h * 40503u));
}
float grain(ivec2 w, vec2 f, float foot) {                          // the grass itself where it is too small to be drawn: knots 17 and 12 cm apart, neither lying along the map's axes
    vec2 p = vec2(5.0 * f.x + 3.0 * f.y, 5.0 * f.y - 3.0 * f.x), q = vec2(7.0 * f.x - 4.0 * f.y, 7.0 * f.y + 4.0 * f.x);
    return noise(ivec2(5 * w.x + 3 * w.y, 5 * w.y - 3 * w.x) + ivec2(floor(p)), fract(p), 1, 53u, foot * 5.8) * 0.5 + noise(ivec2(7 * w.x - 4 * w.y, 7 * w.y + 4 * w.x) + ivec2(floor(q)), fract(q), 1, 54u, foot * 8.0) * 0.5;
}
float path(Field field) {                                           // metres from the middle of the path through this block of fields, trodden by cattle and people
    float y = field.at.y, k = float(field.id_ & 255u);
    return unit(field.id_ * 9176u) < 0.65 ? abs(field.at.x + 7.0 * sin(y * 0.023 + k) + 1.9 * sin(y * 0.087 + 2.0 * k)) : 99.0;
}
vec3 meadow(vec3 green, vec2 wet, float season) {                   // the colour there
    float alive = smoothstep(3.8, 5.0, season) * (1.0 - smoothstep(10.3, 11.6, season));
    green = mix(green, mix(vec3(0.40, 0.38, 0.24), vec3(0.300, 0.365, 0.190), alive), wet.x * 0.60);
    return mix(green, mix(vec3(0.50, 0.46, 0.33), vec3(0.545, 0.500, 0.345), alive), wet.y * 0.45);
}
