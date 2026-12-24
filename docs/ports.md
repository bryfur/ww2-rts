# On a Mac, and on Windows

The same program and the same recipe (`CMakeLists.txt`) everywhere. Linux and Windows draw through Vulkan, a Mac through our WebGPU backend with Dawn on Metal
([webgpu.md](webgpu.md)); there is no Metal of our own and no MoltenVK. What is made for one machine only lies in `tools/mac/` and `tools/windows/`.

## For whoever plays

**On a Mac** (Apple's processor, macOS 12 or later):

1. Unpack `WW2.zip`, put `WW2.app` into Applications and open it. Apple does not know us, so the first time it refuses: System Settings, Privacy & Security, *Open Anyway*. Or in a
   terminal: `xattr -dr com.apple.quarantine /Applications/WW2.app`.
2. It says that the map is not there and opens the folder where it belongs, `~/Library/Application Support/ww2/map`. Copy the map's files into it (22 GB; a link to a folder on another disk does as well).
3. Open it again. Wars are saved beside the map, in `ww2/saves`.

The map comes from a folder and not from a server as in the browser: the reading of files is there already (`src/map/source.cpp`), a Mac has room for 22 GB, and nothing stops when the line does.
`tools/ports/map FOLDER` (or `HOST:FOLDER`) gathers all it needs: map, weather, letters, models, music.

## Making it on a Mac

    brew install cmake ninja ccache
    cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release -DWW2_WGSL=$PWD/wgsl_h
    cmake --build build --target app              # build/WW2.app and build/WW2.zip

`wgsl_h` holds the shaders, made on Linux from the same commit: `cmake -DWW2_WEBGPU=ON ...` there, then the target `wgsl_headers`. Dawn's release for Macs has a Tint that cannot read SPIR-V.
The workflow below does that by itself and keeps the folder for seven days as `shaders`.

CMake fetches Dawn and checks it (`tools/webgpu/dawn.cmake`): the release of webgpu.md, twice, because the library in the usual package asks for macOS 26 and the one for Xcode for macOS 12.

## What differs, and where

| | |
|---|---|
| The window | `src/render/webgpu/window.cpp`: SDL's Metal view |
| Files of its own | Started by a click a program has no folder: `settle()` in `src/app/main.cpp` goes to the one with `data/`, on a Mac inside `WW2.app` |
| Stack of a thread | A Mac gives 512 KB, Linux 8 MB: `tools/mac/threads.cpp` asks for as much there |
| Mathematics | Our own (`src/maths`). A Mac's compiler takes two of these calls together unless `-fmath-errno` is said, and arm64 would multiply and add in one step in log, log2 and pow: `src/maths/maths.cmake`. In the game the system's sine won over ours until ours was linked as objects: `CMakeLists.txt`; `tools/dev/same-maths` looks for that |
| Sound | The mixer's sums in plain C++ where there is no SSE, in the same order: the same samples. Very small numbers are zero there too (FPCR) |
| zstd | Out of its sources (`src/zstd.cmake`), so that the program asks for nothing a machine may lack |

## Is it the same war?

`out/alike` works out invented battles, an invented war, an economy, governments, the mixer and our mathematics in some seconds, without a map, and ends in one sum. It has to be the same for the
same commit on every machine. `tools/ports/tests FOLDER` runs it and the 21 quick tests that need no map.

## On GitHub's machines

`.github/workflows/ports.yml`, by hand only: `gh workflow run ports.yml --ref BRANCH -f what=linux` (x86 and arm64: the sums), `-f what=mac` (build, tests, pictures, `WW2.app` kept for seven days).
No map, no models and no music go there (`lfs: false`); for a first picture there is a map of 1.7 MB in `tools/ports/small`.

Minutes used on Macs, of 60:

| Run, 24 December 2026 | Commit | Real minutes | What came of it |
|---|---|---|---|
| 1 | b8073f02 | 3.4 | Two faults: endian.h, and Tint for Macs that reads no SPIR-V |
| 2 | c8ebb6b2 | 12.2 | Everything compiles, 20 of 21 tests, title and Europe through Metal, the window at 58 frames a second (Apple M1, virtual), `WW2.app` of 57 MB, 33 packed. In the game itself the system's sine |
| 3 | b84afc35 | 3.4 | The same with our own; most of it out of the compiler's cache |
| | **together** | **19.0** | |

The sum of `out/alike` for these commits: `e2dc1d05e0710d69` on x86, on arm64 Linux and on the Mac. The one test that fails, `campaign`, fails on Linux alike (a division twice in the order of battle).

## What nobody has seen yet

- Nobody has played it on a real Mac: the pictures are from GitHub's virtual ones, over the small map.
- Not tried there at all: the whole map, models and music, a battle, the sound, keys and mouse, full screen, a screen with fine pixels, saving by hand, memory after a long war, a Mac older than macOS 26.
- How long the graphics card takes shows as 0 on the virtual Mac: it has no clocks for that. A real one should have them.
