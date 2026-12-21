# ww2-rts (working name)

A real-time strategy game of the Second World War in Europe, from 1 September 1939. You run Germany, and zoom from
the whole continent down to one field. The plan is in [docs/design.md](docs/design.md).

Now: milestone 1, the map. No units yet.

## Run

    out/ww2                     # needs the map data in ~/ww2-data, or --data DIR

| Input | Does |
|---|---|
| Wheel | Zoom towards the pointer |
| Drag (left or right button), WASD, arrows | Move; Shift is faster |
| Middle drag, Q and E, R and F | Turn and tilt |
| P | Country colours on or off |
| Home | Back to all of Europe |
| F1 | Timings |
| F11, Esc | Full screen, quit |

## Build

    tools/dev/run --image       # once: the build container, on the build host
    tools/dev/build             # compile; programs land in out/

`tools/dev/run CMD` runs anything in that container. Building the map data is described in [docs/map.md](docs/map.md).

## Check

    out/maptest ~/ww2-data/europe.map ~/ww2-data/europe.vec     # the map against itself and known places
    tools/dev/run tools/dev/window-test                         # the real window, mouse and keyboard, under validation
    out/ww2 --bench                                             # timings from Europe to a field and back
    out/ww2 --shot a.png:18.9:50.97:1500                        # a picture: file, longitude, latitude, distance in metres
