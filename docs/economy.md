# The war economy

`src/nation/` runs Germany's economy one day at a time from 1 September 1939. It is a library without graphics or
clocks; only `load.cpp` reads files, and the sheet on screen is in `src/nation/layer/`. Design: section 8 of
[design.md](design.md).

    out/economy                              the historical decisions, set beside the sourced figures
    out/economy --report --month 1940-05     the monthly report in words
    out/economy --series power,armed,comfort any figures by month, tab-separated
    out/economy --shops                      factory floor by branch and what held each one back
    out/economy --set floor.tanks=120        hold a decision from the first day; --keys lists them all
    out/economy --fit                        find again the shares that follow history (rewrites choices_history.tsv)
    out/test_economy                         the checks
    out/ww2, then tap E                      the sheet; WW2_ECONOMY=1940-06:1 opens it at a month and page, for pictures

## How it works

- **Coal** comes from regions, by rail. It feeds the railway, power, steelworks, synthetic oil, exports and stoves.
- **Steel** needs coal, ore, workers and wagons. 72 % leaves the mills as finished steel and is shared out over ten uses.
  A branch keeps 35 days' worth; the rest goes back.
- **Shops** are the floor of the metal industries, in Reichsmark of work a month at 1939 productivity. What a shop makes
  is work divided by price, unless steel, copper, light metal, rubber, powder, coal or hands run out first; the report
  names whichever did. Moving floor to another branch takes four months and loses 12 %. No branch grows by more than 8 %
  a month and a small allowance, and past 38 % of the whole industry only a third of new floor counts: tools, foremen and
  plate do not follow at will. A new model idles its part of a shop for two months and costs more work until enough have
  been built. Ships take 10 to 13 months.
- **The civilian branch** supplies machines and repairs for all industry, stores without a line of their own (radios,
  optics, bearings, clothing) for the forces, and what households buy. Short of machines, works wear out; short of stores,
  weapons, tanks, lorries, aircraft and ships come out slower.
- **People** are six groups of German men and women. Call-ups take men from all of them, by birth year, nobody under 17;
  of those under 19 or over 40 half cannot go to the front. Skilled men can be kept at work, but when the army gets too few
  who know a trade it has to teach others first. Workers sent to the arms works count half until they have learnt.
- **Fuel** is made, imported or captured, and issued day by day: a slice of the stock, by shares. Lorries, buses and tractors
  at home need theirs: without it wagons are not unloaded, workers arrive late and the harvest suffers.
- **Shells** are counted in six classes. A front short of one class is worse off than the total says. A little over 1 % of
  the store goes every month in training, spoils, or is lost in retreats.
- **Routes** bring ore, oil, grain, copper and rubber. The British blockade shuts five of them on 3 September 1939; ice, the
  fighting at Narvik, the attack on the Soviet Union and Romania's change of side shut others. Most must be paid for with steel.
- **Divisions** take men, weapons and lorries out of the depots and train for weeks. They wait for 85 % of their weapons;
  after half as long again they go with 60 %, and the news says they are weak. Sent half trained, they lose more men.
- **What the army is worth** is said in full divisions: their number, times men, weapons, shells and fuel, and training
  against what they should have. The weights are ours. Aircraft count as far as they get spirit.
- **Civilian life** is food, goods, trades, warmth and fuel. When it falls too low, work slackens.

## Forced labour, plunder and persecution

Foreign workers and prisoners of war were part of this labour force, most by force. Their number is read from
`curves.tsv` by the calendar. No decision, conquest or loss changes it, no key sets it, and a test makes sure of that. The
monthly report states it every month, together with what was done to people at that time (`facts.tsv`, with sources). The
rules never read that file. Fuel, copper, rubber and wagons taken from occupied countries are events, marked as such.

## For the campaign

