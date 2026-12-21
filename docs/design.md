# WW2 real-time strategy: design

Status, 2026-12-21: milestone 1 (the map) is being built; see [map.md](map.md) for how it works and what is still modern.
Everything else is a plan. "ww2-rts" is a placeholder name.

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

One tick is one game minute.

| Setting | Game time per real time | Men drawn? |
|---|---|---|
| Watch | 1× | Yes |
| Tactical | 10× | Yes |
| Battle | 1 minute per second | Markers |
| Campaign | 1 day per 2 minutes | Markers |
| Fast | 1 day per 10 seconds | Markers |
| Quiet | 1 day per 5 seconds, only when little is happening | Markers |

- Poland, 1 September to 6 October 1939, is 36 days: about 72 minutes at campaign speed, plus pauses.
- September 1939 to 8 May 1945 is 2,076 days. An average of 30 seconds per day is about 17 hours.
- The game drops to a slower setting on events the player selects, such as a breakthrough.

**Known problem.** At 1× a tick lasts a real minute. The renderer plays back the last completed
minute and spreads its events across it, so new orders can take up to a minute to show. Order delay
(section 5) partly hides this. Milestone 2 has to prove that it feels right.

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
| Polish casualties | About 500–530 | Median 350–750 |
| German tanks out of action | 50, 62, 76 or "over 100", by source | Median 40–120 |
| German tanks repaired in two days | "Most" | At least half |

Then change one thing at a time. Better German reconnaissance, or infantry moving with the tanks,
must clearly help Germany. Removing the train must clearly hurt Poland.

And the test that matters most: **is it fun to play twice?** If not, we redesign before going on.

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
