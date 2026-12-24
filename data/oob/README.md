# Orders of battle, September 1939

Who stood where on 1 September 1939, across Europe, with a source and a confidence for every row. The text files here are
the truth: edit them by hand, then run the check. Nothing generates them.

    tools/dev/run python3 tools/oob/check.py --png shots/oob.png [--at LON LAT WIDTH_KM] [--nation NAME] [--day 1940-05-10]

It returns 0 when all is well, compares the totals with published ones, and draws every unit on the 1939 map (filled:
ready on 1 September; outline: later).

## Files

| File | Holds |
|---|---|
| `units.tsv` | Every formation, 1,085 rows. Columns in `docs/areas.md` |
| `unit_names.tsv` | For each unit: its name in its own language, the place its position stands for, what is special |
| `units_later.tsv` | Formations raised after 1 September 1939, to 22 June 1941, with the date they are ready; 500 rows. Same columns; a parent where one is known |
| `unit_changes.tsv` | What became of formations by then: renamed, converted, divided, sent home, disbanded, with the date; 229 rows. Its head explains the words |
| `rebuilt.tsv` | Units of June 1940 that history formed or cut down only because others had been destroyed: what must have happened first |
| `units_1939-11-30.tsv` | Finland and the four Soviet armies on its border, the first day of the Winter War |
| `units_1940-04-09.tsv` | Norway and Denmark, before dawn |
| `ships_1940-04-09.tsv` | The ships of those landings, group by group, with where they were that morning and what became of them |
| `ships.tsv` | Every warship of destroyer size and up in service on 1 September 1939 or commissioned by the end of 1941: base, state that day, dates of launch, commissioning and loss; about 870 rows |
| `submarine_flotillas.tsv` | Submarines by flotilla: base, commander, number and classes of boats |
| `submarines.tsv` | The boats themselves, with the same dates |
| `small_craft.tsv`, `small_craft_classes.tsv` | Torpedo boats, minesweepers, motor torpedo boats, sloops, gunboats, river monitors, trawlers and tenders on 1 September 1939, by flotilla and station; what the classes carry. See "The sea" |
| `ships_1936-01-01.tsv` | Warships of destroyer size and up and submarines on 1 January 1936, with those that were gone by 1939 |
| `merchant_fleets.tsv`, `sea_routes.tsv`, `sea_losses.tsv` | Merchant ships by flag in 1937, 1938 and 1939; the main routes with cargo and ships a month; losses at sea month by month to December 1941 |
| `units_1940-05-10.tsv` | The west before dawn, with every German division wherever it was |
| `air_units_1940-05-10.tsv`, `air_units_1940-04-09.tsv` | The air forces of those two days, group by group with base, commander, aircraft on hand and the army each worked for; columns as in `air_units.tsv` |
| `tanks_1940-05-10.tsv` | Tanks by model in every division and tank battalion of 10 May 1940 |
| `measure.tsv` | What the war was on its great days: divisions, men, guns, tanks, aircraft, and what each campaign had cost by its end, with the span in the literature. For holding the campaign against, never a target it steers to |
| `moves.tsv` | Where the French divisions went in September 1939. The arrivals of the British Expeditionary Force are history to compare with: nobody comes by them, src/campaign/allies.cpp decides |
| `corps_troops.tsv` | Troops of corps, armies and army groups that belong to no division: heavy artillery, tank and machine gun battalions, armoured trains. Germany, Poland, the Soviet fronts, France, Britain, Italy, Spain; 401 rows |
| `corps_troop_types.tsv` | What each kind of them holds: men, transport, guns, tanks |
| `air_units.tsv` | Air forces of Germany, Poland, Slovakia, the Soviet Union, France, Britain, Italy and Spain: unit, base, aircraft, strength, serviceable |
| `air_moves.tsv` | British squadrons that went to France in September 1939 |
| `division_types.tsv` | Establishments. Columns in `docs/areas.md` |
| `company_layout.tsv` | Which companies a division type has: `type company_type count role source` |
| `company_types.tsv` | Those companies: `in game` (in `src/sim/data.cpp`) or `proposed`, with men, weapons and vehicles for the battle; then what they had on paper: `establishment`, `horses`, `vehicles_all`, `motorcycles`, `equipment` by name, native name and source |
| `weapons.tsv` | What the battle knows of each weapon: range, effect on men, hits, plate pierced, ammunition; what is sourced and what invented is said in `basis` |
| `vehicles.tsv` | Tanks and cars for the battle: plate, speed, crew, weapons |
| `structure.tsv` | What each division type consists of, as a tree: `owner part_kind part count role note source confidence` |
| `formations.tsv` | The regiments and battalions in that tree, as patterns with English and native names |
| `support_units.tsv` | Staffs, signals, supply columns, workshops, medical units: men, horses, vehicles, weapons |
| `equipment.tsv` | Weapons, tanks and cars by name, with the kind and design the economy knows them by and the name the battle uses |
| `battles.tsv` | The battles of September 1939 by day and side: who fought, who held what at dusk, what it cost; 220 rows on 55 battles |
| `positions.tsv` | Where the regiments, and some battalions, stood in Poland on 1 September 1939 at 04:45; 290 rows for 131 units |
| `positions_forts.tsv` | Poland's works of concrete on that day: how many were planned, finished, begun, and dummies; 78 rows |
| `corps_troop_types.tsv`, `corps_troop_types_1940.tsv`: column `companies` | What a battalion or regiment of corps troops is made of in the battle: names of `company_types.tsv` with their number, separated by semicolons. The names of vehicles are those of `vehicles.tsv` everywhere |
| `sectors_1939-09.tsv` | Who held which piece of the west in September 1939, from the sea to Basle: the Maginot line by sub-sectors with the fortress regiment of each, the Westwall by divisions and frontier commands, with the two ends of each piece, since when and until when. The straight line between the ends is not the trace of the works (that is `data/map/forts.tsv`); German rows overlap, a division stands behind a frontier command; the note says where a limit is ours |
| `positions_1939-11-30.tsv`, `positions_forts_1939-11-30.tsv` | The same for Finland and the four Soviet armies on 30 November 1939; the Mannerheim line sector by sector |
| `battles_1939-11-30.tsv` | The Winter War to 13 March 1940, columns and words as in `battles.tsv`; 92 rows |
| `positions_1940-04-09.tsv`, `positions_forts_1940-04-09.tsv` | The same for Denmark and Norway: landings by ship group and by air, Danish posts in Jutland, Norwegian regiments where they were to assemble; the coastal forts |
| `positions_1940-05-10.tsv`, `positions_forts_1940-05-10.tsv` | The same for the west on 10 May 1940, from the Dutch coast to the Swiss border; Dutch and Belgian lines and forts, the works of the Maginot line and of the Alps one by one |
| `battles_1940.tsv` | Battles from 9 April 1940, columns and words as in `battles.tsv` |
| `units_1936-01-01.tsv`, `positions_1936-01-01.tsv`, `division_types_1936.tsv` | The armies of Europe in peace on 1 January 1936, their garrisons and their war establishments; 640 rows, 739 garrisons. See "1936" |
| `air_units_1936-01-01.tsv`, `corps_troops_1936-01-01.tsv`, `corps_troop_types_1936.tsv` | Air units and corps troops of that day for Germany, France, Britain, the Soviet Union, Italy, Spain (air units only for these two), Czechoslovakia and Poland; columns as in the files of 1939 |
| `armies_1936.tsv`, `overseas_1936.tsv` | Each army as a whole: men, service, classes, what mobilisation makes of it, tanks, aircraft; the troops that stand off the map |
| `spain_1936-07.tsv` | The garrisons of Spain in July 1936 by regiment, the brigade or division above each (`parent`), and the side each ended on |
| `corps_troops_1940-05-10.tsv`, `corps_troop_types_1940.tsv` | Army artillery, observation, engineer, machine-gun, anti-tank and flak battalions of the Germans in the west on 10 May 1940 under corps, army and army group; 401 rows of 44 kinds, with the two flak corps |
| `spain_divisions.tsv` | Both armies of the civil war division by division on 31 December 1936, 1937 and 1938, with corps, army, place, commander and brigades; 270 rows. The rebels at the end of 1936 and 1937 are partly from memory (`low`) |
| `spain_brigades.tsv` | The 254 mixed and international brigades of the government and 13 of the rebels: when, where and out of what they were set up, the division at each turn of the year, the end. All wait for `rising` |
| `spain_armies.tsv`, `spain_aid.tsv`, `spain_contingents.tsv` | The two armies of the civil war at nine moments; foreign help, giver by giver; the 45 foreign units one by one (Legion Condor, Italian corps, Soviet airmen and tanks, International Brigades). Each waits for its act in `needs` |
| `raising.tsv` | Every German division and infantry regiment, and every division and brigade of the other armies that did not stand on 1 January 1936: when raised, where, out of what, and `step`, `needs`, `months`; 647 rows |
| `decisions.tsv` | 27 decisions of governments about their own armies, columns as in `data/states/acts.tsv`. The words of every `needs` are those acts, the questions and powers there, and these ids; `check.py` knows them all |
| `air_raising_1936_1939.tsv` | The Luftwaffe from 1934 to September 1939, 180 staffs, groups and squadrons: day, place, out of what, later names, the row of `air_units.tsv` it became |
| `reserves_1936-01-01.tsv` | The divisions a call-up makes in 1936 out of the standing ones; 176 rows, the Soviet ones by the war plan of 1934/35 |
| `growth_1936_1939.tsv` | What the armies took to grow, 99 steps with an id: men, officers, arms, months, law, and the cause in `needs` |
| `mobilise.tsv` | Days from the order to readiness, wave by wave, for 1936 and for 1938 or 1939 |
| `officers.tsv`, `purge_1937.tsv` | Officers and sergeants of the armies and what the schools gave; the Soviet purge by rank |
| `purge_effect.tsv` | What the purge took from the skill of the Soviet staffs, step by step: the steps from the dismissals by year, the size ours |
| `forts_years.tsv` | The fortified lines by date: planned, finished, begun; the Czechoslovak works zone by zone |
| `units_1938-10-01.tsv`, `positions_1938-10-01.tsv`, `positions_forts_1938-10-01.tsv`, `division_types_1938.tsv`, `armies_1938.tsv` | Germany, Czechoslovakia and France on 1 October 1938. See "1938" |
| `company_types_1938.tsv`, `company_layout_1938.tsv` | The companies of the Czechoslovak formations |
| `air_units_1938-10-01.tsv`, `corps_troops_1938-10-01.tsv`, `corps_troop_types_1938.tsv` | The German and Czechoslovak air force of that day; the Czechoslovak troops of corps and armies |
| `commanders.tsv` | Who led armies, corps and divisions in 1936 and from 1939 to 1941: ranks, dates, posts, a note and its sources. Rules: `tools/oob/wip/README.md` |
| `characters.tsv` | How some of them led, where a source says so: risk, pace, obedience, craft. `docs/commanders.md` says what each does in the game |
| `ranks.tsv`, `purged.tsv` | The ranks of each army in order and the posts they are for; commanders whom their own state killed, and the day |
| `timeline.tsv` | Decisions of the nations to July 1941, with condition and fallback. Columns in `docs/areas.md` |
| `timeline_actions.tsv` | Their effects in fixed words, for the program: `date nation action target amount note` |
| `sources.tsv` | What the source keys mean |

