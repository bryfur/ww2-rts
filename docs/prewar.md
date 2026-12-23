# 1936: the years before the war

Status, 22 December 2026: a design. Built so far: the second start itself, as a first attempt; step 0, one calendar (section 4.1); the Chancellery's papers, with a switch for question 1 of section 2; the others' armies growing out of causes; the governments (`src/states/`, section 5), on rough armies for 1936 and in the campaign for 1939, where they have taken the place of the timeline; data for 1936 in the oob area; a first start day in nation's economy. It adds a second start,
1 January 1936, beside 1 September 1939. Read [design.md](design.md), [depth.md](depth.md), [campaign.md](campaign.md) and [economy.md](economy.md) first.

Marks: **[decided]** the user's word. **[S]** a source was seen for it; links are at the end. **[M]** from memory or at third hand: check before it goes into a file.
**[ours]** invented, to be tuned. A number without a mark is arithmetic or a count from our files.

## 1. The idea

The player's question for three and a half years: **how much army can I build, and when do I dare to use it, before the currency is gone and the others have caught up?**

1. **One war, two doors.** Same program, map, armies, economy and save file. When war comes nothing is loaded or converted: the divisions, bunkers, stocks and enemies are those that grew.
2. **Three clocks push him, and none is a date.** *The purse:* foreign currency runs short unless he acts every quarter. *The window:* what he does makes others arm, so his lead grows, peaks and
   shrinks. *The army year:* every October trained men go home and raw ones come, so the army is best in August and worst in November.
3. **He asks the questions himself:** the Rhineland, Austria, the Czech lands, Danzig. He puts a target month on at most two, and his staff turns each into visible work on the map. The Chancellery presses for its own order and pace.
4. **Governments decide, dates do not.** They judge fear, need and promises on their own, often wrong, picture of the forces that stand on the map. History's course is the likeliest because its causes are there.
5. **A crisis is played by the day on the map**, with real troops, and can end in a settlement, a retreat or war. War can come in 1936, 1938, 1939, 1941 or not at all.
6. **What this was is said plainly:** the preparation of a war of aggression by a state that robbed and hunted its own people. The record tells that month by month. Nothing in the game orders, prices or rewards it.

## 2. What is settled and what is open

**Settled**

- **[decided]** A second start in 1936 with the build-up to war. The 1939 start stays, and both work with every change.
- **[decided]** Simulation weighted towards history. History gives start, intentions, character and the measure over many runs, never the result.
- **[decided]** Germany first and deepest; single player; the depth of Hearts of Iron, and battles in real time by companies.
- **[decided]** Not built: free tank designers, doctrine trees, a focus tree with bonuses, political points, stability or opinion scores as currency.
- **[decided]** Persecution, plunder, forced labour and murder are told by the record with sources and are never a choice, lever, bonus or paying option. For these years that means the Nuremberg Laws,
  the camps, the seizure of Jewish property, November 1938, Spain, Austria and the Czech lands.
- **The rules never read the record.** The pogrom of November 1938 changes no government's sum. That it hardened opinion abroad is told in words.

**Open: the user decides.** The proposal is what we build unless he says otherwise. Steps 0 to 2 depend only on question 1.

| # | Question | Proposal |
|---|---|---|
| 1 | Who decides on war and peace? | The player, as today (`Campaign::decide`, `declare`). The Chancellery asks and presses; he may hasten, delay or refuse. Hitler deciding alone would be truer to the office and would take away half the game |
| 2 | Wars that begin from 1936 run by the theatre's rules until the war by companies is good enough. This departs from "every fight by companies" | Yes for now, labelled on screen, and any fight can be opened as a battle. They change over when the 1939 war does |
| 3 | Spain by the theatre's rules, even later? | Yes, labelled; a battle can be opened where Germans fight |
| 4 | Germany is beaten in 1936 or 1938: does the game end? | Yes, with the closing account. Load, or start again |
| 5 | The gold of the Austrian and Czech state banks and their armies' weapons went to Germany. Do they enter our stocks? | Yes, as captured stores do today (`Economy::seize`), with the owner named. Never shown before the act, on no card and in no forecast |
| 6 | Saves from before step 0 | Refused with a sentence. The save number rises at the next join anyway |

## 3. The player's path through the years

**What others get wrong.** The sample is small: a few reviews and forum threads. They complain of long queues that are set once in 1936, of speeding the clock through 1936 to 1938, and of democracies that "can't do things".
They praise a plan made and then tested, and the freedom of the early start. Our rules:

- Nothing is a bar that fills. What grows can be seen, and is worth something half done.
- Nothing is locked. Everything has a price that can be read beforehand.
- Never more than 14 quiet days without something to see, or 21 without something to decide. Never more than five papers a month that want an answer, crises apart [ours]. Every kind of paper can be left to its office.
- Something judges his work at least every half year: a manoeuvre, a staff war game, a crisis.
- Surprises are consequences. Each large answer leaves an **echo**: cause, a window of months, a condition. The later event quotes it ("guns sold to Romania in 1936 stand in the Romanian line").

### Time

Peace gets a third row in `Pace::kWish` (`src/app/pace.hpp`): a day in 30, 8, 3 (default) or 1 second. It counts while the camera is high, Germany is at peace and no crisis has passed "demand". Then today's map speeds return
(2 min, 30 s, 10 s, 5 s a day). N runs in peace to the next mark, paper or act of a government, at most 31 days. Close up nothing changes.

| Part of the 1,339 days to 1 September 1939 | Real time [ours] |
|---|---|
| 1,150 calm days at 3 s | 58 min |
| 190 days of crisis at 30 s | 1 h 35 |
| About 130 papers at 40 s | 1 h 27 |
| 15 quarterly conferences at 3 min; 4 autumn orders at 8 min | 1 h 17 |
| Plans and works on the map | 45 min |
| Two great manoeuvres at 25 min | 50 min |
| Decisions inside crises | 1 h 15 |
| **Sum** | **about 8 hours** |

Hurried, with the staffs deciding: 3 to 4 hours. There are only three Septembers before the war, and the Czech crisis usually takes the one of 1938. So corps exercises in spring and summer can be led as well.

### The first hour

| Real time | Game | What happens |
|---|---|---|
| 0–3 min | 1 January 1936 | Europe: Austria, Czechoslovakia, a strip along the Rhine without a soldier. One page of plain text (below) |
| 3–10 | | The army: 24 infantry and 3 Panzer divisions in garrisons, raw recruits of the class of 1914 who came in on 1 November 1935. Then the sheet **TONIGHT**: "If it came to war tonight". Hardly any trained reserve, tanks with two machine guns, cartridges for weeks. France alone is stronger. This is the hook |
| 10–17 | January | The first conference, carried by the staff: it proposes the steel, he decides one thing, the **purse**: fats or copper, ore or cotton |
| 17–25 | January | The **autumn order** for 1 October: twelve new divisions, eight, or four. The first is dragged onto a garrison town; its parents show what they lose |
| 25–32 | February | The clock runs. The Paris Chamber debates the pact with Moscow. The Chancellery asks for the Rhineland |
| 32–52 | March | He picks on the map which battalions go, how many cross the river, and the sealed order: "if the French march, back over the Rhine" or "stand". Then three to ten days by the hour. Reports are late and disagree. The War Minister asks to pull back. In about 3 of 100 worlds France mobilises; with twice the force and tanks in the zone, in about 19 |
| 52–60 | April to June | The bill: France votes money, Belgium leans to neutrality, a third of the lorries came late. The Landespolizei in the zone join the army. The record of March lies on the desk. The strip already shows October |

Draft of the opening text: *"Germany is ruled by a dictatorship that arms for a war of conquest. You lead its armed forces and its war economy. Since September the Nuremberg Laws have made its Jews people without
rights. Parties and unions are crushed, and tens of thousands have been through its camps. What it does to people from now on stands in the Report every month. You cannot order it, and you cannot stop it."*
(Not "the camps are full": they held 4,761 people on 1 November 1936 and 7,750 at the end of 1937 [S].)

### The years

| Year | What it feels like | Decides |
|---|---|---|
| **1936** | Nothing can be defended yet | One year's service or two; oil works or guns; how many divisions; Spain asks for aircraft |
| **1937** | The instrument is made and tested | Steel is short: lorries or tanks. The idle men are gone, so every soldier now costs a worker. First stretches of the western line. The September manoeuvre. Which war to plan for |
| **1938** | Two marches, one of them on a knife's edge | Austria; mobilise openly or by night; the Westwall against the harvest; how far to raise the terms; in September: accept, or attack |
| **1939** | The bill | Steel for arms is cut. Prague, or the word kept. Moscow's price. Danzig as demand or as pretext. The date, or no war |

### Why the third game differs

- The temper of every government is drawn anew for each world, and early acts give it away.
- *How* he took the Rhineland still counts in 1938. There are real other ways: not going, going in autumn, or offering it at a conference.
- **Take over later:** the front page has a slider from January 1936 to August 1939. The game plays the staffs' standing answers to that month and hands over. It gives every month as a start without new data, and needs the
  speed measured in step 1.

### Screens

| Screen | Shows |
|---|---|
| **The year** (strip at the bottom of the map) | 18 months ahead: classes in and out, divisions, works, models, manoeuvre, harvest, ice at Luleå, his target months, the day the purse is empty (red). His own marks can be dragged, and the rest moves under the pointer |
| **TONIGHT** (one key, F8) | What marches on day 4, 14 and 30; what is missing, by number; how long shells, fuel and tyres last; who would probably come in, and how sure we are; the range of the last war game |
| **Questions** | Pins on Europe. A card: who claims what, who gave whose word, what the Foreign Office expects of each ("sure", "likely", "a guess"), what the case needs and has, the first month it could be ready, the month it gets worse again |
| **Autumn order** | Garrison towns; a division dragged onto one; its bill in officers, cadre, barracks, guns, lorries; the parents torn |
| **Imports** | Seven wants, two purses; a second page of the conference sheet (`src/nation/layer/economy.cpp`) |
| **Crisis** | A column for each government: its rung, what is seen of its army and how old the news is, one sentence saying why. Right: his moves, with hours and price. Below: days left |
| **The years ahead** | Divisions fit to march within 15 days, by quarter: his, and each neighbour's as a band as wide as our ignorance |

Sheets open one at a time over the first year. All use `src/ui/paint.*` and `sheets.cpp`.

## 4. The systems

### 4.1 One calendar, two starts

- **Day 0 is 1 January 1936 for both starts.** 1 September 1939 is day 1,339, hour 32,136. No day is ever negative. This matters now: since a9c16fe nation's economy can begin on day −1,339, and `nation.cpp` then
  indexes `transit_[f][day_ % 16]` below zero. It also spares the many fields where −1 means "never".
- `Campaign::start` and `nation::Data::begins` hold the first hour and day of this war; `since()` is the time since midnight of that day. **No global start:** a copied war and a test with both starts must be able to live side by side.
- **Built.** `out/same` prints a sum of all that happened by day, with hours counted from the first day: 30 seeds over 60 days, two over 300, Mokra 30 times and three days by companies came out line for line as before. What armies do in
  the first days *of a war* (`hour > 48`, `hour < 24 * 12`) counts from `warAge()`, the day somebody first went to war, not from the start: from 1936 the two are years apart. `Battle::begins` does for a battle what `Campaign::start` does for the war.
- **Chance and rhythms count from the start**, not from day 0: `Campaign::unit`, `Battle::unit`, and every rhythm that does not divide 1,339 days: `hour % 72` in `air.cpp`, `day_ % 3`, `% 5` and `% 16` in `nation.cpp`,
  `unit(cell, 30, hour / 24)` in `combat.cpp`. Then today's 1939 wars come out as before.
