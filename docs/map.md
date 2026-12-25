# The map

All of Europe, 25°W–60°E and 34°N–72°N, on one flat equal-area projection (Lambert, centred on 52°N 20°E), as it was on
1 September 1939, as far as open data and a program can put it back. What is still wrong is listed at the end.

## Files the game reads

| File | Holds | Made by | Terms |
|---|---|---|---|
| `world.globe` | The whole earth, 5 to 10 km fine: docs/globe.md | `globe.py` | Credits only (HILDA+), else public domain |
| `south.map` | The land from 34 N to 22 N and from Morocco to the Gulf, on Europe's own plane: 64 m heights, 128 m cover. Same form as `europe.map`; what it has comes before that. Without it the land ends at 34 N | `fetch.py --window`, `build.py --window --beside`, `--edge`, `--join` | Credits: Copernicus GLO-90, ESA WorldCover |
| `asia.map`, `asia.areas`, `asia.vec` | The second chart, India to Japan: "Asia" below | `chart.py`, `chart_vectors.py` | Credits only; `asia-odbl.vec` ODbL |
| `europe.map` | Heights every 32 m and land cover every 16 m, with coarser copies up to the whole continent | `build.py` | Credits only |
| `europe.vec` | 1939 borders and ownership, railways, coarse rivers, 65,801 places, country labels | `vectors.py` | Credits only |
| `rail-odbl.lin`, `rail-bysa.lin` | The railways whose licence wants the data shared alike: 8,776 km and 497 km | `vectors.py` | ODbL; CC BY-SA |
| `rail-africa.lin` | 6,841 km of railway in Morocco, Algeria and Tunisia about 1939, good to a kilometre; Libya lies south of the map's land | `rail_africa.py` | Natural Earth, public domain |
| `rail-missing.lin` | 14,916 km of trunk railway of 1936 that the dated railways lack, most of it in France and Spain, good to a kilometre | `rail_missing.py` from `data/map/rail_missing.tsv` | Natural Earth, public domain |
| `rail-gaps.lin` | Missing links of the dated railways, up to 3 km each, along today's or abandoned rails | `net.cpp`, with `europe.net` | ODbL |
| `rail-tunnels.lin`, `asia-tunnels.lin` | Today's railway tunnels of 120 m and more along which a railway of ours runs. Nothing of it is drawn or dug there (`World::openTunnels`), so the Gotthard's line does not climb the mountain and Berlin has none through the Tiergarten; to the war it stays a railway, and no sum changes. A set may be without. Wrong where a line of the time went under ground later in its own place | `tunnels.py` asks Overpass, `tunnels.cpp` | ODbL |
| `europe.net` | Roads, rivers and brooks, railway beds, bridges and crossings, churches, mills, villages | `osm.cpp`, `net.cpp` | ODbL |
| `europe.land` | By 2 km square: building style, how fields lie, hedges or walls, share of conifers | `land.py` | Credits only |
| `europe.areas` | Which kilometre belongs to which area, for land that changed hands, and the borders between areas | `areas.py` | Credits only |
| `names-1936.tsv` | Names of 1,576 places as Czechoslovakia and Lithuania wrote them | `vectors.py --areas` | Credits only |
| `europe.same` | Only in a set whose heights or water have been put right (map47; map47a is map47 with the files of Asia beside it, all by hard link; map47b is map47a with squares that know rivers, for programs from kSurvey 4 on): it counts as the map before it for whoever fights on it, whose `europe.squares` and `europe.sea` lie beside it | `out/squares --data NEW --as OLD --blocks work/made47.json`, which first looks whether anything else differs | |
| `europe.squares` | What the campaign finds in the tiles, worked out beforehand; the game does without it, slower | `out/squares` | As `europe.net` |
| `europe.depth` | How deep the sea is, by square kilometre | `depth.py` | Public domain |
| `forts.tsv` | Fortified lines and works, with the calibre they stand (a copy of `data/map/forts.tsv`) | by hand | Ours |
| `europe.sky` | The weather of every day from 1939 to 1945, by squares of 256 km | `weather.py` | Public domain |
| `font.bin` | The letters the names need | `font.py` | |

All the tools are in `tools/map/`. `europe8.map` is a draft at 128 m, used only when `europe.map` is missing. Without
`europe.net`, `europe.land` or `forts.tsv` the game runs and simply lacks what is in them.

`data/nation/works.tsv` (industry) and `data/map/bases.tsv` (airfields and ports) are read from the working folder.

`data/map/areas.tsv` (who owned an area when), `landmarks.tsv` (single buildings known by name, bridges with parts of their own, gardens and squares: [assets.md](assets.md)),
`regions.tsv` (who builds how, and which models that means) and `occupied.tsv` (names an occupier gave) are read there too; `plants.tsv` says which models stand for trees and for buildings that are alike everywhere.

`shores_1939.tsv` puts water and land right where harbours were built or filled since, and says where a river's line is really the sea. `harbours_channel.tsv` is
the same as `harbours.tsv` for the Channel ports, drawn by hand from general knowledge.
`harbours.tsv` holds quays, moles, cranes, sheds and berths (`src/map/harbours.cpp`: the ground comes up to the paving, the water to the wall).
`streets_1939.tsv` is laid over `europe.net` when that is read (`src/map/streets.cpp`): later streets go, vanished ones and the bridges at Tczew come. It is made by
`tools/map/streets.py` from the tracings in `tools/map/plans/`: one file for a town, with control points and the streets in pixels of an old plan. To add a town: write such a file,
print today's streets round it with `lines DIR lon lat metres -`, run `streets.py`, and look at `--check`. The file counts into `World::sum()`, so `europe.squares` must be made anew after a change.
`cores.tsv` says how the quarters of cities were built (`src/map/city.cpp`): from the streets it finds the blocks and sets house fronts round them without gaps, corner houses at
crossings of about 90 degrees, and as many yards behind as there is room for. Cities of over 60,000 people without a row get a round heart sized by their people.

**For the picture alone** (none of it counts into `World::sum()`, and no battle or march knows of it; `out/same` gives the same war with and without these files):

| | |
|---|---|
| `cores_seen.tsv` | Quarters like those of `cores.tsv`. They win over rows and villas and over the round hearts by rule: London's closed rows |
| `city_houses.tsv` | A city's own models (`Lot_Paris_1` ...) and the colours of its roofs from afar |
| `town_plans.tsv`, `src/map/laid.cpp` | Streets by rule for towns without any, south of 37.6 N: an old town of bent lanes, a road where its wall stood, a grid beyond. All invented |
| `src/map/banks.cpp` | Rivers over 25 m wide in a paved city get quays: the line from the network, the width from the land cover, evened out along it; the street 5.5 m above the water; the wall in pieces, `Embankment_1` and `_2` |

`out/section --data DIR LON LAT LON LAT [STEP]` cuts through the land and prints it as stored and as drawn.

Also in `data/map/`: `borders_1939.tsv` (the border by Hyrsylä), `bridges_1939.tsv` (road bridges over the Vistula and the Rhine that stood), `people_1939.tsv`, `mines.tsv`, `keep_woods.tsv` (hand corrections).

## Asking the map

`src/map/world.hpp`. Everything is in map metres (`map::project` turns longitude and latitude into them), and safe from any thread.

