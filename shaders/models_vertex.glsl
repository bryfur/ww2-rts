#include "common.glsl"
#include "models.glsl"
// Models made in Blender. One instance is a whole tank: each vertex knows its part, and goes up the chain of parts that carry it.
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec3 vNormal;
layout(location = 2) out vec3 vUv;                          // and the page
layout(location = 3) out vec4 vTone;
layout(location = 4) flat out uvec4 vWhat;                  // kind | burnt << 8, tint, paint

const uint TURRET = 1u, GUN = 2u, BARREL = 3u, WHEEL = 4u, TRACK = 5u, SCREW = 6u, HATCH = 8u;
vec3 turn(vec3 v, vec3 a, float t) { float c = cos(t), s = sin(t); return v * c + cross(a, v) * s + a * (dot(a, v) * (1.0 - c)); }
vec3 turn(vec3 v, vec4 q) { vec3 t = 2.0 * cross(q.xyz, v); return v + q.w * t + cross(q.xyz, t); }
vec4 row(uint at, uvec2 steps, float k) { return mix(poses.row[steps.x + at], poses.row[steps.y + at], k); }

// A bone in the pose of this moment: between two steps of a movement, and while one movement fades into the next, of both.
uvec2 stepsA, stepsB;
float shareA, shareB, fading;
vec4 boneRow(uint at) { vec4 r = row(at, stepsA, shareA); return fading > 0.0 ? mix(r, row(at, stepsB, shareB), fading) : r; }
vec3 carried(uint bone, vec4 p, inout vec3 n) {
    vec4 x = boneRow(bone * 3u), y = boneRow(bone * 3u + 1u), z = boneRow(bone * 3u + 2u);
    n = vec3(dot(x.xyz, n), dot(y.xyz, n), dot(z.xyz, n));
    return vec3(dot(x, p), dot(y, p), dot(z, p));
}
// Turrets of a ship look different ways at rest, and one bearing from the bow is for all: each turns there from where it rests, and goes back to
// rest when that lies outside its arc, on its way there within a third of a radian. As Pack::place() has it.
float trained(Part q, float bearing) {
    float a = bearing - atan(q.ahead.y, q.ahead.x);
    a -= 6.2831853 * round(a / 6.2831853);
    float over = max(q.least - a, a - q.most);
    return clamp(a, q.least, q.most) * clamp(1.0 - over * 3.0, 0.0, 1.0);
}
vec2 about(vec2 v, vec2 c, float a) { v -= c; return c + vec2(v.x * cos(a) - v.y * sin(a), v.x * sin(a) + v.y * cos(a)); }
// Chest and head turn towards what he looks at, about the upright through their joints; weapon and hands go with the chest.
void turned(uint bone, Shape m, vec2 spine, vec2 head, vec2 bend, inout vec3 p, inout vec3 n) {
    float group = poses.row[m.joints + bone].w;
    if (group > 1.5) p.xy = about(p.xy, head, bend.y), n.xy = about(n.xy, vec2(0), bend.y);
    if (group > 0.5) p.xy = about(p.xy, spine, bend.x), n.xy = about(n.xy, vec2(0), bend.x);
}

#ifdef THINGS
// A house or tree of the map as an instance: a little larger or smaller, paler or darker than the next.
Instance instanceOf(Thing t, Shape m) {
    Instance i;
    vec3 at = vec3(origin + vec2(t.xy & 0xffffu, t.xy >> 16) / 65535.0 * size, t.z * frame.exag - frame.camZ);
    i.at = V3(at.x, at.y, at.z);
    i.yaw = float((t.look >> 8) & 0xffu) * (6.28318 / 256.0), i.up = 0u, i.pose = 0u, i.aim = 0u, i.state = 0u, i.model = model, i.pose2 = 0u, i.lost = 0u;
    float most = m.kind == TREE ? frame.reach13 : reach, grow = clamp((most - length(at)) / (most * 0.18), 0.0, 1.0) * fade, k = float((t.look >> 16) & 0xffu) / 255.0;      // they grow in at the far edge
    if (t.look >> 24 == MONUMENT) i.yaw += k * (6.28318 / 256.0) * (255.0 / 256.0), k = 0.0, grow = 1.0;       // seen beyond the houses too, from src/render/marks.cpp: it neither grows nor steps
    i.scale = float(t.look & 0xffu) / 128.0 * fit * grow, i.roll = frame.time * 0.6;
    if (t.look >> 24 >= STOOK && t.look >> 24 < STOOK + 3u) { float now = frame.season * 16.0; if (now < float(t.more & 0xffu) || now >= float(t.more >> 24)) i.scale = 0.0; }        // set up and carted off again
    i.tint = i.paint = 0x00808080u;
    if (m.kind == TREE) i.scale *= 0.88 + 0.26 * fract(k * 7.3), i.tint = packUnorm4x8(vec4(0.5 * mix(vec3(0.84, 0.90, 0.92), vec3(1.14, 1.08, 0.96), k), 0.0));
    else i.paint = packUnorm4x8(vec4(0.5 * DYES[(t.look >> 16) & 15u] * (0.93 + 0.14 * fract(k * 3.7)), 0.0));
    return i;
}
#endif