- `src/calendar.hpp` (header only) has `dayOf`, `dateOf`, `monthOf`. It replaces the sums with 1939 in `nation.cpp`, `campaign.cpp`, `campaign/load.cpp`, `campaign/economy.cpp`, `app/labels.cpp`, `map/weather.cpp` and
  `ui/desk.cpp` (`kWest`, `c.hour < 5`). `begin()` reads its first hour from the start.
- `data/starts.tsv`: id, title, first hour, hour of the first shot or none, the files of each role. Files stand beside today's: `units_1936-01-01.tsv`; for nation the folder `data/nation/1936-01-01/`, as its loader already does.

### 4.2 Whose land it is

- **Exists:** `World::owner` (1 km), `Ground::home` (8 km), which means both "country on the map" and "rightful owner" and never changes. Annexations are told, not carried out.
- **Lands:** about 45 pieces that changed hands as a whole between 1936 and 1941: the demilitarised zone, Austria, five Sudeten zones, Teschen, what Hungary took, Slovakia, Ruthenia, Bohemia and Moravia, Memel, Danzig, the Corridor,
  Wilno, Albania, Bessarabia, Karelia and so on. `Campaign::law[land]` is saved, and `home` is worked out from it. Borders are drawn where the owners by law differ.
- **`Campaign::settle(Terms)`** is one function for every handover: which lands, at once or zone by zone in so many days, a division needed on the spot, and what becomes of the army (joins, disbanded, kept), the works and the
  railways. It ends small wars and also does `annex`, `cede`, `gain`, `border` and `capitulate`, which the 1939 start lacks.
- **March by consent:** divisions may cross foreign land that does not resist. If its government decides to resist, it is war from that hour with the troops where they are.
- New country ids: Austria, Czechoslovakia, Nationalist Spain; 58 of 64 are then in use.

### 4.3 Peace on the map

Divisions stand in two or three garrison towns each: `deploy.*` gets the kind of post `Garrison` with barracks, ranges and drill squares. **An hour of peace must be cheap.** A day in a second leaves 41 ms for an hourly step; the slider needs
32,136 steps in two minutes, 3.7 ms each. Nobody has measured it, and `rebuild()` runs in every step. Step 1 measures. If it is too slow, nations at peace step once a day, by a rule read from the state, never from the pace.

### 4.4 The purse

**Money does not bind; currency, steel and hands do.** Arms were paid for with bills, about 12,000 million RM of them by spring 1938 [M]. The report shows the debt. If tests find that nothing brakes spending, this is the first choice to reconsider.

| Million RM | 1935 | 1936 | 1937 | 1938 |
|---|---|---|---|---|
| Imports [S] | 4,159 | 4,218 | 5,468 | 5,449 |
| Exports [S] | 4,270 | 4,768 | 5,911 | 5,257 |

