# Order painting: the plan

**For:** ui, campaign, units and map, the integrator, the owner.
**Basis:** the tree at 6ed08cdc, read only. Nothing was built, run or measured. **(G)** marks a guess: a number to be measured, not defended.

## 1. Goal

He boxes a few armies, paints a line across Poland, presses Start, and three armies march on it. An hour later he can say how it goes and why it stopped.

- **First minute:** the hand of a Hearts of Iron player works at once: Z, X, C, V, hold and drag.
- **Tenth hour:** he steers by real things: a thin stretch, a reserve, shells, a price in men. There is no bonus for having a plan.
- **The promise we keep:** a division stays at its post. Shuffling along the front is what players of that game complain about most, and `docs/depth.md` already forbids it.
- **Our own look:** blue pencil, paper slip, stamp. No symbols, texts, arrow shapes or colours from other games.

## 2. The hand

The tools appear as a strip of buttons with their letters when one or more of his headquarters are in hand. With a tool in hand **both** mouse buttons paint; WASD and the wheel still move the map. The column on the right names the step (section 5) that brings it.

| He does | What happens | Step |
|---|---|---|
| Boxes armies, or Shift and click | All are in hand. An army group counts as its armies; a corps whose army is in hand too is left out | 1 |
| **X**, drags across enemy land | Goal line. It is cut among his armies from left to right as they stand; each gets its arrow | 1 |
| **X**, drags from our own ground into enemy land | One arrow along the way he drew. With several in hand it goes to the army nearest its start | 1 |
| **C**, drags on our land | A line of any shape, cut the same way. Step 1: go and hold it. From step 7 also a line to fall back to beside the front | 1 |
| Keeps the button down | Snapped line, pieces, names and one text at the pointer: "goal line, 3 armies, 74 km each" | 1 |
| Presses **Start** | Everything in pencil is stamped and sent, for all in hand | 1 |
| **Ctrl+Z**; Esc | Takes back the last stroke; puts the tool away, then drops the pencil | 1 |
| Presses **Return** | Signs without starting: troops take their places, the attack waits | 2 |
| Clicks the hour beside Start | "At once", "at dawn" or a date; one hour for all | 2 |
| Presses **Stop** (same button) | They halt where they are and keep the plan. Start resumes it | 2 |
| Picks **How hard** | Careful, steady, at any price | 2 |
| Draws again over part of a line; drags a dot | Only that part changes. The dot between two armies belongs to both | 2 |
| **Z**, clicks a border or front | This army holds it from here on, wherever it moves, in peace too | 3 |
| **Z**, drags along it | Exactly that stretch, shared if several armies are in hand | 3 |
| Selects divisions, **J** | A new army with a name. A whole corps brings its guns; otherwise the slip says what stays behind | 4 |
| Divisions in hand, right click on an army | They join it and share its task | 4 |
| Right click with a division | It goes, with a pin. Its post stays marked by a hollow counter | 4 |
| **L** | It goes back to that post, or into the reserve if the front has moved on | 4 |
| **X** again, starting at a goal line | The next phase; runs on by itself if "and on" is ticked | 5 |
| Sets an arrow to "goes ahead" | Spearhead: narrow, does not wait; the slip says who follows | 7 |
| **V**, drags round an area | Guard it: ports, great towns, junctions. The slip says how many it wants | 7 |
| Click on a line, Delete | Struck out; gone when signed | 2 |

Rules of the hand:
- One stroke, then the tool is put down. Shift while drawing keeps it.
- No order needs a hidden key: every letter is also a button on the strip or the slip.
- The pointer says "goal line" or "arrow" **before** he lets go. That ends the doubt about where a stroke began.
- A right click with an army in hand stays as today: pencil for one place, then Start.
- Z ("back") and C ("to the units") keep their meaning with no headquarters in hand; otherwise Shift+Z and Shift+C (question 1).

## 3. The screen

Dashed blue is pencil. Full blue is signed. Red is only for what is wrong, at most three red notes for each army.

- **Front:** a heavy blue line on the real front, teeth towards the enemy. **Each tooth is one battalion.** A thin stretch looks thin and a hole has no teeth. From high up a tooth is a regiment.
- **Posts:** the division's small sign behind its stretch. Hollow: on its way, or taken out by him. R: reserve.
- **Attack:** one arrow for each army, later one for each corps. The arrow fills with ink as the front advances.
- **Promise:** the signed goal line and its day stay faintly on the map while the attack runs. Plan against reality is the reward.
- **Before signing (from step 3):** a thin arrow for every division that would have to leave its trench, and the count on the slip. Usually none.
- **Slip:** two sentences, then what is missing, how hard, and the buttons.

