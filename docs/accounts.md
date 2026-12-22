# A war economy for each playable country

Step A of [countries.md](countries.md), section 4. Agreed on 22 December 2026. **Built: France and Britain at war from September 1939, and France in peace from January 1936, for their player** (`tools/nation/country_FR.py`, `country_GB.py`, `data/countries/<ID>/economy`, `data/countries/economies.tsv`).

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

**Decided.** All five run on this engine whoever plays, switched on one at a time in `data/countries/economies.tsv` (`player` or `always`), each with Germany's war beside it in eight paired seeds or more. Until then a country gets men back at a rate a day, never tanks, guns or aircraft, and its shells have no end;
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

## How a country is added

Done: Germany (1936, 1939), France (1936, 1939), Britain (1939). Next in this order: Britain 1936, Italy, the Soviet Union, Spain 1939 (Spain of 1936 cannot be begun). An hour or two each.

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

**What each still needs of the engine.** Britain: kinds of ship in place of `Warship` (agreed with navy: capital, cruiser, destroyer, escort, boat, merchant; a column `class` in designs.tsv, `finished()`, `yards()`; by the list come only ships laid down before the start), and its routes at the level of peace: they hold the imports of the war years, and navy's convoys now take the
shortage of autumn 1939 off a second time (a third of its petrol in September). Lend-Lease as an act. Soviet Union: works of a region that move at the price of months; its camps are in no sum, the report says from the record what they carried. Italy: coal by sea, from 1940 by rail from Germany. Spain: debts, oil at one seller's pleasure, accounts by `side`.

**Decisions first (the owner, 22 December).** Rather two or three questions a month whose result is seen soon than more rows. Proposal for Britain 1936, not agreed: fighters or bombers this quarter (seen: squadrons in three months); a shadow factory now or aircraft now; ship or division, what the yards and the Treasury give up for it; guns against aircraft for London or for the army;
what is bought for dollars this month: machine tools, oil, aircraft; how fast the Territorials get weapons. Each is a `tilt()` for some months with its price beside it, and the page then shows by how much the month came out otherwise.