`src/campaign/economy.cpp` does this; [campaign.md](campaign.md) says how. In short: keep one `nation::Economy`. Each day fill a `Demand` (by front: shells by class, petrol, diesel and aviation spirit
used; replacements and equipment wanted; dead, wounded, equipment lost or broken; wagon loads for troop trains) and call
`day()`. The `Supply` says what arrives at each front that day, how many sorties fuel and machines allow by mission,
which divisions are ready, and how many metres of track the railway troops relaid. When the war changes something, call
`route()`, `hold()` (a region, in thousandths), `seize()`, `bomb()`, `refit()` or `lose()`. `onTheWay()` says what has left the depots and not arrived; `ask()` fills in the weapons the army is short of, `decide()` takes
history's decisions of the day. `Replay` in `load.cpp` shows all of it done from a file. `save()` and `load()` keep the whole state. Units are at the top of `nation.hpp`.

The other powers are a calendar (`Schedule::on(nation, day, held)`): men, tanks, aircraft, guns and shells as monthly
rates, whole divisions on their day. `held` is the part of its industry a nation still has.

## For a screen

`Economy::months()` holds the books of each finished month and `now()` the running one: made, imported, used and in store by
material, built and lost by model, steel by use, floor by shop, fuel asked and given, people by group, and for every shop how
many days each limit was the tightest. `policy` is what the player set; change a copy and give it to `project()` to see what it
would do. `list()` and `set()` reach every decision by name.

## Files in data/nation

Every row names a key from `sources.tsv`; `ours` means we made the figure up to make the rules work.

| File | Holds |
|---|---|
| `sources.tsv` | Sources: title, where, licence, confidence |
| `history.tsv` | What really happened, to compare with. Only `--fit` steers by it |
| `start.tsv` | Stocks, plants and people on 1 September 1939, and the constants of the rules |
| `designs.tsv` | Models: date, price, metals, building time, pieces at the start |
| `regions.tsv`, `routes.tsv` | Where plants stand; what comes in and how |
| `types.tsv`, `cohorts.tsv` | Establishments; births by year |
| `curves.tsv`, `pipeline.tsv` | What changes with the calendar; plants already being built |
| `choices_history.tsv` | Germany's decisions. Rows with source `fit` were found by `--fit` |
| `events_history.tsv` | The war as it went, for running alone |
| `nations.tsv`, `facts.tsv` | The other powers; what the report says |

## How close it comes, and what that is worth

Steel, ammunition, tanks and aircraft stay within 20 % of the sourced yearly figures up to 1943 (aircraft of 1944 are 25 % under). This is no proof:
our constants and the shares marked `fit` were chosen so that it would. It shows that the rules can carry the
historical war with one set of shares that add up to a whole, and gives a base from which other decisions depart.

## Decisions

`out/test_economy` holds each decision of design.md, section 8, at its extremes for the whole war and checks that they lose:
no call-ups or all of them, nothing for civilians, tanks, aircraft or ships alone, no exports, building, wagons or civil fuel,
the wrong shells, twenty Panzer divisions a month, recruits sent half trained. It also runs six different plans that hold
together (as history, tanks, aircraft, U-boats, guns and shells, a calm home), checks that each is best at its aim, and that none
is better than another in everything.

## Known faults

- Ore stocks run 30 to 55 % under the sourced figures up to 1942 and are three times too high at the end of 1944, stocks of aviation spirit 37 to 47 % under from late 1941 (74 % at the end of 1944).
- About 600,000 t of copper came from occupied countries (SCHERNER, our reckoning). The report says so; the rules do not follow it, so copper is tighter here than it was.
- Too much ammunition is left over: 3.3 million tonnes at the end of 1944. Output has a source, the use by the army from 1942 has one; what flak and bombers used is ours and probably too low.
- The field army is short of a third of its men from autumn 1944; how short it really was we have not sourced.
- Weapons by the quarter can be 50 % off: the sharp cut of late 1941 comes too late.
- No monthly figures for steel, ammunition or most tank models were found for 1939 to 1941; those are compared by the year. Ammunition late in 1939 is our estimate.
- Nickel, tungsten, chrome and manganese, money and prices, and the work of occupied factories are not followed.
- Germany's divisions are not lost when the economy runs alone; in the campaign they are.
- Crimes, foreign workers and bombing follow the calendar even when the campaign goes another way; the report says so.
- British tanks and guns, and all shells and men of the other powers, are ours.
- The names ending in `_S` in `sources.tsv` were seen only as others quote them. Tooze, Wagenführ, Eichholtz and Müller-Hillebrand should be checked in the books.
