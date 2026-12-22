# Depth

The user's aim (21 December 2026): "it needs the depth of hearts of iron, with a fully realized real time combat system".

Hearts of Iron is deep in preparation and thin in the fight. We have the reverse: a company battle with sight, armour, fear
and ammunition, and little above it. **Depth here is the chain between the two.** A choice at army or national level must show
up as something on the field weeks later, and what happens on the field must come back.

A system earns its place when it has all four: somebody decides, it costs something real (hours, tonnes, lorries, men,
officers), it takes time, and the result can be seen on the map or in a battle. Otherwise we do not build it.

## Order

| Stage | What | Done when |
|---|---|---|
| 1. One war | The clock ([design.md](design.md), section 3); ten-second beats; battles opened inside the campaign; one economy fed by the war; one save file | Mokra is lost or won inside the war, and the army and the factories feel it |
| 2. Command | One kind of plan from battalion to army group; supply in three kinds with lorries and horses; frontage; corps troops; reconnaissance; losses and relief | Poland 1939 can be played from start to finish by somebody new to it |
| 3. The nation | The desk; the quarter's allotment; raising and refitting divisions; weapons that answer the enemy; men; trade; works on the map | The winter of 1939-40 changes the army of May 1940 |
| 4. The world | Directives; neighbours with aims; partners; terms and armistice; the occupied lands and the record; weather; the air | 1940 follows from what the player and the others did in 1939 |
| 5. Wider war | The sea and landings; airborne troops; rear security; the Soviet and Western war machines | The long war to 1945 |

## What we do not build

- A free tank or division designer made of slots and points, or doctrine trees of percentages. Real tables, real models with
  their dates, and what units learn.
- A focus tree. **Directives** instead: real orders with preparations on the map.
- Political power, stability and opinion scores. Decisions arrive as papers with a price and a date.
- Forced labour, plunder or persecution as a choice, lever or bonus. The record states what was done, where and when.

## The systems

### Land war and command

**One war: company battles inside the campaign** (essential, very large, area combat). Rule: a battle exists because of the state of the war, never because of the camera. When enemy divisions are in contact, the campaign opens a battlefield of about 16 to 40 km around them; neighbouring fights merge into one. Divisions unfold into companies by company_layout.tsv, scaled by men, guns, supply and cohesion, and laid out by mission: two regiments forward, one back, guns behind.

Steps:
1. Mokra through open/close, fixing review finding 4: 4th Panzer and the Volhynian brigade leave the campaign and return with their real losses and position.
2. Side becomes a small index with a table of who is hostile; Field::cut makes any ground from the map; the missing 51 company types are entered in data, not code.
3. Any fight in Poland can be opened by an order, 'take command here', which is saved like any other order.
4. All fights run as companies and combat.cpp's ratio remains only as the staffs' estimate. My measurement suggests this is affordable: 1.1 microseconds a company-minute, so 9,000 companies take about 10 ms a game minute on one thread. The gate is a headless test with 100 battles.

Distant battles use battalion drills and the quick estimate, without playing plans through. Between steps 3 and 4 the picture of an unopened fight must be labelled as an impression, not a battle. Pass mark: 50 wars with company battles stay inside the campaign's historical ranges.

