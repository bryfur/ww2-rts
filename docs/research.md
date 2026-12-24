# Research and doctrine

`src/research/` keeps what every country's institutes and works are developing and how its army fights. A library like `src/states`: whole numbers, no map, no clock, no files but the tables
of `data/research`. `src/campaign/lab.cpp` joins it to the war and the economy, `src/ui/research.cpp` is the page, `src/ui/sketch.cpp` its drawings. Tests: `out/test_research` (seconds, no map), `out/test_lab` (in real wars, saved and read; under a minute);
`out/research --country DE --until 1945-05-08` prints what a country does if nobody interferes, beside history. `WW2_NO_LUCK=1`: every trial goes as in history, and `out/same` has to be byte for byte what it is with `WW2_NO_RESEARCH=1`.

## The design

**A programme** is something one can name: "A gun that stops the T-34", "Radar in the aircraft". It says what it gives, who works on it, when it will be ready as a span, how likely the trials are to fail, what it needs before and what it takes from the factories.
Six fields: tanks and vehicles; guns and infantry weapons; aircraft; ships and submarines; radio, radar and codes; medicine, engineering and industry.

**Two hands.** Germany, Britain and the United States had fifteen to twenty of these programmes going at any time. The ministries carry them by themselves, as in history. What the player leads is on top of that: one to six **teams** (`teams` in `countries.tsv`), for what he wants sooner,
or what history never had. They are taken from the same people: with so many teams at work the ministries' own programmes go on at P / (n + t) of their speed (P: how many history had on that day, n: how many run, t: his teams). So nothing is for nothing: the page says which of them comes how many weeks later.
A programme can have two teams, and the ministries' people beside them: two do it in five eighths of the time, not in half. A second team reads in for three weeks; one that is taken away takes a tenth of the work with it. Three paces: careful (a quarter longer, half the risk),
steady, in a hurry (a quarter shorter, twice the risk, and nobody stops it when the trials fail: it goes to the front with its faults, like the Panther at Kursk; the slip afterwards says what is wrong and how many stand still, by the number the rule has).

**Four stages**: drawing board (30 % of the work), prototype (25), trials (20), production line (25). At the end of the trials one draw decides. If they fail he chooses: back to the drawing board (a quarter of the work again), to the troops as it is, or give it up.
Faults mend in eight months; until then the model is worth less than the one it replaces.

**History is the weight, never a script.** `history.tsv` has for every great power what it developed, by whom, from when to when, with source and confidence. Every ministry, also the player's, begins a programme when its day comes, sooner when he is at war earlier than in history, and takes the time
it took then, give or take the luck of his trials: the middle of the span is the day of history. A programme no row tells of takes the time of `programmes.tsv`; one begun before its year (`ripe`) takes longer, because what it is made of does not exist yet.
Where a country fights on after the day on which history has nothing more to say of it (`until`), it chooses what most of the others have. The player can hand his teams back to the ministries.
**The first morning.** `proposals()` lays his weapons beside those of everybody who is no friend, as far as one has heard of them: plate against guns, speed against speed, submarines against escorts; two or three are laid before him, each with its two numbers and its reason.

**What it changes** is always said against history (`Research::edge`): so many thousandths of what the country had on that day in history. A war in which nobody interferes and no luck is drawn (`luck` off) is byte for byte the war without research; with luck it stays within the usual spread.
A model is worth nothing on the day it is ready: it reaches the troops over ten months, and where the economy keeps books only as far as it is really built.

| Measure | Where it is felt |
|---|---|
| tank, antitank, guns, foot | the weight of tanks, guns and men in `Campaign::power()`, what a defence takes of attacking tanks; in battles of companies the skill of those companies |
| fighter, bomber, warning | the squadrons of `air.cpp`; warning: fighters over their own land |
| submarine, escort | `src/navy`: hits on merchantmen, what escorts find and sink |
| read, talk | reports of the enemy (`intel.cpp`); hours from an order to its movement |
| heal, bridge | wounded who come back; attacks over rivers |
| tankworks, planeworks, shipworks, fuel, rubber | the floor of those shops and the output of those plants in the economy |

