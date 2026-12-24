#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Thing { uint xy; float z; uint look, more; };        // look: scale, turn, tint, kind; more: region, variant, state, style
struct Vertex { V3 p, n, c; float sway; };                  // sway < 0: a building, and c is material, along, up
layout(set = 1, binding = 0, std430) readonly buffer Things { Thing t[]; } things;
layout(set = 1, binding = 1, std430) readonly buffer Mesh { Vertex v[]; } mesh;
CONSTANTS { vec2 origin; float size; float fade; float reach; };         // reach: how far off its houses are drawn
layout(location = 0) out vec3 vColour;
layout(location = 1) out vec3 vPos;
layout(location = 2) out vec3 vNormal;
layout(location = 3) out vec4 vWall;                        // material, metres along and up; for plants 0 (leaves) or -1 (bark), then the place on the plant

// Walls and roofs by style: German, French, Polish, South, North, British, Alpine, Russian. Four of each; a house picks one.
const vec3 WALLS[32] = vec3[32](
    vec3(.80,.77,.69), vec3(.55,.33,.26), vec3(.76,.69,.56), vec3(.70,.66,.58),   vec3(.68,.63,.53), vec3(.74,.70,.61), vec3(.60,.56,.48), vec3(.58,.38,.30),
    vec3(.82,.80,.74), vec3(.45,.36,.27), vec3(.52,.48,.42), vec3(.78,.75,.66),   vec3(.88,.86,.80), vec3(.79,.67,.49), vec3(.66,.60,.50), vec3(.84,.79,.70),
    vec3(.47,.18,.14), vec3(.50,.20,.15), vec3(.76,.63,.40), vec3(.82,.80,.75),   vec3(.52,.32,.25), vec3(.60,.56,.48), vec3(.78,.75,.68), vec3(.56,.36,.29),
    vec3(.78,.75,.69), vec3(.42,.29,.20), vec3(.48,.35,.24), vec3(.72,.67,.58),   vec3(.43,.34,.26), vec3(.50,.44,.36), vec3(.80,.78,.72), vec3(.39,.32,.26));
const vec3 ROOFS[32] = vec3[32](
    vec3(.53,.26,.19), vec3(.46,.23,.18), vec3(.57,.32,.23), vec3(.33,.34,.37),   vec3(.30,.33,.38), vec3(.46,.31,.24), vec3(.35,.36,.40), vec3(.51,.36,.27),
    vec3(.58,.51,.37), vec3(.47,.43,.35), vec3(.41,.37,.32), vec3(.52,.27,.20),   vec3(.66,.44,.32), vec3(.60,.39,.29), vec3(.70,.51,.39), vec3(.63,.42,.31),
    vec3(.50,.27,.21), vec3(.36,.34,.33), vec3(.42,.40,.38), vec3(.53,.30,.23),   vec3(.33,.34,.37), vec3(.38,.38,.40), vec3(.46,.29,.23), vec3(.31,.32,.35),
    vec3(.44,.40,.35), vec3(.37,.31,.26), vec3(.47,.42,.36), vec3(.42,.36,.30),   vec3(.53,.47,.35), vec3(.43,.40,.34), vec3(.39,.36,.32), vec3(.47,.42,.33));
const vec3 PLASTER[4] = vec3[4](vec3(.72,.67,.57), vec3(.63,.58,.50), vec3(.74,.67,.53), vec3(.60,.52,.44));
const vec3 CITYROOF[4] = vec3[4](vec3(.40,.27,.22), vec3(.34,.33,.34), vec3(.44,.29,.23), vec3(.37,.35,.34));
const int COTTAGE = 8, BARN = 9, TOWNHOUSE = 10, TENEMENT = 11, CHURCH = 12, EASTCHURCH = 13, FACTORY = 14, CASTLE = 16, BRIDGE = 255, WILLOW = 39;

