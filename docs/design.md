# WW2 real-time strategy: design

Status, 2026-12-21: the map, the battle of Mokra, the theatre and Germany's economy run; see [map.md](map.md),
[campaign.md](campaign.md) and [economy.md](economy.md). What comes next, and in which order: [depth.md](depth.md). "ww2-rts" is a placeholder name.

Marks used below:

- **[decided]**: the user chose this.
- **[proposed]**: a design choice open to change.
- **[tune]**: a starting number, invented for the design, to be fitted by testing.
- **[source]**: a historical figure or fact still to be found or confirmed.

## 1. What the game is

You run Germany from 1 September 1939, in real time with pause. You can look at all of Europe or
at one field, and give orders at either level.

- **[decided]** Starts with the invasion of Poland and follows the long war.
- **[decided]** The smallest simulated unit is the company. Every man and vehicle in it is drawn.
- **[decided]** Historical. The Soviet Union is on the map and simulated.
- **[decided]** Germany is modelled first and deepest. Single player.
- **[decided]** SDL3 for window, input and audio; Vulkan used directly; no code from the `mmo` engine.

### What "historical" means here [proposed]

- The start is historical: units, places, strengths, equipment, commanders.
- Other nations follow a **timeline** of their real decisions: declarations of war, mobilisation,
  new divisions, strategic offensives.
- Battles are never scripted. They are simulated, so results can differ from history.
- Each timeline entry has a **condition** and a **fallback**, because the player can break its
  premise. Three examples:

| Entry | Condition | If the condition fails |
|---|---|---|
| Britain and France declare war, 3 Sep 1939 | Germany has invaded Poland | Cannot fail in this start |
| Soviet Union enters eastern Poland, 17 Sep 1939 | Germany and Poland still at war, pact in force | Moves at once if Poland collapses early |
| Italy enters the war, 10 Jun 1940 | France is losing: Paris threatened or army broken | Stays neutral, checked again monthly |

## 2. The four levels

One simulation runs underneath all of them. Zoom changes what is drawn and which orders are offered.

| Level | View width | Drawn as | Orders |
|---|---|---|---|
| Theatre | 500–7,500 km | Fronts, army groups, rail, air zones | Production, reserves, objectives |
| Operational | 50–500 km | Corps and divisions, roads, supply | Axes, boundaries, supply priority |
| Sector | 5–50 km | Battalions and companies, relief | Assault plan, fire plan, phase lines |
| Front | under 5 km | Every man, gun and vehicle | Company positions, strongpoints, reserves |

### Delegation

Every HQ has an AI commander. It turns the order from above into orders for the units below.

- The player can take any HQ, or any single company, at any time.
- A unit the player orders directly is **held**: its HQ plans around it until it is released.
- The player's plans and the AI's plans are the same data, so the player can open an AI plan, change
  one arrow, and approve it.
- Every nation uses the same command AI. Nations differ in data, such as order delay and doctrine.

## 3. Time

All Europe shares one clock, and the closer you look, the more it is held back. The game remembers one speed for the field and one for the map; company battles move in ten-second steps.

All numbers are **[tune]**.

### Rules

1. **Two speeds.** Below 20 km the field speed takes over, above 30 km the map speed.
2. **Closeness only brakes.** Pace = min(chosen speed, brake). Up to 20 km the brake is max(3, d / 120 m); above, 167 × (d / 20 km)^2.5, gone at 128 km. d is camera distance or the zoom's goal, whichever is smaller.
3. **Fall fast, rise gently.** Pace falls within 0.3 s and at most doubles each half second.
4. **Nobody skates.** Above 20× counters replace men and vehicles. Below, faster pace stretches each rush over more of the minute.
5. **Only starred units may touch the clock.** The main effort and what the player commands start starred.
6. **Camera and pace never reach the simulation.** Only orders do, stamped with game time.

### Numbers

| Key | Field | Map: a day in |
|---|---|---|
| 1 | 1× | 2 min (default) |
| 2 | 3× | 30 s |
| 3 | 10× (default) | 10 s |
| 4 | 60× | 5 s |

At 10×, as seen with enlarged figures:

| d | Pace | Attacking rifleman | Attacking tank |
|---|---|---|---|
| 300 m | 3× | 2.2 m/s | 19 km/h |
| 1 km | 8.3× | 3.3 m/s | 28 km/h |
| from 2 km | 10× | 2.9 m/s | 24 km/h |

| Order to a company | Radio | No radio |
|---|---|---|
| Word on the spot: halt, get down, push on, fire at that, smoke, back to cover | 10 s | 20 s |
| New place within 1.5 km | 1 min | 2 min |
| Farther | 3 min | 6 min |

Add 10 s per 200 suppression. Plans and guns keep today's delays. A word wears off after 10 minutes; other direct orders lapse an hour after they are done, unless pinned.

### The beat

A beat is 10 game seconds; `tick` stays the minute.

- **Every beat:** orders arrive, companies move, harm lands, units may stall or break.
- **Once a minute, at beat id mod 6,** each company looks, aims, recovers and tires.
- **Its fire lands over the next six beats:** men and noise in sixths, each vehicle hit whole, in a random beat. If the target is lost, it aims again next beat with the rest of its minute. Fire still to land is saved and hashed.
- **Suppression rises every beat but fades only at the company's own turn,** kept in sixteenths. Minute-end values then stay within 2 points of today's.
- Battalions, staffs and their map games keep whole minutes.

A word by radio shows after 3–7 real seconds at 3×. Estimated cost: under twice today's.

### One clock for everything

- The theatre steps on the hour, the economy at midnight. Counters glide between hours.
- **The war decides which fights companies fight, never the camera:** a list fixed in the save, first Mokra, then army by army. They open on the hour and close after six hours without a shot. Taking command of a division also opens its fight.
- Open battles run on worker threads, at most one beat or frame ahead of the picture. If they lag, the clock slows.
- Elsewhere, zooming in shows counters only.