*Now:* Two wars that do not touch. src/sim fights Mokra with about 80 companies a minute at a time; src/campaign resolves everything else with a strength ratio on 8 km squares each hour. Campaign::open/close and Outcome exist but only test_campaign calls them, and the review found divisions that are Away can still be fought and moved. sim::Side has two values, Germany and Poland. company_layout.tsv covers 39 of 121 division types (Germany, Poland, Soviet Union; none of France's 95 formations), and 18 of 69 company types are in the battle code.

**Time close up** (essential, large, area ui). Keep one clock for the whole war, so no result depends on where one looks.

(a) Each height has its own speeds and remembers the last used. Under about 3 km view width: 1, 2, 4 and 8 times real time. Sector: up to 1 minute a second. Above that: campaign speeds. Zooming in lowers the clock smoothly to the cap, zooming out restores it. This is only pacing.

(b) Companies that fired or were fired on in the last 10 minutes step every 10 seconds, all others every minute. The rule reads the company's own state, so it holds everywhere and is deterministic. Orders then show within 10 seconds plus their delay. All rates per minute are divided over six steps and the Mokra marks refitted. My estimate with 3,000 of 9,000 companies in a firefight is some 40 CPU-seconds a game day, so the top speed may slow.

(c) The delay itself is shown: the order goes out by wire, radio or runner, with a countdown on the company.

(d) 'Run on' has three targets: the next event in this battle, the start of the attack, or dusk. It runs fast with counters in place of figures, then drops back to real time 30 seconds before the event.

(e) Keep the states of the last 30 minutes of the battle in view, to watch an assault again at 1x while the war is paused. A company is a few hundred bytes, so this is small.

(f) Events slow the clock only at the height they belong to.

*Now:* One clock, one-minute battle ticks, speeds from real time to a day in 5 seconds. Game::advance plays the last finished minute, so at real time an order can take a minute to show even before its delay. At 1 minute a second figures move 60 times too fast. Battle events also drag the whole war down to 1 minute a second (review 30).

**Front orders, directives and preparation** (essential, large, area campaign). One plan format at every level. The player picks an army or corps and draws objective, axis, boundaries, a line to hold and an H-hour. The staff fills in divisions and shows two or three versions with odds, days and lorries needed; he drags one arrow and signs.

Preparation is no percentage. It is a list of jobs that take hours and can be seen, each with an effect in the company battle:
- Reconnaissance and air photographs: enemy positions known as Guess entries instead of blanks.
- Guns brought up and laid: FireTasks planned on known positions.
- Shells dumped: Company::reserve filled.
- Troops in their start lines before dawn, instead of forming up under fire.
- Bridging columns at the river.
- Orders down to companies: short delay at H-hour.

Starting early means some are missing, and the plan sheet lists which. Waiting costs days in which the enemy digs, brings reserves and sees columns moving. Changing the plan discards the jobs tied to the old place.

AI rule against shuffling: a division keeps its sector until its directive changes or it is relieved. Relief takes a night. A division the player holds is planned around.

*Now:* plans.tsv gives each army a stance and legs. Staffs weigh Drive, Trap, Broad and Halt. On main only single divisions obey the player (review 23). The campaign branch adds Directive (stance, objective, axis, line, boundaries), options with chance and days, approve and ask. Battle staffs already do the same for battalions. The front breaks into islands (review 17).

**Supply in three kinds, with lorries, horses and priority** (essential, large, area campaign). Three kinds only: food and fodder, ammunition, fuel. Each division has a load (what its columns carry) and each army a railhead depot in tonnes.

The army's lorry columns are a counted pool. A lorry makes one round trip a day to about 100 km, less in mud, and is used up. Our establishments give the German divisions some 66,000 lorries and 445,000 horses. A published account says about half the lorries were lost to Polish roads; it needs a better source. Horse columns feed foot divisions to about 50 km from the railhead and need fodder.

Decisions:
- Priority: army, then corps, first, second or last. The main effort takes the lorries and its neighbours halt visibly.
- Where railway troops work next: line A or line B on the map.
- Stop to bring depots forward, or go on with what the columns hold.
- Captured bridges and depots as objectives.

Link to the field: division ammunition sets Company::reserve; fuel sets how many tanks can move. A battery with ten minutes left fires only when attacked. On screen: railhead, columns on the real roads, tonnes used and delivered per corps, and on the division card one sentence naming the cause, such as '3 days from the railhead, road under air attack'. In the East add gauge conversion as metres a day from the economy's railMetres.

*Now:* supply.cpp is already geographic: whole lines from cities, railheads repaired outwards at about 10 km a day, road haul in kilometres (full to 40, nothing at 250), pockets eating town stores, horse columns shorter. One number, supply. The nation work, not yet committed, adds ammo and fuel per division and depots per front fed by the economy. The battle counts ammunition in minutes per weapon.

**Frontage and how many can fight** (essential, medium, area combat). Width is metres of ground, which the map already has.
- A battalion attacks on 400 to 1,000 m and holds 1 to 2.5 km; a division attacks on 3 to 5 km and holds 8 to 15, thinner with gaps.
- Woods narrow what can fire but let more stand close; marsh, rivers and railway banks leave only the crossings; a town takes battalions street by street.
- The army's front length divided by its divisions shows on the front line as 'km per battalion', coloured from thick to thin. That is the figure the player steers by when he strips one sector to feed another.
- Second echelons are real: a division behind another can pass through it or widen the breach, and waits on the road meanwhile.
- Crowding costs: companies closer than about 200 m share shell fragments, and roads jam. A road carries one division a day in each direction, so the third one arrives tomorrow.
- In the campaign no square takes more than four divisions; trains and marches choose the nearest free one.

No width stat on any unit. Before all fights run as companies, combat.cpp uses the same metres.

*Now:* Campaign: three divisions count fully on 8 km, five partly, but nothing stops 59 standing on one square (review 18). Battle: tasks have a width in metres, no crowding cost beyond a loose target density.

**Corps and army troops: where the weight goes** (high, medium, area units). Each corps and army sheet shows its pool as counters with a count of guns or bridges. The player attaches them to a division by dragging; staffs do it by the plan's main effort. Attachment takes a night plus the march, and a unit pulled out is of no use on the road.

What each kind does in the company battle:
- 15 cm and 21 cm howitzers reach batteries and works that field guns cannot, and join the fire plan.
- Observation battalions find enemy batteries that fire.
- Bridging columns: hours to a foot bridge, a night to a 16-tonne one, and tanks wait for it.
- Assault engineers with charges against bunkers.
- Anti-tank and machine-gun battalions to block a road.
- Smoke battalions, armoured trains and railway guns on real track.

Heavy shells are drawn from the army's ammunition, so three heavy battalions firing for a day use up another corps' share. That is the cost, together with everyone else going without. On the map the main effort is where the big guns stand. Later: assault guns, heavy tank battalions, Soviet artillery divisions.

*Now:* corps_troops.tsv lists 295 units: 151 German, among them 69 mixed heavy artillery battalions, 20 corps engineer battalions, 14 motorised machine-gun battalions, 13 anti-tank battalions, armoured trains and railway guns. No code reads the file.

**Reconnaissance and the picture of the enemy** (high, medium, area combat). Make information the price of a good plan.
- Division: the reconnaissance battalion gets its own task on the map, a route and a time. It gives positions as Guess entries with a radius that shrinks (2 km, 500 m, exact), and it can be lost.
- A fighting patrol by night: some men, by morning a prisoner and the unit's name.
- A feint attack makes batteries fire, so observation troops can place them.
- Air: short-range reconnaissance aircraft are assigned to a corps, one sortie photographs a strip 10 km wide, and the picture is there after some hours. The German list has 345 reconnaissance aircraft.
- Defender: camouflage, dummy positions, batteries that keep silent, and moving only at night. Each costs work or speed.

What it buys: fires laid on real positions instead of an area (already in the battle: 0.3 against 0.15 effect), an attack at the weak point, and a boundary between divisions found and struck. The plan sheet states what is assumed: '2 battalions known, 1 guessed'. Pass mark: with a day of scouting, Mokra costs Germany clearly fewer tanks.

*Now:* Better than Hearts of Iron at the bottom: contacts go from suspected to located to identified, staffs plan on believed(), nations have reports that age, the campaign branch has sightings. But on main 'Germans scout first' does not help: the Poles hold the railway in 100 of 100 runs against 92, with slightly more German losses. The design's own pass mark says better reconnaissance must clearly help. The combat branch is working on it.

**Digging in, works and rivers** (high, medium, area combat). Four stages with times: rifle pits in 3 hours, connected trenches in 2 days, overhead cover and wire in a week, concrete only by construction troops over months.

The player or staff chooses for a defending division:
- the line, drawn on contours and wood edges;
- depth: everything forward, or outposts with a main line and a reserve;
- what the engineers do first: mines, wire, demolitions or bunkers. They can do one at a time.

Mines and wire are lines on the battle's ground. They hold an attack in front of machine guns until engineers clear a lane, about 30 minutes under smoke.

Bridges on the map get a state: whole, prepared, blown, military bridge. Blowing early strands one's own rearguard, late gives it to the enemy. Seizing one whole is an objective with a visible reward in tonnes a day.

Work is lost when the front moves, so elastic defence costs what was dug. Existing lines (Westwall, Maginot, Mlawa) come from lines.tsv as real bunkers with fields of fire, thin where history left gaps. Trenches are drawn on the ground and stay there: by 1942 the map shows where the war stood.

*Now:* Company::dug grows to 850 in some hours and matters much for shells and bullets; Unit::dug in the campaign; lines.tsv holds works such as the Maginot Line as a bonus on the square. Banks, crossings and mines at gaps: only the railway bank and gaps exist in the battle.

**Weather, season and light** (high, medium, area map). Weather by areas of about 250 km and 6 hours: cloud base, rain, snow, temperature, wind. The ground keeps a wetness and a frost depth per square, by soil and season.

Source: a historical daily series if the licence allows. The 20th Century Reanalysis covers 1939 as far as I know, and its terms must be checked. After the first days the seed moves it away from history, so nobody plans by hindsight; an option keeps it historical.

Effects are physical: wet earth roads slow lorries first, tracks less, horses least; frozen ground and rivers carry tanks; snow hides tracks and stops wheels off the road; low cloud ends dive bombing; cold wears men without winter clothing and stops engines. September 1939 was unusually dry, with low rivers (US War Department, 1942), so Polish rivers begin as weak barriers.

The decision: a forecast sheet of three days, right about four times in five on the first day. Go now with aircraft, or wait for dry roads and meet a dug-in enemy. A cloudy week is when to march unseen.

It must be seen: rain, puddled tracks, snow cover, breath, columns stuck in the same places the rule slows.

*Now:* The battle has Weather: dawn, dusk, sight, mist, wind, flying or not, fixed for 1 September 1939 at Mokra. The campaign knows night but no weather. The economy has a railWeather curve.

**Air support that belongs to an army** (high, large, area campaign). This part is the air war as the army sees it; the bomber war against factories is separate.

Units: the real Gruppen of about 30 aircraft at real airfields, with serviceable machines, crews and range. Orders:
- An air corps supports an army: every day it offers a number of sorties. The army spends them on targets on the map or hands them to a division.
- Targets: a position before H-hour, enemy batteries, a road, a bridge, a railway junction, or 'on call' over an armoured spearhead.
- Fighters: patrol over an area by hours of the day. 40 fighters cannot cover dawn to dusk.
- Fields move forward by lorry, two days without flying, and need fuel from the same columns as the tanks.

Delay is the honest limit: hours from request to bombs, about 45 minutes where a liaison officer with radio rides with the division. Germany has few of them, so assigning them is a choice.

In the field: aircraft arrive as Strike with a real unit, flak batteries fire, bombs fall where they fall, also on our own men who have moved too fast. On the road, attacks on columns cost lorries and hours. During the Bzura the Luftwaffe was taken from strategic tasks to stop the Poles; that should be a choice the player can meet.

No superiority number: show who flew over the area by day and what was lost.

*Now:* air.cpp assigns 34 invented wing groups to 128 km zones each morning; support adds up to 45 per cent to attacks. oob now has 663 air units with bases (373 German dive bombers, 1,177 bombers, 802 single-engined fighters, 545 transports) that nothing reads. In the battle, Strike drops Ju 87 bombs at fixed times.

**Division organisation and refit** (high, large, area nation). An organisation office instead of a free grid. The player works with whole battalions and with real tables:
- For each arm there are tables with a date, such as infantry of the 1st and 3rd wave, Panzer division 1939, 1940 and 1941. The player writes at most one or two current tables per arm from battalions that exist: rifle, motorcycle, tank, artillery, anti-tank, engineer.
- Changes are proposals with a bill: men, lorries, guns, officers, weeks out of the line, and which divisions. A division changes only when withdrawn to a training area, on a train that can be seen. It returns shaken together again, not finished at once.
- Moving battalions keeps their history: a third rifle regiment taken from a motorised division joins another.
- A division may be split into battle groups for an operation: mixed tanks, riflemen, guns under one commander. This costs a few hours and is changed in the field, often.

Everything unfolds to companies, so the effect is found by fighting. A Panzer division with more riflemen can hold what it takes; one with many tanks and few men cannot clear a wood. No soft-attack sum anywhere. The office shows results from the player's own battles: 'took 3 of 11 defended woods'.

Limits against the perfect template: lorries, trained officers and time. Other nations change tables on historical dates.

*Now:* Fixed establishments: 121 division types, company layouts for 39 of them. The economy has Formation, raise, disband and refit, depots and types.tsv; units_later.tsv brings 88 later German formations on their dates.

**Experience, training and lessons instead of doctrine trees** (high, medium, area nation). Two layers.

(1) People. A company's experience is the average of its men and rises with days in contact, fast at first. Replacements pull it down by arithmetic. Officers are counted apart: with half gone, orders take longer and stalled attacks do not start again. This makes 'one more day' expensive and gives a reason to relieve a division at 70 per cent.

(2) Skills of a division, on or off in degrees, each a change in the battle's rules and not a percentage: attack by night, infantry with tanks, assault of bunkers, river crossing, defence in depth, movement in woods or snow, quick orders by radio. Each needs weeks at a training area, with fuel and shells from the economy, or is learnt slowly by doing. A division can keep about four fresh.

The army's doctrine is what most of its divisions can do, spread by a training programme with instructors taken from the front. After each campaign the staff presents lessons from our own battles: 'tanks attacked without infantry in 14 of 20 cases, losses double'. The player picks two for the winter. Germany did run an intensive training programme after Poland.

Other nations learn on a schedule tied to their real battles. National skill figures shrink to officer density and training. A unit history, plain and without bonuses, records dates, places and losses.

*Now:* Company::experience and Unit::experience around 500, shaping aim, cohesion loss and thresholds; one invented skill per nation (Germany +20, Soviet Union -25). Neither changes through fighting.

**Commanders as people** (high, medium, area oob). Character steers the staff that already plans; no attack bonus. Four plain dials, from documented behaviour with a source, otherwise average:
- Risk: lowers or raises the odds at which he attacks and how long he holds.
- Pace: hours between look, decision and order.
- Obedience: whether he goes beyond an order when the road is open, or asks.
- Craft: which kinds of plan he draws up well, such as armour, defence, siege or mountains.

The player feels it when an order comes back with an answer: 'Guderian: reaches the river today, asks to cross', yes or no, and with some men it happens anyway. A bold commander opens gaps, a slow one never loses a corps.

Decisions: appoint, relieve, promote. Relief costs days of confusion and the good will of his staff; a promoted man leaves a hole below. Where he is matters: a commander at the front shortens orders for one division and lengthens them for the rest, and can be killed or taken.

Reputation is only the record: battles, ground, losses, shown on his sheet. No levels, no trait choices, no abilities on a timer.

The sheet also states plainly what a historical commander was responsible for, where documented. No SS insignia. Soviet names after the purge need work by oob first.

*Now:* Hq::commander is a name on a card. units.tsv names commanders for 125 of 128 German formations, 71 of 77 Polish, 68 of 95 French, 8 of 168 Soviet. Division commanders are not loaded into the game. Staffs already have weights for bold or careful plans.

**Losses, repair and relief** (high, small, area campaign). Give each division a short morning report in plain numbers: rifle strength of 81 companies' worth in battalions fit to attack, tanks ready, in the workshop and gone, guns, days of ammunition, officers lost. This is what a commander steered by.

Decisions:
- Relief in the line: a night's work, the new division starts with weak knowledge of the ground.
- Rest behind the front: tired men recover in 2 to 4 days; a torn division needs weeks and replacements by train.
- Merge weak battalions, to have two that can fight and one cadre that trains. Quick, but painful to undo.
- Workshops: stop for two days and get a third to half of the tanks back, or drive on with what runs. They stand in a real place and are lost if overrun, which the campaign already does.
- Hold the field tonight to recover the wrecks. The battle already leaves hulks where they were hit, so an attack across them has a use of its own.

Replacements come from the division's own depot battalion and lower its experience. Wounded return after months. The dead stay on the ground where they fell for some days, seen but never celebrated.

Cheap to build because the numbers are there. It turns losses into the main brake on an offensive, as they were.

*Now:* Good parts exist: broken and wrecked tanks, a workshop rate, whoever holds the field keeps the wrecks, cohesion against men, Economy::refit, replacements by day. The campaign gives men per day at a flat rate per nation.

**Models and refits at company level** (medium, medium, area nation). No designer. The choice is which real model goes where:
- Production chooses among historical models and refits by their dates, with the four-month change of floor the economy already charges. Refits are concrete: more plate on Panzer III and IV, the 5 cm gun, a radio in every tank.
- Issue: new machines come as a trainload. The player gives them to one division, spreads them as platoons, or keeps them for training. A battalion with two models needs both kinds of spares, so repairs take longer.
- The company holds counts by model in its vehicles, and the battle and the picture use them. One sees four long-barrelled tanks among eighteen.
- Reliability is kilometres to breakdown. A 200 km march leaves machines on the road for the workshops, and railway transport saves them.
- Captured and Czech tanks are models with no new spares.

Feedback goes to the player as reports from our own battles: '37 mm shells do not pierce this tank at 500 m'. That is when a gun programme becomes a decision. First step: the Panzer III, 35(t) and 38(t) companies and the Soviet and French tanks already listed as proposed in company_types.tsv.

*Now:* The battle already compares plate and penetration by model and range, better than armour against piercing averages. nation/designs.tsv has real models with date, price and metals, and shops can shift floor. Companies still have fixed vehicles: 13 of the 18 types have none or one kind, and no Panzer III is in the battle.

**Airborne troops** (medium, medium, area campaign). Build for April 1940, not now. The unit is a battalion of about 600 on a chosen field, since operations of 1940 were many small drops at bridges and airfields.
- The limit is lift: a Ju 52 carries about 12 parachutists or a small gun. The day's plan is waves: what comes first, and which field is taken so that the 22nd Division can land. Losses of aircraft on the first day decide the second.
- Jump in the company battle: men come down spread over about a kilometre by wind and flak, weapons in containers. The first half hour is spent collecting. They have ammunition for about two days and no heavy weapons.
- The payoff is a thing on the map: a bridge whole for the Panzers, an airfield, a fort roof.
- Defence is real too: any guard company within reach fights, so the AI must post guards on bridges and fields once airborne troops are known, and that takes men from the front.
- The same transports carry fuel to a pocket or spearhead: some 2 tonnes each a day. Every drop is paid with supply flights not flown.

Lost instructors and aircraft return over many months in the economy. Soviet and Allied airborne troops use the same rules later. No special-forces tree.

*Now:* Nothing. air_units.tsv lists 545 German transport aircraft in 14 units.

**The sea: control, transport and landings** (medium, very large, area campaign). The land war's view of the sea first, in the order it is needed.

1. Ports and shipping: ports with tonnes a day and damage; shipping space in tonnes as a stock; troop convoys that take days and can be sunk. Baltic ore stops by ice.

2. Sea areas of about 100 to 200 km. Fleets are squadrons with real ships by name, but the orders go to the squadron: patrol, escort, block, support a landing, stay in port. What decides is who finds whom, by weather, night and aircraft, and then a short fight with hits by class of ship and range. No single-ship steering, no designer.

3. Landing as an operation with a plan sheet: ports of loading, waves, beaches or quays, first-day ships, later supply. Norway 1940 is small groups on warships into harbours, which is close to what we have: battalions, bridges and guns. The company battle needs boats, shore batteries and ships' guns as fire support.

4. The Channel as a question the player may ask: his staff answers with the real numbers of barges, tides and destroyers. Allowed, very hard.

5. U-boats against tonnage as a monthly affair of the economy.

Build 1 and part of 3 for April 1940. The rest follows with the long war.

*Now:* No navy. moves.tsv brings the British by date. The economy builds U-boats and warships and imports ore from Narvik and Luleå. OOB for navies is being collected.

**Security of the rear, and partisans** (medium, medium, area campaign). Only the military side is played, and it is about roads and railways.
- Behind each army lies a rear area. Its lines, bridges and depots need guards: a security battalion covers about 60 km of line. Too few, and breaks grow. The player sees the line, the guards and the trains that did not arrive.
- Early: scattered soldiers of broken divisions (the campaign branch already counts them). Combing woods takes front troops for days and brings prisoners.
- From 1941: partisans in large woods and marshes, supplied by air, striking lines before offensives. They appear by terrain, scattered troops, Soviet orders and the calendar.

Decisions: how many battalions leave the front, which line to guard, speed or safety of traffic (slow trains, patrols, blockhouses).

Firm limits, following design.md section 8: German policy towards civilians is not in the player's hands and is never offered as a tool. No law slider, no reprisal button, no gain from terror. The diary states what security troops, police and SS did there, dated and sourced, including that much so-called anti-partisan warfare was murder of civilians and Jews. The rules treat occupation as it was: it drove people to resist, and nothing the player does with violence lowers it.

Resistance in France, Yugoslavia and Poland uses the same map logic later. Fighting it is resolved by the campaign, with no scenario to play such actions.

*Now:* Land changes hands behind the army; garrisons() raises city troops when an enemy comes near. The economy counts railways and has a garrison division type. Reports state the crimes with sources and no rule reads them.

### The nation and the world

**One war, one economy** (essential, large, area campaign). One Economy owned by Campaign, stepped once a day at 06:00 inside step(), saved and hashed with it. (1) Give Economy::Formation the id of the campaign Unit, so that a division is one thing in both. (2) Each night build Demand from what happened: men and vehicles lost or broken by model, shells by class from hours in action (an attack, a defence, a quiet day), petrol from kilometres marched by motorised units and tanks, aviation spirit from sorties. A company battle returned through Campaign::close books its real rounds and wrecks. (3) Split Unit::supply into ammunition (heavy and light), fuel and food. A division short of shells still defends but cannot prepare an attack. One without petrol stands still but still fires. (4) Supply arrives at the railhead, not in the unit, so the last stretch is the campaign's road haul. (5) Other nations draw on Schedule::on(nation, day, share of industry held). (6) Capturing a depot or region calls seize() and hold(). (7) Company battles start with the ammunition and vehicles the division really has. Visible: the unit card says 'heavy shells for 3 days, petrol for 60 km'; empty tank columns stand on the road. Tests: with history's orders the autumn of 1939 stays within the bands of history.tsv; doubling Poland's losses on Germany must show in the divisions of May 1940; same hash on 1 and 6 threads. Fix REVIEW-nation 0, 5, 6 and 13 first, since they corrupt this link.

*Now:* nation::Economy has the seam ready (Demand in, Supply out, refit(), lose(), seize(), hold(), route()), but nothing in src/campaign calls it. The economy layer steps its own copy with Replay, that is, history's losses. Campaign units have one 'supply' number and replacements at a fixed daily rate (90 men for Germany in data/campaign/nations.tsv). data/nation/nations.tsv (other powers' arrivals) is not used by the campaign either.

