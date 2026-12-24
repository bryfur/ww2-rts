# Who owns what

The game is built in areas that can be worked on at the same time. Each area owns its folders. Changing a file that
belongs to another area, or a shared one, is allowed only when nothing else works; keep it to a few lines and say so in
the commit message.

| Area | Owns | Makes |
|---|---|---|
| units | `src/units/`, `shaders/units_*` | Companies on the map: counters from high up, every man and vehicle up close |
| ui | `src/ui/` | Time controls, selection, orders, panels, plans drawn on the map |
| combat | `src/sim/`, `src/scenario/` | The battle rules, the command AI, Mokra, battle tests |
| campaign | `src/campaign/` | The whole theatre: divisions, fronts, supply, the timeline, ownership |
| nation | `src/nation/`, `data/nation/` | Germany's war economy |
| strategy | `src/command/`, `data/command/`, `src/campaign/supreme.cpp` | The supreme command of every country: one plan, one task for each division (docs/campaign.md) |
| peace | `src/peace/`, `data/peace/`, `src/campaign/treaty.cpp occupied.cpp help.cpp`, `src/ui/table.cpp` | How wars end, what comes after, help without war: docs/peace.md |
| prewar | `src/states/`, `data/states/`, `docs/prewar.md` | Governments that decide, for every start; the start of 1936 |
| research | `src/research/`, `data/research/`, `src/campaign/lab.cpp`, `src/ui/research.cpp`, `docs/research.md` | What laboratories develop, and how armies learn to fight |
| arsenal | `src/arsenal/`, `data/arsenal/`, `tools/arsenal/`, `src/campaign/arsenal.cpp`, `src/campaign/yards.cpp`, `src/ui/arsenal.cpp`, `src/ui/yards.cpp`, `src/ui/blueprint.*`, `docs/arsenal.md` | Tanks, aircraft and ships of one's own, and the yards |
| intelligence | `src/campaign/{intel,belief,service}.cpp`, `intelligence.hpp`, `data/intelligence/`, `src/ui/intelligence.cpp`, `docs/intelligence.md` | What each country believes of the others, and who tells it |
| commanders | `src/campaign/people.*`, `src/ui/people.cpp`, `data/oob/commanders*.tsv`, `characters*.tsv`, `ranks.tsv`, `purged.tsv`, `docs/commanders.md` | Who leads what, how, and what becomes of him |
| oob | `data/oob/`, `tools/oob/` | Orders of battle for September 1939, with sources |
| map | `src/map/`, `tools/map/`, `docs/map.md`, the terrain and tree shaders | Roads, bridges, putting the land back to 1939 |
| sound | `src/sound/`, `tools/sound/`, `data/sound/` | Battle and ambient sound |
| shared | `src/app/`, `src/render/`, `CMakeLists.txt`, `tools/dev/`, `docs/design.md` | The integrator |

## Rules

- `src/sim/`, `src/nation/`, `src/states/`, `src/command/`, `src/research/`, `src/arsenal/` and the core of `src/campaign/` know nothing of graphics, files or clocks. Same input, same
  seed: same result, on any number of threads. Stored state is integers.
- New source files are found by folder; nobody edits `CMakeLists.txt` for that. `src/<area>/main_<name>.cpp` becomes the
  program `out/<name>`; `src/<area>/test_<name>.cpp` becomes `out/test_<name>`, which returns 0 when all is well.
- On screen, an area is one `app::Layer` (`src/app/game.hpp`). Layers talk through `Game`, never to each other.
- Numbers from history carry a source. Numbers we made up are called that, in the file, next to the number.
- Speed is not a priority yet; how it looks and whether it is right are.

## Shared data

Text files, UTF-8, tab-separated, first line is the column names, `#` starts a comment line, empty means unknown.
Positions are longitude and latitude in degrees. Dates are `YYYY-MM-DD`.

`data/oob/division_types.tsv`: `type nation name men horses trucks tanks guns at_guns battalions speed_km_day motorised armoured source`
`data/oob/units.tsv`: `id parent nation level type name commander lat lon strength_pct available source confidence`

- `level`: `front`, `corps`, `division`, `brigade`, `army`, `army_group`. `parent` is the `id` above it, empty at the top.
- `nation`: the country name used on the map (`src/map` country list): `Germany`, `Poland`, `Soviet Union`, `France`, ...
- `strength_pct`: of the type's establishment. `available`: the date it can fight; before that it is mobilising.
- `confidence`: `high` (a named source says so), `medium` (inferred from one), `low` (placed by us).

`data/oob/timeline.tsv`: `date nation event condition fallback source`

`data/nation/*.tsv` belongs to the nation area, which documents its own columns.
