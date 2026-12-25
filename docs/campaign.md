# The campaign: the war above the battlefield

`src/campaign/` runs every division in Europe from the first hour of a start (`data/starts.tsv`; the usual one is 1 September 1939, 04:00), an hour at a time, on squares of 8 km.
Hours, days and minutes are those of the one calendar, `src/calendar.hpp`: 0 is 1 January 1936, also in battles, saves, the economy and the weather. `Campaign::since()` counts from the first day, `warAge()` from
the first war; no rule may name an hour. `out/same` tells whether two builds make the same war.

| File | Holds |
|---|---|
| `campaign.hpp` | All types, with what each field means |
| `campaign.cpp` | The hour, the timeline, ownership, rest and wear, the player's orders, sectors |
| `move.cpp` | Marching, finding the way, trains |
| `combat.cpp` | Division against division |
| `supply.cpp` | Railheads, roads, pockets, repairing lines |
| `war.cpp` | A whole war in one piece (`battlefield::War`): begun from the files of a start or opened from a save, aside and checked, then put in the place of the last one at once |
| `command.cpp` | Plans of armies, orders of corps, drills of divisions, national reserves |
| `front.cpp`, `strike.cpp` | Fronts the player paints, and attacks out of them |
| `economy.cpp` | Germany's war economy behind the front: what goes there and what comes back |
| `air.cpp` | Missions by zones of 128 km |
| `intel.cpp`, `belief.cpp`, `service.cpp` | What each nation sees of the others, what it believes of them, and who else tells it something or lies to it: [intelligence.md](intelligence.md) |
| `landing.cpp`, `purposes.cpp` | Landings and coming away by sea; what fleets, aircraft and coasts have to do with it: [landings.md](landings.md) |
| `supreme.cpp`, `main_command.cpp` | The supreme command of every country: its theatres, one plan, one task for each division; the sum is `src/command` |
| `player.cpp` | What a player can ask and order |
| `aims.hpp`, `aims.cpp` | Aims he sets himself: they read the war and change nothing; [aims.md](aims.md) |
| `history.cpp` | The timeline, answers to an attack, the German-Soviet line |
| `answer.cpp` | When a front breaks: who leaves in time, who strikes at the neck, the next line behind; [enemy.md](enemy.md) |
| `groups.cpp` | Armies of the player's own: raised, joined, left, dissolved |
| `changes.cpp` | Formations that change, end and come on their dates |
| `troops.cpp` | Troops of corps and armies, lent to divisions |
| `sector.cpp` | Divisions handed to a company battle, booked and back |
| `sky.cpp` | The weather the armies feel: mud, frost, snow, ice, cold, light, and what each kind of column makes of it; [weather.md](weather.md) |
| `save.cpp` | The state to bytes and back |
| `savefile.hpp` | One file for a whole game: header, parts, hashes |
| `battlefield.hpp` | A sector as a company battle on the real ground, and its result carried back |
| `deploy.hpp`, `deploy.cpp`, `chart.cpp` | Where every company of every division is at any minute |
| `posts.cpp` | What each division did hour by hour, as far back as deploy needs it |
| `layer/borders.cpp` | Whose land is whose on the map, and the front line, by a thread |
| `layer/stage.cpp` | The divisions near the camera, company by company, for the units layer |
| `fights.hpp` | The war fought by companies: all battles at once |
| `rear.hpp`, `rear.cpp`, `layer/behind.cpp` | Life behind the front: who is on the roads there |
| `patrols.cpp` | What a front costs where nobody attacks |
| `works.cpp` | Works that are broken, worn or without their wire, from one battle to the next |
| `camp.hpp`, `camp.cpp` | What stands there: airfields, railheads, hospitals, headquarters |
| `ground.cpp`, `load.cpp` | A start made from the map and the text files |
| `layer/theatre.cpp` | The map layer of the game (built into `ww2`, not into the library) |

## Run it

    out/campaign --runs 50              # against history
    out/campaign --log --seed 3         # one war, told as events
    out/campaign --watch "4th Panzer"   # one division, day by day
    out/campaign --map shots/m          # pictures of the front (PPM), on eight days
    out/campaign --save FILE, --load FILE
    out/campaign --sectors 4 --hours 12 # clashes as company battles, beside what the theatre makes of them
    out/campaign --companies --log --days 8 --threads 4    # every fight as a battle: a line for each day and each battle
    out/campaign --why 5                # what every staff weighed and every division does on that day at noon
    out/test_fights                     # the books of the war by companies, on the real map; WW2_WEEK=1 looks at a whole week
    out/test_rear --at 19.46:51.77:5:10 # who is on the roads round a place, on a day and at an hour
    out/campaign --mokra                # Mokra as a sector of the war, and what follows from it
    out/test_campaign                   # the rules, on an invented land; no map needed
    out/ww2 --no-battle --advance 10515 --shot a.png:20.5:51.8:1000000       # 8 September at noon

In the game: F6 supply, F7 everything (not only what Germany knows), left click a counter, right click sends it,
Backspace gives it back to its staff. `WW2_OOB=DIR` reads other orders of battle.


## A start in peace

`data/starts.tsv` has a second line, 1 January 1936; `--start 1936-01-01`, or the leaf of January on the front page. What differs there:

- The land belongs to whom `World::ownersOn` says for that day; borders, tints and names of the map follow `Campaign::law` from then on (`Theatre::lands`).
- Nobody is at war (its timeline is empty), so every army is in its garrisons with the men of `strength_pct`, as `standDown()` would leave it, and is called up by its government.
- Governments decide, by `src/states`; the economy is the one of peace, and asks them for the causes of its plan. Divisions it raises come with their own name, garrison and parents; at mobilisation the reserve divisions follow after the days of their wave.
- **What the player's own government wants** lies on his desk for the days its preparation takes: `memos()` and `sign()` in `chancellery.cpp`, with prewar's texts (`data/states/papers.tsv`), what our missions report, what the army has, and a price under each
  answer. Silence is yes. The same for four steps of a crisis: the day set, a conference's offer, a demand to go back, an enemy who asks for terms. An attack is laid before him by the desk as in 1939.
- **Who decides is one switch**, `Campaign::playerDecides`, and the user has not decided it yet. False: the same papers come as notices, and his orders in a crisis are not heard. `WW2_GOVERNED=1` tries it.
- **The others' armies grow too** (`growth.cpp`). A division of `data/oob/raising.tsv` is begun when what it needs has come about, as long after it as in history, sooner or later by the pace its government arms at; resolutions about armies are rows of
  `data/oob/decisions.tsv`, which governments of a start before 1939 take as acts of their own. A call-up makes the divisions of `reserves_1936-01-01.tsv` out of the standing ones, each some days after the order; sent home they are lists again. In the
  forces that governments reckon with, what could stand in thirty days counts. So France has 39 divisions and fortress brigades in January 1936, and reckons with 88 divisions.
- **Who attacks in a war nobody has written plans for** (`assemble.cpp`, `test_attack`). Only the countries in `plans.tsv` begin with intentions (`Nation::plans`); for all others, in both starts, one rule. The order that starts a war says it: `Turn::Enter` marches in, `Turn::War`
  only declares. The attacker's armies nearest to that border get `Stance::Attack`, until they are two and a half times as strong as the one attacked; at the borders of those who would come in for him, and of its other enemies, armies of a third of their strength stay, but never more than
  half of all. Everybody else holds. The third and the two and a half are ours. Tried in eight seeds each with the armies of 1936 (`out/outbreak`): a tenth or two thirds instead of the third change nothing at all, for Germany has three armies in peace, and one stays in the west either way; one and a half, two and a half or four times change nothing for Germany and Italy, who are not that strong. For the Soviet Union they do: with four times Finland falls in 8 of 8 wars by day 55 instead of 2 of 8 in sixty days. War is also the order to call everybody up. When a government has put a claim and called up reservists for it, its armies go to that border at once, by rail (`assemblies()`).
- **Works stand from the year they were built** (`lines.tsv`, `Campaign::fort()`): no Westwall before May 1938; Czechoslovakia's border works grow from 1936 to September 1938. Courses and years are those of data/map/forts.tsv, strengths ours.
- **Field armies.** Italy, Bulgaria, Hungary and Spain have one staff over all their divisions in the file of 1936, France one over eighteen corps. `fieldArmies()` makes armies of about eight divisions out of what stands together. They have numbers and no history: ours.
- A call-up in part takes its men out of the works, mines and farms, and gives them back (`Economy::recall`). Brigades of cavalry become the light divisions they were made into.
- `types=` names three files, for the divisions of 1936 and those raised later.
- `out/peace --until 1940-01-01` runs it without a window, tells who does what, measures it (some 15 ms a day) and checks that a saved peace goes on the same. `--papers` shows every paper, `--answer N` signs them all alike, `--armies` counts divisions.

**What comes of it**, 24 worlds from 1 January 1936 to the end of 1940, nobody answering his papers (22 December 2026, `out/peace --seed 1` to `24`): Austria joined without a fight in 21, between January 1937 and July 1938 (history: March 1938), attacked in 2; the Czech border lands
by agreement in 15; war with France and Britain in 14, over Poland in 8, over Czechoslovakia in 5, over the Rhineland in 1, the first in February 1936, eight of them between September 1938 and July 1939. Ten worlds are still without that war. Nothing here was fitted to these numbers, and 24 worlds show an order of things and no more.
Until the Chancellery was told that its currency was gone (`Economy::currency()`) there was no war at all by July 1940: that one cause carries much of it.

Not yet: an attack over the sea (Italy declares war on Albania and stays at home); armies that stand at the border of a second enemy after the first has fallen hold there until somebody marches again; the others' tanks, guns and aircraft do not grow with their divisions; a government that arms pays nothing for it; two small units (a unit of the Belgian Ardennes Rifles, a Norwegian brigade) that wait for more than a call-up are left out.

## For the interface

Everything about divisions is a member of `Campaign`; `campaign.hpp` has the types. `player` is the player's country. **Asking changes nothing, and
an order starts nothing before it has arrived.** Texts: `words(Answer)`, `words(Reason)`, `words(Progress::Doing)`, `place(square)`.

