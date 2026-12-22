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
| `savefile.hpp` | One file for a whole game: header, parts, hashes |
| `battlefield.hpp` | A sector as a company battle on the real ground, and its result carried back |
| `deploy.hpp`, `deploy.cpp`, `chart.cpp` | Where every company of every division is at any minute |
| `posts.cpp` | What each division did hour by hour, as far back as deploy needs it |
| `layer/stage.cpp` | The divisions near the camera, company by company, for the units layer |
| `ground.cpp`, `load.cpp` | A start made from the map and the text files |
| `layer/theatre.cpp` | The map layer of the game (built into `ww2`, not into the library) |

## Run it

    out/campaign --runs 50              # against history
    out/campaign --log --seed 3         # one war, told as events
    out/campaign --watch "4th Panzer"   # one division, day by day
    out/campaign --map shots/m          # pictures of the front (PPM), on eight days
    out/campaign --save FILE, --load FILE
    out/campaign --sectors 4 --hours 12 # clashes as company battles, beside what the theatre makes of them
    out/campaign --mokra                # Mokra as a sector of the war, and what follows from it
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
a march fodder or petrol, a fight shells; what the road brings is shared by what is lacking. Without shells it fights at half
strength, without food it loses heart and in the end gives up, without fodder or petrol it crawls. Staffs look at the shortest of them.

**The economy behind it.** `Campaign::home` holds Germany's `nation::Economy` ([economy.md](economy.md)); the other nations have none, and for
them only transport limits supply. Every evening at eleven `account()` tells it which regions are held (`data/campaign/economy.tsv`), who
fell, which weapons are gone and what the depots of each front lack, and gets back what left the works' depots some days before:

- *Shells and fuel* go to a depot for each front, which feeds the divisions there. A missing class of shell counts for more than its share.
- *Men* sent to a front fill its resting divisions, at most `replace` a day. *Tanks, guns and aircraft* go where they are missing.
  Squadrons without spirit stay on the ground; the shares of the sheet's page Air weigh their tasks.
- *Divisions* the economy has formed take the names of `units_later.tsv` in turn, whatever date stands there, then new ones. One
  given up in history or on the sheet leaves the map, and its men and weapons go back to the depots; one sent home on leave gives its men to the works until they are called again; neither counts as losses. The light
  divisions of 1939 become the 6th to 9th Panzer Divisions from October. One destroyed is struck off, and its men are lost to the economy.
- *A worn division* can be sent to rest (`rest()`): by a railway of ours, 50 km from the enemy. It comes back after weeks, full, built after the pattern of the day, and less experienced.
- *Railway troops* set how fast lines are repaired.
- What is taken with a country (`needs` in `data/nation/events_history.tsv`) is taken over some weeks when its region falls. A blockade begins with the war it belongs to, and bombs
  fall on their day in history only while that war is fought (`war` in the same file). The rest of trade follows the calendar.
- *The diary* says each quarter how the steel was divided and who comes away worst, and each month that the record of what was done behind the fronts is on the page Report.

Until the player signs a plan of his own on the sheet (key E), history's decisions are taken day by day. `out/campaign --log` ends with the
economy's books by month. `WW2_NO_ECONOMY=1` leaves it out.

**Combat.** Fighting strength = men + 0.11 per thousand for each gun + tanks, times training, cohesion, supply and rest. Ground,
digging, works and towns multiply the defender. Three divisions fill a square; attacks from several sides count more.
Losses follow the other side's strength; cohesion falls much faster than men. An attack stalls below 600, a division gives
way below 400 and runs below 200: the company battle's thresholds. With no way out it holds until it lays down its arms.

**Sieges.** A town with a garrison of its own is starved before it is stormed: the attacker wants twice his usual odds on the first day, and a tenth less than
usual once it has been shut in for twelve days or its stores are gone. A division shut in for three days, without supply and past caring, gives up whether attacked or not.

**Land.** A square belongs to who stands on it, then to who stands beside it unopposed, unless he is shut in or on the run. Land with no defender within 24 km goes
to the attacker slowly: border troops and police follow the army.

