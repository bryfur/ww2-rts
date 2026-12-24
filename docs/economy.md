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
    out/economy --start 1936-01-01           begin in peace, and go on into the war
    out/economy --start 1936-01-01 --wait 1938-11-01 --orders 11   nothing of history after that day: Germany waits, and orders divisions each autumn
    out/test_economy                         the checks
    out/ww2, then tap E                      the sheet; WW2_ECONOMY=1940-06:1 opens it at a month and page, for pictures

The files of `data/nation` are made by the scripts in `tools/nation`: change those, then run `tools/nation/make` (`--fit` to look for the shares of steel and floor again, `--check` to see whether files and scripts agree). The figures are typed in there from the works that
`sources.tsv` names; each row says which.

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
- **Establishments** are real: `establishments.tsv` names a pattern of data/oob for each kind of division and the day it comes into use, and its weapons are added up
  from the companies of `data/oob/structure.tsv`, the same that stand on the battlefield. A division refitted is changed to the pattern of the day.
- **Rest.** `refit()` takes a division home for three to six weeks of drill, longer when men or weapons are missing. On the campaign map `Campaign::rest()` does it: by a railway,
  50 km behind the front. The men who join it have seen nothing, so its experience falls. 
- **Old or new.** `olds` keeps back for the field army a share of what it lacks before new divisions get anything. `cadre` gives a new division a tenth of its men from old ones:
  it is ready a quarter sooner, and they lose their best. Both are ours, and history's plan uses neither.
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

## Before the war

`data/nation/1936-01-01/` holds the Germany of that day; files it lacks are the war's. `load(folder, files, error, "1936-01-01")` reads it. A start is one in peace
when its `start.tsv` has an `exchange`. The plants, people and rules are the same. `src/nation/peace.cpp` adds what bound Germany then, and all of it ends with `mobilise()`:

- **Two purses** (`trade.cpp`). About a tenth of the exports is paid in free currency, which buys anywhere; the rest is goods against goods, land by land (clearing). Seven wants (food, fibres, ore, oil, metals, rubber,
  the rest) each need some of both: `free` in `routes.tsv`, `free_*` in `start.tsv`. The plan's shares divide both purses (page Trade); what one want does not need goes round again. What free currency lacks can in part be had
  in clearing, dearer (`swap_*`): the New Plan. More can be sold for free currency, each extra mark at the cost of another (`freeexport`). Gold that is left over buys for the stores. How the wants divide between the purses is ours;
  one figure stands behind it, 6 to 7 % of the trade in free currency (FRUS35).
- **Work.** 2.5 million are without work. The branches hire what they lack, one in ten of those who look finds what fits in a month. Frost stops the building sites from December to February. The count is that of the labour exchanges, and the
  report says who is not in it: men in the labour service (SJB39), in the army's short courses, soldiers, women who gave up work for a marriage loan, Jews driven out of theirs.
- **Service.** Each October a class is called up; it serves `term` months, then belongs to the reserve. Three sorts of reserve: men who have served, men taught for ten weeks (`courses`; 808,000 until 1939), soldiers of the old war.
  Reserve and Landwehr divisions are only weapons in a store and lists of names until `mobilise()`; `wave` in `types.tsv` says whether the younger or the older men fill them, and that and the officers make their quality.
- **Officers.** 9,900 with the recalled ones, against 44 for a thousand men that the General Staff reckoned with. A cadet is a lieutenant after two years (`cadets`), whatever is ordered later. Below 70 % of the need divisions learn
  more slowly, at worst at half speed. In a war the reserve's officers come to them, and the measure is the mobilisation plan's 22.
- **Steel is not rationed at first**: half of it goes to whoever has ordered. When for two months a tenth more is ordered than there is, quotas begin for good; by history's decisions that is January 1937, with a fifth less capacity June 1936.
  Then, as in the war, a quota is a promise: what does not come is owed, office by office, and is made good before new steel is given out, as far as a third more goes.
- **Aircraft** crash and wear out without a war, and a model no longer built goes to the schools. `spares` is the part of the aircraft works that makes engines and parts: with a tenth 58 in a hundred can fly (57 in August 1938), with three tenths 80, and fewer new ones are built.
- **The plan of the army** (`steps.tsv`, `causes.tsv`; the divisions themselves are rows of `data/oob/raising.tsv`). Each division is begun when its causes are there, as long after the last of them as history's plan had it, and takes a cadre from its
  parents, who lose some of what they had learnt. Causes are facts of the governments (`held:rhineland`, `held:austria`), mobilisation, or his own decision `programme`. He can have fewer in a year (`plan.most`) or all sooner (`plan.ahead`).
  In peace a division has 68 % of its men. `out/economy --start 1936-01-01 --plan` lists every division beside the day it stood in history: the 4th Panzer Division stands on 8 November 1938, two days early; most of the others come within three months.
