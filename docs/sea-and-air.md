# The sea and the air in a player's hand

Played on 24 December 2026, Britain and Germany from 1 September 1939, half an hour with the pages Navy and Air (state 330303b6). The rules of the two wars are in docs/navy.md and in the air part of docs/campaign.md;
this page is about who commands them and what he sees.

## What a player wants there

1. **To know what it is about.** Britain: does the food come, does the oil come. Germany: does the ore come, how much is sunk of what feeds the other. In ten seconds, without reading ship names.
2. **To say who goes where and what for.** "The Home Fleet closes the North Sea, the destroyers of Plymouth bring the convoys in, nothing risked." Then to look at his armies again.
3. **To be there when it matters.** Two squadrons meet: who, how strong, go on or break off.
4. **To see whose sky it is** over his army and his towns, to send a fleet of aircraft somewhere for something, and to read next morning what it brought and what it cost, in aircraft, crews and people below.

## What he could do until today

| | Stood | Missing |
|---|---|---|
| Navy | A list of twenty harbours; in each up to a dozen squadrons down to the "TB Target and PV ranging vessel"; an order for one squadron to one point (patrol, hunt, watch, shell, escort) that holds until fuel runs out | A fleet: nobody orders 120 squadrons one by one. An aim. A standing order. Any sign of the trade: in 17 days of war the sea on the map is empty blue, and what 40 sunk ships mean is a line of tonnes in the diary at 07:00 |
| Battles at sea | Worked out for the hour, told in one line when it is over | The player is never asked, and hears of the men last or never |
| Air | Commands with aircraft fit to fly; one task at one place or for one army, from the next morning | An area; by night; an escort; something kept back; harbours, factories, one's own country. Whose sky it is: nowhere on the map. What bombs did: "2 junctions cut". Whom they killed: nothing |

## What is built

**One gesture for both, the one armies have.** Take a fleet or an air fleet in hand (its counter, or its line on the left paper), choose the task, click a sea or a place, or paint the stretch; sign. "Its staff leads it" gives it back.

**Fleets** (`src/navy/fleets.cpp`, `data/navy/fleets.tsv`, `data/navy/areas.tsv`)
- A fleet is an admiral, a base, and squadrons; `fleets.tsv` says who belonged to whom at each start, by harbour, name or kind; who is not named there goes to a fleet by the sea he lies in. Ships are given from one to another; a new fleet can be raised.
- A sea is a line and how far one keeps from it (a click: a named sea of `areas.tsv`, or a circle). Nothing in the code knows a sea by its name.
- Tasks: seek battle, guard convoys, hunt submarines, close a sea, sink trade, lay mines, sweep mines, cover a landing, stay in harbour as a threat. Risk: careful, usual, at any cost: it moves the odds that are asked for, the harm that is borne, and how many stay in port to rest.
- What each squadron does within that is chosen by the staff's rules as before (`Navy::serve` beside `Navy::think`): fuel, repairs, weather, mines known, what has been sighted. A squadron that is no use for the task goes on as its staff wants.
- **Staffs of the computer use the same tasks**: `Navy::assign(fleet, order, false)`. A fleet without an order behaves exactly as before, bit for bit.

**What it is about.** With the page open the lanes lie on the map, as wide as what they carry, in the colour of how much arrives. On top of the paper three lines: what arrives, what was sunk against what was built, and what runs short first at home, in weeks. Behind them a page with every lane, its goods, and the books of each month.

**A battle at sea** comes on a slip while it goes on: ships by name, blow by blow; when it hangs in the balance the clock stops and he is asked: go on, or break off. The rest of the hour is then laid out anew from that minute (`Navy::decide`). A lost ship is told with her men first.

**Air fleets** keep their commands and get: an area, day or night, escort, a share kept back, and three more tasks (harbours and ships, factories, home defence).

**The bill.** Each raid on a town is kept with what it did and what is known of it: first what crews report, then what photographs show. Works are out of action through `nation::Economy::bomb`, junctions as before, and people are killed, by the rules of `src/campaign/bombs.hpp`, which are held against Germany 1940, London, Coventry, Rotterdam and Wilhelmshaven (`out/test_bombs`): whoever did it reads it, on the page and in the diary, in the same words for every country. Nothing is gained by it: there is no task "towns" and no effect but on works, railways and hours of work.

**Saves.** The mark stays; all of this is part 17, there only if somebody commands a fleet or an air fleet, or a town was bombed. `waits` stays last.

## As it stands

