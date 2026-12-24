# Landings, and coming away by sea

What a player does with it, what the rules are, who decides. Voyages of troops to a harbour or an empty shore are in docs/navy.md ("Troops by sea"), fleets and air fleets in docs/sea-and-air.md, the book of tasks in docs/campaign.md.

## What was there, on 24 December 2026

- A division can be shipped to a harbour of ours or a friend's, or to an enemy's shore **where nobody stands**. A shore with an enemy on it is refused. Nobody can be taken off a beach.
- War on Norway is declared (`acts.tsv`, row `norway`) and **nobody sails**: `gather()` finds no border and gives up; Denmark is taken by land, Norway is an enemy for years without a shot.
- A coast counts in the book of tasks only where an enemy holds land within 160 km of it, with a fixed number of divisions. What he could bring over is not asked.
- `chargeFleet()` and `chargeAir()` stand ready, and no staff calls them.

## What a player does

1. Divisions or an army in hand, he points at an enemy's shore. **One slip**: the staff's opinion in plain words, and what happens if it fails ("If the harbour is not taken in ten days, two of the five divisions must come back"). Then four lines: who goes and from where; the day and the hour, with an earlier and a later one beside it; who stands there; who rules sea and sky. Under "More": ships and days at sea, the first wave, the shore, the second week, the price. "Prepare" is the stamp.
2. **Weeks of preparation**: trains to the harbours, ships taken out of trade, a rehearsal. The slip shows how far it is. He may put the day off or call it off. The other side may notice, and he is told when it seems to have.
3. **The day.** Ships sail so that they are there at the hour. Submarines, aircraft and warships find them as they find any convoy. Then waves, hour by hour, against whoever stands there. Held, or thrown back into the sea.
4. **The beachhead** is a front with a staff of its own. It lives on what comes over the beach, and later through the harbour. That is what the second week is about.
5. **Coming away** is the same slip from the other side: divisions with their back to the sea are taken off, men first; guns, lorries and tanks stay. How many a night, how many days, how many will be left.

## The rules (`src/campaign/shores.hpp`: numbers in, numbers out, no map; `out/test_shores` holds them against history in a second)

| | |
|---|---|
| Moon and tide | The moon by its 29.53 days. Tides by `data/navy/tides.tsv`, one row a coast anywhere in the world: range at springs, hour of high water at full and new moon. The hour: first light, on a rising tide where there is one; boats that need calm water do not go in winter gales |
| First wave | Landing craft a country has (`data/navy/craft.tsv` by country and year; what is built comes on top). Whoever has none goes in ships' boats, or by surprise straight into a harbour with warships |
| The shore | From the ground: open beach, dunes, marsh, hills to the water, cliff; a harbour is a place of its own. It says how many men an hour get ashore, and how many of them are hit |
| The fight | That of `combat.cpp` with what is ashore by then, the ships' guns that are really there and the aircraft over it; men in the water are hit twice as often. It goes on until one side breaks |
| Food and shells | So many tonnes a day over a beach (fair weather), through a harbour by its size and the days since it was taken, more with an artificial harbour from the year a country can build one; less what is sunk on the way |
| Coming away | So many men an hour from a quay and from a beach, by day a third of that under an enemy's sky. Of each division the men go first |

**The same sum for everybody** (`command::shore()`, beside the sum for an attack by land): worth of the shore, what gets ashore in three days against what would meet it, ships, sea, sky, supply, price, what it lays bare. Each is told in one sentence. Norway 1940, Britain 1940, Crete, Sicily and Normandy stand in the test as numbers without names: the sum has to say yes, no, yes by air, yes, yes, and no to Normandy two years earlier.

## Who decides

- **A government** wants a country over the sea (`acts.tsv`): its staff answers with this sum (`answers_()`, `states::Can`), and what is resolved gets ships, harbours and a day (`resolved()`), several at once if there are ships for it.
- **A supreme command** in a war looks once a week at the shores its enemies hold, takes the best three to the sum, and prepares the one that is worth it. What it lacks most, sky or sea, becomes the task of its air force or its fleet.
- **On the other side** a coast is worth guarding by what could be landed there: his ships and craft, not his whole army. Preparations that are seen move divisions to the coast, and those stand near its harbours.
- **Fleets and air** (`purposes.cpp`), every morning: cover our landing; go for his; stop what threatens home; guard the lanes when what feeds the country is being sunk; stay in harbour when losing the fleet would lose more. If nothing presses they have no order, and do what they did.

## Truth

Every man who sails is in the end ashore, drowned, fallen, taken or back; `out/test_landing` counts them each hour. What is told begins with the dead and with those who are left behind. No crime is a reason, a lever or a gain anywhere in it.

## Seams

- What one believes of a coast is `believed()` and `known`: reports take their place there (tree ground). A preparation that is seen is `Landing::known`, by country.
- Landing craft that are built: `Campaign::craft(nation)` adds them to the table (tree webgpu-fix).
- Land over the sea that lives on ships, Tripoli and Tobruk first: `Campaign::overWater()`, the same tonnes a day as a beachhead. No sea is named in the code.
- Save: part 25, only if there is a landing or an evacuation.