## How to read it

- **Positions** are headquarters or the middle of a sector on the morning of 1 September. Units with a later `available` date
  stand where they were mobilising or on their way. **The Soviet fronts are the exception**: their units stand where they
  were on the evening of 16 September, and are `available` on the 17th or later.
- **Soviet military districts** have level `front`, because the format has no better word. Their divisions are at peace strength.
- **Neutrals** stand in their garrisons. `strength_pct` is roughly the peace strength; `available` is when they could have
  been mobilised (Norway: when it was). Finland's divisions are those of the October call-up, because its peacetime
  divisions were a different organisation.
- `corps` also stands for operational groups and similar commands. Units smaller than a division are `brigade`, also
  regiments that fought on their own, frontier guards and fortress sectors.
- Units south of 34° N are left out because the map ends there: Egypt, Palestine, most of Libya, Morocco, the Canaries.

- **Later formations**: `available` is the day a unit is ready, not the day it was raised (that is in its note). A later unit that takes the place
  of an old one is named in `unit_changes.tsv` with `into`: a program that reads only `units_later.tsv` counts both.
- **Changes** are history for units that history left whole. Losses in battle are not in the file, but for the 51st Highland Division, whose name
  passed to another. The Baltic armies end there in 1940, because they were made part of the Red Army after the annexation.
