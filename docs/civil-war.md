# A country at war with itself

One rule for every country: a state splits in two, both fight, one is left. Spain in July 1936 is the first row of the tables. Code: `src/campaign/split.cpp` (the split and its end), `levy.cpp` (what both sides raise and get), `load_split.cpp`; `out/test_split`.

## How a state splits

1. **When.** A fact of the governments (`data/states/acts.tsv`, or a step of a path) that a row of `data/split/splits.tsv` names. For Spain it is `rising`: it needs 20 April 1936 behind it and is likeliest in July, so the day drifts in every war, and in some it never comes.
2. **Who goes where.** With tables: towns (`towns.tsv`), garrisons (`forces.tsv`), ships (`ships.tsv`), air groups (`wings.tsv`), each with its side and its source. Without: by rule. Every division throws once: how firm the state is (`will` of powers.tsv), how far it lies from the seat of the government (the nearer the more loyal), what its corps does (staffs go together: three times in four). A town follows the strongest garrison within 60 km; ships follow their harbour, one in four does not; aircraft follow their field.
3. **The land.** Every square follows its nearest town of the tables (or of the map), over land. By right it belongs to whoever holds it on that day: two states, two capitals, a border that is a front.
4. **The army.** Divisions of peace are dissolved into what stood in each garrison: `men` of the table, scaled by what the army really had that day, and `volunteers` beside them. These are small: columns of 1,000 to 4,000 men.
5. **What is divided.** Men, guns, gold, stores: each side has a *chest* (`Split::Chest`), by what lay where; a country with books of its own (docs/accounts.md) keeps them, less what the other side holds.
6. **Two governments.** The state that was there keeps its number, name, treaties and debts. The other gets a free country number, a name, colours, a government that thinks with the same rules (a power of `src/states`, made on that day out of the old one with the row's changes). All others are neutral to both.

## How it is fought

By the staffs that fight every war. What is special follows from the tables: columns are loose (long orders, little training), and become brigades and divisions when there are men, guns and time (`kinds.tsv`: `becomes`, `after`). Each month a side calls up the same small share of the people it holds (`splits.tsv`, `levy`); guns come from the chest and from others. Troops cut off by the sea go over by ship if the way is safe enough, or by air with the transport aircraft there are (`Lift`).

## How it ends

By the rules there are: an army with nothing left (`Nation::fallen`), or a government so worn that it lays down its arms (docs/prewar.md 5.7; there is nothing to sign, for both want the whole country). Then one state is left, with the number and the name of the old one, whoever won: its land, its army, its chest and its debts. The government of the loser goes abroad if somebody shelters it.

## Numbers

| What | Where | Whose |
|---|---|---|
| Garrisons, sides, days | `data/oob/spain_1936-07.tsv` | Spanish Wikipedia, read |
| Towns and their side about 22 July | `towns.tsv` | the garrisons and memory of the usual maps |
| Armies at nine moments | `data/oob/spain_armies.tsv` | English Wikipedia; the measure, not an input |
| Levy: 3 in 1,000 people a month | `splits.tsv` | ours, from 250,000 and 220,000 men in December 1936 and 700,000 each in January 1938 |
| Training, orders, what a column is | `kinds.tsv` | ours |

## In the save

Part 28 of the campaign (docs/campaign.md, Saving): `Split`, its lifts, and whose each square is by right. Written only where a state has split; the mark stays. A war in which nobody splits has the bytes it had.

## What is told and never chosen

What both sides did to people stands in the record, by month, with number and source (`data/countries/ES/record.tsv`). No rule, paper or price touches it.
