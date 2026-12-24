# A war economy for each playable country

Step A of [countries.md](countries.md), section 4. Agreed on 22 December 2026. **Built: all six countries at every start that can be played, for their player** (`tools/nation/country_FR.py`, `country_FR36.py`, `country_GB.py`, `country_GB36.py`, `country_SU.py`, `country_IT.py`, `country_ES.py`; `data/countries/<ID>/economy`, `data/countries/economies.tsv`).

**One engine, not two.** Step A is `nation::Economy`, the engine of Germany, on a small folder of data. A script makes that folder out of `accounts.tsv` and Germany's: what the accounts give (steel, coal, oil, currency, men, floors, stocks) takes the place of
Germany's figure; what they do not give (steel in a rifle, months to build a plant, hands to a tonne) is physics or borrowed, and every borrowed row says `borrowed`. Step B replaces borrowed rows by the country's own, one table after another. So nothing built for A is thrown away, and
saves, forecasts, papers, the urgent programme, rationing and the tests are there from the first day. What is lost is simplicity: five small folders have to be fitted, by `out/economy --fit`, to what `accounts.tsv` says history made.

| Account | In the engine | What fills it, what empties it |
|---|---|---|
| Steel | `Steel`, eight uses, quotas and arrears | Works, by coal and ore; purchases |
| Coal | `Coal` | Mines, purchases; steel, power, railways, homes |
| Oil | petrol, diesel, fuel oil, avgas shown as one and kept as four | Wells, refineries, purchases by a route at sea; forces, civil life |
| Currency | the two purses of `trade.cpp` | *Free:* gold and dollars. *Bound:* what is paid in goods or in one's own money |
| Men | cohorts, the forces, six groups of works | Classes called up; losses; back to the works |
| Floor | ammo and guns; tanks and lorries; aircraft; ships | Building, with months of delay; machine tools |

**What the player turns, on the first day of a quarter,** on one sheet: steel by seven offices as today; purchases abroad by four (raw materials, oil, food, weapons); men called up in the quarter; new floor by branch; one programme that goes before all others; and in the branches guns or shells, fighters or bombers. All
else follows history's policy until he touches it. Papers ask for the rest, from `questions.tsv`. In between nothing has to be done.

**What reaches the troops.** The player's country gets what Germany has: depots at its fronts with shells, fuel and men, tanks and aircraft handed out to who is short, divisions raised by its plan. `Campaign::home` becomes a list of countries with an economy: Germany always, the player's beside it.

**What differs is data:**

| Country | What its rows say |
|---|---|
| France | The floor is used in one shift until late; aircraft bought in America (a route that brings a design, for free currency); regions: with the north and Lorraine gone it is over |
| United Kingdom | The free purse in dollars, the bound one in sterling; almost everything comes by sea, so `Economy::flow()` and the convoys decide; an army that grows by causes |
| Soviet Union | Regions far apart; works of a region can be moved east at the price of months; wagons are the narrowest place; hardly any purse |
| Italy | Little coal, oil and scrap of its own; coal by sea, later by rail from Germany; stocks that last months |
| Spain | Less grain than it eats, oil by one route and at one seller's pleasure, a debt, and three years of war on its floor and railways |

New in the engine, for all of them: a route that brings weapons; a region whose works can be moved; names of offices, currency and fronts out of `words.tsv`. Germany's folder has no such rows, so Germany stays what it is (test: the same hash).

**Content.** Forced labour, camps and requisitions are no row that pays: where they carried a part of the output the report says so, from the record, and no dial moves it. Loans, seized gold and colonial goods are named with their owner.

**Order.** France at both starts, then Britain, the Soviet Union, Italy, Spain. A country is ready when its output of 1936 to 1941 under history's policy is within a fifth of `accounts.tsv` where the source is sound, each fitted number is marked, and a change of each dial can be seen in the troops within a year.

**Decided.** All five run on this engine whoever plays, switched on one at a time in `data/countries/economies.tsv` (`player` or `always`), each with Germany's war beside it in eight paired seeds or more. Until then such a one of the six gets men back at a rate a day, never tanks, guns or aircraft, and its shells have no end; for all the others see "Everybody" below;
`data/nation/nations.tsv` is read by nothing but a test. A day of one economy takes some 0.05 ms, five more are not felt.

