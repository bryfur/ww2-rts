# Research and doctrine

`src/research/` keeps what every country's institutes and works are developing and how its army fights. A library like `src/states`: whole numbers, no map, no clock, no files but the tables
of `data/research`. `src/campaign/lab.cpp` joins it to the war and the economy, `src/ui/research.cpp` is the page. Test: `out/test_research` (seconds); `out/research --country DE --until 1945-05` prints what a country does if nobody interferes.

## The design

**A programme** is something one can name: "A gun that stops the T-34", "Radar in the aircraft". It says what it gives, who works on it, when it will be ready as a span, how likely the trials are to fail, what it needs before and what it takes from the factories.
Six fields: tanks and vehicles; guns and infantry weapons; aircraft; ships and submarines; radio, radar and codes; medicine, engineering and industry.

**Teams.** A country has one to six (`teams.tsv`): the people who can do this are few, and that is the limit, not money. A programme has one team or two; two take five eighths of the time, not half. A team that is moved loses three weeks, and the programme it leaves
loses a tenth of its work. Three paces: with care (a quarter longer, half the risk), steady, in a hurry (a quarter shorter, twice the risk, and nobody stops it when the trials fail: it goes to the front with its faults, like the Panther at Kursk).

**Four stages**: drawing board (30 % of the work), prototype (25), trials (20), production line (25). At the end of the trials one draw decides. If they fail he chooses: back to the drawing board (a quarter of the work again), to the troops as it is, or give it up.
Faults mend in eight months; until then the model is worth less than the one it replaces.

**History is the weight, never a script.** `history.tsv` has for every great power what it developed, by whom, from when to when, with source and confidence. Whoever is not played begins a programme when its day comes near, sooner when he is at war earlier than in history, and takes the time
it took then, give or take the luck of his trials: the middle of the span is the day of history. A programme no row tells of takes the time of `programmes.tsv`; one begun before its year (`ripe`) takes longer, because what it is made of does not exist yet.
The player's ministries work by the same rule until he gives his first order here; he can hand it back to them.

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

**What it takes.** From the prototype on a programme takes some thousandths of a branch's floor. Only the difference to history's load of that day is booked: those hours are in history's production already.

**Models.** Where the economy has the model (`design` in `history.tsv`), it can be ordered from the day it is ready, on the page Equipment, by the means that exist (docs/economy.md); before that it cannot, whatever the date.

**Doctrine** is learnt, not bought. Six arms: armour, artillery, defence, orders, air, sea. Each has two or three ways to fight (`doctrine.tsv`); a change takes 9 to 24 months, faster with exercises (they cost petrol and shells), in a war, and by losses. Between two ways an army is worse
at both. Each way is a trade that is seen in the rules of battle: tanks together hit harder and leave the infantry alone; depth gives ground and saves men; the line holds longer and loses more when it breaks. No way is better in everything: a test holds that.

**What others have** we learn late and in part: from friends at once, from an enemy some two months after his weapon meets us, from the rest after eight to sixteen months. What a friend has takes us half the time, what the enemy has and we have captured a fifth less, what can be licensed two fifths less.
The United States and Japan stand beyond the map but are in the tables: their programmes run, and their friends have a share in them (the Tizard mission).

**What is not here.** The V-weapons, and much else, were built by prisoners who died of it: the rockets in the tunnels of Mittelbau-Dora, where some 20,000 of about 60,000 did not survive. Experiments on people in the camps were crimes, not medicine. None of that is a programme, a choice, a price or a gain;
the record tells it (`facts.tsv`, page Report), and this page says where. The atomic bomb is left out for now: it would need a game of its own, about whether to build it at all. Poison gas is not offered.

**Sizes that are ours**: teams, stages, paces, risks, all effects and how fast a model spreads. Dates, names and makers are from the sources.
