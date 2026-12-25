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
- *The Republic, 1936 to March 1939:* the civil war is fought on the map (docs/civil-war.md), and 1936 can be chosen. Its papers: the generals of the spring, rifles for the unions, the gold, one army, terms for a peace. the move to Valencia when the enemy stands before the capital (`siege:ES`), the foreign volunteers (from June 1938 on).

## 2b. France as it stands

*Before the letters of section 7.* Asked: the strikes, the gold franc, credits for arms, the loan to Poland, the loan for defence, aircraft or workshops, which aircraft, the word to Prague, American aircraft, the forty hours, beyond the plan, Moscow, skilled hands, shells. Beside them the first paper of every crisis of others that concerns him, the steps before war, and his own acts.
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

## 6. Letters, 24 December 2026

A question comes from his own cabinet and has a quarter. A **letter** comes from somebody who wants something, or from one of his own offices that no longer knows what to do, and has only conditions. It is the same paper on the same desk (`Data::Matter`, `letter`), so it needs nothing new in a saved war.

**When.** One paper at a time. After eight to sixteen days (by the seed) comes the next: of the letters whose `need` holds the one that presses most (`weight`, `more POINTS CONDITION`, a little luck); against a question of the cabinet it goes first from 70 points on, else six times in ten; from 85 on it does not wait its turn and comes after two days (the week in which France falls). What he has signed or begun himself no longer keeps other papers away. A letter can come `again` after so many months; then what it was answered last counts.
**What silence means** the letter says itself (`stands`), and the paper shows it: what the cabinet does without him. Nothing comes to a country that nobody leads: that world has no letters and is the one without them, act for act (`out/test_letters`).

`data/countries/<ID>/letters.txt`, one line one thing: before the first letter `every CONDITIONS` for all of them; `letter ID`, `from` (a power, his own state, or a country without a government in the tables: Washington, Lisbon), `writer`, `title`, `need`, `weight`, `more`, `days` on the desk, `again` months, `place EAST NORTH NAME` with `sign train|pit|bread|tents|ship` (drawn on the map as long as the letter lies there, a click opens it), `comes` (what is so from the day it comes), `text`, `source`; then two to four times `answer WORDS`, `stands`, `if` (offered only while that holds) with `else` (what the letter says while it does not), `costs` (in words; the program adds what the books and the governments feel), `gives`, `told` (for the diary).

**New conditions**, for every table: `bread:ES-75` less than 75 % of the bread its people need; `trains:ES-88` the railway moves less than 88 % of what waits; `petrol:ES-60` for fewer than 60 days (these three of a country whose books are kept, else never); `army:ES-30` that many divisions in the field within a month; `wary:GB-ES-30` London mistrusts it by 30 points or more; `stands:DE-ES` German land or German troops at its border, whoever the land belongs to; `said:es_account-1` that letter was answered with its first answer.
**New effects:** `goods grain 30 in 45d` thousands of tonnes that come, or go (below nothing); `gold -5` millions of Reichsmark, told in the country's own money; `troops 2 -5.45 36.13 Algeciras` the nearest divisions that can go there get their garrison there, as if he had sent them himself, and the neighbour sees them; `strength 70` so many per cent of its men every division keeps with the colours; and everywhere `for 30d` and `in 45d` beside quarters. The act of a state may have `troops` as its first answer too: then its paper has a place on the map (Tangier).

