# The seas beyond Europe's chart

Europe's sea is water in squares, with every ship in its place (docs/navy.md). Beyond it there is the whole earth, and nobody could pay for squares of that. So the oceans are **a net**: harbours, narrows and points where a
course turns, with ways between them that are measured over the ball. Whoever is under way there has a way and a clock; he costs nothing by the hour, and still is somewhere.

## Ways

| Where | What |
|---|---|
| `data/navy/oceans.tsv` | 237 points: harbours with their size and the fleet that used them in 1939, narrows with those who can shut them, turning points, and the gates to Europe's chart. New rows go to the end: a saved war knows harbours by number |
| `data/navy/ocean_lanes.tsv` | Where a way bends round land. Made by `out/sealanes data/navy/ocean_lanes.tsv` out of the shores of the globe; run it again when a row of oceans.tsv has changed |
| `src/navy/net.*` | `Net::way(from, to, shut, draught)`: the shortest way; `along()`: where one is after so many miles |
| `src/navy/ocean.cpp` | `Navy::course()` from any harbour to any other of which one at least lies out there, by the gate that makes the whole way shortest; `abroad()`: where a squadron is; `cross()`: it sets out |
| `out/test_oceans` | Every way against the shores of the globe, the sums against tables of distances (a second); `FROM TO`: one way; `war`: a squadron of 1939 from home to Singapore, saved half way and called elsewhere |

- A station (`Port::station`) is a harbour of the net. Those that `ports.tsv` does not know come behind all others, so no number of an older war changes. No ship of the lists for Europe lies there on the first day because of it (`far_bases.tsv` still says where she is counted).
- What leaves the chart sails to a gate, over real water, and goes on from there; what comes in appears at the gate it has sailed to. It is the station's usual gate unless another way is shorter by a seventh, or that one is shut.
- The canal is shut to whoever is at war with the country that holds it. A steamer goes round Africa when the enemy rules the sea on the way to the canal, a squadron does not mind.
- Whoever is called elsewhere in the middle of an ocean goes on or turns back, whichever is shorter, from where he is.
- Saved as part 34 of a war, by the names of the points, only if somebody is under way. An older war gets clocks that fit when it is opened (`clocks()`).

Liverpool to Rangoon is 7,994 sea miles through Suez, 33 days at ten knots, and 11,632 round the Cape, 48 days.

**Held against a table.** 28 distances of *Distances Between Ports*, Pub. 151, 11th edition (U.S. National Geospatial-Intelligence Agency, 2001; a work of the American government, in the public domain there) stand in `out/test_oceans`; all agree
within five per cent and forty miles, most within two per cent (San Francisco to Manila 6,230 against 6,221, Yokohama to Singapore 2,875 against 2,889, Rangoon to Port Said 4,681 against 4,696). Farthest off: Colombo to Rangoon (1,182 against 1,268)
and Hong Kong to Manila (588 against 631), for ours end where open water begins and the table's at the quays; Yokohama to Hong Kong (1,673 against 1,585) and Kobe to Vladivostok (856 against 805), where the net goes round by a point too many.

## The navies out there

Japan's, America's and the few great ships of the others are ships and squadrons like all others (`Navy::ships`, `squadrons`), each by name, with the harbour where the lists have it; submarines are known by flotilla only, and their boats have numbers.
They lie on stations and stand behind Europe's in every list, so nothing of Europe's changes its number and no dice fall otherwise. A war that was saved before they were counted gets them, as on its first day, when it is opened.

| Where | What |
|---|---|
| `src/navy/enroll.cpp` | Out of `data/world/ships_*`, `submarine_flotillas_*`, `ship_classes.tsv`, `data/navy/{carriers,admirals,ocean_trade}.tsv`, `fleets.tsv` |
| `src/navy/admirals.cpp` | What the staffs do. `oceans()` by the hour, `admirals()` once a day, `encounters()` every four hours, `prowlers()` against trade once a day |
| `src/navy/ocean_fight.cpp` | `battle()`: waves of aircraft, then guns by the rules of Europe minute by minute (`tactics.hpp`), on an empty sea |
| `src/campaign/sea.cpp` | `afarAtSea()`: whose the harbours are, which wars have been resolved, where armies go ashore, by the account of the wars afield; `oceans()`: oil out of the tanks, landings that lose their cover |
| `src/ui/oceans.cpp` | What is seen with the page Navy open from 1,200 km up: ways of trade, squadrons in harbour, forces and squadrons under way |

**A force** (`Force`) is several squadrons that sail together with one order, and a clock. Its staff thinks once a day, in this order:
1. *The enemy's ships in his harbour, by carrier.* When his own government has resolved on a war (`States::prepares`), or once a week while there is one: what it would sink, against what the other's aircraft would sink of it and what the way costs. Carriers come together first.
   Before the first shot a force waits out of sight; whoever is struck within a day and a half of the first hour of a war is struck asleep. No harbour, no country and no day is named anywhere.
2. *In peace* the battle fleet goes to the great harbour of its own that is nearest to him it fears, once a week the question.
3. *Cover for a landing* of its own or a friend's, as strong as what the enemy could bring there.
4. *Go for his forces*, seen at sea or before a coast, at the odds this navy asks for (`daring`); one such venture in six days. Great ships fight within 3,000 miles of home, farther only from a harbour that the enemy's aircraft leave alone.
5. *Submarines* on the ways he lives by, two boats in three; *his coast shut*, where he has nothing to prevent it; *our ways guarded*, once his boats are out.

**A meeting** is a throw every four hours for two that are within reach of aircraft or sight of one another. Aircraft fly up to three waves; what is not sunk or gone by then may come to guns. The shore's aircraft join in within 450 miles: each country has a number of them out there, which stands where the enemy is near.
**Fuel**: a mile costs each ship its share; a fleet reaches as far as its shortest-legged ship and the tankers of its navy let it. What is burnt comes out of the country's tanks (22,000 tons are a day of Japan's, `FarWord::oil`).

**What this makes of it**, navies alone, America's fleet drawn to Pearl Harbor by what it fears of Japan, war resolved on for the sixtieth day, then 65 days of it (`out/test_oceans fleets 125 SEED`, seeds 1 to 3, 24 December 2026). Nobody tells Japan's staff where to go:

| | Seed 1 | 2 | 3 | December 1941 to February 1942, from memory |
|---|---|---|---|---|
| First hour of the war | carriers off Pearl Harbor | the same | the same | the same |
| sunk there, aircraft lost | 2 ships, 33 | 4 ships, 33 | none, 48 | 4 battleships on the bottom, 29 |
| Battles | 20 | 25 | 20 | some ten |
| America's great ships and cruisers lost | 14 | 11 | 3 | 5 |
| Japan's | 4 | 10 | 5 | none greater than a cruiser |
| Allied steamers sunk by Japan's boats and ships | 24 | 26 | 39 | some 60 with those taken in harbours |

Too many battles, and America's carriers lie in harbour too long after a blow. In a whole campaign (`out/test_oceans pacific`: the four put at war in September 1939 by force) the American fleet lies in California, out of reach, and Hong Kong is struck instead.

### Known to be wrong
- Nobody but the staffs leads these fleets yet: a player can move a squadron from station to station and look on.
- Aircraft of the shore are one number to a country, not units; carriers get new ones within days as long as they lie in harbour.
- A battle out there is told in one line and cannot be watched or broken off.
- British and French squadrons overseas are not strengthened from home when Japan threatens.
- What is sunk on the ways of trade out there is counted (`losses`), and reaches no economy yet.
