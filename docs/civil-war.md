# A country at war with itself

One rule for every country: a state splits in two, both fight, one is left. Spain in July 1936 is the first row of the tables. Code: `src/campaign/split.cpp` (the split and its end), `levy.cpp` (what both sides raise and get), `load_split.cpp`; `out/test_split`.

## How a state splits

1. **When.** A fact of the governments (`data/states/acts.tsv`, or a step of a path) that a row of `data/split/splits.tsv` names. For Spain it is `rising`: it needs 20 April 1936 behind it and is likeliest in July, so the day drifts in every war, and in some it never comes.
2. **Who goes where.** With tables: towns (`towns.tsv`), garrisons (`forces.tsv`), ships (`ships.tsv`), air groups (`wings.tsv`), each with its side and its source. Without: by rule. Every division throws once: how firm the state is (`will` of powers.tsv), how far it lies from the seat of the government (the nearer the more loyal), what its corps does (staffs go together: three times in four). A town follows the strongest garrison within 60 km; ships follow their harbour, one in four does not; aircraft follow their field.
3. **The land.** Every square follows its nearest town of the tables (or of the map), over land; `reach` says how far a town's hand goes, for Sevilla less than for Burgos. Towns where it hung on hours have a `doubt`, so that no two wars begin with the same map. By right it belongs to whoever holds it on that day: two states, two capitals, a border that is a front.
4. **The army.** Divisions of peace are dissolved into what stood in each garrison: `men` of the table, scaled by what the army really had that day, and `volunteers` beside them. These are small: columns of 1,000 to 4,000 men.
5. **What is divided.** Men, guns, gold, stores: each side has a *chest* (`Split::Chest`), by what lay where; a country with books of its own (docs/accounts.md) keeps them, less what the other side holds.
6. **Two governments.** The state that was there keeps its number, name, treaties and debts. The other gets a free country number, a name, colours, a government that thinks with the same rules (a power of `src/states`, made on that day out of the old one with the row's changes). All others are neutral to both.

## The second user: a government that has been overthrown

The row `coup` hangs on a step of Germany's path "The officers against Hitler" (`de_officers4`). When Hitler is arrested, in 60 of 100 wars (`chance`) the SS, the party and part of the army do not follow. It has no tables of towns and garrisons, so the rule decides, with some words of its own:

- `stays`: so many of a hundred divisions follow the new government, more near Berlin; `never`: those whose name begins so do not. A town with a garrison goes with it. One of 100,000 people without a garrison throws by the same odds, a smaller one goes with the next.
- `regime other`: the other half is the government that has just been overthrown. It keeps the wars of the state: whoever was at war with Germany is at war with both. Nobody is asked whether he will lead it. If it wins, the deeds of that state go on in the record as in history (`States::ended`); while it holds land, the record says that they go on there. No price and no gain hangs on it.

All numbers of that row are ours: nobody knows who would have followed whom.

Walked once by a Germany led by the computer (24 December 2026, seed 1, in a copy of the data in which the officers begin at once and cannot fail): Hitler is arrested on 5 October 1939, the war inside Germany goes to and fro over Frankfurt, Cracow and Breslau and ends after four weeks, on 2 November, when Munich and Königsberg have fallen. Germany then asks everybody for peace. Paris and London said no (32 points of favour stood against their mistrust, a young war and the first step that nobody likes); since both had said that their quarrel was with that government (from memory: Chamberlain on 4 September and 12 October 1939) the step now weighs 48, and on 5 November all seven sign. In the west Strasbourg fell on 12 October and was French again on the 14th. In history's data the way there takes weeks more and fails more often than not.

## How it is fought

By the staffs that fight every war. What is special follows from the tables:

- **Columns.** Loose, little trained; they become brigades and divisions when there are men, guns and time (`kinds.tsv`: `becomes`, `after`).
- **How far a column goes.** It has no train of its own: a town behind it feeds it, as far as `reach` says (militia 80 km, columns of the army 120). Those on foot stay with towns that were theirs from the first day; those on lorries (the Moroccan columns, 200 km) go from town to town, and the last one they took feeds them on: Sevilla, Mérida, Talavera, Toledo, Madrid. `leash`, `asFar`, `feeds`. Without it militia took Valladolid and Salamanca in the first two weeks.
- **Villages.** Each has people of its own side with rifles: it changes hands when a column comes by (24 km), not because the next one has. A small column that is shut in eats there (`kVillages`): it gives up when it is beaten, not when it is hungry.
- **Towns.** Where nobody but its own people can hold a town when the enemy comes near, they do; beaten, again after a month. A town that was taken gets a guard of half as many (`militias()`).
- **Whoever is new** belongs to the high command, which sends him by rail to the army that needs him most.
- **Offensives.** In the first 105 days every column goes for itself. After that there are shells for one army of a side at a time, two with more than 900 guns, for six weeks each (`turns`).
- **What comes in.** Each month a side calls up the same small share of the people it holds (`levy`); guns come from its works, out of the chest and from others (`stream.tsv`: a government's act, so many days later, so much a month, for gold or on credit, until the act in `unless`). What lies there and what comes stands on the player's own country page and under Economy (`inStore`).
- **Over the sea.** Troops cut off go by ship if the way is safe enough, or by air with the transport aircraft there are (`Lift`).

## The player

- **He leads the state that was there.** In spring he hears of plots, each war other ones (`signs.tsv`), without a proof. What he decided then counts on the day (`within KEY N` in an answer's effects, `Campaign::Eve`): loyal garrisons, rifles for the unions, crews of the fleet, staffs for Madrid.
- **On the day of the rising he may go over.** A paper with four days to answer, "Lead the Republic" first; `Campaign::choice()`, `choose()`. What he goes over to is then his; the old side is led by its staffs.
- **As somebody else** he gets the paper of his government (arms for one side, the pact of London), and can take back later what he sent: `legionhome`, `itleaves`, `fropen`, `gbarms`.
- **A government can leave its capital** (`leaves` in splits.tsv: for Spain `esvalencia`). Then its seat is `seat_state`, and the fall of Madrid is that of a large town and not of the capital.
- **Facts for papers:** `siege:ES`, an enemy within 16 km of the seat of its government; `within:ES` while the state is in two, `anew:ES` once one side of its war rules it (or, in a war begun in 1939, from 1 April 1939). What Franco's Spain is asked from 1939 on waits for `anew:ES`, so the Republic is not asked it if it has won.

## How it ends

By the rules there are: an army with nothing left (`Nation::fallen`), or a government so worn that it lays down its arms (docs/prewar.md 5.7; there is nothing to sign, for both want the whole country). Then one state is left, with the number and the name of the old one, whoever won: its land, its army, its chest and its debts. The government of the loser goes abroad if somebody shelters it. If the other side has won, it owes nothing that the old government promised, and is owed nothing: treaties, words, trust and pacts end with it; those who helped it have something to its credit. The foreign units go home. After two months the war army follows, a few divisions a week, until one in a hundred people is left with the colours; where the player governs, only when he has signed that (`home` in splits.tsv).

## Numbers

| What | Where | Whose |
|---|---|---|
| Garrisons, sides, days | `data/oob/spain_1936-07.tsv` | Spanish Wikipedia, read |
| Towns and their side about 22 July | `towns.tsv` | the garrisons and memory of the usual maps |
| Armies at nine moments | `data/oob/spain_armies.tsv` | English Wikipedia; the measure, not an input |
| Levy: 3 in 1,000 people a month | `splits.tsv` | ours, from 250,000 and 220,000 men in December 1936 and 700,000 each in January 1938 |
| Training, orders, what a column is | `kinds.tsv` | ours |

## In the save

Part 28 of the campaign (docs/campaign.md, Saving): `Split`, its lifts, and whose each square is by right. Written only where a state has split; the mark stays. A war in which nobody splits has the bytes it had. The new government is written with the others, with its own row, and has a place that is kept for it (docs/powers.md), so the war opens in a program whose tables have more powers: `out/test_split` tries it with three.

## What is told and never chosen

What both sides did to people stands in the record, by month, with number and source (`data/countries/ES/record.tsv`). No rule, paper or price touches it.

## Seeing and testing

- `out/test_split` (3 s): Spain's split adds up, saves and loads the same, ends either way; Poland by the rule. `SPLIT_MAP=a.ppm out/test_split walk 1936-07-18 70` fights ten weeks and draws them (`SPLIT_ALL`, `SPLIT_UNITS`, `SPLIT_GONE`: who stands where; `SPLIT_SAVE`, `SPLIT_LOAD`: a long war in pieces).
- `WW2_RISING=1936-04-20` puts the first split on that day, in a game too. `WW2_RISING=1939-09-20:coup` does it for that row. Scripts: `civil-test`, `republic-test`, `otherside-test`, `coup-test` (tools/dev/plays).
- The measure is `data/oob/spain_armies.tsv`: Badajoz 14 August, Toledo 27 September, before Madrid early November 1936, the end in March 1939.
- **Two whole wars were run** (seed 1, 24 December 2026, before and after `turns`): Bilbao falls in October 1936, Madrid in May or June 1937, the war ends after 14 and 15 months, on 1 October and 2 November 1937, and the rising wins. In history it was 32 months. 450,000 men a side in the summer of 1937 (history: some 700,000 in January 1938). Four months later some 240,000 were left under arms.
- **As it stands with the powers and the weather's last piece in it** (seed 1, to 4 November 1936 only): no large town but Bilbao and Valladolid has changed hands, 290,000 men against 240,000, and the rising is not yet before Madrid, as it was in history in those days. The Republic has Valladolid. The end was not run again.
- **Still wrong:** it ends in half the time. From the summer of 1937 on whole armies are shut in and give up, and great towns change hands several times. The Army of Africa comes over by air alone: Ceuta and Algeciras are no harbours in `data/navy`, so there is no convoy of 5 August. Other seeds were not run to the end.