### What the player sees

- **The clock** shows the pace and why: "3×, close", "locked".
- **An order** at once gets a voice, raised arm and emptying ring.
- **A call** is a slip: what happened, and who will do what about it by when. It holds the map to 60× for 5 real seconds, then lets go; at most one in 20. Reports wait until the picture has shown the event.

| Key | Does |
|---|---|
| Space | Stop; orders still work |
| K | Lock the pace, no brake |
| G, Z | Go to the call, landing on companies firing; back to the old view |
| N | On to the next: 10 game minutes a second, until contact, loss, an order arriving, an attack or dusk; at most an hour. On the map the days go by, six to eight a second if the machine can, until something needs him (src/ui/quiet.hpp): a paper that asks, a day before one is due, an order that has arrived or been carried out, a division ready, an attack on us, a war; a month at most, and a day while a front of ours moves. Any key or click stops it |
| X | Across to the next starred battle |

Only decisions of state and the evening report stop the clock; both can be switched off.

### Watching again

V replays any fight of the last 24 hours while the world stands still, recomputed from half-hourly copies and the order log. It shows what your side knew and takes no orders.

### What we measure

| Test | Pass |
|---|---|
| Same orders; any camera, pace, threads | Same state hash every hour |
| 200 Mokra battles on beats | Section 7 marks |
| Mokra day, played | 60–90 real minutes |
| Clock locked | Under a third of play |
| Every call ignored | Marks of Mokra and Poland hold |

The last fails today: with both staffs planning, median losses over 24 battles were 1,149 Polish men (limit 750) and 26 German tanks (minimum 40).

### Order of building

1. **The clock alone, on today's minute:** two speeds, brake, lock, reason, stretched rushes, calls that let go, company delays cut to 1 and 2 minutes. Effects must run on real seconds, or they flicker as pace changes. The user plays this first.
2. The beat, words on the spot, figures drawn by beats.
3. N, G, Z, stars.
4. Order log, hash, one save, own thread.
5. Staffs that pass with every call ignored.
6. Mokra inside the war; others once hour and company rules agree. In six clashes attackers lost fourteen times more men by company rules.
7. Film, X.

**The price:** twenty minutes at 3× move Europe one hour.

## 4. The map

### Extent and resolution [proposed]

- **[decided]** All of Europe is on the map from milestone 1, not only the current theatre.
- 25°W to 60°E and 34°N to 72°N: Iceland to the Urals, North Cape to Crete, with the coast of North
  Africa, Turkey and the Caucasus. About 7,500 × 4,700 km, on one flat equal-area projection.
- **Simulation terrain:** 500 m cells, about 141 million including sea, 4 bytes each: about 560 MB
  before dropping sea blocks. Holds terrain class, height, river edges, road and rail class,
  fortification.
- **Ownership and supply:** 1 km cells.
- **Line of sight and drawing:** 30 m heights, streamed. Source data for the whole area is 2,186 tiles,
  57.7 GB (measured). The size of the packed game data is not known yet.
- **Gap:** the 30 m set has no tiles for much of Armenia and Azerbaijan, including Baku. The 90 m
  version of the same data has the five missing tiles we checked, so it fills the gap.

### What "all of Europe" means at each stage [proposed]

- **Every country** has its 1939 borders, cities, main roads and rail, terrain and politics from the
  start, at the same automatic quality everywhere.
- **Every army** is on the map from milestone 3, in its September 1939 positions. Those at war run as
  companies. Neutrals stand as divisions, and expand into companies when war reaches them.
- **Hand correction** of terrain follows the fighting: Poland first, then the West, then the East.

### Sources

| Data | Source | Terms | Catch |
|---|---|---|---|
| Height | Copernicus GLO-30 | Free; copying, distribution and modification allowed with a set notice. Licence read. | A *surface* model: includes trees and buildings |
| Land cover | ESA WorldCover, 10 m | CC BY 4.0 | Shows 2020–21, not 1939 |
| Coast, rivers, base | Natural Earth | Public domain [source: confirm] | Coarse |
| Roads, rail, water | OpenStreetMap | ODbL [source: read the share-alike terms] | Modern network |
| 1939 borders | OpenHistoricalMap, everything valid on 1 Sep 1939 | CC0 unless tagged otherwise | Replaces tracing them by hand |
| 1939 rail | OpenHistoricalMap, 329,000 km in use on that date | Mostly CC0; about one line in six is ODbL or another licence with conditions | How complete it is varies by country [source] |
| Towns, old names | GeoNames | CC BY 4.0 | Modern populations |

CORINE land cover was considered. As far as we know it does not cover the Soviet Union [source], and accounts of its terms differ.

### Turning the present into 1939

1. Lower forest areas by a canopy height so that the ground is right. This matters at Mokra, where
   the forest edge is the battlefield.
2. Remove motorways, reservoirs, airports, modern suburbs and the later Dutch polders.
3. Shrink towns to 1939 extents.
4. Add 1939 borders, rail, main roads, and fort lines (Westwall, Maginot, Polish border works).

Steps 1–3 are automatic with hand-made corrections stored as separate, reviewable files. Battle areas
get detailed hand work; everywhere else gets the automatic version.

## 5. Command

### Orders take time

| From | To | Delay for a new plan [tune] |
|---|---|---|
| Company | its men | 2–10 minutes |
| Battalion | companies | 10–30 minutes |
| Division | regiments | 2–4 hours |
| Corps or army | divisions | 6–24 hours |

Radio, training and doctrine shorten this. A small change to an existing plan costs much less than a
new one. This gives planning ahead a real value, and is where Germany's 1939 advantage mostly lives.

### A plan

| Part | Meaning |
|---|---|
| Mission | Take, hold, delay, screen, break out, withdraw; with area and time |
| Tasks | Which subordinate does what: main effort, support, reserve |
| Geometry | Boundaries, axes, phase lines, objectives |
| Fire plan | Artillery and air targets, tied to phases |
| Triggers | "If the crossing is taken, commit the reserve" |
| Limits | Stop at this loss, do not cross this line |

