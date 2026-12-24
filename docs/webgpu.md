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
- The layer of a texture array: Vulkan rounds the number, WGSL as Tint writes it cuts it. One that comes from the vertices without `flat` gets 0.25 on top, or some cards (NVIDIA's) read the page before.
- `land.glsl` has the land's textures and `sunlight()`.
- Left out, because WebGPU has none of it: buffer addresses, 64-bit numbers, arrays of textures without a size, geometry and mesh stages, reading one's own target.
- The screen's y: both think as Vulkan does; `common.glsl` turns it over for WebGPU.

## Building and running

| What | How | Gives |
|---|---|---|
| The game for WebGPU, natively | `WW2_WEBGPU=1 tools/dev/build` | `out/ww2-webgpu`: the same options as `out/ww2`; Dawn stands in for the browser. `WW2_LEAST=1` runs it as on a card with nothing beyond WebGPU's default limits and without BC7 |
| The game for a browser | `tools/dev/build-web` | `out/web/`: `index.html`, `ww2.js`, `ww2.wasm` (5 MB) |
| Keep a copy to play | `tools/webgpu/keep` | `out/play/`, with its data: work on the tree does not change it |
| Play it here | `tools/webgpu/play` | A server on 127.0.0.1 and a Chromium or Chrome window with a profile of its own; both end when the window is closed. Arguments go to the game |
| Test it without a screen | `uv run --with playwright tools/webgpu/browse.py --script tools/webgpu/mokra.txt --args "--trace"` | Orders, saves, reloads and opens again, with pictures in `shots/web/` |
| The same in Firefox | `tools/webgpu/firefox.py` | What the page says, and a picture |
| Two pictures against each other | `tools/webgpu/views PROGRAM FOLDER`, then `tools/webgpu/compare.py A B` | How many pixels differ, and by how much |
| The same war everywhere | `tools/webgpu/same-war --days 3 --companies 4 --seed 7` in the container | Every hour's hash, natively and in WebAssembly |

`--look LON:LAT:DISTANCE` begins at a place, `--tell 5` prints frame times every five seconds; both also work natively.

On the build host, in `~/ww2-data/web/`: Dawn's release 20261218 (`dawn-20261218/`; one header of its source, `src/utils/compiler.h`, had to be added by hand, the release forgets it),
Dawn's bindings for Emscripten (`emdawn/`), Emscripten 7.0.5 (`emsdk/`).

## How the game lives in a browser

- **Threads.** The whole game runs in a worker (`PROXY_TO_PTHREAD`), with the canvas handed to it, and its helpers in more workers. A worker may wait, the page may not. The browser calls `App::step()` for each frame.
- **The map.** `europe.map` (17 GB) and `europe.net` (2 GB) are read by HTTP ranges in blocks of 256 KB, the newest 64 MB kept in memory (`src/web/source.cpp`; natively `src/map/source.cpp` maps the file). The page's own thread fetches:
  a worker that fetched for itself and never returned to its loop kept every answer in memory, 200 MB for 16 seconds of flight. A block that does not come is asked for nine times, then the game stops with a message: the war is worked out from the map, so a hole in it may not be passed over.
- **What comes when.** First the program, the small files and the tables of the map; then, behind a curtain that says "Drawing the land", the land of the first picture; and while one plays the later weather, the
  shapes of the models (17 MB) and their textures (100 MB), the page most used in the last picture first. Threads that fetch what nobody waits for set `map::later`: their reads go by the megabyte and only while nobody else's are under way.
  The shapes are asked for as soon as the page has the pack's tables, behind the land and before everything nobody waits for (`map::soon`): on 20 Mbit/s Paris has its houses after 18 seconds, it took 31. Until they are there
  the simple shapes stand in for houses and trees; until its texture is there a model stands in plain colours. Natively the shapes are read at the start. A request that brings no byte for 20 seconds has failed and is asked again.
- **Small tables** (`tools/webgpu/less DIR` in the container, after every change of the map, into `DIR/less/`): `europe.vec`, the indexes of `europe.map` and `europe.net` packed so that they come back bit for bit (`src/map/less.hpp`),
  the weather in pieces of 64 days, each read when somebody asks for a day in it. Without them the page takes the great ones.
- **`europe.squares` and `europe.sea`** (170 and 150 KB, `out/squares --data DIR` after every change of the map, also for the native game): what the campaign knows of the tiles, and where ships can go. Without them, or with those of another map, some thousands of tiles are read at the start: 400 MB each over the line.
- **Fewer pixels.** On a weak card or a very fine screen land and models are drawn at 50 to 100 % of the screen's pixels each way and drawn out finely, text and papers always at all of them (`src/app/sharp.hpp`; `--share PERCENT` fixes it). The same natively.
- **Saves** lie in the browser's storage for that address (IndexedDB), and are gone when the player clears it.
- **Maths.** `src/maths` gives the same sine everywhere, or a war would part from its twin after some days.

## What a server must do

| | |
|---|---|
| `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp` on the page and what it loads | Without them a browser gives no shared memory, hence no threads |
| Ranges: `206` with `Content-Range` for `europe.map`, `europe.net` and `models.pack` | They are never loaded whole. Files of 17 GB must be allowed; many hosts for plain files stop at much less |
| HTTPS, or 127.0.0.1 | WebGPU and shared memory exist nowhere else |
| `files.json`: `[{"path": "map/europe.vec", "size": 12540411}, ...]`, all small files | The page loads what stands in it; `tools/webgpu/serve.py` makes it on the fly |
| A long lifetime in the cache for the map (`Cache-Control: immutable` and a name with its version) | `serve.py` does not do that: it is for tests on one machine and listens on 127.0.0.1 only |

A cut of the map for a small server is possible with `build.py --only`, but not needed for speed.

## Which browsers and cards

What we ask for beyond the least WebGPU promises (`src/web/device.cpp`, `src/render/webgpu/gpu.cpp`):

| Asked for | For | Without it |
|---|---|---|
| `float32-filterable` | Heights, kept as 32-bit floats | The page says that the card cannot draw the game |
| `rg11b10ufloat-renderable` | The picture before its tones are set | The same |
| `texture-compression-bc` | The models made in Blender | The simple shapes stay; tested with `WW2_LEAST=1` |
| `timestamp-query` | How long the graphics card takes | Times show as 0 |
| up to 2,048 texture layers (promised: 256) | 640 tiles of land at hand | Fewer tiles at hand, read again more often; tested with 256 |

| Browser | State on 22 December 2026 |
|---|---|
| Chromium 1248 of Playwright, Linux, Radeon (Vega) | Tested: battle, orders, save, reload, open, flight over Europe |
| Firefox 162, Linux, the same card | Runs as well as Chromium, but only with `dom.webgpu.enabled` set in `about:config`: there WebGPU is off as delivered |
| Chrome or Chromium on Linux as delivered | Not tested: WebGPU may need `--enable-unsafe-webgpu --enable-features=Vulkan`, which `tools/webgpu/play` gives |
| Chrome and Edge on Windows and macOS, Safari, phones | Not tested: no such machine here. Phones probably lack the first or the third feature and the memory |

Measured on that small card, 1280x720, 4 samples: 45 to 60 frames a second, the graphics card the limit, and no slower than natively. The processor needs 2 to 4 ms.
The page takes 1.8 GB of memory, 1.1 GB of it the game's own, and does not grow while one flies about. The title menu stands 17 seconds after the page opens (server on the same machine; before the small tables).

Over a line of 50 Mbit/s (`browse.py --line 50`, 30 ms to the server; the processor of a fast desktop, a Ryzen 7 9800X3D with an RTX 5090):

| | Until the first picture | Fetched by then |
|---|---|---|
| The front page over Europe (22 December, map41, four of its processors) | 14.5 s | 38 MB |
| Straight to Mokra (`--trace`; map39, before the ships and cities came) | 13 s | 47 MB, of which 10 MB are roads and 17 MB land |

The rest, 125 MB of models and weather, comes in the 30 seconds after. A war by companies then reads about 40 MB of land for each day of war.

## What does not work yet, or is not known

- **The war by companies** runs in the page: September 1939 from Europe at the fastest clock in five to seven minutes, 11 to 14 seconds a day where 5 are asked for, 50 to 60 frames a second on an RTX 5090, one frame in a hundred takes 50 to 85 ms.
  Memory is what to watch: the game's heap stood at 1.8 GB after eighteen days (4 GB is the end), most of it the fields of open battles. The hashes are those of the native game, in the page itself too: `--hashes` prints one an hour in both, `tools/webgpu/same-page` compares two logs.
- **Sound** begins with the first click or key; browsers want that. Measured, not listened to: `browse.py`'s step `hear SECONDS NAME` takes it on the audio thread, `tools/webgpu/hear.py` says how loud it is, whether there are gaps, and what octaves it has. The battlefield at Mokra came to -29.3 dB against -30.4 natively, octave by octave within 2 dB, one gap of 3 ms in 24 seconds. It uses a way of the browser's that is going out of use (ScriptProcessorNode; SDL's choice).
- **Keys**: the page keeps ours from the browser (groups with Ctrl and 1 to 9, F1, F11 for full screen, the wheel) and leaves it F5, F12, everything with Alt, and Ctrl with R, T, N, W, L, J, U, C, V. Tested in Chromium without a screen only: there it cannot be seen whether a real one gives up Ctrl+1 to 9.
- **Screens with small pixels** (two real pixels to a CSS pixel) work, tested without a screen: the pointer hits, and with half the pixels for the land the small Radeon draws 2560x1440 at 47 to 60 frames a second. Changing the size of the window and full screen work.
- **If the browser takes the graphics card away** the game stops and says so; it does not come back by itself.
- **A hidden tab** gets no frames, so the war stands still there.
- **Programs' options that wait for the graphics card**, `--shot`, `--bench` and `--play`, do not work in a page. `tools/webgpu/browse.py` stands in.
- **Pictures**: drawn in software, Vulkan's and WebGPU's are equal to the last pixel (`tools/dev/webgpu-test`, part of `tools/dev/check`). On the Radeon 0.16 % of the pixels differ, by 2 steps of 255 at most.
- **A lost connection** ends the game with a message; what was not saved is gone.
- **It is hosted** since 22 December 2026, at home and behind a password; where, says a file that is not in the repository (`~/.config/ww2-web/where`). A container (`ww2-web`, caddy:2) gives out `~/ww2-web`. A new release: `tools/dev/release-web`, which builds, tries it before anybody sees it, and keeps the one before. By hand: `tools/dev/build-web`, then on fpga `tools/webgpu/host ~/ww2-data/$(cat tools/dev/map) --models PACK && docker restart ww2-web`. After a new map `tools/webgpu/less DIR` first. Old releases stay
  until somebody deletes their folder. `browse.py --url $WW2_WEB_HOME/ --script FILE` plays it from another machine: the title 6 to 8 seconds after the first call, over the house's network.
