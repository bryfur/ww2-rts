# Aims he signs himself

What the player wants, in his own hand. Code `src/campaign/aims.*` (rules), `src/ui/aims.cpp` (one page), words `data/countries/<ID>/aims.tsv`, test `test_aims`, script `tools/dev/aims-test.txt`.

- He may sign up to three at a time, or none, from a short list. The page comes once with the opening papers, stands behind the line under his country's name, and key I.
- An aim gives nothing: no bonus, no points, no rule of the war knows of it. `Book` reads the war as const, and is saved with the interface's part ("aim ..." lines), not with the war. `test_aims` fights the same war with aims
  and without, hour by hour, to the same hash.
- While it runs, one line says how it stands as far as his staff knows (reports, sightings). The verdict is what was true, with the day and our own price in men. Reached and missed are told in the same words and the same place.
- An aim is about armies, land, days and our own losses. **None may contain, need or reward a crime, plunder or the suffering of people who live there; aims of the war of annihilation or of persecution do not exist here, for
  no state; no text sounds as if a cause were good.** Prisoners are called prisoners, and "out of the fight" is never "destroyed".
- What the game cannot do yet is not offered. A number nobody can reach in our war is not offered either: `test_aims --wars N` plays wars nobody leads and says what becomes of each.

## The file
Tab-separated: id, from, until (days on which it is offered; until is the first on which it is not), offer, win, lose (tests), by (last day that counts), keep, title, text, won, missed, source.

| Test | Is so when |
|---|---|
| `hold:Warszawa` | the town, named as on the map, is ours |
| `entered:Soviet_Union>Poland` | troops of the one stand on the other's land, or hold some of it |
| `fallen:Poland`, `war:Poland` | it has laid down its arms; we are at war with it |
| `cut:pol_a_pom*50` | so many of a hundred men that army had when he signed are cut off or out of the fight |
| `on:Germany*8` | so many of our divisions stand on its land at one time |
| `works:Germany` | a square with works of its line is ours |
| `west:Germany*5` | so many of its divisions that stood east of 13° E when he signed are west of 9.5° E |
| `towns` | a town that was ours at the start is in an enemy's hands |
| `dead:45000` | we have lost more than so many since he signed |

`no ` turns one round, ` | ` stands between two ways. An aim is lost when its `lose` holds, reached when `win` does, and missed when its day has passed; with `keep` it is reached when the day has passed. Lost and won in one hour is lost.

## Those that grow out of the war
Written in `Book::offers`, the same for everybody, each once; days and numbers are ours. A town of ours the enemy took in the last week: win it back in seven days. An enemy on our own ground within 24 km of a town of ours of 50,000:
hold it for seven days (from the fourth day of a war). Two or more divisions of the enemy cut off for a day, and seen: close the pocket in ten days, and nobody gets away. Divisions of ours cut off for a day: reach them in five.

For every country, at any time (24 December 2026; days and numbers are ours):

| Id | Offered when | Reached when |
|---|---|---|
| `take:CELL` | at war: the next town of theirs within 64 km of our front, and the greatest within 200 km | it is ours in 14 days and a day and a half for each 8 km |
| `keep:DAY` | at war, no town of ours lost | none is lost until the end of the second month from now |
| `peace:DAY` | at peace | still so at the end of the year |
| `armed:PERCENT:DAY` | at peace, below 83 % | the divisions have 12 % more of their guns and tanks half a year later |
| `drill:12:DAY` | at peace, eight divisions in barracks | twelve have been to manoeuvres by the end of the year |

When one is decided its paper leads to the next. A running one that has a place has a small sign over it on the map. The long aims of a country with their steps are another page ("Paths").

## To add one
1. Write its line in `data/countries/<ID>/aims.tsv` (a new country: copy the head of FR's file; nothing else has to know of it). `from` and `until` also choose the start: a line is only read when the day the war begins lies between
   them. Names of towns are those on the map ("Warszawa"), of armies those of `data/oob` (`pol_a_pom`), of countries those of `Nation::name` with underscores. A title has about 40 letters of room.
2. `out/test_aims` stops at a word or name it does not know. Add a pair of `one(...)` to `src/campaign/test_aims.cpp`: what must happen for it to be reached, and what for it to be missed.
3. `out/test_aims --wars 8 --days 40 --theatre --talk` says in a minute or two what becomes of it in wars nobody leads; without `--theatre` they are fought by companies and take some eight minutes each.
4. A test the words cannot say: a kind in `aims::Test`, a word in `parse()`, what is true in `Book::holds`, what his staff knows in `Book::how`.

Not made yet. 1936, France: not alone against a march into the Rhineland (two powers ready to call up troops with us in that crisis, or the German troops go back; no verdict if nobody marches). It needs a test that reads
`c.cabinets.states.crisis(question)` and an end without a verdict. 1936, Germany: no war with a great power before 1938, and nothing else; `lose` by `war:`, `keep`. Then Britain, Poland, the Soviet Union, Italy and Spain.
Left out: Poland with fewer than 45,000 killed and wounded. In our wars it costs more (about 54,000 by early October in one played as Germany), and an aim is offered only when one war in three reaches it. The test `dead:` is there.
