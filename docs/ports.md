# On a Mac, and on Windows

The same program and the same recipe (`CMakeLists.txt`) everywhere. Linux and Windows draw through Vulkan, a Mac through our WebGPU backend with Dawn on Metal
([webgpu.md](webgpu.md)); there is no Metal of our own and no MoltenVK. What is made for one machine only lies in `tools/mac/` and `tools/windows/`.

## For whoever plays

Two things: the program, and a folder named `map` of 22.7 GB. On Windows (10 or later, a graphics card with Vulkan 1.3): unpack `WW2.zip`, start `ww2.exe`. Windows does not know us: *More info*, *Run anyway*.
On a Mac (Apple's processor, macOS 12 or later): unpack `WW2.zip`, put `WW2.app` into Applications and open it. The first time it refuses, because Apple does not know us either: System Settings,
Privacy & Security, *Open Anyway*; or in a terminal `xattr -dr com.apple.quarantine /Applications/WW2.app`.

**The map**: put the folder beside the program, or start the game and show it where the folder is, once; it may lie on another disk. If a file is missing or cut short the game says which. `ww2 --check-map` reads
every byte against the list `files.tsv` in the folder, in a minute or two. Wars are saved in the system's place for such files, not beside the program. The game fetches nothing from anywhere.

`tools/ports/pack FOLDER` makes that folder, with the list. What is in it, and what a player needs of it:

| | GB | Without it |
|---|---|---|
| `europe.map`, the finest tiles (heights every 32 m, what grows there every 16 m) | 10.9 | Everything close up at half the sharpness, and another war: battles are fought on these tiles |
| `europe.map`, all coarser tiles | 6.1 | No land |
| `south.map`, below 34° N | 3.0 | The land ends with Europe |
| `europe.net`, roads, railways, rivers | 1.8 | No roads and no rivers |
| `models.pack` | 0.8 | Simple shapes |
| weather, places, letters, the globe, the music and the rest | 0.1 | |

So all of it. The finest tiles are spread over all of Europe, no thousand kilometres hold more than a twelfth of them, and there is no corner that no war reaches. It could be smaller without anybody seeing it, but
that is a new map, with new hashes, for whoever has the map in hand. Measured on some hundred of the finest tiles: the plants packed harder, nothing lost, a fifth of them less (some 0.6 GB); heights kept to
half a metre instead of a tenth, 38 % less (2.9 GB), to a metre 52 % (4.0 GB). With the coarser tiles and the south done alike perhaps 17 GB instead of 22.7; that sum is worked out, not made.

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
| Files of its own | Started by a click a program has no folder: `settle()` in `src/app/where.cpp` goes to the one with `data/`, on a Mac inside `WW2.app`, and `askForMap()` asks for the map |
| Stack of a thread | A Mac gives 512 KB, Linux 8 MB: `tools/mac/threads.cpp` asks for as much there |
| Mathematics | Our own (`src/maths`). A Mac's compiler takes two of these calls together unless `-fmath-errno` is said, and arm64 would multiply and add in one step in log, log2 and pow: `src/maths/maths.cmake`. In the game the system's sine won over ours until ours was linked as objects: `CMakeLists.txt`; `tools/dev/same-maths` looks for that |
| Sound | The mixer's sums in plain C++ where there is no SSE, in the same order: the same samples. Very small numbers are zero there too (FPCR) |
| zstd | Out of its sources (`src/zstd.cmake`), so that the program asks for nothing a machine may lack |

## Is it the same war?

`out/alike` works out invented battles, an invented war, an economy, governments, the mixer and our mathematics in some seconds, without a map, and ends in one sum. It has to be the same for the
same commit on every machine. `tools/ports/tests FOLDER` runs it and the 21 quick tests that need no map.

## Making it for Windows

On Linux, by llvm-mingw: clang, libc++ and the C library of Windows 10. In the container of `tools/ports/Dockerfile` it is `tools/ports/build windows`; by hand

    cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=tools/windows/mingw.cmake -DLLVM_MINGW=FOLDER
    cmake --build build --target app              # build/WW2/ and build/WW2.zip

The program asks for nothing that Windows does not have; `tools/windows/ww2.manifest` says that names of files are UTF-8.

## So that new code runs there too

| Instead of | |
|---|---|
| `std::rename` over a file that may be there | `std::filesystem::rename` |
| `path.string()` where somebody looks for a `/` in it | `path.generic_string()` |
| `localtime_r`, `setenv`, `/tmp`, `/proc` | Windows has none of them; `src/ui/desk.cpp`, `std::filesystem::temp_directory_path()`, `src/map/self.hpp` |
| `long` for more than 32 bits | `int64_t`: `long` has 32 bits on Windows and in a browser |
| A name that comes in with another header | `web/std.hpp` stands before every file where libc++ is used, but for a Mac and Windows and a browser only: include what you use |

## On GitHub's machines

`.github/workflows/ports.yml`, by hand only: `gh workflow run ports.yml --ref BRANCH -f what=linux` (x86 and arm64: the sums), `-f what=mac` and `-f what=windows` (build, tests, pictures, the program kept for seven days). On Windows Mesa draws, by the processor: that machine has no graphics card.
No map, no models and no music go there (`lfs: false`); for a first picture there is a map of 1.7 MB in `tools/ports/small`.

Minutes used on Macs, of 60:

| Run, 24 December 2026 | Commit | Real minutes | What came of it |
|---|---|---|---|
| 1 | b8073f02 | 3.4 | Two faults: endian.h, and Tint for Macs that reads no SPIR-V |
| 2 | c8ebb6b2 | 12.2 | Everything compiles, 20 of 21 tests, title and Europe through Metal, the window at 58 frames a second (Apple M1, virtual), `WW2.app` of 57 MB, 33 packed. In the game itself the system's sine |
| 3 | b84afc35 | 3.4 | The same with our own; most of it out of the compiler's cache |
| 4 | baae0983 | 12.4 | With next34 of that evening: all 21 tests, pictures, the question for the map, a folder shown once is found again |
| 5 | bae6b95e | 2.8 | The same; the window's picture taken later: a war is read first, some 14 seconds there, then the title comes |
| | **together** | **34.2** | |

The sum of `out/alike` is the same on x86, on arm64 Linux, on the Mac and on Windows: `e2dc1d05e0710d69` for the first three, `198a0f7503df751a` for baae0983. In runs 2 and 3 the test `campaign` failed, on Linux
alike (a division twice in the order of battle); that is mended.

On Windows (Server 2025), of 60: four runs with 2.0, 1.8, 2.5 and 3.5 minutes, together **9.8**; it is made on Linux, which costs none of them. The last, 51651398938, is of baae0983: all 21 tests, the same sum,
title and Europe through Vulkan (the title is Linux's but for 0.02 % of the pixels by one step of 255), the window, the question for the map.

## What nobody has seen yet

- Nobody has played it on a real Mac: the pictures are from GitHub's virtual ones, over the small map.
- Not tried there at all: the whole map, models and music, a battle, the sound, keys and mouse, full screen, a screen with fine pixels, saving by hand, memory after a long war, a Mac older than macOS 26.
- Windows likewise: no real graphics card and no player yet, and nothing of the whole map, a battle, sound, keys, full screen or saving by hand.
- The window in which one chooses the map's folder: the question before it has been seen, and that a chosen folder is found again; nobody has clicked through it.
- How long the graphics card takes shows as 0 on the virtual Mac: it has no clocks for that. A real one should have them.