```
              Lodz             Kielce             Tarnow
     - - - - - -(== goal line ==)- - - - - - - - - - - - -     promised: 6 to 8 Sept
          ^              ^                    ^
          |              |                    |
    |||||||||||||| | |  |    |     ||||||||||||||||||||||     teeth: battalions
    ==============-----------------O=======================    double: dug in
     [17]  [46]  [4]    (31)       |     [10]    [18]          (31) taken out, pinned
              [2] R     6 km a battalion     [19] R
          8th Army                 |       10th Army
                                 joint
    +--------------------------------------------------------------+
    | 8th and 10th Army                                     Orders |
    | Hold the front to Lublinitz. Attack to the line Lodz-Tarnow. |
    | Ready 29 Aug, 22:00. Last to come: shells for XVI Corps.     |
    | How hard   [careful]  [STEADY]  [at any price]               |
    | [ Start   30 Aug, 05:00 ]     Sign only     Drop             |
    +--------------------------------------------------------------+
```

## 4. The rules

**Pencil and signature**
1. Nothing happens before he signs. Pencil marks are saved with the war, stay visible when the army is no longer in hand, and are listed as "unsigned".
2. An order takes effect when it arrives, not before. Until then the old one runs.
3. A painted attack waits for Start. Start never declares war: against a country at peace the slip says "it begins with the war".

**The front**

4. A front is an object that armies share. The joints between them belong to it, so no hole can open there.
5. It follows the border between our squares and theirs, worked out from who owns what, always in the same order, and is never saved.
6. Gaps of up to three squares (G) such as a lake are bridged. A longer break makes two pieces, and the staff says so.
7. A ring of enemies behind the front is a pocket. It gets troops from the reserve; the main line closes in front of it.

**Who stands where**

8. The line is shared by battalions fit to fight, not by head. A stretch needs more where the enemy is known, less behind a great river or in works (weights G).
9. Corps stay together, and divisions keep their order from left to right. Nobody crosses anybody.
10. **A division's post changes only if** it lies outside its new stretch, or the front has moved more than one square. Otherwise only the limits move, and nobody marches.
11. One division in four (G), once an army has four, is the reserve: fast ones first, 16 to 32 km (G) behind the weakest stretch.
12. When a gap opens, the neighbours stretch where they stand, up to 2.5 km a battalion (`docs/depth.md`). Beyond that the reserve goes in. Without one, the line bends and the staff warns. Nobody is fetched from further than two divisions away (G).
13. Only the reserve counter-attacks. Today a holding division attacks by itself at 2.6 times the usual odds (`command.cpp:739`); at a painted post it does not.
14. Relief takes a night and happens only by order, never to "even out".

**The attack**

15. Each division has a lane from its post to the goal line, with a target 16 km ahead (G). Nobody leads his neighbours by more than two such steps (G), except those told to go ahead.
16. How hard is a price:

| | Attacks at | Breaks off after losing |
|---|---|---|
| Careful | its country's usual odds | a twentieth (G) |
| Steady, the default | two thirds of them (G) | a tenth (G) |
| At any price | any odds, as today | never; divisions stop when worn out |

17. An attack stops for one of seven named reasons, and he is told which, where, and what he can do: goal reached; price paid; no shells or petrol for a day; a third of it stuck for a day (G); spearhead without followers; cut off; no enemy left there or no right to enter. It then holds where it stands.

**Preparation**

18. It is a date, not a percentage: troops there, shells up, petrol, guns, reports not older than two days (G), rested. Every line can be clicked and flies to the place.
19. These are values the war already uses. Waiting gains what is missing, nothing more, and the enemy digs meanwhile.
20. Forecasts are ranges with a reason and use only what our reports know. Painted plans never show "chance 90 %".

**Everybody**

21. Other countries' staffs will use the same front and the same prices, switched on for each country after measuring (step 8).
22. Whole numbers, ties to the lower index, nothing from the drawing threads. `fronts()` in `layer/borders.cpp` stays a picture and never feeds the war.

## 5. The steps