| To | Call |
|---|---|
| See what an order to a division would do | `consider(unit, Mission, square)`: `Reply` with the answer, hours until it arrives, hours to march, odds in per cent, the way |
| Give it | `order(...)`, same reply; `entrain(unit, square)` by rail. The division is `held` until `release(unit)` |
| Know how it gets on | `progress(unit)`: doing, target, hours left, the order still on its way and when it arrives, why it rests or is stuck |
| Command a corps, army or army group | `Directive` {stance, objective, axis, line, left and right boundary}: `consider(hq, d)`, `direct(hq, d)`. `Attack` needs an objective or leaves it to the staff; `Hold`, `Delay` and `Withdraw` take a line of squares; `Halt` stops |
| See the plans a staff weighs | `Hq::options`, best first, as of its last look; `weigh(hq)` for now. Each has a name, score, chance, days and one arrow for each corps |
| Send divisions to an ally over the sea without having been asked | `maySend(ally)` how many, six at most; `sendTo(ally, many)`; `keepHome(ally)` those that have not sailed; `dispatch(c, ally, many)` who, and the day each is ashore. Page: `src/ui/abroad.cpp`, both ways |
| Call the heavy guns of quiet fronts to an attack | `heavies(hq)`, `bring(hq, ...)`: with the slip of the attack |
| Give new divisions to the general staff | `give(list, -1)`: to the army with most before it for what it has; an army of the player's is full at `kFull`, eighteen. `test_given` holds these three |
| Move corps troops | `lendTo(troop, unit)`, -1 back to the staff; `aid(unit)`: what they add there |
| Decide | `approve(hq, option)`, as it is or with other squares in its arrows. `ask(hq, true)`: from then on the staff asks (`Event::Asks`) before it changes its plan |
| Give a headquarters back | `releaseHq(hq)`: its staff returns to what it had in mind before |
| Show foreign troops | `sightings(player)` and nothing else: place, hour, estimate of men, kind and name if known, from peace files or seen. True for everybody who is not a friend, in peace too. `Sighting::unit` is only a key for the counter |
| Tell the war | `events`, each with side, square, weight (0 detail, 1 a line, 2 slow down, 3 stop), unit or headquarters. Show those that `hears(player, e)` |
| Show losses | totals in `nations[n]`; `tolls`, one for each nation at war and day, for graphs |
| Leave history | `decisions()`: the player's steps still to come, first the invasion itself on 1 September; `decide(turn, no)` before the first `step()` calls it off. `declare(player, n)`: war from the next hour; the governments say who comes to help (`wouldFight()` asks them beforehand) |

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

**Rivers.** Between 21 and 24 December 2026 no square knew one, and nobody noticed: whatever was measured in those days was measured without them. Now 31,449 squares of Europe have a river on one of their sides, 15,148 a great
one (`out/test_rivers`; `out/test_enemy m` prints what they cost at Warsaw, Sedan and Taipale). All numbers ours:
- *Going over*: at home half an hour, over a great one an hour and a half for the queue at the bridge. On the enemy's land 9 hours for a great river, 2.5 for a small one on wheels, 1.5 on foot, if his troops are known to be on
  the other bank; half of that where nobody is known, for then a bridge often stands. The staffs look for their way by the same hours.
- *An attack over it* (`across()`) keeps half of its strength over a great river and three quarters over any other (with bridge builders 65 and 88 per cent) where somebody has dug for two days on the other bank; where he has only just
  come, 82 and 91. As his trenches go in the fight, so does the river. A staff reckons with half dug trenches.
- *Ice* that bears a column, a lorry or a tank takes all of it away ([weather.md](weather.md)).
- *Supply* counts a great river as ten kilometres of road more. Land nobody defends does not change hands over one.
- *A siege*: a great river whose other bank is the enemy's closes that side of a town. The days of a siege do not run back when a post of the ring is changed; a town with a garrison is stormed after some ten days of it.
- *What a border behind a great river is worth* to a general staff that shares out its divisions, or looks for the thinnest place: 1.7 times what stands there, as in the fight, and by the share of river along 40 km of it. With 2.5 and
  square by square twenty French divisions went to the end of the Rhine front and away again every three weeks.
- *Which rivers*: Natural Earth's, and those armies have fought over by hand, `data/map/rivers_fought.tsv` (Bzura, Narew, Meuse, Aisne, Somme and others).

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
- *Men* sent to a front fill its divisions that have lain out of the line for three days within 100 km of a railway, at most `replace` a day. *Tanks, guns and aircraft* go where they are missing.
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
What a defence costs whoever comes at it is what it has to shoot with (`kFire`), and more the better it is dug in and laid; how deep it sits is in its own losses and in how long it stands, and
not a second time in the attacker's.

**What weeks of battle take.** Fatigue goes in a night. What `Unit::spent` counts does not: each hour of battle, on either side, leaves six thousandths, and half of the sum is off the most cohesion a division can have
(`heart()`). It comes back out of the line only, one an hour from the second day on, two where its army has been told to rest. So a week of hard fighting wants some five weeks behind the front, whoever wins: a staff that puts
the same divisions at every town arrives with nothing, and a defender who relieves his gets more out of them than one who does not. Men from the depots join a division after three days out of the line, not
farther than 100 km from a railway, and are worth less than those they replace: a division that has been filled up twice is not the one of the first day. It is the same for every country. All sizes are ours ([prewar.md](prewar.md) 5.6a says on what they were tried).

**Sieges.** Towns with a garrison, stores or the government in them are starved before they are stormed (`City::strong`). The siege counts from the hour enemy
troops stand on six of the eight sides, not from when the land around changes hands. The besieger wants nearly three times his usual odds for the first week, and a
tenth less than usual after twelve days, as at Warsaw, or once the stores are gone. A garrison gives up when bread, cartridges or men run out, not for low
spirit alone. Remains of divisions beaten within 70 km gather in it, and divisions that are cut off make for such a town. Into a pocket nothing comes from outside.

**Land.** A square belongs to who stands on it, then to who stands beside it unopposed, unless he is shut in or on the run. Land with no defender within 24 km goes
to the attacker slowly: border troops and police follow the army.

**Formations** change, end and come on the dates of `unit_changes.tsv` and `units_later.tsv`, when the war allows: out of contact, on land of their own side, and only after those they are made from have ended.

**Corps troops** go every day to the divisions with the main task, march there, add their guns, tanks and engineers, and share the division's losses and fate.

**Command.** Every nation has its own reports: what stands within 16 to 24 km of its troops, what aircraft find, and guesses that
grow old. Armies plan on those only. An attacking army weighs driving on its next objective, closing a pocket behind each of the
three strongest groups it knows of, a broad advance, and a halt, by a quick force ratio. A holding army stays, strikes at a
neighbour who has gone too far, or falls back to its next line when too many of its divisions are shaken or turned. Orders reach
the troops after the nation's `plan_hours`. Attackers of `plan_hours` 8 or less go on to the next task without being told.

**History.** Governments decide (`src/states/`, [prewar.md](prewar.md), section 5; the seam is `src/campaign/states.cpp`). Every morning at six `govern()` shows them the map (`view()`: divisions there in thirty days, losses, who holds what) and carries out what they do: protests, call-ups,
declarations of war, demands, land handed over, armistices. No date brings anybody in. Of `timeline.tsv` only the first day is played, and rows whose condition begins with "Date", events from outside the map such as the cease-fire at Khalkhin Gol. The leaning towards history is one number,
`cabinets.states.leaning`, in per cent; at 0 the game runs too. With `WW2_NO_STATES=1` the old rule holds: the timeline declares wars when its condition can be met, `answers.tsv` says who helps, the Soviet Union enters on 17 September or early once Poland has lost two thirds of its army or, for two days, its capital.
`out/govern --runs 40` puts the dates beside history's, `--why DAY` shows every sum.

A country stops (`stops()`) when its government gives up, before its army is gone: by an armistice, where each keeps what he holds, or by laying down its arms. Whether and when is worked out in `src/states/`. Once the Soviet Union has marched, Polish staffs near a neutral border make for it, and German staffs go back behind the line of 28 September
(the first line, on the Vistula, is left out), while the land beyond it passes to the Soviet Union as its troops come up.

**Determinism.** Chance comes from (seed, hour, who, purpose). State is integers. The test compares hashes on one and six threads,
and a war saved and loaded at a dozen hours with one that was not.

### A quiet front

Where enemies lie next to each other and nobody attacks, `patrols.cpp` takes a few men by day: 0.02 of a thousand an hour before works of concrete, a tenth of that elsewhere, three
times as many on the first day in a square of the enemy's zone. The first number is fitted to the Saar in September and October 1939 (about 2,000 French, 666 Germans with the missing); the others are ours. By
18 October the French lose 1,400 to 1,960 and the Germans in the west 310 to 430 in three wars. It tires nobody and opens no battle.

**Who holds a front does not go on attacking** (`restraint.cpp`, `demonstrate()` and `defend()` in `command.cpp`; 23 December 2026). With the railways of map45 the west caught fire in 5 of 16 wars. Four things were wrong, none of them about the Saar:

- A demonstration made to relieve an ally lasted while any friend was at war who had declared it earlier, so France's went on for Britain's sake. Now: while an ally fights whose own land the enemy holds. When it is over and its divisions are home it hands back what it held, once, and is an army that holds like any other; one led by its staff for a player asks what next.
- Its divisions could not go home: the nearest square of their own was full of fortress troops. They take the nearest one with room.
- A counter-attack that was over went on for the divisions its order had reached after that; they attacked again whenever they had rested, some ten days apart, for months.
- An army that holds crossed the border in its counter-attacks. It does not now, as one that holds and is not attacking never did. That binds only what its staff has thought of itself: a course or an order the player has signed goes where he says.

And a rule that is new: **an army remembers what counter-attacks cost that gained nothing** (`Hq::bled`). One man in 50 lost so doubles the odds it asks for before the next one, three times is the most, half of it is forgotten in ten days, and all of it when the
ground is its own again. A demonstration that has cost one man in 200 goes no further. The numbers are ours. No army is bound by it that is to conquer something, nor one that has an order or a course of the player's; a corps he leads apart counts only for itself. His attacks out of a front and his raids are not bound and do not count; the raids of the others' staffs do.

| 16 wars of 120 days, nobody a player | map45, before | after | history |
|---|---|---|---|
| French lost by the end of December, prisoners too: middle; most | 8,900; 240,000 | 6,700; 13,700 | some thousands |
| wars with over 40,000 | 5 | 0 | |
| French dead and wounded by 18 October, 8 wars | | 1,300 to 7,900, mean 3,800 | about 2,000 |
| Germans dead and wounded, Poland and west together | 91,100 | 49,300 | |
| First Germans before Warsaw; Warsaw taken; Poland's end, days | 7.5; 24.9; 30.8 | 8.1; 25.2; 30.9 | 8; 28; 36 |
| Poland's dead and wounded; prisoners | 211,300; 611,600 | 211,500; 606,600 | |
| 6 wars, five German armies ordered into France on day 40: French dead and wounded; prisoners in 160 days | 46,300; 42,500 | 46,500; 154,900; with armies that no longer want to go to London: 143,700; 413,700 | |
| the same: Germans dead and wounded; squares of France they hold | 103,000; 1,590 | 90,500; 3,990; with that: 220,900; 3,780 | |

France marches into the Saar with four or five divisions, is hit as it leaves in the first days of October, and then the patrols go on. Such an order still opens a campaign, and since no army has a goal over the sea any more it goes on to its end. When Germany comes by itself: prewar.md, 5.6a.

### One book of tasks (`supreme.cpp`, `src/command`, `test_command`, `test_supreme`)

One army, and one place where it is shared out. Every country with a division has a `Book` in war, and in peace every one with a government; nobody is named in it, and what differs is a row of `data/command/doctrine.tsv` (how much has to stand somewhere before it is held, how much works are trusted, how many stay at home, how loath it is to use ships; a row `*` for the rest).

