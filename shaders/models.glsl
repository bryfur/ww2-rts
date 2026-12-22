// Shared by the shaders of src/render/models.cpp; the structures are those of models.cpp, models.hpp and pack.hpp there.
struct Instance { vec3 at; float yaw; uint up; float scale; uint tint, paint, pose; float roll; uint aim, state, model; };      // aim: and pitch, snorm16; state: recoil, stow, burnt
struct Vertex { uint a, b, normal, uv, tone; };             // a, b: place in the model's box, and two bones
struct Shape { vec3 lo, ext; uint kind, part, bones, pose; vec3 low, high; };      // low, high: what the finest level fills
struct Level { uint index, indices, solid; int vertex; uint vertices, page; vec2 corner, size; };
struct Part { vec3 pivot; uint moves; vec3 axis; int parent; vec3 ahead; float size; vec4 stowTurn; vec3 stowMove; vec2 arc; uint name; vec2 pad; };
layout(buffer_reference, scalar) readonly buffer Instances { Instance i[]; };
layout(buffer_reference, scalar) readonly buffer Shapes { Shape s[]; };
layout(buffer_reference, scalar) readonly buffer Levels { Level l[]; };
layout(buffer_reference, scalar) readonly buffer Parts { Part p[]; };
layout(buffer_reference, scalar) readonly buffer Poses { vec4 row[]; };
layout(buffer_reference, scalar) readonly buffer Vertices { Vertex v[]; };
layout(buffer_reference, scalar) readonly buffer Tables { Shapes shapes; Levels levels; Parts parts; Poses poses; Vertices vertices; };
layout(push_constant, scalar) uniform Push { Frame frame; Instances instances; Tables tables; uint level, sun; };
const uint HOUSE = 5u, TREE = 6u;