Each ends in a build he can play. If nobody paints, `out/same` must print the same lines before and after each of steps 1 to 7.

### Step 1: paint an attack, press Start

Cut to fit the few hours asked for. It needs no new save format and no new rule of war, because today's `Directive` already holds a goal, a way and boundaries. The interface cuts the stroke and gives each army its own directive. That alone ends "six armies go for one square".

**He gets:** X as goal line and as arrow, C as a crooked line, several armies in one stroke, one Start, undo, and a slip with a sound when an army arrives.

| Area | Files | Work |
|---|---|---|
| ui | new `src/ui/stroke.hpp`, without graphics (`paint.*` is taken) | Keep the points, thin them to one for each square; goal line or arrow; cut by number of divisions; each piece's goal is its middle land square held by the enemy, its boundaries run from the army's flanks to the ends of the piece |
| ui | `ui.hpp`, `war.cpp` (`warDown`, `warUp`, `warKey`) | A list of points instead of `from_` and `to_`; all headquarters in hand instead of `openHq()`; the strip; both buttons paint |
| ui | `command.cpp` (`sign`, `orderSheet`, `drawWar`) | Sign for all; a short slip for several; draw every pencil. Today an unselected pencilled line is not drawn, and in peace nothing is |
| ui | `war.cpp` (`hear`) | "10th Army has reached Radom" always brings a slip. **Do not** just raise the default for "order carried out": the settings file keeps the old value, and newly formed divisions use the same event |
| ui | `desk.cpp` | Pencils go into the "desk" part of the save, which is plain text |
| campaign | `command.cpp:188, 236, 427, 438, 665` | An order still on its way does not count yet (`orderIn >= 0`). Today a new attack can be reported as "reached" and cancelled before it arrives |
| campaign | `command.cpp:894` | `reserves()` takes no division from an army he holds |
| integrator | `src/app/play.hpp`, `README.md` | Test word `stroke` with several points. README says M, T and H command armies; from above they command divisions only |

**Tests**
- New `src/ui/test_stroke.cpp`: the pieces cover the line once, in order, each by its share; also for a line that doubles back and one partly over water.
- `test_campaign`: a new attack signed after the old goal was taken is not reported as reached; an army he holds loses no division in 20 days.
- New `tools/dev/paint-test.txt`: three armies, one stroke, three different goals; undo; save and load with pencils.

**He should try:** Germany 1939. Box 8th, 10th and 14th Army, press X, drag from Łódź by Kielce to Tarnów, Start, a day in 30 seconds. Then swing one army round with an arrow. Is it fun already?

**Known limits, to be told him:** no Z yet. An army covers about 100 km at most and closes in towards the middle of its piece (`corps()`). A line painted with C is manned once. Attacks still go in at any odds.

### Step 2: Start, Stop, how hard (built, 23 December 2026, out of a front: docs/campaign.md, "An attack out of a front")

- **campaign:** `campaign.hpp`, `player.cpp`, `command.cpp` (`drill`, `:709`, `:739`, `:752`), `save.cpp`. A field of its own for the order on its way; start hour; price; men at the start.
- **Save format:** put the fields of steps 2 to 5 in **at once**, with one new letter agreed with the integrator (the prewar branch already uses B). It costs old saves, so do it once. `sound()` must also refuse longer circles of parents and bad boundaries.
- **ui:** Return against Start, the hour, Stop, How hard, drawing over a line, dots and joints, Delete.
- **Tests:** a plan waiting ten days changes nothing in the war; each price breaks off where it says; `out/campaign --runs 50` with a painted plan at each price, losses and days written down.
- **He should try:** the same plan careful and at any price. Does he feel the difference, and does "steady" feel too tame?

### Step 3: the front that lives

The largest step, and everything after it stands on it. Start it beside step 2.

- **campaign:** new `front.cpp` (trace, share, posts, reserve), a branch in `command()` before the check for war (`:35`), `defend()`. No new mission is needed: `Mission::Hold` with a distant square already marches there. `Withdraw`, which `deploy()` uses, never fights and marches at night, so posts must not use it.
- **ui:** Z, teeth, posts, joints, "6 km a battalion", arrows for whoever would move.
- **Gate**, in new `test_front.cpp`. Nobody builds on step 3 before all of this holds:
  - 30 quiet days: after the last has arrived, **no** division marches.
  - Every square of the front has an owner or a reported gap.
  - Take two divisions out and destroy one: the line closes, and only limits and the reserve have changed.
  - Push it back 40 km in one place: nobody further than two divisions away moves.
  - Save in the middle, load, run on: same hash.