**What it takes.** From the prototype on a programme takes some thousandths of a branch's floor (one tank hall in thirty for a tank). Only the difference to history's load of that day is booked: those hours are in history's production already.

**Models.** Where the economy has the model (`design` in `history.tsv`), it can be ordered from the day it is ready, on the page Equipment, by the means that exist (docs/economy.md); before that it cannot, whatever the date.

**On the front page** (`labStory()`, words in `data/ui/pages.tsv`, keys `made.*`): the first tank or gun of ours that goes through the best armour the others are known to have at 300 m, the first radar, the first jet, penicillin. Never a thing that was built by prisoners.

**Older wars.** A war saved before there were laboratories opens, and they are where history had them on its day, with every team free (`out/test_lab`).

**Doctrine** is learnt, not bought. Six arms: armour, artillery, defence, orders, air, sea. Each has two or three ways to fight (`doctrine.tsv`); a change takes 9 to 24 months, faster with exercises (they cost petrol and shells), in a war, and by losses. Between two ways an army is worse
at both. Each way is a trade that is seen in the rules of battle: tanks together hit harder and leave the infantry alone; depth gives ground and saves men; the line holds longer and loses more when it breaks. No way is better in everything: a test holds that.

**What others have** we learn late and in part: from friends at once, from an enemy some two months after his weapon meets us, from the rest after eight to sixteen months. What a friend has takes us half the time, what the enemy has and we have captured a fifth less, what can be licensed two fifths less.
The United States and Japan stand beyond the map but are in the tables: their programmes run, and their friends have a share in them (the Tizard mission).

**What is not here.** The V-weapons, and much else, were built by prisoners who died of it: the rockets in the tunnels of Mittelbau-Dora, where about one in three of roughly 60,000 did not survive (WP_DORA). Experiments on people in the camps were crimes, not medicine. None of that is a programme, a choice, a price or a gain;
the record tells it (`data/nation/facts.tsv`, November 1942, February and September 1944; page Report), and the first page of Research says so to whoever leads Germany. Where a weapon that is here was built by prisoners, or its makers were shot by their own state, that stands beside it in red (`truth` in `history.tsv`). The atomic bomb is left out for now: it would need a game of its own, about whether to build it at all. Poison gas is not offered.

**Sizes that are ours**: teams, stages, paces, risks, all effects and how fast a model spreads. Dates, names and makers are from the sources.

**How sure the tables are.** `history.tsv` has 274 rows. `confidence` is medium (240 rows) where a second reader held at least one of the two days against the encyclopaedia's article named beside it, on 24 December 2026; 14 days were put right then (`6 pounder`, `PPSh`, `T-34`, `Sd.Kfz. 251` and others). In the other 34 both days are from memory. The months are ours nearly everywhere.
Plate, guns and speeds are those of `data/oob/vehicles.tsv` and `weapons.tsv` where these have the model; the others, and most numbers in `tells`, are from memory and rounded.

**Known faults**
- A country without books (Soviet Union, Italy, Britain in 1936) feels its programmes without having to build anything: a model reaches the troops by itself in ten months.
- A model the economy has no row for (the He 177, anything France would have had in 1942) is felt in the same way and cannot be ordered.
- Ships are drawn up on the drawing board and laid down in the yards (docs/arsenal.md); the programmes for ships (corvette, escort carrier, ocean boat) are felt as before and stand beside that, without a tie between the two.
- The other governments do not look at what the player develops; only their own history and their wars move them.
- Long wars have not been compared. A comparison has to show, over a dozen seeds and at least two years, that losses, the days on which countries fall and the numbers of tanks stay within the spread they had with `WW2_NO_RESEARCH=1`.
