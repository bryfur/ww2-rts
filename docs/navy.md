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
| `fleets.cpp` | Squadrons under one admiral with one order: a task, a stretch of sea, a risk; what each of them does within it; what is worth doing; a fight decided anew |
| `trade.cpp` | Merchant ships, convoys and escorts, blockade, submarines and mines and aircraft against trade |
| `load.cpp`, `save.cpp` | A start out of the data; the saved part, with a mark of its own (`WW2NAVY` and a digit) |
| `net.*`, `ocean.cpp`, `enroll.cpp`, `admirals.cpp`, `ocean_fight.cpp` | The seas beyond the chart, and the navies there: docs/oceans.md |
| `tactics.hpp` | A fight minute by minute, for fight.cpp and for fights beyond the chart |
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
**News.** Small news from the sea goes to the two countries it concerns and their friends, large news to all. Every morning each country hears what its merchant navy lost and what its submarines report.
**The player's orders** go to a fleet, below, or to one squadron: to a place, a harbour, a station beyond the map and back, with a convoy, before an enemy's harbour. The staff's choice stands for all others.
**Trade.** `data/oob/sea_routes.tsv` says how many ships a month sail between two harbours. A route stops for ice, for war between its ends, by the blockade of a stronger navy (one ship in twenty still gets
through, ours) and when a harbour is lost. From the days of `convoys.tsv` ships leave together in columns, with real squadrons as escorts.
**War on trade** by each navy from the days of `conduct.tsv`: unseen sinking by submarines, mines by destroyers and seaplanes, bombers against merchants.
**Merchant ships** keep off the lanes of peace and off each other, by the water there is on either side. Outward convoys part 800 km out.

## Fleets

`fleets.cpp`; what it is for: docs/sea-and-air.md. A squadron belongs to a fleet (`Squadron::fleet`), by `data/navy/fleets.tsv` on the first day: its harbour, name or kind; who is not named there goes to the fleet whose base is nearest; a country without rows has
one fleet. A fleet's order (`Standing`) is a `Charge`, a `Risk` and `Waters`: a line and how far one keeps from it. `assign()` is the order, `leave()` takes it back, `consider()` says what it would mean.

- `think()` looks after a lost base, fuel and harm first, as for everybody (careful ships turn back at 82 % of their hull, usual ones at 70, at any cost at 45), then `serve()` finds the squadron's work within the order. False: it is no use for that, and its staff's old rules go on.
- One in two, two in three or all of a fleet are out at a time, by its risk. An enemy at sea or in port within the stretch or 60 km from it is gone for at odds of 1.3, 0.85 or 0.45 to 1, all ships of the fleet within 60 km counted together.
- **Convoys**: `escorts()` serves the convoys of such a stretch first, with two to four squadrons each, and goes with them as far as the stretch reaches, farther than the usual escort. Great ships cover the next convoy that comes by. **Blockade**: each squadron on watch stops a quarter
  to three quarters of the ships that pass (by how long the way within the stretch is), several of them together nearly all (`grip()`), and takes what it meets (`cruise()`). Norway's own waters are left alone. **Raid** by boats: `Order::Raid` within 90 km of the lanes; by warships: `cruise()`.
- **`decide()`**: before an hour is laid out the navy keeps a copy of itself, if a warship of the player's is at sea in a war (`was_`, some 1 ms). A decision in the middle of a fight goes back to that copy and lays the hour out again; chance is a function of hour and ship, so all that has
  been seen stays as it was, and the rest differs from that second on. Orders given meanwhile are made on both (`both()`).
- **Men** of a lost ship (`men()`) follow from how, where and in what month she was lost and are not kept: they change nothing in the war. Ours, held against a dozen losses of 1939 to 1941.
- Submarines of the small kind are not sent farther than 900 km (`reaches()`); destroyers lay mines when they are there between nine and half past two at night, on one night in eight by the usual risk.
- All numbers above are ours. An order changes only the war of whoever has one: 381 hashes over 16 days are those of the state before.

## Troops by sea

`troops.cpp`. A division goes in a `Voyage`: Gathering (the ships are together, the troops on their way to the quay), Loading, Sailing, Landing. The campaign asks with
`considerVoyage(unit, square)` and orders with `orderVoyage`; `stopVoyage` gives it up, or turns it back at sea. While it is on board its state is `OnShip`. At sea it is a convoy
like any other: escorts go with it before all others, submarines and mines take it as they take merchants, bombers and warships once somebody has reported it, and the
staffs head it off where it will be when they can be there. With each steamer that sinks go her share of the tanks and three in ten of her men, six in ten if she was the last; where
enemy warships sank her four in ten more are taken prisoner. What is not on board yet, or no longer, is not lost. Every man is with the division in the end, dead, taken or picked up (test_navy counts them).

- Every hour it asks again (`Navy::still`): are both harbours a friend's, is the shore free, is he still an enemy? On the way to the quay it is planned anew; on the quay the ships are sent to another harbour near
  the goal, or the men go ashore again; at sea they go to that other harbour, or home, or wait where nobody takes them in. If the harbour in which they lie is lost, whoever is on land there is taken.
