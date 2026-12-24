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
**The desert** (`Ground::desert`) has no mud, frost or snow here, but its own night and noon for what heat and cold will do. What its roads carry is `Ground::lorries`; `supplies()` shares that by the ton, and `carried()` leaves everybody there alone, so nothing is counted twice. Heat and dust themselves are not in yet.

## What it does

- **Marching** (`cost()` in move.cpp). The hours to the next square are divided by the pace there. Mud stops lorries first, tracks later, horses and men last, and an earth road before a made one. So a Panzer division falls behind the infantry in October. Skis count by the share of the men who have them. Orders, arrival times and the staffs' choice of a way all use the same sum.
- **Frozen ground and ice.** Marsh frozen 25 cm deep is ground like any other. A river is no obstacle where its ice bears the heaviest thing a division has to bring over: 2 t for one on foot, 5 t for one on lorries, 12 t for tanks; thickness squared times 12 kg, 60 per cent of the thickness on a great river. Large lakes and the sea (Ladoga, the Gulf of Finland) are still water on the campaign's squares: nobody crosses them.
- **Supply by road** (`supplies()`). A kilometre counts as many times more as lorries and carts are slower.
- **One road, many divisions** (`carried()`). Everybody's supply goes back along the same way to the railway. What the squares on it carry in a day (`roadTons()`: 1,500 t for a made road, 350 t for an earth road, less by mud and snow) is shared by all who want it. In the west nobody notices; in a forest of Karelia the second division starves the first.
- **Digging.** Frozen ground halves the day's work, ground like stone quarters it, and trenches run full in deep mud. This holds for divisions, for field works on quiet fronts and for every month; `frost()` in quiet.cpp is gone.

- **Battle** (combat.cpp, and the odds in `drill()`). It is dark when the sun is down there, not from eight to five: a December day before Leningrad has six hours for a fight. Tanks that stick across country do not fight. Of a division that attacks into a wood with fewer than 25 km of road in the square, only as many come to fight as get through the snow or mud under the trees (`room()`): the head of the column on foot, nearly all of it on skis. This holds for who attacks; who stands and defends is where he is. Men in the open longer lose more. A frozen river costs the attacker nothing if its ice bears him.
- **Company battles** have the daylight of their day and place, and dive bombers only under a sky that lets them fly.
- **Cold** (`cold()`, each morning). For each degree of the night below what the men are dressed for, 200 in a million of those in the open are lost to frostbite, half as many of those who are well dug in, 15 per cent of that behind the front, fewer in a town, more where bread is short; it also wears a division like some hours of battle, and tanks do not start. Lorries lose time to warming engines. `winter.tsv` says who wears what since when: the Finns are dressed for -28 and four of five have skis, the Red Army of 1939 for -15, the German army of 1941 for -8. The morning report counts "of them by frost".
- **Aircraft** (air.cpp). What flies over a target is cut by the share of its daylight that low cloud or rain leaves open, dive bombers sooner than those that bomb from above, and by days shorter than ten hours. Groups look for a place with a sky; by night nothing of this holds.

## What the staffs make of it

- **Governments** ask what is usual at the place: from which day on it is dry there and when the autumn's mud or snow begins (`marchDays()`: from the end of April to the middle of October in the west, from May in Poland, from late May to the second week of October before Moscow, to the second half of it in White Russia; not the mean of the mud, which shows none of its bad days, but how often columns stick, and of a campaign the whole way from the border to where half of the enemy's townspeople live, with a week to spare). `kMud`, `kThaw` and `kDry` in states.cpp and supreme.cpp are gone. Where columns stick today nobody opens an offensive, whatever the calendar says (`bog()`); over ground that is frozen hard, and usually stays so for as long as the blow needs, one can be struck in winter (`hardened()`), dearer the less the men are dressed for it.
- **An army that attacks** and gets on at less than 58 per cent of its pace weighs waiting, if dry or frozen ground can be expected within 45 days.
- **Works stop nobody by themselves** (general, no weather in it): an army that holds, has no plan of its country's or the player's and has a line of works near it that an enemy could come at stands in it, each division with as much of it as it has men for, where no fortress troops do. It does not leave the works for a counter-attack farther than the next square, and goes back after one. Between two divisions in works nobody slips through: one of them has to be beaten.
- **A front does not run by itself through a wilderness.** Land that nobody defends goes to the side moving in as fast as there are roads, snow and supply for those who follow the army.
- **Who starves goes back.** A division with bread for hours, more than 160 km of road behind it and nothing coming up turns round towards the railway, unless the player has sent it.

