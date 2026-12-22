# Not for the game yet

`commanders.tsv` is being checked against its sources (`tools/oob/check.py` reads it here). What it says about real people is not settled.

## Commanders

- One row a man; `also` holds other spellings in the unit files. `posts_1939`, `posts_1940` and `posts_other` (`date:unit`) are taken from those files.
  Who is meant and when he lived comes from Wikidata (CC0); an empty `wikidata` means that nobody could be matched with certainty, mostly Belgian
  and Soviet divisional commanders whose given name the charts do not have.
- `rank_1939` and `rank_1940` were read by a program out of dated promotions in the articles, and out of Niehorster's tables for Poland, Britain, Belgium and
  the Red Army. Some will be a grade out. Empty: not found. `rank_highest` is the last rank and not that of the day.
  All ranks are in the army's own words, the Red Army's in Latin letters; check.py knows the lists. It also compares a man's dates with his own note and posts.
- `war_crimes`: `convicted` by a court, `charged` or listed but not judged, `implicated` by the sources without a trial. The note names the court or the deed. It is used for
  every nation alike, and is not complete: an empty field means that the pages we read say nothing, not that there was nothing. Soviet mass trials
  of 1949 and 1950 convicted many German generals in short proceedings; the note says "in the Soviet Union" there. Trials of the losers' own side (treason, Vichy) are not
  counted as war crimes but are in the note.
- Notes are ours, in short words. Those of men with `war_crimes` were checked against the articles named in `source`; the others are partly from `memory`.
  Nothing here is a rating. A later system of staff quality should not read skill out of the length of a note.