### The AI commander

- **Company and battalion:** drills. Choose from a fixed set of formations and reactions by situation.
- **Regiment to army:** build three to eight candidate plans, estimate each with a quick force-ratio
  model on the units the HQ *knows about*, choose the best, then watch the triggers.
- **Nation:** the timeline for other countries. For Germany, the player, with an assistant.
- HQs act on their own reports, never on the true state. Bad reconnaissance produces bad plans.
- A plan started at tick T takes effect at a fixed later tick, so results never depend on CPU speed.

## 6. Company combat

### State

Position, facing, frontage; men; up to six weapon groups; vehicles or horses; ammunition by class;
fuel; suppression, cohesion, fatigue (0–1000 each); experience; posture; digging-in level; orders.
Budget: 256 bytes, so 60,000 companies are about 15 MB.

### Each minute, for companies in contact

1. **See.** For each enemy within 3 km, contact rises from *none* to *suspected*, *located* and
   *identified*, by distance, cover, movement, firing and line of sight.
2. **Shoot.** Each weapon group picks a target class and range:
   `hits = weapons × rate × hit chance(range) × exposure × (1 − suppression)`
3. **Pierce.** For armour, compare penetration at that range with front or side armour. Results are
   *no effect*, *disabled* or *destroyed*. Disabled vehicles go to a repair pool, and belong to
   whoever holds the ground.
4. **Suppress.** Incoming fire pins men even when it hits nobody. It fades in minutes.
5. **Hold together.** Cohesion falls with losses, flank fire, surprise, isolation and routed
   neighbours. It recovers with rest, cover and contact with the HQ.
6. **React.** Attack stalls below 600, unit withdraws below 400, routs below 200 [tune].
7. **Move.** By road, track or cell, with cost for slope, wood, water and fire.

Companies out of contact skip all this and update about hourly.

### Works, wire and mines

`src/sim/works.cpp`. A company lies in the open, in holes it dug (`Company::dug`), or in works that stand something (`Company::works`, set by `sim::shelter`).

- **How strong** is one number: the calibre, in millimetres, of which the wall stands one hit. The Polish engineers' table of 1936 and 1939 gives five classes with their walls (A 1.00 m, two of 100 mm; B
  1.20 m, 155; C 1.50 m, two of 155; D 1.75 m, 220; E 2.5 m and more, 305 to 350): eight calibres of concrete throughout. By that rule the Westwall's old B (1.5 m) stands 187, its B1 125, its C 75, and a guardhouse of the
  Westerplatte with 45 cm stands 57. `data/map/forts.tsv` has the number for every line and place (`stands`). Earth and logs (40), brick (half as good as concrete), old forts and the French works are ours.
- **A direct hit** goes through or wears the wall down, by the calibre and the speed of the shell: a mortar bomb does little, a field gun breaks 45 cm, nothing in a division breaks class D. Whoever sees the wall hits it, the others need
  luck: 8 by 8 metres in a circle of 130. A work that is broken takes half its men or more with it. Bombs of 50 and 250 kg count as 120 and 220 mm.
- **Small arms** do nothing to a wall. A quarter comes through open loopholes, a third of that through those with plates and shutters (class A and more), and the same shares hold for what keeps heads down.
- **Who holds:** nobody leaves works without an order while they stand: outside is what they are sheltered from. Men are lost man by man, not as a sign that the company melts away; to be cut off frightens nobody who was told to stay.
  When little heart is left, or no round, and riflemen are at the door, they give up, all together. Whoever marches leaves works, wire and mines behind.
- **They belong to the place** (`Battle::bunkers`), not to the company; what a company has of them, `Company::works` and `posts`, is worked out from those it holds. Whoever halts goes into the free ones
  within 350 m, sixteen men each, the nearest first. Each wears and breaks by itself, also when nobody is in it. An enemy's is empty, and can be taken, when nobody has been in it for five minutes and none of his
  who has not run is within 250 m; a pinned crew is still in it. From behind it is worth half against bullets and in a storm, and there is neither wire nor mines. Broken is broken: the war keeps it
  (`Campaign::worn`, `src/campaign/works.cpp`), the next battle there begins with it, and the map draws a ruin. All these numbers are ours. Wire before a mere trench still belongs to the company.
- **Blown up** by engineers when the player says so (`chargeWork`, `fireWork`, `spareWork`), half an hour for a full company, never while our own sit in it. No staff does it by itself.
- **Open:** nobody repairs works; staffs neither blow them up nor take them one by one; great works do not fire by themselves; the player learns at once when the enemy has taken an empty one; who sat in a work
  is not remembered from battle to battle, only who holds the land; a fight that the theatre decides without companies does not know of broken works.
- **Engineers** with charges break any work once they are through the wire and the crew cannot look out: field works in the better part of an hour, a fortress in some four hours for a platoon.
- **Wire** lies before every company that has dug for days (`dug` 950, from where `src/units` draws it). It stops a storm at a tenth of its pace until lanes are cut: ten minutes for a company of riflemen, three for a platoon of engineers; tanks roll
  it down. **Mines** cost whoever walks or drives through them; only engineers clear them fast. The times are ours.
- **Staffs** know of works what has been seen of them (`knownWorks`), and play their plans through against them. They have no plan yet that takes works one by one with engineers in front.

**Where it was tried:** `out/battle` (Mokra, no works: the same to the last bit, before bombs were made to hit a platoon less than a company; since then 421 and 274 lost for 424 and 278), `out/westerplatte`, `out/wgorka` (four works of class D at Węgierska Górka, 2 and 3 September), `out/test_garrison`, and `test_rules`. One number was set by one of these places:
the four hours of a platoon of engineers, by Węgierska Górka. `--without works` and `--without wire` take the rules away in `battle` and `wgorka`.

### Rules that came out of whole wars (21 and 22 December 2026)