void main() {
    Vertex v = vertices.v[gl_VertexIndex];
#ifdef THINGS
    Shape m = shapes.s[model];
    Instance i = instanceOf(things.t[gl_InstanceIndex], m);
#else
    Instance i = instances.i[gl_InstanceIndex];
    Shape m = shapes.s[i.model];
#endif
    Level l = levels.l[level];
    vec3 at = v3(i.at), ext = v3(m.ext), p = v3(m.lo) + ext * (vec3(v.a & 0xffffu, v.a >> 16, v.b & 0xffffu) / 65535.0);
    vec2 o = unpackSnorm2x16(v.normal);
    vec3 n = vec3(o, 1.0 - abs(o.x) - abs(o.y));
    if (n.z < 0.0) n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    vTone = unpackUnorm4x8(v.tone);
    uint one = v.b >> 16 & 0xffu, two = v.b >> 24;
    if (m.bones > 0u) {                                     // men and horses: two bones, between two steps of a movement
        stepsA = (m.pose + uvec2(i.pose & 0x1fffu, i.pose >> 13 & 0x1fffu) * m.bones) * 3u, shareA = float(i.pose >> 26) / 63.0;
        stepsB = (m.pose + uvec2(i.pose2 & 0x1fffu, i.pose2 >> 13 & 0x1fffu) * m.bones) * 3u, shareB = float(i.pose2 >> 26) / 63.0;
        fading = float(i.state & 0xffu) / 255.0;
        vec2 to = unpackSnorm2x16(i.aim) * 3.14159265;      // where he turns to, and how far he leans
        vec2 bend = vec2(clamp(to.x, -0.61, 0.61), 0.0);    // the chest, then the head on it
        bend.y = clamp(to.x - bend.x, -1.05, 1.05);
        vec4 q = vec4(p, 1.0);
        float w = vTone.a;
        vec3 n1 = n, n2 = n, p1 = carried(one, q, n1), p2 = one == two ? p1 : carried(two, q, n2);
        if (one == two) n2 = n1;
        if (to.x != 0.0) {
            vec3 none = n, spine = carried(m.spine, vec4(poses.row[m.joints + m.spine].xyz, 1.0), none), head = carried(m.head, vec4(poses.row[m.joints + m.head].xyz, 1.0), none);
            turned(one, m, spine.xy, head.xy, bend, p1, n1), turned(two, m, spine.xy, head.xy, bend, p2, n2);
        }
        p = mix(p2, p1, w), n = mix(n2, n1, w);
        if (to.y != 0.0) p = turn(p, vec3(0, 1, 0), to.y), n = turn(n, vec3(0, 1, 0), to.y);
        vTone = vec4(srgb(vTone.rgb), 1.0 + float(m.fine)); // the colour of their cloth, as it looks; 2: see models_light.glsl
    }
#ifdef THINGS
    else if ((sun & 256u) != 0u)                            // houses and trees stand still, but for the mills: millions of corners are spared the way up the chain of parts
#else
    else
#endif
    {
        vec2 aim = unpackSnorm2x16(i.aim) * 3.14159265;
        vec4 state = unpackUnorm4x8(i.state);               // recoil, stow, burnt
        int k = int(one);
        // How the ground and its own gun rock it: the front wheels' turn to the left, nose up, left side up, all of it up. Wheels and tracks stay on the ground.
        vec4 rides = unpackSnorm4x8(i.pose) * vec4(0.7, 0.15, 0.15, 0.3);
        bool sprung = i.pose != 0u;
        for (int up = 0; up < 6 && k >= 0; ++up) {
            Part q = parts.p[m.part + uint(k)];
            float made = i.roll - q.side * i.yaw;           // in a bend the inner side makes less way, or goes back
            if (q.moves == TRACK && up == 0) {              // every link on its way to where the next one stands
                if (q.size > 0.0) p += unpackSnorm4x8(v.tone).xyz * 1.25 * q.size * fract(made / q.size);
                vTone = vec4(1.0);
            }
            if (q.moves == TRACK || q.moves == WHEEL) sprung = false;
            p -= q.pivot;
            float a = 0.0;
            if (q.moves == TURRET) a = (m.kind == SHIP ? trained(q, aim.x) : clamp(aim.x, q.least, q.most)) * (1.0 - state.y);
            else if (q.moves == GUN) a = clamp(aim.y, q.least, q.most) * (1.0 - state.y);
            else if (q.moves == WHEEL) a = made / max(q.size, 0.05);
            else if (q.moves == SCREW) a = i.roll;
            else if (q.moves == BARREL) p -= q.ahead * (q.size * state.x);
            if (a != 0.0) p = turn(p, q.axis, a), n = turn(n, q.axis, a);
            if (q.steers > 0.0 && rides.x != 0.0) { mat2 t = mat2(cos(rides.x), sin(rides.x), -sin(rides.x), cos(rides.x)); p.xy = t * p.xy, n.xy = t * n.xy; }
            float moved = q.moves == HATCH ? float(i.state >> 28) / 15.0 : state.y;
            if (moved > 0.0) {                              // on the road; or a hatch open
                vec4 t = moved > 0.995 ? q.stowTurn : normalize(mix(vec4(0, 0, 0, 1), q.stowTurn, moved));
                p = turn(p, t) + q.stowMove * moved, n = turn(n, t);
            }
            p += q.pivot;
            k = q.parent;
        }
        if (sprung) {
            const vec3 mid = vec3(0, 0, 0.4);
            p -= mid, p = turn(turn(p, vec3(0, -1, 0), rides.y), vec3(1, 0, 0), rides.z) + mid + vec3(0, 0, rides.w);
            n = turn(turn(n, vec3(0, -1, 0), rides.y), vec3(1, 0, 0), rides.z);
        }
    }
    vec3 up = vec3(unpackSnorm2x16(i.up), 0.0);
    up.z = sqrt(max(0.05, 1.0 - dot(up.xy, up.xy)));
    vec3 left = normalize(cross(up, vec3(cos(i.yaw), sin(i.yaw), 0.0)));
    mat3 r = mat3(cross(left, up), left, up);
    if (m.kind == TREE) {                                   // twigs in the wind
        p.xy += vTone.a * 0.10 * vec2(sin(frame.time * 1.3 + at.x * 0.05 + p.z), cos(frame.time * 1.1 + at.y * 0.05 + p.x));
        vTone.a = 1.0 + float(sun >> 1 & 7u);                    // how coarse its shape is
    }
    vPos = at + r * p * i.scale;
    // What throws the shadow is a coarser shape, whose surface may lie a little above the finer one: it steps back from the sun.
    if ((sun & 1u) != 0u) vPos -= frame.sun * i.scale * (m.kind == TREE ? 1.1 : clamp(0.012 * max(ext.x, ext.y), 0.0, 0.10));
    vNormal = r * n;
    vUv = vec3(l.corner + l.size * unpackUnorm2x16(v.uv), l.page == ~0u ? -1e6 : l.page >= 0x80000000u ? -0.75 - float(l.page & 0xffffu) : float(l.page) + 0.25);       // below 0: they have not come yet, and it is the small picture of that page; and a quarter, for on its way across the triangle
                                                        // 12 may become 11.99999, and WebGPU cuts where Vulkan rounds
    if (m.kind == 2u || m.kind == 3u) vTone.a = p.z;        // for the dirt, how high on the thing
    vWhat = uvec4(m.kind | (i.state >> 16 & 0xffu) << 8 | (i.state >> 24 & 0xfu) << 16, i.tint, i.paint, m.kind == SHIP ? i.pose2 : floatBitsToUint(at.z));       // of a ship the lights thrown on her
    gl_Position = ((sun & 1u) != 0u ? frame.sunView : frame.viewProj) * vec4(vPos, 1.0);
    if (m.bones == 0u && (i.lost >> min(one, 31u) & 1u) != 0u) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);        // a part that is gone
}
