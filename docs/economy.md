# The war economy

`src/nation/` runs Germany's economy one day at a time from 1 September 1939. It is a library without graphics or
clocks; only `load.cpp` reads files, and the sheet on screen is in `src/nation/layer/`. Design: section 8 of
[design.md](design.md).

    out/economy                              the historical decisions, set beside the sourced figures
    out/economy --report --month 1940-05     the monthly report in words
    out/economy --series power,armed,comfort any figures by month, tab-separated
    out/economy --shops                      factory floor by branch and what held each one back
    out/economy --conference                 what each office asked for each quarter, got, and could not do
    out/economy --set floor.tanks=120        hold a decision from the first day; --keys lists them all
    out/economy --fit                        find again the shares that follow history (rewrites the rows marked `fit` in choices_history.tsv)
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
  One given up hands men and weapons back; men on leave work at home and return; the light divisions of 1939 can be turned into
  Panzer divisions (`types.tsv`, `becomes`), as they were, and keep their men and weapons.
- **What the army is worth** is said in full divisions: their number, times men, weapons, shells and fuel, and training
  against what they should have. The weights are ours. Aircraft count as far as they get spirit.
- **Civilian life** is food, goods, trades, warmth and fuel. When it falls too low, work slackens.

## The steel conference

On the first day of each quarter seven offices ask for steel: army, air force, navy, railway, exports, building, civilians. `conference()` says what
each asks, what a plan gives it and what it then cannot make. A shop asks for what its hands and floor could have worked last month and the floor that
is coming, more when shells, weapons or wagons were short, and all of them 15 % on top (ours): together always more than there is. What is missing
is reckoned only up to what the shops can work. `allot()` turns the seven amounts into the plan's shares of steel and moves the floor to match, so
that the other pages stay true as details. The allotment can be changed on any day; floor that moves still stands idle for four months.

One programme (ammunition, tanks, aircraft, U-boats, railway) can be called urgent: its share of steel and floor counts half as much again and its floor
may grow twice as fast. The others slip. With two urgent each gets a quarter of that, with three a ninth. These sizes are ours; history's plan has none.
From July 1940, half a year on: ammunition 63,000 t a month becomes 88,000, beside urgent tanks 75,000; tanks 229 become 268, beside ammunition
238; wagons fall from 3,000 to 2,600 when ammunition is urgent.

## Forced labour, plunder and persecution

Foreign workers and prisoners of war were part of this labour force, most by force. Their number is read from
`curves.tsv` by the calendar. No decision, conquest or loss changes it, no key sets it, and a test makes sure of that.

Every monthly report says what was taken and from whom (fuel, rubber, metals, wagons, engines, and the share of steel, ore and coal that comes from seized
works), and what share of the hours in each trade foreigners and prisoners worked. That share is their part of the hands; how they divide between trades
is our estimate. The sheet shows these lines in its left column and foreign workers in the forecast. Nothing here can be ordered or refused.

`facts.tsv` is the record: what Germany and its helpers did, month by month, with the perpetrators named, a source for each line, `confidence` where it is
not high and `place` where it is one place. Every month from September 1939 to April 1945 has a line, and a test checks that. `by` names another state
when its forces or police did it (Soviet Union, Finland, Hungary, Italy, France); the report prints those apart. The rules never read this file. It is
history's, even when the campaign goes another way, and the report says that it is not complete.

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
| `regions.tsv`, `routes.tsv` | Where plants stand, and from whom they were taken; what comes in and how |
| `types.tsv`, `cohorts.tsv` | Establishments; births by year |
| `curves.tsv`, `pipeline.tsv` | What changes with the calendar; plants already being built |
| `choices_history.tsv` | Germany's decisions. Rows with source `fit` were found by `--fit` |
| `events_history.tsv` | The war as it went, for running alone |
| `nations.tsv`, `facts.tsv` | The other powers; what the report says |

## How close it comes, and what that is worth

`out/economy` counts apart: 202 of 215 figures that were put in or fitted come within 20 %, 66 of 85 that follow from the rules, 3 of 3 that are ours.
Steel, ammunition, tanks, aircraft and lorries are within 20 % in every period compared, but for steel in March 1944 (20.1 % under). This is no proof: our constants and the shares marked `fit` were chosen so that it would. It shows that the rules can carry the
historical war with one set of shares that add up to a whole, and gives a base from which other decisions depart.

## Decisions

`out/test_economy` holds each decision of design.md, section 8, at its extremes for the whole war and checks that they lose:
no call-ups or all of them, nothing for civilians, tanks, aircraft or ships alone, no exports, building, wagons or civil fuel,
the wrong shells, twenty Panzer divisions a month, recruits sent half trained. It also runs six different plans that hold
together (as history, tanks, aircraft, U-boats, guns and shells, a calm home), checks that each is best at its aim, and that none
is better than another in everything.

## Known faults

- More than 20 % off: ore stocks, 31 to 45 % under up to 1942 and three times too high at the end of 1944; aviation spirit in store, 40 to 48 % under from late 1941; all fuel stocks at the end of 1944, 60 to 72 % under; diesel oil in store up to 1942, 26 to 44 % over;
  U-boats of 1939 and early 1940 (over), September 1941 (under); support tanks of January 1942, assault guns of January 1940, guns of October 1939, 22 to 29 % under; the Panzer I and III held in April 1940, 21 and 25 % over. `out/test_economy` prints the list.
- Steel from July 1944 on is pressed down by our own figures for the bombing. Each of those rows in `events_history.tsv` says what it was before and why it was changed.
- `history.tsv` has two series for the army's strength in 1944. 7.4 million counts the Waffen-SS, 6.5 million does not. We compare with both, and the run lies between them.
- Food taken from occupied countries and what forced workers were given to eat is not reckoned, and grain is largely our invention. The report says so.
- The prisoners of the concentration camps are not in the labour figures. The report gives their number.
- The record is weak in places: rows with the source `WP_EVENTS` or `WP_NKVD` rest on Wikipedia alone. Lower counts for Wola and the number of Italian internees who died were seen only as others quote them. The bombing of cities, by either side, is not in it.
- There is no closing reckoning when the war ends, only the page Report, which has the whole war on a button.
- About 600,000 t of copper came from occupied countries (SCHERNER, our reckoning). The report says so; the rules do not follow it, so copper is tighter here than it was.
- Too much ammunition and copper is left over: 3.3 million and 330,000 tonnes at the end of 1944. Output has a source, the use by the army from 1942 has one; what flak and bombers used is ours and probably too low.
- The field army is short of a third of its men in September 1944 and of more later; how short it really was we have not sourced.
- Weapons by the quarter can be 50 % off: the sharp cut of late 1941 comes too late.
- No monthly figures for steel, ammunition or most tank models were found for 1939 to 1941; those are compared by the year. Ammunition late in 1939 is our estimate.
- Nickel, tungsten, chrome and manganese, money and prices, and the work of occupied factories are not followed.
- Germany's divisions are not lost when the economy runs alone; in the campaign they are.
- Crimes, foreign workers and bombing follow the calendar even when the campaign goes another way; the report says so.
- British tanks and guns, and all shells and men of the other powers, are ours.
- The names ending in `_S` in `sources.tsv` were seen only as others quote them. Tooze, Wagenführ, Eichholtz and Müller-Hillebrand should be checked in the books.