- **Theatres are found, not written** (`picture()`): stretches of its border that hang together and have one opponent behind them. *Front*: an enemy. *Gate*: a neutral country he could come through, if he is stronger than it. *Watch*: a neighbour at peace who might come, measured by how much its government is on its guard against him (`likely()`), or on whom it has a claim that is open or may be made any day (`claimed()`). *Shore*: an enemy across 160 km of water. *Abroad*: an ally's land over the sea. And home. Seven by land at the most; a front longer than 100 squares is two. Each keeps its number while there is one like it.
- **What he could have there** is what stands within 240 km and what the railways bring of the rest in thirty days, less half as many as his other enemies have. `believed()` is the one function that says where foreign divisions are, and it knows what the reports say and no more ([intelligence.md](intelligence.md)).
- **The sum** (`command::make()`): one more share of the army somewhere is worth aim + duty + threat, 10 points for each time he could be twice as strong as what holds there, ground counted. A place that is held wants nobody. It begins with things as they stand: a move has to be better by 8 points than leaving everybody where he is (3 when something has happened), and it pays for the way. Whoever is needed nowhere goes where the war is decided.
- **When.** At war once a week, each country on its own day; in peace once a month; at once when war or peace, an ally, an attack, a claim or the enemy in the country changes (`worldOf()`); every three days while he is deep in it.
- **Who asks it.** `cover()` sends nobody from one theatre to another but by the book, and works inside each as before; `relief()` strips no other front; `spare()`, `gather()` and `gatherHere()` ask `lets()` for each army; `weighAlly()` has from it how many stay and how many the fronts leave for the ally; `offensive()` has what an attack would lay bare elsewhere (`cost()`, `Push::bare`). A country at peace with its divisions under arms goes by it too: that is how troops gather before Finland. The player's divisions go by it only where he has left them to their staffs.
- **Home.** Where nobody can come, the untrained are enough and every trained division may go to the ally: ships and depots set the pace. Else three untrained count for one.
- **"Can we?"** For each war it thinks of the government has an answer (`states::Can`): what nobody else needs against what he has, how much of the army fights elsewhere already, how long it takes to gather, how long the campaign would take and how much summer is left then. An open attack, and any claim while there is a war, pays for it in `States::urge()`: up to 40 points when the army is bound, 30 when the summer is too short. A demand in peace goes by what the others would do, as before.
- **The page.** "Fronts" on the page of our own country and of each ally at war: how many are there, on the way and known opposite, the reason, what would change it. A surplus and a need are one sentence. `out/command --why COUNTRY DAY --raw` prints the same record with its numbers.
- **Checked** (`out/test_supreme`, single situations; seeds 1, 4 and 7): one task for each in 46 days; at most one of some 170 sent back within three weeks; four British divisions in France on 17 October 1939 (one war to February 1940: 5 on 30 December, 7 on 8 February; history 5 and 8); 13 to 26 divisions' worth before Finland; a Soviet attack in October 1939 takes 22 to 52 divisions east and leaves the west more than half of what would hold it; a war against the Soviet Union that would begin in August loses 30 points, one from May 1941 none; Norway loses 20 to 40 while the army fights in Russia. `test_supreme west`: the attack in the west with the armies of October came in two of three worlds, on 18 May and 6 June; saved on its fourth day it is the same war.
- **Not measured:** how whole wars change, above all when the attack in the west comes (France covers its northern border better, so the odds are a little worse) and what the summer of 1940 is like now. All sizes are ours.
- In the save the books are part 14, with `Unit::theatre`.

### Everybody may attack (`offensive.cpp`, `test_offensive`)

Until 23 December 2026 only Germany could go over to the attack in a war that was on, and only against France. An army that holds never crosses a border, so nobody could turn a war: not France, not Poland, not whoever joined one. Now every government at war weighs an attack, once a week, by the same sum. No country, date or place stands in it. A way
through neutral countries is politics and stays an act of the government (prewar.md, 5.6a).

- **What a staff sees** (`stretches()`): every square of the enemy's that touches one of ours and that supplies reach; of those the four thinnest, 320 km apart. There: what it would bring (four fifths of all who can walk there and are not before another enemy, half of those on another part of the same front, no more than find room: two and a half divisions for 8 km), and what it would meet (three times what stands within 40 km with ground,
  trenches, works and a great river; three tenths of the others who can come; a tenth of those who are bound before somebody else). A staff that overrates others (`sees`) does so here too. Works with nobody in them count a third.
- **What its government makes of it** (`offensive()`, `States::offensive()`), in points; at 60 it is one week in two, at 50 one in eight, at 40 one in fifty:

| Term | What it is | Size |
|---|---|---|
| aim | `attack` in `data/states/powers.tsv`: how much its staff would rather attack than wait | 0 to 21 |
| want | as for every attack of a state, 12.5; its own land in his hands 10 to 25; a friend hard pressed, by its word, up to 20; land it claims 8; an ally asks, up to 16 | |
| chance | 20 for each time it is twice as strong; bad odds weigh less with whoever is told little of a risk (`bold`) | -40 to +30 |
| its divisions, the railways there | half a point for each hundredth missing; up to 20 | |
| season | as in the west of 1940; but a short way needs no whole summer once the ground is dry | -15 to +10 |
| time | better or worse in five months; how much of him is bound elsewhere today; the blockade, on whoever has not the sea | up to 8, 15, 20 |
| burden | he attacks here himself with divisions that are still fresh, up to 30; another attack of its own 15; what it would lay bare elsewhere, by the book, up to 40; the way through neutrals is better 40; too worn to get to the first great place beyond, up to 15 | |

- **What is ordered.** `set()` tells off the armies near the place, as many as it takes and never all; against works and trenches it takes 16 to 28 days, against somebody who is still on the move six. On the day it is weighed once more: below 30 points it is called off. It stops when for three days those before it are nearly twice as strong or its divisions have less than 40 in 100 of their strength, or when for two weeks nothing speaks for it any more; then not
  again for three weeks. Armies that attack because a war began so stop for the same reasons (`adopt()`).
- **Allies.** Whoever stands beside one who has resolved it, and would do well by it, goes on the same day; two who would not go alone may go together; and whoever sees a friend attack, the player too, counts him in. An expeditionary force goes with it (`beside()` in `allies.cpp`).
- **The player** is told by an ally that he means to attack, where, about when and why, or that together it would do (`suggest()`); his own staff says once in four weeks where he could. Nobody moves an army of his. He can ask any ally with a front before our enemy to attack by a day ("What we can do" on that country's page; `askAttack()`): yes with day and place, yes if we go too, or no with the reason. Who said that he goes with us stands ready for ten days, and then does not.
- **One sentence** (`because()`) is made of the two heaviest terms and of nothing else. It stands on the page of his own country and of each ally at war, never of an enemy.
- **Measured**, one war each and no more (seed 2; nobody at the table): 1 September to 1 December 1939: no attack is resolved in the west; France's sum is 40 points at the most, on 15 September, and -15 to -32 from October on; Warsaw on day 26, Poland's end on day 32, 39,900 Germans dead and wounded in it. Prepared positions: `out/test_offensive weak|poland|italy|paris|london|ask`, some ten to fifty seconds each.
- **Not measured:** how whole wars change: when the west is attacked, how often France holds, the Soviet Union against Finland and Germany. All sizes are ours, and guesses. In the save the resolves have new fields, and part 12 is what was asked, stopped or said.

Points 1, 2 and 4 of the following have been in the sum since 24 December 2026, for camps that stand by themselves, and 3 in the open desert: [enemy.md](enemy.md).

What the sum does not see (Wavell in December 1940 had a quarter of the men, and was right; for the next hand at the strategy, since every one of these moves all wars and has to be fitted to May 1940 again):

1. What stands **where he strikes**: today all within 40 km count three times. Camps 30 km apart cannot help one another on the first day.
2. **How fast help comes**: today three tenths of the whole army, whatever its distance. By way and speed of each division, against the hours the blow takes.
3. **Guns against armour**: a tank is worth the same before a gun that goes through it and before one that does not. `lab.cpp` knows both; `power()` does not ask.
4. **Who rides and who walks**: behind a line that is broken those on wheels are round those on foot before they are back. It counts neither for the odds nor for what they can win.
5. **What lies behind**: his depots, and whether the blow cuts the one road by which he lives (`dumps`, `roads()`).

### What a general staff does with the armies it can miss (`general.cpp`, `test_general`)

France began with seventy divisions behind the works of Lorraine and eleven on the 300 km from Montmédy to the sea, and there they stayed all winter: no staff covered a border with a neutral country, and nobody sent a reserve when a front was broken.
Every morning at seven, two weeks after its war began, for every country with armies that hold:

- **While its front is quiet** (fewer than twelve squares of its land or of a friend's next door are the enemy's) it looks along the border of what it holds as the enemy's staff would: the border with him, and that with every neutral country he could come through (a tenth of the neutral's army counts for each place on it), where a railway leads within three squares; a place that nobody of his is known within 240 km of counts a quarter. The thinnest eleven squares get a corps or a division: from behind the
  front, as long as a fifth of all stays there, or from where the most is left without it. One corps or division a day, up to four divisions where a place is three times thinner than the one that gives; nobody a second time within three weeks; an army gathered for an attack with a day gives nobody, and what is on wheels lines no border: it is kept for the day on which one breaks. Works count only with the men in them, so the works are not emptied.
- **When it is broken** it looks for whoever has nobody before him on his way to the capital (30 km to either side), and sends up to four divisions a day by rail to a place 88 km before him on its own land, or to the capital when he is as near as that, until they are 1.2 times as strong as he is. They come from those whose neighbours are enough for the enemy before them, the nearest first; whoever was sent somewhere in the last three weeks only when nobody else can go.
- **Whoever has come through and is alone** on land that is ours all round him is dealt with by the divisions near by (`reserves()`), as an attacking army always did with those it had left behind. A division on wheels without petrol goes no further (`driesOut()`), except home.
- **The player's word** (`mayTake()`). Where his armies wait for him, nobody moves who goes by his word: a division in his hand, one of a corps or an army that he leads, has told to wait or given a course, or of an army of his own. The staff whose word a division goes by is `leads()`: a corps with a word of its own is not its army's. What he has left to its staff moves by itself, and stays with staffs.
  Of the others it says what it would do, with names (`counsels()`, `Campaign::Counsel`; slip "From the line"): "our border is thin south of Charleroi: 1 field division on 90 km. 12 divisions could go there and to other thin places by rail". *Send them* (`heed()`) is for those it has named, each once, within three weeks (on a broken front five days); whoever gets another word of his meanwhile stays (`dispatch()`). A word he gives to the army there reaches them as soon as they are off the train. Unanswered it is said again after three weeks, about a broken front after three days.
- **Allies**: divisions of a friend count where they stand, and nobody but their own staff moves them. `Campaign::thin(nation)` says which stretches of a border are thin, the thinnest first: whoever has divisions to send asks there.
- All numbers are ours, at the head of the file. In the save its part begins with a 9.

### What an army does while its front is quiet (`quiet.cpp`, `src/ui/lull.cpp`)

