# An enemy worth fighting

What a staff does when a front breaks, on either side of the break; how a staff sees quality where it stands; when an army asks its player. The same rules for every country, his allies' and his own staffs too; no country, place or date in the code. Nobody moves here who goes by the player's word (`mayTake()`).

## The measure: `out/test_enemy [a|b|c|d|e|h|p|s] [--seed S] [--days D] [--log] [--why] [--trace]`

Short wars on one front, 10 to 65 seconds each. One seed says little: two wars of the same case differ by ten days in the fall of a town. Run three.

| | What | Held against |
|---|---|---|
| a | the west in September 1939, a French player sends eight armies to Cologne at any price | common sense |
| b | the west from 10 May 1940 (start `1940-05-10`, plans in `plans_1940-05-10.tsv`), everybody by his staff | history, with wide ranges |
| c | the desert on 9 December 1940 (start `1940-12-09`, `data/world/units_1940-12-09.tsv`) | history |
| d | Germany on the defence in Poland, Poland with twice its strength, a reserve of eight German divisions far off | common sense |
| e | Italy against Yugoslavia, nobody else | common sense |
| h | what the armies of a player ask in a month who signs the first course each time | one question a week and army |
| p | September 1939 as it was: what must not be lost over the others | history |
| s | attacks, each in a war of its own: the odds on the slip and what came of it | the slip |

It is a measure and no gate: it always ends with 0. The ranges without a date of history are ours.

## The answer (`answer.cpp`, four times a day)

- **Sacks** (`sacks()`): land of one side that hangs on the rest of it by a neck of 24 km or less, or a column on a road, which is nothing but neck. Everybody sees whose land is whose; how strong somebody in it is, each knows from his reports.
- **Out in time.** Who holds and is in a sack whose neck the enemy could close goes back behind it. Great towns are held to the last, and so is a place nobody strong is near.
- **Struck at the neck.** All who are free within two days' march go for the thinnest place of an enemy's neck together, from both sides, if the odds are what their country asks for (four fifths of it where much is shut in). The order takes the whole way from the top: a slow army answers late.
- **The point of an attack does not turn round** (`goesOn()`), neither for a neck nor for somebody the armies have left behind them (`reserves()`, command.cpp): on wheels, on the attack, and the place lies farther from its goal than itself. That is for those who follow. It turns only for an army, four divisions and more, when it knows of less before its goal than is shut in there, and then no more of it than that takes. On 5 September 1939 the first tanks, half way to Warsaw, were called back to Częstochowa for one Polish division: a week lost.
- **The way of those ahead** is covered by those on foot, for a spearhead of 48 km and more, one division for two of those it leads to. The quick ones go on, but not alone into more than 1.2 times what is about them and before them (`kAlone`, command.cpp). What they have left behind them does not count: with nothing known ahead they go on with open flanks.
- **The next line** (`lineBehind()`): an army without a line in its plan looks for one 32 to 80 km behind it, by ground, rivers, works, and as little land as possible. Whoever is free of it goes there first and digs (`digBehind()`); the rest follows when the line is turned, half gone or hopeless, and not before it has stood there three days.
- **From afar** (`general.cpp`): divisions that are free go by rail to where the point will be in three days, before the greatest town he makes for, and not only before the capital; from the sixth day of a war on; also where an army holds land of the enemy's. An army that attacks where hardly anybody is left gives up divisions the book wants elsewhere.
- **The book** (`supreme.cpp`): an enemy whose land does not hang together with the front in question does not threaten it, and at the second of several fronts a foreign division counts half. Before, the French army counted before Warsaw, and Germany's west was stripped for Poland while the French attacked.
- A division that weeks have worn attacks again when it has got back what it still can (`again` in `drill()`): below 700 it never did, whatever it lay there for. A great town with a garrison is stormed by whole divisions only, 700 and more; and between houses a staff counts tanks for as little as `fight()` does.
- **A pocket** eats from the stores of its towns within 40 km, two days there and back for carts, and no longer from every town of the land that is shut in with it: forty divisions on the Bzura had emptied Warsaw in a week.

A word of the player's or an approved course calls back whoever had been told off (`backToArmy()`). In the diary only what concerns four divisions and more.

## Quality in place

