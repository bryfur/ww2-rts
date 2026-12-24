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
