# Commanders are people

`src/campaign/people.hpp`, `people.cpp` (who leads what, his record, appointing, relieving, falling), `src/ui/people.cpp` (his plate on the card, his sheet, the list of who could take a post).
Tables: `data/oob/commanders.tsv` (1,085 men, who they were), `characters.tsv` (what is documented of how they led), `ranks.tsv` (the ranks of each army in order, and which post asks for which). Test: `out/test_commanders`.

## The rule

A post has a man, and a man has an account. The man comes from the tables, the account from this war. There are no levels, no points, no traits to pick and no abilities on a timer. **Nothing of a man touches a fight:** not a shot, not a loss, not a kilometre. He decides, as his staff did before: which plan, at which odds, how soon, whether he asks.

It is there only in a war with a player (`Campaign::persons`, set by the front page as `calms` and `affairs` are). A war nobody plays keeps every bit it had.

## Who leads what

On the first day everybody has the post that the unit files of that start give him: army groups, armies and corps by name, and divisions too, out of which the others are filled. Where the files have nobody, the card says "Commander not known to us", and he works as average.
Whoever has a row in `commanders.tsv` and no post on that day is free: he had a staff, a school or the reserve then. He can be called from the day he had the age and rank for it.

## Four dials

`characters.tsv`: one row for each thing that is documented, with why and by which source. No row: average, and his sheet says so. Nothing is read out of the length of a note, nor out of a crime.

| Dial | From, to | What it changes (all numbers ours) |
|---|---|---|
| risk | -2 very careful, 2 very bold | the odds he asks for before his divisions attack or strike back: 12 % more or less a step. When he falls back: 8 points more or fewer of a hundred shaken or turned. When he rests: with a tenth more or less in the columns |
| pace | -2 slow, 2 very quick | hours from his decision to the order, 15 % a step, and how often he looks again |
| obedience | -2 goes his own way, 2 keeps to the letter | what happens when something changes on the way of an attack the player has signed: average asks; below that he goes on, and reports it; above that he halts and asks |
| craft | armour, attack by plan, defence, mountains | which kind of plan he prefers among those open to him: pockets, the broad attack, the counter-attack and the timely step back, or any of them where the land is high. 12 points of a staff's score |

## Decisions

**Appoint, relieve, promote**, from the card in two clicks, with the price before he confirms:
- A new man needs days until he has the staff in hand: three for a corps, five for an army, seven for an army group. Half of it if he comes from below in the same army; two more for each grade that he lacks. Until then orders take twice as long (`Hq::settled`, as for an army newly formed).
- Whoever is taken from a corps or a division leaves a hole: his chief of staff leads there, as average, until somebody is appointed.
- A relieved man is free, and can be called again.
- Promotion gives the rank the post asks for, no more than one grade in half a year.

**Falling.** When the last division of a staff is destroyed or lays down its arms, or its headquarters is overrun, the commander is taken, falls, or gets away. His chief of staff leads until somebody is appointed.

## The computer's countries

The same functions by the same accounts, once a week for each: a commander whose army has lost much and held little is relieved if his country has somebody better free or below, and a post without a man gets one. No country, no date and no name is in the code.
What the player sees of foreign commanders goes by reports: the man of the last peace, until a division of that army has been identified since the change.

## Crimes

His sheet says it first where a court or an official body has decided something, and says what a named source ties to him. It is not a dial, a price, a filter or a recommendation. Purges are told where they belong, as what they were.

## Save

Optional part 26, before the 1 at the end; the mark stays. A war without it opens, and its posts get the men of its files.