- Many at once: `considerVoyages(units, square)` and `orderVoyages`; who finds no ships waits for those that come back (`waitsFor`). Asking for a dozen takes some 8 ms.
- A shore is refused for what is known of it, not for what is there: whoever stands there unseen is met on arrival, and the ships turn back.
- Harbours: ours or a friend's, of size 2 or more, joined to where the troops stand and are wanted by friends' land; one with an enemy's harbour within 650 km counts as 250 km farther away.
- A shore: any where nobody of the enemy stands on the square or beside it. The ships lie off it for days, and whoever rules that sea comes: on the Shetlands a German division lost
  8,700 to 13,000 men of 17,700 in three trial wars, and in a fourth all its ships before it was there.
- `risk` and `men` of the answer: thousandths of the ships and of the men the admirals expect to lose, from where the enemy's fleet is at home and his aircraft are based. Not from what is
  at sea in that hour. The share for warships was set by those trial wars; for aircraft it follows from the rule itself.
- A landing (docs/landings.md) uses the same voyages: `Lift::storm`, `leave`, `swift`, `light`, and up to eight times the ships, which `Navy::gathered` takes out of trade for some weeks. Bombers hit fewer steamers where escorts with flak are within 15 km and fighters of ours reach (`Shore::cover`).
- From no source, ours: a country has a fiftieth of its merchant fleet for troops (and whatever transports a player has had built, `Navy::shipping()`), in steamers of 3,500 tons; 2.5 tons for a man, 40 for a tank; 450 men an hour at a quay.

## Where the numbers come from

| What | Where it stands | How sure |
|---|---|---|
| Names, builders' data, harbours of ships | `data/oob/ships.tsv`, `submarines.tsv`, `small_craft.tsv`; a list of its own, `ships_1936-01-01.tsv`, for the other start | with a source in each row |
| Speed, range, guns, armour, torpedoes by class | `classes.tsv` | from the usual handbooks; 150 classes held against the data boxes of the encyclopaedia on 24 December 2026, the rest and most ranges from memory |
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

**Set by counting deeds, not losses:** attacks by submarines on warships (naval-history.net tells of a dozen by British ones in the four months; of the U-boats some twenty, by our reckoning), and
how many fields are laid (submarines some thirty, destroyers eight or nine).

**Measured on seeds nobody had looked at (301 to 308), 8 wars**

| September to December 1939 | History | Game |
|---|---|---|
| Ocean submarines at sea on an average day (Dönitz's log; a few gaps from memory) | 14.7, 6.1, 10.1, 5.1 | 13.8, 6.7, 9.8, 7.7 |
| Ships that sailed in convoy (Roskill) | 5,756 | about 7,000 |
| Of those sunk by submarines (Roskill) | 4 | about 17 |
| Convoys met by ocean boats, to the end of November | about 15 named in the log | about 32 |
| Merchant ships sunk by submarines, by month | 44, 27, 21, 26 | 32, 15, 16, 17 |
| by mines | 8, 11, 27, 33 | 4, 13, 22, 18 |
| all | 53, 46, 50, 73 | 37, 29, 41, 47 |
| Destroyers lost, British | 0, 0, 3, 1 | 0.2, 0.6, 2.2, 1.2 |
| Destroyers lost, German | 0, 0, 0, 0 | 0.2, 0.8, 0.8, 0.5 |

About a third too few merchant ships are lost. Before squadrons stayed where they have work, and before U-boats went round Scotland instead of through the Strait of Dover, it was a fifth: both changes
are right in themselves, so the numbers that were chosen by the losses before had made up for them. **This is not to be closed by turning those numbers**: too many are sunk in convoys and too few that sail alone.
Whoever changes these rules takes other seeds for the last look.

## Known to be wrong

- Submarines sink about ten ships in convoy in the last four months of 1939, history four; of all ships they and the mines sink some 190, history 222. Too few in September (38 of 53).
- Germany loses two destroyers in four months, history none before February 1940; most are torpedoed by British submarines in the German Bight.
- A magnetic field stays where it is until the way to sweep it is found, 110 days after the first ship was lost on one; what strays into it meanwhile is ours.
- What is sunk and what a blockade stops reaches every economy whose routes name a route of the sea (`sea` in its routes.tsv); whose do not lives on as history had it. The blockade itself is a rule by strength and nothing to order yet.
- No wrecked harbours, and no guns of forts against steamers off a shore. Landings on a shore that is held: docs/landings.md.
- Men saved from a steamer that enemy warships sank come home all the same; in truth many would be prisoners.
- Soviet submarines of 1936: 47 are there; 126 were in service a year later (rkka37), how many on 1 January 1936 is not known to us. oob looks for them boat by boat. Many ships of 1936 lie where they lay in 1939, for want of a source.
- Warships are finished on the days on which history finished them, whatever a country lacks, until somebody takes its yards in hand (docs/arsenal.md, src/campaign/yards.cpp): then by the work that is done on them. Computer-led countries never do. Ships that history finished after 1941 do not come unless somebody does.
- Aircraft of navies only lay mines. Scouting is a chance by distance from the nearest field.
- Wrecks lie at no particular depth.