Runs only where `Campaign::calms` is set (`setCalm()`), which a game with a player does; every other war has the bytes it had. Then it holds for all countries at war: the player says it for his armies (`tell(army, Duty)`), the others' staffs by `judge()`, once a week, from what they know of themselves.
An army is quiet when nobody of it has fought or attacked for five days; when it is over so is the order, and he is asked anew. The order also ends with the war (`Hq::foes`), when a new enemy comes up before the army, when he lets the army go to its staff, and when he sends it to attack (`lapse()`); patrolling ends when nobody of theirs is within two squares any more. An army that he has told nothing asks again after four weeks.

| `Duty` | Works a day, of 1000 | Tires a day, in the line / behind | What else |
|---|---|---|---|
| Usual: nobody has said anything | 3, up to 300 | 3 / 1 | |
| Dig | 11, up to 1000 | 4 / 2 | |
| Train | 1.5, up to 200 | -2 / -2 | (700 - experience) / 100 points a day, 0.8 of it in the line and 1.2 behind it; in the line a third of its men are away, back within a day of an attack; takes shells |
| Patrol | 2.5, up to 200 | 5 / 1 | `Unit::nose` to 1000 in two weeks, half a point of experience a day up to 560; 0.006 of a thousand men an hour of daylight more, 0.003 for whoever is visited |
| Rest | 1, up to 200 | -12 / -20 | a tenth away on leave; men from the depots also in the line |

- **Works** (`earth`, `made(square, nation)`) belong to the square and to whoever holds it for the same side; the enemy who takes it has nothing of them. A division builds on its own square and, at half the pace, on two beside it where nobody lies. Finished they add 1.6 to a defender's ground (`kField`; men dug in 0.5, concrete of peace 2), hold up whoever enters for 25 hours,
  and a division that comes into them is dug in as far as they are ready. January and February: half the pace. Where concrete stands: half. In a battle of companies some companies get posts that stand 80 mm, and wire.
- **Weary**: half of it is off the most cohesion a division can have. Two more a day in the line in January and February.
- **`nose`**: what its patrols know, worth something only within two squares of where they learnt it (`nosed`, `knows()`). Attacking they open up to half of what digging, works and concrete give the defender (`opened()`), half as much where the defender's own patrols are as good, and find the ways through wire and mines. In a battle of companies the same share comes off the defenders' digging, wire and new posts; concrete of peace stays as it is.
- **What is seen** of a division that lies still opposite one that lies still (`dim()`): with patrols nearly all of it within two days and its name in a few; without, what stands next door in some days, a name in a month, and that somebody has marched off about a week late. Whoever marches, fights or faces somebody who does sees as before.
- **A raid** (`considerForay()`, `foray()`): 120 men, or 700 with guns; goes at four in the morning from the best division within two squares; called off, with the reason, where the division has gone, the place is no longer theirs or there is fighting. Odds: 50 %, and by its patrols, experience and heart, his works, concrete, patrols and river, and a quarter less for two weeks where somebody has been before. Prisoners name their division, its strength and kind; of what lies within 50 km behind them they know half,
  not all of it right; of an attack that is being prepared (`looming()`: deployments and orders as they really are) 6 or 8 in 10, the day within a third. The staff that weighs a raid knows only what we know.
- **The others' staffs** send a raid of a company over by the same rules, one army on 5 to 20 days in a hundred, where they give it at least 45 in 100 (`sally()`); a third of those of an army that patrols are battalions. He is told what it cost and who they were. An army that is raided patrols more itself for some weeks.
- **Unasked** patrols report a thin place in the line opposite (from our reports, so it may be wrong); a division that has gone; how many really lie opposite, when that has grown by half and by three divisions within three weeks, and that nobody knows what for; and engines at night. Those are true ones, three in ten a day for an attack that is about to come and one in ten for one that has a day (`looming()`), or
  false ones, one in a hundred days for a hundred divisions, in the same words and never with a name: on whom, only prisoners say, and one in four of them is wrong.
  Measured with every army patrolling (`out/test_still --alarms COUNTRY DAYS SEEDS`), 120 days from September 1939, three seeds each: France no warning and no attack; Germany two warnings, one of them true, and seven local attacks on fronts that had been quiet for two weeks (five of them one place near Luxembourg), none foretold: a blow by a division or two is ordered a few hours before. The first version warned 25 times in the same weeks and was right twice. How the attack of a whole army group is heard before it comes: docs/prewar.md 5.6a.
- **An army with something to do, or told to wait, asks for an attack of its own again** only for another place, with chances better by 15 in 100, or after four weeks (`news()`).
- **All numbers are ours.** `out/test_still --same 8` lays the same attack on each choice; `--talk COUNTRY DAYS dig` tells the weeks. Tests: `out/test_still`, `out/test_stillwalk` (winters under any orders), `out/test_strikewalk` (together with attacks and armies of his own), plays `lull lullde lullgb`.
- **Beside attacks and armies of his own.** Whoever goes with an attack (`Unit::goes`) or is on his way to a place on a line (`Unit::stand`) does not lie still. From the hour in which it is settled who goes (`toldOff()`) an army's front is not quiet and its order for the weeks is over; until an attack signed for a later day it goes on with it. A corps does what its army does. A new army of divisions
  that had all been told the same goes on with that; an army that is emptied or dissolved, and a corps that joins another army, forget theirs. All of that is said in `hand()`, `emptied()` and `lapse()`.
- In the save its part begins with a 5, between armies' and waits'. The parts are peace 2, strike 3, armies 4, quiet 5, what counter-attacks have cost 6, what governments have resolved 7, allies 8, the general staffs 9, dealings 10, designs 11, attacks 12, the books of the supreme commands 14, waits 1, the 8 after the 9; any other byte there refuses the file.

## Agreement with the company battle

The theatre's rules and the battle's share the thresholds above and one battle: `test_campaign` fights 4th Panzer Division
against the Volhynian brigade at Mokra a hundred times with this area's rules and holds it to the same marks as
`out/battle`: Polish men lost 350 to 750, German 250 to 1,200, tanks out of action 40 to 120, the brigade still there at dusk. When the battle's rules
change so that those marks move, change `hurtD`, `hurtA` and `hit` in `combat.cpp` to follow.

## The war by companies

`ww2 --companies`, `out/campaign --companies`. Then `Campaign::companies` is set, `combat.cpp` is only the staffs' estimate, and `battlefield::Fights` runs every fight as a battle:

- **Opens** when a division assaults another. Whoever attacks or is attacked by somebody in a battle joins it. Two battles merge when a division would be in both. None grows
  beyond some eight divisions or five squares; whoever finds no room waits.
- **Every full hour,** in order of the battles' numbers: losses, spirit, shells and places are booked; the beaten, and those with nothing left to do, leave; new fields are made;
  each staff gets its division's task (`Battle::direct`), its companies the shells that came up, the side its aircraft. Hunger and days in a pocket tell on companies as on divisions.
- **A division is beaten** when its companies' mean spirit is under 250, lost ones counting as none, or a four times stronger enemy stands on its square. It goes back as in `retreat()`, or lays down its arms.
- **A battle is over** when one side has left, or after five hours of daylight without a shot.
- **Same seed, same war:** battles do not touch each other within the hour, so threads and the order of work change nothing. `test_fights` compares hashes with one thread and four, and with a war saved and loaded.

`begin()` books and decides at once, the fields are made by threads on copies, `finish()` puts them in place: the picture goes on meanwhile, and the clock waits only if they are not
ready a minute later. In the game `Game::runner` brings everything to a minute; `Game::focus`, `fights` and `commands` say which battle lies on the table and who commands.
Without `--companies` there is one battle at a time, asked for by `lead()` and ended by `give()`.

**Not good enough yet, so it is off:** see below.

`raise()`, `settle()` and `joinMokra()` still make and book single battles; `--sectors` and `--mokra` use them.

## Behind the front

`rear.cpp` reads the war once an hour, in a thread (the frame only takes a `Glimpse`), and changes nothing in it. What it finds is shown as one more stand within 7.6 km of the camera
(`Stand::kLife`). `WW2_STANDS=1` lists it.

- **Supply:** each division's columns run from the railhead that feeds it, along the squares `supply.cpp` has reckoned with, and back
  empty. Five kilograms a man for a quiet day, and whatever shells and fuel it lacks. Horses up to 60 km, lorries from 25 km on.
  Loads, daily marches, needs and distances: US War Department, TM-E 30-451, *Handbook on German Military Forces*, 1945, chapter VI
  (ibiblio.org/hyperwar/Germany/HB/HB-6.html). A division in the line is fed from a station behind it, not from one beside it.
- **Wounded and prisoners:** wounded follow a division's losses of the last hours, half of those who can be moved on foot. Whoever lays
  down his arms goes to the victor's railhead for a day, in groups of a hundred with six guards. Proportions and sizes are ours.
- **Refugees:** people of an invaded country leave the belt in front of the enemy by the roads that lead away, more of them the
  nearer he is. Behind his front some go home. Sources for Poland speak of hundreds of thousands in September 1939 (A. Pyżewska, IPN,
  1 September 2022; US Holocaust Memorial Museum, *German Invasion of Poland: Jewish Refugees, 1939*), on farm carts, by car while there was petrol, on foot
  with bundles and a cow, under fire from German aircraft (P. Bukalska, *Polskie drogi*, Tygodnik Powszechny and IPN, 6 September 2009). For
  France six to ten million (J. Jackson, *The Fall of France*, 2001, as quoted by Wikipedia). How many leave each square in a day is ours, set to come to such totals.
- **From the air:** where the enemy's aircraft attack traffic, people leave the road and lie down for some minutes. Nobody is
  hit in the picture, nothing is counted, and no order or goal of the player has to do with it.

`camp.cpp` adds what stands there. The war says which and where, the lay-out is ours. What barracks, tents and hangars a country has is in `data/map/garrisons.tsv`, when its garrisons rest and when they lie in summer camps in `data/oob/days_off.tsv`; a model the pack does not have yet is stood in for by a line of `data/units/looks.tsv`. The ground under all of it is mown and level in the picture only (`src/map/plots.cpp`): no battle and no campaign can see it, `out/hashes --plots 1` shows it.

- **Airfields:** every group of `Campaign::wings` on its field: a field of `data/map/bases.tsv` in its square, else the most open meadow there. Machines fit to fly
  stand round the edge, apart from one another, the others before the sheds, with crews, tents, fuel, bombs and light guns. A group with a task that day
  flies one to three times (ours): its machines taxi out, take off one after the other, are away for an hour or more, and land. `deploy::where()` gives each
  machine's place for any second, so nothing has to be remembered. Flying boats are not shown.
- **Railheads, ammunition points, field hospitals** lie where the streams above begin and end; **headquarters** of corps and above in a village of a square without a division,
  if there is one next to theirs; **heavy batteries** that no division has at the moment near the staff that has them.