**Choices that bite: the quarter's allotment** (essential, medium, area nation). Two steps. FIRST make it bite, by the fixes already written in REVIEW-nation 28 to 36: civilian floor keeps machines and army stores alive; a branch can take in only 6 to 8 % of its floor a month; civilian petrol moves the harvest and local haulage; steel really binds; a division without arms is not ready; shells asked for and not sent are printed. Add one test per hole: no single dial may beat the plain run on every weapon. SECOND change what the player handles. Once a quarter comes the steel conference, one sheet: the army, air force, navy, railway, exports, building and civilians each state what they ask, what they got, and in one line what they will not be able to do with less ('without 80,000 t the railway loses 900 wagons a month'). The requests always add up to more than there is. The player cuts them, or names ONE programme as urgent (ammunition, tanks, aircraft, U-boats, railway). An urgent programme fills up first and moves floor faster, and all others slip; a second urgent programme halves the effect of both, which is what happened with Germany's competing priority classes [check]. The old dial pages stay behind 'details' for those who want them, and the staff keeps them consistent with the allotment. Visible: shell-poor winter of 1939, wagons missing at the front in 1940, the air force's fuel.

*Now:* Better matter underneath: steel over ten uses, floor that takes four months to move, models with learning, a forecast at 6 and 12 months that names the tightest limit. But the sheet has 12 pages of sliders with 'per mille' behind them, and free wins exist: no civilian output gives +43 % tanks for about 13 % slack at worst; no civilian petrol ends the fuel shortage; one branch can swallow the industry (5,600 tanks a month in December 1940); no exports leaves tank output unchanged (I re-ran it: 301 against 300 in December 1940, though ore was at zero).