- **How to use the three days in a war that went another way**: `dated_units.md`, what in them is fact, what a plan, and what to ignore.
- **The three days** use the ids of `units.tsv` and `units_later.tsv`, with the name and type of the day. Parents may be of another nation
  (the 51st Highland under the French Colonial Corps). check.py wants every division of the armies concerned in the file.

- **Navies**: `group` and `base` say where a ship belonged and lay at the outbreak of war, not where it was at sea. Names of nations are those of
  the map: Canada's, Australia's and New Zealand's ships are under the United Kingdom, with a note. American destroyers of 1940 have state `foreign`.
- **British corps troops**, September 1939: medium regiments, field regiments outside the divisions and machine-gun battalions stand where they lay (nafziger, 939BIBA), under the command of their district: there was no corps yet. Regulars are ready on 20 September, the Territorials' first line on 15 January and the second line on 15 April 1940: ours,
  set by the divisions that went with them. That half of a medium regiment had 60-pounders is ours. Left out: heavy and coast regiments, anti-aircraft brigades, survey and searchlight regiments, yeomanry on horses. They stay at home until a corps in France has them; no such corps is in the start of 1939.
- **Italian and Spanish corps troops**, September 1939. Italy: the eleven corps artillery regiments with two groups of 105/28 and two of 149/13 each, as the page of the 12th has it, and six battalions of tankettes; our `units.tsv` has no Italian corps, so they stand under armies, and under which is ours. Spain: one regiment of artillery and one of cavalry to each of the
  ten corps, three artillery regiments and four tank regiments of the general reserve (eswiki, for 1940); their guns, tanks and numbers are ours. Each corps had a mixed regiment of infantry too: what was in it was not found.
- **Corps troops** stand at the headquarters of their parent, because no source says where each battalion was. A few battalions that the
  charts lend to a division are listed under the corps.
- **SS units** of September 1939 stand in the lists like any other unit that was there. A `regiment` or `battalion` in `units.tsv` is part of
  the division or brigade above it and is counted there.
- **War crimes** in the Polish campaign that the sources establish are recorded in the note of the unit whose men committed them, army or SS
  (`unit_names.tsv`, `corps_troops.tsv`). The notes name the best known cases; they are not a complete record.
- **Air units**: `strength` is aircraft on hand, `serviceable` those ready, empty where not known. For Germany both are from the list of
  1 September. For Poland the source gives one number, used for both. For the Soviet Union, France and Britain `strength` is the
  establishment and `serviceable` is empty. `supports` names the army formation a unit works for.
- **Soviet air units** stand at their peace stations of 20 October 1939, the day of the archive's table, not at their fields of 17 September. The
  53 regiments and squadrons with `supports` or a note about the active army are those the General Staff's list names for the campaign of 17 to 28 September.
- Air stations south of 34° N (Egypt, Iraq, Morocco, Syria) and east of 60° E are left out.

## How good it is

**Solid** (two or more sources, or a table from an archive):
- Germany: which divisions existed, their wave, corps and army, commanders, the tanks of each panzer and light division, and the
  companies in each type. The assembly areas of most divisions in the east.
- Poland: all 39 planned divisions, 11 cavalry, 2 motorised and 3 mountain brigades, their commanders, where most of them stood, and
  when the late ones arrived.
- The Soviet Union: the first echelon of 17 September and its concentration areas (from the directives of 14 September); the list of
  divisions of both fronts; district and men in service of every rifle division in Europe, and the garrison of most (archive tables).
- Dates and places at which the German divisions of waves 5 to 14 were raised.
- France: which division stood under which corps and army, its commander and where it assembled, for most divisions (the reconnaissance
  groups' histories and Nafziger's lists). Belgium: the phases of its mobilisation, unit by unit.
