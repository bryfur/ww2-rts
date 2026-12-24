# Weapons and ships of one's own

Whoever leads a country has tanks, aircraft and warships drawn up to his own word, and says what is laid down in its yards. `src/arsenal/` works out what a drawing can do: a library like `src/research`, whole
numbers, no map, no clock, and no files but `data/arsenal`. `src/campaign/arsenal.cpp` joins it to the war, `src/ui/arsenal.cpp` and `src/ui/yards.cpp` are the pages. A war in which nobody signs a drawing and nobody
touches a yard is byte for byte the war without all this.

## The design

**Five choices, one drawing.** Not thirty slots. Every choice moves a line of the drawing and at least one number that hurts: whatever is gained is paid for in weight, in steel, in months or in men.

| | He chooses | He sees at once |
|---|---|---|
| Tank | hull, gun, front armour, engine and running gear, crew and radio; and what it is for: breakthrough, infantry, pursuit, or against tanks, with the gun in the hull and no turret | weight, road and field, what it goes through and from where, what goes through it, how many of a hundred stand still after 200 km, petrol, steel, hours of work, months until it is there; ten of it against ten of the enemy's best |
| Aircraft | airframe, engine, guns or bombs, tanks, armour; what it is for | speed and climb beside the enemy's, its range as a circle on the map, what it carries, price |
| Ship | kind, guns, armour, speed, range, and what it is meant against: aircraft, submarines, or aircraft of its own | tons, months, steel, men, who among the known ships could catch it and who could sink it, and where a treaty ends |

**From the rules, not beside them.** A tank becomes a row of the battle's own tables: a gun of `weapons.tsv`, plates and speeds as in `vehicles.tsv`, and stands on the field as such. What the page says of a duel is worked out with the very terms of `src/sim`. An aircraft is speed, reach and bombs for `air.cpp`,
a ship a row of `data/navy/classes.tsv`. What is reckoned is reckoned from real models: each hull carries the weight, the engine and the speed it had, and only the difference is ours.

**It has to be developed.** A signed tank or aircraft is a programme of `src/research`, with one of his teams, a drawing board, a prototype and trials that can fail; the more is changed and the more a hull is asked to bear, the longer and the riskier. In a hurry it goes to the front with its faults.
Then it is a model of the economy like any other: ordered on the page Equipment, or built instead of an old one with the two idle months and the dear first pieces every model has.

**Yards are slips.** A ship of 35,000 tons needs a slip of 250 metres for a year and a half and a quay for two years more. The page Yards has a line for each slip with what really lay on it, from which day, and when it is to be done. He may stop, scrap, convert and lay down.
The yards do as much work as the yards of history did: whoever adds a ship slows all others, whoever stops one hastens them. So escorts come within the year and a battleship after the war it was meant for.

**Treaties** are what they were: 35,000 tons, 14 inch guns, 8,000 tons for a cruiser, and for Germany 35 in 100 of the British fleet. He can sign a ship beyond them. A slip of 270 metres is hard to hide, and the governments it was promised to grow more alarmed.

**The others** build what history built, unless the slip is lost. They do not draw for themselves yet; but a drawing belongs to a country, not to the player, and `Campaign::sign()` asks nobody who he is.

**What is not here.** Whatever only prisoners built. From 1942 on Germany's tank, aircraft and U-boat works lived on people taken from their homes, and the yards of others had theirs; that is in the books and in the record (docs/economy.md), and no choice here has it as its price or its gain.

## Where it goes

| Part | How |
|---|---|
| Programme | `research::Data` gets it behind its own rows, for this war only: `Programme::own` is its country |
| Model | `nation::Data::designs` gets it behind its own, as `design.cpp` does with kinds of division |
| Field | `sim::extend()` adds a vehicle and, for each company that has the replaced one, a company with the new one; `deploy::unfold` gives a division as many of these as it has been given of the model |
| At large | `gives` of the programme: what the drawing is worth against what it replaces, by the duel, thousandths, felt as far as it has been built |
| Ship | `navy::Book::classes` gets a class; the ship itself is one of `Navy::ships`, `Building`, and joins a fleet as all others do |
| File | part 23, only if something was signed or a yard touched. It holds the drawings whole, so that a saved war needs nothing else |