**In the campaign.** `Campaign::books(nation)` is the country's own: null while it keeps none; `home` stays Germany's. The others do not raise divisions yet (`Country::raises`): those that the calendar or a cause brings are manned and armed out of its depots as far as these go (`Economy::enrol`). Its fronts are the four sides
of its capital, by the capitals of its neighbours. `Economy::trades()`: it buys abroad in war too, weapons among it (a route whose good is a design). An answer from the desk is `nation::decree(economy, key, value, until)`.

**France, what is put in and what comes out.** Fitted to `accounts.tsv`: the shares of steel and floor, the floors and the workers of the first day. So that tanks, shells and aircraft of September 1939 to May 1940 are within a quarter of history says nothing about the engine. That output triples by May comes from workers who
come back into the works month by month; history had that, and more shells in March than the books can follow. What counts (`test_economy`): without tankers half the petrol is gone by June, without Lorraine half the steel, and tanks put before all else are a tenth more.
Weak: of 206 rows of `start.tsv` some 90 are borrowed and 97 ours or worked out by us (the report says so: `weak` in names.tsv); stocks of oil and steel, field guns and shells before the war are ours.

**Britain, what is put in and what comes out.** Fitted to `accounts.tsv` and `accounts_more.tsv`: the shares of steel and floor, the floors and workers of the first day, and the part of the food that is paid in dollars (`free_food`), so that the gold is nearly gone by the end of 1940. 75 of 85 of these figures are within
20 per cent, which says nothing about the engine; the great summer of aircraft of 1940 is a third too low even so. Lend-Lease comes by its date (row `invisibles_free`) and not by what Britain or America does. What counts (`test_economy`): without tankers the petrol goes, without its greatest steel region the steel,
tanks before all else are more tanks, and people eat what comes in month by month. Weak: the yards know submarines only, so the ships Britain builds are steel without a number; 86 of 206 rows of `start.tsv` are borrowed.

**France from 1 January 1936.** Put in, not found: the steel of each month (curve `market`, what the home market orders of the works), and the gold of the Bank (curve `invisibles_free`). Fitted: steel and floor by branch, so that tanks and aircraft of the years are there. Nothing of that says anything about the engine. New rules, for every country that has the rows:
- `market`: before a war the works make what is ordered; the state's arms come on top. Credits for arms in 1936 lift the works a little out of the slump of 1938.
- `week`, hours at the works (36 to 66, 48 is the measure): a bench stands still when its man goes home, of an hour less a fifth is made up (ours); mines and furnaces take more men instead, as long as there are men without work. An hour at home counts for civil life. Forty hours to the end instead of the decrees of November 1938: an eighth fewer aircraft in 1939.
- `money`, what a unit of the money is worth in gold, thousandths of the first day: dearer than history's it sells less and drives gold out (`flight`), cheaper it brings both back and prices rise. A franc that is not devalued at all leaves next to nothing of the gold by September 1939. The measures are ours. The pages count in the francs of the month.
Weak: shells in store of 1936 are found by nobody and are ours; the three armies' bookkeeping (what is spent, what is owed) is coarse; 104 of 263 rows are borrowed.

**What the player's answers do to a dial.** A dial has a value that would hold by itself (history's of that day, or that of his own plan) and what his answers make of it until a day: `decree()` a value of its own, `tilt()` so many per cent of what holds without it, two of them one on top of the other. When the day comes nothing is written back. What he moves
on the page and signs ends the answers to these dials. `week` and `money` are the government's: they follow history also for one who has his own plan. `dial()` tells both values.

**A start in peace and its war.** Once war has come, on whatever day, the country takes the decisions of its own war from that day on (`Files::called`: ../choices_history.tsv), has the curves of trade of its war, and what the row `war_shifts` says of its floor: France worked one shift in peace (ours, 1.45). Beside the start of 1939, November 1939 to May 1940,
a France begun in 1936 makes 4 per cent more steel, a fifth to a third fewer shells, as many tanks, up to two fifths more aircraft in winter; it has 7 per cent less gold. The shares of `war_shifts` and of the market of September 1939 were chosen while looking at that comparison.

## The Soviet Union, Italy, Britain of 1936, Spain

One script each, `country_SU.py` and `country_IT.py` for both starts out of the same monthly lists. They begin in peace: `like` names Germany's start of 1936, whose list of rows they have. `tools/nation/country.py`: `spread()` makes a smooth line by month out of the sums of years and quarters.

**How near.** What was made from the first day to the end of each half-year, against the accounts, history's decisions and nobody else's. It is fitted (steel and floor by branch) and proves nothing about the engine; it says that the armies stay what they were.