Compared seed by seed, eight wars of fourteen days each, unless said otherwise.

- **Patrols.** Without them staffs lost the enemy overnight and attacked empty squares. Kept because it is right; it was not shown to make the front faster.
- **Going on at once after a success** cost 3,700 ± 2,000 more Germans and took no more ground. Withdrawn: a division on foot rests three hours after a success, longer after a failure.
- **Who only marches stops before an enemy he sees**, who breaks runs away from the enemy (he used to run to where the battle had opened), who has no task under fire goes into cover. Two of these were faults that had cost more men than all attacks.
- **From the march**: whoever runs into the enemy without time to prepare attacks at once with a regiment. It saves the half day lost at the start of every battle. Weakly shown: one town more of eleven.
- **An evening's judgement**: after a day with a tenth lost or 45 % of the front worn out a staff asks to break off, and the war above answers. Not measured yet: the plan for that is in `~/ww2-data/scratch/combat/tonight.txt`.
- **A forward detachment** goes before a march; **bridges** are blown by engineers when the enemy comes and our own are over.
- **What a loss costs in heart** halves for every 250 points of experience, and **a staff counts what it saw**: a post of twelve is not a company, three vague reports from one place are not three. Both found at the Westerplatte.

- **Guns take their time.** A battery that has halted fires at what others see after a quarter of an hour, at a man just found after six minutes, and by a plan only
  if there were 70 minutes (a regiment's) or 120 (a division's) to make it; otherwise with half the batteries and only at whom somebody has seen. The same for all armies. Our
  numbers, on a scale from britishartillery.co.uk (a regiment ready 15 minutes after its last halt; quick barrages of 1942 in 60 to 80 minutes and two hours) and
  M. Trubas in Przegląd Historyczno-Wojskowy 2011/1 (Polish batteries 50 minutes in a meeting engagement). Eight wars of 14 days: Germans −1,200 ± 1,700, Poles +2,500 ± 2,850: no change to be seen.
- **Guns that go forward with an attack** are written and kept back (branch `combat-all`): 40 % more hours of fire, 5,100 ± 2,000 more Germans and 5,900 ± 1,700 more Poles lost. The effect
  of shells was fitted when most guns stood too far back; both come in together, fitted on single battles.

### Attacks go at somebody (22 December 2026, evening)

Before, in eight wars, 30 % of 7,700 German attacks never fired and 68 % went at a place where the staff itself believed nobody to be: it used an attack as a way to move. Now, all in `src/sim/staff.cpp` and `command.cpp`:

- **An attack needs somebody** reported, or expected by its orders, within 900 m of its objective (`kMeet`). Batteries and second lines the staff adds to its picture by rule are reckoned with and never stormed. Objectives are
  where he sits: on the way to the goal, beside it, or up to four other places near the front, first those that matter (`matters()`: a crossing, houses, a height of ten metres, his guns).
- **Everything else is a march** (`follow()`): a forward detachment, the rest behind, up to 2.5 km before the first of the enemy; whoever marches stops before an enemy he sees. When a battalion is about to go in and nobody is believed
  there any more it "finds the way free and marches"; that is neither a success nor a failure.
- **An assault is finished** before the next line of the plan begins; a staff's attack has 105 minutes from when it goes in; what was to follow falls away if it is thrown back.
- **The regiments that have not been in go through those that have**: the three hours of rest after a success are for those who attacked. After a failure four fresh battalions may go after an hour and a half; after the third failure
  in a row 16 hours. Before, two battalions of nine attacked, and the division sat down for the afternoon.
- **A division that was told to hold a line and is still on the march goes into it** (`occupy()`). Before, both sides stood eight kilometres apart, each with its orders, and nothing happened (4th Panzer and 7th Infantry Division, 2 September).
- **A reserve counter-attacks** by what stands within 700 m of the place, two thirds of it if he has just come in. Before it weighed everybody about, and never went.

| | before | now |
|---|---|---|
| Mokra as it happened, 200 runs: held | 79 % | 79 % (the same to the last bit: no staff in it) |
| Mokra, both staffs, 200 runs: held | 61 % | 66 % |
| the same, German attacks: never fired / out of time / called off to the next line | 6 / 5 / 24 % | 3 / 3 / 0 % |
| 12 clashes of the first days, 4 seeds: attacks at nobody | 40 % | 0 % |
| the same: never fired / out of time | 27 / 16 % | 15 / 8 % |
| the same: German attacks; battles in which one fired | 601; 44 of 48 | 435; 47 of 48 |
| Westerplatte, 40 runs: Germans lost; still somebody fighting on the 7th | 124; 40 | 176; 35 (we take 170 from history; **worse**: the garrison has fired its last round by the 5th in the middle of all, history the 7th) |
| three wars of six days: Germans dead and wounded | 19,800 12,700 15,300 | 15,200 11,100 15,300 (towns as before; tanks lost about twice as many) |

New numbers, all ours: 900 m, the worth of places, 105 minutes, 960 minutes, two thirds. Nothing was fitted to a mark but the two rules on failures, which were chosen looking at the Westerplatte. Not done: works taken one by one, guns going forward (below).

### Something to do in a battle (23 December 2026, night)

Played before: led to 1st Panzer Division on 2 September, twenty-eight quarters of an hour with a picture of each. One question in five hours, and it lay there for five hours of the battle; from the third minute on nobody in
the picture. As Poland at a brigade that was attacked: nine squadrons ran, and nothing was said or asked until dusk. Now (`src/ui/fight.cpp`, `src/sim/reserve.cpp`):

- **The strip at the foot of a battle**: up to four lines, what happens now and what has its hour. A click takes the map there and it goes with those men; until he moves it himself it goes on by itself when nothing happens there
  any more and something elsewhere. **N** runs on to three minutes before the next line with an hour, or to what comes sooner. Whom he keeps in his own hand stands there too, with the way to give them back.