**For the years of peace were added** (France, section 7), for every country:
- before the first letter `post 17-28`: days between two letters, by the seed; without it 8 to 16.
- `anew:RO`: another government than the old one: after a war within, by a treaty, or because its head is gone over land that he gave away or a war that he lost (`data/states/leaders.tsv`).
- `exile:PL`: the country is lost and its government fights on from a friend's land. `every exile:PL` below the letters of its own war is for what is written to it there, with a `post` of its own. Letters of peace need `!beaten:PL` as well: whoever is beaten is at war with nobody.
- `every CONDITIONS` may come again further down and holds for all that follow: `every !war:FR` above, `every war:FR` before the letters of its own war, with a `post` of its own for the time in which it fights.
- `recall CONDITIONS = SENTENCE`, as often as one likes: a paragraph more while that holds. So a letter of 1938 remembers what one of 1936 was answered, whatever it was.
- condition `since:neutrality-6`: that act came about six months ago or more. `since:frenchprogramme-5|from:1937-01-10`: that, or by then in a world in which it has not come. `from:` alone stands only for what was in a calendar: an election, an exhibition, a jubilee.
- effect `dig 620 3.97 50.28 27 Maubeuge in 240d`: field works, thousandths, on our squares (or those of a land under our protection) within 27 km of it. They stay, are drawn (a line at a border, a sign with a name elsewhere) and count in a fight by the ordinary rules (`Campaign::fence`, quiet.cpp).
- effect `raise 4.36 49.13 Mourmelon = 1st Armoured Division = French armoured division in 270d`: one division more, of a kind of data/oob/division_types.tsv, with officers of the nearest, in its garrison there; from then on one like all others.
- effect `study chain 300`: thousandths of the work on a programme of the laboratories (data/research/programmes.tsv) that are saved, below 0 added; it is begun if it can be and is not.
- effect `landmark mast 1.40 51.99 Bawdsey in 150d`: something that is seen on the map from then on, with one of the signs; what it is worth stands beside it as another effect. Never without one. Works that were dug have their name from `dig`.
- signs `anchor factory bunker plane gold crowd mast`; `ship` is one that sinks.
- `from US`, `alarm AU 7`: the powers beyond the chart (docs/powers.md) write and are told like all others; in a war that is read without them these effects are passed over.
- dials of France's routes (`route.coal_ruhr`, `route.curtiss`, `route.martin` ...; `dial 2` in routes.tsv: they stand behind the others, because saved wars know a dial by its place).
- `tools/nation/path_dials.py letters FR`: what each dial in a letter does in the books. **In France `steel.civil`, `steel.building`, `rail.*`, `abroad.arms` and `invest.floor` move nothing a player could feel: they are no price.** Concrete is paid for with tanks and guns.
- in a play script `letter fr_sedan` lays that letter on the desk, whatever it needs.
- `opening 1936 100 7-11`: in the first hundred days of the start of 1936 so many days between two papers, whoever writes and whatever else the file says; a question of the cabinet waits no longer than that either. For whoever has just sat down.
- `half other`, until `half own`: the letters below are written to the half that has broken away from this state in a war inside the country (docs/civil-war.md), and only while that war lasts. `from ES` is then one of its own offices, and `post` its own rhythm. What an answer does falls to that half: `within`, `alarm`, `dig`.
- `out/test_letters first` counts what lies on the desk in the first ninety days, from both starts, silent and answering, in two seconds: at least eight papers in every world, and nobody waits longer than three weeks.
- `out/test_letters [ID]` runs a country from 1936 where it keeps books from then on, counts months with nothing to sign, and checks for all countries and both starts that whatever anybody can sign, in letters, questions, acts and steps, is the same world after it has been saved in that hour and opened again. `out/test_colours France` signs six letters on the real map and looks for the division, the garrisons and the works ten months later, also after a file.

**For wars beyond the chart were added** `afield strikes N`, `afield called N` (per cent, `for` so long), `afield halt` (`for` so long), `afield oil N` (days of oil in store, more or fewer): [countries.md](countries.md), section 6.

**Any courted neutral.** Nothing of this knows Spain. Turkey, Sweden, Portugal or Romania need a file `letters.txt` in their folder, and books (`economies.tsv`) if their people are to eat by them; without books the answers that are only goods and dials are left out by themselves. What makes a neutral worth playing is the same everywhere: at least two who write and hear of what the other was told (`alarm` of the one in every answer to the other, and a letter with `said:` that comes back to it); each answer brings something and takes something; one thing that runs out by itself (bread in Spain; chrome and arms in Turkey, coal in Sweden, oil that everybody wants in Romania); and conditions instead of days, so that a letter still makes sense when France holds or Berlin is losing.

**Bread as a clock** (Spain, two rows of `start.tsv`, both ours and good for any country): `grain_spread 850` nobody keeps back for the spring, so the ration falls from harvest to harvest (86 % in September 1939, 75 in May, 59 in July; 50 in July 1941); `bread_by_rail 300` a day without trains is a day without bread in the towns. Three letters answer to it: trains without steam at Venta de Baños, the pits of the north, the Governor of Jaén. The economy page says how it will stand in June.

**The great week.** France falls: Rome counts the days, Paris asks Madrid to pass a question on, the cabinet wants to be at the table, and every two days somebody else writes. Whoever has offered to enter the war gets one answer of three: *he has taken note* (bread under 76 %, petrol under 90 days, or fewer than thirteen full divisions), *he has read our other letters* (enough of all three, but Berlin mistrusts us by 14 points: too much signed with London), or *he takes us at our word*. London asks for our word only if it still believes it, and pays more to whoever could hold his border. How many men the divisions have was decided on the tenth day of the war (`esdemob`): all of them, seven in ten, or half.

