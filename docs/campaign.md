# The campaign: the war above the battlefield

`src/campaign/` runs every division in Europe from 1 September 1939, an hour at a time, on squares of 8 km.

| File | Holds |
|---|---|
| `campaign.hpp` | All types, with what each field means |
| `campaign.cpp` | The hour, the timeline, ownership, rest and wear, the player's orders, sectors |
| `move.cpp` | Marching, finding the way, trains |
| `combat.cpp` | Division against division |
| `supply.cpp` | Railheads, roads, pockets, repairing lines |
| `command.cpp` | Plans of armies, orders of corps, drills of divisions, national reserves |
| `economy.cpp` | Germany's war economy behind the front: what goes there and what comes back |
| `air.cpp` | Missions by zones of 128 km |
| `intel.cpp` | What each nation knows of the others |
| `player.cpp` | What a player can ask and order |
| `history.cpp` | The timeline, answers to an attack, the German-Soviet line |
| `sector.cpp` | Divisions handed to a company battle and back |
| `save.cpp` | The state to bytes and back |
| `ground.cpp`, `load.cpp` | A start made from the map and the text files |
| `layer/theatre.cpp` | The map layer of the game (built into `ww2`, not into the library) |

## Run it

    out/campaign --runs 50              # against history
    out/campaign --log --seed 3         # one war, told as events
    out/campaign --watch "4th Panzer"   # one division, day by day
    out/campaign --map shots/m          # pictures of the front (PPM), on eight days
    out/campaign --save FILE, --load FILE
    out/test_campaign                   # the rules, on an invented land; no map needed
    out/ww2 --no-battle --advance 10515 --shot a.png:20.5:51.8:1000000       # 8 September at noon

In the game: F6 supply, F7 everything (not only what Germany knows), left click a counter, right click sends it,
Backspace gives it back to its staff. `WW2_OOB=DIR` reads other orders of battle.

## For the interface

Everything is a member of `Campaign`; `campaign.hpp` has the types. `player` is the player's country. **Asking changes nothing, and
an order starts nothing before it has arrived.** Texts: `words(Answer)`, `words(Reason)`, `words(Progress::Doing)`, `place(square)`.

| To | Call |
|---|---|
| See what an order to a division would do | `consider(unit, Mission, square)`: `Reply` with the answer, hours until it arrives, hours to march, odds in per cent, the way |
| Give it | `order(...)`, same reply; `entrain(unit, square)` by rail. The division is `held` until `release(unit)` |
| Know how it gets on | `progress(unit)`: doing, target, hours left, the order still on its way and when it arrives, why it rests or is stuck |
| Command a corps, army or army group | `Directive` {stance, objective, axis, line, left and right boundary}: `consider(hq, d)`, `direct(hq, d)`. `Attack` needs an objective or leaves it to the staff; `Hold`, `Delay` and `Withdraw` take a line of squares; `Halt` stops |
| See the plans a staff weighs | `Hq::options`, best first, as of its last look; `weigh(hq)` for now. Each has a name, score, chance, days and one arrow for each corps |
| Decide | `approve(hq, option)`, as it is or with other squares in its arrows. `ask(hq, true)`: from then on the staff asks (`Event::Asks`) before it changes its plan |
| Give a headquarters back | `releaseHq(hq)`: its staff returns to what it had in mind before |
| Show foreign troops | `sightings(player)` and nothing else: place, hour, estimate of men, kind and name if known, from peace files or seen. True for everybody who is not a friend, in peace too. `Sighting::unit` is only a key for the counter |
| Tell the war | `events`, each with side, square, weight (0 detail, 1 a line, 2 slow down, 3 stop), unit or headquarters. Show those that `hears(player, e)` |
| Show losses | totals in `nations[n]`; `tolls`, one for each nation at war and day, for graphs |
| Leave history | `decisions()`: the player's steps still to come, first the invasion itself on 1 September; `decide(turn, no)` before the first `step()` calls it off. `declare(player, n)`: war from the next hour; `answers.tsv` and the timeline say who comes to help |

Before the first step there is no war yet: orders across the border are accepted because the timeline has it for that morning. After
the Soviet entry `Event::Demand` tells the player to clear the land beyond the line; divisions he holds there can stay, and may
bring war.

## Data

`data/oob`: units, division types, timeline and its actions, later formations, and the British divisions' crossings. `data/campaign` is this area's: `plans.tsv` (what each army sets out to do), `answers.tsv` (who comes
to whose help), `nations.tsv` (how nations fight), `lines.tsv` (works, the German-Soviet line), `cities.tsv`, `air.tsv`. Each file explains itself at the top.

## Rules

**Ground.** Cover and relief come from the map's 1 km tiles; a river lies between two squares when the line between their
centres meets it; railways link the squares they pass. Roads are not on the map yet: a figure per country stands in (invented).

**Movement.** A division type's `speed_km_day` is a day's march. Ground, rivers, enemies close by, tiredness, lack of
supply and enemy aircraft by day slow it. At night only those march who must. By rail: 15 to 25 hours to load, about 30 km/h,
as long to unload; each square of line passes three trains an hour, and a line that is cut puts the train down where it is.

**Supply.** Cities feed whole lines; captured lines are repaired outwards from the railhead, about 10 km a day for
Germany. By road supply is full to 40 km and gone at 250, sooner for horse columns. An area cut off from its country lives on the
stores of its towns. Below 30 % of supply a division fights and moves worse; at none it falls apart.