**The desk: decisions as papers** (essential, medium, area ui). One mechanism for every nation decision. A Paper has: arrival day, sender (Army High Command, armaments office, Foreign Office, an ally), place on the map, two to four answers, for each answer its cost in steel, men, weeks or divisions and a forecast from project(), a deadline in days, and a default that the sender states ('without an answer by 12 March the army goes on with the present plan'). Data in data/nation/papers.tsv plus conditions as named predicates evaluated in code, never by searching English text. Papers arrive at 06:00 and 18:00 game time in a tray on the clock bar. Clicking one shows the place on the map. Rules for time: papers never interrupt when view and speed say the player is fighting a battle, except a new war, a deadline that ends today, or a place he marked; deadlines run on game time alone, so results do not depend on where the camera was. The player may hand a kind of paper to his staff ('allotments under 5 %: decide yourself'). At most six papers a month, tested by a count in an unattended run. Write no paper whose answers do not differ in a number the player can later see. Never a paper about persecution, prisoners' treatment or forced labour.

*Now:* The clock can slow or stop for events the player selected, and the economy sheet already has the look of typed paper with 'Sign the plan'. There is no queue of decisions, no deadline, no default, and the campaign tells the player little (REVIEW-campaign 24).

**Directives: the next campaign instead of a focus tree** (essential, large, area campaign). A directive is a real order with preparations drawn on the map. The player opens 'Directives' and names: the enemy or area (Norway and Denmark; the West; Britain; the Balkans; the Mediterranean; the Soviet Union; or 'stand and rearm'), armies and their axes, the earliest day, and the main effort. The staff answers with what it needs and what is missing: divisions refitted, shells for so many days (Poland used much of the stock), bridging, rail loads, aircraft, weather. Each preparation runs in days on the map: divisions entrain, dumps fill at railheads, railway troops and airfields are built. Attacking early is allowed and costs what is not ready. Weather by season gives good weeks and bad ones; putting off costs less than going unready but gives the enemy time (France and Britain grow on their schedule). The more divisions stand at a border, the likelier the neighbour's report sees them and mobilises, so secrecy has a price. At most two directives in preparation, because the general staff is one body: that limit replaces 'one focus at a time' with a reason. Opening a war is the last signature; the paper lists who will join the enemy as our Foreign Office believes, which may be wrong. Not attacking is allowed, as design section 12 proposes. The first content is October 1939 to May 1940: go west in November as Hitler wanted, or wait; Norway for the ore or not; where the main effort lies. Measure: May 1940 differs visibly between two such winters.