- The Luftwaffe on 1 September, to the single aircraft (Holm's list); which Soviet air regiment was stationed where (archive table); the
  bases and aircraft of the RAF's squadrons.

- The three days: which division stood under which corps and army (charts for the day, checked against a second list for Germany); headquarters
  towns of the French corps and of about 30 French divisions, of the Belgian divisions, and of the German divisions in reserve.
- Later formations: every German division but a few marked low (Tessin, German Wikipedia); the Soviet mechanised corps, their divisions,
  commanders and tanks; in which month a Soviet rifle division first appears in a western district (archive tables).

- Navies: which British, French, German and Polish ship lay where (Kindell's lists), and the dates of launch, commissioning and loss (Wikipedia's ship pages).

**Inferred**: 
- On the three days, the spot of a German division within its corps' strip, and of a French, British or Dutch division within its corps' sector: set
  by hand from the map of the corps. The spots of the Soviet divisions of 30 November follow the road each of them attacked on.
- The exact spot of a German division within its assembly area, and the headquarters of German corps for which no town was found.
- Soviet divisions within their group's concentration area; which second echelon corps led which division, and their dates.
- Garrisons of the Greek, Yugoslav, Bulgarian, Swedish and Swiss divisions; Greek, Yugoslav, Hungarian and Turkish command
  charts are from 1940 or 1941, not 1939.

**Guessed**, look here first when better books are at hand:
- **10 May 1940**: of the German corps troops the kinds and calibres are from charts, guns per battery and men mostly ours, and of the 1st Army's artillery only the numbers are known; the observation squadrons with the German armies are one row; Dutch reconnaissance groups and most Norwegian and Danish air strengths are from memory; French tanks are establishments, German ones a count. Divisions at home in Britain: that they were there is sure, strength and place are ours.
- **Navies**: Italian bases and submarine squadrons are those of June 1940; bases of the Soviet, Spanish, Swedish, Turkish and other small navies are ours.
- **Later formations** outside Germany and the Soviet mechanised corps: the British, Polish, Greek, Hungarian and Romanian ones, the Finnish divisions of
  June 1941 and the French light divisions of June 1940 are from memory. Dates of readiness are ours everywhere, except where a unit was
  only renamed. Towns of the Soviet rifle divisions raised in spring 1941 are from memory.
- **Establishments** of the new types of 1940 and 1941, the strength of the Soviet tank divisions, and the merchant ships of the Norwegian campaign.
- **Italy**: garrisons and commanders are sourced (Wikipedia, one source each); the armies above them and all dates are ours.
- **Romania**: garrisons, corps and the 1st Army are from one site (Grecu); corps towns, the other armies and the cavalry are from memory.
- **Hungary**: brigades, commanders and seats are sourced, but the seats are those of June 1941.
- **Turkey**: corps, divisions and their towns are the general staff's list of 27 April 1939 (`yuksel`); strengths and days are ours. What the war added, five corps and some twenty divisions, is in `units_later.tsv`, by the order of June 1941, days and most towns ours. **Spain**:
  corps, seats and most commanders are sourced; the divisions in Morocco by number only; dates are ours.
- **Air bases**: coordinates were set by hand to within some km; rows that say so rest on our reading of a small place name. Soviet and
  French aircraft numbers are establishments, and Soviet aircraft types per regiment are the usual ones, not records.
- **Corps troop types**: men, lorries and guns per battery are mostly ours; which battalion was where is from the charts.
- **Establishments** outside Germany and Poland, and everywhere the split into horses, lorries and guns, and the day's march.
- Men, horses and lorries of the four German waves (key `mueller`) are the figures usually quoted from Müller-Hillebrand, written from
  memory.
- Soviet companies: numbers per company are ours, fitted to the known totals of a division.
- Conditions and fallbacks of the timeline are design, not history.

## Divisions as they are built

`python3 tools/oob/structure.py "German panzer division, 1st"` prints a division down to its companies and adds it up. The same file has the functions a design
screen needs: `leaves()` takes a division apart, `totals()` gives men, horses, vehicles and equipment.

- A division is a list of parts with a count: formations (which have parts of their own), companies and support units. To change a division, change a row: add a
  tank battalion, take a company from each battalion, put another gun into a company's `equipment`. A pattern in `formations.tsv` is shared, so a design screen
  should copy a formation before it changes it.
- The economy reads `equipment` through `equipment.tsv`: `kind` is the kind of `data/nation/types.tsv`, `design` the row of `data/nation/designs.tsv`. The battle
  reads `company_layout.tsv` and the `weapons` and `vehicles` of `company_types.tsv`. check.py takes every division apart and fails if its companies are not
  exactly those of `company_layout.tsv`, or if men, guns, anti-tank guns or tanks are far from `division_types.tsv` (men 13 %, or 26 % where that number is ours).
- Sourced: which companies and battalions a division had (organisation charts), and the men and weapons of the companies marked KStN (the German tables of
  organisation). Ours: the men, horses and vehicles of most staffs, columns and services, chosen so that the sum meets the published strength.
- Soviet: the rifle division of 1939 has the guns of establishment 04/20 (13 September 1939, 18,906 men) and companies at the strength of the 14,000 to 15,000 men it had in
  the field. The rifle division of 1941 is 04/400 of 5 April 1941 part by part; the tank division follows the establishments of 1940 to 1941, the motorised one that of May 1940.
  They are paper: hardly any tank division had its KV and T-34. Cavalry, mountain, motorised rifle and airborne troops are still ours.
- The lesser French, British and Polish types are mostly memory and our own (`low`).
- How a company moves is part of its type: `German machine-gun company, on foot`, `75 mm field battery, motorised`. The names without an addition are the ones the first
  battles were fitted with. Where the lines give a company horses in a motorised division all the same, a vehicle counts for eight of them. Pistols are not counted.
- The infantry gun companies of the 1st, 11th and 12th waves had 6 light and 2 heavy guns, the others 8 light ones; the motorised ones of 1941 4 and 2.

## Weapons for the battle

`weapons.tsv`, `vehicles.tsv` and the columns `weapons vehicles march assault typical` of `company_types.tsv` are what the battle reads. Armour pierced, weights and speeds of shells
come mostly from "Guns vs Armour" and Wikipedia. Effect on men, noise, rate of aimed fire and the chance to hit are ours, by the rules in the head of the file, so that new
weapons agree with the ones the battle at Mokra was fitted with. The first rows of the first two files keep their place.

## Air fields

- **Italy, 1 September 1939.** Which wing had which groups and aircraft is good (their own pages; with the wings in Libya they come close to the air staff's count of squadrons on 30 June: 36 of SM.79 and four more when the 8th Wing was set up next day, 20 of SM.81, 12 of BR.20 and four more on 1 July, 40 of CR.32 where we have 38). How many
  aircraft a group had is the type's total with the units, halfway between 30 June and 1 November 1939, shared out evenly; six in ten ready is ours, after a figure of 1,190 fit of 2,586 for that autumn (mhv, quoted by a search engine). Stations marked low are those of June 1940 or ours.
  Libya, with four wings, and East Africa lie outside the map.
- **Italy, 1 January 1936.** Half the bombers and much of the observation force were in East Africa. At home stood second halves of the same wings under the same numbers. Establishments, not counts. Stations of the sea reconnaissance are those of 1940.
- **Spain, 1936** is the order of July 1936 at twelve aircraft a squadron; in truth some 50 Nieuports and 100 Breguets could fly. **Spain, 1939** has the types' totals of September or December 1939, shared out among the groups by us. Some 300 more were in schools.

## Battles

`battles.tsv` is what the battle and the campaign are to be held to. One row is one side on one day, or on the days from `day` to `until`; the rows called "Whole campaign" give
the losses of German divisions from 1 September to the end.

- `units` are all that fought there on that `side`; `losses_of` is what the numbers count, and that can be less (one regiment, one battalion) or more. Read the note before a number is used.
- Numbers are one value or a range `a-b`. Empty means not known, never nought. `tanks_out` counts tanks that stood still that day, most of which ran again; `tanks_lost` those written off.
- `figures` says what kind of number it is: `own` the side's own returns, `count` graves, names or a historian's count, `mixed` parts of both, `estimate` a guess, by a historian or by us (the note says which),
  `claim` what one side said of the other, or propaganda. Do not fit anything to a `claim`; check.py refuses one with confidence `high`.
- German losses in Polish books of before 1990 are far above the German returns: Mława has 5,800 there and 900 to 1,000 by two authors who used the returns. Where both are known the row has the returns and the note the other number.
- Best ground for a fit, because they come from returns or two sources agree: 3rd Army 1 to 4 September, I Corps 1 to 3 September, XIX Corps in the Corridor, XXI Corps on the Osa, the 30th and 19th Divisions and the
  35th tank regiment on the Bzura, and the "Whole campaign" rows. Tomaszów Mazowiecki has one origin only.
- Source `forum`: readers' copies of German returns, of which we saw only the extracts a search engine gives, because the sites let no program read them. A row that rests on it alone is never higher than `medium`; to be checked against T-314 and T-315.

- **The Winter War** has several rows for one loss, side by side: what the troops reported (`own`), what lists of names give (`count`) and what the other side said (`claim`). Fit to the `own` rows for a day or a
  week, to the `count` rows for the whole war: returns miss a quarter of the Soviet dead, most of them men who were never heard of again. Armies' `wounded` include the frostbitten; the sick are in `total` only.
  Finnish reckonings of Soviet dead are two to six times the returns of the same division, where both are known (Tolvajärvi, Suomussalmi, Raate).

## Positions

`positions.tsv` has a row for each regiment (or group of them, or a battalion) with its place, the way it faces in degrees clockwise from north, the width of its front and what it was to do: `attack`
and `march` towards `target`, `hold` or `screen` a line, `works` (mans its stretch of the fortified line: the game lays such a garrison along its own works, the first regiment at the end where the row has it, and takes the row as `hold` only where the sector has no line of works), `reserve`, `assembling` (still being called up or leaving trains), `garrison`. `prepared` is what it found dug: `none`, `field` (trenches), `obstacles`
(wire, ditches, mines), `bunkers`. `job` and `regiment`, `battalion` count as `company_layout.tsv` does: the first line regiment of a division is 1.

- `km_from_unit` is the distance to the unit's place in `units.tsv`. More than some 12 km means one of two things: a part really was detached (the 55th Regiment at Leszno, the 7th Mounted Rifles at Oborniki), or
  the unit's place is where it waited and not where it began. A program that sets out a division around its place should leave such rows out or give them a place of their own.
- Polish places come from the articles on the units and are mostly sure to a village. For the Germans the sources name the division's sector and first objectives; which regiment stood left or right is ours
  wherever the note says so, and those regiments are set side by side at the division's place.

- **France, 1 September 1939.** The regiments of the fortified line hold the sub-sectors that the pages of the sectors give them (frwiki, `sectors_1939-09.tsv`), called up from 22 to 27 August. The spot is the middle of the piece of line, 1.5 km behind it: ours. In the Alps the battalions stand at the staff or the village of their quarter; which of
  the Dauphiné belong together is ours. Of the divisions that covered the call-up nothing is said by regiment, because no source that we read has it. Divisions still being called up: the garrison of a standing regiment, and for a reserve regiment the town of the centre that formed it (their pages); about half of the reserve regiments have none and are left out.
- **Britain, 3 September 1939.** Brigades by nafziger (939BIBA), who copies the army's list of that day: headquarters of the brigade. The second-line brigades had none yet: town of their first battalion. The division is `garrison`; nobody marches before he is sent. The 5th Division had two brigades, 176th Brigade is not in the list.
- In 1940 two more missions occur: `landing` (from ships) and `airborne`; the place is where they came down or ashore. Times are German summer time unless the note says otherwise; clocks in Denmark and Norway were an hour behind.
- On 30 November 1939 the Finnish divisions are in the main line and the covering groups in front of it. Which Soviet division took which road on the Isthmus is ours; north of Ladoga there was one road for each.
- On 10 May 1940 the Allied armies of the north have mission `march`: `place` is where they waited, `target` the middle of their sector on the Dyle, the Meuse or the Scheldt (plan D and Breda), which cavalry reached
  within a day and infantry in two to six. German divisions of the first wave have `attack` with the first big objective; `reserve` marks those that followed. Rows of `level` division stand for the whole division,
  because our sources do not say which regiment went where; the deep reserves of both sides have no row. The fortress regiments of the Maginot line are sure to the sub-sector, and which field division stood in
  front of which sub-sector is ours where the note says so. We know of no division for the German line from the Moselle to Saarlouis, nor for Belgium's and France's coast.
- Norwegian regiments were not there on 9 April: `assembling` marks the place to which the men were called, mostly for the 11th.

## Works

In `positions_forts.tsv` a row of class `coast` has one point for each gun, in the order of the pits, and `facing` is where they were built to look, in degrees of the compass (empty: not known). `positions_forts.tsv` goes further than `data/map/forts.tsv`, which draws the lines. `class` is `field` (light works for one or two machine guns, proof against 105 to 155 mm), `heavy` (permanent works with
steel domes), `coast` (batteries), `guardhouse`, `command`. `finished` counts works whose concrete stood, `begun` foundations, `dummies` walls of concrete that looked like a work. `state` says what the finished ones were worth:
`ready` with little in them but a table for the gun, `manned` and fought from or waiting, `armed`, `unfitted` without ventilation or domes, `raw` with wet concrete, `partly`, `begun`, `trenches`, `stripped`.

- Field works were counted on the ground by the survey `schrony`, and what the war or later building took away may be missing. The Silesian works come from a list of every object (`fortpl`). `points` are coordinates taken at the works where the survey has them, else villages.
- 381 to 385 field works and 138 heavy ones, without Sarny, whose number our source does not give.

- In 1940 three more classes occur: `great` and `small` works of the Maginot line (gros and petit ouvrage) and `oldfort`. A row there is one work; the casemates between them are one row for each sector, at the
  sector's place, with their number in `finished`. Guns of the great works were counted by a program from the description of each block and can be a few short; two were read by hand. Works without a coordinate in
  the source are left out (three: Ancien Camp, Fontvive Nord-ouest, Saint Ours Nord-est); Cave-à-Canon and Chatelard got their sector from their place.
- Belgian dead by day and division in `battles_1940.tsv` were counted by us from the lists of names of the site `18daagse`; no names are kept. The lists hold some three quarters of all the dead.

Coordinates of villages in these three files are from GeoNames (CC BY 4.0), which the game's credits must name.

## The sea

- **`small_craft.tsv`** has the columns of `ships.tsv` and at the end `number`: how many craft the row stands for. Germany, Poland, Britain and France are ship by ship after Kindell's lists of the first days of the war (`navhist`), with dates and commanders.
  Norway, Denmark and Finland: names good, the stations of the old Norwegian torpedo boats and minelayers are ours. Soviet Union: guard ships and minesweepers by name and fleet; motor torpedo boats, submarine chasers and slow minesweepers as sums, the
  40 boats of the Baltic from a source, the others `low`. French auxiliary minesweepers: the number is ours. Gun and speed in `small_craft_classes.tsv` are from memory for half of the classes.
- **`ships_1936-01-01.tsv`**: which ship was there follows from its dates; the station is that of 1939 set back, British cruisers, destroyers and submarines have none. Of the ships gone by 1939 the British S class, the French and the Spanish ones are complete as far as
  the class articles go; Italian and Dutch submarines are missing.
- **Soviet submarines** (`submarines.tsv`, `ships_1936-01-01.tsv`): launching, commissioning and loss after the class tables of the Russian Wikipedia; 99 in service on 1 January 1936 and 43 more in the year. That makes 142 at its end against 126 in rkka37; nine of them joined
  only in December 1936 and nine are boats of the first war, the rest of the gap is not explained. Fleets follow from the numbers of the names. Ours: which Baltic boats were in refit in September 1939 (those the chart of November does not name), one base for each fleet, and the day when M-43 to M-48 went to the Pacific (none found).
- **`merchant_fleets.tsv`**: Lloyd's Register, the smaller flags from memory. **`sea_losses.tsv`**: Roskill's Appendix R; the sums of causes, theatres and totals agree, two misprints of the book are put right and noted. German merchant losses are only one sum to April 1940.
- **`sea_routes.tsv`**: Germany's trade by sea is counted (tons of 1937, ships of 1936). Coal, ferries, the Mediterranean and the oceans are from memory, the number of ships there is ours. The ore of Luleå, Narvik and Oxelösund is from the shipments of the winter of 1939.
- **Small craft of the south and of the small navies.** Italy: the divisions and stations are Niehorster's of June 1940 set back to 1939, names and classes sure, years of service partly from memory. Baltic states, Yugoslavia, Romania: his charts. Greece, Turkey, Bulgaria, Hungary, the Dutch river gunboats and the old Swedish torpedo boats lean on memory (`low`, `medium`).
- **Not there:** Italian ships in East Africa and China.

## Where the sources disagree

- **XI, XIV and XVI Corps**, 10th Army: Niehorster's chart has the 18th and 19th Infantry and 4th Panzer Divisions under XIV Corps, and
  the 13th and 29th (motorised) under XI. Tessin, both Wikipedias and what the divisions did say otherwise; we follow those.
- **In the west** Tessin's monthly tables name other corps for the 69th, 71st, 211th and 216th Divisions; we follow Niehorster's day.
- Commanders of the 2nd Panzer (Veiel) and 4th Light Division (Hubicki) are swapped in Niehorster's chart; XIII Corps was led by Weichs, the
  15th Infantry Division by Behschnitt.
- German divisions against Poland: histories count 54 to 60. We have 61, with Panzer Division Kempf, the 7th Air Division and
  the 252nd, 257th and 258th, which took no part in the first days.

## 1936

- **Companies of 1936.** Division types of `division_types_1936.tsv` have rows in `company_layout.tsv` and `structure.tsv` country by country; a type without them fights with Polish and German companies (`src/campaign/deploy.cpp`, `standIn`), and `out/test_deploy` names those.
  The program makes battalions out of the rows of one role: as many as the rarest company of the role says. Companies of two kinds of battalion therefore need roles of their own, and a row may be split in two of the same company to say how many battalions there are.
  Weapons and companies whose name ends in ", 1936" are those of the year. What a source gives stands in the source column; the men, horses and vehicles of a company are ours, chosen so that the division comes to its strength.
  - France: the fortress battalion (four mixed companies, a rifle company, a company of heavy weapons) and the regiments of the light mechanised division are frwiki's; the squadron of 15 AMR 33 and the eight squadrons of Schneider P 16 enwiki's. The machine-gun company with a 37 mm gun of 1916 and two mortars is from memory.
    The White-Laffly stands for the older White cars too; 126 were rebuilt, our divisions have 240 at full strength. The 25 mm gun was accepted in 1934: how many had reached the troops by January 1936 was not found, the four in a regiment are ours and may be too many.
  - United Kingdom: twelve battalions, a cavalry regiment and three field brigades of four six-gun batteries to a division are the 1st Division's of 1937 (bmh) and Evans's (britart); hence 72 guns instead of the 54 we had, and 16,500 men instead of 14,000. The men with the colours stayed as they were, their share was lowered.
    The battalion is the one of a newspaper of 1934 that a search engine quoted: headquarters wing, a machine-gun company of twelve Vickers, three rifle companies with eight Lewis guns each. Each field brigade has one battery of 4.5-inch howitzers; Evans says that two were as common by then. The light brigade of 3.7-inch howitzers is left out.
    How the tank brigade's companies were mixed of Medium and light tanks is ours. The 72 guns of the anti-aircraft division no longer count as field guns.
  - Germany: the 13th company still has its six light and two medium Minenwerfer by the table of 1 November 1934 (tacnote); infantry guns came in their place from 1935 on, regiment by regiment, and how far that was in January 1936 is not known to us. Nine MG 13 in a rifle company: min37. Twelve MG 08 in a machine-gun company, no mortars and no
    50 mm mortar yet: from memory. Four companies of 17 Panzer I in a battalion are ours, chosen to come near the 290 tanks of the type. The army's own charts of 1935 and October 1936 are on wwii.germandocsinrussia.org (nodes 825 and 912); that site forbids programs to fetch its pictures, so somebody has to look at them by hand.
  - Soviet Union: the rifle division is the establishment 04/620 of 31 December 1935, one day before the start, as ruwiki prints it: 13,060 men, regiments of 2,485, 44 guns beside the 18 of the regiments. Peace-time divisions held a fraction of it. Left out: its 84 tankettes, its 18 mortars of 82 mm and its twelve 37 mm anti-aircraft guns, which by our
    memory had not reached the troops (76 mm guns stand for the last). Mixed and territorial divisions get no tank battalion and no reconnaissance battalion: ours. Mechanised corps and brigades: numbers of tanks by the establishment, companies ours. Mountain division: ours.
  - Italy: three battalions of three rifle companies and a machine-gun company, and a battery of 65/17 guns to a regiment (treccani, 1938). Nine light machine guns in a company come to enwiki's 27 in a battalion; eight heavy ones in a machine-gun company are ours, and so is that no Brixia mortars had come yet. The motorised type is built of the
    companies of 1939; no division has it on that day.
  - Spain: the regiment's weapons by the establishment of 1934 (elgran, a forum after a book): 48 light and 24 heavy machine guns, 48 mortars of 50 mm, three of 81 mm and three guns for three battalions, of which two stood; the third lay in the arms store. Two artillery regiments to a division, 48 guns instead of our 36, and the armoured car group
    of 28 cars: bellu36. Banderas and tabores of three rifle companies and one of machine guns: bellu36; how many of each stood in each half of Morocco is ours. The 70 mm infantry gun fights as the 75 mm one.

Files of their own beside those of 1939, read by the start of 1936. `tools/oob/check.py` checks them with borders of 1936 laid on the map of 1939 (`LAND_1936`).

- **Ids** are those of `units.tsv` where the formation is the same, so a division keeps its id through the years; formations of peace that vanished have new ones (`ger_g1`, `pol_ok1`, `hun_v1`, `fin_p1`). A motorised German division of 1939 (`ger_d2m`)
  is `ger_d2` in 1936. `raising.tsv` uses the ids of 1939 and gives parents in those of 1936.
- **strength_pct** is what the division has with the colours, of its war establishment in `division_types_1936.tsv`. For the British Territorials it is the men on the roll, for the Swiss next to nothing. The sum of divisions stays under
  `peace_men`: the rest are corps troops, schools, air force and overseas.
- **How sure.** Germany: garrisons and cadres of every regiment from the Lexikon der Wehrmacht. Soviet Union: district and establishment of the rifle divisions from the archive's table for that very day; corps, staffs and the garrison of every regiment
  from the army's own list of 1 July 1935 (`rkka35`). What moved in the half year between is known for the 18th Rifle and the 11th and 16th Cavalry Divisions only. Poland, Austria: Wikipedia's pages of the units, good.
  France: the peace lists of about half the divisions, most other garrisons from the regiments' pages; a dozen from memory. Italy: names and seats of 1936, and which divisions were in Africa, good; regiments from the histories of the divisions, their towns those of 1939 (`medium`), the seven divisions raised by depots without. Czechoslovakia: divisions sure, most regiments' towns from memory.
  Bulgaria, Greece: checked against the divisions' pages (Bulgarian divisions called themselves regiments until 1938). Greek and Portuguese regiments: the peace lists of August 1940 and September 1939 set back. Romania: the seats of 1939 set back, and three regiments to a division after Grecu's pages (`rra`, order of 1939 to 1941); towns are sourced for the 1st, 3rd, 12th and 15th to 17th Divisions, for the others from the regiment's name; corps, mountain and cavalry brigades stay `low`. Turkey: the order and towns of 1923 to 1933 with the four divisions of 1934 (`yuksel`); regiments only at the Straits. Peace strengths are in `peace_men` with a span where sources differ.
- **Dates in `raising.tsv`, `air_raising_1936_1939.tsv` and `growth_1936_1939.tsv` are history's and only the measure.** A game raises a division by an order, out of parents, with men, officers and arms at hand, when `needs` holds; `months` is the time from the order.
  Empty `needs`: law or under way on 1 January 1936. Sure in these files: German divisions, regiments and air groups with day, place and parents; Polish reserve divisions; British second line. **Ours:** the months of single units, the cause of a single
  air group, the split of men between two steps, the parents marked so (Italian, Turkish, Finnish, Yugoslav, most new Soviet divisions of 1939), French regions of the reserve divisions partly (`low`).
- **`reserves_1936-01-01.tsv`.** The Soviet war plan is the archive's (Nelzin), with its numbers; eight standing divisions of it cannot be found under a number of 1936 and are missing. French, Belgian, Dutch and Finnish divisions are those of 1939 set back.
  Germany, Poland, Czechoslovakia, Yugoslavia, Romania, Hungary: how many is known roughly (`armies_1936.tsv`), which and where is ours. Not there: Italy, Britain (had none: the second line of the Territorials was thought of only in March 1939), and small armies whose peace formations are their war formations.
- **Spain.** Foreign units: day, place and kind are sure, strength at the start is ours or from memory where the note says so. The mixed brigades and divisions of the two Spanish armies are not there by name.
- **Air units.** `strength` is what a unit of its kind should have, not a count. Germany: base, commander and aircraft of every group and squadron from the unit histories of ww2.dk. Poland: the squadrons of each regiment, sure.
  Britain: squadrons and aircraft from Wikipedia, a dozen stations from memory (`medium`, `low`). France: fighter, bomber and most reconnaissance groups from the pages of the aircraft types; observation and Africa in sums. Czechoslovakia: `low`, by the numbers
  the squadrons had in 1938. **Soviet Union: only six of 32 brigades are in a source by name**; of the others the number of each kind is known for the whole country (63 brigades, 1 January 1937), the places are airfields of 1939 and the share of the west is ours.
- **Corps troops.** Sure: the German heavy battalions (the light guns alone are in `division_types_1936.tsv`), Polish heavy regiments and armoured battalions, French tank regiments, Soviet corps artillery. `low`: French heavy artillery (the peace list of 1939 set back),
  British medium artillery (three rows that stand for brigades we cannot name), Czechoslovak heavy artillery. The German tank regiments are all in the three panzer divisions, the cavalry regiments in brigades of `units_1936-01-01.tsv`.
- **Not there:** the Soviet artillery of the High Command, engineers and signals of the corps, anti-aircraft regiments, the British Fleet Air Arm, the formations of the civil war in Spain by name, company tables of 1936.

## 1938

The morning of 1 October 1938 as it would have been without Munich, for a test of the bridge between 1936 and 1939 (`docs/prewar.md`). Borders: those of 1936, with Austria in the Reich.

- **Germany.** 46 active and 7 reserve divisions with their men and commanders; the armies of Case Green and how many divisions each had are from the files of the high command (`imt388`) and Haugland. Which division stood in which army is
  named for a part only; the rest is ours (`low`). 2,608 tanks; the panzer brigade, three regiments and two battalions outside the divisions have no rows. The single-engined fighters are a count of 26 September 1938, of the other groups the
  number is the sum of all shared out; the bases are those of peace, not the fields of the deployment, except where the histories give them.
- **Czechoslovakia.** Mobilised and in place: 21 infantry and 4 fast divisions, 12 border sectors, their corps and armies, commanders and seats. Sure for about half of the divisions; for border sectors 33, 36, 37, 39 to 42, Group 2, the 3rd, 9th, 10th, 11th,
  15th, 17th, 21st and 3rd Fast Division and IV and VII Corps the seat or the regiments are ours (`low`). Men and arms of the companies are ours by the establishment and the sums. The light tank vz. 33 and the armoured car vz. 27 have no row in
  `vehicles.tsv`. Works: finished ones by zone at a few dates, not month by month. Squadrons: army, corps and aircraft sure, the fields ours.
- **France.** The garrisons of peace with the men raised after the call-up of 24 September: 38 divisions and 3 fortified regions. No air force, no corps troops.
- `vojenstvi.cz`, `valka.cz` and `armedconflicts.com` reserve automated reading and were not used.

## Missing

- Small craft of the countries named under "The sea"; the boats of the Soviet Black Sea and Pacific Fleets by name; naval aviation of the Soviet Union, France and Britain; air forces of the neutrals and Italy; anti-aircraft regiments.
- Corps troops of the neutrals but Spain, Italy's machine-gun battalions, army artillery and frontier guard, Soviet artillery outside the two fronts, French army artillery, and most of the French tank
  battalions: only those nine whose corps in September is known are listed.
- Every division type has its companies and structure now. Those of Turkey, Spain, Sweden, Switzerland, Ireland and the Baltic states are ours, after the usual pattern of three
  regiments; so are the companies' men, horses and vehicles of most smaller nations. The Hungarian, Romanian, Bulgarian and Yugoslav ones are those of 1941.
- Later formations: Italy (only the Littorio Armoured Division), Yugoslavia, Bulgaria, Spain, Sweden and Switzerland; the German 10th wave, broken up while it
  was being formed; Soviet divisions raised or stationed east of the Urals; what became of the Soviet tank brigades whose successor no source names.
- Soviet districts other than Leningrad on 30 November 1939.