**Command.** Every nation has its own reports: what stands within 16 to 24 km of its troops, what aircraft find, and guesses that
grow old. Armies plan on those only. An attacking army weighs driving on its next objective, closing a pocket behind each of the
three strongest groups it knows of, a broad advance, and a halt, by a quick force ratio. A holding army stays, strikes at a
neighbour who has gone too far, or falls back to its next line when too many of its divisions are shaken or turned. Orders reach
the troops after the nation's `plan_hours`. Attackers of `plan_hours` 8 or less go on to the next task without being told.

**History.** The timeline declares wars when its condition holds. Conditions that can be judged from the simulation (is a country
at war, fallen, an enemy) are; others are taken as met. The Soviet Union enters on 17 September, or early once Poland has lost two thirds
of its army or, for two days, its capital. Then Polish staffs near a neutral border make for it, and German staffs go back behind the line of 28 September
(the first line, on the Vistula, is left out), while the land beyond it passes to the Soviet Union as its troops come up.

**Determinism.** Chance comes from (seed, hour, who, purpose). State is integers. The test compares hashes on one and six threads,
and a war saved and loaded at a dozen hours with one that was not.

## Agreement with the company battle

The two never call each other. They share the thresholds above and one battle: `test_campaign` fights 4th Panzer Division
against the Volhynian brigade at Mokra a hundred times with this area's rules and holds it to the same marks as
`out/battle`: Polish men lost 350 to 750, German 250 to 1,200, tanks out of action 40 to 120, the brigade still there at dusk. When the battle's rules
change so that those marks move, change `hurtD`, `hurtA` and `hit` in `combat.cpp` to follow.

The company battle has since become bloodier: about 700 Polish and 800 German men and 100 tanks at Mokra, near the top of the marks,
where the theatre gives 380, 250 and 40, near the bottom. In twelve hours of six clashes in the first days (`--sectors 6`)
attackers lost fourteen times as many men in the battles as by the theatre's rules (7,800 against 560), defenders almost twice as many, and the defence gave way in all six, by
the theatre's rules in four. A player who fights his
sectors himself pays more for them than a staff would. The two need one more fit, when the battle's rules stand still.

## Sectors

`battlefield::clashes(war, nation)` lists where divisions fight now or will within hours. `raise(world, layout, war, clash, error)` cuts 32 km of
ground out of the map around it, opens the sector, and builds the battle at the theatre's hour: every division becomes the
companies of `data/oob/company_layout.tsv`, in battalions with a staff above them, at its present strength, spirit, digging and supply.
Company types the battle does not have yet are played by the nearest it has; what it has no use for is left out. `settle(war, tie, battle)` can
be called at any time and gives the `Outcome` for `Campaign::close()`: losses, prisoners, broken and lost tanks, guns, spirit, supply, and the square each
division stands on now. The rest of the division, behind the line, is counted in.

While a sector is open its divisions are `State::Away`: they hold their square, but the theatre can neither move nor hurt them. **Nothing here runs a
clock.** Any number of sectors may be open, for any time; each result names its own.

`joinMokra(war, battle, scene)` makes the hand-made battle of Mokra such a sector: open it when the battle starts, `settle` and `close` when it ends, and 4th
Panzer Division goes on from where the battle left it, with the tanks it has left.

`Tie` ties a battle to its sector and is saved beside it. `Tie::scene` names the ground; `ground(world, scene, ...)` makes it again after loading.

## Where the companies are

`deploy::Division` says where every company of a division stands or marches at a given minute; `deploy::put()` puts a division into a battle at just those places,
so that a fight opens around the troops one has been looking at. Both know nothing but the war's state: `Unit::been` (what the division did, hour by hour) and `Unit::stood`
(where a battle left its companies). Who looks, from where, how often and at what speed changes nothing; `out/test_deploy` holds it to that.

