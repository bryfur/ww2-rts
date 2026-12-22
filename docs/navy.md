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

**Chosen while looking at the losses of autumn 1939**, so that those losses prove nothing for them: a submarine's chance at a ship, alone and in convoy, and its hits; how long it stays out; how often
mines are laid, how wide a mine reaches, how far a known field is shunned; how often bombers look for merchants and how often they hit.

**Measured apart from the losses.** Ocean submarines at sea on an average day, September to December 1939: 14.7, 6.1, 10.1, 5.1, counted from the sailings and returns in Dönitz's war log
(uboatarchive.net, PG 30247 to 30255; a few gaps filled from memory); the game has about 16, 5, 10, 7.

## Known to be wrong

- Submarines sink too few merchant ships and mines too many. By month the two errors partly cancel, so the totals look better than they are. Branch `navy` holds a new attack, step by step from
  the torpedo's own failures, which is not finished.
- Trade at sea does not reach the war economies.
- No transport of troops, no landings, no wrecked harbours.
- Soviet submarines of 1936: some 50 of about 126 are there, the lists have no more. Many ships of 1936 lie where they lay in 1939, for want of a source.
- Warships are finished on the days on which history finished them, whatever a country orders and whatever it lacks.
- Aircraft of navies only lay mines. Scouting is a chance by distance from the nearest field.
- Wrecks lie at no particular depth.