*Now:* timeline.tsv marks Germany's own attacks as 'player's choice' (Norway 9 April 1940, West 10 May 1940, Balkans 6 April 1941, Soviet Union 22 June 1941), and code makes sure they never happen by themselves. No call lets the player make them happen. Army stances come fixed from plans.tsv.

**Neighbours with aims of their own** (essential, very large, area campaign). Keep the history, make it think. Each power has two or three written aims and a monthly judgement made of things that exist in the simulation. Aims for the start: Soviet Union: take what the pact gives, delay war with Germany, regain Bessarabia. Britain: keep France in, starve Germany of ore, hold the seas. France: hold the east, open a front elsewhere. Italy: gain at France's cost when it is safe. Romania: keep its land and stay out. Sweden, Turkey, Spain, Belgium: stay out. The judgement has four numbers, all shown to us in debug and to the player only as the Foreign Office's view: Fear (strength within reach against its own, from its own reports), Need (food, oil, arms and who supplies them), Chance (is the rival busy or losing), Debt (promises made and broken). Every timeline row becomes: earliest day, a predicate list (atWar, holdsCity, armyShare, landLost, divisionsAtBorder, tradeOpen, treaty), a chance per month that rises after the historical day, and an action. Implement the missing actions of timeline_actions.tsv: peace, armistice, capitulate, annex, gain, cede, bases, transit, ally, leave. With history's play all rows must fall within some days of their date in 90 of 100 runs; with a stalled western attack Italy must stay out in most. Pact with the Soviets: when their army enters, German troops east of the line are told to go back. Obeying costs ground; refusing costs trade at once and brings the Soviet judgement nearer to war. Give the major powers army intentions for later years, not only September 1939, so the Winter War and the French advance into Belgium happen by the same rules.

