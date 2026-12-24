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

## On the screen

Diplomacy lists them under "Beyond Europe": the great ones, and whoever is at war or allied with the country one looks at; the rest unfold. The earth turns to the one that is chosen, and all of it wears the colours of its bonds. On the globe a click on a land leads there. Script: `tools/dev/powers-test.txt`.

## What is still wrong

- No army beyond the chart grows, moves or loses anything; the war in China stands still.
- When acts come is not fitted: only a few have been given a day before which they cannot be.
- Nobody can declare war on one of them from his page.
- Ships of Australia and New Zealand fight for Britain whatever their countries do.

