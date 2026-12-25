// Shared by the shaders of src/render/models.cpp; the structures are those of models.cpp, models.hpp and pack.hpp there.
struct Instance { V3 at; float yaw; uint up; float scale; uint tint, paint, pose; float roll; uint aim, state, model, pose2, lost; };      // aim: and pitch, snorm16; state: recoil, stow, burnt
struct Vertex { uint a, b, normal, uv, tone; };             // a, b: place in the model's box, and two bones
struct Shape { V3 lo, ext; uint kind, part, bones, pose; V3 low, high; uint joints, spine, head, fine; };      // low, high: what the finest level fills; fine: a man with his surface's way of facing
struct Level { uint index, indices, solid; int vertex; uint vertices, page; vec2 corner, size; };
struct Part { vec3 pivot; uint moves; vec3 axis; int parent; vec3 ahead; float size; vec4 stowTurn; vec3 stowMove; float least, most; uint name; float steers, side; };     // steers: a front wheel; side: metres it stands to the left of the middle
layout(set = 1, binding = 1, std430) readonly buffer Vertices { Vertex v[]; } vertices;
layout(set = 1, binding = 2, std430) readonly buffer Shapes { Shape s[]; } shapes;
layout(set = 1, binding = 3, std430) readonly buffer Levels { Level l[]; } levels;
layout(set = 1, binding = 4, std430) readonly buffer Parts { Part p[]; } parts;
layout(set = 1, binding = 5, std430) readonly buffer Poses { vec4 row[]; } poses;
#ifdef THINGS
struct Thing { uint xy; float z; uint look, more; };        // look: scale, turn, tint, kind; more: region, variant, state, style (src/map/world.hpp)
layout(set = 1, binding = 0, std430) readonly buffer Things { Thing t[]; } things;
CONSTANTS { uint level, sun; vec2 origin; float size, fade, fit; uint model; float reach; };       // reach: how far off its houses are drawn
const uint MONUMENT = 38u;                                  // map::Monument
const uint STOOK = 46u;                                     // map::Stook, then hay in cocks and on racks: see planting.cpp
// Washes and paints for walls and roofs that may be recoloured: white, cream, ochre, grey, pale blue and rose; ours.
const vec3 DYES[16] = vec3[16](vec3(1), vec3(1.02, 1.0, .94), vec3(1.03, .97, .84), vec3(.94, .93, .90), vec3(1), vec3(.90, .87, .80), vec3(1.04, .95, .78), vec3(.88, .95, 1.03),
    vec3(1), vec3(.96, .94, .86), vec3(1.04, .90, .80), vec3(.86, .85, .83), vec3(1.0, .99, .95), vec3(.84, .82, .76), vec3(1.0, .96, .87), vec3(.92, .96, .90));
#else
layout(set = 1, binding = 0, std430) readonly buffer Instances { Instance i[]; } instances;
CONSTANTS { uint level, sun; };
#endif
const uint HOUSE = 5u, TREE = 6u, SHIP = 9u;
