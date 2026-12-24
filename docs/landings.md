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
- **A country that is attacked over the sea** takes the help of whoever fights the same enemy (`history.cpp`), its government goes to land the enemy cannot reach soon and does not give up while there is such land, an army and help (`States::stays()`, `Campaign::refuge()`), and friends send up to three divisions there (`succour()`). Who is cut off beyond the water is taken away (`comesAway()`).
- **On the other side** a coast is worth guarding by what could be landed there: his ships and craft, not his whole army. Preparations that are seen move divisions to the coast, and those stand near its harbours.
- **Fleets and air** (`purposes.cpp`), every morning: cover our landing; go for his; stop what threatens home; guard the lanes when what feeds the country is being sunk; stay in harbour when losing the fleet would lose more. If nothing presses they have no order, and do what they did.

## As it stands

| Where | What |
|---|---|
| `src/campaign/shores.hpp`, `test_shores` | Moon, tide, hour; men over a beach or a quay; an hour of the fight; coming away; tonnes a day. Omaha 1,900 men (2,400), Utah 140 (200), Dieppe thrown back after 10 hours (9), Dunkirk some 300,000 (338,000) |
| `src/command/shore.cpp` | `Coast` in, `Landing` out: ten cases of 1940 to 1944 in the same test |
| `src/campaign/landing.cpp`, `test_landing` | `considerLanding()`, `considerAway()` lay it out; `orderLanding()`, `putOff()`, `callOff()`; `overTheSea()` each hour: `prepares()`, `noticed()`, `drops()`, `storm()`, `beachhead()`, `takeOff()` |
| `src/navy/troops.cpp` | A voyage with `storm` goes though the shore is held, waits for its hour (`leave`), into a harbour with the guns of the warships that carry its first men (`swift`); `putBack()`, `takeOff()`; escorts' guns and fighters keep bombers off |
| `src/campaign/supply.cpp` | Land that hangs together with nothing but a beach of ours is fed by `Landing::brings` against `needs` |
| `src/campaign/purposes.cpp` | `shoresOf()` once a week; `harboursOf()` for a war of choice over the sea; `coasts()`; `atSea()`, `inTheAir()` each morning |
| `src/ui/landing.cpp` | The slip, how it gets on, the map; front pages by `Event::Shore` (`shore.*`, `away.*` in `data/ui/pages.tsv`) |

**Played by the computer alone** (`test_landing north`, seed 1, the armies of October 1939 in March 1940): on 8 April Germany tells off five divisions for the harbours of Norway, the ships for Narvik sail first, on 30 April it lands at Oslo, Narvik and Bergen; the ships for Kristiansand and Trondheim are lost with some 11,000 men. The government of Norway goes to Trondheim, London sends three divisions there two days later, two armies of Norway lay down their arms on 19 and 29 May, and on the 30th the government gives up, after thirty days (history: 62). Germany's fleet stays in harbour from then on. With commanders, weather and reports (`test_landing norway` run twice, a landing at Oslo and Bergen on 12 March laid out by the test): three British divisions on the way to Trondheim the next day, one more later, and Norway lays down its arms on 13 April, after 33 days. Three new wars from the same March (seeds 1 to 3) attack in the west first, and nobody goes to Norway by the middle of May, though the sum says all the time that it can be done: whether and when is the government's choice, and only a longer comparison can say how often.
In July 1940, with France out of the war, nobody finds a shore worth it: Germany and Britain each see a sum far below what an attack needs. Two British divisions that a test sends to Naples or Palermo in September 1939, without a fighter over them, lose half their men on the way and are gone within three weeks.

**Not measured, and only a longer comparison can show it:** how often Norway is attacked and when, over many seeds; whether Germany ever lands in Britain (a few wars in a hundred would be right) and what happens then; what the tasks of fleets and air fleets change in the autumn of 1939 (marks 10 and 24 of PLAN-strategy.md); whether coasts that are guarded are missed at the front in May 1940.

**Weak**
- Divisions that help such a country hold their harbour and what lies about it; they do not go over to the attack, and no staff of theirs is there.
- A landing is fought by the theatre's rules, division against division on 8 km, also in a war by companies.
- No mines and no coast guns in the way of the ships; no wrecked harbour before somebody takes it; a gale puts a landing off, but does not sink craft.
- Who rules a sea is asked by fleets and their distance (`Navy::masters()`), not by what is at sea that day. A landing sets out from a harbour in a sea that the enemy does not rule, if there is one within 1,500 km.
- Several short evacuations from one place follow each other (Dunkirk in April 1940: a dozen, some of them of nobody); together they bring away some 120,000 men, history 338,000.
- What is taken out of trade for a landing costs the trade nothing yet.
- The craft in `data/navy/craft.tsv` and the tides are from memory.

## Truth

Every man who sails is in the end ashore, drowned, fallen, taken or back; `out/test_landing` counts them each hour. What is told begins with the dead and with those who are left behind. No crime is a reason, a lever or a gain anywhere in it.

## Seams

- What one believes of a coast is `believed()` for a staff of the computer and `known` for the player (docs/intelligence.md). A preparation that is seen is `Landing::known`, by country; a deception about a landing does not exist yet.
- Landing craft that are built (docs/arsenal.md): `craft(nation)` adds `craftBuilt` to the table, `Navy::shipping()` the transports; boats before a beach fare as the men in them do (`craftLost()`).
- Land over the sea that lives on harbours (Tripoli, Tobruk) is fed by tree world (`Ground::harbours`); a beachhead only by the ships of its landing. No sea is named in the code.
- Save: part 25, only if there is a landing or an evacuation.