- **Too few officers** also slow the staffs: an order takes up to half as long again until the troops have it.
- **Money.** What the forces cost above the taxes is owed. What savings and bills cannot take up drives prices, and dear goods sell badly abroad.
- **Countries that are annexed** are regions like any other: `hold()` gives their works, and rows of `events_history.tsv` that need the region bring workers, soldiers, gold and arms
  (`gain.*`, `seize.*`). Nothing comes because a date has come.

- **A page for each year** opens on New Year's morning while there is peace: what it brought and what it cost, beside the year before and history's, what the others have by our staff's count, and on a second leaf the record of the year (`yearly()`, `recordOf()`).
  If there is no war by January 1942 an account of the six years is offered, with the record first; he may play on.

Rows `war.KEY` of `start.tsv` take the place of KEY with mobilisation: rationing, blockade stocks, the needs of the forces.

**What was robbed from Jews is in no sum here.** The real budget had it and the report says so; imports of 1938 are 9 % too low in the run, and that may be why.

By history's decisions, 1936 to 1938 come within 10 % for steel, exports, imports and the cost of the forces, and within 11 % for aircraft; the ore dug in 1938 is 12 % too much, the stock of ore at the end of 1938 right within 3 %. The mean of the unemployed is 2 % too high in 1936 and 11 %
too low in 1937; the winters are still 15 to 25 % too mild. The bridge of `docs/prewar.md`: on 1 October 1938 45 divisions (46), 2,590 tanks (2,608), 2,870 combat aircraft (3,194); on 1 September 1939 103 divisions (103), 3.83 million men (3.74), 2,025,000 t of steel a month (1,975,000),
967,000 t of ammunition (1,154,000), tanks by model within 13 %. Most start values and many rates are ours and were set so that these years come out: it is a fit and no proof. Going on into the war without a new one it makes 97 % of the other start's steel in 1940 and 90 % in 1942, tanks 94 and 86,
aircraft 91 and 85.

**Who waits** (`--wait 1938-11-01`): free currency stays at the floor where it has been since 1936, and exports fall from 430 to 330 million RM a month as prices rise. From September 1938 to September 1941 steel goes from 1,955,000 to 1,800,000 t a month, for
want of hands and not of ore; civilian life from 85 to 74 of 100, for want of food and fibres from abroad; and eleven divisions ordered each autumn give 67 where conquest and call-up gave 105. It wears down, it does not break.

`might()` is Germany as others see it, and `powers.tsv` what the others had, 1933 to 1939: for the governments of `src/states`, whose alarm and programmes turn on it.

The record from January 1936 is in `1936-01-01/facts.tsv`, a line for every month; the war's record follows it.

## The four menus

Each is a button of its own in the bar and one page with one question; the bar stays in sight over it and leads from one to the next, as the keys 1 to 4 do. No tabs: what is needed seldom opens as a second sheet and closes with a click beside it. The list stands at the left, the line he looks at at the right.
At most one thing on a page is red: what gives out first. For whoever keeps books; a country without them is told in two sentences who does it. `src/ui/economy.cpp` is what they share, `programmes.cpp` what has been begun.

| Menu | Its question | What he can do there |
|---|---|---|
| **Production**, E (`src/ui/production.cpp`) | What do our works make? Ten sorts of weapons, shells and ships: how much of the need there is, a month, the months to come. At the head what holds the works back, and new factories | more or less of each; at the right its models, an order that goes first, only one model, a better one on the drawing board; second sheets: who gets the steel, a tenth more of a shop. "Ledger" opens the thirteen books (`src/nation/layer`) |
| **Recruitment**, R (`recruitment.cpp`) | Whom do we raise? Men at hand, in training, called up; the divisions that are forming, with their day; the kinds of division, how hard they hit, how many there are, what the depots lack for a new one | raise one, turn one, draw up a new kind; the two to four laws on who is called up. "Our people": where everybody is, whose men these are, the monthly report |
| **Supply**, F (`supply.cpp`) | How long will it last? Petrol, diesel oil, aviation spirit, fuel oil, coal (short when the works stand still for want of it: its heap is small every spring), shells, bread, the railway, lorries, a bar each | at the right the months to come and who uses it; petrol for home, wells or synthetic plants, shells laid by, wagons, lorries |
| **Trade**, F7 (`trade.cpp`) | What do we buy, and from whom? Each good: our own, bought, missing. At the head gold, and how much of what is bought at sea arrives | more or less by each way he has a say in; the offers of others with amount, price, way and what their governments would say (`campaign::undertake`); what we sell |