- **Camps or a front** (`stretches()` in offensive.cpp): who can help the next within a day, by the hours of his staff and the pace of his divisions, hangs together. A group no wider than 40 km that nobody can help in time is beaten one after the other: then 1.5 times its strongest square counts, or the root of the sum of the squares, and not three times all within 40 km.
- In the open desert a tank is stopped by a gun and by nothing else (`naked()`), and who is on wheels is round those on foot (`kRound`).
- Who is thrown out of a camp there on foot is collected by those on wheels: a third on the first evening, the rest when he is thrown out once more (`retreat()`). Only in the desert.
- With full columns a division on wheels leaves the road for two days (`mindsBread()`).
- A land it answers for in the enemy's hands is a reason to attack, as its own is.
- **The slip**: the men it will cost come from what the enemy has to shoot with, as in `fight()`, and no longer from how deep he sits.

## Questions (`waits.cpp`)

A course that has reached a place of its plan goes on to the next by itself and says so. "Held up" is a mark on the arrow (`bouts.cpp`) and one line in the diary; it becomes a question when its staff would do something clearly better by now, or after a week, and never before a town that is being starved.

## What came out, 24 December 2026 (middle of three seeds; "before" is one seed, the state of 08:00)

| | Before | Now | Should |
|---|---|---|---|
| a: divisions brought west in 17 days | 1 | 15 | 8 to 25 |
| a: French at the end, km deep; dead and wounded on day 17 | 28; 43,000 | 40; 21,000 | under 60; 40,000 and more |
| b: Sedan; mouth of the Somme, day | 5; 33 | 7; 15 | 4; 11 |
| b: divisions cut off at once | 10 | 11 (3 to 13) | some 45 |
| b: German; Allied dead and wounded | 267,000; 424,000 | 234,000; 492,000 | 138,000; 300,000 |
| c: London's points for the attack | 27, then 2 and less | 58 | 50 |
| c: Sidi Barrani, day; caught in five days | 7; 99 | 5; 3,700 | 3; 38,000 |
| d: deepest, km | 267 (Berlin; another scenario, see below) | 139 | before Berlin |
| e: Yugoslavia after 60 days, per cent | 100, by surrender | 51, one seed | 8 to 45 |
| h: questions a week and army, Germany; France | 1.5; 0.4 (with only the questions as before) | 0.6; 0.4 | 1 |
| p: before Warsaw; Warsaw; end, day | 7; 27; 33 | 8; 30; 32 | 8; 28; 36 |

Case d changed on the way: before, France came in by itself; now nobody helps either side, and Germany has eight divisions in reserve instead of its whole western army.

**Not good yet.** In May 1940 nobody marches into Belgium to help, so no great pocket forms; an army that has been cut off in land larger than 3,800 square km does not know it and does not break out. Losses in the west are too high on both sides. In the desert the first blow is too slow: a day goes by between two camps, and nobody drives round to cut the road; Tobruk is never taken. Losses on a slip are off by a factor of 2.7.

**Army without shells** (`test_campaign`): it hits 80 per cent as hard as one with shells, give or take 2, with the blows at the neck and without them; with six pairs of wars chance alone moved that by 6, so the check has forty. The limit of 80 lies right at it.

## When the places of a plan are used up (`onwards()`, answer.cpp)

A group on wheels that has had places of its own goes by what its position is worth now:

1. An enemy army of four divisions and more is shut in within 200 km: the nearest harbour by which it lives.
2. It could shut one in by going on to a coast, a border or its own people: the shortest way there that shuts in the most.
3. Else it stands until those on foot are there, and then goes with its army.

Never back for more than a third of the way it has come (`ahead()`): neither by its staff's word, nor by itself when a division climbs to its army's list of places (`drill()`).

Before, in May 1940, seed 1: on day 12 Abbeville changed hands though no panzer division was there (by whom was not looked into), the last place of the plan was ticked off for three corps that had not arrived, and they took over what their army was about, the 16th's way to Longwy, 100 to 175 km behind them. Seeds 1, 2, 3:

| | Before (2f3b0e13) | Now | History |
|---|---|---|---|
| No way from Dunkirk to Paris, days in a row | 0, 7, 10 | 24, 13, 10 | 15, to the end at Dunkirk |
| Calais falls, day | never, never, 44 | 22, 30, never | 17 |
| Dunkirk falls, day | never | 35, 33, never | 26 |
| French and British divisions on the wrong side, at the most | 6, 4, 2 | 9, 18, 2 | some 30, and 22 Belgian (from memory, to be looked up) |
| German dead and wounded, thousands | 231, 247, 237 | 217, 244, 234 | 138 |
| Allied dead and wounded, thousands | 528, 556, 463 | 492, 555, 462 | 300 |
| Poland (p): before Warsaw; Warsaw; end, day | 8, 7, 10; 29, 25, 28; 31, 29, 34 | 8, 7, 10; 30, 27, 32; 32, 32, 33 | 8; 28; 36 |

**Still no great pocket**: hardly anybody stands in the north when the corridor closes. In seed 3 the panzer corps are not through before day 37, and nothing changes there.