| Where | What |
|---|---|
| `src/navy/fleets.cpp`, `navy.hpp` | `Fleet`, `Standing`, `Waters`; `serve()`, `consider()`, `assign()`, `counsel()`, `decide()`, `men()` |
| `src/navy/layer/fleets.cpp` | What an interface may show: rows, sentences, lanes, books, fights minute by minute, ideas |
| `src/ui/fleets.cpp` | Left paper, slip, map, the page (What comes by sea, Sunk and built, Warships lost, Reports), the slip of a fight |
| `src/campaign/air.cpp`, `src/ui/air.cpp` | The same for the air; `airThink()` is its one idea a day |
| `data/navy/fleets.tsv`, `areas.tsv`, `building.tsv` | Who belongs to whom; named seas; merchant ships built in a year |

- **Ideas.** Navy and Air each propose one thing with its reason, "Look at it" puts it on the slip in pencil. They come from what is true in that hour: submarines reported where nobody hunts, lanes nobody guards, minefields on them, the enemy's trade; an army under the enemy's sky or attacking without
  bombers, a town that was bombed, the junction his trains run through. "Not now" is good for a week. Nobody is
  told to go into a sea behind narrows without a harbour in it, to hunt or to close a sea off the enemy's coast (`coast` in `Navy::counsel`), or to lay mines from the deck farther than one night's way.
- **What runs short first** is the least of oil, grain, ore, coal and rubber, by the country's own books: its store against what comes by sea and what is used. Copper and aluminium stand in the table only, for their stores are guesses.
- **The diary** has of the sea what counts: ships of ours, great ships of anybody, troops; of the raids on towns the first on each and those that kill forty and more. Every shot stands under Reports. A lost warship is told with her men first; a ship named after a town keeps her name.
- **A fight** is laid before him when a cruiser or three destroyers of ours, or a cruiser of theirs, are in it and it is not decided by numbers alone (2.2 to 1). "Leave it to them" is an answer. What he says holds for three hours.
- **Bases on the map**: ships in harbour are shown with the page open, in peace too; at sea always. Convoys are six short dashes, blue with an escort.

## Played through autumn 1939

As Britain to 10 January 1940 and as Germany to the middle of November, by eye. What it changed:

- 47 submarines sent to the Western Approaches sank 75 ships in six weeks, the boats of 250 tons among them. These stay within 900 km of their harbour now (`Navy::reaches`), and the others look for ships up to 180 km from the lane: 57 ships to 24 October, in history some 65.
- Destroyers laid 4,290 mines off the Thames in six weeks. Now by night only, and some 1,500 in five weeks; from October 1939 to February 1940 it was some 2,000 (from memory; Roskill has 519 mines for all German minelayers together in January 1940, and 157 for the destroyers in the night of 9 February).
- 118 bombers over Paris by day lost four in ten each time and flew again the next morning. Many together lose a smaller part (15 August 1940 stands in `out/test_bombs`), after a day that cost a fifth they are made up for five days, and the page Air proposes the night.
- Ships went down with all hands too often: the dead follow from how she was lost, not from the blows that sank her as well.
- A sea full of magnetic mines cannot be swept before the spring of 1940: the slip and the fleet say so, and nobody is told to.
- Nobody proposes any more that the few great ships of the weaker side go for trade off the other's coast; its submarines and its mines do.

## Weak, and next

- Ships beyond the map (stations of the Atlantic, Suez) belong to fleets but cannot be given a sea before those seas are on a chart; they can be called home by giving them to another fleet.
- An order for bridges is not there: "Railways" cuts junctions. Crews are counted when they are lost, not trained: a new aircraft brings its men.
- Carriers have no aircraft of their own in the rules: they count as guns and as hunters with their destroyers.
- Computer-led countries give such orders since 24 December 2026, when something presses: a landing, a coast in danger, lanes on which too little arrives, bombs on their towns, an attack of their army (`src/campaign/purposes.cpp`, docs/landings.md).
- H-class submarines are taken for H-class destroyers by `classes.tsv` (the first row with that letter): found while counting the men of H32, not mended here, because it would change every war.
- Small ships whose base is not on the map and has no coordinates in `small_craft.tsv` (the Yangtse, Shanghai, Haiphong, Tientsin, the Persian Gulf: some 25, half of them British river gunboats) are put into the greatest port of their country: `take()` in `src/navy/load.cpp`.
  Gnat and Cockchafer are bombed at London in September 1939 while they were in China. Not mended here for the same reason; `data/world/bases.tsv` knows where these places lie, and the nearest station is right for them.
- No yard loses its slips when its town is bombed; `building.tsv` goes on by the calendar.
