# Commanders are people

`src/campaign/people.hpp`, `people.cpp` (who leads what, his record, appointing, relieving, falling), `src/ui/people.cpp` (his plate on the card, his sheet, the list of who could take a post).
Tables: `data/oob/commanders*.tsv` (1,100 men, who they were), `characters*.tsv` (what is documented of how they led), `ranks.tsv` (the ranks of each army in order, and which post asks for which), `purged.tsv`. Test: `out/test_commanders`.

## The rule

A post has a man, and a man has an account. The man comes from the tables, the account from this war. There are no levels, no points, no traits to pick and no abilities on a timer. **Nothing of a man touches a fight:** not a shot, not a loss, not a kilometre. He decides, as his staff did before: which plan, at which odds, how soon, whether he asks.

It is there only in a war with a player (`Campaign::persons`, set by the front page as `calms` and `affairs` are). A war nobody plays keeps every bit it had.

## Who leads what

On the first day everybody has the post that the unit files of that start give him: army groups, armies and corps by name, and divisions too, out of which the others are filled. Where the files have nobody, the card says "Commander not known to us", and he works as average.
Whoever has a row and no post on that day is free, if history gave him a field command within the next thirteen months: he had a staff, a school or the reserve then. Others are not offered.
A rank is shown only if a table has it for that day (`rank_1936`, `rank_1939`, `rank_1940`); else none is.

## Four dials

`characters.tsv`: one row for each thing that is documented, with why and by which source. No row: average, and his sheet says so. Nothing is read out of the length of a note, nor out of a crime.

| Dial | From, to | What it changes (all numbers ours) |
|---|---|---|
| risk | -2 very careful, 2 very bold | the odds he asks for before his divisions attack or strike back: 12 % more or less a step. When he falls back: 8 points more or fewer of a hundred shaken or turned. When he rests: with a tenth more or less in the columns |
| pace | -2 slow, 2 very quick | hours from his decision to the order, 15 % a step, and how often he looks again |
| obedience | -2 goes his own way, 2 keeps to the letter | what happens when something changes on the way of an attack the player has signed: average asks after half a day, above that after six hours; below that he acts by his own judgement and reports it (the fast ones through; an open flank covered, or not if he is bold). At -2 he does not halt at the first word while his attack makes headway, once in each |
| craft | armour, attack by plan, defence, mountains | which kind of plan he prefers among those open to him: pockets, the broad attack, the counter-attack and the timely step back, or any of them where the land is high. 12 points of a staff's score |

## Decisions

**Appoint, relieve, promote**, from the card in two clicks, or from the page of all commanders ("Commanders" above the list of armies), with the price before he confirms:
- A new man needs days until he has the staff in hand: three for a corps, five for an army, seven for an army group. Half of it if he comes from below in the same army; two more for each grade that he lacks. Until then orders take twice as long (`Hq::settled`, as for an army newly formed).
- Whoever is taken from a corps or a division leaves a hole: his chief of staff leads there, as average, until somebody is appointed.
- A relieved man is free, and can be called again.
- Promotion gives the rank the post asks for, no more than one grade in half a year.

**Falling.** When the last division of a staff is destroyed or lays down its arms, or the enemy stands where its headquarters is and half of its own troops round it are beaten or cut off, the commander is taken, falls (15 of a hundred), or gets away. His chief of staff leads until somebody is appointed: he asks sooner and wants better odds.
A gap stands in red on the card, with the man the General Staff proposes, and speaks first among the staffs' proposals (`propose.cpp`, key "men"); one he has looked at and left is quiet for a week.

## The computer's countries

The same functions by the same accounts, once a week for each: a commander whose army has lost much and held little is relieved if his country has somebody better free or below, and a post without a man gets one. No country, no date and no name is in the code.
What the player sees of foreign commanders goes by reports. Who has an army or a front stands in the newspapers of the last peace; who has a corps he hears when one of its divisions has been identified, or in peace from the attachés, within ten days from an open country and a month from a closed one. After a change the old name stands until a division of that staff has been identified since.
Measured, one war of 32 to 36 days each, everybody led by his staff (`out/test_commanders --war`): seed 1 Warsaw 25 September against 1 October without commanders, seed 2 29 against 26; German killed and wounded 47,600 against 43,300 and 45,000 against 43,300. One war shows no frequency.

## For others who make staffs or divisions

`installs(id, hq, unit)` puts a man at the head of one at once; `sides(id, nation)` for somebody without troops. A man goes with his troops when they change sides. Whoever writes more men or characters makes a file of his own, `commanders_*.tsv`, `characters_*.tsv`, with the same columns.

## Crimes

His sheet says it first where a court or an official body has decided something, and says what a named source ties to him. It is not a dial, a price, a filter or a recommendation. Whom his own state killed (`purged.tsv`) is taken from his post on that day in every war in which that state exists, and the news says what it was: nobody orders it and nobody gains by it.

## Save

Optional part 26, before the 1 at the end; the mark stays. A war without it opens, and its posts get the men of its files.