- `Game::things` carries what only stands there and the aircraft, for `src/units/things.cpp`; the men are companies of the same stand as the traffic.
- **Garrisons:** a fortress sector or a frontier guard is on one square for the war, but lies along its whole line (`data/map/forts.tsv`; the French great works by name from
  `data/oob/positions_forts_1940-05-10.tsv`), and every company stands at one of the works the map draws (`map::pillboxes`). Divisions that defend there go into the works too. In a battle a company at such a work has its walls (`stands` in
  `forts.tsv`, docs/design.md, "Works, wire and mines"), together with those within 350 m; a garrison among old forts has casemates to go to. Who holds which piece says
  `data/oob/sectors_1939-09.tsv`; without it, whoever is nearest. A battle before such a garrison takes in the companies whose works lie on its ground, the others stay in theirs: `out/test_garrison` sets two
  divisions before each of five of them.

Where to look: `out/test_rear --find airfields Germany`, `--find camps`, `--find prisoners`; what it costs: `out/ww2 --bench --no-battle --advance 6075`, with `WW2_SLOW=1` for the parts of each slow frame and `WW2_FLIGHT=LON:LAT:LON:LAT` for another way. In peace: `out/test_peace --find France` lists barracks, camps and airfields.

An airfield's strip lies where no house or wood is in the way, within the square the war gives the group.

Not there yet: the crowds do not slow the armies down, who in truth stood in the same jams; people do not go back when their country has laid down its arms; by rail nobody flees.

## Saving

`savefile::write(path, file)` takes named parts: `theatre` (`Campaign::save`, with the economy inside), `clock`, and `fight:N` for each open battle. The header (date in the war, a line for the
list, commit) can be read alone with `peek`. It writes a new file and renames it. Damaged, cut short or from a newer
program: refused, and what is running stays as it is.

## His army in peace (`station.cpp`, `src/ui/station.cpp`)

In a start before the war a division is a third or two thirds of itself and lies in its barracks (`State::Mobilising`, `Unit::home`, `ready` = `kNever`). Until 22 December 2026 every order to it was refused. Only the player moves anybody by these rules; a war in which he has moved nobody has the same bytes as before.

- **Another garrison.** M or the right button with divisions or whole armies in hand: the slip says when they are there, how many trains, under what roof, how much later their reservists come, and who sees it. `station()` sets `bound`; the division leaves its barracks (`afoot`: State::Ready with the men of peace), rides or walks, and lives there from then on (`camp`; `district` remembers its old one). Four divisions a day begin to load. The trains and the wagon days are those of `ride()` and of the economy (600 wagons a day for a full division on the rails). Barracks if some division of peace has or had its garrison there, else tents and houses (`tents`): that decides only the picture. Works and frontier troops stay.
- **Reservists** go to the division where it is, later than at home by a night and the way at 25 km/h (`behind()`). Called up on the way it arrives first. Stood down, it lives in its new garrison again. While it is out in peace it cannot be turned into another kind. The clock stands while the slip lies there. L sends it back to its old one.
- **Covering troops.** Z along a border, C anywhere inside the country: front.cpp mans both in peace with the men there are, by rail beyond 64 km, two divisions every six hours. Who cannot walk there without crossing another country (East Prussia, Africa) stays at home. Reservists join them at their posts; stood down, the reservists go home after two weeks and the others stay.
- **An attack prepared.** X in peace is kept (`Hq::prepared`, `plan_`) beside the front. `begins()` gives the order when that war has come and 55 of 100 of the army's divisions have their men, or 25 days into that war, whether they have or not. An army that waits for his word does not ask then: it has it.
- **The neighbours.** `witnesses()` counts men within 80 km of a border who come from elsewhere: a garrison that has always been there provokes nobody. From three divisions on that government has noticed: its alarm rises by up to 25 points, a point and a half a week (`States::sees`), and `View::border` lets it arm the faster; alarm fades by half a point a month as ever. With six, and a fifth of what it could have in thirty days, it calls up its covering troops after a week and lays as many divisions along that border as it sees; three weeks after they are gone it sends its own home, but never whom it has called up for a crisis. Countries whose call-up has a single wave (Italy, Switzerland and others) only grow alarmed: for them it would be a general mobilisation. Counted is only whom the player has put there; what his general staff gathers for a claim is his government's doing.
- **By treaty** Germany may have no garrison and no front in the Rhineland before it has marched in; if it has to go back, whoever he has sent there comes out again (`forbidden()`: the areas of a question of form `march` that has no target).

All numbers are ours. In the save they stand before the fields of `waits`, begin with a 2, and are written only if there is anything of it. Tests: `out/test_station [--talk] [COUNTRY...]`, `out/test_peacewalk`, plays `peace`, `peacede` and `garrison`.
What a division is and where it belongs is set in one place, `Campaign::live()`.
**Open:** the computer's own countries move no garrisons; nobody protests in words. Autumn manoeuvres are begun on branch play-manoeuvre, with findings 207 to 211, 216 and 217 open.

## Manoeuvres in peace (`exercise.cpp`)

"Hold manoeuvres" in Decisions (`could()`, id `drill:0`): he points at a place, and the nearest divisions on their peace footing, six at most and none from farther than 480 km, get it as a garrison for a while (`station()`: by rail or on foot, `lodgings()`). When all are there, or after 14 days, they train for 21 days: `learning()` of a quiet front times 1.8, and 12 thousandths of their shells a day. Then they go home, and he is told by how much they fight better, who did best and who worst. The neighbours see them as they see any others at their border (`witnesses()`); a war that comes meanwhile finds them there. Each division goes once in ten months, and there are 45 days between two of them. Save part 20, only if there have been any. All numbers are ours. Not made: manoeuvres of the others' armies, an umpire's report on what a kind of division lacks.

## A front the player paints (`front.cpp`, branch `front`; step 3 of docs/orders.md)