R and F tilt the view while they are held; a tap opens the menu (`Ui::tapped`), as with E.

- **How long it lasts** is the store against last month's use. Which gives out first, and in which month, is the economy run on for a year (`foresee`, its `course`): a store that will be under a week's use. Before the first month is over its books are those the same look ahead expects of it.
- **Who stands behind a way of trade** is `data/countries/traders.tsv`, for the eye alone; what an embargo shuts is `data/peace/sources.tsv`.
- **What a click does** is said before it is done, in small signs with a number, gains blue and losses red, as on the papers of state: at the pointer over less and more, below the line he looks at, beside an order.
- **More or less** is `Economy::lean()`: so many per cent of what would hold without him (50, 75, 100, 133, 175: ours), or a value of its own, until he takes it back. History's decisions, or his own plan, go on under it, and so do all other dials: only a plan signed in the books ends them. It lies among the answers of the desk, so older files open and nothing changes where nobody leans.
- **What it brings and costs** is the economy run on for a year with it and without it, laid side by side (`balance()` in `economy.cpp`): the line he is after first, then what moves most. Where there is only gain or only loss, the greatest change the other way is said too, however small.
- **Whose men** Recruitment counts, its second sheet "Our people" says: the country's own people and those of lands joined to it. Foreign and forced workers and prisoners are not among them and are nobody's to order; the button beside that sentence opens the report, which tells of them.

### A kind of division of his own

The drawing board (Recruitment, "Design a variant") changes how many battalions of infantry on foot or on lorries and of tanks, how many batteries, anti-tank and anti-aircraft companies, engineers and scouts a division has. `src/campaign/design.*` puts it together out of his country's own divisions (`data/oob/company_layout.tsv`,
`company_types.tsv`): what is changed is taken from the kind he began with, what is new from the first kind that has it, on wheels for a division on wheels. So he can have nothing his country has not, and every company is one the battle knows.

- **It is real.** `Campaign::draw()` makes a `Type` of the war, a `Pattern` of the economy and the rows of companies of a `Design`: its men, guns, tanks and speed are what the campaign's rule fights with, its weapons are what the depots must give, and `deploy::unfold()` puts its companies on the ground of a battle. Engineers and scouts count in battles of companies;
  the rule for the war at large reckons their men alone, and the page says so.
- **Its size.** Staffs, columns, their horses and lorries grow with the men who fight, as in the kind it came from; one that is put on lorries takes those of a motorised division. An unchanged one has the numbers of its model exactly (`test_design`). It is trained as long as the kind it is like. Bounds (three to fifteen battalions, at most six of tanks) are ours.
- **Raised or turned.** `nation::Work::amount` of a division is one more than the pattern it is built after. In peace a division can be turned in its own barracks; in a war it must stand behind the front, by a railway, as before. It keeps its number if none of the new kind has it.
- **In a file**: the optional part 11, whole, so that a saved war needs nothing else. A war without designs has the bytes it had.

## What is being built

`nation::Work`, at most five at a time, each something the economy reckons anyway: a new division, one turned into another kind, weapons of one model,
shells laid by, a tenth more floor for one shop, goods wagons, lorries. The rules are in `src/nation/build.cpp`; `out/economy --until 1939-10-16 --wants [--data data/countries/FR/economy]` prints everything that can be begun on a day, when it is finished and what it takes.
Nobody but a player has programmes, and an economy without them is byte for byte what it was (`test_economy`); in a file they come after everything else, so older files open.

- **The day** is `foresee()`: a copy of the economy run on for a year under the decisions that hold, history's coming ones among them while they are followed, with the fronts asking for what they asked for lately. In a war that asks for the same it is right to the day; the slip at the end says what was promised.
- **The price** is `takes()`: the same year without the programme laid beside it. What is less is said, the greatest first.
- **The order counts.** Steel and floor that go before the others' (twice what the word urgent gives) and the shifting of a shop to another model are one thing, divided by rank: with three programmes three, two and one parts in six. Divisions besides the plan have one staff of instructors:
  the first is drilled every day, the second two days in three, then one in two, two in five, one in three. The sizes are ours. His divisions also take men and weapons out of the depots before the plan's.
