# The world's powers

More than 64 countries: who is counted how, and what that costs. Code: `src/bits.hpp`, `src/states/load.cpp`, `src/campaign/save.cpp`. Quick proof: `out/test_powers [FILE.war]`.

## Numbers

| What | Numbers | Where |
|---|---|---|
| Countries of the chart, and the other half of one that has split | 1 to 63 | the map; `docs/civil-war.md` |
| The powers beyond the chart | 64 to 191, in the order of `data/world/states/powers.tsv` | `kFar`, `kNations` in `src/bits.hpp` |
| Governments | first those of `data/states`, then the world's, up to 119; from 120 on the halves of split states, eight at most | `states::kPowers`, `kHalf` |
| Questions between them | first those of `data/states` and the attack on each of its powers; from 64 on the attack on every later power, by its number; from 192 on the later questions | `states::Data::kOn`, `kLater`, `add()`, `on()` |

**New rows go at the end.** A saved war is full of these numbers. It opens in a program that has more of them, and not in one that has others.

## Sets

`Nations`, `Holders` (whose land a square can be: only the chart's), `states::Bits` (governments) and `states::Held` (questions) are sets, each a type of its own: `Nations{a, b}`, `has`, `add`, `drop`, `| & ~`, `for (int n : set)`.
None can be made from a number by accident or become one, so the compiler finds whoever still writes `1ull << n`.

## Loops

- `Campaign::here()`: the numbers of all who have troops or aircraft on the chart lie below it. It is 64 until somebody from beyond lands. Every loop over countries inside the war goes so far and no farther: an hour does not look at Brazil, and no dice fall otherwise because Brazil is there.
- `kFar` where a loop is over who holds land. Troops from beyond the chart hold it for the one they fight beside.
- `nations.size()` where everybody is meant: pages, lists, names.
- A throw of the dice that mixes two countries into one number multiplies by `kFar`, as before, never by `kNations`.

In old code that is merged: `uint64_t` of countries becomes `Nations`, `1ull << n` `Nations{n}`, `m >> n & 1` `m.has(n)`; the compiler finds those. What it does not find:

    grep -rnE '< (campaign::)?kNations; |\* kNations|\* 64 \+|% 64' src        # loops, and throws of the dice

## In a saved war

The mark stays `WW2CAMR1`. A set that fits in 64 bits has the eight bytes it always had; one that does not has both ends of the first word set, and the rest follows (`visitSet`). Lists with a place for each country have 64 places until somebody stands beyond them (`visitCountries`).
The governments are written as before (`WW2STATC`, room for 32) as long as there are no more, else as `WW2STATE`, with the names of powers and questions and just as much room as there are powers.
A state that has split has its own row in front (`WW2STATD`), and its place does not move when the tables get more powers: a loop over what is written goes over `a.powers` (`states::Seats`), never up to a number. Between the tables' powers and the halves nobody sits: no id, no country, beaten.
A place in the saved list of questions that was empty may be taken today, by the attack on a power that has come since.

# The powers beyond the chart

49 governments outside Europe have a say of their own: America's states, Japan, China and its generals, the dominions, Siam, Mongolia. Their armies stand off the chart; what they want, sign, sell and forbid happens in this war.
Code: `src/campaign/beyond.cpp`, `readWorld` in `src/states/load.cpp`. `WW2_NO_WORLD=1`: a war without them. `Campaign::asleep`, `out/same --asleep`: they are there and do nothing; then the war of Europe is the same to the bit.

## What is read

| Table of `data/world` | For |
|---|---|
| `countries.tsv` | name of the day, capital, people, who governs |
| `units_*`, `division_types`, `ships_*`, `air_units_*` | what it had on the first day: its page, and how strong others take it to be. It does not grow yet |
| `states/powers`, `questions`, `stakes`, `acts`, `promises`, `shifts`, `troubles`, `grounds`, `leaders`, `done` | its government, in the words of `data/states`. A row that is about two powers of Europe, or names a land that is no power (Korea, Syria, Burma), is passed over |
| `states/wary` | what Europe's governments had learnt of those beyond by the first day |
| `states/laws` | arms, loans, trade: a law holds from its act (`act`) to the one that ends it (`ends`), or on its days. `effect` "arms:none", "arms:cash and carry", "arms:on credit" decides what may be bought and given (`Campaign::armsLaw`) |
| `goods` | what it sells by treaty, behind the rows of `data/peace/goods.tsv` |

The men of `units_*` are those who stood in the ranks of the divisions and brigades named there, not those on a ministry's rolls: China's rows of September 1939 come to 1.29 million, 48 per cent of the 2,685,000 on Chungking's rolls, because staffs, schools, depots, hospitals and airmen are not in them and because we take about half of a division's places to have been empty, as Su Shengxiong (2024, note 60) does for the winter offensive; `army_sums.tsv` has the books' numbers beside ours, and `tools/oob/world_check.py` fails when the two drift apart.

Egypt, Iraq, Iran and Arabia have rows too, but lie on the chart and go with Britain's wars there; Portugal and Ireland have no government in `data/states`. They have no say yet.

## Two sides of an ocean

- **In Europe's sums one beyond the sea counts once he is at war with it, not before** (`States::counts`), and then with his fleet, money and factories (`weight`) and those of his divisions that have come, not with his army at home (`States::seen`).
- Nobody over an ocean goes to a war of others for what he has at stake there: only for a word he has given, by an act of his own, or when it has come to him.
- What everybody is alarmed at weighs a third as much over an ocean; news from beyond changes in Europe only what is thought of those there, never how ready for war a government is, since that has been fitted.
- Governments beyond the chart propose nothing by themselves. The player can propose anything to them.
- A border fight (`limited` 1), and what such a power wants of a colony, makes no war between two states: after some weeks it is decided by what stands there (`States::prevails`).
- The dominions go to war by an act of their parliaments, and leave it when Britain does (`Campaign::leader`). Their divisions still come by history's calendar and fight under Britain's number, but only if their country is in the war (`Campaign::raisedBy`).

## Wars afield

Until a chart of their own comes, wars beyond the chart are told by land that changes hands. Code: `src/campaign/afield.cpp`; how somebody fights there: `data/world/states/war.tsv`; the land: `data/world/pieces.tsv`. All sizes are ours, set so that the war of 1937 to 1941 comes out near history's; no day of history stands in the code.

- **Pieces** are the globe's areas (`map::Globe::areas`): China, Manchuria and the Soviet Far East by provinces, cut where fronts ran, with the names of their time; a colony is one piece. Slivers under 130,000 people go with their neighbour. Who held what on the first day comes from the globe.
- **Once a week** (`Campaign::farWar`): men called up and raised; what is free of an army, when it has held down the land it took (`hold`, men to a thousand people) and watched a neighbour it is alarmed at; with that at most two attacks at a time.
- **An attack** goes where most is to be had for the least: beside land that hangs together with land of his, or over the sea to a coast within 3,000 km, if the sea there is his (`rules`: a fleet far from its harbours counts a third); never for more people than it could hold down (`kBurden`). What arrives of it falls with every piece on the way, little by railway and river, much without, and with the rains. A staff may be wrong about the odds by a fifth: so attacks fail.
- **The defence**: whoever can march there stands along the whole front, more where more people live, and comes together where the attack is, week by week. Cut off on all sides, two fifths are left.
- Halfway through its town falls; then the whole piece, or the town is lost again; a town that nobody gets beyond is given up after ten months. A staff that was beaten back does not try the same again for two hundred days.
- **Partisans** (`bands`) strike all along the railways when there are two of them to a thousand people behind the front and that front has stood still for half a year.
- Against somebody with a fleet of his own two more attacks go over the sea beside those on land, with as many men as the ships can feed (`kFed`).
- A country that lies under the enemy at home and whose government sits with an ally fights on beside that ally with what it has out there: the Indies.
- What was asked for and given at a table (`question` in `pieces.tsv`: bases in Indochina, the north of China) shows on the globe as well, and an army may go on from there.
- **Oil** (`store`, `stop`): from the act that stops its oil on, a power lives on what is in store, `petrol:JP-520` in the tables of acts, until it holds wells (`oil`).
- The governments see it: strength, losses, land lost and whether the capital had to move (`Campaign::view`), by what the men are worth (`worth`), with those who can be called up. So peace talks, loans, embargoes and the rest follow from the front and from no date.
- The diary has each town, and once a month a line on how it stands; the page of a country has "The war"; the globe's stripes move (`Campaign::farTaken`, `Globe::taken`). Crimes stand in the record (`data/world/facts.tsv`) and nowhere in these sums.
- Saved as part 30, by the names of pieces and countries: later tables may have more of both.
- To try it: `out/test_powers afield 1936-01-01 234 1` (the war in China alone, from July 1937, by weeks and with a seed), `out/test_powers diary 1936-01-01 1000 1 @bridge` (governments alone, and every month why an act does not come yet), `out/test_powers papers 1939-09-01 France 5` (what lies on a desk). `WW2_AFIELD=26`: so many weeks laid ahead on the first day, for pictures (`tools/dev/afield-test.txt`).

## Why things happen there

Nothing has a day; what is written here are the reasons in the tables, and what came of them in five worlds each (`diary`, seeds 1 to 5, 24 December 2026).

- **Japan and China**: `bridge` is a chance that comes back with every incident near Peiping: greater when China has become one (`sian`), smaller while Japan has another quarrel. War between January 1937 and March 1938 in five of five. Then each general joins with his own army, for his own reason; the Communists after the pact of August.
- **The south**: bases in Tonkin when France has fallen, in Saigon when the Soviet Union is attacked. America answers each time; when Japan stands in Saigon the oil stops (`oilstop`).
- **December 1941**: `pearlharbor` needs the embargo and nothing else; it grows with every day of oil that is used up (`petrol:JP-520`), and takes sixty days to prepare. In five worlds in which France fell in June 1940 and Germany went east in June 1941: 3 September 1941, 15 December 1941, 7 March and 10 April 1942, once not by the end of May 1942.
- **North instead** (`hokushin`): if Germany is at war with the Soviet Union and Japan has not burnt its fingers at the Khalkhin Gol, better when Moscow is losing, worse once oil is what counts.
- **Who follows**: Germany and Italy against America of their own will; the dominions by their parliaments; China, Britain and America together from that day.

War can be declared on any of them from his page. The sheet says first what that is: no army, ship or aircraft of ours can go there yet; treaties and trade end; we can arm his enemies and he ours; and which of our lands his army can come for, with how many men of ours in them.

## On the screen

Diplomacy lists them under "Beyond Europe": the great ones, and whoever is at war or allied with the country one looks at; the rest unfold. The earth turns to the one that is chosen, and all of it wears the colours of its bonds. On the globe a click on a land leads there. Script: `tools/dev/powers-test.txt`.

## What is still wrong

- Fleets beyond the chart fight since docs/oceans.md: where ships are decides who rules a coast (`Navy::tonsNear`), a landing whose cover is beaten is given up. A landing on Japan is still never tried.
- Nobody retreats before a siege, burns a town or opens a dyke in this; the record tells what was done.
- Chinese against Chinese (the southern Anhwei incident of 1941) is told by the record alone.
- Ships of Australia and New Zealand fight for Britain whatever their countries do.
- When acts come has been set by reading five worlds at a time, not a hundred, and with the chart's armies standing still.
