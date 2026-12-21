#version 460
// Glyphs come from a distance field (0.5 on the outline). Kind 1 is a plain box, 2 a disc.
layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(location = 0) in vec2 vUv;
layout(location = 1) flat in vec4 vColour;
layout(location = 2) flat in vec4 vHalo;
layout(location = 3) flat in float vSoft;       // distance-field change across one pixel
layout(location = 4) flat in uint vKind;
layout(location = 0) out vec4 outColour;
void main() {
    if (vKind == 1u) { outColour = vec4(vColour.rgb * vColour.a, vColour.a); return; }
    float d;
    if (vKind == 2u) d = 0.5 + (0.36 - length(vUv - 0.5)) ;
    else d = texture(atlas, vUv).r;
    float ink = smoothstep(0.5 - vSoft * 0.6, 0.5 + vSoft * 0.6, d) * vColour.a;
    float halo = smoothstep(0.5 - vSoft * 3.2, 0.5 - vSoft * 0.8, d) * vHalo.a;
    float a = ink + halo * (1.0 - ink);
    outColour = vec4(vColour.rgb * ink + vHalo.rgb * halo * (1.0 - ink), a);
}
