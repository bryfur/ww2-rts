# Physics: what follows from the battle, and what changes it

The battle decides who is hit, when and where. Physics shows how that came about (A), and works out some things the battle asks about (B).
Code: `src/physics/`, a library that knows the battle and the map but not the graphics card; whoever draws asks it.

## A. Picture only

Everything is worked out from the battle's state, the place and the time since something happened, never from the last frame: pause, replay and
another machine show the same, and no state hash can change. Whoever comes later sees the same as whoever watched, ruins and
craters too: they follow from the record below. Only what vehicles have pressed flat, fences for the most part, is remembered by the picture alone.

**The record of shelled ground.** A battle counts the shells that fall in each cell of 64 m, in four kinds, and the minute in which houses there caught fire
(`sim::Battle::torn`); when it is over the war adds them to its own (`Campaign::shelled`), and where the theatre's rules decide, an hour's shells are laid there
by `Campaign::bombard`. Both are saved and hashed and decide nothing. `physics::strikesOf` says where in its cell the n-th shell of a kind came down, from cell, kind and
number alone. The picture's shells go exactly there (`units::Field::mark`), their harm is done when they land, and all others are done at once and in silence
(`layer/breaking.cpp`). Poland by companies, 33 days: 685,000 cells, 3.2 MB in the file.

| # | What | How | Seam |
|---|---|---|---|
| 1 | Shells and bullets | Paths with drag, worked out once for every gun and range: real flight times, arcs, angle of fall. The shot that knocks out a tank arrives at that tank in the second it burns | `sound::fire` takes its flight times here, so that eye and ear agree; `units::Fire` draws |
| 2 | Vehicles on the ground | They stand on the ground as it is drawn, by their tracks or wheels; springs, braking and recoil are answers to what happened in the last two seconds; wheels steer, trailers follow the hitch; slower in mud | `units::Field::at` says where, `physics::Ride` how it stands; `render::Models::Instance` gets `pitch`, `steer` |
| 3 | What breaks | Houses lose roof and walls by what hit them, then stand as `holed` or `ruined` models; which way a tree falls is its own affair, so that the order of shells does not matter; fences are driven flat; pieces fly by one formula each and lie still | `map::Thing::state`, set by a list of damage that `Terrain` applies when a tile is loaded; models from a-build |
| 4 | Earth | Three sheets of height differences round the camera, 0.25, 1 and 4 m from value to value: craters now, trenches and ruts to come, with bare earth and water. Land, men and vehicles all stand on it | `Terrain::earth.set(owner, digs)`; `Terrain::groundAt` adds it; `terrain_dug.vert` draws the squares of the mesh that have holes in 4 x 4 to 32 x 32 pieces |
| 5 | Smoke and fire | Puffs drift by the weather's wind, stronger higher up; heavy smoke runs downhill and lies; fire spreads by thatch, wind and rain | `units::Fire`; `map::Sky` |
| 6 | Men | Thrown away from the burst, sliding by the slope, into the falls of a-men | `units::Field::casualties` |

## B. Part of the battle (with combat; deterministic, whole numbers, saved, hashed, only `src/maths`)

| # | What | State |
|---|---|---|
| 1 | Sight and fire blocked by hills, houses, woods as they stand | nothing new: finer `Ground` |
| 2 | Shelled ground: craters as cover, houses and woods gone | the record is there, `Battle::torn`; what it does to cover is not agreed |
| 3 | Bridges by load | `map::World`'s bridge states |
| 4 | Going: engine power and ground pressure against slope, mud, snow | none; a table by vehicle |
| 5 | Fires that drive men out | heat in the smokes that are there already |

State on 22 December 2026: A1, A2 and A3 are in the game, the record of shelled ground, and of A4 the craters; A5 and A6 are not begun. B4 is written and tested (`going.*`) and waits for combat.
How it is built: `flight` (paths, tosses), `ride` and `drive` (standing, springs, hooks, ways), `harm` (what breaks), `mark` (where the shells of the record fell), `earth` (the sheets of dug ground), `layer/` (the only part that draws),
`src/units/rides.*` (what it needs of a model) and `src/units/verdict.cpp` (which shot hit which machine). To look at it:
`--view Pz2/circle=9/drive=3,GermanTruck/circle=11/tow=Pak36`; `WW2_SHELL=LON:LAT:RADIUS:SHELLS:KILOGRAMS` shells a place once somebody looks closely; `WW2_WHOLE=1`
leaves everything whole; in scripts `look kill` goes where the next machine is about to be hit. What vehicles pressed flat is saved with the war, by its place on the map; what
another map no longer has there is forgotten.

Known gaps: men, houses and roads do not know of ruins yet (a ruin is still a house to walk round, a felled tree still a trunk at its foot); fires do not spread by themselves; bridges do not fall to shells.

Order: B4, B2, B3, B1, B5, each only when combat has agreed, with its cost for a battle and what it does to the marks of Mokra.

## Budget for a frame

| | RTX 5090 | bryan-cc (Vega) | Cheaper level there |
|---|---|---|---|
| Processor, all of A | 0.5 ms | 1 ms | springs only within 400 m, ground fit within 1.5 km |
| Shells in flight | 0.05 ms | 0.2 ms | only guns; tracers one in five |
| Pieces of debris | 4,000 | 600 | near ones only, none after 6 s |
| Earth sheets | 3 x 1024² | 3 x 512² | no holes in the mesh beyond 320 m instead of 560 |
| Smoke | as today | as today | fewer, larger puffs |

On WebGPU all of it works: no compute, no stage beyond vertex and fragment, at most 8 buffers and 16 textures in a shader. The earth sheet is one more
texture in the land's set (two in fact: 11 of 16 are taken).

## Checks

`out/test_physics`: a shell arrives when and where the battle says; its path clears the muzzle and ends on the ground; flight times against firing
tables; nobody passes through a wall or another vehicle; same state, same picture; no hash changes from A. `out/ww2 --bench` for time; films for looks.