**On the paper.** Each answer of every paper of state of all six countries has a line of text and below it small signs, blue for a gain and red for a loss, always with + or -: trust beside the arms of a country, goods, sums, resolve, dials with their time (`Desk::answer`, drawn in `src/ui/desk.cpp`); the whole sentence is under the pointer. The papers of a crisis have them too: who is then at war with us, who fights beside us, what our word is worth afterwards. Between the text and the answers a letter says how we stand (`Desk::stands`).

**Never in a letter:** prisons, shootings, the labour of prisoners, refugees, the submarines in the bays. The record tells them.

## 7. Who writes to Paris, London, Rome, Moscow and Berlin

**Paris.** `data/countries/FR/letters.txt`, 55 letters from January 1936 to August 1939. Fifty-one of them have a place on the map; nine answers dig, four move or raise divisions.
Whoever never answers met something to sign at least every 35 days in three worlds, about fifty papers in all with questions, acts and crises (section 2b: 17 to 22 before, with 186 to 256 days of silence). Of the months of all 46 worlds, those of players who answer everything and wars that went otherwise among them, one in twelve is empty.

**What goes through all the years:** the colonel's book (1936) comes back in the division at Mourmelon, its sample (1938), the teachers for the other tank battalions, General Prételat's sixty hours, and in the lines on Maubeuge; Belgium's closed door (1936) in the door that opens a hand's breadth (1939); the Marshal's list (1936) in the names that are missing (1937); General Faucher's question (1938) in his four lines after Munich; the Bank's printed names in the gold that comes home.

**Not asked, only told by the record:** Syria, Tunisia, Morocco, the native code, Alexandretta, the camps, expulsions and refugees, Clichy, the men dismissed after 30 November 1938. Mers el-Kébir and Mareth are letters about concrete, and nothing else is asked there. Spain is the civil war's.
**Left out because nothing in the game would change:** the school-leaving age, popular aviation, radar on the Normandie, one air crew more. The professor's uranium stands there with its true price and no gain.

**London.** `data/countries/GB/letters.txt`, 44 letters, 41 with a place on the map. Silent, at least every 48 days in three worlds; one month in twenty-four is empty in all fifty.
Through all of it runs one quarrel, the City and the Treasury against whoever wants to spend: the Governor's ticket (1936), the tax on growing (1937), the Dominions' question and Miss Wilkinson, the man who buys whale oil (1938), and the Governor again, who looks at both sides of the same ticket (1939).
**What stands on the map:** radar masts from Bawdsey to Ventnor, and the house under the ground to which they telephone; shadow factories at Longbridge, Coventry, Castle Bromwich, Crewe, Glasgow; the yard at Jarrow; works at Malta, Alexandria, Gibraltar, Mersa Matruh, Scapa Flow; a tank division for Brigadier Hobart.
Six letters push on or hold back a laboratory: radar along the coast, fighters led from the ground, radar in the aircraft, the engine without a propeller, asdic, small escorts, ciphers, beams.
**Not asked, only told by the record:** Palestine, India, Waziristan, Aden, the West Indies, Kenya, Burma, refugees and visas. Nobody is asked for troops for Palestine: that would be a choice about what they did there.
**Left out because nothing in the game would change:** Singapore's guns stand in no place one can see, since the chart ends before it; what is asked is how much is sent.