- **He should try:** France 1939, two armies along the Belgian border, in peace with Belgium. Then take two divisions out.
- **Then, as an experiment:** the staffs of one country on the same rule, so that its faults show early.

### Step 4: his own armies, out and back

- **campaign:** new `groups.cpp`: raise, join, rename, dissolve. A new army is level 2. Never erase a headquarters, only empty it. Guns (`Troop::hq`) move with a whole corps. A new staff is slower for five days (G).
- **ui:** J, join, pins, hollow posts, a list of "waits for you": divisions idle for a day (G) after his order. Names from a list first, typing later.
- **Tests:** make, save, load, dissolve: every division is back at its old staff.
- **He should try:** a tank group of his own beside the infantry's front.
- **Built, 23 December 2026:** `src/campaign/groups.cpp`, `src/ui/groups.cpp`; how it works and what was measured: docs/campaign.md, "Armies of his own".

### Step 5: the broad attack

- **campaign:** lanes and steps in `front.cpp`, a new plan beside Drive, all seven reasons to stop, phases with "and on".
- **ui:** arrows for each corps, ink that follows the front, the faint promise, the slip with buttons: "Go on anyway", "Rest two days", "Hold this line".
- **Tests:** nobody leads by more than allowed; each reason forced once; promised and real days over 50 wars.
- **Check for fun, before going on:** three people who know Hearts of Iron, a stopwatch, no explanation. Front and attack started within 60 seconds (G), and an hour later each can say why it stopped.

### Step 6: ready when?

- **ui, campaign:** the six rows with places to fly to; the ready date; odds tonight against odds when ready.
- **units, map:** when plans are shown (O), the limits and the start line lie as a thin blue mark on the ground, down to the field. No new models.
- **Tests:** promised against reached date over 50 plans; the mark lies on the ground without floating on slopes.
- **He should try:** start a day too early once, and see what was missing.

### Step 7: ahead, back, guard, shore