void main() {
    Thing t = things.t[gl_InstanceIndex];
    Vertex w = mesh.v[gl_VertexIndex];
    struct { vec3 p, n, c; float sway; } v = { v3(w.p), v3(w.n), v3(w.c), w.sway };
    vec3 at = vec3(origin + vec2(t.xy & 0xffffu, t.xy >> 16) / 65535.0 * size, t.z * frame.exag - frame.camZ);
    float scale = float(t.look & 0xffu) / 128.0, turn = float((t.look >> 8) & 0xffu) * (6.28318 / 256.0);
    uint tint = (t.look >> 16) & 0xffu;
    int kind = int(t.look >> 24), style = int(t.more >> 24);
    float d = length(at);
    float most = v.sway < 0.0 ? reach : frame.reach13, grow = clamp((most - d) / (most * 0.18), 0.0, 1.0) * fade;          // things grow in at the far edge
    float c = cos(turn), s = sin(turn);
    mat2 r = mat2(c, s, -s, c);
    vec3 p = v.p * scale;
    float k = float(tint) / 255.0;
    if (v.sway < -1.5) {                                        // smoke from a stack: c is 100 + which lump (0..1), how dark, how wide; n its shape
        float age = fract(v.c.x - 100.0 + frame.time / 34.0 + k), wide = 0.55 + 2.6 * age;
        float puff = sin(3.1416 * clamp(age * 1.25, 0.0, 1.0));  // grows out of the stack and thins away
        vec2 wind = normalize(vec2(1.0, 0.35));
        p = v.p + v.n * wide * (0.6 + 0.4 * puff) + vec3(wind * (age * age * 95.0 + age * 22.0), age * 46.0 * (1.3 - 0.5 * age));
        vPos = at + p; vNormal = normalize(v.n + vec3(0, 0, 0.001));
        vColour = mix(vec3(0.62, 0.62, 0.61), vec3(0.24, 0.23, 0.22), v.c.y);
        vWall = vec4(100.0 + age, v.n * wide + age * 7.0 + k * 31.0);
#ifdef SHADOW
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);                  // casts none
#else
        gl_Position = frame.viewProj * vec4(vPos, 1.0);
#endif
        return;
    }
    if (v.sway < 0.0) {
        if (kind != BRIDGE) p.z *= grow;
        uint pick = tint & 3u;
        vec3 wall = WALLS[style * 4 + int(pick)], roof = ROOFS[style * 4 + int(tint >> 2 & 3u)];
        if (kind >= TOWNHOUSE) {
            if (kind == TENEMENT || (tint & 16u) != 0u) wall = PLASTER[pick];
            if (style != 3) roof = CITYROOF[tint >> 2 & 3u];
        }
        if (kind == CHURCH) wall = (tint & 1u) != 0u ? vec3(.80,.77,.70) : style == 0 ? vec3(.52,.30,.24) : vec3(.62,.58,.50);
        if (kind == EASTCHURCH) { wall = vec3(.84,.82,.76); roof = (tint & 4u) != 0u ? vec3(.24,.38,.32) : (tint & 8u) != 0u ? vec3(.25,.33,.46) : vec3(.36,.37,.38); }
        if (kind == 17) wall = vec3(.46,.46,.41);                      // bunkers
        if (kind == FACTORY) wall = (tint & 1u) != 0u ? vec3(.50,.29,.23) : vec3(.56,.40,.31);
        int m = int(v.c.x + 0.5);
        vec3 col = m == 2 ? roof : m == 3 ? vec3(.36,.27,.23) : m == 4 ? mix(vec3(.36,.31,.26), vec3(.48,.42,.34), k) : m == 6 && kind != CHURCH && kind != 17 ? vec3(.56,.54,.49) : wall;
        if (m == 7) col = mix(vec3(.36,.40,.37), vec3(.46,.42,.37), k * step(0.5, fract(k * 9.0)));       // painted iron, some of it rusty
        if (m == 8) col = vec3(.44,.42,.39);
        if (m == 9) col = vec3(.33,.27,.23);
        if (m == 11) col = mix(vec3(.20,.19,.19), vec3(.33,.29,.26), k);
        if (m >= 12) col = vec3(.38,.35,.32);                          // railway track, painted in things.frag
        if (kind == BRIDGE && m == 1) col = (tint & 1u) != 0u ? vec3(.50,.29,.23) : vec3(.55,.41,.32);
        if (kind == BRIDGE && m == 2) col = vec3(.36,.35,.35);
        if (kind == BRIDGE && m == 6) col = mix(vec3(.55,.51,.43), vec3(.50,.47,.42), k);
        vColour = col * (0.88 + 0.24 * float(tint >> 4) / 15.0);
        vWall = vec4(v.c.x, v.c.yz * scale, 0.0);
    } else {
        p *= grow;
        // No two trees alike: stretched and squeezed a little, and moved by the wind.
        p *= vec3(0.80 + 0.45 * fract(k * 7.3), 0.80 + 0.45 * fract(k * 3.7), 0.78 + 0.44 * fract(k * 13.1));
        p.xy += v.sway * scale * 0.05 * vec2(sin(frame.time * 1.3 + at.x * 0.05), cos(frame.time * 1.1 + at.y * 0.05));
        vColour = v.c * mix(vec3(0.72, 0.82, 0.80), vec3(1.18, 1.10, 0.95), k) * (0.88 + 0.24 * fract(k * 23.7));
        float bare = 0.0;
        if (v.c.g > v.c.r && (kind == 2 || kind == 3 || kind == 4 || kind == 6 || (kind >= WILLOW && kind != BRIDGE))) {      // what drops its leaves
            bare = 1.0 - leaves(frame.season + 0.35 * (k - 0.5));
            vec3 gold = mix(vec3(0.62, 0.50, 0.15), vec3(0.50, 0.29, 0.12), fract(k * 5.1)) * (0.55 + 0.9 * v.c.g);
            vColour = mix(vColour, gold, turned(frame.season + 0.5 * (k - 0.5)) * 0.85);
            vColour = mix(vColour, vec3(0.40, 0.36, 0.32) * (0.8 + 0.4 * fract(k * 9.7)), smoothstep(0.3, 0.9, bare));
            if (frame.season > 4.0 && frame.season < 6.2) vColour *= mix(vec3(1), vec3(1.15, 1.25, 0.9), 1.0 - smoothstep(5.0, 6.2, frame.season));     // fresh green
        }
        vWall = vec4(v.c.g > v.c.r ? 0.45 * bare : -1.0, p + 37.0 * k);
    }
    p.xy = r * p.xy;
    vPos = at + p;
    vNormal = vec3(r * v.n.xy, v.n.z);
#ifdef SHADOW
    gl_Position = frame.sunView * vec4(vPos, 1.0);
#else
    gl_Position = frame.viewProj * vec4(vPos, 1.0);
#endif
}