| Start | Within | More |
|---|---|---|
| Soviet Union 1936, to June 1941 | steel, coal, field guns 5 %, tanks 9, aircraft 12, heavy and anti-tank guns 12, lorries 6 (19 in spring 1936), shells 7 | tanks of 1937 alone + 33 %: works do not shrink so fast |
| Soviet Union 1939, to June 1941 | coal, heavy guns, lorries, shells 4 %, aircraft 6, steel 9, tanks 10 | field guns + 15, anti-tank guns + 17 by June 1940, 3 from then on; first quarter of 1941: a quarter too few, while the works change to new models |
| men of its army, ten dates 1936 to 1941 | 4 % | called classes, and who was called back (`recall`) by MELT |
| Italy 1936, to December 1941 | steel 4 %, aircraft 6, field guns, lorries 9, shells 2; gold 10 | coal from abroad - 34 % in the first half of 1936, - 20 by its end, for want of money; tankettes + 25, later + 18; anti-tank guns begin a year late: - 57 by June 1937, - 12 by the end of 1938 |
| Italy 1939, to December 1941 | steel 4 %, coal 6, aircraft 8, guns 11, lorries 8; its fuel oil 1941 as it ran out | tanks + 21 % by December 1939, - 23 by June 1940, - 10 at the end; gold - 13 |
| men of its army, four dates | 4 % | |
| Britain 1936, to August 1939 | steel, coal, lorries 6 %, gold 8, army 4 | aircraft + 15 %, shells + 22 in 1937; tanks + 50 to 1937 (five a month for three and a half), none in the spring of 1938; no heavy anti-aircraft guns before 1938 (the accounts have one in ten months) |
| Spain 1939, to December 1941 | coal 5 %, steel 8, petrol 8, shells, wagons 3 (13 at first), army 3 | grain from abroad - 12 to - 19 %; what few aircraft there are + 30 |

After June 1941 the Soviet books are a sketch: guns and shells of the summer a third too few, aircraft of the third quarter as well; steel of 1942 by the course of that war some 500 to 650 kt a month (672 in history), tanks half of history's 24,000. How far the enemy comes decides more.

**Rules that came with them,** each a row or a column of data, none a country's name. A country without the row is what it was, to the last bit (`out/economy` prints the state).

| Row | What it does |
|---|---|
| a month below nothing in `routes.tsv` | goods or weapons go out of the stores, sold (`price`) or given (0): grain and oil for Germany, tanks for Spain, lorries for farms and towns. Of goods no more than half of what is in store; weapons go from the works before the army gets its share, as much as was finished that day, or out of the stores |
| `dial` in `routes.tsv` | how much of a route is wanted is a dial, `route.NAME`, thousandths of what history had, 0 to 3000. Trade has a line for each such way |
| `trains_usual`, `war.trains_usual` | wagon loads a day the campaign asks for the garrisons of the whole country, beside `loads_army`; 1,500 without the row, which is Germany's |
| `planned` | the plan divides the steel from the first day; there never is a market for it |
| `targets.tsv` | what the state's plan asked for in a year; the report sets what was made beside it. No rule reads it |
| `from_land` | when nobody is idle, so many a month leave the farms for works and towns; who has no work goes home to the village |
| `recall` in `events_history.tsv` | how many of the reserve a small war or a crisis has under arms; with `war` only while that country is fought |
| `war` with a country in the last column | only a war with that one is the great war that ends the peace of the books. The war with Finland does not |
| `called_most` | how many a general call-up takes at once; the month's call-up then takes the rest of the reserve first |
| `trucks_home` | what the standard of living loses if his own trade and farms get no lorries: who keeps them for the army pays for it at home |
| `gold_from` | gold steps in for what clearing cannot pay, once no more than so many thousand marks are left there: 8 for Moscow, which paid in gold; 0 for Rome, London and Madrid: never. Without the row 1, which is how Germany and France were fitted; there it happens by a hair, and should be made plain when they are fitted again |
| `volunteers`, `called_at`, `class_before`, `week_usual` | who comes month by month because he wants to; the age of the class; two classes with the colours on the first day; the week people are used to |
| `choices_war.tsv` | decisions of its great war, counted from the day it begins. If it says nothing of steel, they lie on top of the calendar's |
| `moves` in `regions.tsv`, `move_months` | works that are taken down when a region is lost and work again elsewhere |
| `by_region` | with a region go its people, hearths and loads |
| `away.FRONT.WHAT` in `events_history.tsv` | what a war beyond the map eats: Ethiopia, Spain, the river in Mongolia |
| `officers` in `events_history.tsv` | officers thrown out, locked up or let back |
| `hoard_fueloil` and the like, curve `power`, `home_prices`, `tanks_worn`, `coal_by_floor` | months of use laid by before less is ordered; coal for power by month; what arms cost at home; tanks worn out in peace; coal that grows with the works |
| `turns`, `offer`, `since` in `types.tsv` | what a player can turn a division into and raise, from which day. Germany's list alone still stands in `build.cpp` |
| `forced`, `holder`, `labour` in `names.tsv` | the report's words for those in the curve `foreign`: below |