- **At any time**: guns on a place, a battalion in hand sent in, broken off for three hours, held at any cost, back to the next line.
- **Questions**, one at a time: an attack goes in soon; one was thrown back; they come at one of ours; the staff is about to spend its reserve; there is work for a battalion he keeps. Unanswered they lapse, with what happens instead in the diary; if the
  matter settles itself they go without a word. With the papers put away the question alone is drawn.
- **Whose is this battalion?** One answer, `Battle::duty()`: gone, led by him, told by him, fighting, sent, spent, kept, in the line, free. Staffs, rules and interface ask it. **What he has ordered (`Task::his`, `FireTask::his`) no plan of a staff touches** until it is done or
  he takes it back; an order to hold a place lasts three hours. A battalion taken out of the line goes back to it, whatever came of its attack (`Task::home`). What he said about one order ends with that order, and with his taking or giving back the command.
  `out/test_orderwalk` gives random orders to both sides of random battles, with saves in between, and asks after each minute whether they still stand.

**The strip reckons nothing for itself.** `src/sim/outlook.cpp` gives it as data what stands in hand, whom he keeps and what they are at, the lines with their hours, the batteries that will really fire on a place (laid by then, not pinned, with shells for it), until when it is quiet,
and who would go back; `src/ui/fight.cpp` puts that into words. The walk takes the same data, lets the battle go on and looks: four batteries promised, four fired there, or were pinned, had moved, or were held back because one of ours came too near; called back, did not attack;
counted in hand, can be sent; sent, was there; and whoever belongs to the line belongs to the one that is held now. A line goes back whole, those he keeps too; a reserve that has counter-attacked is a reserve again.

**Rules for both sides, only in battles he plays** (`Battle::keen`: those he asked for, Mokra, and those he takes the command of; a war nobody plays stays the same to the bit). All numbers are ours.

- What stands in hand goes at once at the enemy who is seen to lie stopped or pinned, if it is 1.4 times as strong; of a division that holds also into a gap where one of ours has run. Of a line where nobody has been seen for two hours one battalion of three can be spared.
- Five companies on foot seen within 380 m draw every battery in reach for a quarter of an hour. This gives "all in at once" its price.
- **The guns.** A battery laid on a place by his word, or on a crowd, answers nobody else for that time. One that has fired from one place for a quarter of an hour is found, if they have guns that reach it; if it is hit it changes position, which costs the better part of
  an hour. And staffs do not leave their guns silent any more: on whoever is nearest, as long as they have two thirds of their shells. That limit was chosen looking at Mokra: with half the shells the railway was held in 56 % of 200 runs, with two thirds in 60, without the rule in 73, all three before the last mends.
- At any cost: no company slips back while it still could; it lies until it breaks, and then runs under fire.

**Two days, twelve seeds**: seven hours or so of the first day, the night, in which 300 thousandths of the column's shells come up, and the next day until six. Worth to the staff that was asked, men lost, times of twelve in which it had the place at the end:

| | staff | all in | half in, half kept | guns every 2 h | guns without a pause | at any cost | back before they are there | back when two have run |
|---|---|---|---|---|---|---|---|---|
| 21st Division attacks, 4 Sept | 585, 240, 1 | 532, 339, 1 | 664, 297, 2 | 671, 266, 0 | **736**, 246, 1 | | | |
| 5th Panzer attacks, 6 Sept | **1075**, 168, 7 | 1015, 119, 8 | 857, 119, 6 | 921, 135, 9 | 931, 119, 9 | | | |
| 5th Panzer attacks, 8 Sept | 912, 105, 8 | **1235**, 117, 11 | 382, 76, 3 | 889, 103, 5 | 991, 107, 8 | | | |
| Nowogródek Brigade is attacked, 4 Sept | -671, 540, 9 | -591, 519, 8 | | -481, 429, 10 | -523, 445, 9 | **-378**, 352, 11 | -671, 545, 9 | -645, 501, 10 |
| Kraków Brigade is attacked, 6 Sept | -2205, 1231, 0 | -2201, 1227, 0 | | -2186, 1245, 0 | -2259, 1329, 0 | -2125, 1187, 0 | **-2057**, 1117, 0 | -2171, 1211, 0 |

- **Guns without a pause** were best in four fights of six before the staffs used theirs and the batteries were bound to their task; now in one of five. In seven hours alone they still look better than they are: what they fire is missing the next day.
- **Back a line** pays before they are at the line and when they are far too strong (some hundred men of 1,200 saved, and it is still lost); once somebody has run it hardly helps. So the question offers it only while they are more than 600 m off and nobody has run in the last hour.
- Nowogródek with guns and "at any cost" together: -276, 299 men. That is the best we found for it.
- Mokra, 200 runs: as it happened 80 %, both staffs 66 %; with the rules 78 and 71 % (60 before a reserve that has counter-attacked became a reserve again).

**What the columns carry, and what we could not find.** While a battle he has opened goes on nothing comes up; afterwards a division gets up to 200 thousandths in six hours on the best road (`Campaign::feed`), horse columns less, so a night brings two shoots of twenty minutes for each battery. The slip says so, from
`Campaign::shellsIn()`. A battery is reckoned at 2.5 rounds a minute for each gun, and 190 minutes of it lie with it and in the column: 475 rounds a gun. The rate is not the quick one: American manuals give the 105 mm howitzer 10 rounds a minute at most and 3 sustained, for the short M3 2 a minute
over longer times (fas.org, TM 9-1326). The **stock** looks too large for all armies: the 61,000 t of shells of the whole campaign in Poland, from which our load of 12 t a gun was drawn, are for five weeks. We found no table of the German first issue of ammunition for a light howitzer
(searched: the usual pages and TM-E 30-451); 225 rounds a gun is what we remember and could not confirm. Not changed: the war is fitted to it.