## Finland, 30 November 1939

`out/test_sky finland --seed S` plays that theatre alone, out of `data/oob/units_1939-11-30.tsv` (Finland and the four Soviet armies on its border), 105 days in ten seconds; from the middle of January fourteen more rifle divisions come to the Isthmus, as they did, and attack from the 73rd day on.

*Why it fell in two weeks* (seen on the map, seed 1): the Army of the Isthmus left the Mannerheim Line for one counter-attack after the other, a tank brigade drove through the hole and stood at Viipuri on day 8; north of Ladoga and at Suomussalmi some 1,700 squares changed hands by themselves over forest without roads, so Finnish divisions were "cut off" by land nobody stood on and laid down their arms; Soviet divisions marched 100 km beyond their railhead without bread and lost nothing by it. The rules above mend those causes; no number of Finland's was touched.

| 105 days, seeds 1, 2, 3 | Before | After | History |
|---|---|---|---|
| Finland | no army left by 4 January (seed 1) | holds in all three; 35,000, 91,000 and 35,000 men lost | about 70,000 dead and wounded, peace on 13 March |
| Soviet Union | | 94,000, 268,000 and 109,000 lost, some 6,000 of them to frost; nine to twenty-five of 45 divisions gone, most in the forests of the north | 126,875 dead and missing, 264,908 wounded, frozen and sick |

It is a theatre without the rest of the world, with invented second-wave divisions: it shows the causes, not the odds of a real war.

## What the player sees

- **The forecast** beside the weeks under the clock: the ground where he looks, and three days. Right four times in five for tomorrow, every other time for the third day. A wrong one is the right weather a day or two early or late.
- **The ground view** (button "Ground", F5): firm, soft, mud, frozen, snow, with a key. Mud is hatched as well.
- **An attack's slip** says what the ground does to those who go ("Deep mud: infantry marches at half its pace, lorries at a quarter of their pace"), and under "More" what waiting would bring ("Firmer ground is usual from early December").
- **The army says it once** when deep mud or snow begins, when mud has frozen and when the roads have dried, all that say the same in one sentence of the war diary.

## Not in it yet

- Railways in hard frost; the ice of Ladoga and of the Gulf as a road or a way round the works; rain that fills rivers; heat and dust in the desert.
- What a scout or an observer sees in rain, snow and mist: reports are as good in December as in June, but for the aircraft that stay at home.
- Company battles have the light of their day; their ground has no mud and no snow under the wheels.
- How often Finland holds, or the west is attacked in autumn, in whole wars: that needs some wars from September 1939 to June 1940, which nobody has run.

## Tried

`out/test_sky` (half a minute): the numbers against what is known of those years, saving and loading, a war without the table of days, and what an hour costs. `tools/dev/weather-test.txt`: pictures of October, December, March and July; its command `sky 1941-10-22` lays the sky of another day over the war as it stands.

**Poland in September 1939**, a dry month (`out/campaign --days 40`, one war each, seeds 3000 and 3001, joined state of 24 December): Warsaw falls on day 32 and 27 (history 28), resistance ends on day 35 and 32 (36), Germany loses 46,000 and 48,000 dead and wounded (45,000), 225 and 294 tanks (227), 322 and 284 aircraft (285). Without weather the same seeds took Warsaw on day 27 and 20. Two seeds lie further apart than what the weather does.

**A war without anybody playing changes by this**, on purpose: nobody marches, feeds or digs in January as in June any more. `WW2_NO_WEATHER=1` gives the old war, for comparisons.