**Forced labour.** The prisoners of the NKVD (ZEMSKOV) and of Franco's army and courts (FUNES, INE43) are in the curve `foreign`: they work in these books as they did, by the calendar, 1.2 to 2 million in the Soviet Union, 55 to 80 thousand in Spain. No dial sets them, no decision changes them and a test makes
sure of it. The report says each month how many, who makes them work, at what, and what share of the hours in each trade is theirs; how they divide between trades is ours. The million in settlements they may not leave, the levies in the colonies of France, Britain and Italy, and the gas in Ethiopia are in the record and
in no sum here. The hunger of the winter of 1936 to 1937 comes out of the harvest (55.8 Mt): bread falls to 77 in a hundred; that of Spain is there from the first day, 65 to 80. What people died of it the record says.

**Weak.** Shells in tonnes are everywhere rounds of the sources times weights of ours. Stocks of the first day, floors, prices and how a year divides into months are ours. The Soviet market of goods and the farms' own bread are not told apart. The gold of Spain comes to Moscow by its day (5 November 1936), whatever becomes of that war here.
Italy's classes come in October, not in spring. Britain's tanks of 1936 are fewer than the smallest share of a floor. Spain's works for arms are guesses of the accounts.

## Everybody

The six have folders. **Every other country of the chart has its books by one rule**, out of one row for each start: `src/nation/lands.cpp` makes in memory the same tables a folder has, for any day, and `load()` reads them as if they lay on a disk. No country's name stands in the code.

| Table of `data/countries` | What |
|---|---|
| `lands_economy.tsv` | people at work, coal, ore, steel, oil, harvest, metal trades, railways, exports, gold, what the forces cost, trained men: 1 January 1936 and 1 September 1939; between them a straight line. The head says which columns have sources (League of Nations, Imperial Institute) and which are ours |
| `lands_arms.tsv` | the weapons it had and made, a month |
| `lands_trade.tsv` | what it bought and sold, from whom and to whom |
| `lands_regions.tsv` | where its works stand: with the towns the works are lost |
| `lands_sellers.tsv` | weapons that could be bought abroad: model, seller, price, months to the first, how many a month, from when until when |
| `lands_words.tsv`, `lands_front.tsv` | how its books speak; what the front page says |

- **How it is reckoned.** Everything balances on the first day: coal, steel, copper, light metal and bread that come in are shared out so that history's output is made of them; hands follow from what is dug and made; what the exports earn beyond the lines of the table buys cotton, machines and all else. The divisions are those on the chart, kinds that are alike taken together, thirteen at most; small arms by the head. `out/test_lands` runs a year of each country alone at both starts; `out/test_lands show Poland 1939-09-01 DIR` prints one by month and writes its tables for `out/economy --data DIR`.
- **Whose.** The player's from the first morning. Others' when they go to war or call up their men for a crisis (`Campaign::moreBooks`), from that day; all others are what they were. `WW2_NO_LANDS=1`: only the player's.
- **The minister** (`Campaign::minister`) looks after each of them that the computer leads, once a week, spread over the days: floor and steel to what the troops lack, more men called up when they are missing, one order abroad at a time for a fifth of what may be spent.
- **Ways of trade** (`reach()`, once a week): a partner who is an enemy, has fallen or trades no more brings nothing; the others make up a third of it; what goes by sea comes as safely as the seas are.
- **Weapons ordered abroad** (`order()`, `deliver()`, page Trade, part 32 of the save): a third is paid on the day; the first come after the months the works took, then so many every thirty days, by the way there is (`laneTo`); a seller who goes to war for himself keeps the rest. Whether a government lets them go is `wouldArm()`, a sum that can be read.
- **In a file** such books stand whole, tables and all. So a saved war opens whatever has changed in the tables since. A war from before there were any gets the player's on its next evening.
- **Weak.** Hands, floors, stores, budgets and all of `lands_arms.tsv` are from memory or ours. A new model of its own comes only by its row. Ships are steel without a number. Luxembourg, which had no army, has no row; Egypt, Iraq, Iran and Arabia go with Britain's wars and have none. Spain of 1936 has none, for it is soon two.