*Now:* 108 lines of timeline with condition and fallback in English. Campaign::meets() searches the text for country names and words like 'at war'; what it cannot judge it takes as true. Only war, mobilise and enter have effect. In the runs reviewed, Lwow and Brzesc taken by Germany stay German without any Soviet reaction.

**The occupied lands and the truth** (essential, medium, area nation). THE RECORD. Extend facts.tsv: month, place (longitude, latitude), text, source, condition (Germany holds the place; at war with X), and whether it is a figure of history or of this war. Add from September 1939: the bombing of towns, the shootings by Einsatzgruppen, Selbstschutz and army units, the killing of Poland's educated classes, the expulsions, the murder of patients, the ghettos, and also the Soviet deportations and Katyn. Accounts of the number murdered in Poland by the end of 1939 differ: about 65,000 in one; for Pomerania alone 36,000 to 42,000. Take the figure from the Polish institute's work, not an encyclopaedia, and give the spread. Say plainly that the dead of the Holocaust are about six million. Show them in the monthly report and as quiet marks on the map at the place, reachable by zooming in, without figures acting them out. No order touches them; no text praises or excuses. If the player asks, one page says why the game has no such orders. THE COST OF HOLDING LAND. Lines, bridges and depots behind the front need security troops and railway troops: partisans grow with the calendar, distance from garrisons, woods and marsh, never reduced by harsher rule, and are drawn as cut track and lost trains. The only lever is how many divisions guard, or a shorter line. No occupation law, no exploitation setting. NEEDS THE USER'S DECISION, labour when history changes: proposal: the number may only ever fall below history's, when the countries people were taken from are not held; the report then says so. Because such a war also calls up fewer Germans, a paired test must show that attacking a country never leaves Germany with more hands at work overall. If that test fails, keep the calendar figure and print beside it that it is history's.

*Now:* The right base: foreign labour follows the calendar, no key sets it, a test guards that, and the report states facts with sources. Faults: facts.tsv is a calendar without conditions; it says nothing of the shootings in Poland from September 1939; its first killings are July 1941; the only death toll for the Holocaust is 1.1 million (REVIEW-nation 14); some lines go beyond their source (24, 25). In a war that leaves history the report would state events that did not happen in it.

**Raising, training and refitting divisions** (essential, large, area nation). No free designer: ESTABLISHMENTS. For each kind of division there are two to four real ones by date (infantry of the 1st, 3rd and 7th wave; Panzer division of 1939 with two regiments, of 1941 with one; light division). Each is a list of companies from company_layout.tsv, so what is chosen is what stands in the field. Decisions, each on the division's card or by dragging a group into a 'refit' area on the map: (1) Raise a wave: men by birth year, weapons from depots, weeks in a named training ground where its companies can be seen at exercise. (2) Refit: pull a division out for 3 to 10 weeks; it is gone from the front, stands near a railway, and comes back with new vehicles and full companies. (3) Convert: the four light divisions to Panzer divisions from October 1939, as in the timeline. (4) Take cadres: a new wave trains faster if veteran divisions give 5 % of their men, and those divisions lose experience at once. (5) Send early, at a stated loss of quality. (6) Fill up old divisions first or raise new ones: the standing question of the long war. In battle: untrained companies are slower to react, spot worse, lose cohesion faster; missing weapons are missing from the company's groups. Replacements bring numbers and thin out experience. The Replay's fifth-wave bug (REVIEW-nation 3) goes away because waves become named units with one id.

