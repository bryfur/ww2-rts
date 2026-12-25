# Asia: the second chart. A plan that several can begin at once

Step (d) of the plan of the world (24 December 2026). The land is coming (branch `asia`, docs/map.md, "Asia"); the governments are there (docs/powers.md); the war in China is told by land that changes hands (docs/powers.md, "Wars afield"). What is missing is ground under armies there, without the war in Europe costing more or going another way.

## In six sentences

1. **Two charts lie side by side on one table of map metres**: Europe keeps every number it has, Asia lies `kEast` further east; x says which chart one is on.
2. **`Ground` holds the squares of both in one rectangle**, Europe's rows first and Asia's behind them, with 64 rows of nothing between: a square of Europe keeps its number, everything that counts `y * w + x` goes on being right, and `mapX`, `cellAt`, `metres`, `apart` know which sheet a square lies on (`Ground::sheets`).
3. **No road for an army leads from chart to chart** but the Trans-Siberian railway and ships: so the two wars touch only through governments, men on a train, and the sea, and a chart where nobody fights sleeps.
4. **A chart that sleeps costs nothing by the hour, because the war does not know its squares**: `Campaign::ground` is Europe's alone, the squares of both lie ready as `Campaign::atlas`, and `Campaign::wake()` goes over to them between two hours, once. Whose the land there is until then: the account (`farHolds`).
5. **The account of the war becomes its first day**: pieces that lie on the chart give their holder to the squares, `FarHost` its men to the divisions of `units_*`; `farWar` goes on for whatever has no chart yet.
6. **Every step leaves Europe's war the same to the bit** (`out/same`, `out/hashes`, a saved war of the last release goes on to the same file), and can be joined by itself.

## What is agreed with the land (branch `asia`)