## Japan, 1936 and 1939

`tools/nation/country_JP.py`, both starts out of the same lists; `data/countries/JP/accounts.tsv` with its sources. **Kept by the tests alone** until Asia has its ground: Japan has no line in `economies.tsv`, and `links.tsv` has only the towns of its regions.
The best of it is the American survey of 1947 (coal, ore, scrap, steel, aluminium by year and place, read as page images). The survey's own report on oil could not be opened: oil by year is half memory, how it divides into petrol, diesel and fuel oil is ours.
- **The war in China does not end its peace,** as Ethiopia did not end Italy's: it eats shells, petrol, lorries and men (`away.west.*`) and keeps reservists under arms (`recall`). The war with America, Britain or the Netherlands does: from that day the routes over the sea are shut.
- **Oil** is 4.5 million tonnes in store in 1936, 7 in 1939; four fifths of what comes is American, and `route.oil_america` and its like stand still when the oil is stopped. At war the fuel oil lasts about a year without wells.
- **Two purses:** what goes to Manchuria and occupied China is paid in yen and buys nothing elsewhere; cotton, scrap, copper, machine tools and oil cost dollars.
- **Korea, Formosa and Manchuria** are routes (rice, coal, pig iron) that are paid in yen, because Japan rules there; who grew and dug it is in the record. Koreans brought over by quota from the autumn of 1939 are in the curve `foreign`, by the calendar, in nobody's hand, and the report names who makes them work.

| Start | Within | More |
|---|---|---|
| Japan 1936, to 1941 | steel 8 %, coal 13, coal from abroad 11, tanks, lorries, shells, aircraft 6 (a fifth too many in 1936), men of its army 5, fuel oil in store 9 | imports +22 to +31 % in 1936 and 1938; gold 50 % too high at the end of 1938; aluminium a fifth to a third too little from 1939 on |
| Japan 1939, to 1941 | steel 12 %, tanks, aircraft, lorries, shells 3 % from 1940 on, fuel oil 8 | guns and tanks of the first four months +40 to +80 %; coal +14 to +21 |

Of 263 rows of `start.tsv` 74 are borrowed and most others ours. Weak: stocks, floors, lorries before 1940, the shares of the months, ships (counted in destroyers).

## China, 1936 and 1939

`tools/nation/country_CN.py`, two starts of two countries: in 1936 all of China but Manchuria and Jehol, in 1939 the fifteen provinces that Chungking held. `data/countries/CN/accounts.tsv` with its sources. **Kept by the tests alone** until Asia has its ground, like Japan's.