A division carries food and fodder (`supply`), shells (`ammo`) and fuel (`fuel`), each from 0 to 1000. Every hour takes some food,
a march fodder or petrol, a fight shells; what the road brings is shared by what is lacking. Without shells or food it fights
badly and in the end gives up, without fodder or petrol it crawls. Staffs look at the shortest of them.

**The economy behind it.** `Campaign::home` holds Germany's `nation::Economy` ([economy.md](economy.md)); the other nations have none, and for
them only transport limits supply. Every evening at eleven `account()` tells it which regions are held (`data/campaign/economy.tsv`), who
fell, which weapons are gone and what the depots of each front lack, and gets back what left the works' depots some days before:

- *Shells and fuel* go to a depot for each front, which feeds the divisions there. A missing class of shell counts for more than its share.
- *Men* sent to a front fill its resting divisions, at most `replace` a day. *Tanks, guns and aircraft* go where they are missing.
  Squadrons without spirit stay on the ground; the shares of the sheet's page Air weigh their tasks.
- *Divisions* the economy has formed take the names of `units_later.tsv` in turn, whatever date stands there, then new ones. One
  broken up leaves the map. One destroyed is struck off, and its men are lost to the economy.
- *Railway troops* set how fast lines are repaired.
- What is taken with a country (`needs` in `data/nation/events_history.tsv`) is taken when its region falls. Trade and bombing still
  follow the calendar.

Until the player signs a plan of his own on the sheet (key E), history's decisions are taken day by day. `out/campaign --log` ends with the
economy's books by month. `WW2_NO_ECONOMY=1` leaves it out.

**Combat.** Fighting strength = men + 0.11 per thousand for each gun + tanks, times training, cohesion, supply and rest. Ground,
digging, works and towns multiply the defender. Three divisions fill a square; attacks from several sides count more.
Losses follow the other side's strength; cohesion falls much faster than men. An attack stalls below 600, a division gives
way below 400 and runs below 200: the company battle's thresholds. With no way out it holds until it lays down its arms.

**Land.** A square belongs to who stands on it, then to who stands beside it unopposed. Land with no defender within 24 km goes
to the attacker slowly: border troops and police follow the army.

**Command.** Every nation has its own reports: what stands within 16 to 24 km of its troops, what aircraft find, and guesses that
grow old. Armies plan on those only. An attacking army weighs driving on its next objective, closing a pocket behind each of the
three strongest groups it knows of, a broad advance, and a halt, by a quick force ratio. A holding army stays, strikes at a
neighbour who has gone too far, or falls back to its next line when too many of its divisions are shaken or turned. Orders reach
the troops after the nation's `plan_hours`. Attackers of `plan_hours` 8 or less go on to the next task without being told.

**History.** The timeline declares wars when its condition holds. Conditions that can be judged from the simulation (is a country
at war, fallen, an enemy) are; others are taken as met. The Soviet Union enters on 17 September, or early once Poland has lost two thirds
of its army or, for two days, its capital. Then Polish staffs near a neutral border make for it, and Germany stops at the line of 28 September
(the first line, on the Vistula, is left out).

**Determinism.** Chance comes from (seed, hour, who, purpose). State is integers. The test compares hashes on one and six threads,
and a war saved and loaded at a dozen hours with one that was not.

## Agreement with the company battle

The two never call each other. They share the thresholds above and one battle: `test_campaign` fights 4th Panzer Division
against the Volhynian brigade at Mokra a hundred times with this area's rules and holds it to the same marks as
`out/battle`: Polish men lost 350 to 750, German 250 to 1,200, tanks out of action 40 to 120, the brigade still there at dusk. When the battle's rules
change so that those marks move, change `hurtD`, `hurtA` and `hit` in `combat.cpp` to follow.

**Opening a sector.** `Campaign::open(cell, reach)` returns a `Sector`: every division within reach with its men, tanks, guns, cohesion,
supply, fatigue, digging, facing, mission and target. Those divisions then stand still in the campaign (`State::Away`), while the war around them goes
on. Whoever fights the battle splits divisions into companies (`data/oob/company_layout.tsv`), and gives back an `Outcome`: one
line per division with what is left of it and the square it ends on. `Campaign::close` books the losses. Nothing uses this yet.

## How close it is

The rules were fitted by running the war, mostly on seeds 1 to 60, so those flatter it. On a hundred others (`--seed 1000`) one mark
fails: 47 % of the Polish army is lost west of Vistula and San, and 50 is wanted. Which armies get away differs from run to run. The ranges in
`main_campaign.cpp` are ours; the historical figures beside them are the usual published ones.

## Not there yet


- No navies. Troops cross the sea only on the dates in `moves.tsv`; nobody can order it.
- No weather.
- Only Germany has an economy. The calendar of the other powers (`data/nation/nations.tsv`) is not used yet: they get `replace` men a day and `units_later.tsv`.
- Italy, the Balkans and Africa share Germany's front "south", the Soviet Union and all neighbours not named in `economy.cpp` the front "east".
- The Soviet gauge is only a slower repair of lines.
- Timeline actions other than `war` and `mobilise` (annexations, bases, cessions, peace) are told, not carried out.
- Countries fight with one skill for everyone; training differs only by kind of division.
- German losses come out about half as high again as they were, tanks written off likewise. Lower rates would break the marks at Mokra.
