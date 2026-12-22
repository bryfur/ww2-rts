# The war at sea

Every warship of every navy is there by name, some 2,450 with the small craft, and lies where it lay on the first morning as far as that is known. Ships sail in
squadrons with orders; merchant ships are a flow on routes. Nothing is told in advance: what a command meant to do is an intention with a weight, and what comes of
it is worked out. Code: `src/navy/`, data: `data/navy/` and the ship lists of `data/oob/`.

## How an hour goes

`Navy::plan()` lays an hour out before it is shown: staffs decide, squadrons get their way, who meets whom is found, fights are worked out minute by minute. While the
hour runs, everything may be asked for any second of it (`at`, `lead`, `astern`, `merchants`, `salvoes`, `clashes`). `settle()` books it when it is over and hands out the
news. So a picture never decides anything, and an order takes effect in the next hour at the earliest.

- **Stored state is whole numbers.** Chance is a function of seed, hour, purpose and who asks (`Navy::chance`; `lot` is the same at every hour). Same seed, same war.
- **The land war is told through `Shore`** (src/campaign/sea.cpp): who holds a shore, who is at war, where the army wants ships' guns, which aircraft may fly. The navy
  gives back shells on the land (`falls`; in a battle of companies `sim::Battle::outside`), aircraft shot down (`shot`) and news.
- **What a side knows** is `known[nation][squadron]`: a report with an hour, a place, a number and a kind. Staffs and the player see no more of a foreign squadron.
- `WW2_NO_NAVY=1` leaves the sea out. The war on land is then the same to the last man as without this area.

| File | What |
|---|---|
| `water.*` | The sea in squares of 4 km with the links between them, narrow ways, shoals, the shortest way. Read from the map, or from `europe.sea` beside it |
| `navy.*` | Ships, squadrons, sailing, berths, who sees whom, the player's orders |
| `staff.cpp` | What a command does with a squadron: ideas with a value, the best is done. `plans.tsv` adds intentions |
| `fight.cpp` | Guns, torpedoes, submarines and their hunters, guns on the shore, mines against warships, aircraft against ships |
| `trade.cpp` | Merchant ships, convoys and escorts, blockade, submarines and mines and aircraft against trade |
| `load.cpp`, `save.cpp` | A start out of the data; the saved part, with a mark of its own (`WW2NAVY` and a digit) |
| `layer/` | The picture: `fleet.cpp` fills `Game::vessels`, `hulls.*` draws ships and shore guns, `sea.*` is what the interface asks |

Programs: `out/navy` plays whole wars and prints losses beside `data/oob/sea_losses.tsv` (`--runs`, `--days`, `--seed`, `--log`, `--squadron NAME` or `all`); `out/lanes` makes `lanes.tsv` anew when
harbours or passages change; `out/test_navy`.

## Rules in short

**Sailing.** Speed and range by class. Fuel for a mile rises with the square of the speed over the cruising speed. In harbour 9 knots. Passages may be closed by their owners; ships keep away from
minefields they know and from enemy guns on the shore.
**Sight.** 24 km in clear weather, less in rain, snow and fog, by squares of 150 km and by the hour; about a fifth of that by night. A submarine is seen from 1.5 to 2 km.
**Gunfire.** Ships close or draw off by the odds, the task and the harm so far. Hits by range, size, light and crew; what a shell does by its weight against the armour.
**In port.** A destroyer coals in some ten hours, a battleship in a day. A wrecked destroyer is mended in about four months, a battleship in a year.
**In a neutral's port** a ship of a country at war is interned.
**Trade.** `data/oob/sea_routes.tsv` says how many ships a month sail between two harbours. A route stops for ice, for war between its ends, by the blockade of a stronger navy (one ship in twenty still gets
through, ours) and when a harbour is lost. From the days of `convoys.tsv` ships leave together in columns, with real squadrons as escorts.
**War on trade** by each navy from the days of `conduct.tsv`: unseen sinking by submarines, mines by destroyers and seaplanes, bombers against merchants.
**Merchant ships** keep off the lanes of peace and off each other, by the water there is on either side. Outward convoys part 800 km out.