Most trade was goods against goods through clearing accounts. An American report of 1935 puts free currency at only 6 to 7 % of it [S, second hand]. So the free purse is narrow: **asked 45 million RM a month, earned 36** [both ours,
until the Jahrbuch's country tables are read]. With the 70 to 90 million the Reichsbank published [M] it would be empty after some nine months if everybody gets everything: autumn 1936, when the real quarrel broke out. The bank also had hidden gold [M];
its size must be read before balancing. Only the player and the bank know of it.

| Want | Share of what is asked [ours] | If cut |
|---|---|---|
| Fats, fodder, food | 24 % | Rations and comfort within two months |
| Cotton and wool | 20 % | Uniforms and civil goods |
| Ore not on clearing | 16 % | Steel three months later |
| Oil | 15 % | Training, stocks |
| Copper and other metals | 10 % | Shells |
| Rubber | 7 % | Lorries |
| The rest | 8 % | Machines |

- The player sets the seven shares once a quarter and may change them on any day. What is bought and not used becomes stock: that is how one lays in stores for war.
- **Earn more:** steel and machines for export (`ForExport`), arms sold abroad (those guns are then missing here), barter treaties. **Need less:** synthetic oil, Buna, home ore, by the building steel and times that `start.tsv` has
  (`cost_*`, `lead_*`). That *is* the Four Year Plan: a choice with a date of delivery, not an event.
- **At zero** the routes with the lowest share stop, and the shops name the shortage as today (`Limit`).
- **In code:** `src/nation/trade.cpp`; `routes.tsv` gets `purse` (free, clearing, arms) and a price. The British blockade closes routes when Britain is an enemy, not on 3 September.
- **Property taken from Jews is in no sum of the economy.** The report says what the real state took, from whom, and that our books are smaller by that much. A test sweeps every policy and shows that nothing depends on it.

### 4.5 Steel, hands, works

- **The conference** stays (`conference()`, `allot()`). New: a quota is a promise. `quota` and `delivered` are two numbers with arrears by office. Rationing begins when orders exceed deliveries for two months, not in a given year.
- **Two sources disagree** on 1937: the army asked for 750,000 t a month and got 300,000 (German Wikipedia), or asked for 270,500 and all three services got 195,000 (Tooze at second hand). Neither goes into a file before the books are read.
- **Idle men** are a seventh group: 2,520,499 registered in January 1936, 1,035,237 in September [S], 501,847 in October 1937 [S, press]. The regime dressed the count. Until they are gone a soldier costs no worker;
  afterwards every one does. That is the turning point of 1937.
- **Works** become state: `Ground::fort` moves into the campaign as `Project {line, stretch, begun, steel, cement, men, done}`. He draws a stretch and chooses light or heavy; it grows on the map with gaps until it is done. The same
  mechanism builds barracks (9 months), airfields (6) and depots [ours]. Czechoslovakia, France, Poland and the Soviet Union build theirs by programme. Mark for the Westwall: 35,000 men on 20 July 1938, 342,000 on 6 October [S, weak].
- **Aircraft spares:** a share of the air force's floor, 0 to 30 %. Aircraft fit to fly = 45 % + 1.3 × share, at most 80 % [ours]. Mark: 57 % in August 1938 [S, Murray]. Many aircraft on parade frighten; spares fly on day 20.
- **Ships** hold a slip for 24 to 40 months [M] and take steel, engines and shipwrights from everything else. Large slips and U-boat slips were mostly not the same, so there is no rule of one against the other.

### 4.6 The army year

**A division needs trained men, officers, weapons and barracks.** Whichever is short sets its quality.

- **Classes.** `cohorts.tsv` has births by year; `cohort_fit` (395 per thousand) includes Austrians and Sudeten Germans. For the Reich of 1936 it is about 345 [ours]:

| Born | 1914 | 1915 | 1916 | 1917 | 1918 | 1919 |
|---|---|---|---|---|---|---|
| Fit men | 627,000 | 477,000 | 355,000 | 315,000 | 320,000 | 435,000 |

  The classes born in the war are thin exactly when he wants to grow. The men of 1901 to 1913, nearly nine million fit, had almost all never served. Eight weeks' courses make half-trained men of them and cost a cadre.
- **The turn.** The first class came on 1 November 1935; from 1936 it is 1 October. `Unit::experience`: recruit 100, after a year 400, after two 550, old cadre 750 [ours]; a division is the mean of its men, a quarter of them cadre.

| Service | November | August | Price |
|---|---|---|---|
| One year | 262 | 487 | Every barrack place gives a reservist each autumn |
| Two years (history's choice in August 1936) | 375 | 544 | Half as many reservists, a third of a class more under arms |

- **Officers** are a number: 6,553 in 1935 [S]. A division needs 330 in peace [ours] and 518 in war [S]. Schools give 3,000 a year, more two years after places are paid for [ours]. Germany starts at 73 % of need. Under 70 % a division
  trains at half speed (331 instead of 487 in August if it has also given half its cadre away), and its orders take a quarter longer in the field.
- **The autumn order,** signed by 1 April for 1 October. Each new division needs a town with barracks, guns and lorries ordered, and one or two parents that give it half or a quarter of their cadre each. Twelve thin divisions, or four good ones
  and a longer apprenticeship: that is the central choice.
- **Reserves.** `trained[born]` counts men who have served. Reserve divisions exist only as far as trained men, officers and weapons do, best first. Nothing appears because its date has come.
- **Exists:** `Economy::Formation`, `Policy::raise`, cadres and rest, establishments by date (nation 67886fb, 3e3bfd9), `recruit()`, `State::Mobilising`. New: officers, reservists by year, towns, patterns of 1935 to 1938.

### 4.7 Mobilisation

| Step | What | Time and price [ours] |
|---|---|---|
| Peace | Half to two thirds of the men | |
| Cover | Frontier divisions filled, works manned | 1 to 3 days; neighbours see it the next day |
| Partial | Chosen corps | 3 to 6 days; the men leave the works |
| General | Everybody; reserve divisions form | Active 2 to 4 days, then 6, 10 and 15 to 20 by wave; 5 % of the workers in arms and mines for each week it lasts, and the harvest in August |

`data/oob/mobilise.tsv` has nation, wave and days **from the order**, for both starts, and replaces the dates in `available`. `armies_1936.tsv` gives first values (Germany 10 to 20 days, 36 to 43 divisions, confidence low). Standing down takes two weeks.
A second general call-up within a year costs comfort. A secret call-up under the name of an exercise brings a fifth of the men and is noticed with an even chance each week [ours].

### 4.8 Cases: wishes that become work

A **case** wraps today's `Hq::Directive`, `consider` and `approve`: against whom, forces, cover on the other fronts, the day, and jobs with days: trains planned, dumps, bridging gear, airfields, frontier roads. Jobs are drawn on the map, neighbours can see them,
and they lapse after three months without work.

- A target month on a question opens its case. The staff keeps two fresh, a third at the price of drill in one army. **Plans age:** after 90 days a case does not know new divisions, and reworking it takes a staff three weeks [ours].
- Any case can be improvised; the sheet lists what is missing. The real march into Austria was of that kind.
- Hand-made intentions are needed for the Rhineland, Austria, Czechoslovakia (*Green*), Poland (*White*, from `plans.tsv`), cover in the west (*Red*). For all others the staff plans by itself.

### 4.9 Exercises

- **Drill.** About 25 real training grounds with a yearly capacity [M]. A division there practises one thing: with tanks, at night, across a river, against works, in woods. It keeps four. The effect is behaviour in the company battle, never a percentage, so a drill comes only when combat can show it.
- **The manoeuvre,** 1 to 25 September, 2 to 8 divisions, two parties on real ground, three to five days. A battle in `src/sim` with the flag `umpired`: men put out come back in the evening; breakdowns, fuel and trampled fields are real. He leads one side. It ends in a judgement counted from
  the battle ("tanks ran ahead of their infantry in 9 of 12 attacks"), a drill for the winter and perhaps a new demand on a weapon. Mark: Mecklenburg, September 1937, decided on the fourth of seven days by the 3rd Panzer Division [S].
- **It hangs on combat:** `sim::Side` is still {Germany, Poland} in every tree, and here both sides are German. **Fallback:** a cut-out copy of the campaign, two corps by the theatre's rules, three days at map speed in ten real minutes, companies drawn as stands, the same umpires' page.
- **The staff war game.** The campaign is copied; foreign troops stand where our *reports* put them; war is declared; 60 days run with several seeds in the background. The answer is a range ("the ring round Prague closes on day 11 to 19; the Saar breaks on day 16 if France
  attacks"). It costs a staff three weeks and is handed over on its due day, however fast the computer is. It is wrong where our files are wrong; that is the lesson. How many seeds it gets depends on the speed measured in step 1.

### 4.10 Spain

The rising is an act of Spanish officers, likelier month by month, the middle in July 1936. Until step 7 Spain is a front line moved month by month by the aid of both sides, with a spread, and it says so on the map. He decides what goes: nothing, transport aircraft, an air group of about 100 aircraft and 5,000 to 6,000
men [S], and when it comes home. Price: crews, aircraft, fuel, alarm in Paris and London. Return: ore, crews with experience (`Wing::quality`), honest reports on weapons. Its targets are not his to choose, and bombing towns is not on offer. If a legion is there, the record tells what it did: Durango, Guernica.
Killings behind both fronts are told either way.

### 4.11 Papers, echoes, record

`app::Paper`, the tray and the standing answer exist. New: texts in `data/states/papers.tsv` with named conditions, and `Echo {cause, from, until, condition, text}` in the save. Rules for every writer:

- A paper that asks for a march names the people whose country it is, and does not list gold, arms or factories among the reasons.
- No clean army. Generals objected on timing and risk, seldom on morals, and the text says so. Blomberg fell over his marriage and Fritsch over a false charge; whether their doubts of November 1937 were the reason is disputed.
- No annexation is called a success, and there are no parades as a reward. After a march the first page is the bill, and on top of it the record of the first weeks.
- `facts.tsv` gets at least one row a month from January 1936 and the column `needs`. What the state did at home is told in every world. What it did in Austria or the Czech lands is told as this war's only if it holds them, otherwise as "in history, not in this war".

## 5. How governments decide

New library `src/states/`: no graphics, files or clocks, integers only, owned and saved by `Campaign`. It steps every morning at six and reads a **view**: what *that* government believes (`Report`, not the truth). It returns acts the campaign knows: protest, call up,
guarantee, offer, yield, `declare`, `settle`. It replaces `meets()`, which searches English sentences for country names and takes what it cannot judge as true. **One table of questions, one mechanism.** No crisis has code of its own.

### 5.1 Answering somebody's move

    firm = will + stake + word + alarm + deed + company − fear − trouble + temper      (points, all sizes ours)

| Term | Size | From |
|---|---|---|
| will | France 25, Britain 5, Austria 20, Czechoslovakia 35, Poland 40, Italy 10 | Readiness to fight at all. Changes only through events with a size in the data: a broken signature +15 in Britain, +5 in France; a new claim after a settlement +10 in Britain |
| stake | 0 to 50 | Its existence 50, its own frontier land 40, a buffer at its border 25, an ally elsewhere 20, others 5 to 15 |
| word | 0 to 20 | Alliance or guarantee 20, a looser pact 5 to 12. Nothing if it has just backed out of the last one |
| alarm | from 0 | What it has learnt about the claimant; starts at 10 in Paris and 6 in London. See 5.4 |
| deed | 0 demand; 10 deadline, or marching where nobody resists; 25 attack; 35 attack with an accepted offer on the table | What is being done |
| company | ±15, 25 if that ally is already fighting, −25 if all partners press it to give way | The power it leans on. Two passes in a fixed order |
| fear | −5 to 35 | 15 + 10 × log2(their strength / ours after 30 days), as its own staff believes. This can be bluffed |
| trouble | 0 to 20 | Caretaker cabinet 8, elections within 60 days 4, run on the currency 3, another war 10 to 20 |
| temper | spread 7 for each government and world, 4 more for each crisis | Drawn from the seed. **No draw by the day or the week** |

| Rung | From | |
|---|---|---|
| Protest | 10 | |
| Cover | 25 | Frontier manned |
| Partial mobilisation, trade stopped | 42 | |
| General mobilisation | 55 | It now names a deadline |
| War | 75 | Twenty points above mobilising. **The deed closes that gap:** two mobilised sides can face each other for days, as in September 1938, until somebody marches or ignores a deadline (+20) |

- The attacked fights at 60 or more, and below that yields what is asked.
- **It judges again only when something it can see changes:** a call-up, an ally's word, a deadline, troops at the border, new terms. Test: change nothing on the map and no stand changes. Loading a save changes nothing either; another force or offer does.
- **Who calls a conference.** A power below 55 that sees two others ready to fight and whose `dread` of a general war is 60 or more offers to mediate. Britain starts at 80 and loses 35 with a broken signature. So Munich has an author, and there is hardly a second one after Prague.
- **Every stand is told in one sentence** made of its two largest terms: "France waits for Britain; elections in six weeks." `out/states --why 1938-09-24` prints every sum for us.

| Case, worked | will | stake | word | alarm | deed | company | fear | trouble | firm | Chance |
|---|---|---|---|---|---|---|---|---|---|---|
| France, Rhineland, three battalions over the river | 25 | 25 | 10 | 10 | 10 | −15 | 10 | 15 | **40** | mobilises: 3 % |
| The same, twice the force with tanks | 25 | 33 | 10 | 10 | 10 | −15 | 10 | 15 | **48** | 19 % |
| The same in autumn, a cabinet with a majority | 25 | 25 | 10 | 10 | 10 | −15 | 10 | 6 | **49** | 23 % |
| Austria, March 1938, left alone by Italy | 20 | 50 | 0 | 15 | 25 | −15 | 35 | 15 | **45** | fights: 3 % |
| Austria, early 1936, Italy undecided | 20 | 50 | 0 | 15 | 25 | 0 | 30 | 15 | **65** | 73 % |
| Britain, demand for the Sudetenland | 5 | 15 | 0 | 21 | 0 | 0 | 15 | 5 | **21** | protests, and mediates |
| France, the same, Britain giving way | 25 | 20 | 20 | 21 | 0 | −15 | 20 | 5 | **46** | calls up some; all: 13 % |
| Prague, border land, pressed by its partners | 35 | 40 | 10 | 25 | 0 | −25 | 25 | 10 | **50** | refuses: 11 % |
| Prague, the same, France standing | 35 | 40 | 10 | 25 | 0 | 15 | 25 | 10 | **90** | refuses |
| France, attack in spite of an accepted offer | 25 | 20 | 20 | 21 | 35 | −15 | 20 | 5 | **81** | war: 77 % |
| Britain then, with France fighting | 5 | 15 | 0 | 21 | 35 | 25 | 15 | 5 | **81** | war: 77 % |
| Britain, Poland attacked, after Prague and a guarantee | 20 | 15 | 20 | 43 | 25 | 15 | 12 | 0 | **126** | war, certain |
| Britain, Munich kept, but a new claim on Poland | 15 | 15 | 0 | 33 | 25 | 0 | 12 | 0 | **76** | war: 55 % |
| Poland, asked for Danzig and a road, guaranteed | 40 | 40 | 20 | 20 | 0 | 15 | 20 | 0 | **115** | refuses |
| Poland, Danzig alone, no guarantee, pressed by the West | 40 | 30 | 5 | 15 | 0 | −15 | 15 | 0 | **60** | even |

What changed in 1939 was the broken promise. Britain's sum rises by 50 between the last two British rows, and none of that comes from a date.

### 5.2 Acts of its own

Each power has a few **acts** in `data/states/acts.tsv`: what, against whom, the facts it needs, the facts that make the world "like history's", the likeliest month, the aim. A misspelt fact stops the program.

    urge = aim + want + chance − fear − unready − burden + 12 × likeness × nearness        weekly chance = 1 / (1 + e^((60 − urge) / 5))

Urge 60 acts in half the weeks, 50 in 12 %, 45 in 5 %, 40 in 2 %, 35 under 1 %. **Likeness** is the share of the row's listed facts that hold, squared. **Nearness** is 1 in the likeliest month and 0 at nine months either way. So a date is a leaning of 12 points at most, and it dies
when the world has changed. It is shown as a term of its own in `--why`. Only `aim` may be fitted, with the reason written beside it. Calendars that are real may appear: elections due by law, harvest, campaigning weather, the end of a treaty, the October class.

**Offers** (Moscow, Warsaw, Rome): each side weighs what lies on its table and chooses softly, with chances in proportion to e^(points/10). Moscow in a world like 1939: Germany 55, standing alone 42, the West 37, so 70 %, 19 % and 11 %. The West gains 10 if Poland grants
passage and 8 if its envoys may sign [ours].

### 5.3 The Chancellery

It is a government like the others, with aims in this order: Rhineland, Austria, Czechoslovakia, Poland, the west, the east. It sees risk at 0.6 of what the Foreign Office reports [ours]. Its urge rises as the others arm and the currency runs out. It sends a paper of state three to ten weeks ahead.

- The player's own questions lead. The Chancellery presses only for what he leaves lying.
- **Sign,** with the force he chooses. **Bring forward.** **Delay** by one to six months, granted if TONIGHT shows real gaps. **Refuse:** the claim comes back after four to nine months, and nobody overrules him. No answer means go on, so somebody who answers nothing lives through something like history.
- Refusing solves nothing it is about: the purse goes on running out, and forces must be cut. That was the regime's own trap. No text pretends that the state is better for it.
- **Calling off** is possible until the evening before. The price is real: men sent home, a case to be reworked, a year in which others fear us less (fear −5) and the alarm stays.

### 5.4 Alarm, and how the others arm

| Event | Paris | London |
|---|---|---|
| Rhineland entered | +8 | +6 |
| Austria annexed; more if there was fighting | +8; +8 | +12; +8 |
| A demand with troops behind it | +6 | +6 |
| A new claim within two years of a settlement ("the last") | +6 more | +9 more |
| A signature broken by taking more land | +20 | +25 |
| Battleship beyond the naval agreement | 0 | +6 |
| Air group in Spain | +3 | +2 |

It fades by half a point a month, not below its start. All sizes [ours].

**Programmes** replace the calendar in `nations.tsv` (`Schedule::on`): a government votes one, pays for it, and sees output after 9 to 18 months. It runs at 70 to 150 % of its base pace, by alarm and by divisions seen at its border [ours], so a Germany that arms fast meets
fast armers, and waiting is not free. Marks: France, 14 thousand million francs over four years, voted on 7 September 1936 [S]; British equipment and stores for the services 42.6, 60.7, 104.2, 182.2 and 273.1 million pounds, years to March 1935 to 1939 [S, Postan; this is not all of defence spending].

### 5.5 The crises

Steps: **demand, stands, call-ups, climax, then settlement, retreat or war**, and 30 days after it. His moves, each with hours and price: raise or lower the terms, set or move the day, call up, march to the border openly or by night, a conference, a sealed order, accept, call off, attack.

| Crisis | Triggered by | Who weighs what | What can come out | Likeliest here | History |
|---|---|---|---|---|---|
| **Rhineland** | His case, or the Chancellery once the French Chamber has voted the pact with Moscow | France: a frontier, against a caretaker cabinet and a staff that overrates us. Britain: no interest in fighting. Poland: keeps its alliance, sees no case for it yet | Stays and holds; France mobilises: back over the river or a hopeless war; left alone: no works in the west, no cover for any later case | Entered and kept, spring 1936 | 7 March 1936: 19 battalions, three over the river. The Chamber had voted on 27 February, the Senate only on 12 March |
| **Spain** | The rising | Paris, Rome, Moscow: aid against risk | A short war, a long one, the Republic lives | A long war | July 1936 to April 1939 |
| **Austria** | His case, pressure from inside, a vote called in Vienna | Italy: Ethiopia, sanctions, the ties to Berlin. Vienna: alone or not | Treaty and slow pressure; unopposed march; a few days of fighting; called off because Italy objects | Unopposed march, winter to spring 1938 | 12 March 1938 |
| **May alarm** | Trains near the Czech border, real or imagined | Prague: its works need time | Reserves called early: +3 alarm, better manned works; or nothing | A false alarm, in one world of two | 20 May 1938 |
| **Sudetenland** | Demand for autonomy, cession or occupation | Prague looks to Paris, Paris to London; London dreads a general war and mediates. Moscow acts only if France does and Romania or Poland lets it through, which is rare | Cession by zones; war with Czechoslovakia alone; with France, or both; called off | Cession by zones, summer to autumn 1938 | 30 September 1938 |
| **Teschen, southern Slovakia** | A settlement at Prague's cost | Poland and Hungary: is it safe now? | They take their share or stay out | Taken | October and November 1938 |
| **Prague, Slovakia** | A settlement lies behind; the Chancellery wants the rest | London and Paris: the signature | Occupied without a shot; left alone | Occupied, winter to spring 1939 | 15 March 1939 |
| **Memel** | German demand | Lithuania is alone | Yields | Yields | 22 and 23 March 1939 |
| **Guarantees** | A broken signature, or a claim on Poland | Britain: will and alarm | Poland and Romania guaranteed; or no promise | Within weeks of Prague | 31 March 1939 |
| **Moscow** | An offer from either side | Safety, time, land, trade; distrust of the West after Munich | Pact with Germany; alliance with the West; neither | Pact | 23 August 1939 |
| **Danzig, Poland** | Offer, then demand | Poland: independence. The West: its word | Refusal, then war with both powers, one or none; rarely a second conference; left alone | War with both, 1939 | 1 September 1939 |
| **Others among themselves** | Their own acts | The same rule, no ladder on screen | Albania, Baltic bases, Finland, Bessarabia, Transylvania | In history's order | 1939 to 1940 |

**Italy at the start wavers**, and does not stand firm behind Vienna. On 6 January 1936 Mussolini told the German ambassador Hassell that he would not mind if Austria became in practice a German satellite, formally independent [S]. The player gets Hassell's report, marked as one man's account.
If London and Paris drop their sanctions early, Rome may still cover the Brenner, and Austria then fights.

**The Landespolizei:** some 28,000 armed police already stood in the zone. `units_1936-01-01.tsv` has them as three brigades. They are part of why French staffs counted so many Germans, and they are on the map before March.

### 5.6 What the library does, and what it is worth

`src/states/` runs these rules (`out/states`, `out/test_states`). Without a map it looks at rough armies (`src/states/rough.hpp`, `data/states/rough.tsv`): Germany's growth is set after what nation's economy of 1936 gives, the others' is ours times the pace the
governments vote. The Chancellery decides for Germany. 2,000 worlds (commit 88adecd4, seeds 20001 to 22000; the aims were fitted on others):

| Event | Happens in | 10 % | Middle | 90 % | History |
|---|---|---|---|---|---|
| Rhineland entered | 100 % | Feb 36 | Mar 36 | Mar 36 | 7 Mar 36 |
| France mobilises over it | 4 % | | | | no |
| Austria | 99 % | Aug 37 | Feb 38 | Aug 38 | 12 Mar 38 |
| Settlement over the Czech border land | 82 % | May 38 | Aug 38 | May 39 | 30 Sep 38 |
| War with Czechoslovakia | 17 % | Jun 38 | May 39 | Aug 40 | no |
| Prague taken | 79 % | Sep 38 | Dec 38 | Oct 39 | 15 Mar 39 |
| Guarantee to Poland | 89 % | Jul 38 | Dec 38 | Oct 39 | 31 Mar 39 |
| Pact with Moscow | 48 % | Mar 39 | Jul 39 | Sep 40 | 23 Aug 39 |
| War with France or Britain | 95 % | Feb 39 | Sep 39 | May 41 | 3 Sep 39 |

The three dates are those of the worlds in which it happens. That war begins over Poland in 75 %, over Czechoslovakia in 14 %, over Memel in 5 %. Before 1939: 8 %. Between April 1939 and May 1940: 61 %, August to October 1939: 24.9 %, a hair under its mark of 25. None by the end of 1941: 4.6 %.

**From 1 September 1939 on the real map** (`out/govern`, commit 96610797; 40 wars, seeds 2000 to 2039, 150 days, the governments deciding, the player's Germany doing only what it began with):

| Event | By the timeline, as before | Governments, leaning 100 % | Governments, leaning 0 | History |
|---|---|---|---|---|
| Britain and France at war with Germany | 3 Sep | 3 Sep in all 40 | 3 Sep in all 40 | 3 Sep |
| The Soviet Union attacks Poland | 17 Sep, always | 16 / 18 / 22 Sep | 18 / 21 / 24 Sep | 17 Sep |
| Poland's last resistance ends | 28 / 30 Sep / 2 Oct | 30 Sep / 2 / 5 Oct | 1 / 4 / 8 Oct | 6 Oct |
| Moscow asks the Baltic states for bases | not in it | 29 Sep / 3 / 6 Oct | 2 / 5 / 11 Oct | 24 Sep to 10 Oct |
| Moscow asks Finland | not in it | 2 / 7 / 10 Oct | 2 / 7 / 14 Oct | 12 Oct |
| War between them | 30 Nov, always | 82 %: 21 / 25 / 28 Nov | 82 %: 22 / 25 Nov / 1 Dec | 30 Nov |
| Karelia lost: overrun, or given up in a peace | not in it | 42 %, 4 Jan; 22 %, 22 Jan | 52 %, 6 Jan; 25 %, 22 Jan | peace on 12 March |

10 % / middle / 90 % of the wars in which it happens. The column of the timeline was measured some hours earlier, on the map before this one. **What was put in:** a power that will fight waits two days before it declares war, so the 3rd of September is chosen; that Britain and France come in at all follows from the sums. The aims for the Soviet entry, the bases and Finland were fitted to history's dates. What came out is the spread, and that it holds with the leaning at 0.
The declarations and the Soviet entry lie where they lay; what was one day now has a spread, and nobody marches because a date has come. Poland holds out two days longer than with the timeline,
since the Soviet Union comes a day later in the middle. The leaning moves the Soviet entry by three days and hardly anything else. **Finland falls too fast:** that is the theatre's winter, forest and works (campaign), not the governments. For the same reason Moscow seldom comes to the point of talks.

**What this proves, and what not**

- *The months prove little.* Eight aims were fitted to them. The order Rhineland, Austria, Czech lands, Poland is partly built in: each act names what must have come before.
- *The answers of governments are the finding.* They use no date, and the sums of section 5.1 come out of the data within twelve points, most within five.
- *No hidden script.* With the leaning at 0 and the aims untouched every event keeps its likeliest outcome (test): Austria 97 %, the border land settled in 63 % and fought for in 34 %, war over Poland in 52 %, over something else in 26 %, none in 21 %. Everything comes about a year later.
- *The leaning dies, and by chance, not by a rule.* Settlement kept and no new claim: a British guarantee by June 1939 in 15 % of 161 worlds. It was none of 161 as long as the act named a broken settlement as its condition, which was a script in disguise. Now it asks only for peace between Britain and Germany, and Britain gives its word out of alarm: what alarms it, a broken signature most of all, does the rest.
- *Weak.* The pact comes too seldom, since Moscow often has not made up its mind when the war begins. Yugoslavia is attacked in 15 % only: rough.hpp ends the Greek war in weeks. The pogrom of November 1938 and all of the record stay outside, as decided.

**How much of the 95 % comes from the fitted aims?** The aims were made worse on purpose (`--shake`, every aim of every act moved at random by up to so many points, anew in each world) or thrown away (`--even`, one and the same aim for every claim of the Chancellery; commit ec560ced, 1,000 worlds each; their seeds were not written down):

| Aims | War with a Western power by the end of 1941 | of it over Poland | before 1939 | Middle |
|---|---|---|---|---|
| fitted | 94 % | 73 % | 9 % | Sep 39 |
| moved by up to 5 points | 88 % | 67 % | 8 % | Sep 39 |
| moved by up to 10 points | 75 % | 54 % | 9 % | Sep 39 |
| all of them 10 | 23 % | 15 % | 1 % | Sep 40 |
| all of them 15 | 79 % | 60 % | 6 % | May 40 |
| all of them 20 | 98 % | 74 % | 16 % | Jul 39 |
| all of them 25 | 99 % | 71 % | 32 % | May 39 |
| all of them 20, no leaning | 93 % | 63 % | 8 % | May 40 |

So the eight fitted numbers are not needed for the war: one number does nearly the same. But that one number carries it. How strongly the Chancellery wants what it wants is put in, not found: at 10 there is mostly peace until 1942, at 25 war comes a year too early. What the rules add is over what the war breaks out,
who comes in, and that a state which goes on claiming meets it sooner or later. "95 %" is therefore a statement about this Chancellery, not about Europe.

**And about these armies.** On the real map of 1936, with nation's economy and the others' armies growing out of their causes (`out/peace`, nation's 12 runs to 1 July 1940, in its branch), France could put 88 divisions into the field in thirty days in January 1936 and Poland 50, where rough.hpp has 72 and 37; Germany 30 against 38.
The order of things is the same (the Rhineland in March 1936 in most, Austria in 11 of 12, the Czech border lands by agreement in 9), but war with the West had come in 4 of 12 by July 1940, where rough.hpp has it in seven worlds of ten by May 1940. Nation's next 24 runs, to the end of 1940: war with the West in 14, over Poland 8, over Czechoslovakia 5, over the Rhineland 1. Small numbers; but that the 95 % does not carry over is plain. The marks
of section 8 belong to the rough armies until they have been run on the map, and no aim is to be fitted before that.
**Moscow on that map.** It was reported that Moscow hardly ever makes its pact there. That was a reading of logs in which its choices were not printed. 22 worlds run again with them (commit ddbc8fef, seeds 1 to 22, to the end of 1940): Berlin claimed Danzig in 9; Moscow had made up its mind before any shot in 5 of these, and took the pact in 3. The rough armies give 57 in 100. So the pact is not the fault.
What was wrong is what Moscow does without one: it declared war on Germany days after France in 46 of 100 worlds, on the rough armies too, where no mark counted it. Section 5.5 says that Moscow acts only if Poland or Romania let its troops through, "which is rare", and no rule said so. Now that weighs 20 points against it until it has a border with
Germany (`troubles.tsv`; the size is ours, not fitted to a date), and it joins in 21 of 100. All that hangs on the size is this one number: 44 without it, 36 at 10, 21 at 20, 1 at 40 (1,000 worlds each); the pact stays at 45, and no mark of section 8 moves by more than half a point. The marks of section 8 hold and no aim was touched.

**What building changed in 5.1 and 5.2**

- The will is two numbers: for its own land and for another's (Poland 40 and 10). One number made Poland march for the Rhineland.
- Company counts only for whom the case concerns: a word, or a stake of 20. The ally counts as standing at 55, and against force only if he would fight; below 42 he "does not move". Before anybody has moved everybody takes the others to be sitting still. Without that Paris and London talked
  each other into war over nothing.
- Where the target does not resist, the others see a march, not an attack (deed 10), and nobody has asked for help (company −15). So Austria and Prague pass and Poland does not.
- An alliance that was not kept is none: after a settlement at a country's cost the old promise to it is worth nothing for good, and its will falls (Czechoslovakia by 45).
- A pact binds the one who signed: Moscow's after August 1939 takes 45 points off any quarrel with Berlin over others.
- Governments do no more than answers what they see: the border manned against a demand, reservists against reservists, everybody when a day is set.
- The claimant heeds six tenths of his diplomats' warnings, and each warning that did not come true makes the next count a fifth less. A demand is judged by what a demand would bring, not by what an attack would. Impatience grows by six points a year without a gain.
- The day a great claim sets is one on which an army can march: May to September.
- What it wants before it goes: the defender and a third, and half of all others it concerns for the other borders. That is what makes 1936 too early for Austria, without a date.
- **An attack made to get at somebody else** (Norway, because of Britain): the enemy it is aimed at counts whole, not a quarter as one against whom troops stand anyway. And what was taken only to get at an enemy is no pause before going at him: Norway, taken in April, used to cost the season for the west.

### 5.6a The attack in the west

The rows of `timeline.tsv` for 9 April and 10 May 1940, 6 April and 22 June 1941 do nothing in a game with governments: `load.cpp` takes everything out of the timeline that does not happen on the first day or come from outside the map. Whether Germany attacks France is a decision of its government, once a week a chance, out of what its general staff reports
every morning (`src/campaign/resolve.cpp`, `Campaign::prospect()`; `States::urge()`):

| Term | What it is | Size |
|---|---|---|
| odds | Two ways: through Belgium, the Netherlands and Luxembourg, or straight over the border. Four fifths of its strength, with those at school or on leave, against the **thinnest place** of the French border on that way (eleven squares wide), counted three times, three tenths of all the others, and on the first way six tenths of the neutral armies. What stands at the place counts with ground, trenches, training and works, and works also by themselves; the others have left theirs when they come; a great river two and a half times | 20 points for each time it is twice as strong; the worse way gets 40 off |
| its own divisions | Men, tanks, shells, rest, against what they would be when whole | half a point for every hundredth missing |
| summer | Whether the ground is dry and how much of it is left | from 15 off in winter to 10 more; it thaws from the middle of February to the end of April, and from August on there is too little left |
| time | Whether the odds will be better or worse in five months, by who is being raised on both sides; and how long nothing has happened: from the 300th day after its last gain on a point for every twenty days, for a war that stands still is one that the blockade wins | up to 8 either way; up to 20 more |
| aim and want | As for every act | 21, and some 21 |

All sizes are ours. **What the date was used for:** the aim is chosen so that in our own wars the middle falls into May 1940, as it does in the table below. The spread is not. (Between f1439cf1 and f21d1708 the middle was 25 April, and this said May all the same.) No month is in it, and no leaning towards history (`month` in `acts.tsv` counts only in worlds without a map).

**One resolve, one build-up, one way** (`struct Resolve`, saved). When it is resolved the armies have 28 days: they are shared out along the border of those who will be attacked, 80 divisions and more, by rail, in a `Deployment` of their own with the day; those that only guard stand in another, without one, so nobody takes an attack on Denmark for one on France. The way, the place and the
day stay what they were, whatever the odds say later, until it has begun and is over, or what it rests on has gone; while one is prepared or under way there is no second against the same enemy. Fast armies go to the thinnest place and then make for the capital; an army before the works joins in when it has by itself one and a half times what lies before it, works and all (`opposite()`): sixty divisions used to storm Lorraine because the whole German army was stronger than the French. Where the attack goes through somebody at another, the other's armies count on that border too when the armies are shared out, so more of them go there. An army sent against a small country goes at nobody else (`Hq::only`): those who had taken Denmark used to march into France, with no war council asked. A staff that has nobody to send says so, and the matter rests for two months.
It is the same for every war of a government, from 1936 too, and for every act that is an attack: Norway and Denmark, the Balkans, the Soviet Union.

**What the staff can spare.** Armies with another enemy before them (within 320 km by land, and no friend of the first) do not count for the west, nor half of what that enemy has if fewer stand there. A Soviet Union that goes to war with Germany in the winter takes nine points off.

The way straight over the common border is no act of the German state any more: since 23 December 2026 it is an ordinary case of the rule for everybody (docs/campaign.md, "Everybody may attack"), which takes 40 points off while the way through Belgium is better.

**With nobody at the table** (France led by its staffs, governments and general staffs everywhere; commit 83a0f3ec, seeds 201 to 208, 340 days, to 5 August 1940):

| | our wars, 8 | before weeks of battle tired anybody: f21d1708, seeds 201 to 216, to the end of 1940 | history |
|---|---|---|---|
| It comes | in 8 of 8; 10 April to 16 May 1940, 7 May in the middle | in 16 of 16; 4 April to 9 June | 10 May |
| Which way | through Belgium, the Netherlands and Luxembourg | the same | the same |
| Paris taken before the armistice | in 2 of 8, on days 18 and 23 | in 7 of 16, days 11 to 47 | on day 35 |
| Armistice | in 7 of 8, after 44 to 87 days, 75 in the middle | in 16 of 16, after 38 to 65, 50 in the middle | after 43 |
| French dead and wounded | 306,000 (149,000 to 361,000) | 459,000 | some 340,000 (PLAN-strategy.md: 205,000) |
| French prisoners | 447,000 (237,000 to 950,000) | not written down | 1.9 million, most of them after the armistice was asked for |
| German dead and wounded, less what Poland cost | 335,000 (196,000 to 437,000) | 385,000 | 156,000 |
| Poland in the same rules: Warsaw; its end; German dead and wounded | day 26; day 31; 43,000 (4 wars, seeds 1 to 4) | | day 28; day 36; 46,600 |

Eight wars are few: 7 of 8 may be anything from half to all. The yardstick wants France out in 35 to 65 of a hundred within 90 days; that is not reached. The Germans still pay twice what they paid, and Paris seldom falls before France asks: it asks when a third of its army is gone, for then
Italy comes in, and another war takes 20 points off its firmness.
Not fitted to it: the day of Paris, the armistice, the losses in France. Fitted: the aim (21, so that it comes in the spring); `kMass`, `kHere`, `kComes` of resolve.cpp so that round Belgium comes out a little better than even in May; and what an hour of battle leaves behind (`kSpends`), which was looked at with
4, 5, 6 and 8 on these same seeds, with Poland beside it. No new seeds have been looked at since. With 5 France was out within 90 days in 15 wars of 16, seeds 201 to 216, and in the last after 129.

**What a player of France can do** (orders given by a program, no window; to 5 August 1940, the row of the old state to 26 August):

| He | Commit, seeds | Paris | Armistice | French dead and wounded / German |
|---|---|---|---|---|
| leaves them to their staffs | 83a0f3ec, 201 to 208 | in 2 of 8 | in 7 of 8, day 75 | 306,000 / 335,000 |
| sends 26 divisions to the Belgian border in January, says yes to his general staff, keeps twelve in reserve that go at whoever has come through, and signs no armistice | 83a0f3ec, 201, 203, 205, 207 | never lost | none | 262,000 / 328,000, and 216,000 prisoners; 90 to 100 divisions stand on 5 August |
| does nothing: his armies wait for him | 300600f6, 201 to 208; not measured since | in 8 of 8, day 18 | in 8 of 8, day 32 | 336,000 / 226,000 |

So whoever leads France well holds it now, four times of four. Until f21d1708 the same orders, with digging all winter, ended with five or six divisions left in August.

**Why a France that did everything well still lost** (f21d1708, seeds 201 and 203, every division followed day by day):

1. *Nobody got tired.* The German army stood at 97 to 98 % of its men through the whole summer: some 225,000 of 232,000 lost were made good in the line, by the next evening, and a division that had fought for weeks was as good as a fresh one. A defender wears an attacker down, so that he can hold him; here that was impossible.
   Now an hour of battle leaves something behind that only weeks out of the line give back, and men from the depots join a division there. It is the same for every country, and Poland, which is over in a month, hardly changes by it.
2. *Trenches were paid for twice.* The depth of a trench lowered the defender's losses and raised the attacker's as well, so the Germans lost too many before works and too few in the open, where 70 to 86 % of the French fell. Now what a defence costs is what it can shoot with (`kFire`).
3. *Few of them fought.* 5 to 20 of 97 French divisions touched the enemy on a day, 40 to 70 had none within 64 km, and 70 to 88 ended shut in. That is only partly better.

*Tried and left out:* a line that is turned and falls back in time by its staff's own judgement, on a line it finds for itself 50 to 100 km behind. In 5 wars in which the attack came (seeds 201, 204, 206 to 208, kSpends 5) France lost more men, 444,000 against 377,000 in the middle, since whoever goes back has no trench, and was out after 53 days against 64. In three
more the attack did not come at all, and why is not known.

**What a French player hears of it** (`out/test_still --alarms France 330 16`, all his armies patrolling; commit f1439cf1, before the general staffs were there; seeds 1 to 16, and it had come by 27 July in 12 of them): in 10 of the 12 wars in which it had come by 27 July his patrols speak of it, 23 to 28 days before for the first time and four to six times in all. In the other two the armies had gathered by the Dutch border, more than 100 km from any Frenchman, and nobody told him. Of 78 warnings 63 were followed by an attack in the time they spoke of; before the great attack there were eight of nothing in the twelve wars.

**What was wrong until 23 December 2026, and why it is another war now.** Two divisions stood in Paris on the eighth day, in 15 wars of 15. The causes, one by one:

1. *Nobody covered the border with Belgium.* Seventy French divisions stood behind the works all winter, eleven on 300 km beside them, and nobody was sent when it broke. Now every general staff does both (campaign.md, "What a general staff does with the armies it can miss").
2. *Sixty-two German divisions stormed the works from the fourth day on*, because the whole army was stronger than the French one. Now each army before the works asks for its own odds, and more armies go to the border the attack goes over.
3. *What had broken through lived on nothing.* Cut off from its petrol a division on wheels went on at a third of its pace for weeks. Now it stands still, and those near by deal with it.
4. *Those sent against Denmark went on to France.* Now they go for whom they were sent against.
5. With the border covered the old reckoning said "never". It counted the trenches of all France against whoever comes at one place of it; those who come to meet him there leave theirs at home. And men on leave counted as gone.

**What changes it** (`out/test_resolve`, one winter as it stood in February, one seed; run on the work that became d675a129): fourteen divisions into the gap: 2.6 points less, and another place; a French army a quarter better trained: 1.7 less; without its trenches: 1.1 more; nobody in the line at all: 8.9 more; a war in the east: 5.3 less. Points: at 50 a week has one chance in eight, at 40 one in fifty.

**Why it used to stop in France** (see 5.7): army groups stood at Calais because the nearest great town left to take was London. Goals over the sea are none now.

**Wars that never were** (`test_general`, and by hand): the Soviet Union goes to war with Germany in March 1940. The attack in the west is dropped, and after six weeks 45 divisions stand in the east where 18 did on the first day (one war, on the work that became 83a0f3ec, with kSpends still at 5); without the general staff five did, and the Red Army walked to Berlin. It is not enough all the same, for a hundred stay before a France that does nothing: how much each front gets is for the command above. Poland that does not fall soon, and a France that attacks over the Saar in April: Germany attacks in the west all the same, in the spring.

**Whole years** (`out/test_years`, 7 minutes on six threads): France, Germany, the United Kingdom and the Soviet Union, from January 1936 and from September 1939, a player who signs nothing. At every month's end nothing is resolved without its armies, no paper lies on the desk past its day, no army is in a stance whose reason is gone. In the worlds from 1936 war comes over Poland in May 1939 or in September 1940, and the west follows in July 1940, May 1940 and April 1941.

**The same is missing for:**
- *Norway:* the act weighs numbers, not ships. It needs what the navy can carry and cover (`considerVoyages()` has the risk), who holds the coast, whether Narvik's ore still comes, and a landing that the staff leads itself. Today war is declared and nobody lands.
- *The Balkans:* the act follows Italy's war with Greece. It needs prospect() for somebody it is not at war with, and the armies assembled in Romania or Bulgaria: whose land they may stand on.
- *The Soviet Union, 1941:* the same, with a border of 1,500 km (one gap is no measure of it), the summer reckoned backwards from the mud of October, and what stands in the west meanwhile.
- *An offensive of France or Britain against Germany:* prospect() reads it for anybody; there is no act for it.


### 5.6b When the player leads another state

**His state's own acts** lie on his desk for the days of the column `desk` in `acts.tsv` (Germany's have their `lead`); silence is yes. Empty where it is not his government's to decide, and always for a `deed`. Where an act is a choice between offers (Moscow in August 1939) the paper has one answer for each, and the one his government would take holds if he is silent.
In a war that somebody else plays nobody waits for a desk, so nothing changes there.

**Somebody else's war.** When his own government has come to the point of war over it, he is asked at once (`States::Choice::Stand`): on the day his government would have declared war, two days after the first shot, it does so if he is silent. He can put it off once by three days; then his word counts for three quarters for half a year. He can stay out: his word is
broken, for half a year nobody relies on it, the one he left alone never does again, and the others judge anew without him. As long as the war lasts he can change his mind, and `declare()` against an attacker is no attack of his own. An attack on his own land needs no paper.
Tested as France and as the United Kingdom from 1 September 1939: silent, at war on the 3rd as when nobody leads them; staying out, at peace twelve days later while the other one fights.

**The steps before war, in a crisis of others.** His to sign, each with what his government would do as the silent answer:

| Step | When it is asked | Silent | Refused |
|---|---|---|---|
| Call up a part, or everybody | his government's firmness reaches 42 or 55, and nobody shoots yet | done after two days | he goes no further in this crisis, until there is shooting; the others see it |
| Call a conference | his government dreads a general war, and the target has refused | done after two days | nobody sits down; the day set stands |
| Declare war | above | on its government's day | above |

A day by which somebody has to go back is not a step of its own: it follows from a mobilisation against one who has marched. Tested on 150 worlds from 1936, as France and as the United Kingdom: with a silent player the border lands are settled as often as without him (124 of 150), the same conferences are called (89) and there are as many wars (France 53 and 53, Britain 63 and 61).

**Of his own accord** (`could()`, `undertake()`; the page "What we could do", key U): every act of his state whose conditions hold, open attacks and crimes excepted; and in a crisis of others going further than his government. France that mobilises as soon as the border lands of Czechoslovakia are asked for: they are given up in none of 191 worlds instead of 148; it is war in 106, and Berlin lets go in 42.

**His own government would ask for terms** (5.7): his to sign for three days; silence is yes. If he fights on, it is asked again after two weeks. Germany's government never asks (terms.tsv): whoever leads Germany fights on, as before.

**New acts of single states** lie in `data/countries/<ID>/acts.tsv`, taken from `new_acts.tsv` only if they change something. Their luck hangs on their name, so that a new act changes nobody else's war. So far France's promise to Poland of May 1939 (its word weighs 30 instead of 20) and the word not to make peace alone (15 points before it asks for terms).

**The first paper of a crisis of others.** When one begins that concerns him (its stake is 12 or more, he has given his word, or he has signed that it shall not be), he is told and asked how far to go, though his government means to go no further than the border: France in March 1936. Germany's papers stay as they were.

**A deed** comes on history's day in every world in which that state exists, by no urge and no chance. With the purge of the Red Army fixed on 12 June 1937 Moscow takes the pact in 57 of 100 worlds in which it chooses, as before. Nothing reads `purge_1937.tsv` yet: what the army lost weighs here as 12 points of trouble until the end of 1939 and in no division on the map.

**What he has to sign without the questions of the quarter** (`out/govern --start 1936-01-01 --country NAME --papers`, seed 1, 1 January 1936 to 23 August 1939): France 4 papers, the United Kingdom 2, the Soviet Union 3, Italy 4, with up to two and a half years without one. That is what [questions.md](questions.md) is for.

### 5.7 How a war ends

Losses alone do not end a war: Denmark did not fight, France asked for an armistice with half an army left, Finland made peace unbeaten. `data/states/terms.tsv` says what the stronger side is content with, and `States::ends()` who asks for it and when.

**Going on.** firmness = will + stake + what friends in the war give − fear − other wars at home and abroad, as in 5.1, but without alarm and deed: that he cannot be trusted was a reason to take up arms, it is none for believing that they still help. From this goes what the war has done: 6 points for each tenth of the army lost,
12 for the capital [ours]. Nobody asks before a tenth of his army is gone or his capital lost, nor while no enemy stands in his country. No die is thrown; the losses are the news.

| What is to be had | Who asks below | Example |
|---|---|---|
| **Peace over the land that was asked for** | 60 | Finland and the Soviet Union, from the 60th day: Moscow wanted a government of its own in Helsinki until 29 January 1940 |
| **An armistice:** each stays where he stands, the army goes home | 45 | France and Germany |
| **Arms laid down:** the army into captivity, the country occupied, its government perhaps abroad | 30 | Belgium, the Netherlands, Norway, Greece, Yugoslavia |
| **Nothing** | | Poland; the Soviet Union attacked by Germany. It is fought to the end |

A province costs less pride than a country, so for that one asks sooner. A country that would not take up arms when it is attacked (Denmark, Luxembourg: will −25 and −30 [ours]) gives way within hours, and nobody is shot. If the player's state is asked, it lies on his desk for three days; silence is yes.

On rough armies, 1 September 1939 onwards: the Netherlands and Belgium lay down their arms three to four weeks after the attack, France signs three weeks after that. Finland is mostly overrun there within a month, before Moscow is content with less: rough.hpp has no winter and no forest.

On the real map (`out/govern --west 252`, commit 14be8e44; 12 wars of 350 days, their seeds were not written down, the attack in the west on 10 May 1940; Germany's staff leads, and nobody answers the pleas, so they are granted on the third day):

| Event | In | 10 % / middle / 90 % | History |
|---|---|---|---|
| Karelia overrun / given up in a peace | 42 % / 42 % | 7 Jan / 30 Jan in the middle | 12 March 1940 |
| Belgium lays down its arms | 100 % | 28 May / 4 / 10 June | 28 May |
| The Netherlands | 58 %; the others are beaten first | 23 / 26 May / 24 June | 14 May |
| Italy at war with France | 83 % | 8 / 28 June / 9 Aug | 10 June |
| Armistice with France | 50 % | 15 June / 2 / 28 July | 22 June |
| Bessarabia given up without a war / war over it | 58 % / 25 % | 1 July in the middle | 28 June |

**What was put in:** the day of the attack; the prices 60, 45 and 30, the 6 and 12 points and the 60 days, all chosen by us knowing how 1940 went, though not moved afterwards to hit a date. Agreement with history here proves little.
In the other half of the wars France still holds in the middle of August. Why the attack stops there so often is a question to the theatre (campaign), not to this rule. Two mistakes came out in the first of these runs, and are mended: the player's own state declared war on Moscow for Estonia's sake in 58 % of the wars
(it never declares war by itself now, and the secret protocol binds Berlin as well as Moscow), and Romania trusted in the word of a France that was losing its own war (a friend who is losing helps nobody).

**Not there yet.** Peace offered by the stronger side, as in October 1939, and Britain's answer. A line through France: the armistice leaves each where he stands, so the coast is Germany's only as far as its troops have come. The fleet and the empire of France. A player whose own state is beaten: it never asks for him.

### 5.8 What governments have with one another

`src/states/dealings.cpp`; in the interface the button World (`src/campaign/diplomacy.cpp`, `src/ui/diplomacy.cpp`). One pair of countries, one function: `States::tie()` gives the list, the map and the page the same bond (test: `out/test_dealings`, from both ends).

| Bond | When | Reason shown |
|---|---|---|
| at war | they are | |
| bound | the one marched into the other and nobody fought, or it has no government of its own here | |
| allied | each has the other's word (12 points or more), or they fight the same enemy under a word | whose, against whom |
| guaranteed | one has the other's word | the same |
| hostile | an open claim of the one on the other, or alarm of 30 points | the claim, or the heaviest cause |
| friendly | a pact, a looser treaty, or the one looks to the other when in need | |
| wary | alarm of 8 points, or an old quarrel of 10 | the heaviest cause |

**Causes** (`regards()`) are the terms the sums of 5.1 work with: deeds out of `shifts.tsv` as far as their alarm is still there, words given and broken, a common enemy, a claim. What lies between two countries from before is a fact with a source, `data/states/grounds.tsv`.
Pacts not to attack each other that stood on the first day are in `promises.tsv` with size 0: they are told and weigh in 5.8, and not in the crises, which were fitted without them.

**Deals** (`struct Deal`): a word for him, his word, an alliance, a pact not to attack, passage for troops, war at one's side, peace with each behind its border; and without an answer: staying out of a claim, a warning, taking back what was signed. `deals(by, to)` gives those that would change something today, `weigh(deal)` how the other side sees it: a list of terms with a sentence each,
from 0 on it says yes. The page shows that list before anything is signed, without the temper that nobody outside knows; what it calls certain came so in every one of the answers of the walk (more than a hundred). The answer comes after three days. The same question has the same answer for ninety days unless the sum has moved by eight points, and every no makes the next asking four points heavier.

| What follows | Where |
|---|---|
| A word counts in `promised()`: for whoever is attacked, for what others expect, for the paper "War for Poland?" | states.cpp |
| A pact takes 6 points off its signer's will to go against the other over somebody else, unless that one has his word, and up to 6 off his own claims, by `bold`, a third of it if he has broken one already. Broken by an attack: a broken signature, alarm 6 points everywhere | `sum()`, `urge()`, `dealing()` |
| Passage opens the land (`Campaign::allow`); in war the enemy of the guest declares war on whoever gave it | terms.cpp |
| Peace alone: both go home; whoever leaves an ally to fight has broken his word, and troops of that ally leave his land | `Campaign::peaceAlone` |
| Staying out: the claimant no longer reckons with him, the victim stands alone; if it had his word, that is broken | `sign()`, `risk()` |
| A warning makes the claimant reckon with it: at 80 points of firmness if whoever warns has called up reservists, at 60 if they are only words, 7 less for each that was not followed; ten days after the attack it is followed or hollow | `risk()`, `dealing()` |
| Taking back a word: nobody relies on another for half a year, 5 points of alarm with everybody who was promised something | `renounce()` |
| Whoever attacks an ally of his ally is no ally any more | `dealing()` |

All sizes are ours. **For a supreme command:** `mind(deal)` gives what it wants (`wants`, from 6 points on enough to ask) and what it expects to hear (`hopes`); `weigh()` what it answers; `propose()` and `reply()` do it. `minds()` is the present user: once a week each government that fears somebody or fights looks for the one thing it wants most, once a month at most.

**Left out, because nothing in the game would carry it:** money, weapons, raw materials and trade (only the player's country and Germany have an economy that could give or take), and an order to an ally where to attack. Divisions for an ally and a stretch to hold are `Campaign::beg()` in allies.cpp.
No deal gives land or people of a third country, and none is a gain for a crime of a state. The pact of August 1939 stays the act it was (`acts.tsv`, moscow).

**What it does to wars without a player** (`out/govern --country Portugal`, seeds 3001 to 3016 for 330 days from 1939, 3101 to 3108 for 1,800 days from 1936; left `--mute`, when nobody proposes anything: then the war is what it was, bit for bit, `out/same --mute`). The middle day of the wars in which it happens:

| From 1 September 1939, 16 wars | Mute | Governments talk | History |
|---|---|---|---|
| Britain and France at war with Germany | 100 %, 3 Sep | 100 %, 3 Sep | 3 Sep |
| The Soviet Union attacks Poland | 100 %, 19 Sep | 100 %, 19 Sep | 17 Sep |
| Poland falls | 100 %, 2 Oct (day 31) | 100 %, 2 Oct (day 31) | 6 Oct |
| War between Moscow and Finland | 81 %, 24 Nov | 81 %, 24 Nov | 30 Nov |
| Norway and Denmark | 31 %, 28 Apr | 31 %, 28 Apr | 9 Apr |
| Attack in the west | 100 %, 19 May | 100 %, 22 May | 10 May |
| Italy against France | 100 %, 4 Jun | 94 %, 6 Jun | 10 Jun |
| Armistice with France | 100 %, 21 Jun | 94 %, 21 Jun | 22 Jun |
| Italy attacks Greece by 26 July 1940 | 19 % | 6 % | 28 Oct |

| From 1 January 1936, 8 wars, to 5 December 1940 | Mute | Governments talk | History |
|---|---|---|---|
| Rhineland, Austria | 8 of 8 | 8 of 8 | Mar 36, Mar 38 |
| Border lands of Czechoslovakia given, fought for | 7, 1 | 7, 1 | Sep 38, no |
| Prague | 7 | 7 | Mar 39 |
| War between Germany and Poland; with Britain; with France | 5; 5; 3 | 5; 5; 5 | Sep 39 |
| Attack in the west | 1 | 2 | May 40 |
| Belgium in the war before it is attacked | 0 | 1 | no |

What the talking adds: in the two worlds of five in which France stayed at home while Britain went to war over Poland it goes too, most likely because Britain has asked for its word by then (not looked into world by world); Belgium and France are often allies soon after Germany marches; after each step of Germany its neighbours ask Berlin for a pact and Paris for its word, as in the spring of 1938 and of 1939. The attack in the west comes three days later, for the pacts Belgium and the Netherlands ask for.
**Not measured again.** After these two tables three rules were mended, and no long series was run on them: whoever took up arms himself for a third is not "attacked", so his ally is not bound to follow (Belgium had joined France unasked in 17 of 60 rough worlds, and France was beaten by New Year 1940 in 20 of them; now 0 and 0, with France at war in 25 instead of 29); whoever wants nothing of the enemy goes to war for the asking only at 20 points more; and nobody asks a country into a war that this one is deciding about by itself in the first ten days. The line on Belgium in the second table is therefore out of date.

**Do the answers differ?** France from 1 January 1936, four worlds, 1,500 days, the same world led in four ways (`out/test_dealings --story France 1936-01-01 1500 4 6`; when a claim was given, taken or dropped):

| World | Silent | Warns, in words | Warns, and calls up reservists | Stays out of everything |
|---|---|---|---|---|
| 5001 | border lands dropped 7/38; at war 6/39 | the same | the same | given 6/38, Prague 11/38, no war |
| 5002 | given 8/39, Prague 12/39 | dropped 9/39 | dropped 9/39 | given 8/39, Prague 11/39 |
| 5003 | given 7/38, Prague 12/38 | the same | the same | the same |
| 5004 | given 7/38, Prague 12/38 | dropped 7/38, Danzig dropped 5/39 | the same as in words | given 6/38, Prague 12/38 |

So a warning turns two worlds of four, and staying out gives the land away and keeps France out of one war. Nothing is best in all four. Whether men stand behind the warning (80 points of firmness in the claimant's eyes instead of 60) made no difference in these four; a fifth way, signing everything that is offered, was like silence. Four worlds show that something happens, not how often.

What was wrong on the way, and why: France gave its word to a dozen countries (one army stood for all of them: each word now makes the next heavier), Lithuania went to war with a beaten Poland (whoever keeps out of others' quarrels does so then too), Italy made peace the day after it had declared war, and Berlin with a France it had all but beaten (a war that has just begun, and one that is being won, are reasons). No weight was set for one event.


## 6. What is needed as data

Rules: new files dated 1936, every row with source and confidence, nothing marked [M] here entered as "high" before a proper source is read.

| Area | What | State and source |
|---|---|---|
| **oob** | `units_`, `positions_1936-01-01.tsv`, `division_types_1936.tsv`, `armies_1936.tsv` | Germany, France, Poland, Czechoslovakia and Austria are in work there, not yet committed. Next Britain, Italy, Soviet Union; the rest set back from 1939, marked low |
| oob | `raising.tsv`: id, raised, garrison, parents, for every German division to September 1939 | Tessin, Lexikon der Wehrmacht, Müller-Hillebrand I. Ids as in `units.tsv` |
| oob | `mobilise.tsv`; air units and ships of 1936 | Ships follow from launch and commission dates |
| oob | **Czechoslovakia of 1938 to the company, with works by month.** Begin now: without it the best crisis is a menu | 21 infantry and 4 fast divisions mobilised; 264 heavy and 10,014 light works by September 1938 [S]; Fidler and Sluka, vojenstvi.cz |
| **nation** | `data/nation/1936-01-01/`: start, regions, routes with purse and price, choices, events, history | Statistisches Jahrbuch 1936 to 1939 (Mannheim); Tooze, Boelcke, Hensler for steel; the Bundesbank's history of the Reichsbank |
| nation | `regions.tsv`: Austria out of `south`, the Sudeten works out of `middle` and `silesia`, sums unchanged | ours, so that 1939 does not move |
| nation | `designs.tsv`: older models (MG 13, guns of 1918, He 51, Ju 52 as bomber, Do 23); `kDesigns` from 64 to 96 | 49 in use |
| nation | `facts.tsv`, January 1936 to August 1939, at least a row a month, read by a second person | USHMM, Yad Vashem, DÖW, the edition VEJ vols. 1 to 3, Preston for Spain |
| **map** | `europe.lands`, the borders of eight dates laid over one another; the zone; names | OpenHistoricalMap; `DATE` in `fetch.py`, `vectors.py`, `motorways.py` becomes an argument |
| map | Works by year in `forts.tsv` (`begun`, `done`); weather from 1936 | `YEARS` in `weather.py`; the licence of the 20th Century Reanalysis is stated differently by two hosts: settle it before sale |
| **prewar** | `data/states/`: powers, stakes, promises, alarms, acts, programmes, papers, echoes | Sizes ours with a reason in a column; promises from the treaty texts (Avalon) |

**The record must cover,** each row sourced before it goes in: the Nuremberg Laws at work; Marzahn, where Sinti and Roma were interned in 1936; Sachsenhausen and Buchenwald; forced sterilisation; robbery and violence in Vienna, registration of property, the June arrests, Évian; the expulsion of Polish
Jews in October 1938; the pogrom of November, about 30,000 men sent to camps [S], a levy of a thousand million RM [M]; refugees turned away; the Czech lands from March 1939; under `by` the Great Terror, Italian gas in Ethiopia, killings in Spain.

## 7. What peace does to the war

There is no hand-over: `declare()` sets the foes, and the next hour the same divisions fight.

| Built or left in peace | On the day of war |
|---|---|
| Autumn orders, cadres, service | How many divisions, and their `Unit::experience`; how many reserve waves, and when |
| Officers | Delay of orders; whether a stalled attack starts again |
| Drill, manoeuvres | How companies act: infantry with the tanks, crossings by night |
| Models built | Panzer companies with Panzer I or III in them, seen and shot at as such |
| Shells, fuel, ore, rubber | Days of heavy fire; weeks until the blockade bites. Mark: in autumn 1939 60 % of the light and 45 % of the heavy howitzer shells for four months were lacking [S] |
| Works by stretch | `fort` on real squares, bunkers in the battle, holes where none were built; how many divisions the west needs |
| Case and jobs | Troops in start lines, dumps, bridges; or improvised |
| Call-ups on both sides | Who is ready on the first morning. Striking out of an exercise meets border guards; after four weeks of open pressure everything is manned |
| Attachés, aircraft over the border | Which bunkers and batteries are known (`Report`) |
| Spares, crews, Spain | Who flies on day 1 and on day 20 |

**The page of the first day:** the army that goes to war, beside history's of 1939; what we believe of each neighbour; the six echoes that count; the staff's estimate. It praises nobody.

**Other wars.** *France 1936:* out of the zone in days, beaten in weeks; nobody should win it. *Czechoslovakia 1938:* works and a million men, open on the Austrian side; Germany had 46 active divisions and 2,608 tanks on 1 October, 1,468 of them Panzer I [S]. With France and Britain in, a handful
of divisions hold raw concrete in the west. *1940 or later:* everybody better armed. The theatre's rules were fitted on Poland 1939 only: every estimate for another war says so, and no such war is used to fit them.

**After the first shot** the same governments go on deciding: Soviet entry, Finland, Norway, Italy, the Balkans. Both starts use them, and `timeline.tsv` and `answers.tsv` end as rows of `data/states`. The dated armies of oob follow `dated_units.md`: fact for a neutral, plan for an attacker.

**No war:** from 1 January 1942 a closing account is offered: what was built and for what, and what was done to people all the same, by name of country and number. It is no victory. He may play on.

## 8. Marks over many runs

`out/states --runs 400`, the stand-in making Germany's decisions. Ranges [ours]; they are set around history and are never a target for one run.

| Mark | Range |
|---|---|
| Rhineland entered and kept / France mobilises over it | 88 to 98 % / 1 to 8 % |
| Austria annexed by the end of 1938 | 80 to 97 % |
| Czech border land by settlement / war over Czechoslovakia, with or without the West | 60 to 80 % / 12 to 28 % |
| First war with a Western power over Poland | 55 to 75 % |
| that war begins between April 1939 and May 1940 | 50 to 70 % of all runs; August to October 1939 at least 25 % |
| Pact with Moscow, where Moscow has chosen | 55 to 75 % |
| War with a Western power before 1939 | 6 to 15 % |
| None by the end of 1941 | 4 to 12 % |

**Tests that keep it honest**

- *The leaning dies.* Settlement kept and no new claim: a British guarantee to Poland by June 1939 in under 25 %, and not in none.
- *No hidden script.* With the leaning set to 0 and the aims untouched, every event keeps its likeliest outcome.
- *The bridge.* History's choices from 1936 must arrive near the sourced days: 1 October 1938 (46 active divisions, 2,608 tanks, 3,194 combat aircraft [S]) and 1 September 1939 (`units.tsv`, `start.tsv`): divisions and men within 10 %, tanks by model, stocks and floor within 25 %. Where it fails, a rule of 1936 or a weak row of
  1939 is wrong; both are worth knowing.
- *No best road.* Scripted players, 50 runs each: refuse everything; stop at Munich and arm until 1941; strike in 1938; three autumn orders of 24 divisions; only aircraft; all currency for food, or none; Westwall from 1936; war at once on every neighbour. Each must lose something plain, and none may be best at everything.
  **The first three run first,** from the step in which governments decide. All the drafts behind this design claim that purse and programmes close the road of patience. **They have run** (`out/states --road`, 400 worlds each), on rough armies, and the claim is only half true:

  | Road | War with the West by the end of 1941 | Germany's army against France, Britain, Poland and what is left of Czechoslovakia, autumn 1938 / 1939 / 1941 |
  |---|---|---|
  | The Chancellery's | 96 % | 0.42 / 0.66 / |
  | Refuse everything | none | 0.39 / 0.55 / 0.65 |
  | Stop at Munich, arm, claim Danzig in May 1941 | 29 % | 0.42 / 0.65 / 0.74 |
  | Strike in 1938 | 97 %; in 55 % at once over Czechoslovakia | 0.42 in the year it strikes |

  Striking early has its plain price: war with both Western powers, and often Moscow and Warsaw, in more than half the worlds, with an army not half as strong as theirs. **Patience is not punished by the others:** whoever claims nothing alarms nobody, Britain raises no army, and the ratio goes on rising, only slower. What it
  costs shows in nation's economy instead: left in peace with yearly autumn orders its currency lies at the floor from 1936 on, steel falls from 1,955,000 t a month in September 1938 to 1,718,000 in September 1941, civilian life from 83 to 67 of 100, and 46 divisions become 68, where the two years of
  conquest and call-up made 105. So the window does close, in the sense that nothing more is to be gained by waiting; it does not slam. To be looked at again with the campaign's armies, and not to be mended by a rule that makes the others arm against a state that keeps still.
- *Same seed, same world,* with one and six threads, and saved and loaded at every step of a crisis.
- *Peace is gripping.* Real minutes between two decisions with a consequence: under three. Under a third of the time with nothing decided, looked at or approaching.

## 9. Steps of building

Each step is played, tested and merged by itself, and the 1939 start passes all its tests after each. **prewar** leads; the others own what [areas.md](areas.md) says.

**Step 0. One calendar.** Alone, in one join, on an evening when nobody else merges. *Playable:* the 1939 war, unchanged.
- campaign: `src/calendar.hpp`, `Campaign::start`, chance and rhythms from the start, the save number. nation: its days on the same epoch, `transit_`. ui, map, sound: their sums with 1939 (`desk.cpp`, `labels.cpp`, `weather.cpp`).
- *Done when* 30 seeds of 1939 give the same losses, towns and dates as before.

**Step 1. Europe of 1936.** *Playable:* start in 1936, look around, run the clock to 1939 in peace speeds.
- map: lands, borders, zone, weather. oob: the garrisons. campaign: `law`, `settle(Terms)`, march by consent, a quiet step. ui: front page with two starts, `pace.hpp`, N in peace. ground (`deploy.*`): garrisons.
- combat, beside it: `Side` as an index with a table of who is hostile (`sim.hpp`). prewar, beside it: `src/states/` unattended on rough armies: `--runs`, `--why`, one world told as a diary.
- *Done when* sixty checked places have the right owner on eight dates, **an hour of peace is measured**, and section 5.6 is repeated by the program.

**Step 2. The first spring, 1 January to 30 June 1936.** *Playable:* the hour of section 3. The slice that decides whether this start is worth building.
- prewar: Rhineland with France, Britain, Belgium, Poland and Italy; papers; echoes. nation: purse, start of 1936, idle men, the autumn order; the record January to June. campaign: cases, call-ups, sealed orders, `readiness()` for TONIGHT. ui: year strip, TONIGHT, imports, autumn order, crisis sheet.
- units and assets: men of 1936, Panzer I, barracks. sound: barracks, station, telephone; no triumphal music.
- *Done when* two people who do not know the game play it without help and want to know what happens in July. **If it is dull we change it before going on.** No version goes to a player without its months of the record.

- *Read in the log of nation's branch, 22 December 2026* (`out/peace --events --papers`, 1 January to 15 October 1936, seeds 1 to 3, nobody answering; not yet played in the window): **the player is asked twice in nine and a half months,** about the Rhineland and about Spain. From 1 January to the first paper lie about 45, 47 and 93 days, and
  after the end of May comes nothing at all until October, though three divisions get ready and the axis is spoken of. The mark is 21 days. What the others do is told, but only as lines, and nothing asks for an answer to it. Missing, by weight: the purse and the autumn order as papers with a price (4.4, 4.6); what he can do of his own accord in
  a quiet month (cases, exercises, works: 4.8, 4.9); something between the paper and the march (ten days in which the missions report again); a consequence of Spain after the yes. And noise to be taken out: Lithuanian ships entering harbour every few days, an act told in the diary on the day it is proposed as if it were done,
  eighteen Italian divisions in eighteen lines.

**Step 3. The army year, to December 1937.** *Playable:* two years.
- nation: classes, officers, reservists, quotas and arrears, synthetic works, spares, patterns and older models. campaign: works as state, training grounds, war game on a copy. combat: umpires, drills as behaviour, or the fallback. prewar: Spain as a line and a paper, Belgium, the Soviet purge, programmes of the others.
- ui: manoeuvre, war game, questions, the years ahead. map, assets, units: works growing, building sites. physics: no craters or broken houses in a manoeuvre. nation: the record to December 1937.
- *Done when* 21 days never pass without something to decide, history's choices give 36 infantry divisions and about 520,000 men in autumn 1936 [S] within 10 %, and the first three scripted roads have run.

**Step 4. 1938.** *Playable:* Austria, the Czech lands, a settlement, or the war of 1938 to its last day.
- prewar: Austria, May, September, conferences, Teschen, the Hungarian award. oob: Czechoslovakia and Austria, France and Britain of autumn 1938. map: works by month, the Bohemian border as ground. campaign: *Green*, a thin west, calling off, handover by zones. combat: assault on works, Czech tanks and guns. nation: the record of 1938. sound: news, trains.
- *Done when* the marks for 1938 hold; the march to Vienna loses 15 to 30 % of a Panzer division's tanks to breakdowns (39 of 229 in one article [S], about 30 % in most accounts [M]); a war with Czechoslovakia alone is won in 3 to 10 weeks in most runs, at more cost than Poland [ours].

**Step 5. 1939 and into the war.** *Playable:* the whole road, 1936 to the end of the Polish campaign. **From here this start is a complete game.**
- prewar: Prague, Memel, guarantees, the Polish offer, Moscow on both sides, Danzig. nation: the bridge to September 1939, the record to August 1939. ui: page of the first day, yearly page beside history's, closing account. *Done when* the marks and the bridge of section 8 hold.

**Step 6. Later and other wars.** *Playable:* take over later; war in 1940 or 1941; no war.
- prewar with campaign: the rows of 1939 to 1941 move into `data/states`, for both starts. ui: the slider. *Done when* it hands over August 1939 in under two minutes, and the 1939 start keeps Finland, Norway, Italy and the Balkans within its own ranges.

**Step 7. Spain close up.** oob both sides; campaign a front inside one country; units its aircraft; sound. First to be dropped if time is short.

**Seams to agree first,** one short message each: `calendar.hpp`; `Terms`; `states::View` (what a government may read) and `states::Act`; `Case`; `readiness(case)`; paper ids `crisis:`, `case:`, `autumn:`, `purse:`; the index `Side`. The library is called `states`, because `map::World` exists.

    struct Belief { uint8_t of; int32_t day4, day30; int16_t doubt; };      // strength as that government's staff reckons it
    struct Act { int32_t hour; uint8_t by, about; What what; int16_t question, terms; };
    class States { std::vector<Act> day(const View&); int firm(uint8_t who, int question) const; std::string why(uint8_t who, int question) const; /* save, load, hash */ };

## 10. Risks

| Risk | What we do |
|---|---|
| **Peace is dull** | Step 2 is one hour, played by strangers, before years of data are written |
| It becomes a desk game | A paper without a place on the map needs a reason. Bridges, trains, bunkers and recruits are seen |
| Governments feel like dice, or like a script | One sentence for every stand; temper drawn once a world; the leaning capped and shown; the tests of section 8 |
| Sizes without a floor | They are ours and stay marked. Each has a reason in a column and is argued on 1934, 1936, May and September 1938 and 1939 |
| Company battles are not ready | Nothing before step 3 needs them; manoeuvre and wars have fallbacks, labelled |
| Both starts drift apart | Both run in every test from step 0 |
| It reads as admiration, or as a harmless builder's game | Victims named, no fanfare, the record every month whatever he does. A historian and an outside reader see all texts before sale |
| Law | No swastikas or SS signs, also not on flags of 1936; plain flags or the Balkenkreuz, and the game says once that it does so |

## 11. What is left out

- **Everything about persecution as a choice, price, bonus, forecast or term in a sum.** Also success screens, rallies, parades, and the Olympic Games as a scene.
- **Agents, coups, staged incidents, terror bombing as orders.** They are facts for the record. The plot of September 1938 is a line in the yearly account: its outcome cannot honestly be simulated.
- **Changing the regime;** ministers and parties as systems. Foreign cabinets are one line: a date, a will, their troubles.
- **The Reich's budget, taxes, prices.** Shown as facts. **A market with prices:** seven shares and a few treaties are enough.
- **Goals of the year with nothing at stake.** His own target months and history's figures are the measure.
- **World tension, opinion or standing as a number.** Fear is between two states and has a cause.
- **Other countries for the player.** The governments are built so that it can come. **Starts in 1933 or 1938:** the slider gives the second.
- **Ethiopia, China, the Pacific, America on a map.** A short calendar with effects that says so.
- **Ship design and peacetime cruises.** Slips, classes and dates.
- **Skills no battle can show yet.** They wait for combat.

If time runs short, cut in this order: step 7, rare alliances of step 6, short courses for men who never served, the war game's map, ship building. Never cut: the first hour, the October turn, the purse, a real war of 1938, the record.

## 12. Sources seen

Mostly encyclopaedias and web copies: good enough to begin, to be replaced by the books. *Read first:* Müller-Hillebrand I; Tessin; Deist (*Das Deutsche Reich und der Zweite Weltkrieg* I); Tooze; Murray, *The Change in the European Balance of Power*; Jentz; Steiner, *The Triumph of the Dark*; Watt, *How War Came*; Weinberg; Wachsmann.

- Rearmament, officers, steel, shell stocks: <https://de.wikipedia.org/wiki/Aufrüstung_der_Wehrmacht>; Murray on 1938 and the air force: <https://ibiblio.org/hyperwar/AAF/AAF-Luftwaffe/AAF-Luftwaffe-1.html>
- Tooze as quoted by a reader: <https://www.goodreads.com/notes/19093574-the-wages-of-destruction/17466044-gil-hahn?page=7>
- Rhineland: <https://en.wikipedia.org/wiki/Remilitarisation_of_the_Rhineland>, <https://www.usni.org/magazines/proceedings/1955-11/german-occupation-rhineland>; Poland in March 1936: *Foreign Relations of the United States*, 1936, vol. I
- Mussolini and Hassell: <https://heyjoe.fbk.eu/index.php/anisig/article/download/1498/1498>
- Trade and employment: <https://digi.bib.uni-mannheim.de/fileadmin/statjahrb/514401303_1938/pdf/514401303_0423.pdf>, <https://de.statista.com/statistik/daten/studie/249967/umfrage/historische-aussenhandelsbilanz-des-deutschen-reichs>
- Autumn 1938 (Haugland): <https://tidsskrift.dk/frakrigogfred/article/download/136473/181040/295013>; Czech works: <https://en.wikipedia.org/wiki/Czechoslovak_border_fortifications>
- Manoeuvre of 1937: <https://historynet.com/meet-the-panzer-division-the-german-maneuvers-of-1937/>; Spain: <https://en.wikipedia.org/wiki/German_involvement_in_the_Spanish_Civil_War>
- French programme: <https://theatrum-belli.com/rearmement-1936-1938-leffort-de-defense-des-gouvernements-de-front-populaire-cmf-dossier-32/>; British war production: <https://www.ibiblio.org/hyperwar/UN/UK/UK-Civil-WarProduction/UK-Civil-WarProduction-II.html>
- Camps and laws: <https://en.wikipedia.org/wiki/Nazi_concentration_camps>, <https://encyclopedia.ushmm.org/content/en/article/anti-jewish-legislation-in-prewar-germany>
- What players say: <https://www.pcgamesn.com/hearts-of-iron-iv/hearts-of-iron-4-review>, <https://steamcommunity.com/app/394360/discussions/0/1486613649678120671>
- Weather licence: <https://gdex.ucar.edu/datasets/d131003/>. **Not usable:** the border set CShapes 2.0 forbids commercial use.