- **The first is fitted to June 1937 and no further.** What the war takes it takes on the map, region by region; the towns stand in `links.tsv`. The second begins at war (`war`, Japan, on its first day).
- **Few works, and they make few things.** Rifles, machine guns, mortars, cartridges, hand grenades; no gun, no tank, no lorry. What the arsenals made from 1937 on is known by their own archives (CN_ZHANG). A grenade of cast iron takes less steel than a shell: `steel_shell`, `copper_shell` are its own.
- **Everything else comes over the roads,** and each kind is a route with a dial: petrol, steel, powder and lorries by the tonnes of `data/world/china_in.tsv` (how these divide by goods is ours), aircraft, guns and machine guns from Moscow at price 0, on credit. The lorries wear out by a route of their own.
- **The governors' armies are in no sum here.** Kwangsi, Yunnan, Shansi and the others are powers of their own; the books count the armies that stand under Nanking and Chungking. He hears of the others and can ask them; no dial orders them.
- **Recruits.** The dial counts those who reached a division and stayed: 38 thousand a month, of some 160 thousand who were taken by the lists (Ho Ying-chin's count, from memory). The difference is people, and they stand in the record, not in a row.
- **Money.** Silver and paper: 1936 the yuan at 29.75 cents and a reserve that grows; 1939 the money is set anew at its worth of that day, and melts. Prices of goods in yuan the engine does not know; what the hunger for paper did to a teacher's pay is in the questions and letters.

| Start | Within | More |
|---|---|---|
| China 1936, to June 1937 | coal, steel, ammunition 6 %, exports, imports 8, reserve 5, machine guns, rifles 16, army 2 | aircraft put together at Hangchow + 39 % in 1936 |
| China 1939, to December 1941 | coal, steel, ammunition 7 %, rifles and machine guns of 1940 and 1941 7, exports 14, army 11 | rifles of the first four months + 33 %, the reserve of the end of 1940 + 37 % (its number is ours) |

Weak: coal and steel of Free China are from memory (the handbook of 1943 gives the south-west and index numbers); the trade of Free China is ours; people at work are a guess about a country that nobody had counted. 71 of its rows are borrowed.
A month of less than a thousand tonnes is shown with one decimal in the report (`kt`, `src/nation/report.cpp`), for every country.

## How a country is added

Done: Germany, France, Britain, the Soviet Union, Italy (1936, 1939), Spain (1939; the one of 1936 cannot be begun).

1. **Read** `data/countries/<ID>/accounts.tsv` and `accounts_more.tsv` (keys in `ACCOUNTS.md`; read by a second person), `record.tsv`, `UNPROVED.md`. Nothing is guessed: what is not there is `ours` and says so.
2. **Write** `tools/nation/country_<ID>.py` after `country_GB.py` (at war) or `country_FR36.py` (in peace); `country.py` has the pieces. It writes `data/countries/<ID>/economy/`, for a start in peace the folder `1936-01-01` below it. Never edit the written files. The order in which it pays to work: models with prices, what was made by month,
   first day (stocks, works, floor, men), routes with their `sea` (data/oob/sea_routes.tsv; another country's name would tell him of its losses), curves, kinds of division, cohorts, decisions, history, names, record.
3. **Fit** steel and floor: `out/economy --data data/countries/<ID>/economy [--start 1936-01-01] --fit`, then without `--fit` for the comparison. Set floors and workers of the first day so that most branches are within a fifth. A fit is a fit and counts among no marks. Look at `--series steel,ration,comfort,stock.coal,exchange,idle` to the end of the span: hunger, empty
   stocks and a purse that overflows are the usual faults, and one can hide another (Britain's gold fitted until its hunger was mended).
4. **Map**: `data/countries/<ID>/links.tsv` (kinds of division of data/oob, also those of 1936, and towns of each region; no hyphen in a town's name), a line in `economies.tsv` with `player`, the last column of `choose.tsv`.
5. **Test**: add the ID to the loops in `test_economy.cpp` and `test_govern.cpp`, a script like `tools/dev/britain-test.txt`. A start in peace also runs into the war and is laid beside the start of 1939 (test "France's war out of 1936"). Read the whole report of a month in peace and in war as the player would: no sentence of another country's.
6. **For everybody**: `always` in `economies.tsv`, by itself, with eight pairs of seeds: `out/peace --start 1939-09-01 --west 1940-05-10 --until 1940-09-01 --seed N --books`, `WW2_GAME` names a folder with another `data/`. Nobody attacks in the west without `--west`.

**Traps.** A borrowed row that is physics and not size must not be scaled (ore in a tonne of steel). A curve keeps its last value for ever. A start in peace needs what holds in its war (`war.*` rows, `war_shifts`). `week` and `money` stand on no page. Names of files changed on one machine reach the other after some seconds. A slow day: `out/peace --slow 5` prints
where the time of the next day goes.

**What each still needs of the engine.** Britain (1939): kinds of ship in place of `Warship` (agreed with navy: capital, cruiser, destroyer, escort, boat, merchant; a column `class` in designs.tsv, `finished()`, `yards()`; by the list come only ships laid down before the start), and its routes at the level of peace: they hold the imports of the war years, and navy's convoys now take the
shortage of autumn 1939 off a second time (a third of its petrol in September). Lend-Lease as an act, for the Soviet Union too (its routes `aid_*` open with a war against Germany). Soviet Union: a word for the works in the west before they are lost (stay, go, burn); now a part goes by itself. Spain: buying arms in Germany; debts that somebody asks for.

**Decisions first (the owner, 22 December).** Rather two or three questions a month whose result is seen soon than more rows. Proposal for Britain 1936, not agreed: fighters or bombers this quarter (seen: squadrons in three months); a shadow factory now or aircraft now; ship or division, what the yards and the Treasury give up for it; guns against aircraft for London or for the army;
what is bought for dollars this month: machine tools, oil, aircraft; how fast the Territorials get weapons. Each is a `tilt()` for some months with its price beside it, and the page then shows by how much the month came out otherwise.
