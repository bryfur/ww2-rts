# When a war arrives at 30 November, 9 April or 10 May with another history behind it

For the campaign. `units_1939-11-30.tsv`, `units_1940-04-09.tsv` and `units_1940-05-10.tsv` say how history stood on three mornings. No program reads them yet. There are two ways to use them:

- **A start on that day**: take the file as it is, with `positions_*` and `positions_forts_*` of the same date. Nations that are not in it come from `units.tsv` and from what
  `units_later.tsv` has ready by then, with `unit_changes.tsv` up to that day.
- **A war that began on 1 September 1939**: the running war is the truth. The file is then a staff's plan and a list of what the attacked country has. It never creates, moves, heals or removes a unit by itself.

Numbers marked *ours* are proposals, not history.

## Fact, plan, or to be ignored

| In the file | In a war with its own past |
|---|---|
| A unit of a country that has not been at war | **Fact**: place, strength and parent hold. Its army stood so because of its own fear, not because of ours |
| `id` of a unit that is in the running war | **Plan**: this unit is meant for this sector. Only if it lives, is free and can be there in time |
| `id` of a unit that was destroyed, or is not raised yet | **Ignore**. Fill its place from the list below, or leave it open |
| `lat`, `lon` of an attacker or of his reserves | **Plan**: the place to assemble. He must go there by road or rail |
| `strength_pct` | **Ignore** for units that are in the war; the war knows better |
| `parent`, and staffs that are only in this file | **Plan**: make the staff on the day the plan is signed, and give it the units that are really there |
| `available` | For the attacked: **days after the attack**, not a date. For the attacker: when he could be there in history |
| `commander` | Fact, unless he fell or was dismissed in this war |
| `name`, `type` | From `unit_changes.tsv`, and only when that change has happened in this war |
| Rows of `positions_*` with mission `hold`, `garrison`, `screen` | Fact for a country that was at peace; plan for all others |
| Rows with `attack`, `landing`, `airborne`, `march` | Plan. `march` is an answer: it happens when the neutral is attacked, not on a day |
| `positions_forts_*` | Fact, whatever the war did, until somebody takes or strips a work. A campaign that comes a year later may finish what is `begun` |
| `battles_*` | Never a script. Only to compare with, and only if both sides came with about the forces of the row (*ours*: within a quarter) |

## Filling a place whose unit is missing

In this order (*ours*): 1. another unit of the same corps in the file; 2. a free unit of the same `type`; 3. one of the next weaker kind; 4. nobody. "Free" means not in contact, not shut in, over 70 % of its men, and able to arrive
before the day. Then the staff judges the plan anew with what it really has. If less than two thirds of the divisions of a plan can be filled, put it off by a month and ask again. The armies of `units_later.tsv` arrive by
their own rules and count as free when they are ready.

## 30 November 1939, Finland

- **Finland is fact**, if it has been at peace. Its field army was called up from 14 October because of the Soviet demands. No demands, no call-up: then the peace-time army of `units.tsv` stands there. If the demands come on
  another day, `available` moves with them: 14 October is the day of the call.
- `fin_gu`, `fin_gm`, `fin_gl` and `fin_gr` are what became of `fin_ck` (Isthmus Covering Troops), and `fin_dr` and `fin_nk` stand for battalions raised on the spot. Use the old unit or the new ones, never both.
- **The Soviet side is a plan with a price.** Fourteen of its divisions came more than 300 km. Some belong in `units.tsv` to the two fronts that march into Poland: the 44th to the Ukrainian, the 52nd, 122nd, 139th and 150th to the Belorussian. While Poland
  holds out, or if the Soviet Union has not entered, or is at odds with Germany, they are not free. The Leningrad district's own (24th, 49th, 70th, 90th, 123rd, 142nd, 168th and others) are.
- With an eastern front against Germany there is no Winter War (`timeline.tsv` has the condition).
- Later reinforcements, to 45 divisions in all by February (`timeline.tsv`), are not in the file: the war must take them from the rest of the Red Army, and they are then missing elsewhere.

## 9 April 1940, Denmark and Norway

- **Norway and Denmark are fact.** Norway's divisions are at peace strength; `available` 12 and 14 April means three and five days after the first landing.
- **The German side is a plan** and needs, before all the divisions, the ships of `ships_1940-04-09.tsv` that are still afloat. Of its ten formations six were raised in the winter (163rd, 170th, 181st, 196th and 198th Divisions,
  11th Rifle Brigade): a war that still needs its men in Poland or in the west will not have them. The two mountain divisions are the hardest to replace.
- **The British, French and Polish units are an answer**: `available` is the day they landed. Count it from the German landing (the first after six days), and only if they are at war with Germany and hold the sea.
  The French and Polish mountain troops were raised to help Finland: no Winter War, no such troops.
- If the Allies come first (mines, a landing at Narvik), the same Norwegian rows hold; the German ones become the answer.

## 10 May 1940, the west

- **The Netherlands, Belgium and Luxembourg are fact**, positions and lines as well, if they were neutral. Before the winter they were weaker: the Dutch Peel division and the Belgian V, VI and VII Corps have their dates in `units_later.tsv`.
- **France's fortress troops and works are fact.** Her field army and the BEF are a plan: they stand where the staff wanted them in May. In a war that has been fought on that front since September, ignore every place.
- **The march to the Dyle is an answer** to an attack on Belgium. The plan was made in November 1939, and went as far as Breda only from March 1940. Before November the plan was the Scheldt. If Belgium lets the Allies in earlier, they march earlier.
- **The German side is a plan of its last months.** The main weight went to the Ardennes only in February 1940. An attack in the autumn or winter has it in the north, with 6th Army and the armour there; no table of ours has that deployment.
- **Poland beaten later**: divisions still in the east are not free, and those of the waves raised after Poland (the 6th to 9th Panzer Divisions out of the light ones, the 5th to 9th wave) come late or not at all. Move them by as many days as Poland held
  out beyond 6 October (*ours*). **Beaten earlier**: nothing comes sooner than the men, guns and lorries do; `available` in `units_later.tsv` is the earliest day.
- **Divisions lost in Poland** stay lost. History lost none, so the file has every one of them: this is the place where it lies most easily.

## Two things that go wrong today if nothing is done

- `units_later.tsv` brings the French divisions of June 1940 into any war on their day. History made them because others had been destroyed. `rebuilt.tsv` names them and says when: `lost` (the divisions they were made from are gone or under half)
  or `invaded` (France's army is being beaten). Where it does not hold, the unit does not come and `becomes` does not happen.
- Some rows of `unit_changes.tsv` are the result of a lost or won war, not of a decision: `fra_ga1` disbanded on 25 June 1940, `gbr_d51` on 12 June and `gbr_d9` renamed after it, the Finnish army sent home on 1 May 1940, German divisions on leave
  from July 1940, the Baltic armies into the Red Army in August. Their `note` says so. The column `needs` names the cause ("fallen Poland", "peace Finland", "invaded France", "lost gbr_d51"); the staffs of the Polish campaign, the light divisions and the frontier guards of the east wait for the end of Poland, which is our reading. Each needs its cause first: the armistice, the loss of the division, peace, peace in the west, the annexation. Slovakia's army goes home in October
  1939 because Poland is beaten. The other rows are mostly decisions of a staff and may happen on their day.
