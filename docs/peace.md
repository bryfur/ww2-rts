# How wars end, and what comes after

`src/peace/` (no map, no files but `load.cpp`, whole numbers, `out/test_treaty`), `src/campaign/treaty.cpp` (what it sees and carries out on the map), `src/ui/table.cpp` (the page). Data: `data/peace/`. All sizes are ours. Who asks for terms, and when, stays with the governments (docs/prewar.md, 5.7).

## 1. What a player shall praise

In Hearts of Iron IV the winner spends points on a list of provinces, turn after turn, while the beaten are silent and the allies snatch. Here **one treaty of few articles** lies on the table, everybody who fought sits round it, each says by a sum he can read why he signs or not and **what he wants instead**, and after three to six exchanges it is signed or the war goes on.

## 2. The table

**When.** Somebody asks for terms (5.7) and there are terms to be had; a power is beaten to the last man and nobody fights on at its side; or somebody proposes to talk and the other comes (he comes if there is a treaty both would sign). **Who.** Both sides of that war: also the beaten, also governments in exile, also the small ones. **The chair** is the strongest of the side that is winning; it lays down the first draft. The player drafts if he is the chair, else he answers it.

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

One entry for each country and occupier: administration (military, a commissioner, its own offices under supervision, a government of the occupier's choice), order, resistance, trains, works, troops needed and there. **Resistance** grows out of what this occupier does in this land by the record (`occupiers.tsv`), of too few troops, of hope: fronts that come nearer, the exile's voice; it falls when hope does. It cuts railways, burns stores, binds divisions. The player decides administration and troops. Reprisals, deportations, hunger follow from who occupies; they are told with number, date and source, raise resistance, bring no calm, and are neither a button nor a gain. Whoever frees a land reads what was found there (`found.tsv`), only what had happened by that day, under that occupier.

## 5. Help without war

Kinds of `States::Deal`, weighed and answered like the others: weapons and goods (for money, for bases, for nothing), volunteers, trade, an embargo. What is agreed leaves one country's stores, goes by rail or ship on the lanes the navies watch, and arrives in the other's.

## 6. Steps

1 table, land, governments. 2 armistice, exile. 3 occupied land. 4 help and trade. Save: part 21, WW2CAMQ7.