**The Westerplatte's garrison** has five loads of ammunition behind it in `out/westerplatte`, not two. **This is fitted and has no source**: we looked for what lay in the depot and found nothing, neither that it ran short nor that it did not. It was fitted to two marks of history, that somebody still fought on the 7th at 10:15 and that 155 to 185 men
then gave themselves up; with two loads 24 men are left in the middle of 40 runs, with five 153. The other marks then come to 60 Poles lost (history 54 to 70) and 213 Germans (136 to 200: too many), and were not fitted. In the war itself the garrison has what every company has.

### Does it matter who leads?

`src/scenario/hand.hpp` is a plain player: he takes the command, brings everybody against the nearest enemy, lays the guns on him first, and does not rest. `out/battle --led`, and `out/test_lead --led SEEDS --log` for the fights that
"Take me there" opens, seven hours of each. Mokra, 200 runs: led by him the Germans get over the railway in 54 % and not 34, the Poles lose it in 78 % and not 34: throwing the reserve in at once is wrong there.
Written plans do more: round by Izbiska the railway falls in every run. Elsewhere, twelve seeds: 21st Division, foremost 1.2 km before the place and not 3.6; 4th Light Division, taken in 12 of 12 and not 3; the Polish 36th,
place kept in 12 and not 4; but the 2nd Panzer Division took a place in 0 and not 12, because he stopped to fight everybody on the way. So it matters, both ways.

**What is won on the field is won on the map** (`Fights::decide()`, only in a game with a player and only for battles he opened). Before, a battle by the theatre's rules ended where it had begun: of nine attacks looked at for ten
hours the attacker had the place on the field in several and the square on the map in none. Now, when he who came for a place holds it (`sim::holds()`: five companies within two kilometres, the other at most one to four) with twice
the other's strength, five hours into it at the earliest, or when the battle ends or the player gives it back, the other gives up the square and he moves in. Fifteen calls, staff alone: seven squares won. All these numbers are ours.

**All in at once** (`Battle::everybody()`, `throwIn()`): a staff attacks with a regiment. When the first attack is over, or after 100 minutes, and three battalions or more have not been in, the player is asked whether they all go,
the guns first, and against which of two places (with how many companies are known there); afterwards he hears how many got through and what it cost. Twelve seeds, seven hours, by the staff's own lights, staff alone / all at the first
place / all at the second: 237 / 471 / 442, 174 / 426 / 412, 474 / 578 / 569, 476 / 1112 / 615 (place taken in 3, 11, 8), 1180 / 1170 / 1287. **It is mostly the better choice, so not yet a hard one:** nothing in seven hours makes him pay
for having no reserve. For a division that holds it changed nothing in the two fights looked at.

### What decided it

`src/sim/decided.cpp` reads one true sentence out of what the battle has written down: guns silenced, companies that ran within an hour, a counter-attack, a battalion that came late, battalions that never went in, tanks and what
hit them, numbers. The weights only choose between true sentences. Rather no sentence than one that may be untrue: of a battalion the player led himself (`Battle::kByHand`, an event that no diary shows) nothing is said of whether or when it went in. Who has the
place is one rule, `sim::won()`, for slip, map and diary; who only stands on it is said to stand there. `standing()` says while it goes on what is settled for the division he was called to: a line given up, the place in one hand, the day over. The slip of "Take me there" shows both; the diary says it at
the end of every battle of the player's side.

### Written and not in

- **Guns that go forward with an attack** (`Battle::guns()`, branch `combat-all`). The rule is right, the fitting before it is not: shells and `kBlood` were set when most guns stood too far back.
  Plan: both together; fit on some battles of `data/oob/battles.tsv` with sources, keep the others back as the check, write down beforehand which; then eight wars once, to see and not to fit.
- **Ruins as slow ground and cover** (9ca8793c on `combat-next`; `Battle::ruin()`; physics has read it). Eight wars: Germans +1,100 ± 3,300, Poles −1,000 ± 3,500, which says little. 16 seeds. It clashes in torn.cpp with ground's works.
- **Habits of armies** (`data/oob/habits.tsv`, branch `combat-all`): minutes for orders, attack off the march without asking, time to answer a call, guns that can be called; by army and date. Every number is ours, sources only
  for the order between the armies; Spain has none. Not measured in the war. Asked for: all minutes 30 % shorter and longer, eight pairs, before it goes in. Without it all but Germans and Finns have 90 minutes (deploy.cpp, `planHours * 5`).

**How wars are compared:** `~/ww2-data/scratch/combat/tools`: `b.sh` builds named programs, `pairs.sh` runs variants over seeds, one war at a time, and keeps finished ones; `cmp.py`, `parts.py`, `m.py`, `ends2.py` read them. Write
the question down first; 8 pairs show some 3,000 German losses, not less. The programs read `data/` from the tree while they run: whoever changes branch meanwhile compares two worlds (it happened once; `pairs.sh`
stops now). A job in the background ends after two hours. campaign's 0cc43b80 and ground's works came after all war figures above but those of the attacks.

Known to be wrong: the free battle at Mokra is held in 66 % of runs, too seldom; losses of the war are above history's (about 45,000 German for the whole campaign);
batteries do not come forward with an attack (above); a staff does not take works
one by one with engineers in front; `kBlood` is fitted to Mokra and not sourced.

### What the men on screen are

The company's state fixes how many men and vehicles exist and how many fall each minute. The renderer
places them using the formation, the terrain and the company's identity, so the same company always
looks the same. The figures never feed back into the result.

## 7. Worked example: Mokra, 1 September 1939

The 4th Panzer Division attacked the Volhynian Cavalry Brigade in woods along a railway north of
Kłobuck. The Poles held the railway all day and withdrew after dark.

### Forces

| | German 4th Panzer Division | Polish Volhynian Cavalry Brigade |
|---|---|---|
| Armour | 341 tanks: 183 Pz I, 130 Pz II, 12 Pz IV, 16 command | 13 tankettes, 8 armoured cars |
| Main units | Panzer Regiments 35 and 36, Schützen Regiment 12 | 12th, 19th, 21st Uhlans, 2nd Mounted Rifles |
| Support | Artillery Regiment 103, anti-tank, engineers, Ju 87s | Horse artillery, IV/84th Infantry, armoured train *Śmiały* |
| Anti-tank | – | 18 × 37 mm guns, 64 anti-tank rifles |
| As companies [source] | about 45 | about 40 |