**Who.** `unfold()` makes a division out of `company_layout.tsv`; behind the fighting companies come staffs, signals, columns, hospitals and workshops from `structure.tsv` and
`support_units.tsv`, cut into companies of about 150 men, and then the battalions its corps or army has lent it. The n-th company is always the n-th. Staffs, columns and
aircraft guns are drawn and march with the rest, but take no part in a battle: meanwhile they stand behind the line.
**Stand-ins:** 51 types of the smaller armies and Italy have no layout. They get companies of their kind from other armies, by their own numbers of battalions, guns and
tanks (`standIn()`), and no services; `test_deploy` lists them.

**When.** The theatre moves by the hour, companies by the minute. The picture is an hour and 6 to 19 minutes behind the theatre (by division, always the same), so that it knows where
the next hour leads. When something changes, companies walk over at their own pace; whoever is still late after six hours hurries. Nobody is ever put somewhere.

**Where.**
- *In line* (an enemy or his border next to it, or an attack going on): as in a battle, front line 2.5 km before the middle of the square, for an attack 2 km from the enemy's; guns behind, columns in
  the villages behind the guns. Up to so many divisions as stand on a square share its width.
- *On the first morning*: where history had them. `data/oob/positions.tsv` gives regiments and battalions a place, front and width; they keep it until the division leaves its square,
  and the rest lines up behind them. Parts more than 12 km from their division are left out.
- *At rest*: in and around the villages of the square, along their streets.
- *Marching*: on one, two or three roads by its size, scouts first, guns between the battalions, columns last. A first-wave infantry division takes 12 to 15 km of each of three roads, 39 km in all, columns included. The
  theatre's place is where a third of the fighting troops has passed. Ways are found over cells of 31 or 62 m, roads far cheaper than fields; near the camera `src/units` follows the bends.
- *By rail*: companies walk to the station as the loading goes on; then `trains()` has a train every half hour, following one another along the line the division has come.

All distances, times and the order of march are invented, after what field manuals of the time say in general. Squares are 8 km: two divisions that share one may use the same road.

## Saving

`savefile::write(path, file)` takes named parts: `theatre` (`Campaign::save`), `economy`, and for each open battle the battle and its tie. The header (date in the war, a line for the
list, commit) can be read alone with `peek`. It writes a new file and renames it. Damaged, cut short or from a newer
program: refused, and what is running stays as it is.

## How close it is

`out/campaign --runs 60` prints the middle run, the spread, history and the ratio of the two for 26 marks. The ranges are set around history. The rules were
fitted on seeds 1 to 60; on others (`--seed 1000`, 60 runs) 22 marks hold and four fail:

- **Radom.** Hardly any of the reserve army is lost around Radom by 16 September; about 60,000 men were taken there. It is still marching up when the
  Germans pass it, and most of it is destroyed later.
- **Bzura.** The pocket forms where it did, but is reduced some days too late: about 100,000 men by 22 September, against 180,000. In a tenth of the runs almost nobody
  is caught there.
- **Towns.** The middle one of 18 is taken for good 4 days off. Late: Gdynia, Lublin, Łódź. Kraków two days early.
- **Crowding.** Ten divisions on one square at the worst moment of the middle run.

German dead and wounded are 1.3 times what they were, tanks lost 1.3 times.

## Not there yet


- No navies. Troops cross the sea only on the dates in `moves.tsv`; nobody can order it.
- No weather.
- Only Germany has an economy. The calendar of the other powers (`data/nation/nations.tsv`) is not used yet: they get `replace` men a day and `units_later.tsv`.
- Italy, the Balkans and Africa share Germany's front "south", the Soviet Union and all neighbours not named in `economy.cpp` the front "east".
- The Soviet gauge is only a slower repair of lines.
- Timeline actions other than `war` and `mobilise` (annexations, bases, cessions, peace) are told, not carried out.
- Countries fight with one skill for everyone; training differs only by kind of division.
- Corps and army troops (`corps_troops.tsv`) do not fight yet; they are only counted, for Poland, in the men who share the army's fate (`rear`).
