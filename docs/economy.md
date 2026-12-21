# The war economy

`src/nation/` runs Germany's economy one day at a time from 1 September 1939. It is a library without graphics or
clocks; only `load.cpp` reads files, and the sheet on screen is in `src/nation/layer/`. Design: section 8 of
[design.md](design.md).

    out/economy                              the historical decisions, set beside the sourced figures
    out/economy --report --month 1940-05     the monthly report in words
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
  names whichever did. Moving floor to another branch takes four months and loses 12 %; a new model idles its part of a
  shop for two months and costs more work until enough have been built. Ships take 10 to 13 months.
- **People** are six groups of German men and women. Call-ups take men from all of them, by birth year. Workers sent
  to the arms works count half until they have learnt.
- **Fuel** is made, imported or captured, and issued day by day: a slice of the stock, by shares.
- **Routes** bring ore, oil, grain, copper and rubber. The British blockade shuts five of them on 3 September 1939; ice, the
  fighting at Narvik, the attack on the Soviet Union and Romania's change of side shut others. Most must be paid for with steel.
- **Divisions** take men, weapons and lorries out of the depots, train for weeks, and go to the front.
- **Civilian life** is food, goods, trades, warmth and fuel. When it falls too low, work slackens.

## Forced labour, plunder and persecution

Foreign workers and prisoners of war were part of this labour force, most by force. Their number is read from
`curves.tsv` by the calendar. No decision, conquest or loss changes it, no key sets it, and a test makes sure of that. The
monthly report states it every month, together with what was done to people at that time (`facts.tsv`, with sources). The
rules never read that file. Fuel, copper, rubber and wagons taken from occupied countries are events, marked as such.

## For the campaign

Keep one `nation::Economy`. Each morning fill a `Demand` (by front: shells by class, petrol, diesel and aviation spirit
used; replacements and equipment wanted; dead, wounded, equipment lost or broken; wagon loads for troop trains) and call
`day()`. The `Supply` says what arrives at each front that day, how many sorties fuel and machines allow by mission,
which divisions are ready, and how many metres of track the railway troops relaid. When the war changes something, call
`route()`, `hold()` (a region, in thousandths), `seize()`, `bomb()`, `refit()` or `lose()`. `Replay` in `load.cpp` shows all of
it done from a file. Units are at the top of `nation.hpp`.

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

Steel, ammunition, tanks and aircraft stay within 20 % of the sourced yearly figures up to 1943. This is no proof:
our constants and the shares marked `fit` were chosen so that it would. It shows that the rules can carry the
historical war with one set of shares that add up to a whole, and gives a base from which other decisions depart.

Known faults:

- Ore stocks run 50 to 70 % under the sourced figures from late 1940, stocks of aviation spirit 35 to 55 % under from late 1941 (70 % at the end of 1944).
- Weapons by the quarter can be 50 % off: the sharp cut of late 1941 comes too late.
- No monthly figures for steel, ammunition or most tank models were found for 1939 to 1941; those are compared by the year. Ammunition late in 1939 is our estimate.
- Nickel, tungsten, chrome and manganese, money and prices, and the work of occupied factories are not followed.
- Germany's divisions are not lost when the economy runs alone. British tanks and guns, and all shells and men of the other powers, are ours.
- The names ending in `_S` in `sources.tsv` were seen only as others quote them. Tooze, Wagenführ, Eichholtz and Müller-Hillebrand should be checked in the books.