**Rome.** `data/countries/IT/letters.txt`, 38 letters. Felice Guarneri, who guards the gold and says no, begins it, and the queues for coffee remember him in 1939; the divisions below the Brenner (1936) are met by the Germans there in 1938; the white city for 1942 is evidence in General Cavallero's bag.
**Moscow.** `data/countries/SU/letters.txt`, 33 letters. Every neighbour asks what would come through the door if one opened it: Prague's empty airfields, Romania that does not look higher than three thousand metres, Kaunas in its forty-eight hours, Helsinki, Åland, Warsaw after Munich.
In both the bounds weigh most. Rome: gas and killings in Ethiopia, Libya's camps, the race laws, exile and murder of opponents are in the record; the speech of Trieste of September 1938, which announced the race laws, is named nowhere in a letter. Moscow: terror, camps, deportation, hunger and the labour of prisoners are in the record.
Where somebody writes whose predecessor was arrested, shot or dismissed as a Jew (Koshkin, Ioffe, Budyonny's judges' bench, Natta's chair in Milan, the works that were taken from Junkers), the letter says who and what in one plain sentence, asks nothing about it and makes no joke beside it. No answer builds anything with prisoners.

**Berlin.** `data/countries/DE/letters.txt`, 28 letters, for whoever leads the armed forces and the war economy of a state that prepares a war of conquest. Engineers who have found something (rubber, an echo, an engine without a propeller), foreigners who want to know what is coming (Beneš, Schuschnigg, Halifax, Chamberlain, Roosevelt's thirty-one countries), and officers who say what is missing (Dorpmüller's engines, Canaris's folder, General Thomas).
No letter says that a cause is good and none is a success story; what the state did to people, what was taken in Vienna and Prague, and what became later of a thing that is only being invented here (Buna and Monowitz) stand in the record. Answers that make a war less likely are offered where somebody of the time offered them, and cost resolve.
While a demand of one's own comes to a head, in its last month, only those write who write about it (`open:` in their `need`): Chamberlain wants to fly, Rome sends its list, a Swedish engineer goes to and fro.

**Tokyo.** `data/countries/JP/letters.txt`, 69 letters, all with sources, 27 questions of the cabinet and five paths. Its own war begins years before Europe's, so the file is cut otherwise: letters before the war in China, letters that come whether there is one or not (America, Moscow, Berlin, oil, rice, iron, what laboratories find), letters of that war, and three of the great one. Eight come back every year by their nature (the budget, the fishing grounds, the oil companies, the army on the Amur, the storms, the navy's manoeuvres).
Silent, at least every four or five months in 32 worlds from January 1936 to August 1942; one month in ten is empty, no quarter. Through all of it runs one question: who decides here? The army on the spot, the staffs, the Diet, whoever lends the money, or whoever sells the oil.
**Nanking and Chungking.** `data/countries/CN/letters.txt`, 68 letters, 32 questions and four paths. Through it runs one question: what can one ask of somebody whom one cannot order? The governors, the Communists, Moscow and Washington write as neighbours do. Its war may come in any year or in none, so there are three heaps: before the war, a China that has none (from September 1937 on, ours by plans of 1936 that the war cut short), and the war, whose letters count from its own beginning (`since:kwangsifights-N`) wherever a date alone would leave an early war without post. Where the calendar asks something of a war, a second question of the same quarter waits for a China at peace (`needs` in `effects.tsv`).

The path to a peace asks for what Tokyo asked at Hong Kong in 1940: silence about Manchuria, the coal of the north, garrisons behind the Wall. For less nobody signs who is winning; with all of it it is likely, not certain (3 of 4 worlds, 24 December 2026).

**Beside the war in China nobody is witty**; a letter that comes in the weeks of a crime says so in one plain sentence and asks nothing about it (the gunboat Panay, December 1937). In the rough world of `src/states/rough.hpp` China loses its coast within five months and does not ask for terms; whoever leads somebody beyond the chart sees that war there, the six do not.
A march that a division on a border has begun by itself (`limited` 1) keeps nobody else from writing, for those beyond the chart.

**In its own war** (24 December 2026). Paris 17 letters, London 11, Berlin 11, Rome 7, Moscow 6, all with `war:` their own country in `every`: who is spared from the draft (farm hands, miners, skilled men), women at the lathe, people moved out of the towns, blackout, sirens and platforms, ships between ore and wheat, cards for bread and meat, neutral harbours and holds, an ally who asks for troops or offers them, a general who wants to be heard, the badly wounded by way of Switzerland, what a newspaper may say of a defeat, and where gold, works and a government go when the front does not hold.
None waits for a day: an attack in the west (`war:BE-DE`), a front that breaks (`losing:`, `lost:FR-12`), a second winter (`since:nopeacealone-7, season:11-12|season:1-3`). So a France that holds out has letters for 1941 (the British front at Lille, the fathers of four, the class of twenty), and one that goes on from Africa those of Quimper, Brest and Rabat.
Each file says before them what is on no paper. For Berlin that is nearly everything that the state did in the war, and nobody writes from the war in the Soviet Union at all. `out/test_letters` runs each of the five from September 1939 to the end of 1941 too; `show FR 2 1 war` prints one such war.

**What the second reader found**, and what new letters should look for in themselves: a joke whose weeks are those of a massacre (mediation in China, December 1937); wit beside a man whose predecessor had been shot; the preparations for a guest for whom the police locked up refugees; a railing collection by the Party Secretary in the week of the race laws; "it stands in the record" where it did not. Of facts: ranks a year too low, a letter that knows what happens three weeks later, figures handed on from a diary (Ciano's 170 million tonnes), a speed record of 1939 in 1937.

**What rests on memory**, 24 December 2026, of the 250 letters to these five: 29 mainly (of the 198 before the war it was 113), 190 in some part, mostly a quarrel or a number whose source names the thing but not that detail. `source` says what is memory and what is ours. Many sources were seen only as extracts of a search; the rows of sources_more.tsv say so.

**One voice.** The first drafts said "one" where English says "people", "they" or nothing. It has been turned out of all five files; new letters should not bring it back.

**A question of one winter that is asked again on one morning.** "Belgium: how far" (France, last quarter of 1939) did nothing until 24 December 2026. Its answer is now what the staff does when Belgium is attacked and the player says nothing. On that morning, an hour after the attack, the paper "Do we march into Belgium?" lies there for a day (`src/campaign/inward.cpp`): stay on the frontier, to the Escaut, to the Dyle, to Breda as well. It names who would go, in how many days, which river covers whom, and how far off the nearest known enemy is; all of it is reckoned that hour. Signed, each army gets its piece of the line as an order of his (`Campaign::direct`). The lines, words and shares are rows of `data/campaign/inward.tsv`; another pair of neighbours needs rows and no code. Only where somebody plays: for the computer the rule was tried and left out ([enemy.md](enemy.md)). Saved as optional part 33, once it has been asked.

## 8. No empty weeks, 24 December 2026

The critic played all six countries and found three to seven decisions in the first three months of 1936, and none at all for Moscow in the first seventeen days of September 1939 (ww2-trees/CRITIC.md). Since then:

**The first weeks of 1936.** Six letters more for Moscow, five for each of Paris, London, Rome and Berlin, and eleven for Madrid, where nobody had written before the war inside the country. They are about what offices quarrel over when nothing happens: who plays the enemy on the map in April, what the Tsar still owes, a tank that the infantry has sent back, wagons nobody has paid for, eight firms and one fighter, forty-five thousand rifle bolts.
**The autumn of 1939, Moscow.** Fourteen letters, by the state of things and not by the day: Berlin's ambassador who asks when, Warsaw's who asks for a way through, large training exercises, a truce in the steppe, the Bremen at Murmansk, queues for salt, the Orzeł gone from Tallinn (which leads to the bases), thirty-two kilometres (which lead to Finland), the Straits. **London:** an answer from Dublin that is always the same, eighty ships at anchor in the Downs, General Wavell, paper for Hamburg. **Rome:** the wall at the Brenner, ships before Gibraltar, a nation on bicycles, thirty-five fighters for Finland.
**The autumn of 1939, Berlin and Paris.** They had one paper and three in ninety days, for at war one came every 38 to 62 days, whatever lay ready. In the first ninety days of that start it is 8 to 12 now (London 7 to 11), and ten letters are new. Berlin: ore before the sea freezes, one ingot for three gentlemen, a speech that offers peace and leaves Poland out, an ally who wages no war, potatoes or an army. Paris: a wood full of wires, Finland's list, how far to meet them in Belgium, children who are coming back, a winter in which nothing happens; and for a France that still fights, a harvest. Not written: the magnetic mines, laid unannounced on the lanes of neutral ships. For Berlin's winter and spring of 1940, in which whole months had none (ww2-trees/CRITIC2.md, 4), five more: two majors and a stove, whatever takes longer than a year, nitrogen for fields or powder, Mr Welles, the bells; at war one comes every 26 to 40 days there.
**Those who rose in Spain** have twelve letters of their own (`half other`), from the Strait to the end. They are plain, and no answer is a success; what both sides did to people is told by the record and is on no paper.

**On no paper, and why:** land taken by labourers in Extremadura (somebody would have had to be asked whether to send the Guardia Civil), the prisoners of Asturias, the Winter Games of Garmisch (what was taken down from the walls for them is told by the record), what was done in Ethiopia.
**From memory.** Each letter's `source` says what was looked up and what stays from memory (the word `memory:` stands before it), and what is ours. Looked up on 24 December 2026, mostly as extracts; a second reader is due for the letters of those who rose in Spain and for Moscow in 1939. Two things were found wrong by it: there were eighty ships in the Downs and not four hundred, and the shots at Salamanca in April 1937 fell between two camps of the Falange.

**Two things to do on the map in peace** (`src/campaign/errands.cpp`, `out/test_errands`): ships on a visit to a harbour abroad, which lie there for five days and come home, and field works round a place near a border, a hundred days, paid for with guns, new divisions and the neighbour's calm.