## Where the numbers come from

| What | Where it stands | How sure |
|---|---|---|
| Names, builders' data, harbours of ships | `data/oob/ships.tsv`, `submarines.tsv`, `small_craft.tsv`; a list of its own, `ships_1936-01-01.tsv`, for the other start | with a source in each row |
| Speed, range, guns, armour, torpedoes by class | `classes.tsv` | **mostly from memory of the usual handbooks, to be checked** |
| Places at sea on 1 September 1939 | `at_sea_1939-09-01.tsv` | who was at sea: sourced; where exactly: often ours, and said so |
| Intentions | `plans.tsv` | sourced; the weights are ours |
| Days of convoys, mines, air attacks on trade | `convoys.tsv`, `conduct.tsv` | sourced for Germany and the British convoys; some from memory |
| Ships on a route | `data/oob/sea_routes.tsv` | tons mostly sourced, ships in part ours |
| 90 and 407 shells of Schleswig-Holstein on the first day | `fight.cpp` | one weak source |
| Everything a rule multiplies with | in the code, beside the number | ours, unless a source stands there |

**Submarines against merchant ships** go step by step (`Navy::submarines`): seen, headed off, fired at, struck, sunk. From Dönitz's war log (uboatarchive.net, PG 30247 to 30256): 39 % of the torpedoes strike
(at least 25 % of all shots were failures of the torpedo, and those were 40.9 % of the shots without result); prize law against armed enemy ships until 4 October 1939, nothing under prize law close to the enemy's
coast; ocean boats go to the ocean; ten boats called home on 7 September; how long a boat is out and in port. Ours, by reasoning: how far one sees, how often a boat gets into place, that a boat near the enemy's
coast is under water by day (300 km), no attack in a gale, that ships spread over the water beside the lanes. None of these numbers was moved to reach a sum of losses, but **the steps were looked for because the
first sums were too high**, and what is ours was chosen by one who knew them.

**Mines** are set by what one field sank, not by the months: submarines' fields of nine mines 1.1 merchant ships in the mean (34 fields of 1939 and 1940 told of by naval-history.net), in the game about 1. How often
fields are laid was chosen while looking at the losses. So was how often bombers look for merchants and how often they hit.

**Measured apart from the losses**

| September to December 1939 | History | Game, 8 wars never looked at while the rules were made (seeds 101 to 108) |
|---|---|---|
| Ocean submarines at sea on an average day (Dönitz's log; a few gaps from memory) | 14.7, 6.1, 10.1, 5.1 | 13.3, 5.9, 9.6, 6.6 |
| Ships that sailed in convoy (Roskill) | 5,756 | about 7,000 |
| Of those sunk by submarines (Roskill) | 4 | about 13 |
| Convoys met by ocean boats, to the end of November | about 15 named in the log | about 30 |

**The losses themselves**, merchant ships by month:

| | History | The seeds the rules were made with (1 to 8) | Fresh seeds (101 to 108) |
|---|---|---|---|
| By submarines | 44, 27, 21, 26 | 38, 22, 20, 17 | 38, 14, 17, 16 |
| By mines | 8, 11, 27, 33 | 7, 17, 27, 30 | 7, 18, 24, 25 |
| All | 53, 46, 50, 73 | 47, 41, 50, 57 | 47, 33, 43, 51 |

The fresh ones are the better measure, and they say: about a quarter too few, submarines in October by half. Whoever changes these rules takes other seeds for the last look.

## Known to be wrong

- Submarines find convoys too often and sink about three times too many ships in them; of ships that sail alone they sink too few from October on.
- Germany loses destroyers on mining raids, about one a month; history none before February 1940.
- Trade at sea does not reach the war economies.
- No transport of troops, no landings, no wrecked harbours.
- Soviet submarines of 1936: some 50 of about 126 are there, the lists have no more. Many ships of 1936 lie where they lay in 1939, for want of a source.
- Warships are finished on the days on which history finished them, whatever a country orders and whatever it lacks.
- Aircraft of navies only lay mines. Scouting is a chance by distance from the nearest field.
- Wrecks lie at no particular depth.
