#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 vUv;               // along; across, -1 to 1
layout(location = 1) flat in vec4 vA;
layout(location = 2) flat in vec4 vB;
layout(location = 3) in float vSoft;            // half the width in pixels
layout(location = 4) flat in uint vKind;
layout(location = 0) out vec4 outColour;
void main() {
    float d = abs(vUv.y) * vSoft, edge = clamp(vSoft - d, 0.0, 1.0);
    vec4 c = vA;
    if (vKind == 1u) {                          // a front: a dark line, each side's colour on its own side, fading outwards
        float dark = 1.0 - smoothstep(0.8, 1.7, d);
        c = vUv.y > 0.0 ? vA : vB;
        c.a *= d < 4.4 ? 1.0 - smoothstep(3.4, 4.4, d) * 0.72 : 0.28 * (1.0 - smoothstep(4.4, vSoft, d));
        c = vec4(mix(c.rgb, srgb(vec3(0.10, 0.09, 0.08)), dark), max(c.a, dark * max(vA.a, vB.a)));
        edge = 1.0;
    }
    if (vKind == 2u) {                          // an arrow: outlined, fading in from its tail
        c = mix(vB, vA, clamp(vSoft - d - 1.2, 0.0, 1.0));
        c.a *= smoothstep(0.0, 0.35, vUv.x);
    }
    if (vKind == 3u) edge = 1.0;                // a wash
    c.a *= edge;
    outColour = vec4(c.rgb * c.a, c.a);
}
