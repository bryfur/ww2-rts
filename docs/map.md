# The map

All of Europe, 25°W–60°E and 34°N–72°N, on one flat equal-area projection (Lambert, centred on 52°N 20°E).

## Files the game reads

| File | Holds | Made by |
|---|---|---|
| `europe.map` | Heights every 32 m and land cover every 16 m, with coarser copies up to the whole continent | `tools/map/build.py` |
| `europe.vec` | 1939 borders and ownership, railways, rivers, 65,801 places, country labels | `tools/map/vectors.py` |
| `font.bin` | The letters those names need | `tools/map/font.py` |

`europe8.map` is a draft at 128 m. The game uses it only when `europe.map` is missing.

## How it works

- The land is a tree of square tiles, 256 cells a side. Level 0 is 8,192 km across; level 10, the finest stored, is 8 km.
- Levels 11 to 14 (down to 2 m cells) are made while the game runs: smooth interpolation, small relief, wandering edges
  between land types. They always come out the same for the same place.
- Lines are stored as lines, and drawn into each tile as distances when it loads. So they follow the ground and stay
  sharp at any height. Front lines can use the same method.
- Trees and houses come with level 13 tiles. Fields are drawn by the shader. **Fields, single trees and house positions
  are invented**; woods, towns, water and farmland are where the land cover says.
- Heights in the source include treetops and roofs. `build.py` estimates how high those stand, locally, and removes them.

## Build it

On the build host, about 90 GB of downloads. Each step continues where it stopped.

    tools/map/fetch.py ~/ww2-data/src
    tools/dev/run python3 tools/map/corrections.py ~/ww2-data/src
    tools/dev/run python3 tools/map/build.py --src ~/ww2-data/src --work ~/ww2-data/work10 --out ~/ww2-data/out/europe.map
    tools/dev/run python3 tools/map/vectors.py --src ~/ww2-data/src --out ~/ww2-data/out/europe.vec
    tools/dev/run python3 tools/map/font.py ~/ww2-data/out/europe.vec ~/ww2-data/out/font.bin

`tools/map/preview.py` draws `europe.vec` as a picture for checking.

## Sources

| Data | Source | Terms |
|---|---|---|
| Heights | Copernicus GLO-30, with GLO-90 where it has gaps (Armenia, Azerbaijan) | Free, with a set notice |
| Land cover | ESA WorldCover 2021 | CC BY 4.0 |
| 1939 borders | OpenHistoricalMap | CC0; 287 of 4,893 lines are CC BY 4.0 |
| 1939 railways | OpenHistoricalMap | Mixed, see below |
| Rivers, seas, cities | Natural Earth | Public domain |
| Towns and their names in other languages | GeoNames | CC BY 4.0 |

The notices and credits must appear in the game before anyone else gets a copy. Not done yet.

**Railway licences.** Of about 116,000 rail lines downloaded (all dates), some 80 % have no tag, which means CC0. Others:
15,946 are ODbL, about 3,800 need only a credit, and about 320 are CC BY-SA. All of these allow a game that is sold, but ODbL and
CC BY-SA have share-alike terms: we would have to offer the rail data itself under the same licence. That is easier if
rail is a file of its own, so split it out of `europe.vec` before any release.

## Not 1939 yet

- **Towns** are as big as in 2021.
- **Reservoirs** built later are still water: the Volga chain, Kakhovka, Kremenchuk, Tsimlyansk and many smaller ones.
  Only the Dutch polders drained from 1942 have been put back under water.
- **Woods** are today's. Poland in particular had less forest in 1939.
- **Roads** are missing.
- **Names** follow the country that held the place, with a list of fixes in `tools/map/names_1939.json`. Small towns
  have not been checked one by one.
- **Populations**, used only to decide which names show first, are modern.