Polish numbers are the *standard* four-regiment brigade, about 7,300 men, not a return for that day.

### One minute of it

Four 37 mm guns at a wood edge, 400 m from a light tank company of 22 tanks. All factors [tune]:

| Factor | Value |
|---|---|
| Aimed rounds per gun per minute | 5 |
| Hit chance at 400 m | 0.35 |
| Pierces a Pz I or II | 0.9 |
| Disables or destroys if pierced | 0.4 |
| Guns' suppression factor | 0.8 |
| Tanks exposed | 0.5 |

That is 0.25 tanks per gun per minute, or about one a minute for four guns. If a tank company stalls
at 25 % losses, the attack stops in about five and a half minutes, unless German fire suppresses the
guns or a second company arrives from the flank. Those are the two things the player should be
thinking about.

### Why it is the right first test

- One side has the armour; the other has ground, concealment and an armoured train.
- History was decided by reconnaissance, combined arms and repeated frontal attacks. A better plan
  should win, so the player has something to find.
- It is small enough to play in an evening and to run hundreds of times unattended.

### Pass marks

Run 200 unattended battles with the historical plans:

| Measure | Historical accounts | Pass |
|---|---|---|
| Poles hold the railway at dusk | Yes | At least 60 % of runs |
| Polish casualties | About 500–530, the whole brigade | Open: the battle has only the line and the guns; the band is drawn anew once it is known how the losses divide |
| German tanks out of action | 50, 62, 76 or "over 100", by source | Median 40–120 |
| German tanks repaired in two days | "Most" | At least half |

Then change one thing at a time. Better German reconnaissance, or infantry moving with the tanks,
must clearly help Germany. Removing the train must clearly hurt Poland.

And the test that matters most: **is it fun to play twice?** If not, we redesign before going on.

### What the pass is worth

`out/battle --runs 200` passes, but it is not proof that the rules are right. Read it with this in mind:

- **Fitted:** `kBlood` in `src/sim/combat.cpp`, the share of men really hit by the fire meant for them, is 0.5. It was chosen so that Mokra and
  the clashes of the first days cost about what such days cost in history. It has no source of its own yet; `data/oob/battles.tsv` is to give it one.
- **Fitted too:** the effects of the first fifteen weapons, and the weights by which a staff weighs ground against losses.
- **Done by the script, not by the rules:** the 19th Uhlans' mounted group rides against Izbiska when the Germans reach the crossing, because the
  regiment's history says so. Without that line the railway was held in 57 % of battles instead of 89 %.
- **Low:** about 410 Polish and 290 German losses, where the encyclopaedias give 500 to 530 and "several hundred".
- **Assumed:** dawn mist, the hours of the second train, and where each company stood.

### Conflicts in the sources

- German tank losses differ by a factor of two or more, partly because many tanks were repaired.
- One article lists the 18th Infantry Division in XVI Corps; the order of battle has the 14th and 31st.
- Polish horse losses are given as 300 and as 500.

These figures come from encyclopaedia articles. Before Mokra is final they need checking against
proper histories and unit records.

## 8. Germany

The nation layer decides what the army can do. Everything is monthly, with daily delivery.

| System | Player decides | What it limits |
|---|---|---|
| Manpower | Call-up classes; army, air force, navy or industry | New divisions, replacements, output |
| Steel and coal | Shares for ammunition, vehicles, aircraft, U-boats, rail | All production |
| Fuel | Stock, synthetic plants, imports, allotments by front | Armour, trucks, aircraft |
| Ammunition | Output by class, stockpiling | Length and number of offensives |
| Rail | Priority by line, repair, gauge conversion in the east | Troop moves, supply |
| Equipment | Models in production, refits, design timing | Quality of divisions |
| Formations | Raise, refit, merge, disband | Size and shape of the army |
| Air | Missions by zone: superiority, support, interdiction | Losses, spotting, movement |

- Most of the army moves by horse. Only about a tenth was motorised in 1940 [source]. Supply must show this.
- Starting stocks and monthly output [source]. Candidates: Tooze, *The Wages of Destruction*; Harrison;
  the US Strategic Bombing Survey.

### Other nations

They use the same companies, combat and command AI. Their economy is a schedule of arriving divisions,
replacements and equipment, reduced when they lose territory, factories, ports or trained men.

**The Soviet Union** gets more than that, because it decides the war:

- September 1939: 33 or more divisions and about 4,700 tanks enter eastern Poland.
- June 1941: 220 Soviet divisions in the theatre face 152 German and 14 Romanian.
- It needs its own schedule for mobilisation, factory evacuation, officer quality and command delay.

### Occupation and atrocity [proposed]

The player runs Nazi Germany, so the game has to be honest about it.

- Persecution, mass murder and forced labour are stated as facts where they touch the campaign.
- They are never a player option, a bonus or a hidden optimisation. Where forced labour affected real
  output, the game says so.
- No swastikas or SS insignia in the art; use the Balkenkreuz and national colours. This also avoids
  separate versions for countries that restrict those symbols.

## 9. Technology

### Structure

| Part | Contents | Depends on |
|---|---|---|
| `sim` | Companies, combat, command AI, nation, timeline | Nothing: no Vulkan, no SDL |
| `render` | Vulkan renderer for this game only | Vulkan |
| `app` | Window, input, audio, interface | `sim`, `render`, SDL3 |
| `headless` | Runs battles and campaigns unattended, prints results | `sim` |
| `tools` | Map and unit data pipeline | GDAL, Python |

C++20 and CMake. The simulation runs on its own threads; the renderer reads finished ticks.

### Deterministic simulation