- **Never there:** security divisions, divisions for guard duty, foreign or forced workers, food or goods of others. New divisions are raised in towns of the country itself, not in land taken from others.
- On the map: `Campaign::build()` gives town and number (`depots()`, `number()`: one that nobody has or will have), `recruit()` puts the division there, without a staff above it; `turnable()` are those that can be sent home to become another kind.

**The next weeks** (`src/ui/weeks.cpp`): a strip under the clock with eight weeks of his own dates; a click goes there. When something of his is finished a slip says so and the days that go by (N) stop.

**The quiet months** (`src/nation/winter.cpp`; `out/economy --winter --answer 1` prints them): wagons, the call-up, petrol, hands for the works, shells or tanks for the spring. Put only in a war, and only where the answers lead to something else in the books that is both a gain and a loss; the answers are `tilt()`s for
some eighty days. Months later `Economy::echoes()` lays beside one another what is, what was reckoned with his word and what without it.

## Weapons and ships of one's own

`Data::designs` can have models behind those of the files (`Design::own`): tanks and aircraft that somebody has drawn up ([arsenal.md](arsenal.md)). They are ordered, tooled for, built and given out like any other, from the day the laboratories say (`Laboratory::from`). Their dials stand last in `list()`, so that
a dial keeps its place, and `tables()` leaves them out, so that a file opens whoever has drawn what; how much of a shop each of them has stands with the drawings in part 23 (`armed()`).

Ships are not in it one by one. The shop `ships` and its steel are the yards' as a whole, as before; which ships they make of it is `src/campaign/yards.cpp`: their hands are measured by history's ships, times what the shop's floor has become since somebody took the yards in hand, less what bombs leave.

## Papers