**Tried and left out: branch `enemy-may1940` (8462f6a6), not to be joined.** Armies march into the land of a friend next door who is attacked (`marchIn()`). It does what it should: four armies are in Belgium's west on the evening of 10 May, and nothing in the tables says so. The war is no nearer to history. Seeds 1, 2, 3:

| | Without (d9eb7f84) | With | History |
|---|---|---|---|
| Mouth of the Somme, day | 12, 19, 15 | 10, 14, 38 | 11 |
| Lille falls, day | 16, 23, 27 | 30, 42, 34 | 22 |
| German dead and wounded, thousands | 231, 247, 237 | 250, 242, 266 | 138 |
| Allied dead and wounded, thousands | 528, 556, 463 | 515, 465, 527 | 300 |

Tried once more together with the new goal of the panzer corps, which it had lacked, and left out for good: the armies that go in stand south of Charleroi, in the way of the breakthrough, and not behind it in the north. Seeds 1, 2, 3:

| | Without (e9a32398) | With |
|---|---|---|
| No way from Dunkirk to Paris, days in a row | 24, 13, 10 | 0, 0, 6 |
| Calais falls, day | 22, 30, never | never |
| French and British divisions on the wrong side, at the most | 9, 18, 2 | 7, 7, 34 |
| Lille falls, day | 22, 27, 27 | 29, 35, 35 |
| German dead and wounded, thousands | 217, 244, 234 | 246, 244, 246 |

A second rule, all who are shut in strike out over the narrowest stretch once a day, never came to it in May 1940 and made case d worse (deepest 212, 136, 186 km against 139, 146, 139 without it). It is in no branch.

## Rivers, 24 December 2026, evening

From 21 to 24 December no square of the war had a river; all tables above were measured without them. What the rules hold stands in [campaign.md](campaign.md), "Rivers". `--dry` takes them away again. Seeds of Poland 1, 2, 3, 4, 7, of May 1940 1, 2, 3, without the
rules for those who are shut in.

| | Rivers as they came | The same, dry | Rivers, their rules mended | Mended, dry | Should |
|---|---|---|---|---|---|
| Poland: before Warsaw, day | 7, 7, 9, 10, 16 | 8, 7, 10, 9, 8 | 7, 7, 9, 10, 9 | 8, 7, 10, 9, 8 | 7 to 10 |
| Warsaw falls | 37, 38, not in 38 days, the same, 38 | 33, 32, 33, 38, 32 | 30, 33, 34, 34, 27 | 28, 31, 32, 31, 31 | 25 to 31 |
| end | 37, 38, no, no, 38 | 34, 34, 33, 38, 32 | 33, 35, 37, 37, 37 | 32, 34, 33, 34, 32 | 32 to 38 |
| May 1940: Sedan | 7, 9, 6 | 6, 7, 7 | 8, 8, 6 | 6, 7, 7 | 4 |
| mouth of the Somme | 20, never, 12 | 12, 15, 15 | 22, 14, 18 | 12, 21, 21 | 11 |
| no way from Dunkirk to Paris, days in a row | 13, 0, 0 | 4, 11, 4 | 12, 0, 16 | 22, 19, 18 | 15 |

With the rivers armies have fought over in the squares too (map47b), as handed in; the same seeds:

| | | Should |
|---|---|---|
| Poland: before Warsaw; Warsaw falls; end | 7, 7, 10, 9, 9; 31, 33, 30, 32, 29; 33, 36, 32, 33, 30 | 7 to 10; 25 to 31; 32 to 38 |
| May 1940: Sedan; mouth of the Somme | 5, 6, 6; 21, 25, 26 | 4; 11 |
| no way from Dunkirk to Paris, days in a row; Calais falls | 7, 20, 15; 26, 31, 35 | 15; 17 |
| divisions cut off at once, at the most | 15, 24, 6 | some 45 |

- **A siege did not begin**: the ring round Warsaw cannot close over the Vistula, and its clock ran back with every gap.
- **The staff called its own panzers back.** From the sixth day of May 1940 it prepared a second offensive, for June, against the countries its armies were attacking, with those armies; `deploy()` fetched everybody who had gone farther than 120 km from where he was
  to stand for it. Whoever attacks a country already plans no attack on it (`offensives()`). It could happen to every country with plans of its own.
- **The point of an attack turns round** for nobody who is more than 48 km behind it (`goesOn()`).
- One seed says nothing: any small change throws Warsaw's day by up to ten days, five seeds in the mean by two or three. On the evening of 24 December "27 before, 34 after" in one seed looked like a fault and was none.
