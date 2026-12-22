# Drawing: one interface, two backends

`src/render/gpu.hpp` is all the game knows of the graphics card. Behind it stand `src/render/vulkan/` (the main backend, `out/ww2`) and
`src/render/webgpu/` (`out/ww2-webgpu` with Dawn, and the browser). A program is linked with one of them; nothing is chosen at run time.
Nobody outside those two folders names Vulkan or WebGPU.

## Drawing something

    PipelineInfo p{.vert = my_vert, .frag = my_frag, .buffers = 1, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples};
    pipeline_ = gpu.pipeline(p);                        // my_vert comes from my_vert.h, which the build makes of shaders/my.vert

    auto s = gpu.alloc<Thing>(n);                       // memory for this frame; write to s.map
    gpu.use(pipeline_, {&s.buffer}, {v.terrain.land()});    // buffers are set 1, textures sets 2 and 3
    gpu.constants(push);                                // up to 64 bytes
    gpu.draw(6, n, 0, s.first);                         // s.first: where our things start in the frame's memory

| Rule | Why |
|---|---|
| Buffers are bound whole; where a slice starts goes into the draw as its first vertex or instance | No addresses in WebGPU. gl_InstanceIndex and gl_VertexIndex count from there, so the shader needs nothing for it |
| At most 8 buffers a pipeline, 16 textures a shader, 64 bytes of constants | The least every WebGPU offers |
| `gpu.write()` only outside passes, before the first pass that reads the data | WebGPU carries out all writes before the frame's drawing |
| An image being drawn to may not be bound, even unused: in the sun's pass use `terrain.sunless()` or no set | A rule of WebGPU |
| 1 or 4 samples (Vulkan also 2) | The same |
| `gpu.destroy()` at any time | It waits by itself until no frame uses the thing |
| `stamp()` between passes | WebGPU times whole passes; copies are in no pass and show as 0 |

## Shaders

GLSL in `shaders/`, one source for both. `common.glsl` comes first in every one: it holds the frame block (`frame`), the five samplers,
`CONSTANTS` and the helpers. The build makes SPIR-V of it for Vulkan (glslang), and for WebGPU, with `WEB` defined, SPIR-V and then WGSL (Tint; `tools/webgpu/wgsl.cpp`).
WGSL is never written or changed by hand; read it in the build folder, `wgsl_h/`.

- Buffers: `layout(set = 1, binding = 0, std430) readonly buffer Things { Thing t[]; } things;`. In a structure a packed vec3 is a `V3`; vec2 stands
  at multiples of 8 bytes, vec4 (and a vec3 with a float behind it) at multiples of 16. The C++ structure stays as it is.
- Textures and samplers are apart: `texture(sampler2D(atlas, SMOOTH), uv)`. `texelFetch` takes the texture alone.
- `land.glsl` has the land's textures and `sunlight()`.
- Left out, because WebGPU has none of it: buffer addresses, 64-bit numbers, arrays of textures without a size, geometry and mesh stages, reading one's own target.
- The screen's y: both think as Vulkan does; `common.glsl` turns it over for WebGPU.