*Now:* Economy::Formation has forming, field, refit, training days and quality; 14 types, raised by a number on the first of the month. data/oob/units_later.tsv has 88 German divisions with names and dates of their own. Campaign::Unit has experience 0 to 1000. company_layout.tsv and company_types.tsv describe divisions by company, in history's shape. The two lists of new divisions are not linked.

**Weapons that answer the enemy** (high, large, area nation). One table of models used by both sides, economy and battle: each designs.tsv row names its vehicle or weapon with plate by face, gun, speed, crew and radio. Then REQUIREMENTS instead of modules and instead of a tech tree. Six offices exist: tanks and guns, aircraft, ships, ammunition, signals, engines and fuel. Each can carry two projects. A project is a requirement paper with two or three real alternatives, their weeks to trials and series, weight, price and risk. Examples: Panzer III with the 3.7 cm gun in series now, or 5 cm later; the short or the long 5 cm; more 38(t) from the Skoda and CKD works or their floor for something heavier; assault guns, cheap and without a turret; the heavy anti-tank gun with or without a tractor; Ju 88 as fast bomber or loaded with dive brakes [check]. Date and price vary a little by seed. Pushing a project ahead shortens it by up to a quarter and gives early faults: more breakdowns in the first 200 pieces, seen as vehicles with open hatches at the roadside. BATTLE FEEDS IT: hits that do not pierce are counted by gun and target. When a division reports 'our 3.7 cm does nothing against this' (Char B in 1940, T-34 in 1941), the requirement paper comes months sooner than by calendar, and a captured wreck on ground we hold helps. Field answers cost nothing in industry: use the 8.8 cm flak, let engineers and guns lie in wait. Germany's enemies get the same treatment by calendar with a nudge from losses. Refit of old hulls (long gun into Panzer IV) is a choice of its own: works time against new pieces. First step, small and at once: Panzer III, 35(t), 38(t) and the infantry guns in the battle, linked by id.

*Now:* designs.tsv: 51 models with date, price, metals and learning, German only. The battle has real plate and penetration, but only Panzer I, II and IV, Panzer command tank and Polish vehicles exist in src/sim/data.cpp. Nothing links a Design to a sim::Vehicle or Weapon, and no model's date can change.

**Trade that can be cut and must be paid** (high, medium, area nation). Give each route a path on the map (port, rail line, river) with trains, ore ships and Danube barges drawn when near, and a card: what it brings, what it costs, how many weeks the works can do without it. A route stops when its path is held or fought over, frozen, mined, or its owner refuses. Narvik open all winter, Lulea frozen about December to April: so the Norway directive has a reason in tonnes. PAYMENT by partner, as an account in goods: Sweden wants coal and steel; Romania wants arms (oil-for-arms pact, May 1940); the Soviet Union wants machine tools, coal, guns and the cruiser Luetzow. The Soviet account follows history: 650 million Reichsmark promised in February 1940; grain and oil halted for a time in spring 1940 and again briefly in August, when by 11 August it had sent goods for 190 million against 90 from Germany. The player's choice is what to pay with: machine tools (less new floor in 8 months), guns (fewer batteries), coal by rail (wagons), or fall behind and risk a stop. Copper and rubber have no good answer: substitutes at more work per piece, or fewer lorries, which shows as horse columns in new divisions. When war with a supplier is planned, stockpiling first is visible to him. Fix the two ore figures in REVIEW-nation 18 and 19 first. No market screen, no price speculation, no gold.

*Now:* 26 routes with monthly amounts, ice at Lulea, and shares that fail when steel is not exported. Real and sourced. But a route is a line in a table: open or shut by a dated event. Payment is one steel-export share for all of Europe. Neither the route nor the ship can be seen, and stopping exports hurts tanks by about 1 %.

**Industry stands somewhere** (high, medium, area map). data/nation/works.tsv: 80 to 120 real works with position, kind, region share and source: the Ruhr steelworks, Leuna, Poelitz, Ploesti, the ball-bearing works of Schweinfurt, Wittkowitz, Krivoi Rog, and Poland's works at Stalowa Wola, Starachowice and Radom. A region's capacity is the sum of its works. On the map: from high up a small sign sized by share; near, a drawn works with chimneys that smoke in step with output and ore trains going in. The held share of a region is worked out from who holds its squares, so hold() is no longer set by date. Decisions: (1) flak brigades and fighters: which ten places are covered, since guns at Leuna are guns not in the field; (2) repair gangs: which works first, with weeks shown; (3) dispersal of aircraft works: 15 % less output for months, half the damage later; (4) for the attacker's commanders: take a works town by going round it, so that it is found whole, or fight through it. Damage in a company battle fought in a works town counts. Enemies' bombers choose targets by the same table. For other countries' works, taking them removes their arrivals. What Germany gains from captured works is stated for what it is, with whose labour, and comes slowly and badly, since most ran far below capacity; it is not advertised as a prize.

*Now:* regions.tsv has 13 regions with shares of mines, steelworks, synthetic oil and so on, held and working; hold() and bomb() exist; the map is real to the field. No plant has a position. The replay bombs shops by date.

**What we know and how we know it** (high, medium, area campaign). Fix the leaks first. Then give each report a source and an age that the player can read on the counter: 'aircraft, 6 hours', 'prisoners, yesterday', 'radio, probably', 'attache, September'. Four means, each scarce: (1) long-range photographic aircraft: few, assigned to a strip of country, forbidden over neutrals unless the player accepts being noticed; (2) radio intercept companies at army level: hear headquarters that move or fight, not silent ones; (3) prisoners and captured papers, from company battles: an order to a company to bring back prisoners the night before an attack; (4) attaches and agents for peacetime strength at borders, slow and often wrong. HIDING is the other half: radio silence, night moves by rail, a mock army group. A directive has a line 'mislead', which costs a few divisions, radios and trains, and raises the enemy's belief in the wrong sector: this is how the Ardennes can work or fail. Ciphers: the enemy reads some of our traffic from 1940 on. The player is never told; he sees convoys missed and attacks met. No score, no screen, one line in the closing account. No named agents, no missions, no coups.