A few times a year the economy asks (`papers.cpp`; the sheet's layer puts it on the desk, `src/app/paper.hpp`): the steel of the next quarter when it is rationed, the free currency twice a year when it is much too small, the autumn order every March, and once each the great
programme and two years of service. The first answer stands and changes nothing. The prices of the others are read from the economy run on for half a year under each; an answer that would change nothing one can see is left out, and a question with one answer is not put. What he answers
holds against history's decisions for a time (a quarter, a year, for ever), then the staff follows history again. `out/economy --papers` prints them all; `--answer N` always gives the same.

## Forced labour, plunder and persecution

This section is Germany's; for the prisoners of the NKVD and of Franco's Spain see [accounts.md](accounts.md).

Foreign workers and prisoners of war were part of this labour force, most by force. Their number is read from
`curves.tsv` by the calendar. No decision changes it and no key sets it, and a test makes sure of that. Only where Germany never came nobody was taken:
`food.tsv` says what part of them came from which land. No conquest brings more than history had.

Every monthly report says what was taken and from whom (fuel, rubber, metals, wagons, engines, and the share of steel, ore and coal that comes from seized
works), and what share of the hours in each trade foreigners and prisoners worked. That share is their part of the hands; how they divide between trades
is our estimate. The sheet shows these lines in its left column and foreign workers in the forecast. Nothing here can be ordered or refused.

`facts.tsv` is the record: what Germany and its helpers did, month by month, with the perpetrators named, a source for each line, `confidence` where it is
not high and `place` where it is one place. Every month from September 1939 to April 1945 has a line, and a test checks that. `by` names another state
when its forces or police did it (Soviet Union, Finland, Hungary, Italy, France); the report prints those apart. The rules never read this file. It is
history's, even when the campaign goes another way, and the report says that it is not complete.

**The works that build what a player designs** are these same works. By 1944 about every third pair of hands in Germany's arms works, and more in its aircraft
works, belonged to somebody who had been brought there by force. Blohm & Voss in Hamburg had a camp of Neuengamme on its own ground; at Heinkel's works in Oranienburg prisoners of Sachsenhausen built bombers; Krupp, MAN and Deutsche Werke in Kiel had theirs. The Soviet yard at Molotovsk was built by prisoners of the
camps. That stands here and in the record; no choice on the drawing board or in the yards names it, uses it or gains by it, and the hours of work a page shows are only hours.

**Food** (`food.tsv`) is taken from Poland, from the west and north, and from the Soviet Union as far as those lands are held: 25 million tonnes of grain's worth in five years
(KLATT; how it divides is ours). It feeds the forces and Germany, and without it Germans eat a fifth less. Foreign workers eat less than Germans in the reckoning, by the scale of
October 1942 (BRECHER). Neither is anybody's decision. The report says how much, from whom, and that people starved for it.

**The end.** When Germany has no army left, or 8 May 1945 is past, the sheet opens by itself with a reckoning: first what Germany and its helpers did and what this economy took,
then what others did, and only then how this war went (`reckoning()`).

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
| `types.tsv`, `establishments.tsv` | Kinds of division; what they consist of, by date |
| `food.tsv`, `cohorts.tsv` | Food taken from others; births by year |
| `curves.tsv`, `pipeline.tsv` | What changes with the calendar; plants already being built |
| `choices_history.tsv` | Germany's decisions. Rows with source `fit` were found by `--fit` |
| `events_history.tsv` | The war as it went, for running alone |
| `nations.tsv`, `facts.tsv` | The other powers; what the report says |

## How close it comes, and what that is worth

`out/economy` counts apart: 201 of 215 figures that were put in or fitted come within 20 %, 80 of 90 that follow from the rules, 3 of 3 that are ours.
Steel, ammunition, tanks, aircraft and lorries are within 20 % in every period compared. This is no proof: our constants and the shares marked `fit` were chosen so that it would. It shows that the rules can carry the
historical war with one set of shares that add up to a whole, and gives a base from which other decisions depart.

The Soviet Union, Italy, Britain of 1936 and Spain are laid beside their accounts at the end of each half-year; the table with every mark, also the bad ones, is in [accounts.md](accounts.md). What those marks prove, and what they do not:

- They do prove that, when nobody interferes, the books make what data/oob gives the armies, mostly within 5 to 15 %, out of one lot of steel, floor and hands that adds up: nothing comes from nowhere.
- They do not prove that the rules are right. The shares of steel and floor were looked for until the output fitted, and where the accounts were silent we chose the stocks, prices and floors of the first day ourselves.
- They say nothing about a player's own way. How output answers another decision rests on the same rules for every country; Germany's were tried hardest (below), the new ones much less.
- They are measured on the books alone. In the campaign the railway, the fronts and lost regions come on top, and output can lie lower.
- After June 1941 the Soviet books are a sketch.

## Decisions

`out/test_economy` holds each decision of design.md, section 8, at its extremes for the whole war and checks that they lose:
no call-ups or all of them, nothing for civilians, tanks, aircraft or ships alone, no exports, building, wagons or civil fuel,
the wrong shells, twenty Panzer divisions a month, recruits sent half trained. It also runs six different plans that hold
together (as history, tanks, aircraft, U-boats, guns and shells, a calm home), checks that each is best at its aim, and that none
is better than another in everything.

## Known faults

- More than 20 % off: ore in store at the end of 1940 and 1941, 30 and 28 % under; diesel oil at the end of 1942, 47 % over; petrol and diesel oil at the end of 1944, 32 % over and 30 % under;
  U-boats of 1939, 1940 and some months later; support tanks of January 1942; the Panzer I and III held in April 1940, 21 and 27 % over. `out/test_economy` prints the list.
- How ore, fuel and steel of 1944 come out is partly put in: French ore that stops coming (`bomb.oremines`), the share of aviation spirit, and fuel saved in the autumn.
- Steel from July 1944 on is pressed down by our own figures for the bombing. Each of those rows in `events_history.tsv` says what it was before and why it was changed.
- `history.tsv` has two series for the army's strength in 1944. 7.4 million counts the Waffen-SS, 6.5 million does not. We compare with both, and the run lies between them.
- The start of 1936 is ours in much: how floor, workers and stocks stood. Sourced are unemployment, steel, metals, trade, the exchange, the balance of payments and what the forces cost. Officers and sergeants do not limit
  the growth of the army yet (data/oob/officers.tsv has them). Unemployment falls too fast in 1937 (0.63 million against 0.91) and is too high in 1938. Bribes, taxes and wages are not reckoned.
- Grain is largely our invention: harvests are set so that Germans eat nine tenths of what they ate before the war (KLATT).
- The prisoners of the concentration camps are not in the labour figures. The report gives their number.
- The record is weak in places: rows with the source `WP_EVENTS` or `WP_NKVD` rest on Wikipedia alone. Lower counts for Wola and the number of Italian internees who died were seen only as others quote them. The bombing of cities, by either side, is not in it.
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