- Read the last tick, write the next. Units never see half-updated neighbours.
- Random numbers come from (seed, tick, company, purpose), so thread order cannot matter.
- Stored state is integer.
- Automated test: one thread and eight threads give the same state hash after every game hour.
- What the camera sees never affects the simulation.

This gives replays, bug reproduction, mass balance runs, and a path to multiplayer.

### Size and speed

- The Polish campaign needs about 10,000 companies, and the western front adds more [tune]. The long war is designed for 60,000 [tune].
- At "Fast", a tick has 6.9 ms. With 60,000 companies and 10 % in contact, three worker cores at 70 %
  efficiency allow about 2.4 µs per company in contact. That is tight. If it does not fit, the clock
  slows; the simulation is never simplified.
- Start single-threaded. Add threads when the headless runner shows the need. The `mmo` retrospective
  is clear about building this too early.

### Vulkan

- **Baseline:** 1.3 with dynamic rendering, synchronization2, timeline semaphores, buffer device
  address, descriptor indexing and indirect draw count. No mesh shaders or ray tracing.
- **Development floor:** the thin client's Ryzen 3 5400U with integrated Vega (RADV, Vulkan 1.4),
  1080p. The 60 fps target is on hold there: it is a low-end machine, and speed is not a priority yet (user, 2026-12-21).
- **Libraries:** volk, Vulkan Memory Allocator, Dear ImGui for tools, RmlUi for the game interface.
- **Passes:** a hand-written list. No render graph.

| Pass | Budget |
|---|---|
| Streaming and GPU culling | 1.5 ms |
| Terrain | 4.5 ms |
| Woods and buildings | 3.5 ms |
| Men and vehicles, up to 5,000 | 3.5 ms |
| Fronts, plans, markers | 1 ms |
| Lighting, post, interface | 2 ms |
| **Total of 16.6 ms** | **16 ms** |

- **Precision:** world positions are 64-bit on the CPU; the GPU gets positions relative to the camera.
  At the edge of a map this size, 32-bit floats can only step in quarter metres, which would visibly
  shake up close.
- **Terrain:** quadtree of tiles, loaded from disk by zoom, blended between levels.
- **Men:** a compute pass expands companies into figures. Animated mesh when near, simple mesh further
  out, flat image beyond, then the marker.

### Machines

Edit in the shared tree, build on `fpga` in a container, run on the thin client. The toolchain
(CMake, Vulkan SDK, GDAL) is not installed on the thin client.

## 10. Milestones

| # | Milestone | Done when |
|---|---|---|
| 1 | **Map.** Vulkan renderer, all of Europe's terrain, 1939 borders and cities, continuous zoom | All of Europe to any one field at 60 fps on the thin client, no visible loading or shaking |
| 2 | **Mokra.** Combat, command AI, planning tools, visible men | Section 7 pass marks, and it is fun |
| 3 | **Poland 1939.** All German, Polish and Soviet divisions, supply, air support; France and Britain in the west; every neutral army in place | Complete campaign, playable start to finish; unattended runs usually end in 4–7 weeks |
| 4 | **Germany.** Section 8, and the winter of 1939–40 | Choices made in autumn visibly change the army of May 1940 |
| 5 | **The West.** Denmark, Norway, Low Countries, France | May–June 1940 plausible in unattended runs |
| 6 | **The East and the long war.** 1941 to 1945 | 60,000 companies at the target speed; full war completes |

Milestone 3 is the first complete game. If work stopped there it would still be worth having.

## 11. Main risks

| Risk | How we find out early |
|---|---|
| The command AI is stupid, and delegation fails with it | Milestone 2, before any large hand correction of the map |
| Company combat is dull to plan | Milestone 2 |
| Slow clock and drawn men do not fit together | Milestone 2 |
| 1939 map corrections take far too long | Correct the Mokra area by hand first and measure |
| All of Europe is too much data to stream or ship | Milestone 1: pack the whole map and measure size and loading |
| Unit data for hundreds of divisions | Generate companies from division types; hand-enter only exceptions |
| Long-war speed | Headless test with 60,000 invented companies during milestone 2 |

## 12. Open decisions

1. **How far can the player leave history?** For example, not attacking the Soviet Union in 1941.
   Proposed: allowed. The Soviet army keeps growing on its real schedule and attacks when its own
   assessment says it can win.
2. **Section 8's treatment of atrocity.** Proposed as written.
3. **Will it be sold?** Assumed possible, so non-commercial data is avoided.
4. **A name.**

## Sources used

- Battle of Mokra: <https://en.wikipedia.org/wiki/Battle_of_Mokra>, <https://pl.wikipedia.org/wiki/Bitwa_pod_Mokrą>
- Brigade: <https://en.wikipedia.org/wiki/Volhynian_Cavalry_Brigade>, <https://pl.wikipedia.org/wiki/Wołyńska_Brygada_Kawalerii>
- Polish brigade equipment: <https://en.wikipedia.org/wiki/Polish_cavalry_brigade_order_of_battle_in_1939>
- Armoured train: <https://en.wikipedia.org/wiki/Śmiały_(armoured_train)>
- German division: <https://en.wikipedia.org/wiki/4th_Panzer_Division>
- German order of battle: <https://en.wikipedia.org/wiki/German_order_of_battle_for_the_invasion_of_Poland>
- Soviet entry into Poland: <https://en.wikipedia.org/wiki/Soviet_invasion_of_Poland>
- 1940 and 1941 strengths: <https://en.wikipedia.org/wiki/Battle_of_France>, <https://en.wikipedia.org/wiki/Operation_Barbarossa>
- Copernicus GLO-30 licence: <https://documentation.dataspace.copernicus.eu/APIs/SentinelHub/Data/DEM/resources/license/License-COPDEM-30.pdf>
- ESA WorldCover: <https://esa-worldcover.org/en/data-access>
- CShapes 2.0 licence: <https://www.research-collection.ethz.ch/handle/20.500.11850/487987?show=full>
