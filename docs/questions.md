# Something to decide every quarter

Agreed on 22 December 2026. **Built for all six countries since 24 December 2026** (section 5); the long aims are docs/paths.md. The texts lie in `data/countries/<ID>/questions.tsv` (quarter, topic, text, choices with what each costs; read by a second person). This page says which of them the game can make true.

**The rule.** A question is asked only if **each** of its answers changes something the war is reckoned with, and the paper names that change. What has no effect is not asked.

## 1. How

`data/countries/<ID>/effects.tsv` (prewar): one row for each answer: `quarter topic choice needs effects note`. The text stays where it is.

**What history chose does nothing here.** The world as it is reckoned without a player is already the one in which it was chosen, and the aims were fitted to that. So silence, and a state nobody leads, are the same world; every other answer says by how much it differs. The star stays out of sight. Where the text has no star, a last answer "Leave it as it is" stands for silence.
An answer the program cannot make true is left out, with the reason in `note`; a question that would keep fewer than two is not asked. *This is looser than the rule above: by it a question with one such answer would go out whole. Of France's fourteen it would leave five.*

| Word in `effects` | What it does | Whose |
|---|---|---|
| `dial KEY N% [for N] [in N]` | a dial of nation's `Policy`: on each of these days so many per cent of what would hold without the answer (`nation::tilt`); `=N`: a value of its own, only for the hours of the week and the worth of the money (`decree`) | is there |
| `call N`, `home` | calls up to wave N, or sends home | is there (`callUp`, `standDown`) |
| `alarm X +3` | X trusts us less, or more | is there |
| `word X 20`, `press X` | gives X our word; or leaves it alone in talks (`pressed`) | is there, inside `src/states` |
| `arms X 20` | X builds its army so many per cent faster for two years; our own dials pay for it | small: `States::pace` |
| `offer O +8` | points for an offer when Moscow chooses | small: `offers.tsv` with a fact |
| `fact F` | a decision that other files wait for in `needs`: raising of divisions, later acts | is there |
| `buy KIND N` | weapons from abroad against currency | nation has it on its branch for France |

**When.** Each question has `needs` in the words of `acts.tsv`: it comes within two quarters of its own if the world still looks like its text, and otherwise never. At most one a fortnight, none while a crisis of his is open or he is asked about a war. After eighty days with nothing to sign the next one that fits is drawn forward by up to a quarter.
**What he can begin himself:** the page "What we could do" (key U, the slip with the number of choices under the tray; `src/ui/could.cpp`): every act of his state whose needs hold, with its price and the day it is done, and going further than his government in somebody else's crisis. Begun, it lies in the tray until its day and can be stopped there;
it stops no clock. Then the diary says what came of it. Never on it: a `deed`, or an open attack, which he orders on the map. So that a quiet year has something on it there are acts of the kind `own` (`data/countries/<ID>/acts.tsv`), to which no government comes by itself: four for France (staff talks with Moscow, one pact with the three in the
east, a public word to Warsaw, steel for the divisions first) and two for Germany (an air pact with London, the debt to the Polish railways). France has at least one in every quarter of 1937, in 20 of 20 worlds. Their texts are from memory of the general histories and wait for a second reader.
**Test:** as each of the five from 1936 to the end of 1940, 8 seeds, answers by chance: no quarter without something to sign; and for each answer, that the war is another one thirty days later than with silence.

## 2. Which questions

*Crisis* means: the step before war becomes his to sign (call up, mobilise, name a day, press the one who is asked, call a conference). It is one piece of work in `src/states` and answers the first question of nearly every country.

**France** (30 until June 1940; 12 later ones belong to Vichy and Free France)
- *With what is there, 11:* credits for arms (tanks, aircraft, workshops, concrete: shares of the floor and of building steel); aircraft or workshops; fighters or bombers; Austria; what the word to Prague is worth; American aircraft; beyond the plan; Poland's first, third and fifteenth day (`word`; the attack itself he must order); skilled hands; shells; the pact with Moscow (an act already).
- *Crisis, 2:* the Rhineland; Czechoslovakia.
- *With a small thing from another area, 9:* the strikes and the forty hours (nation: hours of work); the franc and the defence loan (nation: a devaluation, a loan); the loan to Poland (`arms`); Moscow 1939 (`offer`); Belgium 1936 (works that stand from a decision on: campaign, map); the winter (campaign: training against digging); go on or ask for terms (prewar: his own state asks).
- *Not:* the staff's questions of 1939 and 1940 (Saar, Breda, the corridor, the Somme): he gives those orders on the map. One command or three, Spain, submarines, Finland, Baku: nothing in the game would change. Everything after the armistice: France is out of the war then.

**United Kingdom** (45 to the end of 1941)
- *There, 13:* arm with or without disturbing trade; factories; the loan; air defence; radar as priority of a branch; one fighter or two; the army's size and task; priorities 1937; aircraft 1938; fighters 1938; one year or three; aircraft of summer 1940; promises 1939 (guarantees: acts already).
- *Crisis, 3:* the Rhineland, Czechoslovakia, Munich. *Small, 7:* the fleet and small ships (navy: building list), Moscow 1939, call-up 1939, women and men (nation), rations, dollars, aid to the Soviet Union (`arms`). The expeditionary force: campaign and navy.
- *Not:* India, Ireland, Japan, evacuation, shelters, Iraq and Egypt until there is a map for them.

**Soviet Union** (49)
- *There, 14:* money for the army 1936, filling the divisions, call-up at nineteen, tanks or aircraft, armour, shells, territorial divisions, weak or full divisions, tank corps, mechanised corps, size of the army 1940, new tanks, battleships stopped, trade with Berlin.
- *Crisis or act, 6:* Prague, Berlin 1939, the pact, Poland, Finland, peace with Finland. *Small, 4:* help to Spain and China (weapons that are missing at home: nation), talks with Paris, works to the east.
- *Not:* Mongolia, Khasan, Khalkhin (off the map), front orders of 1941. **1937: no question touches the terror, and the paper on officers names its cause.**

