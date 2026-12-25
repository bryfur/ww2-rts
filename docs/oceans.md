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
