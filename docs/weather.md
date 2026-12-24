# The weather the armies feel

The days are real (`src/map/weather.hpp`: a reanalysis of 1939 to 1945). Two weeks of a war are as they were, then the seed draws weeks of the same season from those years, so nobody plans by hindsight. This page is about what the campaign makes of them: `src/campaign/sky.cpp`.

**Once a day** `Campaign::weather()` makes whole numbers for every square of 8 km: mud (per cent), frost, snow and ice (cm), night and noon (degrees), and the pace of foot, ski, horse, wheels and tracks over the roads that are there, per cent of dry ground (`Soil`). They come from
`map::Weather::whole(day)`, integers for squares of 256 km, laid between the middles of the squares in integers. Nothing of it is saved but part 29: how many days are history's, whom the cold took, what each army last said of the ground. The seed and the date give the rest: the same on every machine, on any thread, after loading and in the browser.
A war without part 29 has the sky of its seed from the day it is opened. The map, the battles and the sea now have the same weather as the armies; before, the map had seed 1 in every war and the sea a third one.

| Table | Holds | Made by |
|---|---|---|
| `data/campaign/weather.tsv` | every number of these rules, each with its source or marked as ours | hand |
| `data/campaign/winter.tsv` | how each country's army is dressed, its skis and engines, by date | hand |
| `data/campaign/climate.tsv` | what is usual: means of seven years by square of 256 km and half month | `out/test_sky climate FILE` |
| `data/map/roads_1939.sq` | kilometres of made and of earth road in each square, from the map's own net; `europe.roads` beside the map goes before it | `out/test_sky roads FILE`, a minute |
| `data/campaign/roads.tsv` | how many roads each country had: the net runs where today's does, so its sums are brought to those of 1939 | hand |

A file of roads is read by place: another map with another corner uses it as far as it goes, and a square it does not have gets what is usual with such roads (`Ground::road`). Without `europe.sky` the seasons are as usual and low cloud comes by the seed; without `climate.tsv` there is no weather at all, as before.
Sand, heat and dust have their place in `Soil` and `weather.tsv`; the squares of the desert are the south's (`Ground::desert`), marked "desert:" in the code.

## What it does

- **Marching** (`cost()` in move.cpp). The hours to the next square are divided by the pace there. Mud stops lorries first, tracks later, horses and men last, and an earth road before a made one. So a Panzer division falls behind the infantry in October. Skis count by the share of the men who have them. Orders, arrival times and the staffs' choice of a way all use the same sum.
- **Frozen ground and ice.** Marsh frozen 25 cm deep is ground like any other. A river is no obstacle where its ice bears the heaviest thing a division has to bring over: 2 t for one on foot, 5 t for one on lorries, 12 t for tanks; thickness squared times 12 kg, 60 per cent of the thickness on a great river. Large lakes and the sea (Ladoga, the Gulf of Finland) are still water on the campaign's squares: nobody crosses them.
- **Supply by road** (`supplies()`). A kilometre counts as many times more as lorries and carts are slower.
- **One road, many divisions** (`carried()`). Everybody's supply goes back along the same way to the railway. What the squares on it carry in a day (`roadTons()`: 1,500 t for a made road, 350 t for an earth road, less by mud and snow) is shared by all who want it. In the west nobody notices; in a forest of Karelia the second division starves the first.
- **Digging.** Frozen ground halves the day's work, ground like stone quarters it, and trenches run full in deep mud. This holds for divisions, for field works on quiet fronts and for every month; `frost()` in quiet.cpp is gone.

## What the player sees

- **The forecast** beside the weeks under the clock: the ground where he looks, and three days. Right four times in five for tomorrow, every other time for the third day. A wrong one is the right weather a day or two early or late.
- **The ground view** (button "Ground", F5): firm, soft, mud, frozen, snow, with a key. Mud is hatched as well.
- **An attack's slip** says what the ground does to those who go ("Deep mud: infantry marches at half its pace, lorries at a quarter of their pace"), and under "More" what waiting would bring ("Firmer ground is usual from early December").
- **The army says it once** when deep mud or snow begins, when mud has frozen and when the roads have dried, all that say the same in one sentence of the war diary.

## Tried

`out/test_sky` (half a minute): the numbers against what is known of those years, saving and loading, a war without the table of days, and what an hour costs. `tools/dev/weather-test.txt`: pictures of October, December, March and July; its command `sky 1941-10-22` lays the sky of another day over the war as it stands.

**A war without anybody playing changes by this**, on purpose: nobody marches, feeds or digs in January as in June any more. `WW2_NO_WEATHER=1` gives the old war, for comparisons.