Four small pieces, each released by itself, in this order:
1. Line to fall back to beside the front: "on my word", or "when it can hold no longer" (today's Delay does this).
2. Spearhead. Its followers come from the sharing-out itself, because the front it tears open grows longer.
3. Guard an area.
4. A group over the sea to an **undefended** shore (`sea.cpp`). A defended one is refused, and the slip says so.

### Step 8: the others

campaign, one switch for each country. 50 wars with and without; historical ranges kept, or it stays off.

### Who starts now

- **ui:** step 1.
- **campaign:** the two repairs in step 1, then the fields of step 2 and `front.cpp`.
- **units, map:** nothing until step 6; please keep the ground free for a thin line that follows it.
- **integrator:** `stroke`, the save letter.

## 6. Five other changes, ranked by fun

| | Change | Why |
|---|---|---|
| 1 | **An aim he signs himself.** Germany: Warsaw before the Red Army marches. France: keep the word to Poland by 16 September. Measured, never paid with a bonus | Nothing in the game asks what he wants. France's opening text puts that promise on his desk and nobody mentions it again. With X he can now keep it |
| 2 | **"Lead it?"** Every few days a slip: "4th Panzer meets cavalry at Mokra in two hours." Yes puts him there ten minutes before | From the map of Europe down to one man is what only this game has. Today it hides behind a small red cross |
| 3 | **"What we could do."** A page where he begins something himself in peace | Cheapest of all: `could()` and `undertake()` are written and tested, and nothing in `src/ui` calls them. It cures the thin months from 1936 |
| 4 | **The next weeks.** A strip with his own dates: division ready, orders arriving, attack on the 12th | "Just until the tanks arrive" is what keeps people playing. Do it with step 2, which brings the dates |
| 5 | **Quiet war at quiet speed.** N runs until something needs him, up to a month, when no front of ours moves | From September 1939 to May 1940 is about 20 minutes at top speed with little to decide |

By fun for work, begin with 3 and 5. They touch only the interface and can run beside step 1.

## 7. What was dropped

From design A we dropped the four levels of boldness, divisions that return by themselves, and posts that slide with every shift of the front. From design B we dropped its letters H, T and B, shell dumps and trenches that stay in the ground (good, but they change the balance and can follow after step 6), and the third column that guesses how far the enemy will have dug in.

## 8. Risks

- **Shuffling.** If step 3 fails its gate, stop and mend it.
- **Steady is tamer than today.** It may feel weak. Measure in step 2 and change the default if so.
- **Squares of 8 km.** The front moves in jumps; the drawn line must glide between them.
- **Two hands in the same files.** Steps 1 and 2 both touch `command.cpp` in ui and in campaign: one person for each area at a time.

## 9. For the owner to decide

1. **May Z and C change their meaning while an army is in hand?** We recommend yes: these are the letters the hand knows from Hearts of Iron. "Back" and "to the units" move to Shift+Z and Shift+C.
2. **Should a painted attack wait for Start?** Today a signed attack goes as soon as the order arrives. We recommend that Return only signs and Start attacks, so that several armies can go at one hour.
3. **Should a division he has moved by hand go back by itself?** In Hearts of Iron it does. We recommend no: it stays where he put it, with a pin, until L, and the list reminds him when it stands idle.
## 10. His armies wait (built, 22 December 2026)

`Campaign::waits` (src/campaign/waits.cpp), set by the game for a war with a player, switched in the settings ("Your armies"). Without it nothing of this section is there: tests, headless programs and all other countries are what they were, to the bit; the fields lie at the very end of a save and only if it is set.

- **Without a word of his** an army (`idles()`) holds, defends itself, closes gaps of its line with a division that has no enemy before it, and begins nothing: no drive, no blow, no way back, no division told off or sent to another front. Its guards at the border do not attack, and police do not walk into undefended land behind it.
- **It asks once** (`Hq::wants`, `said`, Event::Asks): when the war begins and somebody stands before it; when it has reached its goal, with the days and the men; when it has come no nearer for three days, with the reason most of its divisions give; when it sees a pocket beside its way, or an enemy it could strike; when it is pressed and its staff would go back; when a course has run its time. Armies with nobody before them do not ask.
- **He answers with one click** (src/ui/orders.cpp): one of two or three courses (`propose()`: the staff's own, a pocket or the whole front, the far goal, another town), "Follow its own plan" with the towns on its way (`trust()`: it comes back when the plan is carried out); each a row that says what it means. Below them, in words: "Draw it myself", "Wait here" (`stay()`), "Later". Of several that wait one shows at a time, with an arrow to the next; "All 5 follow their plans" answers for all at once. The slip stops the clock, comes in the evening with everybody who asks (section 11), and N does not run past it. L gives an army to its staff.
- **"Continue"** is the first answer of an army that is still about his order or a course (`goOn()`): it stays as it was. The one for all leaves such orders alone. A corps he leads himself asks for itself, waits apart from its army (`apart()`) until he has answered, and goes back to it with "Back to its army" or L. An army whose stance is to hold does not ask again when it has pressed on for five days: it holds.
- A course is carried out by the staff's odds; only what he paints himself is attacked at any odds.
- **New divisions** (`Unit::fresh`, `pool()`, `give()`) wait five days for him, and then go where the staffs want them; he is told. Those of an army led by its staff go to it at once.
- **"Your orders"** (button Orders): who waits for him, his orders with the promised day and what is left, the armies led by their staffs.

Scripts about something else begin with `WW2_LED=1`. `orders H:M first|plan|wait` plays on as one who answers.

## 11. What comes when (built, 23 December 2026, after three first hours played as a stranger)

**One table** says how much a matter means to him: `kHeed` in `src/ui/slips.hpp`. by what has happened and not by the kind of event it came as (`matterOf()` in quiet.hpp), at every speed and under "run on". *Stops*: within the hour it lies before him and the clock stands (war on us, a paper of state, a capital or a country that falls, an aim decided, divisions cut off, a front that is no more, an attack that gathers opposite, an attack he has drawn that has stopped or whose flank is bare, a way that is open for the fast ones, an ally who goes home). At a battle or behind a page he is told in a line, and the slip comes when he is back. What comes in the same hour is written together. *Waits*: with the evening's reports. *Told*: a slip, and the clock goes on (too few troops for a front, his own raid is back). *Noted*: in the diary or under its button; neither the clock nor "run on" stops for it (raids of a few men, a division that has moved, a division that is ready, how a neighbour orders his army, what an ally sends). `Ui::audit()` looks in every game that a script plays whether that is so, and the plays `wander..` click at random; a line that begins with FAULT fails the play. Whoever adds a slip or news adds a row there.

- **The evening** (class `Evening`, pure, `test_slips`). Armies that ask, new divisions and quiet fronts come together: at 20:00, no sooner than 20 seconds of the running clock after the last time, no later than 36 hours after the first of them asked. At once: what Stops, before the first shot, when a front of his is at war for the first time, and when nobody of his has an order left. The three numbers are ours. An army that waits for him stands still: with 72 hours the same player ended the war in Poland on the 36th day, with 48 on the 35th, with 36 on the 33rd, with a slip for each army by itself on the 31st (one war each).
- **Not asked twice** (`Ui::settle`, before anybody is laid before him). "Go on" is an answer to what was asked and to nothing else: said to one that is held up it holds for ten days for the same goal, and an army that he has kept to its goal when it saw a pocket beside its way does not come with another one for five days, unless it has cost one man in thirty since; then he is asked again. An army whose staff would only stand guard holds its line when others of his that have the enemy before them attack or are to. An army that has done its task and has nobody before it waits, and he is told. What an army is to do in quiet weeks holds until he says otherwise, also after a fight in between. New divisions are asked about on the first evening, then every third, or with the armies, and never later than the day on which the oldest would go by itself; the tick "The staffs decide from now on"; the way back is on "Your orders". All of it is in the desk's part of a save (`tostaffs`, `duty`, `wenton`).
- **After an answer he sees his order.** An army on a course has one whole arrow from the moment he has answered, dashed until it marches (`drawWar`). After the last answer the map goes to where all his arrows are, or back to where he was if nobody goes anywhere (`seeOrders`). The clock goes on if it ran before, also when news stopped it an instant before the slip came (`hush`, `newsAt_`), and after a paper (`paperDone`).
- **Pencil is never left behind silently** (`pencilSlip`): when the clock runs and an order is not sent, that is said under the clock with Start and "Rub it out" beside it, whoever is in hand. The questions of others no longer wait for it, "run on" refuses, and the slip of an army that has a mark in pencil has a button for it.
- **"Lead it?"** comes no sooner than 60 seconds of the running clock after the last one, 120 after a no, or ten days of the war; a no gives the clock back its speed at once, and so does leaving a battle for the map.
- **When he has come** the map shows him the ground between the two from high up, then his men from 150 m with their number, then the nearest of the enemy that anybody has seen, and goes back to his men (`leadShow`, `leadTour`): half a minute, over at the first turn of the wheel. With "Animated papers" off, and in scripts without `WW2_MOVES=1`, it goes straight to his men.
- **Whose they are** one sees at every height: small counters down to a hundred metres, larger ones from 1,300 m on; under each man, horse and vehicle a dark place, bluish under ours and reddish under his; a thin ring round whoever is picked.
- **The lesson** (`lesson.cpp`; `WW2_LEARN=1` in a script): with one of his own armies a front, Start, an attack out of it, Start, the clock. Nobody else asks before he has said whether he wants it. In peace the attack comes with the war, also after loading, with the army of the lesson if it still holds a front and has the enemy before it, else with another one. The strip of a battle is explained once, at the first battle.

**How it was measured.** The same sensible player by script, 1 September to 2 October 1939 as Germany: `say`, `sit`, `names` and `go` of `src/app/play.hpp` tell a program outside what is written on the table and what is asked. Before and after stand in the hand-over.

## 12. What he sees of his orders (24 December 2026, after the first hour was played as a stranger: ww2-trees/HOUR.md)

- **What is signed is done.** Divisions of an army on a course he has signed, or sent by his arrow, attack at 1.3 to 1 at the most (`kSigned`, campaign.hpp; of an arrow careful all of it, steady two thirds), whatever `boldness` their country's staffs have (France 2.3, Britain and Italy 1.9). What staffs decide themselves still goes by `boldness`. Towns with a garrison ask for more, as before.
- **The head of the diary** (`Ui::marches`, bouts.cpp) names every army with an order of his: where to, how far, at what price; and when nobody of it gets on, what most of its divisions report (`Reason`) and how many more divisions it would take (`reckon()`). The stuck ones stand first, in red; the word at the arrow and the arrow in the list of armies say the same (`Ui::advance`, the one place for all of them).
- **Marks for fights** (`Ui::boutsHour`): a disc over two bars, ours and theirs, each as long as what is left until that side gives way (an attack stalls at `kStalled`, a defence at 400, in a battle of companies at 250). Green, amber, red: at first by what both bring, after some hours by who tires sooner. A click goes there. When it is over, a word stands on the map for seven seconds; the last seven days are counted over the list of armies.
- **The day in one line** (`Ui::dayDone`), each morning at six: ground, our men, theirs, supplies if they are short. Ships, raids and notes of others come into the diary of a war only when they are great, or from near.
- **An attack before Start**: first what its staff thinks of it in one line (green, amber, red), then rows: who attacks, who holds, how far, the hardest place, days and men. Stopped: the same rows and, first of all answers, the divisions that could be sent after them.

## 13. In the field: what the hand says, what comes of it (24 December 2026, after three fights played as their leader)

- **A right click on an enemy means "attack him"** (`src/ui/attack.hpp`, pure, `test_orders`; `Ui::strikeAt`, aim.cpp). Riflemen go in side by side, a hundred metres apart, so that all of them meet him (before, two companies were sent to
  places 130 m left and right of him and passed him by); machine guns and anti-tank guns go where they can hit him and stay there; tanks go in at whoever cannot hurt them, and at guns that can if there are ten
  tanks to a gun or he lies pinned within 300 m, under smoke of their own (measured at Mokra II, one fight each way: two companies that stood off at 250 to 650 m lost 5 to 12 tanks and one or both broke, going in cost one, under smoke none until
  the guns ran); before more guns they stop 200 to 300 m off, from his flank if there is a place, in sight of him and not under the eyes of his neighbours; batteries shell him. Everybody fires at him first (`Word::FireAt`, said again every nine minutes as long as the order holds). What they cannot do is said at once, with who
  could help: infantry beside them, smoke of their own, shells first. Before the click the pointer says who would do what.
- **On the ground**: men take the wood or the houses within 130 m of the place. Ctrl is still "attack towards that place".
- **A word of his has an end** (`Ui::Errand`): the strip shows the last two with how they stand ("he is pinned", "200 m to go", "stopped by his fire"), the diary has the order and what came of it, with the price. Shells too: how many were
  under them when they began, and how many of those have given way.
- **Who fires at whom** (`Ui::drawFire`): blue lines from ours, red ones from his, for whoever is chosen or pointed at; for all while X is held, or with the glasses at the foot. As thick as the fire is heavy. Of an enemy whom nobody has seen only
  the direction, to an eighth of a half circle, and the word "unseen". At the end of the lines one word for what the fire does there.
- **He leads, the map stays**: whoever is picked or gets an order ends the flight from one event to the next.
- **Guns, smoke, dive bombers**: two clicks. While he points, the ring of the shells, the batteries that would fire, who of the enemy lies under it, from when to when, or why nobody can. If it cannot be done there the tool stays in the hand. Smoke may
  fall before our own men. Dive bombers that are to come can be sent elsewhere until ten minutes before.
- **The strip**: three lines, the worst first; below them one thing the staff would do about it, with one button. N stops at the first shots of a battalion that had no enemy before it for half an hour.
- **Whose**: the counters keep their country's cloth; a blue foot stands under ours and our friends', a red one under his, in the battle and on the map, whoever one leads. Blue and red mean that on every line, mark and bar.
- **All of a kind**: a double click picks every company of that kind in the picture; one click on its tile the battalion.
- Nothing of it acts without him: a battle nobody touches runs as before (no line of src/sim has changed).
- **Two battles played through as somebody who takes every proposal** (24 December 2026, Mokra and, with the weather of 20 January laid over it, Chojnice). The proposals did harm, so now: one battalion of the reserve an hour, and only if it
  is there within some 45 minutes' march; the guns on one target at a time, never on an armoured train; a company only at whoever it can hurt, within 1,200 m, with fewer than two others of his about him (`Ui::remedy`, `helps`). N no longer
  stops for barrages he has ordered himself, and goes to the men and not to the empty middle of a battalion. Small arrows at the edge of the picture show where the strip's matters are. "Under shells" is said when it is shells.
- **Every battle has an end**: whoever comes by the button on a division's paper or out of a saved war gets the closing slip of "Lead it?" too. Mokra keeps its own page.
