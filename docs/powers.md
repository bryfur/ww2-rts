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