*Now:* A better base than HoI's: every nation has its own reports, guesses that grow old, reconnaissance wings, and armies that plan on beliefs. But the player gets leaks (REVIEW-campaign 0 to 2: exact Polish strengths before war is declared, live data in old counters) and no hand on the sources.

**Men: front, factory or farm** (high, medium, area nation). Repair REVIEW-nation 32, 34 and 36, so that hands bind in arms works from about 1941 and age matters (nobody under 17; men over 40 go to guard and supply units). Then replace six dials by four standing questions, each a paper that returns when its state changes: (1) Which birth years next: the 18-year-olds early, or fathers from the mines, with the number of men and the tonnes of coal it costs. (2) How many skilled men are protected: the army's demand against the works' demand, plant by plant for the six biggest. (3) Leave for the harvest or for the works between campaigns: after France 300,000 men can go home for four months [check the figure]; they bring output in and cannot be at the front if war comes sooner. (4) German women's work, hours, and civilian comfort: what the regime feared to ask of its own people, with its price in mood and slack. Rations here mean German rations and depend on harvest and imports in the model. Food taken from occupied countries is never a dial; the report says what was taken and who starved. Visible: ages on a company's card, reserve divisions of older men with fewer weapons, casualty lists by home district. Foreign workers appear in the count and never among the answers.

*Now:* Six groups of workers, men and women, men by birth year, call-ups per service, protected skilled men, hospital, training. Faults found in review: the birth-year limit has no effect and lets boys of 12 be called up in 1939; moving workers into arms works buys nothing; calling up nobody pays.

**The Soviet and Western war machines** (high, large, area nation). A small economy per major power on the same works map, not a copy of Germany's: six flows (men, steel, tanks, guns with shells, aircraft, oil) from works and districts with positions, run by a planned schedule. Measured: Germany's far bigger model takes about 0.14 s for the whole war, so four small ones cost nothing. Soviet Union: districts give rifle divisions by calendar and by land still held; from June 1941 works are moved east: each has a week in which it is on rails and makes nothing, and a week when it starts again beyond the Volga, so reaching Kharkov or Zaporozhe before that week matters. The officer corps after the purges sets command delay and training, better year by year. Britain: imports by sea against sinkings and escorts, dockyards against bombers, empire troops by date, American deliveries by date and by route (Murmansk, Persia). France: tanks and aircraft that exist but are not with units, and call-ups against works in winter 1939. The player sees only what his intelligence says, usually too low for the Soviets, as in 1941. Test: with history's front line, arrivals stay within 15 % of sourced yearly figures.

*Now:* nations.tsv: 81 or so lines of monthly rates and dated divisions for five or six powers, many marked 'ours', scaled by the share of land held. British tanks and guns, and all shells and men of others, are our estimates.

**Partners and envoys** (medium, medium, area campaign). Not an opinion score: DEALS with something on both sides, made through the desk. An offer has what we give (guns by number, coal, a stretch of border, German divisions, training staff) and what we ask (oil, passage, troops, staying neutral, an attack by a date). The other side's judgement (Fear, Need, Chance, Debt) answers in days, with a reason in words. About a dozen cases, not a general system: Slovakia; Romania's oil and army; Hungary's and Romania's quarrel over Transylvania, where giving to one costs the other; Finland's passage and nickel; Italy's requests for coal and guns, and its habit of starting wars unasked; Bulgaria's passage; Sweden's transit; Turkey; Spain, whose price is too high; the Soviet pact. Allied corps take a sector or a task from a German army, but keep their own weapons, speed and willingness. The player can give them anti-tank guns that his own divisions then lack: this shows on the Don. Broken promises are remembered as Debt. Deportation demands on allies were part of this history: they belong in the record, never in a deal. No faction screen, no invitations, no generic 'improve relations'.

*Now:* Slovak divisions fight beside Germany; friends may cross each other's land. No way to ask or give anything. The timeline knows when Italy, Hungary, Romania, Finland and Bulgaria come in.

**Armistice, terms and how it ends** (medium, medium, area campaign). Peace is an offer made while armies stand, not a shop afterwards. When a government's own judgement says it cannot go on (army broken, capital lost, no ally coming), it asks. The victor's paper has three real offers for that country. France 1940: occupy north and coast and leave a government and its fleet; occupy everything, which needs about 12 more divisions, and the government with fleet and colonies fights on from Africa; or refuse and go on. Each states divisions to hold it, ports gained, what the fleet does. Governments in exile keep ships, gold and men, and their divisions come back by date. Implement cede, border, capitulate and annex once as functions on Campaign::owner, with a clean border line, and settle stray squares. Britain does not make peace because France fell: its judgement needs invasion, starvation at sea, or no hope of an ally, and can hardly get there. ENDINGS: Germany beaten and occupied, which is the usual one and must be playable to the last day; a separate peace; a cease-fire of exhaustion. Victory is not celebrated. The last page is an account: the war's course on the map, the player's choices beside history's, the dead of every nation, soldiers and civilians, and the murdered, by country and with sources. Germany's defeat ends the crimes earlier or later; the page gives the dates and does not make a score of them.

*Now:* A nation can fall (no army left) and its squares stay as they are; Poland keeps about 45 squares, and land goes to neighbours oddly (REVIEW-campaign 16, 22). No peace, no terms, no end of the game.

**Great projects, few and late** (low, small, area nation). Build last, and only if the design offices work well. At most eight projects in the whole war, each a hole in something else: more hydrogenation works (18 months and a mountain of steel, fuel in 1941 instead of 1942); radar chain and night fighters; the new U-boat type; jet engines, whose metals are the real limit; proximity to series for the long-range rocket, which costs as much as thousands of fighters [check] and brings no military result, and was built by prisoners who died in thousands, which the paper must say because it is part of what the thing was. No atomic bomb for Germany, no giant tanks, no raids minigame.

*Now:* Me 262 and Tiger II are dated rows. Nothing else.