| Call | Gives |
|---|---|
| `roads(x0, y0, x1, y1, least)` | Pieces of road that touch the box: class, surface, width, bridge or tunnel, what kind of place they run through |
| `crossings(box)` | Road and rail bridges over water, fords, level crossings, roads over and under railways |
| `rivers(box, narrowest)` | Rivers, canals and brooks with their widths |
| `railBeds(box)` | Railways with the height of their bed. Above `height()` the line is on a bank, below it in a cutting |
| `rail(box)`, `rails()` | Railways as plain lines, by box or all of them whole |
| `sites(box)` | Churches, mosques, synagogues, mills, castles; villages and towns with their people in 1939 |
| `height(x, y)`, `cover(x, y)` | The stored ground at a point |
| `look(x, y)` | Building style, field layout, hedges, conifers |
| `changes(level, x, y)` | A number for each tile (8 km squares for finer ones) that goes up when something in it changes: an owner, a road opened, bunkers or works begun. The picture makes that tile anew, whole. Whoever adds something of the kind calls `renew(box)` after the change. For the picture alone: no battle may read it, nor `day()` |
| `yards(work)`, `dry(x, y)` | Where the yards of a works lie: at the table's place, or turned, mirrored or moved up to 1.8 km until no part stands in water. `parts(work, yards, ground)` lists the parts; `makeWork()` draws the plain shapes from the same list |
| `setDay(day)`, `built(fort)`, `stands(line.opened)` | Before the war: motorways, bunkers and great works only as far as they stood on that day (`built` in `forts.tsv` and `works.tsv`, the dates of OpenHistoricalMap for motorways) |
| `forts` | The fortifications |
| `depth(x, y)`, `floats(x, y, draught)`, `berths` | How deep the water is, whether a ship floats there, and where she may lie: harbours as deep as their berths need, the sea from GEBCO, rivers by a rule from their width |
| `bridges(box, shortest)`, `bridge(id, out)` | Bridges: type, spans, deck and clearance, the load they carry, their state |
| `setBridge(id, state)`, `bridgeStates()`, `setBridgeStates(all)` | Blow one, lay charges, build a bridge of boats; save and restore |
| `works`, `setWork(index, output, damage)` | Great works and coalfields, their smoke and their ruins |
| `bases` | Airfields and ports of 1939; an airfield is a meadow with its sheds on the map too |
| `areaAt(x, y)`, `areas`, `ownersOn(day)`, `setOwners(byArea)`, `holdsLand(country)` | Whose land it is, before the war too |
| `landmarks` | Jasna Góra, the Royal Castle, Modlin, ... |
| `region(x, y)`, `regions` | How people build there: 31 regions, each with the names of its models |

A long line comes in pieces, cut at 8 km squares; pieces of one line share an `id`, and `start` says how far along it a piece begins.

`src/map/weather.hpp`: `Weather::at(hours, x, y)` gives a `Sky`: rain, low cloud, wind, temperature, mud, frost, snow, ice, and where the sun
stands; `forecast()` what the weather men say; `Weather::going(sky, surface, mover)` how fast lorries, horses, tracks and men get on. Hours count from
midnight before 1 September 1939 by German time. The table knows the rain of a day and of 256 km; `at()` lets it fall in bands and showers that drift with the west wind, as much in the mean
(`broad()` gives the mean, for maps). `start(seed)`: two weeks as they were, then weeks of the same season drawn from 1939–45.

**Bridges.** A bridge's `id` comes from its place, so the battle and the campaign can keep states by id without knowing the map; it holds
as long as the same `europe.net` is used. `Prepared` has charges on it, `Damaged` lets men and carts over, `Blown` nobody, `Military` is a blown bridge with a
bridge of boats beside it (16 t). `carries()` gives tonnes for the state. Type and load are rules by length, class and region, not records.
Over the Vistula below Kraków and the Rhine below Basel only road bridges of 1939 stand (`data/map/bridges_1939.tsv`); elsewhere later ones may.
A bridge named in `landmarks.tsv` has its real length, spans and parts of its own.

