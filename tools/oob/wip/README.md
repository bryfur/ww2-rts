# What is told of men, and of events

`commanders.tsv` is read by the game since 24 December 2026 and lies in `data/oob/`, with `characters.tsv` (how they led, as far as it is documented) and `ranks.tsv`; `events.tsv` still waits here. These are the rules for all of it.

## Commanders

- One row a man; `also` holds other spellings in the unit files. `posts_1939`, `posts_1940` and `posts_other` (`date:unit`) are taken from those files.
  Who is meant and when he lived comes from Wikidata (CC0); an empty `wikidata` means that nobody could be matched with certainty, mostly Belgian
  and Soviet divisional commanders whose given name the charts do not have.
- `rank_1939` and `rank_1940` were read by a program out of dated promotions in the articles, and out of Niehorster's tables for Poland, Britain, Belgium and
  the Red Army. Some will be a grade out. Empty: not found. `rank_highest` is the last rank and not that of the day.
  All ranks are in the army's own words, the Red Army's in Latin letters; check.py knows the lists. It also compares a man's dates with his own note and posts.
- `war_crimes` holds only what a court or an official body decided: `convicted`; `acquitted`; `charged`, that is indicted or put on an official list (the lists of the
  United Nations War Crimes Commission, CROWCASS, an Italian commission of inquiry, a judge's order) and never judged; `overturned`, a verdict that was annulled later or never
  confirmed. The note then has "War crimes: " with the court or body, the year, the sentence and what for as far as a source says it. The same rule holds for every nation and for
  deeds before 1939 and after 1945. A Soviet verdict of which we know neither charge nor deed gives no mark, only a sentence in the note.
- No mark does not mean that nothing was done. What a man himself ordered, signed or knew stands in his note if a source that is named ties it to him. What his troops did under his
  command does not: that belongs to the record of the war by place and month (`events.tsv` here, for `data/nation/facts.tsv`).
- Dates of trials differ between sources by days or months; where they do, the note has only the month or the year. Trials of the losers' own side
  (treason, Vichy, a minister's part in a regime) are not marks.
- Rows with a mark or with a crime in the note are `high` only if a source beyond the encyclopaedias says so; else `medium`. None of them rests on `memory`. check.py holds all of this.
- Notes are ours, in short words. About 105 rows, every one with a mark or a crime in its note, were written anew on 21 December 2026 from the sources they name; the others are partly
  from `memory`. An empty field on a man means that he was not looked into, not that he is clean.
  Nothing here is a rating. A later system of staff quality should not read skill out of the length of a note.