| Matter | As it is |
|---|---|
| Plane | Lambert's equal-area, middle 22 N 112 E, x + 640 km; one root square of 8,192 km; `map::charts[]` (name, lat, lon, east), `map::chart()`, `map::useChart()` |
| Files | `asia.map`, `asia.areas` (kilometre by kilometre a row of the globe's areas, with the checksum of that list), `asia.vec`, `asia.sky` from 1937, `asia.depth`, later `asia.squares`, `asia.net`: each chart may be left out, then the globe stands there and the account goes on |
| Whose land | by the areas alone; the countries' numbers are those of `powers.tsv` from 64 on, China's provinces those of `pieces.tsv` |
| Towns, railways, ports, airfields | `data/world/*.tsv` below "# ---- Asia's chart", with the names of then and the first and last day |

## Who can begin what

Each row is one hand's, in a tree of its own. A and B are the only ones that touch the squares' code, one after the other, and by one person; nobody else writes new loops over land while they run. C, D, E and F need nothing of them to begin.

| | Work | Files | Needs | Proof | Size |
|---|---|---|---|---|---|
| **A** | **The table and the squares.** `map::Chart` gets its place on the table; `project(lon, lat)` and `unproject(x, y)` find the chart; `Ground` = two rectangles one after the other; `step` across is -1; `apart` between charts is large and not wrong. First, still with one chart: the loops that count for themselves go through `Ground::around(c, r, f)`, in the order they have today | `src/map/world.*`, `src/campaign/{ground,load,campaign}.*`, then the places found by the compiler | nothing | after each file `out/same`, `out/hashes`; at the end `asia.squares` read, a unit set down at Hankow stands there and is saved | 1 to 2 days |
| **B** | **Sleeping land.** [country][square] (`threat_`, `fear_`, `dread_`, `known`) by chart, made when that country has somebody there; the hourly loops over `landCells` go over lists: fronts, what changed hands, where troops stand. A chart without an enemy in contact wakes once a day | `campaign.hpp`, `front.cpp`, `supply.cpp`, `move.cpp`, `intel.cpp`, `belief.cpp`, `general.cpp`, `states.cpp` | A | the same, and an hour of war in Poland costs no more than before with Asia loaded; memory + 100 MB at most | 2 days |
| **C** | **To look at**: two `World`s in one picture: tiles, borders, towns, railways, weather of the chart one looks at; the camera changes chart over the globe, never over flat land; what is drawn from the squares (snow, fronts, counters) asks for the chart | `src/render/{terrain,globe,borders}.*`, `src/map/world.*` (with A's hand), `src/app/{main,labels,look}.cpp` | the land; A for the place on the table | pictures at five heights over both; Europe's pictures the same; no more than 0.3 GB on the card while one looks at Europe | 2 days |
| **D** | **Armies of China and Japan** on the ground: divisions, corps, armies, commanders by place and day out of `units_1936-01-01`, `units_1939-09-01`, `units_later_*`, and the tables below; equipment and types with their own numbers; Mongolia, the Soviet Far East, Indochina, Hong Kong, Burma, the Philippines, the Indies | `data/world/{units,air_units,division_types,positions}*`, `data/oob`-like tables, `tools/oob/world_check.py` | nothing | the checker; sums against `FarHost` of the same day; read by a second pair of eyes | 2 days, two people side by side |
| **E** | **The land for models and shaders**: rice under water by the month, terraces, villages of loess, bamboo; men, guns, tanks and lorries of Japan and China, houses | `docs/map.md` (what the eye misses first), tools/assets, `shaders/{fields,terrain}*` | nothing | pictures | goes on by itself |
| **F** | **Rules that Europe has not needed**: rain that ends a campaign for months, rivers as roads (Yangtze: gunboats, steamers, the boom at Matang), narrow gauges and none, mules and coolies, malaria, supply out of the country, armies that belong to a governor and are told rather than ordered, partisans behind the front (from `farWar`: `bands`, `hold`) | `src/campaign/{supply,sky,occupied,general}.cpp`, tables | A to run, not to write | short wars of a corps on a made-up ground (`test_desert` as a pattern) | 3 days, after A |
| **G** | **From the account to the armies**: `farHolds` to squares and back, `FarHost` to divisions; `farWar` passes over pieces on an open chart; a war saved with the account alone opens with the chart (its armies stand where the pieces say) and the other way round | `src/campaign/{afield,load,save}.cpp` | A, D | save, open with and without `asia.map`, the same land in the same hands | 1 day |
| **H** | **The sea between**: ways for ships over the globe instead of "stations beyond the map"; Hong Kong, Singapore, Hainan as harbours; landings on Asia's coasts | `src/navy/*`, `src/campaign/{sea,landing}.cpp` | A | a convoy Liverpool to Rangoon in the days it took; Europe's sea the same | 3 days; may come last |
| | *H, as it stands: ways over the oceans, fleets of Japan, America and the others on them, their tasks and battles, seen with the page Navy open: docs/oceans.md. Open: harbours on `asia.squares`, landings by the rules of Europe* | | | | |
| **I** | **Japan and China to play**: first page, letters, what is asked of him, offices, ranks, emblem and words of both | `data/countries/JP`, `data/countries/CN`, `choose.tsv`, `offices.tsv`, `tools/oob` checks | nothing for the tables; A, D, G to play | the checks of the other six | 3 days, one for each country |

First A and D, C as soon as `asia.map` stands, I and E at any time; then B; then F and G together; H last.

## The seams, exactly

- **Table**: chart k lies at x + k * 32,768 km (a double has a tenth of a millimetre there, `Vec` in metres before the camera is subtracted as today). `map::chartOf(x)` is a division; everything inside a chart stays in its own metres, so that Europe's numbers do not change in their last digit.
- **Squares** (done): one rectangle 977 squares wide. Europe has the first 784 rows as before, 64 rows of nothing follow, Asia begins in row 848 with the 977 of its 1,024 columns that hold the most land (4,105 of 480,093 squares of land are lost, all at the rim of the chart). `x(c)`, `y(c)` go within the rectangle, `sheet(c)` says the chart, `mapX(c)` gives metres on the table. `name(c)` (the number the dice are asked by) stays Europe's; Asia's begin behind them.
- **Whose land** (done): `asia.squares` holds the shares of the globe's areas in every square; `settle()` (beyond.cpp) makes owners of them for the day the war begins, with the pieces that somebody else holds. `landOf(realm)` is the one list from a realm to a nation's number.
- **Neighbours**: `step` never leads across. Trains do: a way from Omsk to Irkutsk is a line between two stations at the rims (`links` in a small table: Trans-Siberian; days on the way; tons a day). In 1941 eighteen divisions came by it: 14 days, 30 trains a day.
- **Distance**: `apart` in squares is for neighbours and fronts; across charts it returns 30,000 (`kAcross`). Metres across go over the ball (`map::ball`).
- **Air**: zones by chart; no aircraft flies from one to the other but on a transfer that takes a day.
- **Weather, soil, light**: by chart, the hour of the sun by longitude (today's clock is Berlin's: dawn in Hunan is at 23 h).
- **Dates of land**: `asia.vec` has lines with days (the Burma railway from October 1943, the Yellow River's two beds): `World::linesOf` follows the calendar.

## What sleeps, and what wakes it

Asleep a chart is not in the war at all: no list by the square is longer for it, so an hour costs what it costs with Europe alone (measured side by side on fpga: 14.4 and 15.1 ms, 16.7 and 18.2 ms). `lay()` has its squares ready, `wake()` takes them in: owners and law of that day, stores of its towns, zones of the air; Europe's war goes on as if nothing had happened (`test_charts DAYS SEED DIR`: two wars side by side, one of them woken half way). Once awake it stays so. A saved war says by its length which of the two it was, and is read by either.

Awake, with 382 divisions and brigades of eighteen countries on it, an hour costs 1.8 to 1.9 times what it costs with Europe alone (measured side by side over 28 days of September 1939). What brought it down from 2.6 times: `seams.cpp` (the squares at which lands meet, and who holds how much of whose land, are kept and only mended when an owner changes), a step to the neighbour without a division, distances from chart to chart that are a constant, and lists by country that are cleared only where something was in them. `test_charts 2 1 DIR front 1939-09-01 slow` prints where the rest goes (`looks.hpp`); the greatest parts are `supplies()`, the staffs' picture of each country (`supreme.cpp`) and the search for offensives.

**What wakes it** (`Theatre::update`): somebody looks at that chart from nearer than 1,500 km while there is a war on it; a script says `wake`; a saved war in which it was awake is opened. Not yet: a power of that chart that is played, and a choice on the first page.

## The armies there (row G, first part)

- `data/world/armies.tsv` says which table holds for which day; `tempers.tsv` how the armies fight, and how much of what they need they find in the villages (`lives`). `orbat.cpp` reads them into `Campaign::arrays` beside the atlas, and `takeField()` sets the last day's armies that has passed on their squares in the hour of waking: on the nearest land that is theirs or a friend's, thinned by what the account says they have lost, dug in where the enemy is near.
- The account follows: `gather()` counts once a day who holds a piece (three fifths of its squares), so that governments, the globe and the letters go on reading `farHolds`. `farWar` leaves alone whatever an army could march to on the squares, and still reckons what comes over the sea; what falls so goes to the taker on the squares too (`spread()`).
- Supply there: towns of one's own country are depots with a railway or without; who has warships enough (`kFleet`) feeds his by any harbour town, up the great rivers too, or over the beach; rivers with water enough in that month are as railways to whoever holds both banks (`china_rivers.tsv`, boats of 60 tons and more, 7 decimetres); nobody has less than his `lives`; partisans among their own people are never cut off.
- A power from beyond Europe does not fall because its army on the map is gone: its government decides that.
- `tools/dev/hankow-test.txt` is the picture; `out/test_charts 28 1 DIR front` the same without one.

**What this first part shows to be missing**, in the order in which one notices it:

1. The generals' offensives are weighed by the rules of Europe (`offensive.cpp`) and come: in two months from 1 September 1939 China attacks south of Canton, Japan east of Nanchang, and Japan lands at Pakhoi by the account. What no rule knows yet is what a war there was about: a railway cut, a harvest carried off, a town taken and given up again. The states' acts (`wuhanfalls` and others) do not order anybody on the squares.
2. Men: `musters()` fills the depots of each country from the account's own numbers (`grows`, `called` in war.tsv, and what a government has said about them), divisions get theirs back out of these and no longer out of nothing, and the divisions that only the next table has come one after the other between the two days, as long as there are men for them. Not yet: arms. A new division has the guns of its kind, whatever `arms_made.tsv` and `china_in.tsv` say; and the journeys of `journeys_1939-09-01.tsv` are not read.
3. Europe's powers stand there as commands (`data/world/commands.tsv`: Soviet Far East, British Far East, French Indochina, Netherlands Indies, Portuguese Asia): each a country of its own with its power's wars and friends, as Egypt shares Britain's (`Campaign::bind`), so that no staff in Europe counts them as at home. They hold their land and begin nothing. Not yet: troops that go there or come from there.
   A fight on a border without a war (`affray.cpp`, `data/world/borderfights.tsv`): while a government's troops have gone in over a question (`States::Marched`) and nobody has declared war, the divisions of both sides near that place shoot at one another every day and lose men; no front moves, and it ends when the governments end it. `test_charts 40 1 DIR front 1939-09-01 khalkhin` shows it. Only on the chart that is awake: in Europe nothing of the kind is fought yet.
4. Aircraft stand on their fields by the same days (`air_units_*`, quality in tempers.tsv) and are led by the rules of Europe. No fleets that act on that chart, nothing that flies from ships, no landings (row H).
5. Weather comes out of `asia.sky` by the day (ground, light, what aircraft can do, three days ahead). There is no table of usual years for that chart (`Season`), so a staff does not know the months of the rains beforehand. Rivers as roads, malaria: row F.
6. What the staffs there fight for beside towns and armies: `Campaign::prize()`, the last ways by which China's arms come (`china_ways.tsv`) and the places where railways meet.
7. Supply away from rail and river. A Japanese division's transport regiment was a battalion of lorries and one of carts; a company of carts or pack horses carried some 60 short tons (two of pack horses that much), a man's ration weighed 4 1/8 pounds, a horse's grain ten to twelve, and shells came to 4.2 pounds a man on a day of battle; the division carried some five days of food in all, in the field three to ten (Handbook on Japanese Military Forces, 1944, chapter on supply, at lonesentry.com; the search for it named the carts and pack horses). Three such companies at 25 to 30 km a day bring to a place 100 km from the railhead 25 to 30 tons a day where 18,000 men and 5,000 horses eat about 60 and shoot 30 more: a third. The reckoning is ours. So the 30 per cent that a staff finds beyond Yochow and Nanchang is no mistake, and those offensives were what one makes with ten days on one's back: before Changsha in the winter of 1941 the line of supply was made ready as far as the Milo and not for the 70 km beyond, and the first shells reached the foremost troops on 11 January 1942 (president.jp/articles/-/69854, page 4). What the rules still lack is that an army goes back when these days are over.
8. China's generals are countries of their own that fight as friends. They hold their own land well and help one another little.

## Tables that were missing for the war in China

All stand in `data/world`; `tools/oob/world_check.py` reads every one. Only the first three rows are read by the program; the rest wait for F and E, and nothing else has to change when they are taken up. What a source does not give and we have put in is marked "ours" and low.

| What | Where | What it rests on, and what is weak |
|---|---|---|
| Divisions by army and place, July 1937, September 1939, December 1941 | `units_*`, `fronts_1941.tsv`, `army_sums.tsv` | the sums stand beside those of the books; strengths and most towns of China's and Manchuria's units in 1941 are ours |
| Commanders with their qualities | `commanders.tsv` | 958 men; verdicts of the courts with their sources |
| Types and companies of China, Japan, Manchukuo and the rest | `division_types.tsv`, `company_types.tsv` | new rows only at the end |
| Arms a month, Japan 1931 to 1941; China's arsenals | `arms_made.tsv`, `china_arsenals.tsv` | Japan's index is its own army's, by way of the American Survey; single weapons in single years are shared out by us. China's works about 1935 are known, what they made after the move to Chungking is not |
| What China got, by which road and when | `china_ways.tsv`, `china_in.tsv`, `china_arms_in.tsv` | the papers of the American government. No count for Hong Kong's first year but one month, for Nanning, for the coast |
| Rivers for ships by draught and month; booms | `china_rivers.tsv`, `china_rivers_shut.tsv` | one or two depths of each stretch are from the year books, the course over the months is mostly ours; nowhere lower than winter, highest from May to September |
| Dykes and when they broke | `china_dykes.tsv`, `china_breaches.tsv` | the way of the flood of June 1938 stands at the head of the second. China's own army opened the dyke, against what its government said |
| Motor roads of July 1937 and those the war added | `china_roads.tsv`, `china_road_sums.tsv` | 71 roads through the towns the lists name, columns of `roads.tsv` with a surface more, `earth`; kilometres and vehicles by province are the Bureau of Roads', tonnes a day are ours |
| Rice and wheat by province, year and month | `china_harvests.tsv`, `china_harvest_years.tsv`, `china_harvest_months.tsv` | the sums of China, of its interior and of Szechwan are the crop reports'; the split among the other provinces is ours. A field stands under water from the day of planting out until about two weeks before the cutting: that is what E needs |

Still not found: what Chungking's arsenals made by the month from 1938 on, the crop reports' own table by province, rivers and roads outside China (Indochina, Burma, Malaya, the Philippines).

## What must not happen

- No loop over all squares in an hour. No [country][square] made before that country has a man there.
- No number of Europe's changes its place: squares, dice, order of countries, order of rows.
- No date in the code; what was done to people is told by the record with its sources, and is never a lever.
- No second way to say whose land it is: the areas of the globe, on both charts.

## Japan and China to be led: what is missing (25 December 2026)

Looked up in the tables and the code, not tried in play: nobody can begin as either yet. The longest piece first; the order is a guess at the work, not a measurement. "There" means it lies in the repository.

| | Piece | There | Missing |
|---|---|---|---|
| 1 | **Battles of companies on Asia's chart** | `data/world/company_layout.tsv` (80 rows name Japan, 134 China), `company_types.tsv`, `equipment.tsv` | `readLayout()` and design.cpp read only `data/oob`; so a division there has no companies, no battle can be opened and no field drawn. Ground for a battle, its cover and its houses are made out of Europe's world alone (`battlefield::ground`). Weapons of both sides in the simulation, men, guns, tanks and lorries to be seen (row E) |
| 2 | **War at sea and over it** | ships of 1 September 1939 (`data/world/ships_*`), harbours, 27 rows of Japan's in `navy/oceans.tsv`, 11 in `building.tsv` | row H, in work on branch `seas`: ways, stations, landings, convoys. For Japan nothing goes without it; aircraft that fly from carriers; for China only the coast and what comes over it |
| 3 | **A war that begins with the chart awake** | `wake()` between two hours, armies of 1 January 1936, 7 July 1937, 1 September 1939 and 7 December 1941 | `readStart()` places towns, regions, lines and garrisons on Europe's plane; `ready()` and `wake()` must come before the player's books, letters and staffs are made. `seat()` finds no capital of his while Asia sleeps. Saves keep `staffs_` only for numbers below 64; loops that stop at `kFar` where they mean "whoever is played" (lands.cpp, save.cpp, the list of countries in diplomacy.cpp) |
| 4 | **The army in peace and its growth** | men in the depots by the account (`musters()`), divisions of the later tables one after the other | call-up by waves, reserves, garrisons and barracks, divisions the player raises himself: `reserves_*`, `raising`, `growth` have rows for Europe only. Troops of Europe's powers that come and go. For China: governors whose armies are asked and not ordered, recruits by province; for Japan: what stands in Manchuria and may not leave it |
| 5 | **Books: economy and production** | Japan's `economy/` for 1936 and 1939 (278 rows of its first day, 1,164 of history's choices), China's as well; words, accounts, sources; a second reader was at both | rows in `economies.tsv`; `links.tsv` has regions but no divisions (Britain's has 15 rows of types), and its places lie on Asia's plane; what a division fires is not taken from these books; designs, yards and works (`arsenal`, `yards`) know no Japan. For China the ways by which arms come (`china_in`, `china_arms_in`) as the greatest part of its books: read by nobody but `prize()` |
| 6 | **Orders on that chart** | staffs, fronts, offensives, supply, weather, aircraft by the rules of Europe | never tried by hand: drawing a front, an army's aim, trains, the map of supply, air orders. The next hour's rules that only show there: rivers as fronts, rains, partisans behind the line, bands that cannot be shut in |
| 7 | **Research** | Japan: one row in `countries.tsv`, 19 of history, 7 of habits | China has none at all; doctrine and programmes name neither; pictures of what is found |
| 8 | **The other side of the papers** | letters (some 1,700 lines each), papers, paths, questions, records, openings, words, all checked by `test_letters` and read by a second pair of eyes or about to be | the answers that order armies ("troops", "dig", "raise") place on Europe's plane (`paths.cpp` uses `project(lon, lat)`; it finds Asia only when the chart is open and awake); what an answer says of the war has to agree with squares now, not with the account |
| 9 | **People** | commanders: 196 rows that name Japan, 722 China | portraits, ranks and offices to be looked at in play; chairs are only made for staffs that stand at the start |
| 10 | **What one sees and hears** | the emblem of each, moments and pictures of Europe's countries | pictures of arms, airfields and moments by country exist for DE, FR, GB, PL and others, for neither of these; the camera at the start, the first page of the paper, voices |
| 11 | **The first page** | their rows in `choose.tsv`, with the word why it cannot be yet, and in `front.tsv` | take the word out, last of all |

What could come first and by itself: 3 (nothing else can be tried without it), then 6 by looking, then 5. China 1939 needs least of the sea and would be the first of the two; Japan needs 2.