**State, 22 December 2026, 21:45.** The gate of the plan holds in peace (`test_front`, France on the Belgian border) and in war (`test_line`: Poland's two southern armies through ten days of September; two French armies between Moselle and Colmar with three German ones sent at them). In the window: **Z**, `src/ui/front.cpp`, `tools/dev/plays front frontwar`.

**What is what**
- `Directive` with `stance = Hold` and `against` (bits of countries) means "the border with these, wherever it moves"; `from` and `to` name two places of it, -1 all of it. `against = 0` is the old line that is manned once.
- `border()` traces our squares along theirs, from left to right as one looks at the enemy: sides of squares with the enemy on the left, joined corner to corner. Pieces up to three squares apart are bridged; rings are returned apart and nobody mans them. Never saved.
- `stretch()` cuts out what a directive means. `shared()` says who answers for which squares: the limit between two posts lies where each has as much for his battalions, a great river and works counted as less, known enemies as more. `front(hq)` is the same for the interface.
- `Unit::post` is a division's place, saved; `Unit::spare`: in reserve. `man()` runs every six hours and at once when an order arrives. A post changes only if it is no longer on the front, or lost; everything else moves limits.
- First deal: armies, in them corps, in those divisions, by where they stand; one in four stays back; then on paper each to the middle of its stretch until those between fixed works have as much as the others. Fortress troops hold where they are.
- Later: more in reserve than one in four, those go in; a stretch over four squares, thinner than 2.5 km a battalion and than twice the mean, gets one of the reserve; if there is none, `Event::Asks` once.
- `Campaign::raise()` makes an army of the player's own, `assign()` puts a division under it and remembers the old staff in `Unit::origin`. What the interface calls is in groups.cpp, see "Armies of his own".

**Fitted or ours:** all numbers at the head of `front.cpp`. "Twice the mean" was chosen looking at the two French armies of the test; 1.5 put the reserve in on the first day.

**In war**
- A front between two places (`from`, `to`; what the interface always sets) runs before whoever is there: `whom()` adds everybody we fight to `against`. The Belgian border is held against Germans who have come through Belgium, and stays where it is when Belgium becomes an ally. The two places go with the front, in `running` and in every `order` that names the same one, also of an army that is still to join. They keep to their side: forward and back count a third (`aside()`), or a deep advance would pull both to one flank.
- When both places would have to jump more than twenty squares (`kLost`), or there is no such border any more, the front is over: `leaveFront()` halts them and says so once; where the player's armies wait for him they ask for new orders. Without that an army marched from fallen Poland to the Rhine.
- Who has lost his post takes the nearest free place, at most six squares along the front and never past a neighbour who has kept his; with no room he becomes a reserve there. Who was thrown out of it (cohesion under 600) gathers himself where he stopped before he goes back.
- A finger of conquered land one square wide is no front (`finger` in `border()`): without that whole armies gave up their trenches on both sides of a column's road.
- Whoever is shut in keeps his post for a day (`joined`), and is told of; then `drill()` has him, as everybody else. The line closes before him.
- `mans()` says whose posts count: not those of a corps he gives an order of its own (it leaves the front), of a corps that holds the same front itself (it counts once), of divisions sent home, on a train, or told off elsewhere. `byRail()` is the player's own rail order: such a division stays where he sent it until he lets it go, and its post waits.
- Drawn again, a front keeps everybody whose post lies on the new one (`arriveOrder()`).
- What the staff has to say of a front is `Event::Front` and not `Asks`: there is nothing to answer.
- The reserve comes from up to 250 km; nobody goes in who is not rested. A hole is told once a day at most. Whoever has no way there by land (Africa) is left alone.

**Measured, one war each, no more:** Poland's two armies after ten days 108,000 men (own staffs 117,000), Germans dead 19,000 (24,000), Poland 4,101 squares (3,970); they march half as much again, for they fall back with the front instead of being passed. France: 423,000 men left (464,000), Germans dead 95,000 (60,000), the front manned as before. With trains to a front in war (23 December, 03:00, again one war each): Poland 92,000 and 4,038 squares, France 435,000. One war cannot tell whether the trains cost Poland those 16,000.

**Not there yet**
- Two groups with different stretches that overlap: both man the common part. A click on a front that is held joins that one.
- A front whose flank is open is turned: nobody bends it back round the corner, and nobody says that a stretch beside it has been left empty by painting.
- The counter-attack by the reserve (rule 13 only forbids it to the others) and relief. Once committed, the reserve is not formed again.
- Divisions history moves by rail (`passages`) come back to the front on foot, if their army holds one.

**Traps**
- A staff added while the game runs: everybody knows a staff by its place in `hqs`, so never take one out, only empty it. `under_` and the like are made in `rebuild()`, once an hour; whoever adds a staff or moves a division has to call it at once, as `raise()` and `assign()` do. A trial without it crashed.
- Corps troops belong to a staff (`Troop::hq`). A division that leaves its corps loses the corps' guns; a whole corps brings them ("Armies of his own").
- `readStart()` writes the towns of its start into the `Ground` it is given: two wars in one process need one each, or the second is another war.
- A staff that holds a front keeps the number of divisions shut in in `Hq::score`, and the place of the last hole in `Hq::objective`.
- `Hq::order` is what he signed last, `Hq::running` what is in force. Rules read `running`; the interface shows `order`.
- `ahead`, `onward` and `after` of a directive are saved and nobody reads them. Save mark WW2CAMQv.
- `Mission::Withdraw` marches at night and does not fight: posts use `Hold` and `Reserve`.

## An attack out of a front (`strike.cpp`, `src/ui/strike.cpp`; steps 2 and 3 of docs/orders.md)

He holds a front with Z and paints an attack out of it with X. Part of the army keeps the front manned, the others go, and the front comes after them. The slip says before he signs how many go and how many hold, how thin the front gets, and what its staff thinks it will take.

**One phase, said in one place** (`Hq::phase`). `turn()` alone changes it and sets everything that hangs on it: who goes (`Unit::goes`), the men counted, the hour, what those divisions are told, whether the front gives them posts again. Peace, a new order, another price or hour, Stop, an army let go, the setting "Your armies": all go through it.

| Phase | Means | Next |
|---|---|---|
| Signed | nobody is told off yet; the front is held, an army without one holds where it is (`await()`) | Gathers, a day before the hour |
| Gathers | those who go stand ready on the stretch of our front nearest to the goal, two on a square | Goes, at the hour |
| Goes | `advance()` every three hours | goal, Stands, Halted |
| Halted | by him, the plan is kept. Before its hour nobody is told off any more | Start again: Signed, Goes or Rests |
| Rests | until `begins` | Goes |
| Stands | stopped by itself, `ended` says why, and he is asked | his answer |

After the goal the phase is none, and `ended` stays until he has answered.

**What is what**
- An attack of this kind (`assault()`) is one out of a front (`Directive::against`, `from`, `to` as in the order to hold), or, where his armies wait for him, any he has painted: then the whole army goes and nobody stays, and at the goal it waits for the next word as ever (`onward()`). `direct()` fills in the front an army holds, or is about to hold; so an attack prepared in peace goes out of the front its army holds when it begins, also of one he has signed since the war came. A line, a course, "wait here" or its staff's plan signed after it ends the preparation (`test_station`). Without a player, and without a front, nothing of this file runs: `out/same` prints the same lines.
- **Who belongs to it** (`with()`, `whose()`): told off for it, and not in his own hand, not on a train, not under a corps with a word of its own.
- **One account for each attack** (`Account`, made new by `turn()`): nothing of it outlives the attack, no loss, no question, no answer. What a division has paid and how far it had to go stands with the division (`Unit::paid`, `left`): whoever leaves takes his losses along, whoever comes brings none. Nearer is who has come nearer since the last look, measured along the way that is left; whoever has only just come counts from then on, and whoever still marches up behind them does not count at all. So nobody ends an attack by joining it.
- **Latecomers** (`closed()`): those who are more than eight squares behind the third nearest to the goal are on their way to it. The others do not wait for them, and the width and the leash are counted without them.
- **The staff goes along** (`follow()`) where a whole army attacks: whoever is sent to it, by rail too, gets off where it is. While such an army is halted, rests or has stopped it closes its gaps as one that waits (`await()`).
- **Who goes** (`sending()`): the reserve, then of the line those whose neighbours have least to take over and who are near the goal, fast ones sooner. The price says how many: a battalion of those who stay may get 2.5, 3.5 or 6 km (as `shared()` counts them, enemies known there as more), at least 30, 40 or 50 of a hundred divisions go, at most 50, 67 or 75. Or he says it himself with - and + (`Directive::many`).
- **The way** (`advance()`): side by side on a width of three quarters of a square for a division. An enemy they know of on that way is somebody's target, with two and a half times what he is worth where he stands; the others go on along their lanes, three squares at a time, six on wheels. Nobody goes further than 3 squares (careful) or 5 (steady) ahead of the hindmost quarter, but those on wheels if he has said so (`through`).
- **How hard** (`Directive::price`): careful attacks at the odds its country's staffs ask for and stops when a twentieth of the men who go are lost; steady at two thirds of those odds and a tenth; at any price at any odds, and never. `limit()` is the number the slip shows and the rule uses.
- **The hour** (`begins`). Nothing but being there and rested is gained by waiting. The same attack signed at another price or hour is the same attack (`amend()`): nobody turns round, and a rest goes on.
- **On the way he is asked** (`question()`), each once and only when it is so; when it is so no longer the question is gone, and may come again a day later. The way is open: nobody known for up to 48 km before the foremost on wheels, and those on foot two squares or more behind: the fast ones through it, or all together. A flank is bare: beside the attack a stretch hardly anybody holds, and an enemy before it who is half as strong again: the nearest of those who go turns aside and holds it, or on all the same, or halt.
- **It ends** (`endStrike()`, `Hq::ended`) for one reason: at its goal; the price is paid; most have had nothing to shoot or drive with for a day; no nearer for one and a half, two or four days, by price; a quarter of them (at any price half) cut off; nobody there any more; or nobody could be told off, and it cannot begin. (`Alone`, a spearhead without followers, is in the list and never given.) They hold where they stand and he is asked (`wants`), on a slip of its own.
- **His answers** (`answer()`): go on at the next price, or at any; rest two days and go on (offered when there is something to recover); send more of those who hold the front, a third of those who go, up to 6 km a battalion; hold this line. At the goal: hold, or on to one of two towns.
- What its staff thinks (`reckon()`) is worked out by the rules of `fight()` from whom its country knows of on the way. The slip gives that and two and a half times that, and says before he signs, and when it has stopped, if there is a place on the way where the enemy is too strong for that price or for anybody. All numbers are ours.
- In the save: the part that begins with a 3, only if there is an attack.
- `test_strikewalk` gives any orders in any order for 45 days of war and asks after every hour whether phase, order, divisions and counted men fit together.

**The three prices** (`test_line prices`; by the theatre's rules, one war each, twelve days):

| Where | Price | Go / hold | Ended | Days | Lost by those who went | Enemies lost near them |
|---|---|---|---|---|---|---|
| Germany, 10th Army to Kielce, 3 September | careful | 5 / 10 | held up, 40 km before it | 6.2 | 2,300 | 8,900 |
| | steady | 8 / 7 | there | 4.5 | 1,900 | 10,200 |
| | any | 10 / 5 | there | 4.4 | 3,700 | 25,900 |
| France, 4th Army to Kaiserslautern, 11 September | careful | 2 / 8 | enemy too strong | 3.8 | 0 | 70 |
| | steady | 3 / 7 | enemy too strong | 4.2 | 0 | 70 |
| | any | 6 / 4 | worn out | 8.5 | 19,200 | 2,000 |
| Poland, Army Poznań towards Landsberg, 4 September | careful | 2 / 5 | held up, 40 km before it | 3.0 | 450 | 2,100 |
| | steady | 3 / 4 | there | 3.2 | 450 | 1,600 |
| | any | 5 / 2 | there | 3.7 | 480 | 1,100 |

No price is best everywhere: at any price is the most costly mistake before the Westwall, careful is too little against Poland. One war each is no measurement of small differences.

**The four answers** (`test_line answers`: stopped after "careful", eight days more):

| Where | Hold | At any price | Rest two days | More divisions |
|---|---|---|---|---|
| Kielce, held up 48 km before it | nothing lost | there in 1.4 days, 1,400 lost | 32 km before it, 2,700 lost | 32 km before it, 2,400 lost |
| Kaiserslautern, too strong | nothing lost | no nearer, 8,000 lost | no nearer, nothing lost | no nearer, nothing lost |
| Poznań, half worn out | nothing lost | there in 0.8 days, nothing lost | 32 km before it, 700 lost | (nobody to send) |

**The questions on the way** (`test_line way`, steady, six days more):

| Where | Answer | Goal | Lost by those who go |
|---|---|---|---|
| 10th Army to Radom, the way is open | the fast ones through | 24 km before it, held up | 2,600 |
| | as before | 48 km before it, goes on | 2,000 |
| 3rd Army to Warsaw, the way is open | the fast ones through | 24 km before it | 5,400 |
| | as before | 24 km before it | 3,700 |
| 10th Army to Radom, flank bare at Piotrków | covered | 56 km | 1,900 |
| | as before | 48 km | 2,000 |
| Army Łódź towards Oels, flank bare at Łódź | covered | price paid within hours, 64 km before it | 750 |
| | as before | held up after a day, 56 km before it | 1,500 |

**The hour** (`test_line hours`, Kielce, steady, ordered at 15:00): at once: there after 3.2 days, 1,700 lost; at dawn: 4.9 days, 1,350 lost; in four days: 8.0 days, 1,300 lost. Waiting is worth little when all are at the front already: some men saved for a day or two lost.

**Not there yet:** one hour for all is one hour, no order among them; no phases that follow by themselves (`after`); those who hold a front that has become long behind a salient are spread very thin; the staffs' own attacks and the courses they offer go by the old rules, without a price.

- `Mission::Withdraw` marches at night and does not fight: posts use `Hold` and `Reserve`.

## Armies of his own (`groups.cpp`, `src/ui/groups.cpp`; step 4 of docs/orders.md)

**In the window.** Divisions or corps in hand: **J**, or "Army" on the strip, lays a slip there: a new army with a name (a click gives another), one of the three nearest armies, or back to the old staff; what comes along, what stays, what the armies keep that they leave. The right button on an army's counter or its line on the paper opens the same slip for that army. Shift and a click in a list of divisions strikes one out. "Dissolve" stands on the paper of an army of his own. The clock stands while a slip lies there. On the map a bar in its colour under each of its counters; a pin on whoever he has sent somewhere himself; a hollow counter at the place in the front such a division has left, and L sends it back. On the paper of the armies: a ring for an army before the enemy (or one of his own) that has no word of his, and below the armies who stands idle where he was sent; a click flies there.

**What is what**
- `considerGroup(divisions, army)` says what would come of it and changes nothing; `found()`, `join()`, `sendBack()`, `dissolve()` do it. All go through `hand()`, and what ties a division to its army's task is cleared in one place, `loosen()`: its place on a front, the told order, his pin.
- **A corps all of whose divisions go is one that goes**, with whatever corps is below it: `Hq::parent` changes, `Hq::was` remembers. Its staff, its battalions and its lane in the army's attack go with it; its own order ends, for it shares the army's now. Its places in the plan it began the war with wait in `ownLegs`, whatever he tells it meanwhile, and are there again when it goes back; if the calendar makes it into another corps, that one goes back in its stead. Otherwise the divisions go one by one (`Unit::origin`) and the battalions stay, also those that were with them. A single division of a corps that has moved as one does not go back without it.
- **Whom one can join** is an army, or a corps with none above it: under a corps that has an army a corps could come to stand above itself, and every loop up the staffs would run for ever (the walk found it).
- **Works and frontier troops** never go (`movable()`), and alone they are no army: `empty()`.
- **An army that has lost its last division** has no order any more, asks nothing, and the general staff sends nobody to it (`emptied()`). One of history's keeps what its staff had in mind and begins afresh when somebody comes back; one of his own is an empty line in `hqs` for ever, without a place.
- Battalions of a corps that has been emptied go to the divisions of the staff above it (`allot()`).
- **A new staff** is slow: for five days its orders take twice as long (`Hq::settled`, `settling()`), 6 hours instead of 3 for Germany, 30 instead of 15 for France. Ours. It belongs to the army group they all come from. Led by its staff it attacks if the armies did it was taken from.
- **Home** is the first staff that was not his own. If that is another country's by now, or the general staff had sent the division to his army, it goes to the nearest army.
- **A front, or a line, days away** is reached by rail in war too (`longWay()`: 80 km on foot, 200 on wheels, no enemy near), as whoever joins an army far away. Before that a reserve army walked eight days and came when it was over.
- **A place on a line** (`Unit::stand`): `deploy()` gives every division one, also those that sit in a train at that hour, and it is his until he stands there: on foot, by rail, or put off half way because the line was bombed. It is over when he has got there, has been beaten on the way, or the enemy has it. Before that all who came by rail gathered at the corners of the line he had drawn. Who rides to a *front* counts there already (`comes()`).
- **An attack out of a front** (strike.cpp) and an army of his: whoever leaves an army that attacks goes no longer with it (`loosen()`), and the price is counted for those who stay (`hand()` takes the share of those who left out of `Hq::spent`); when the last who went is taken, the attack stands and asks. Whoever joins comes to the front it holds, or, if the whole army went, goes after it. A dissolved army leaves nothing of its attack. A division has one of three at a time: a post on a front, a place on a line (`stand`), or it `goes`; `astray()` takes away every hour what no staff above it gives any more. Whoever sits in a train is not told off for an attack.
- Nothing is saved, and no war is another, before he has moved somebody; `Hq::was` and `Unit::stand` stand in an optional part of the save that begins with a 4.

**Measured by the theatre's rules, a war each for seeds 0 to 3** (`test_groups --spear`). Germany 1939, the twelve motorised divisions of the south; everybody else by his staff's plan:

| | Middle one of the twelve from Warsaw, evening of the 9th day | Warsaw falls on day | German dead and wounded |
|---|---|---|---|
| All by their staffs' plans | 104, 88, 72, 104 km | 30, not in 32, 23, 32 | 40,000, 36,000, 42,000, 37,000 |
| Those twelve in one army, straight for Warsaw | 16, 16, 32, 16 | 17, 20, 27, 15 | 47,000, 35,000, 52,000, 31,000 |
| 10th Army as it was, straight for Warsaw | 72, 88, 48, 56 | 23, 31, 22, 24 | 65,000, 72,000, 64,000, 68,000 |

The new staff costs a day at the start; the first of them is before Warsaw no sooner, but they are there together. By companies, one war in the window: on the evening of 9 September XIV Corps stands at Warsaw's southern edge at the end of a corridor; by the staffs' plans the front south-west of Warsaw has just reached Skierniewice, and a single division has slipped past to the east of the city.

**A reserve army** (`--reserve`, `--west`; measured again after finding 285, a war each).

Poland, five divisions of Army Poznań, seeds 0 to 3:

| | Warsaw falls on day | Men left after a fortnight, thousands | German dead and wounded, thousands |
|---|---|---|---|
| All by their staffs' plans | 27, 24, 27, 24 | 533, 546, 550, 450 | 41, 46, 61, 39 |
| His own, at the border where 10th Army comes | 29, 24, 27, 22 | 473, 506, 533, 528 | 49, 49, 54, 39 |
| Army Poznań as it was, sent there | 29, 27, 26, 25 | 507, 527, 564, 490 | 51, 45, 53, 37 |
| His own, on a line south-west of Warsaw | 25, 24, 29, 24 | 487, 529, 540, 485 | 50, 42, 49, 38 |

No difference that can be told from chance, also with everybody at his place on the line. Five divisions of forty do not hold a front that is broken in four places, and half of them are there only on the fifth day.

France, 23 divisions taken in March out of all armies; the Germans come on 20 June 1940 in both wars (seeds 0; 1):

| | Paris | Squares of France lost two months later | French men left, thousands | German dead and wounded, thousands |
|---|---|---|---|---|
| No reserve, all by their staffs' plans | taken on the 37th day; never reached | 3,044; 279 | 1,793; 1,629 | 91; 343 |
| The reserve lies at Reims and stays there | taken on the 29th; never reached | 3,299; 117 | 1,760; 1,658 | 92; 301 |
| The reserve is sent across the way of the foremost German every second day | reached on the 7th and **not taken**; never reached | 2,737; 670 | 1,784; **1,196** | 117; 253 |

So a reserve that is put somewhere and forgotten is worth nothing. Led to a real breach it held Paris in the one war that had a breach; thrown every second day at whoever was foremost in the war without one, it cost France 430,000 men more and gained nothing. Two wars prove no more than that both can happen.

**Traps.** `under(g, hq)` of the interface counts works and frontier troops too, `considerGroup()` does not: the numbers on the slip are those who go. `test_groups` holds each rule; `test_strikewalk SEED DAYS COUNTRY` walks at random through attacks, armies, fronts, lines, trains, peace and the next war, `test_peacewalk` through peace (its last two walks with armies of his own); plays `ownarmy`, `ownpost`, `ownpeace`, `ownslips`.

**Slips** (`src/ui/slips.hpp`, `test_slips`). Every slip that stops the clock lies on one table, `Ui::slips_`. How to move one there:
1. Give it a name in the enum beside `slips_` in ui.hpp (`kGarrison, kGroup, kQuestion, kNewDivisions, kLull, kRaid`).
2. Where it comes: `slips_.lay({.which = kX, .his = true, .hand = g.formations, .about = [..] { is the matter still there }, .gone = [this] { x_ = {}; }}, around(g))`, and only then fill what is on it. No `g.paused`, no `ran`, no `papers_`. `his`: it is for those in hand, and goes when he takes others, a tool, or puts the papers away; without it, it waits below like a question of his armies.
3. First line of its sheet: `if (!slips_.shows(kX, frame_)) return;`, and warOverlay() calls the sheet instead of the order slip while it is open.
4. Signed, dropped, answered, Escape, L: `slips_.close(kX, around(g))`. Never start the clock yourself.
5. Return: `if (!slips_.signs(kX, frame_)) return false;` at the head of its signing, which SDLK_RETURN calls in the branch `slips_.his()`.

**Not there yet:** a name of his own by typing; two armies made one with one click; the reserve that counter-attacks by itself; the divisions of a whole army are not moved by rail for an attack, only for a front or a line.

## Troops for an ally over the sea (`allies.cpp`, `test_allies.cpp`, `main_allies.cpp`)

Any government at war sends divisions to any ally it cannot walk to. Nothing in the code knows Britain or France, and no date brings anybody: the rows of `data/oob/moves.tsv` that cross the sea are
what the weights were fitted to and no longer happen (`changes.cpp`: only who can go by land goes by them). Three parts, kept apart, because the first is to be asked by a supreme command later:

1. **How much help, and to whom:** `weighAlly(nation, host)`, const. It goes by what is believed of the enemy, not by where he really stands ([intelligence.md](intelligence.md)), and answers with a `Weighed`; `Weighed::why` is the reason in one word, `words(why)` in a sentence.
2. **Over the sea:** `resolveAllies`, `sendMore`, `chooseQuay`, `ashoreThere`, `goHomeOver`. Ordinary voyages of `sea.cpp`: steamers that load for a day and a half, sail in convoy, can be sunk, unload, and trains from there.
3. **What leads them there:** `leadThere`. An army staff with corps on a stretch of the ally's front, as a painted front (`front.cpp`), so it goes with the front.

**What is weighed, once a day** (tenths of divisions; a brigade counts three)

| | |
|---|---|
| Its word | `States::word`: what it has signed (promises.tsv, or what was signed in play), or what he is worth to it (stakes.tsv). Under 10 points nobody goes |
| Need | the enemy near his land (320 km; farther off four tenths) against him and his other friends, 0.2 to 1.5 |
| Wanted | 32 divisions x word / 20 x need. The 32 are the British plan of February 1940 |
| Fit | trained (`experience` 500), with 60 per cent of its men; 45 when his front breaks (15 thousandths of his land lost) or when it has promised |
| Kept at home | as the book has it: a share of its divisions by its doctrine (Britain 13 in a hundred: 4), half when his front breaks. The untrained count a third and those only called up a fifth, but whole and a half where nobody can come. 8 more once the enemy holds a coast within 160 km of its own, and half of what he has there. Two stay when an ally begs, reckoned without what was lent before |
| Harbours | of his that hang together with his capital: a division for each size of a harbour |
| Depots | none for 12 days, then room for one division every 6 days up to four, then one every 28 days; three more go without when his front breaks |
| The way | the admirals' reckoning (`Passage_::men`): over 25 men of a thousand nobody sails, over 120 when his front breaks. Of all his harbours the one with the least danger is taken |
| None | when his capital or a third of his land is lost |

**All these numbers are ours.** 32 has a source; the depots, the 4 kept at home and the shares of the untrained were fitted to the dates of the British Expeditionary Force; the rest are guesses.

**There.** They hold the stretch of his front (or of an open border by which the enemy could come) that is nearest to their own country and where he has few troops and no works: two squares for each division.
It grows with each division and goes with the front. The staff strikes back by the rules of `defend()`: then the stretch is given up for three days at most and manned again.
**Home** they go when he gives up, when there is peace, when more than half of them are cut off for twelve hours, or when the enemy stands in their own country: every division makes for the nearest harbour
it can reach and is taken off as ships come; whoever has none fights on where he is. In peace whoever has found no ship after 45 days is put home. If he still fights they may come again, from the beginning.

**The player as the ally** asks with `beg()`: for more divisions, or for a place (`around()` makes a stretch of a point). The answer comes after two days as `Event::Word`: yes (three divisions), in part, or no with the
reason. What is promised has a day, and no more is promised than the depots over there will carry by then; a division that has to turn back is owed again; what cannot be kept is taken back, with the reason. A no
that names a day ("the next is ready about ...") holds until that day. The same request again within 60 days is not taken, unless his front has broken since; a place not twice in two weeks. A place over
450 km from a harbour is refused, and of one that is too long they take what they can hold.
**The player as the one who could send** is asked by paper (`Overseas::wants`, `agree()`): nothing of his goes over the sea without his word, and nobody whom no paper has named: brigades stay at home. What he has signed for and cannot sail he hears, with the reason; after 45 days without a ship his yes is no longer taken for one. What has landed is an army of his that has been told to hold its stretch.

Saved as an optional part that begins with an 8. `out/allies --runs 8 --days 300` prints the table below, `--log --why 20` tells one war, `--war Germany --start 1936-01-01` makes one that never was,
`--without` keeps everybody at home. `out/test_allies SEED DAYS` is the random walk.

**The Royal Air Force in France.** `air_moves.tsv` puts ten squadrons of the striking force and four of fighters over on 2 and 9 September 1939. From then on `bases()` in `air.cpp` moves every group of every country to
fields nearer the front when that is worth it, over the sea too: that is a rule for all, and needs no table. In our wars some 600 British aircraft stand in France a fortnight after the
declaration of war, 440 in May 1940 and 100 in July. History had about 250 at first and 400 on 10 May (from memory): too many early, not too few, so nothing was changed.

**Measured** (`out/allies`, France the player and led by its staffs, seeds 1 to 8, 320 days, map45)

| Whole divisions in France | 1 Oct | 21 Oct | 30 Dec | 29 Jan | 8 Feb | 29 Mar | 28 Apr | 8 May |
|---|---|---|---|---|---|---|---|---|
| History (moves.tsv, without the three labour divisions) | 0 | 4 | 5 | 7 | 8 | 8 | 10 | 10 |
| All eight wars | 1 | 4 | 5 | 6 | 7 | 9 | 10 | 10 |

It is the same in every war as long as nothing happens in the west, for nothing is thrown for. Nobody was lost on the way out: they come by Le Havre and sail from harbours no bomber is near. On the way home, under
German bombers, 3,700 to 16,400 men went down in four of the eight wars. A war of 1936 that never was (Britain and France against Germany): four divisions between 8 February and 21 March, home again ten days
after Germany laid down its arms. With Norway as a third ally whom nobody attacks nobody is sent there.

**Whether they matter in May 1940:** hardly, as the French fight on this branch (before `general.cpp`, with which Paris falls far later or not at all): to be measured again when both are together. Days from the attack until Paris falls, with them and without, by seed: 8 and 6, 7 and 7, (the attack came too late to compare), 8 and 8, 7 and 7, no attack in either, 7 and 8,
7 and 6. The Germans break through at the Meuse, far from the stretch the British hold, and are in Paris in a week. Germany has lost 2 to 12 per cent more men by day 310 where they are there.
Poland is the same war: Warsaw on day 24 in the mean (19 to 28), the end on day 31 (30 to 34), seed by seed the same with and without them.

## Over the sea (`landing.cpp`, `purposes.cpp`, `shores.hpp`, `test_landing`, `test_shores`)

Landings on an enemy's shore, men taken off a beach, what a staff thinks of a shore, who guards a coast, and what fleets and aircraft of the computer do for all that: [landings.md](landings.md). Event `Shore`, save part 25.

## The desert (`ground.cpp`, `supply.cpp`, `history.cpp`, `allies.cpp`; `test_south`, `test_desert`)

Only with `south.map` beside the map, and only for squares south of 34 N (`Ground::desert`). A war in Europe goes line for line as before when the armies of `data/world` are left out.

- **Water** (`Ground::dry`): kilometres to the nearest river, town or well of `data/world/wells.tsv`; a poor well counts as one 25 km off. What a division needs a day grows with it, for the water has to come with it, up to three times.
  Beyond 60 km men die of what is not brought. A post under 3,500 men lives by its oasis.
- **Roads** count by the square: how fast (`road`: metalled 180, gravel 90, track 60, fields 45, sand 20) and how much (`lorries`, tons a day, `data/world/roads.tsv`). Columns reach 460 km of good road from a railhead or harbour.
- **Harbours** (`data/world/ports.tsv`) land so many tons a day. Under 500 they draw no traffic from afar. A land without three towns of its own lives by them. Of what is sent to Libya, what the navy lets through arrives
  (`Campaign::convoys`, route `ita_libya` of `data/oob/sea_routes.tsv`).
- **The sum**: a division on foot uses some 130 tons a day in a fight, one on wheels 300 to 350. Every division loads each square of its road down to the harbour; the fullest place on it says how much of its need it gets
  (`supplies()`). `living()` asks the same for any place before one goes there, `tells()` says it: on the map of supply (F6), at the pointer, in the order of an army. Who is not fed goes back along the road.
- **Bread first** (`depots.cpp`): an attack goes no farther than one more can be fed (`feedsOn()`). Whoever cannot live where he is says so five days before he must go (`bread()`: how long it lasts, how long the way back is), and goes a day before it is too late.
  An attack signed "at any price" is held back by none of it.
- **Depots** (`Campaign::dumps`): when the war comes to a harbour ten days of its trade lie there. Each army lays one behind its foremost men out of what the road has to spare; lorries fetch from it up to 160 km. Whoever takes the place has half,
  the rest was burnt. On the map of supply with their tons.
- **Lands that share another's war** (`Campaign::bound`, `keeper()`): Libya Italy's; Egypt, Palestine, Transjordan and Kuwait Britain's, once both sides hold land in the south. They have declared nothing: their page says so
  (`data/countries/lands.tsv`), no list of enemies names them, Egypt's army leaves the frontier and guards Cairo. Peace between the powers ends it.
- **Staffs**: such a land counts as its power's for the book and for attacks; no season holds them back there, but `Stretch::fed` weighs double. No front runs through sand without water or road (`Ground::nobodys`).
- **Troops over the sea** (`reinforce()`): what the book misses there, two divisions at a time, as long as what is landed can feed one more. The player sends his own.

## Air fleets with an order (`air.cpp`; what it is for: docs/sea-and-air.md)

Without an order every group chooses its place and its work each morning, as before. An order of a command (`AirOrder`) holds for all groups below it that have none of a lower one. New in it, and only looked at where somebody has set it:

- `reach`: all zones within so many kilometres of `cell`. Groups that cannot reach any of them move to a field from which they can, three in ten of their aircraft a day late.
- `night`: enemy fighters count for an eighth of what they are by day, and one bomb in four hits what it would by day (raids on works have rules of their own, below). `alone`: its fighters stay at home while its bombers go. `keep`: per cent that stays on
  its fields; none of it is lost, and the mechanics catch up.
- `Ports`: flown with the ships, in `Navy::raids()` and `prowl()`: on most days, with all it does not keep back, only within the stretch, harbours too. `Home`: fighters over one's own towns, most where bombers come that day. `Works`: `strike()`.
- **A raid on works** (`Campaign::bombings`, one for each town, side and day). The rules are five short functions in `bombs.hpp`, held against what is known by `out/test_bombs`, in a second and without a map; the sources stand at its head.
  - *Where bombs fall.* By day within a mile or so. By night by map and stars the error grows with the way, some 2 or 3 in 100 of it, less under a full moon and more in the haze over the Ruhr; beams (`src/research`: Knickebein, Gee) make it a third. What misses the town falls on others round it or in open country.
  - *What it breaks*: only what comes near the works, by day four tonnes in ten, by night hardly any; through `nation::Economy::bomb`, by the town's and its region's share. *Whom it kills*: about one by each tonne among houses, six times as many where a country has neither shelters nor sirens yet.
  - *What it costs.* By night some four in a hundred on a long way, half of them by wind, ice and one's own hills. By day it hangs on the fighters within 200 km of the target, against the escort. *How often*: by night in fit weather, half of the groups at a time, two thirds of what they have.
  - Held against (history, rule): Germany in 1940, 950 people by 7,022 tons, 1,300; London, 20,083 by 18,291 tons, 20,400; Coventry, 568 by 503 tons, 475; Rotterdam, 711 by 97 tonnes, 550; Wilhelmshaven on 18 December 1939, 12 of 22 aircraft, 9.
  - Crews claim fires and hits by night whatever they hit. Photographs come when a scouting group reaches the town, on two days in five, and are right to a fifth. The dead move nothing: no government gives in for them, and no task asks for them. Whoever flew it, it is told in the same words.
- **Who bombs works is answered**: from then on neither side spares the other's railways and fields (`spares()`), and for a fortnight after each raid a third of the bombers of the country that was hit go for towns with works on the other side, by day. A war in which nobody begins it stays as it was.
- An enemy or neutral that is led by the computer gets the same orders by `chargeAir()`.
- Saved in part 17, and only if there is any of it.

## Whose order it is

- **The player's order counts.** `boldness` and the other cautions of `nations.tsv` are for what a country's staffs decide themselves. `Unit::told` says that the mission a division has is the player's: set in `deliver()` when his order arrives, to the division itself (`order()`) or
  out of the directive of a staff he leads (`attack()`), gone when its staff gives another. `drill()` then attacks at any odds, on the way there and at the place itself, until it stalls (`kStalled`), and looks for its way round an enemy who was not meant. Never ask who leads the staff
  above: that was wrong in three ways (home guards, armies given back, orders still on their way).
- **Signed and in force.** `Hq::order` is what he has signed last, `Hq::running` what the staff goes by. Until the new one arrives the old one runs.
- **What the staff thinks** is in `Reply`: hours until it has the order, until it stands before the enemy (`contact`, nights counted), men known there, works, losses of a day by the theatre's rules (too low where companies fight, so the pointer says few, heavy, very heavy), what is lacking.
- Divisions sent against the same place wait for one another twelve hours at most (`waited`). Who has to stop says so once and what has run out. Without shells or heart it refuses when asked.
- Tests: `test_attack` (France at the Saar on 4 September 1939), `test_campaign`; in the window `tools/dev/plays saar`.

## How close it is

**Older series and the west:** until abf16b2b (22 December 2026) three French light mechanised divisions that were made of the losses of June 1940 stood in France from 18 September 1939, in every war that began in 1939, for a division nobody had raised yet counted as lost. Whatever was measured before about
the west and the campaign of 1940 is not comparable with what comes after.

`out/campaign --runs 60` prints the middle run, the spread, history and the ratio of the two for 26 marks. The ranges are set around history.

**By the theatre's rules** (30 runs from seed 3000; fitted on seeds 1 to 60) 23 marks hold. Warsaw falls on the 26th (28th), Modlin on the 23rd (29th), resistance ends on the 30th (6 October), in
weeks 4 to 7 in 80 % of runs. Germany 42,000 dead and wounded (45,000) and 304 tanks lost for good (227), Poland 197,000 (200,000). Three fail:

- **Radom.** Hardly anybody is lost there by 16 September; about 60,000 men were taken. The pocket closes, but its divisions are destroyed later and farther east.
- **First Germans before Warsaw** between the 8th and 15th in half of the runs instead of 60 %.
- **Crowding.** Fourteen divisions on one square at the worst moment, round Warsaw.

**By companies** (one run, seed 3000, rules of the battle as of 21 December): the front moves too slowly and at too high a price. Germany 111,000 dead and wounded by 1 October, 408 tanks;
Poland 230,000 and 284,000 prisoners; Łódź on the 27th (9th), Warsaw still holding. Companies fire in 1 to 6 % of the hours they are in contact.

## Not there yet

- Weather is in marching, supply, digging, battle, cold and air ([weather.md](weather.md)); not in it: railways in hard frost, ice on Ladoga and at sea as a road, heat and dust in the desert, sight.
- Troops for an ally who fights a war one is not in oneself (Italians and Germans in Spain); troops for one's own land overseas (Tunisia, Libya) by the staffs' own judgement.
- The Soviet gauge is only a slower repair of lines.
- Timeline actions other than `war` and `mobilise` (annexations, bases, cessions, peace) are told, not carried out.
- Countries fight with one skill for everyone; training differs only by kind of division.
- An army has no courses to show on the eve of war, before the first hour has passed.

## What asks the player, and when

Three places: a paper of state on the table; "What is asked of you" (`src/ui/steps.cpp`, `data/countries/steps.tsv`) in the first weeks; one proposal of one staff (`src/ui/propose.cpp`). Slips that stop the clock are the table in `src/ui/slips.hpp`. Whoever adds a voice adds a key to `proposalOf()` and a line
to the tables in `propose()`: it speaks when it has been silent longest, never twice in a row, for four days at most; "Not now" rests it a week, in peace a month. `id` names the matter, not the sentence. A red number stands on a button only for armies that wait for a word; the blue point belongs to the page
the proposal speaks of. What lies over the map holds the clock (`pageLies()`), what lies beside it does not.