**Italy** (49)
- *There, 13:* oil, gold and imports 1936, guns or empire, aircraft 1937 and 1939, steel, who pays, two regiments or three, which fighter, size of the army, selling to those at war, whose coal, petrol, the oil of the fleet.
- *Crisis or act, 7:* the Brenner, the conference of 1938, after Prague (Albania), words of the alliance, what we tell Berlin, whom to call up, entering the war. *Small, 4:* men and guns for Spain (nation: what is gone), London, levies and loans, coal for men.
- *Not:* Ethiopia (off the map), orders in Libya and the Alps, Taranto.

**Spain**
- *Franco's, from April 1939:* there: size of the army, wheat, petrol, cotton, trade with London, public works, wolfram; act: neutral or not, Tangier, Hendaye, the volunteers of 1941. These need accounts of Spain first.
- *The Republic, 1936 to March 1939:* the civil war is fought on the map (docs/civil-war.md), and 1936 can be chosen. Its papers: the generals of the spring, rifles for the unions, the gold, one army, terms for a peace. Not yet: the move to Valencia and the foreign volunteers.

## 2b. France as it stands

Asked: the strikes, the gold franc, credits for arms, the loan to Poland, the loan for defence, aircraft or workshops, which aircraft, the word to Prague, American aircraft, the forty hours, beyond the plan, Moscow, skilled hands, shells. Beside them the first paper of every crisis of others that concerns him, the steps before war, and his own acts.
Each of the 23 answers that differ from silence is tested to make another world, in the direction its text says (`out/test_states`): in the pace at which somebody arms, in a word given, in trust, in what Moscow is offered, or in a dial of the economy. For the dials `out/test_govern` runs France's books of 1936 to the end of each answer and holds what each day gives against the same day with silence.
Every answer is saved and opened again right after it is signed.

On the map, nobody answering (`out/govern --start 1936-01-01 --country France --papers`, seeds 1 to 3, 1 January 1936 to 23 August 1939): 17, 22 and 19 papers, the longest time without one 249, 186 and 256 days. Before this it was 4 papers and 595 days. **The third quarter of 1937 is empty in all three, and so are one or two more.** The mark, no quarter without something to sign, is not reached.

**Missing for France:** works on the Belgian border and concrete for the credits (campaign, map, ground); an attack in the Saar as a plan; a number of American aircraft with a date (nation); the winter of 1939 is no paper but said to each army on the map (docs/campaign.md, "What an army does while its front is quiet"). Out for good: one command or three, Spain, submarines, Finland, Baku.

## 3. What this gives

By my count of the lists above, with all the small things done: France 22 questions, Britain 23, the Soviet Union 24, Italy 24, and beside them the acts of `acts.tsv` and those taken from `new_acts.tsv`. Without the small things: 13, 16, 20 and 20. That is roughly one a quarter, unevenly spread: 1937 is thin in every country, and there "What we could do" has to carry.

## 4. Persons and offices in another war

`words.tsv` follows history's days. Until 31 August 1939 that stays, elections and all; the first page says so. From the war on **an office changes hands only for a cause:** a row that begins after 1 September 1939 needs a line in `effects.tsv`'s neighbour `causes.tsv` (`key from needs`), otherwise the one before it stays in office. Churchill: Britain at war and Norway or France attacked, not before
the day of history less six months. Reynaud: at war half a year. Pétain and everything Vichy: France losing, and an armistice signed. Weygand: France losing. The names are then those of history because nobody else is known to the program; that is said, too.

## 5. All six, 24 December 2026

`effects.tsv` stands for the United Kingdom, the Soviet Union, Italy, Spain (from September 1939) and Germany, whose twenty questions are new, with `sources.tsv`. New words in `effects`: see docs/paths.md.

- **An answer that does nothing but turn dials is on the paper only where the country keeps books.** One that also changes something else is offered everywhere, and the paper names only what it does today (`States::offered`, `Desk::does`).
- **Acts of their governments** (`data/countries/<ID>/acts.tsv`): `mark` comes by itself, like to every government, and the player is asked: Italy's treaties and its declaration of 1939, Spain's neutrality, demobilisation, Tangier and volunteers, Britain's end of sanctions. `act ID 2` and `act ID 3` in `effects.tsv` are the second and the third answer; a no with a row is a no for good. `own`: only a player takes them up.
- **Every quarter** (`out/test_states data/states quick`, three worlds each, silent): quarters with nothing to sign, of all: Germany's own papers about steel not counted, France 19 of 70 from 1936 and 6 of 18 from 1939, the United Kingdom 12 of 72 and 3 of 30, the Soviet Union 11 of 72 and 1 of 16, Italy 14 of 72 and 5 of 30, Spain 1 of 30. In each of them a step of a path can be begun.

**Waiting for books** (marked `books` in the column note; they appear by themselves once `economies.tsv` has the country):
the United Kingdom of 1936: factories, fighters (twice). The Soviet Union: 1937 works, armour; 1938 commissariats, shells; 1940 new tanks, battleships. Italy: who pays for the war, three hundred aircraft, steel, which fighter. Spain: the fleet, wheat, petrol, cotton.

**Not made true, and why:** ships to be laid down and submarines against the Atlantic (navy: the list of ships hangs on no paper); a landing in France; what a bomber with four engines reaches; Asia, Libya and East Africa (beyond the map); orders of battle (he gives them on the map); breakdowns of tanks (the books have no store of spare parts for them).
