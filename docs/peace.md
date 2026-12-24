# How wars end, and what comes after

`src/peace/` (no map, no files but `load.cpp`, whole numbers, `out/test_treaty`), `src/campaign/treaty.cpp` (what it sees and carries out on the map), `src/ui/table.cpp` (the page). Data: `data/peace/`. All sizes are ours. Who asks for terms, and when, stays with the governments (docs/prewar.md, 5.7).

## 1. What a player shall praise

In Hearts of Iron IV the winner spends points on a list of provinces, turn after turn, while the beaten are silent and the allies snatch. Here **one treaty of few articles** lies on the table, everybody who fought sits round it, each says by a sum he can read why he signs or not and **what he wants instead**, and after three to six exchanges it is signed or the war goes on.

## 2. The table

**When.** Somebody asks for terms (5.7) and there are terms to be had; a power is beaten to the last man and nobody fights on at its side; or somebody proposes to talk and the other comes (he comes if there is a treaty both would sign). **Who.** Both sides of that war: also the beaten, also governments in exile, also the small ones. A friend with less than a fifth of the men goes the way of the one he follows (Slovakia Germany's); not one with a fleet and lands overseas, however few divisions he has: he fights on, and there can only be an armistice. The beaten whose cause a friend still fights for elsewhere are not spoken of. Nobody signs away what belongs to a third who does not sit there. **The chair** is the strongest of the side that is winning; it lays down the first draft. The player drafts if he is the chair, else he answers it.

**Form.** *Peace* moves borders. *Armistice* is all there can be while an ally of the beaten side fights on: lines, garrisons, weapons, fleet, prisoners, and no land by right.

**Articles**, each one line on the sheet and one mark on the map: land to somebody, back to its country, or a country restored; an army of so many divisions; a zone without soldiers; who governs (stays, elections, the exile returns, one of the victor's choice); money for so many years; garrisons where and how long; the fleet; colonies; treaties (leaves its allies, attacks nobody); prisoners home.

**The sum.** Points as everywhere. An article *costs* whoever gives: a land by the share of its people it takes from the country and by who lives there, half if it was taken itself; a government put in by others 30, half a country occupied 10. It *gives* whoever wants: his own land, his claims (`wants.tsv`, stakes), safety by how much he fears the other. A land in the hands of somebody he fears costs him too: **that is where allies fall out.**
- *The losing side signs* while cost <= 75 − firmness (the firmness of 5.7, so its three prices 60, 45, 30 are treaties that cost 15, 30, 45).
- *The winning side signs* when it gets as much of what it wants as it can still hope for by fighting on: its odds, less its losses, the months, and other wars it has.
- Whoever does not sign names the article that hurts most, or the one that is missing, and asks for one change. A change that is granted binds him.
- After the sixth exchange: sign or go. An ally who does not sign goes on alone, or signs and remembers it.

**History** comes out of what was so, not of names: who wants the whole country offers nothing (Poland 1939); a limited claim is enough after two months of a costly war (Finland 1940); whoever has a fleet and an empire that would go on fighting at the side of somebody the victor cannot reach is offered an armistice with a part unoccupied (France 1940); the others lay down their arms and their government goes where its ally is (Norway, Belgium, the Netherlands, Greece).

**Memory.** What a treaty cost stays: alarm and will of the loser rise with it, of everybody else by what the victor took; a mild one lowers them. Each treaty has a *strain*: hardness, what has been done since, how strong the loser is again, how busy the victor. Above it he breaks the articles one by one, then all of it.

## 3. Armistice and exile

The part that stays unoccupied has its government, a small army, its colonies and its fleet at anchor. A government in exile has a host, the ships and men who follow it, a voice. Each fleet and each colony decides for itself: distance, whose guns are near, which government is the lawful one, who is winning. An armistice is broken by the victor (he marches into the rest) or by the other (the colonies change sides).

## 4. Occupied land

One entry for each country and occupier: administration (military, a commissioner, its own offices under supervision, a government of the occupier's choice), order, resistance, trains, works, troops needed and there. **Resistance** grows out of what this occupier does in this land by the record (`occupiers.tsv`), of too few troops, of hope: fronts that come nearer, the exile's voice; it falls when hope does. It cuts railways, burns stores, binds divisions. The player decides administration and troops. Reprisals, deportations, hunger follow from who occupies; they are told with number, date and source, raise resistance, bring no calm, and are neither a button nor a gain. Whoever frees a land reads what was found there (`sources.tsv`), only what had happened by that day, under that occupier.

## 5. Help without war

Kinds of `States::Deal`, weighed and answered like the others: weapons and goods (for money, for bases, for nothing), volunteers, trade, an embargo. What is agreed leaves one country's stores, goes by rail or ship on the lanes the navies watch, and arrives in the other's. Distrust of the enemy alone is not enough for a gift: it takes a word given, a stake, or a price; and who fights beside somebody the giver fears gets nothing.

## 6. In the code

| Where | What |
|---|---|
| `src/peace/table.cpp` | the sums (`value`, `needs`), what each would write (`wants`, `first`), what he asks for (`reply`), an exchange (`lay`, `step`, `settle`) |
| `src/peace/words.cpp` | every sentence on the sheet and across the table |
| `src/peace/hold.cpp`, `after.cpp` | land under foreign troops; what was signed |
| `src/states/after.cpp` | `ending()`: what a victor is content with, by rule; `agreed()`: what governments keep in mind of a treaty; who chooses whose government; a government that was replaced claims nothing more and commits none of the old one's deeds |
| `src/campaign/treaty.cpp` | `tableView()` who sits there and how he stands; `openTable layDraft passTable signTable leaveTable`; `enact()`; `keep()` payments, limits, treaties that are broken; `weariness()` talks after eight months |
| `src/campaign/occupied.cpp` | `holds()`, `garrison()`, `administer()`, `goAbroad()`, `goOverseas()`, `abroad()` |
| `src/campaign/help.cpp` | guns, aircraft, volunteers, goods by treaty, embargoes; `laneTo()` the way and what comes through |
| `src/ui/table.cpp` | the page. A paper asks who governs a land that has come under our troops. On a country's page (Diplomacy): who holds it, why its people resist, its government abroad, its treaties, and what can be done |

**Only where somebody plays.** `Campaign::affairs.on` is set by the front page for every new war and saved with it (part 21, only if there is something in it). Without it, as in `out/same` and the measured wars, everything is what it was: data/states/terms.tsv says by name how a war ends.

**One end, one voice.** A state that did what the record tells ends once: by its own people (a path, docs/paths.md) or by a treaty, whichever comes first (`States::ended`). The record then has its last entry and stops, its deeds do not happen any more, and the sheet no longer says that it stays. Two states that have declared themselves one (`unions.tsv`) ask nobody for terms alone, have one voice at the table, and when the land of the one is lost its ministers sit with the other: no second government speaks for it.

**In the save** part 21 begins with its version (2); part 21 of 24 December in the morning is version 1 and is read as well.

**Data** (`data/peace/`): `lands.tsv` who lives where, all with their share, and what became of the minorities; `wants.tsv`; `regimes.tsv` who asks for terms, who answers to a parliament, what it means that he stays; `occupiers.tsv`; `goods.tsv`, `sources.tsv`, `unions.tsv`. All figures from memory of the usual books: they wait for a second reader.

**Try it.** `out/test_treaty data show` prints every sheet with everybody's sum, in a second. `out/test_table show` (WW2_DATA) sets the situations up on the real map; `out/test_table war 1939-09-01 160 11` is a war nobody plays (TABLE_SAVE, TABLE_LOAD: in pieces), and where a table breaks it says who did not sign and why. Scripts: `tools/dev/plays table armistice broken held found after help`; `WW2_TABLE=France:Germany:46` in a scripted game sits these two down in the first morning of their war, the first having lost 46 % of its army and its capital.

**What nobody can do here:** offer, order or be paid for the expulsion of people, reprisals or murder. They are told: on the slip of a land ("As it was"), on the page of a land that is held, and in the record when it is free ("What was found").

## 7. Not there yet

The colonies follow their country as a whole (their own choice between Paris and London waits for Africa on the map). A land has one owner by area: there is no line through East Prussia or Silesia. Trade by treaty brings goods only to countries whose books are kept (the player's, and Germany's). The figures of `lands.tsv` and `occupiers.tsv` need sources beside each row. How often treaties are broken has not been measured over years. Measured on 24 December 2026 in two wars nobody plays (seeds 4 and 11): Poland beaten on 7 and 2 October 1939, France's armistice on 10 and 18 June 1940; Finland once overrun in two weeks of December 1939, once attacked only in August 1940.