**Owners.** Land is cut into 78 areas that always had one owner each; eleven of them changed hands between 1936 and 1939 (Austria, the Sudetenland,
Teschen, southern Slovakia, Ruthenia, Bohemia and Moravia, Memel ...), others might have or did later (the Rhineland's zone, the Corridor, Wilno, Bessarabia ...: `data/map/cuts.tsv`). `ownersOn(day)` gives history's owners for a start, the day counted from
1 January 1936 (src/calendar.hpp); afterwards only `setOwners` changes them, called by whoever runs the peace or the war. Borders, names of countries and tints follow.
`out/ww2 --owners 1936-01-01 --shot ...` shows January 1936. Places on such land have the name of their first owner back while he holds them (`names-1936.tsv`, made by `vectors.py --areas`).

**Models.** Each `Thing` in a tile carries its kind, region, variant and state, enough to pick a model: `<Kind>_<stem>_<n>`, the stems from
`regions.tsv`, best first. Bridges, works and airfields come as lists of parts (`src/map/parts.hpp`), each with a model name, a nominal size
and a stretch. The shapes in `src/render/shapes.cpp` stand in until there are models.

**Names of countries** follow the war (`src/app/labels.cpp`): a country's name stands on the land it still holds; land held by another is named
after `occupied.tsv` (General Government, Annexed by Germany, each with the country it was taken from), or the country's own name with "occupied by".
The lines between two such names are not known to the map: each name simply stands at its place. The border lines stay those of 1939.

## How it works

- The land is a tree of square tiles, 256 cells a side. Level 0 is 8,192 km across; level 10, the finest stored, is 8 km.
- Levels 11 to 14 (down to 2 m cells) are made while the game runs: smooth interpolation, small relief, wandering edges
  between land types. They always come out the same for the same place.
- `World::shapeLand` then cuts in what the lines say: brooks and small rivers get a bed, railways their banks and cuttings
  (sides of 1 in 1.5), and the traces of later motorways in the land cover are wiped away.
- Lines are drawn into each tile as distances to their edge when it loads, so they follow the ground, have their real
  width close up, and stay sharp at any height. A second small texture holds the class, surface and width of the nearest road.
- `things.cpp` puts up trees, hedges, walls, buildings and bunkers with level 13 tiles (1 km). Woods, roads, rivers,
  churches, mills and castles are where they are; houses stand along the streets where the land cover sees houses.
  **Each single house, tree, field and hedge is invented**, by rules that depend on region and size of place.
- Fields are drawn by the shader (`shaders/fields.glsl`), and hedges stand along the same edges (`src/map/land.hpp`): the
  two must stay alike. What grows on one, how high, and when it is cut and ploughed stands in three places that must agree too: `grownOn()` in
  fields.glsl, `tilth()` in land.hpp, `tilled()` in `src/render/cover.cpp` (the plants near by).
- **The height of a crop** from 100 m on is worked out for each point of the ground (terrain_land.glsl, "What stands on a field"): where the eye's way down, and the
  sun's, meet a taller field, one sees its flank or its top, or lies in its shade. Nearer the plants themselves do that. No mesh has it: men stand on the ground and are drawn over it.
- **One shader for the land in several cuts**: all are `terrain_land.glsl`. `terrain_close.frag` for the finest tiles, where no pixel is wider than three metres; `terrain.frag` with everything; `terrain_mid.frag` and
  `terrain_far.frag` for tiles in which every pixel is wider than 2.8 and 20 metres; and the same four as `asia*.frag` with rice and terraces. `Terrain::visit` picks one for each tile. The picture is the same to the last pixel; what is saved
  is registers. Take what depends on the width of a pixel through `WITHIN()` and `BEYOND()` with plain numbers, or nothing falls away. Cuts by what a tile holds (no fields, no town) were tried and saved nothing.
- **Registers are what the ground costs.** The card keeps every value a pixel may still need in a register; with 128 of them at the shader's worst place the small Radeon is at two groups of pixels at once, with 84 at three, with 64 at four, and while
  one group waits for its textures the others work. The same instructions with three groups instead of two took a third less time. So: `tools/dev/registers` after every change of the ground's shaders (seconds, no window): far and mid stand at 64, the others under 84.
  What keeps them low: the kinds of land lie as bytes in three words (`WATER`, `CROP` ...), the look of the land in one, a field is remembered by its blocks and worked out where it is wanted, towns come first, what is needed only at the end is
  read at the end, colours are macros where several branches share them. The compiler joins what is worked out twice into one value that lives long: ask `HAS()`, not `TOWN > 0.0`, where everything passes.
- **The mesh is as coarse as the eye allows** (`Slot::off`, `Terrain::kAstray`): the card shades by fours, so the pixels along the edges of triangles are paid for twice, and with squares of 64 to a tile, 6 to 11 pixels wide, that was half of all. A tile takes every
  second, fourth or eighth corner as long as no place on it moves by more than half a pixel near by, 1.5 where only houses stand on it, 4 beyond. Its light comes from the heights' texture, whatever the mesh.
- **The sun's map** (`Terrain::shadows`) gets only land that can throw a shadow, tiles steeper somewhere than the sun stands high, and of the trees far off plain hexagons as wide as their crowns (`models_crown.vert`), unless they are bare.
  What only shows from higher up stands there under `#ifndef CLOSE` or `BEYOND(metres)`, and must be nothing at all below three metres, or one sees a seam.
- **Towns from afar**: `blocks()` in city.glsl draws roofs, yards and rows on the ground along the true streets, from the distance to the nearest street, wherever houses are not drawn or have not come yet. Houses of a town stand out to 5 km at least
  (`Terrain::kHouses`), others as far as `reach13`. The houses cost next to nothing there; the ground is what costs.
- **Noise as fine as the picture** (`crisp()`): two or three octaves whose knots are always some four points of the picture apart, so that the ground is as crisp from a kilometre as at one's feet.
- **A strip is a meadow or a field as its middle line is**, all across (the texel of the land cover there), in the shader and in cover.vert: so the borders between them are the borders of strips.
- **Snow** is no sheet close by: baulks, stubble and clods stand out of it where it lies thin (`stick`), the wind combs it, its shade is blue, and in the sun the eye closes a little (`glare` in Terrain::light).
- At night, over ground where a company fires or lies under fire, a white flare goes up now and then (`Fire::flares`), hangs for twenty seconds and lights the ground below it. Picture only: the battle knows nothing of it, and it stands over no enemy who has not been seen.
- On a still, clear morning mist lies in the hollows (`Terrain::light`), noon is hard, evening gold (`graded()` in post.frag); all of it fades out as one rises to the map.
- `tools/dev/close-test.txt` makes nine pictures of an attack at Mokra from 40, 200 and 1,000 m at three hours of the day, in half a minute. In a script `light 6.5` sets the hour of the light alone,
  `look there 200` goes to the company looked at last, `look fire 90` to the next burning vehicle. Cost on the small Radeon (Vega), 1280x720, 4 samples, 24 December 2026: 13 ms from 40 m, 17 from 200, 30 from 1,000.
- Heights in the source include treetops and roofs. `build.py` estimates how high those stand, locally, and removes them.

- What stands by a farm, a brook, a wood's edge or a railway is placed by rules in `things.cpp` too: stables, yards, wells, ricks, fences, a school or inn
  here and there, a town hall for each town, a station where the railway passes a place, crosses by the roads, willows, thickets, reeds. All invented.

## How today becomes 1939

**Roads** (`net.cpp`; numbers for all of Europe). Out go: motorways and slip roads; main roads dated later than 1939;
the second carriageway of dual roads; roundabouts, made plain junctions. Then by-passes: where a main road runs round a
place and an older road runs through it at little extra length, the program counts signs of a modern road (it crosses other
roads by bridge, ends in roundabouts, has no street name, is fast, is called a by-pass, and does not carry straight on at the
fork), and with enough of them the main road goes back through the place. Streets outside the extent of the place in
1939 go, except long ones, which are old village streets. Last, each town is joined to its neighbours along the shortest good
road: those roads become main or secondary roads, and express roads no such route needs go. The 3,107 km of
Autobahn and autostrade open on the day come from OpenHistoricalMap. Surfaces are a guess by country and class.

**Railways** (`vectors.py`, `net.cpp`) carry their dates in OpenHistoricalMap, but have gaps, often at the great bridges. Where a line
stops and today's rails or an old bed lead on to another dated line within 3 km, that stretch is added.

**Borders** come from OpenHistoricalMap. `borders_1939.tsv` puts one stretch right by hand, to about 2 km: Hyrsylä is Finnish, Veshkelitsa Soviet.

**Reservoirs** (`reservoirs.py`): 3,004 of them, 50,000 km², drained. The dam database gives the year; natural lakes a dam
only raised stay. The shape of each drowned valley is an estimate: a floor falling from the head of the lake to the river below
the dam. 1,033 have no year in the database and are taken as later (of those with a year in this part of the world, 93 %
are), except in Britain, Ireland and Germany, where they stay.

The rivers in them are as wide as the river of the same name is within the nearest 40 km that can be seen; their course is the middle line
OpenStreetMap draws through the lake, not the old bed.

**Open-cast mines** (`data/map/mines.tsv`): the great lignite pits and heaps are filled in or levelled.

**Towns** (`towns.py`, `history` in `build.py`): cut back to a circle sized by their people in 1939, beyond which only
ground already built up in 1975 stays, and less of it the further out. 10,483 towns have a figure of their own, first from our table `people_1939.tsv`, then the German census of 17 May 1939
(`census.py`), the Soviet one of 17 January 1939 (`census_su.py`), Wikidata by the number a place has at GeoNames, Wikidata by position; the rest get
the usual ratio for towns of their size in that country, or a guess. `towns39.tsv` names the source of each. Until map41 some 60 German towns had half their people or less.

**Woods and fields** (`history`): the HILDA+ reconstruction says for each square kilometre what the land was used for in 1939 and
2019. Where forest is new, it goes; loose trees and rough grass on what was ploughland go too, mostly in the east, where strip fields were
given up after the war. Round Warsaw and Częstochowa this takes 15 % of the land out of the woods. HILDA+ rests on statistics from 1960
on; earlier years are its own extrapolation, so shares by region are fair and single woods are not to be trusted. Where we
know better, `keep_woods.tsv` holds the program off (now: Mokra).

**Peat** drained since the war east of 21°E is marsh and wet meadow again: the Pripet marshes most of all.

**Water**: the Dutch polders drained from 1942 are back under it.

## Build it

On the build host. About 135 GB of downloads, of which 42 GB (OpenStreetMap) can go once `osm` has run. Each step continues where it stopped.
`N` below is `~/ww2-data/network`, `S` is `~/ww2-data/src`, `O` is the folder of the new set; prefix each line but the first with `tools/dev/run`.
The folder `~/ww2-data/out` on fpga holds only small files of the first set of 21 December: its `europe.map` and `europe.net` were deleted on 22 December. Name your set by `WW2_DATA`.

    tools/map/fetch.py S                                          # plain python, no container
    tools/map/hilda.sh S/history
    python3 tools/map/corrections.py S
    python3 tools/map/census.py ... ; python3 tools/map/census_su.py ...      # only to make data/map/census_1939*.tsv again: see their heads
    python3 tools/map/towns.py --src S --out N
    python3 tools/map/peat.py --src S --out N/peat.tif
    python3 tools/map/reservoirs.py --src S --out N/res           # 25 minutes
    python3 tools/map/build.py --src S --work WORK --hist N --out O/europe.map       # an hour on 12 threads
    python3 tools/map/vectors.py --src S --towns N/towns39.tsv --out O/europe.vec
    python3 tools/map/check_names.py --vec O/europe.vec --src S
    python3 tools/map/font.py O/europe.vec O/font.bin
    python3 tools/map/land.py --src S --vec O/europe.vec --out O/europe.land
    python3 tools/map/areas.py --src S --vec O/europe.vec --out O/europe.areas       # 4 minutes
    python3 tools/map/drained.py N/res N/drained.bin              # where net may not look for a river's width
    tools/map/tools.sh N                                          # compiles osm, net and netview
    python3 tools/map/motorways.py S N/motorways.txt
    N/osm N/eu 5 S/osm-europe/*.osm.pbf                           # 5 minutes; then the .pbf files can go
    N/net N/eu O/europe.map O/europe.vec N/motorways.txt O/europe.net 4 N/towns39.tsv data/map/bridges_1939.tsv N/drained.bin    # 23 to 45 minutes, 17 GB of memory for a moment, else 11; writes 10 GB beside the output
    python3 tools/map/vectors.py --src S --towns N/towns39.tsv --areas O/europe.areas --out O/europe.vec     # once more, for names-1936.tsv
    python3 tools/map/weather.py --src S --out O/europe.sky
    cp data/map/forts.tsv O/
    python3 tools/map/rail_africa.py --src S --out O             # before net
    python3 tools/map/rail_missing.py --src S --out O            # 3 minutes; after vectors.py, and before net too if the lines are to have beds and bridges
    out/squares --data O                                          # last: after every change of the .map, .net, .vec or .lin files

`net` must run after `build.py`: it measures rivers and railway beds on the land. `build.py --only x0,y0,x1,y1` builds a few blocks for a look.
`netview` draws a piece of the network as a picture, `preview.py` the borders and names, and `check_data.py` checks `data/map/`.
Check the result with `out/maptest O/europe.map O/europe.vec` and `out/test_weather`.
Pictures of any hour: `out/ww2 --bare --hour N --shot ...`; `--fair` gives a clear afternoon at the end of August.

### The south (map46, 24 December 2026)

`W` is `~/ww2-data/world`. Its downloads (7.3 GB: 1,104 tiles of heights, 155 of cover) were deleted on fpga when `south.map` was finished and every one of its 71,777 tiles could be read; the first line has them again in half an hour.

    tools/map/fetch.py W/south dem90 cover --window 19,34,-18,63       # Copernicus GLO-90 (copernicus-dem-90m.s3.amazonaws.com), ESA WorldCover 2021 v200 (esa-worldcover.s3.eu-central-1.amazonaws.com): the credits of europe.map
    python3 tools/map/build.py --src W/south --work W/south/work --out W/south.map --leaf 9 --dem 90 --window=-17.5,19.8,62.5,34.5 --beside O/europe.map       # half an hour on 4 threads
    python3 tools/map/build.py --src BOTH --leaf 10 --dem 30 --hist N --edge --beside O/europe.map --join W/south.map ...        # the 45 blocks along 34 N; BOTH: a folder with links to the tiles of S and of W/south
    python3 tools/map/depth_south.py O/europe.depth ETOPO60.nc STEPS/land.npy NEW                                              # the sea bed south of 34 N; ETOPO 2022 and the steps of globe.py stay in W/src
    out/squares --data O ; tools/webgpu/less O                         # last
    out/test_south O                                              # every town whose it is, the wells, the harbours, and ships only where there is sea

The cover is that of 2021: the fields of the great pumps and the Cairo of today are in it. Lakes filled after 1939 (Nasser, Toshka, Tharthar and nine more) are taken out as a tile is read, by boxes: `data/world/newer_lakes.tsv`,
`World::decode`; the ground there lies as flat as the lake did. After a change of that table `out/squares` again. For that of 1939 the first line is needed again.

## Asia (24 December 2026)

The second chart: India to Japan, 60 N to Java, whose land is made and can be looked at, but where nobody marches yet (charts, seams and squares: PLAN-world.md, steps d).

    out/ww2 --chart asia --data DIR --shot FILE:LON:LAT:DISTANCE       # the chart alone: its land, borders, railways and names; no globe, no war. --owners 1938-07-01: of that day

**The plane.** One root square of 8,192 km with the same corner, levels and tile numbers as Europe's; Lambert's equal-area projection centred on 22 N 112 E, with 640 km added to x so that 63 E and 142.8 E both lie in it (`charts` in
`src/map/world.cpp`, `CHARTS` in `tools/map/chart.py`). Off by 4 % at Tokyo and Delhi, 7 % at Karachi. Not in it: New Guinea east of 142 E, Rabaul, the Marianas (Karachi and Port Moresby lie 8,320 km apart on this plane).

| File | Holds | Made by |
|---|---|---|
| `asia.map` | Form of `europe.map`. Heights every 64 m and cover every 32 m in the blocks that a ring of `data/world/chart_asia.tsv` touches, 256 m and 128 m elsewhere. Where no finer tile is stored `World::coarser` finds the next one and `World::finer` draws it out: a smooth curve through the heights, the cover's edges moved about by noise, so that the two kinds of block meet without a step | `chart.py` |
| `asia.areas` | Whose land each kilometre is, by the rows of `world.globe`'s list of areas: owners, cuts and occupied land stay those of `data/world`. Carries a checksum of that list; after `globe.py --again area` it must be made again, and the game says so | `chart_vectors.py --areas` |
| `asia.land` | Tints of the ground (dry, Russian earth, green), how fields lie, needles in the woods, by squares of 2 km; Europe's kinds still | `chart_vectors.py --look` |
| `asia.sky` | The weather of every day from 1937 to 1945, by squares of 256 km, form of `europe.sky`: the monsoon is in it | `weather.py --chart asia` |
| `asia.wet` | The flood of 1938 to 1947, by cells of 250 m | `chart_flood.py` |
| `asia.net`, `asia-gaps.lin` | Roads, small rivers, villages, bridges out of OpenStreetMap (ODbL), as `europe.net`; the great roads of the time (`data/world/roads.tsv`: 74 from the Burma Road to the Tokaido; `china_roads.tsv`: China's 71 motor roads of 1937) followed on today's and made main roads, those of the war with the quarter they were opened in; bridges over the great rivers only where `bridges_asia.tsv` has them. Elsewhere such a road ends on one bank and begins on the other, where today's bridge is: a ferry, which nothing draws | `osm`, `net` with `WW2_CHART=asia` |
| `asia.depth` | How deep the sea is, from ETOPO 2022 at a mile | `chart_vectors.py --depth` |
| `asia.vec`, `asia-odbl.vec` | Towns with their names of then and now; rivers and railways with a first and a last day. The second holds the 62 lines whose terms ask for sharing alike (ODbL) | `chart_vectors.py --lines` |

Heights over 5,200 m are pressed together (Everest is 6,039 m high here), because the map's numbers end at 6,053 m.

### Build it

`A` is `~/ww2-data/asia`, `S` is `~/ww2-data/src`; every line in the container (`tools/dev/run nice -n 19 python3 ...`), four threads. The first folder holds only lists: the lists of tiles of both Copernicus sets, ESA's grid, OpenHistoricalMap's railways by strips.
The sources themselves are never downloaded as files: each block reads what it needs from the cloud's files at the right overview, and keeps its own cut of them in `A/work/raw`. So a change to the rules of the past costs ten seconds a block and no net.

    tools/map/chart_past.py asia history towns woods reservoirs --src S --work A/work --out A/hist       # what tells 1937 from today; an hour, most of it the reservoirs
    tools/map/chart.py asia --work A/work --raw                                                          # the cuts, 40 minutes for the fine blocks
    tools/map/chart.py asia --work A/work --hist A/hist [--fine] [--place W,S,E,N]                       # the blocks; may be stopped and taken up again
    tools/map/chart.py asia --work A/work --out SET/asia.map --assemble
    tools/map/chart_flood.py asia --map SET/asia.map --out SET --work A/work
    tools/map/chart_vectors.py asia --src S --chart-src A/src --globe SET/world.globe --out SET            # after the flood: the river's line is its bed
    tools/map/chart_vectors.py ... --look ~/ww2-data/world/src/hilda1939_world.tif ; ... --depth ETOPO60.nc STEPS/land.npy ; tools/map/weather.py --chart asia ...
    tools/map/fetch.py A/src osm-asia                                       # 12 GB, can go after the next line
    A/net/osm A/net/eu 2 A/src/osm-asia/*.osm.pbf ; tools/map/drained.py A/hist/res A/net/drained.bin asia       # the programs: tools/map/tools.sh A/net
    WW2_CHART=asia A/net/net A/net/eu SET/asia.map SET/asia.vec EMPTY SET/asia.net 2 A/hist/towns39.tsv data/world/bridges_asia.tsv A/net/drained.bin

### How today becomes 1937

- **Woods and fields** (`data/world/past_asia.tsv`, `past` in `kernels.cpp`): a share of wood, and in Manchuria, Siam, Burma and Indochina of ploughland, for each province; today's is brought to it patch by patch, first in the plains and at the edges of woods.
  HILDA+, by which Europe goes back, is not used: in China it gives 1939 the woods of today (Fukien 82 %, Hunan 52 %), and Formosa it leaves out. The shares are ours after what the reconstructions of China's woods say; good for the look of a province, not for a single wood.
- **Towns** as circles sized by their people (`data/world/towns.tsv`: 626 rows from the censuses of the time, from memory; else Wikidata; else a share of today's), denser than in Europe: 210 people to the hectare in a town of 100,000. Of the houses in the country about two thirds go unless a village of GeoNames stands there.
- **Reservoirs** filled after 1937 are valleys again by the same rule as in Europe: Three Gorges, Sanmenxia, Danjiangkou, and those of the war itself (Supung 1943, Fengman 1942) as well.
- **Coasts** (`data/world/shores_asia.tsv`): what was won from the sea since, drawn by hand to a kilometre or two: Tokyo, Osaka, Kiangsu, Shanghai, Tientsin, the mouth of the Yellow River, Saemangeum, Singapore; the lakes Hachirogata and Lop Nor; Tungting and Poyang as large as about 1940 (4,350 and 5,050 km2: all ground in the ring below the level that gives this size); ponds of today that were salt marsh or mangrove.
- **The Yellow River** has two beds (`data/world/rivers_dated.tsv`): past Tsinan to the sea, and from 9 June 1938 to 15 March 1947 by the Kialu, the Ying and the Kwo into the Hwai. On a day between them `World::turnRivers` shows the old bed as sand, and over the fields
  the flood out of `asia.wet`: `chart_flood.py` lets the water find its bed down the ground of the map, near the lines of the table, and lays a shallow sheet over whatever is low on both sides, 10 to 50 km wide, 8,700 km2 of water and 15,800 km2 of marsh in summer (what is told: 30,000 to
  54,000 km2 touched in nine years), a third less from November to May. Villages stand out of it on their mounds; Kaifeng and the Japanese side stay dry.
  What it was, stands in `data/world/facts.tsv` (June 1938).
- **Railways**: OpenHistoricalMap's dated lines (81,000 km, good in Japan, Korea and Manchuria), and 187 lines of `data/world/rail.tsv` followed on Natural Earth's railways where it has none. Those that are on neither (the Burma-Siam railway, Hainan, Pakan Baroe) are drawn softly from place to place, good to ten kilometres.
- **Names**: `towns.tsv`, then `names.tsv`; Chinese towns in neither are spelled the Post Office's way by a rule (`post_office` in `chart_vectors.py`), Indonesian ones in Dutch spelling. The name of today goes along in the file for the pointer.

### Still not 1937, or not sure

- **Lakes**: Tungting and Poyang stand at high water all the year; in winter two thirds of them were meadow. Hungtze is as the dyke of 1953 holds it. Hupeh's many small lakes are fish ponds of today.
- **Fields**: only their share is of then, and only where the table says so; canals of today water Sinkiang, the Punjab and Rajputana (the great canals of the Punjab were there, Rajasthan's was not).
- **Coasts** outside the rings of `shores_asia.tsv`: harbours and airports of today stand in the water in many places.
- **Pinatubo's** valleys of ash of 1991 lie grey west of Clark Field.
- **Mountains over 5,200 m** are too low, see above; nobody fights there.
- **Roads** are as thick as today's in Johore, about Shanghai and in Java: what is quiet there goes as in Europe, but the tracks of today's estates and new villages stay.
- **China's motor roads** follow today's old national roads between the towns the lists name; where a dam or a tunnel moved one, it is today's line.
- **People of 1936 and 1939** in towns.tsv are censuses from memory; China's of 1939 are guesses in the middle of a war.
- **Railways** opened or closed by the armies in the war are few in the table; gauges are not drawn.

### What comes next: the look of the ground

Done on 24 December 2026: rows 1 to 3 and the first half of 9.

- **Fields** by `data/world/farming_asia.tsv`: land, paddy or dry, when the rice stands in water, what share of the blocks is paddy (ours, to be checked). `chart_vectors.py --look` puts it into `asia.land`: a byte
  with 128 set means Asia's farming (`map::Look`). The shader draws plots behind dykes, on slopes over 2 degrees steps along the contour, by four calendars: ploughed under water, planted, closed, ripe, cut
  (`riceOn`, `dryOn`, `terrace` in `shaders/fields.glsl`; `asian()` in `src/map/land.hpp` has the same numbers for the plants near the eye: change both). A plot under water mirrors the sky.
  Terraces are drawn, not dug: the ground under them is the smooth slope. To an army it is all "crop" still.
- **Woods** keep their leaves south of 24 to 31 N (`frame.sheet.w`), and grass there is brown in the dry months. Palms, bamboo, bananas, rain forest, teak and mango by the region's way of building: `data/map/plants_asia.tsv`, models of `tools/assets/build/tropics.py`.
- **Whose land**: `World::take` by whole areas, and `World::hold` by squares of 8 km for whoever stands on them.
- **Houses**: `tools/assets/build/farm_asia.py`, 37 of them, by `data/map/regions_asia.tsv`. Churches of today's map are left out but in the Philippines, European mills and castles everywhere.

What the shaders (`fields.glsl`, `terrain.frag`), `things.cpp` and the models need, most seen first. Look at them there: `--chart asia --shot F:LON:LAT:2000`.

| | What | Where to look | How it can be told from the data |
|---|---|---|---|
| 1 | **Paddy in the plain**: plots of 0.05 to 0.2 ha behind dykes 30 cm high, in blocks between ditches; no hedges. By month: brown stubble; flooded, a mirror with rows of young plants (4 to 6 weeks); deep green; yellow at harvest | Yangtze delta 120.9 31.0, Canton 113.2 22.9, Tonkin 106.2 20.6, Bangkok 100.4 14.3, Irrawaddy 95.5 16.9, Saga 130.3 33.2, Central Luzon 120.8 15.5 | Crop, slope under 2 degrees, south of the line Hwai - Tsinling (33 N in China), all Japan, Korea and Formosa in valleys, monsoon Asia; not Manchuria, the North China plain, the Deccan, the Punjab |
| 2 | **Terraces**: the same water in steps that follow the contour, 5 to 20 m wide, walls of earth or stone; from above lines like those of a map | Ifugao 121.1 16.9, Yünnan 102.8 23.1, Java 110.2 -7.4, Szechwan 105.5 30.4, Imphal's rim 94.1 25.6 | Crop on 4 to 25 degrees in the same lands. Lines of equal height in the shader: `fract(height / step)` with a step of 1 to 2 m |
| 3 | **Dry fields of the north**: long narrow strips (0.1 to 0.3 ha), no dykes, loess yellow; wheat in winter and spring, millet, kaoliang (3 m high from July to September: cover for a company), cotton | Shihkiachwang 114.8 37.9, Süchow 117.2 34.2, Mukden 123.2 41.9 | Crop north of that line |
| 4 | **Loess**: gullies cut 50 to 200 m deep into yellow terraces, no trees, cave houses in the walls | Yenan 109.5 36.6, Taiyuan 112.0 37.6 | Grass and crop, 34 to 40 N, 103 to 113 E, over 500 m; the gullies are lost at 64 m and want relief of the shader's own |
| 5 | **Jungle**: a closed roof 30 to 45 m high, uneven, grey green, no single crowns from 3 km up; no ground seen; a man sees 10 to 20 m | Malaya 102.4 4.6, Kohima 94.1 25.7, Hukawng 96.6 26.5, Leyte 124.7 10.9 | Tree, south of 24 N and under 1,500 m, in Burma and Siam to 27 N |
| 6 | **Bamboo and teak**: teak bare from January to April, bamboo in clumps along rivers and villages | Pegu Yoma 96.0 19.0, Tharrawaddy 95.9 17.8 | Tree between 95 and 101 E, 16 to 24 N, where the dry season is longer than five months |
| 7 | **Palms and rubber**: coconut in lines on the shore, areca by the houses, rubber in straight rows 6 m apart (a third of Malaya's west) | Klang 101.4 3.1, Johore 103.5 1.8, Batangas 121.0 13.9, Colombo 79.9 7.0 | Tree within 3 km of the sea and under 30 m; rubber: Malaya's west and south under 100 m |
| 8 | **Mangrove and nipa**: dark, in the tide's mud | Camau 104.9 8.8, the Irrawaddy's mouths 95.2 16.0, Sundarbans 89.2 21.9 | Tree or marsh within 2 km of the sea, under 3 m |
| 9 | **Villages**: in China's north walled squares of mud brick with one gate; in the Yangtze delta along canals, white with black tiles; in Japan thatch and tiles between hedges; Burma, Siam and Malaya houses on posts under trees | the places above | `regions.tsv` for Asia with models of its own: Japan, Korea, North China, Yangtze, South China, Tonkin, Siam and Burma, Malaya and the Indies, Philippines (nipa and Spanish stone), India's north, Bengal, the south, Tibet and Mongolia (tents) |
| 10 | **Towns**: walls with gates round every county town of China; Shanghai's Bund, Tokyo of wood (which is why it burned), Singapore's shop houses, Rangoon's pagoda | Sian 108.94 34.26, Nanking 118.79 32.05, Mukden 123.45 41.8 | `cores.tsv` for the hundred greatest; a wall as a landmark of its own |


### What comes next: for the squares

| | What | From |
|---|---|---|
| Class **jungle** | Movement a third of that in wood, no lorries off a road, sight 100 m for a company, aircraft see nothing, malaria: more sick than wounded | Tree by the rule of row 5 |
| Class **paddy** | Dry: as field. Flooded: as marsh for wheels and tracks, men on the dykes in single file | Crop by the rule of row 1; flooded by month and land: Japan and Korea June to August; Yangtze May to September; Canton and Tonkin March to October (two crops); Siam, Burma, Bengal June to November; Java November to April; Luzon June to November |
| Class **terraces** | As hills, and no way straight up | row 2 |
| **Monsoon by month** | Rain that stops war. Burma, Arakan, Assam: mid May to mid October (Cherrapunji 11 m a year, Imphal 1.5 m): roads of earth closed, aircraft half. Siam, Indochina, Luzon: June to October. Malaya's and Annam's east coast: November to January. South China and Yangtze: May to July (plum rain), typhoons July to October. Japan: mid June to mid July and September. North China and Manchuria: July and August, else dry; Manchuria's ground carries tanks from December to March. Java: November to April | 20th Century Reanalysis, months of 1937 to 1945 |
| | In mm a month, mean of 1937 to 1945 (`asia.sky` has every day): Rangoon 12 1 4 61 300 721 684 535 374 210 82 41; Imphal 13 18 85 178 347 459 449 410 324 113 29 8; Shanghai 49 58 91 82 102 197 128 131 82 69 67 52; Canton 35 36 52 64 168 257 279 239 173 67 39 42; Peiping 6 9 21 32 39 82 150 139 49 25 16 5; Manila 149 108 76 106 187 198 237 221 237 186 188 186; Batavia 315 241 228 181 143 111 89 98 100 138 162 326 | `weather.py --chart asia` prints it |
| **The great flood** | From June 1938 a strip of 20 to 60 km from Chengchow to the Hwai that divides the armies until 1944: no lorries, boats only | `rivers_dated.tsv`; `World::turnRivers` |
| **Rivers** | The Yangtze carries ships of 10,000 t to Hankow from May to October, gunboats to Ichang; the Irrawaddy steamers to Bhamo; the Brahmaputra all of Assam's goods. Bridges over the Yangtze: none before 1957 | |
| **Railways' gauges** | 1,524 mm in the Soviet Union and Mongolia, 1,435 in China, Manchuria and Korea, 1,067 in Japan, Formosa, Java and the Philippines, 1,000 in Shansi, Indochina, Siam, Burma, Malaya and Assam, 1,676 in India: where two meet everything is loaded by hand | `asia.vec`, `rail.tsv` |

## Sources

| Data | Source | Terms |
|---|---|---|
| Heights | Copernicus GLO-30, with GLO-90 where it has gaps (Armenia, Azerbaijan) | Free, with a set notice |
| Land cover | ESA WorldCover 2021 | CC BY 4.0 |
| Roads, rivers, bridges, churches, mills | OpenStreetMap, through Geofabrik, 20 December 2026 | ODbL |
| Railway tunnels | OpenStreetMap, through overpass-api.de, 24 December 2026 | ODbL |
| 1939 borders, railways, motorways | OpenHistoricalMap | CC0; 287 of 4,893 border lines CC BY 4.0; railways mixed, see the files above |
| Dams and reservoirs | Global Dam Watch 1.0 (Lehner et al. 2024) | CC BY 4.0 |
| Land use 1939 and 2019, kinds of forest | HILDA+ 1.0 (Winkler et al. 2020) | CC BY 4.0 |
| Built-up ground in 1975 | GHSL GHS-BUILT-S R2023A (European Commission) | Reuse with the source named (European Commission) |
| Weather 1939–1945 | Twentieth Century Reanalysis 3 (NOAA, CIRES, DOE) | Public domain; rain cut to 65 % by us, as the model rains too much |
| Peat | PEATMAP (Xu et al. 2018, University of Leeds) | CC BY 4.0 |
| People 1925–1950, great works of the Maginot line, airfields | Wikidata | CC0 |
| Names in use in 1939 (`names_1939.tsv`) | Wikidata's dated names; GeoNames; our own list | CC0; CC BY 4.0 |
| Places and their names in other languages | GeoNames | CC BY 4.0 |
| Seas, coarse rivers, cities, the railways of `rail-africa.lin` and `rail-missing.lin` | Natural Earth | Public domain |
| People of German towns, 17 May 1939 | Wirtschaft und Statistik 1940, Sonderbeilage 17, with 1940/2 and 1939/17-18 (statistischebibliothek.de) | Figures, free |
| People of Soviet towns, 17 January 1939 | demoscope.ru, rus_pop_39_3; Narodnoe khozyaistvo SSSR v 1970 g. (istmat.org) | Figures, free |
| Depths of the sea | GEBCO_2020 grid, through NOAA CoastWatch's ERDDAP server | Public domain; asks to be named |
| Warsaw's streets that are gone (`tools/map/plans/warsaw.txt`) | Pharus-Plan Warschau, about 1914, Bibliothèque nationale de France btv1b53032725j | Public domain; `streets_1939.tsv` made from it is ODbL, because it was fitted to OpenStreetMap |

The notices and credits must appear in the game before anyone else gets a copy. Not done yet.

**Sharing alike.** ODbL asks that a database made from OpenStreetMap be offered under the ODbL. So everything that comes from it is
in `europe.net` alone, and nothing from it goes into the other files: the size of towns in `europe.map`, for one, comes from GeoNames, not
from OpenStreetMap's places. Railways with share-alike terms have their own two files for the same reason.

## map44, all but the roads (22 December 2026)

Why a new set: some 2,400 towns had a wrong number of people in 1939 and so the wrong size (Kiel and Hannover half, Dmitrov four times); rivers' lines run on into the sea; railways dip to
the water at bridges; motorways do not know when they were opened. What was called map42 was never finished; its `europe.map` is gone, map44 takes its place.

On fpga, under `~/ww2-data`:

- `map44/`: done are `europe.map` (heights and land cover, 16.93 GB), `europe.vec`, `names-1936.tsv`, `rail-*.lin`; `europe.areas`, `.land`, `.sky`, `.depth`, `font.bin` are those of map43.
  **Missing until the road run: `europe.net`, `rail-gaps.lin`; then `europe.squares`, `europe.sea`.**
- `hist44/`: `towns39.tsv`, `villages.npy`, `motorways.txt` with the quarters, `drained.bin`: what net needs. `some.py` makes only the blocks anew whose towns have changed, `all.sh` that and `europe.map`.
- `work44/`: the finished blocks, most of them hard links to `work42b/`. Never write into one: delete the link first, as `some.py` does.
- `map-src44/`: the programs and tables as they were for this set, so that nobody's edits reach into a run.

The run is started by `hist44/night.sh` at 04:30 UTC on 23 December (23:30 at bryan-cc) if the load is at most 10 and 18 GB of disk and 20 GB of memory are free; it gives up at 07:00 UTC.
`log/night44.log` says `ended with 0` when all is well, `log/net44.log` has the road program's own words. By hand: `tools/dev/run bash tools/map/net44.sh`, 25 to 45 minutes. After it, in this tree:

    tools/dev/run out/squares --data /home/bryan/ww2-data/map44      # europe.squares and europe.sea; again after every change of data/map/cores*.tsv, shores_1939.tsv or streets_1939.tsv
    echo map44 > tools/dev/map; tools/dev/check
    rsync -a fpga:ww2-data/map44/ ~/ww2-map44/                       # bryan-cc; everything but the net, rail-gaps, squares and sea is there already

and the same to bryan-ld. `~/ww2-map44-look` on bryan-cc is map44 with the roads of map43, for looking only. When map44 is proven, `work42b/` and `map42/` can go; `work44/` is what `europe.map` can be put together from.

## Railways: map45, and what the campaign makes of them (23 December 2026)

`map45` is map44 with `rail-missing.lin`, and `europe.squares` and `europe.sea` made anew because the map's sum is another. Everything else is a hard link to map44: never write into those files.
Of the folder on fpga only these three are new; on another machine `cp -al ww2-map44 ww2-map45`, delete `europe.squares` and `europe.sea` there, and fetch the three.

**On the squares** (`layRails()` in `src/campaign/ground.cpp`): the net is one of land squares. A line that runs through a square with more than 70 % of water is carried to the land square next to it by way
of land of the same country, or along the line itself; where a spit lies before a lagoon, round it over squares that touch by land. Two shores are joined only where the map draws a line from one to the
other, and `vectors.py`, `rail_africa.py` and `rail_missing.py` draw no ferries. `out/test_rail` looks at fourteen waters (Messina, the Great Belt, the Bosporus, the Sound, Kerch, the Channel, ...), at pairs of
towns that must hang together, and at every town of over 100,000 people; `--nets` lists the nets of every country, and says why each exception is one.
**Ferries that carried trains are left out**: Messina, the Great Belt, Sassnitz - Trelleborg, Warnemünde - Gedser, Copenhagen - Malmö, Krasnovodsk - Baku, Dover - Dunkirk (1936). A division for Zealand or Sicily gets off at the
harbour. In the game each would be a link with a capacity of its own that a ship can close; not begun.

**The holes of the source.** OpenHistoricalMap has hardly anything dated in the middle and south of Spain, in the Massif Central, Burgundy, the Franche-Comté, the Palatinate and the Rhine gorge.
`data/map/rail_missing.tsv` names 123 lines by their towns; where a dated line runs within 3 km it is kept, else Natural Earth's is taken. Doubts: the years are from general knowledge but for
the few with a source, all of them well before 1936; the course is Natural Earth's of the late twentieth century, good to a kilometre, so a curve or a by-pass may be of later. The lines have no
bed, no bridges and no level crossings yet: those are in `europe.net`, and need the road run (25 to 45 minutes) with this file in the folder. Until then they are lines on the map and on the ground.
Left out because they came later: all high-speed lines; Madrid - Aranda - Burgos (1968), Zamora - Ourense - Santiago (1957-58), Ferrol - Gijón (1972), Cuenca - Utiel (1947), Santiago - La Coruña (1943);
Kazan - Ulyanovsk - Syzran - Saratov - Stalingrad (1942), Astrakhan - Kizlyar (1942), Adler - Sukhumi - Ochamchire (after 1938), Guryev - Kandagach (building from 1936 on; no source found for its opening), Kerch - Krymskaya and Kherson - Dzhankoi (1944);
Belgrade - Bar, Banja Luka - Doboj, Knin - Bihać, Niš - Priština; Bucharest - Roşiori - Craiova; Sofia - Karlovo - Burgas; Warsaw's trunk line to the south, Skierniewice - Łuków; Seinäjoki - Tampere direct; Grong - Bodø;
Narlı - Gaziantep (its station is of the 1950s), Erzincan - Erzurum (October 1939), Elazığ - Van; Albania's (1947); all of Iran's but Tabriz - Julfa.
**What it did to the war** (23 December 2026; `before` is map44 with the lines cut at the shore, `after` this map and code; the same seeds, nobody a player):

| | before | after |
|---|---|---|
| 8 wars of 63 days: first Germans before Warsaw, day | 7.6 | 7.6 |
| Warsaw taken, day (single wars) | 25.9 (22.8 to 29.0) | 25.0 (17.2 to 27.9) |
| Poland's end, day | 31.0 | 30.9 |
| Poland's dead and wounded; prisoners | 217,600; 604,100 | 212,700; 612,200 |
| Germany's dead and wounded | 51,800 | 58,600 |
| France's dead and wounded | 4,200 | 9,800 |
| Divisions gone by rail, Germany; France; Poland | 54; 39; 5 | 59; 47; 5 |
| Trains for them, Germany; France; Poland | 4,017; 3,098; 365 | 4,404; 3,762; 365 |
| Division-days short of supply, Poland; France; Germany | 258; 33; 12 | 253; 0; 12 |
| 6 wars of 160 days in which five German armies are ordered into France on day 40: French dead and wounded; prisoners | 29,300; 58,800 | 46,300; 42,500 |
| the same: Germans dead and wounded; squares of France they hold | 79,100; 3,630 | 103,000; 1,590 |
| 16 wars of 120 days: wars with a great battle in the west by December (over 40,000 French lost) | 1 | 5 |

Poland is the same war. **The west is not, and is out of its historical range oftener than before:** France and Germany lost some thousands of men each on the Saar in the autumn of 1939, here in 5 of 16 wars 45,000 to 240,000 French, prisoners included.
The Saar and the Palatinate had no railway on the old map. Now both sides are supplied there, the French stay in Saarbrücken, and the German 1st Army strikes back at it week after week. The railways were right; what was wrong was
that nobody in the west held back. **Mended the same night:** docs/campaign.md, "A quiet front", has the wars after it.

**Known to be wrong still:** a line that runs in its own country along the border, through squares of which the neighbour has more, is cut in peace: Vigo - Orense along the Miño (Vigo has a net of 18 squares), Lörrach by Basel. (Tried: to give each kilometre to the country that owns it, as at the shore. The border is known to a kilometre only and jumps across such a river, so the line fell to pieces. It would have to be decided for each line as a whole.) And
the southern net of Bosnia's narrow gauge about Trebinje (55 squares) hangs on nothing in Yugoslavia. Every gauge counts as the same: a train goes through from Paris to Madrid and from Warsaw to Moscow where it may cross at all.
The dates are those of 1 September 1939 for every start: the Storstrøm bridge (1937) and the Oddesund bridge (1938) stand in January 1936 too.

## What the map lacks where France, Britain, the Soviet Union, Italy and Spain are played

Looked at on 22 December 2026, on map43 and on map44 with map43's roads. Worst first.

| | Where | What is wrong | Mended by |
|---|---|---|---|
| 1 | Chatham, Scapa Flow, Pola, Marseille, Genoa, Barcelona | No quays or dockyard: the basins are there as water, with houses beside them. At Barcelona, Marseille and Genoa also those dug after the war. Portsmouth, Plymouth, Rosyth, Toulon, Brest, Taranto, La Spezia, Kronstadt, Sevastopol, Cartagena and El Ferrol are done with map44, along the water of 2021 and from general knowledge; no plan was measured | A box and a few lines each in `tools/map/harbours_west.py`, half an hour a port |
| 2 | Every town | Up to map43 a wrong number of people: Toulon, Portsmouth, Genoa, Trieste, Valencia, Liverpool, Sheffield far too small, Bristol, Málaga, Bilbao and Toulouse far too large, dormitory towns of today round Madrid with 45,000 people instead of 1,000 | map44 |
| 3 | London south of the river, the north of Madrid, all suburbs | Looked like meadow from above 2 km, because only the inner city had roofs from afar | Mended with this version (`suburb()` in `shaders/city.glsl`) |
| 4 | London, Paris, Moscow, Madrid, Milan, Barcelona, Rome, Leningrad | Streets of today. The inner city is one ellipse, or a few; the shape is ours. Moscow's boulevards and Kremlin, Milan's cathedral, the Eiffel Tower, St Paul's, the Winter Palace are missing: the buildings known by name all stand in Poland or Danzig | Old plans for the quarters (`cores.tsv`), models for the buildings |
| 5 | Maginot line | All 108 works of the two lines have their place and their blocks one by one (`data/map/ouvrages.tsv`, 628 blocks, 1,655 pieces of rails and wire; which block stands where is a rule of ours). They are seen as soon as the pack has the ten models of MODELS5.md; until then the bunkers between them are all there is. No casemates of the Rhine by name | a-build |
| 6 | Alpine line and Alpine Wall, Mareth, Bizerta | The Alps are two lines with one to two works to the kilometre; Africa is not on the map | Places of the great works |
| 7 | British coast | No forts, batteries, radar masts (Chain Home 1937 to 1939), no stop lines of 1940; Dover's castle and harbour forts missing | Table and one model for the masts |
| 8 | Works | France 10, Britain 9, the Soviet Union 15, Italy 30, Spain 22, Germany 92. Britain has no pits, ore or steel but Sheffield, France no pits of Lorraine and Saint-Étienne, the Soviet Union no Moscow aircraft works, Magnitogorsk lies off the map | nation's `works.tsv`, from the shares by region in data/countries |
| 9 | Spain | No bridges, forts or trenches of the civil war, no Iron Ring of Bilbao, no front of 1936 | With campaign: only if the war there is fought by companies |
| 10 | Canals and lakes made by dams | Not looked at: the Moscow canal (1937), the White Sea canal (1933), the Dnieper dam at Zaporozhye, French and Spanish dams, each against both starts | Looking |

## Still not 1939, or not sure

- **Roads** that are later but show no sign of it stay; a few old ones go with their by-pass. Nobody has checked them against
  period maps road by road. Bridges over other rivers than the Vistula and the Rhine are today's, less those of the roads that went.
- **Surfaces, widths, avenues** are rules, not records.
- **Woods** by region follow a reconstruction that is weakest before 1960. Clearings and single woods may be wrong anywhere.
- **Towns** are circles filled with today's streets. Quarters destroyed in the war and rebuilt have their new streets, but for Warsaw's northern quarter and the centre west of Marszałkowska,
  which follow a plan of about 1914; streets laid out there between the wars are missing. How each block was built is invented.
- **Fortifications** are drawn from general knowledge to the accuracy given in the file; the bunkers along them are placed by a rule.
- **Airfields**: the hand-written ones are to about 1 km. Those from Wikidata may have been small in 1939, and carry today's names.
- **Names** follow the country that held the place, unless `tools/map/names_1939.tsv` has the name of 1939 (4,759 places by GeoNames id,
  each with its source and how sure it is) or `names_1939.json` does. `check_names.py` lists places that still show a modern name.
- **Tczew**: both bridges have their true place and, to some 20 m, their length of 1,030 m; ten equal spans are a guess.
- **Water**: only the harbours in the table have their basins as they were. Danzig's outer port of the 1970s and Wilhelmshaven's fourth entrance of 1942 are still there.
- **Drained valleys that fall the wrong way** (found on 24 December 2026): the dam database gives no place for 3,780 of 4,003 dams of Europe in the columns `reservoirs.py` read, and it took 0 E 0 N for them: the valley's floor falls towards the
  south-west, wherever the dam is. Right by luck for Rybinsk, Kuibyshev, Kiev and Kakhovka; at Kremenchug the Dnieper's floor lies at 58 m at the head of the lake and at 70 m by the dam. `reservoirs.py` reads the right columns now (Asia is made with them);
  Europe's map has it until its blocks are made again.
- **Drained valleys** have an invented pattern of meadow, wood and marsh, and the river follows a middle line, in long straight pieces on the Volga and the Dnieper.
- **Canals and canalised rivers** (the Rhine side canal, the Volga–Don canal) are today's.
