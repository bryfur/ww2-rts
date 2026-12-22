// The land's textures (Terrain::land()), and the shadow map among them. After common.glsl.
layout(set = 2, binding = 0) uniform texture2DArray heights;
layout(set = 2, binding = 1) uniform utexture2DArray covers;
layout(set = 2, binding = 2) uniform texture2DArray lines;
layout(set = 2, binding = 3) uniform utexture2D owners;
layout(set = 2, binding = 4) uniform texture2D noises;              // 256 knots a side, repeating, with mips
layout(set = 2, binding = 5) uniform texture2D shadows;
layout(set = 2, binding = 6) uniform utexture2DArray marks;         // the nearest road: class | surface << 3 | bridge << 6; half width in 1/8 m
layout(set = 2, binding = 7) uniform utexture2D lands;              // building style | field layout << 3 | hedges << 5; conifer share
layout(set = 2, binding = 8) uniform texture2D skies;               // by 256 km squares: snow (cm / 60), mud, frost (cm / 40), rain

// How much sun reaches a point: 1 in the open, 0 in shadow.
float sunlight(vec3 pos, vec3 n, float texel, float strength) {
    if (strength <= 0.0) return 1.0;
    vec3 p = (frame.sunView * vec4(pos + n * texel * 1.6, 1.0)).xyz;
    vec2 uv = p.xy * 0.5 + 0.5;
    float edge = max(abs(p.x), abs(p.y));
    if (edge > 0.98 || p.z > 1.0) return 1.0;
    vec2 e = 0.75 / vec2(textureSize(shadows, 0));
    float s = 0.0;
    for (int i = 0; i < 4; ++i) s += texture(sampler2DShadow(shadows, COMPARED), vec3(uv + e * vec2((i & 1) * 2 - 1, (i >> 1) * 2 - 1), p.z));
    return mix(1.0, s * 0.25, strength * smoothstep(0.98, 0.85, edge));
}
