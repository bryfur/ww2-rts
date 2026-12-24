// How the chart bends to a ball: Bend in src/render/view.hpp, for vertices. After globe.glsl's numbers.
struct Ball {
    vec4 c, e, n;                               // the point looked at, east and north there; w: where that is on the chart, and 1 where the chart is flat
    vec4 turn;                                  // cosine and sine from the chart's axes to the screen's, and from east and north
    vec4 eye;                                   // the camera from that point; w: the first ring of the mesh, radians
    vec4 least;                                 // finest level there is of ground, coast, shade, cover
    vec4 ink[20];                               // the land's colours in this month, as light: ten north of the line, ten south. In the order of landOf() in shaders/globe.frag
    vec4 look;                                  // how much of the countries' colours; the month; metres to a pixel in the middle; 1 when the colours tell something else
};
layout(set = 1, binding = 0, std430) readonly buffer Balls { Ball b[]; } balls;
vec3 placeOn(Ball b, vec3 u, out vec2 chart, out vec3 up) {
    float flat_ = b.n.w;
    vec3 s = vec3(dot(u, b.e.xyz), dot(u, b.n.xyz), dot(u, b.c.xyz));
    up = vec3(s.x * b.turn.z + s.y * b.turn.w, s.y * b.turn.z - s.x * b.turn.w, s.z);
    float dz = -0.5 * dot(u - b.c.xyz, u - b.c.xyz);                // s.z - 1, without the loss
    vec3 p = vec3(up.xy, dz) * BALL * (1.0 - flat_);
    chart = toChart(u);
    if (flat_ > 0.0) {
        vec2 q = chart - vec2(b.c.w, b.e.w);
        p.xy += vec2(q.x * b.turn.x - q.y * b.turn.y, q.x * b.turn.y + q.y * b.turn.x) * flat_;
    }
    up = normalize(mix(up, vec3(0, 0, 1), flat_));
    return p - b.eye.xyz;
}
const float BEHIND = 1e-6;                      // the depth of the ball: behind everything that is drawn on the chart, before the sky
