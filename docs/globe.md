# The globe

From 6,000 km up the chart of Europe bends, from 11,000 km the earth is a ball; one may rise to 17,500 km. Everywhere beyond the chart the globe is also the
land one sees from near by, so the map has no rim. Without `world.globe` (or with `WW2_NO_GLOBE=1`) the game is as it was: the chart in its printed frame.

| Part | Where |
|---|---|
| `world.globe`, 40 MB, beside `europe.map` | Made by `tools/map/globe.py`, where its form and its sources stand |
| Whose land it is, names, texts | `data/world/*.tsv`; `src/map/globe.*` reads them. Changed owners, names or colours need no new file; new cuts do (`--again area`) |
| The ball beside the chart: places as unit vectors, `toChart`, `fromChart` | `src/map/ball.hpp` |
| How the one bends to the other, and what lies under the pointer | `Bend` in `src/render/view.hpp`; the same for the graphics card in `shaders/ball.glsl` |
| Drawing | `src/render/globe.*`, `shaders/globe*`; `Terrain` has it and calls it |
| Names | `src/app/labels.cpp`: `world`, `distantTowns` |
| The land under the pointer, and its card | `src/ui/world.cpp` |

## Making the file

    out/globe ~/ww2-data/map45 europe.cover         # what Europe's chart is covered with, 2 km fine
    python3 tools/map/globe.py --src ~/ww2-data/src --world ~/ww2-data/world/src --cover europe.cover --out world.globe

In the container on fpga, three minutes, 12 GB of memory. Each step leaves its picture in `steps/`; `--again cover` (or land, shade, area, lines, snow) makes one of them again.
`--src` is what `fetch.py` leaves. In `--world`: ETOPO 2022, 60 arc-seconds, surface (`etopo60.nc`); year 1939 of HILDA+ 1.0 for the whole earth (`hilda1939_world.tif`, band 41 of its `states` file, as in `hilda.sh`);
Natural Earth's glaciated areas, Antarctic ice shelves and historic lakes.

## Rules

- The camera's place is always in the chart's metres (`Camera::x`, `y`), also over Brazil: the chart's projection holds the whole earth but for one point in the South Pacific.
  Whoever moves the camera uses `slide`, `carry` and `keepOnEarth`; adding to x and y is right only while `Camera::flat()` is 1.
- `View::project` and `View::pick` know the ball. Shaders do not: whatever is drawn in the main pass lies on the plane, and belongs to heights below 6,000 km.
- The mesh of the globe ends 100 degrees from the point looked at. Opposite Europe the chart is torn; a triangle over that place covers the whole picture.
- Each pixel is worked out once: the chart's tiles are cut into 64 blocks, those wholly on the chart are drawn first and hide the globe, those at the rim fade into it. Drawn under the whole picture
  the globe cost a small graphics chip 2 ms, whatever its shader did: it is the memory it writes.
- Owners stand at one of two days, 1 January 1936 or 1 September 1939, by the day the war began; no war moves them yet beyond the chart.
- Land under another's army keeps its owner's colour and name, with the holder's stripes; `occupied.tsv` says what is read there. Governments an occupier has set up have no name on the map but Manchukuo's, which has a row of its own.

## What is still wrong

- Owners are 10 km fine, shores and relief 5 km, land cover 10 km. Islands under 3 km across are drawn 3 km wide.
- Rivers are Natural Earth's of today, without the lakes behind dams built since 1939; towns have today's size where `names.tsv` or the table of lands says nothing.
- Snow is the mean of 1939 to 1945 by months, not the weather of the day.
- HILDA+ knows nothing of Formosa: hills are given woods and plains fields.

## Two charts in one picture

Europe and Asia lie side by side on one table of map metres, 32,768 km apart (`map::kTable`, `map::east`, `map::chartOf(x)` in `src/map/ball.hpp`): x says which chart a place is on. `map::whose(lon, lat)`:
Asia begins at 60 E, north of 34 N at 62 E. The camera's x is on the table too, and everything follows it:

- `Terrain` draws the chart the camera is on (`Terrain::turn`). Tiles of both lie in the same places on the card, the chart in the upper bits of their keys, so nothing is fetched again when one comes back.
  What a chart has of its own (whose land it is, the tints, the colours of its countries: 96 MB for Asia) goes to the card when one looks at it for the first time.
- `Camera::flat()`, `Bend`, `ofChart()` and `toChart()` in `shaders/globe.glsl` go by the plane of that chart (`frame.sheet.z`). Beyond it, and over its rim, the globe is drawn as ever; Europe's side of the
  globe always takes its owners from Europe's chart, for there the war goes on.
- **From chart to chart** (`App::cross`): a degree beyond the line the chart's own land fades into the globe, the globe rolls up to a ball in a third of a second, for a ball is the same from either chart, rolls
  down on the other plane, and that chart's land comes in. Over a ball nobody sees anything of it. North is up on each chart, so the picture turns as it rolls, up to 60 degrees on the line.
  Whoever is sent to the other chart (`Game::lookAt`, `flyTo`) flies: up until the earth is round, along the shortest way, down.
- **Names**: Asia's towns from its own list while one looks at it from below 6,000 km, else the globe's; countries always the globe's, which know who holds what.
- **Whose land** in Asia: the areas of the globe and what has changed hands since (`Game::taken`), by `World::take`.
- **Its days**: `asia.vec` has rivers and railways that are there from one day to another. `World::since` and `until` say how long the picture holds; when the war's calendar leaves that span, `App::further` opens the
  chart anew in the background and puts it in the place of the old one. `Game::worlds[1]` is then another object: hold the pointer (`Game::worldAt(x)`) as long as you read.
- The weather is `asia.sky`'s, from the same seed and day.

Without `asia.map` in the data folder (a line at the start says which it is), or with `WW2_NO_ASIA=1`, all is as it was. Pictures and scripts (`--shot`, `--play`) open it only when a picture lies east of 60 E or `WW2_ASIA=1` is set, and wait for it.