## Tanks (`src/arsenal/tank.cpp`; `data/arsenal/hulls.tsv`, `guns.tsv`, `engines.tsv`)

Six countries, 31 hulls, 41 guns, 36 engines. A hull carries what it had: weight, plates, engine, speeds, the men in its turret, the ring its turret turns on, what its springs were made for, and of how many a hundred fall out on 200 km of road.

- **Weight** is the plates (a millimetre on a square metre is 7.85 kg, over the front with the turret's and over the sides as far as the purpose asks for it), the gun with its mount and shells, the engine, the men. **Speed** follows horsepower a tonne, less than in proportion, and never beyond what the running gear bears.
- **Falling out** goes with the fourth power of the load on the springs. More than a tenth beyond what they bear is refused.
- **The ring** decides what goes into the turret; without a turret the width of the hull does. Two or three men need room beside the breech. So the Panzer III never gets the long 7.5 cm gun in a turret, nor the T-34 of 1940 the 85 mm, as in history.
- **The duel** (`duel()`) is ten against ten of a foe with the battle's own terms (`src/sim/duel.hpp`): aimed shots, hits by distance, what goes through the plate, three shots in four on the front, a hole in two and a half that ends it. It stops when one side is down to three. The battle itself has ground, cover and commanders; the page says what the two are worth in the open.
- **The first drawing** he sees is one he can sign today: of all hulls, guns and plates that wait for no programme, what is worth most against the best foreign tank known, for its price and the time it takes (`draftThink()`; for aircraft `draftThinkAir()`). What would have to wait is drawn paler, with the reason.
- **What it is worth at large** (`worth()`) is the same against what it replaces, with its fire on infantry, its speed across country and how many arrive: at most 180 thousandths, about what the best programmes of `programmes.tsv` give.
- **On the field** `sim::equip()` puts it behind the tables; `Campaign::carries()` gives it to as many companies as the works have sent tanks for, always the same ones first. Some fall out on the way (`failing()`): more than of the old model, and those with the faults of hurried trials. The diary tells of its first battle (`proved()`).

Held against the Panzer IV G (24.1 t reckoned, 23.6 weighed), Panzer III J (21.1; 21.5), Sturmgeschütz 40 (21.5; 23.2), Marder (9.8; 10.7), the Matilda with a 6 pounder and the T-34 with 57 mm: `out/test_arsenal`.

## Aircraft (`plane.cpp`; `frames.tsv`, `aero.tsv`, `planearms.tsv`)

39 airframes, 56 engines, 41 sets of guns. Speed goes with the cube root of the power, climb with horsepower a tonne, range with the petrol and against weight and power; bombs beyond what it was built for cost range; its wings bear so much and no more. Held against the Bf 109 F (599 km/h reckoned, 600 flown), the Spitfire V (599; 600), the Hurricane II C (539; 540) and the Yak-1 of 1942 (608; 592).
Groups get it one after the other as the works send machines (`Campaign::rearm()`), and fly as far as it does; its bombs are what a raid carries.

## Ships (`ship.cpp`; `turrets.tsv`, `navies.tsv`, `treaties.tsv`, `shipnames.tsv`)

Hull, engines, plates, turrets and all that stands on deck are weighed one by one, and the ship is made as long as she must be to carry them. Fourteen ships that were built come out within 18 % of their tons and mostly within 10: Bismarck, Scharnhorst, King George V, Richelieu, Admiral Hipper, Southampton, Dido, a Type 1936, a Tribal, VII C, IX, a T, a Flower, Ark Royal. Months are those the navies really took (`navies.tsv`).
A carrier's aircraft are only a number yet: the war at sea has no rule for them.

## The yards (`src/campaign/yards.cpp`; `yards.tsv`, `laid.tsv`)

- **865 ships** with the day on which each was laid down, for the six navies from 1936 on, 604 of them out of Wikidata's statements (medium), the others reckoned back from the day of commission or from memory (low). 23 great ones that no list of `data/oob` has, because they were not in commission by the end of 1941 (Anson and Howe, Lion and Temeraire, H and J, Clemenceau, Joffre, Roma, the Soviet giants), take their slips all the same.
- **Until he says something** the page shows what lay there, and every ship is ready on her day. From his first word on she is ready when her work is done. Left alone, all come within a day or two of history (test_yards: 0 of 837 later).
- **The hands**: what history's ships asked for at the most in that year, in Reichsmark a day, times the floor of the shipyards (page Works) since then, less the bombs. Two fifths of her usual pace everybody gets; the rest goes by order. `Before all others` is a quarter more.
- **Slips**: great, middle and small. A ship holds hers until she is launched; one that finds none waits. Small ones grow in number as they did in history.
- **As a carrier**: a hull of more than 9,000 tonnes that is not nearly finished keeps what is under the water and needs half a carrier's time from there on.
- **Damaged ships first** mends half as fast again in our harbours and slows every new ship by 15 %.
- **Treaties** (`breaks()`): the first ship beyond one is told in every newspaper and gives those who had signed it six points more alarm (`States::startle`), as much as an eighth of what they need to act. Once for each treaty.
- A yard whose town the enemy takes is lost with all that lies in it. A ship that a treaty gives to somebody else is finished by him.
- **In rows** (`smallcraft.tsv`, `setRow()`): landing craft (100 men with their guns) and troop transports (5,000 gross tons, 2,000 men) have neither names nor slips of the navy's. He says how many and gives them a tenth, a quarter or half of the work; the ships wait for them. Whoever builds craft before the first navies had a pattern that worked, the middle of 1940, has up to ten months of trials first.
  What is built counts in `Campaign::craftBuilt` (men) and `Navy::launched` (tons, part of `shipping()`): docs/landings.md takes it from there, and gives back what it loses with `craftLost()`.
- **Ships that were never finished** have their class in `classes.tsv` (Lion, H, Joffre, the Kronshtadt), so that what lies on the slip is what was meant.

## Weak, and next

- Only the player's laboratories develop his drawings. `sign()` and `layDown()` ask nobody who he is, but computer-led countries have no teams to give (`Research::start` is the led country's), and nobody yet decides for them what to draw.
- A foe is one tank, the best that the laboratories have heard of (`known_of()`, the same as Research's page Abroad). The cards of the reports tell of divisions and where they stand, not of models: when they do, `known_of()` is the place.
- What a country's navy has in landing craft by itself is in `data/navy/craft.tsv` (docs/landings.md); the page Yards shows only what was built on top (`yardRow()`): once both are in one tree it should say `Campaign::craft()`. A harbour that is towed along could be a third row there.
- Transports are not tied to the merchant yards: steel and hands come out of the same work as warships, and trade loses no ships for them.
- The petrol a tank burns is shown and not felt; so are the men a ship needs.
- Carriers are guns with a number of aircraft. Escort carriers and corvettes are not tied to their programmes.
- Rings, weights of guns, prices, slips and nearly all of `aero.tsv` are from memory; the table says low. Corvettes of the Royal Navy are in no list of data/oob: nobody has any until he lays them down.
- Looks: a tank without a turret is a Sturmgeschütz or a gun on tracks in Germany, and keeps its turret on the field elsewhere: the pack has no other. Aircraft are not drawn anew.
- If a later version puts more models or ship classes into the files, the drawings of older saves move behind them (`renumber()`); more models of the economy in the middle of its table still break a save, as before.
