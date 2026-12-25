# Playable countries

Decided by the owner on 22 December 2026: after Germany come **France, the United Kingdom, the Soviet Union, Italy and Spain**, in this order. This is the contract between the areas.
`[ours]` marks what we decided and the owner has not seen yet.

## 1. What "playable" means

A country is playable when all of this holds in both starts, 1 January 1936 and 1 September 1939:

1. It can be chosen on the front page. The first page says what kind of state it is, without praise.
2. Its armies, air force and fleet take the player's orders, and its staffs do the work when he gives none.
3. Its government asks him in its own name, about its own questions, and what he signs happens.
4. He has something to decide in every quarter of a year, in peace too.
5. He knows only what his country could know. Germany is then an opponent like any other, led by its own government and staffs.
6. Its war economy answers to his decisions (section 4).
7. The record tells month by month what this state did to people, with sources.
8. The closing account closes his war and not Germany's.
9. Its men, vehicles and aircraft wear their own colours; nobody stands there as a German or a Pole.

**Not a goal:** that every country is as deep as Germany at once. A country goes out with what it has, and its first page says what is missing.

## 2. The five

| Country | 1936 | 1939 | What makes it another game `[ours]` |
|---|---|---|---|
| France | The Rhineland: march or protest | Mobilised behind the Maginot line, no wish to attack | Long mobilisation, slow orders, alliances that must be kept; an army that is strong and late |
| United Kingdom | A small army, a great fleet, the Treasury against the services | Blockade, convoys, an expeditionary force of a few divisions | War by sea, air and money; every division on the continent has to be shipped |
| Soviet Union | The largest army, about to lose its officers | The pact, eastern Poland, Finland | Mass and distance; an officer corps destroyed by its own state |
| Italy | War in Ethiopia, soon Spain | Neutral: when to enter, or whether | Few raw materials, a good fleet without oil, wars chosen too early |
| Spain | The Republic, until officers rise against it | Franco's state: ruined and courted by both sides | 1936 is a civil war on its own land; 1939 is the art of staying out |

**Spain has two states.** In 1936 the player leads the government of the Republic; the rising is an act of others and comes when it comes. In 1939 he leads Franco's state. On the day of the rising he may lead the other side instead (docs/civil-war.md). `[ours]`

**Overseas.** The map is Europe. Empires are accounts: men, goods and ships that come from outside the map or are kept there. What was done in the colonies stands in the record like everything else.

## 3. Content

The rule for Germany holds for every state. Crimes of state (terror, camps, deportation, killings, famine, gas, colonial violence, internment of refugees) are told by the record with sources, name who did it, and are **never** a choice, a lever, a bonus or a paying option. Where a crime weakened the state itself, as the terror of 1937 did the Red Army, its effect is in the figures and the report names the cause; the player can neither order it nor spare it. States are not set against each other: no totals side by side, no excuse by comparison.

## 4. The economy in two steps

- **Step A, all five:** Germany's engine on a small folder of data per country (docs/accounts.md): steel, coal, oil, currency in two purses, men, and the floor of four branches (guns and ammunition; tanks and vehicles; aircraft; ships). The player shares them out by quarter. Output, losses and replacements reach the troops.
- **Step B, one after the other:** the rows still borrowed from Germany are replaced by the country's own, one table after another.

**Whoever plays, all five have this economy** as soon as theirs is ready; those nobody leads follow history's policy. Until 22 December 2026 a country without an economy got men back at a fixed rate a day and never a new tank, gun or aircraft, and its shells had no end: a mistake of this contract's first version, which said it ran on a calendar.
This changes wars as Germany after some months. So each country is switched on by itself, with the marks of the war measured with and without it (eight paired seeds at least), and what was fitted is named: output that was fitted to history proves nothing about the war that follows.

Germany's full economy runs in every war. When he does not lead it, it follows its plan and its own rules.

**What the player is asked.** Every answer on a paper changes something the war is reckoned with, and the paper names it. What would only be a text is not asked. Silence is what his government would have done. Prices are what his staffs know that day, not what will come of it; an act that breaks a word or attacks somebody names whom it hits. ([questions.md](questions.md))

## 5. Files

`data/countries/<ID>/`, ID as in `data/states/powers.tsv` (FR, GB, SU, IT, ES; ES has the Republic's rows and Franco's by date):

| File | Columns | What |
|---|---|---|
| `words.tsv` | `from until key text` | How this state speaks: `government` (Reich Chancellery), `foreign`, `staff`, `airstaff`, `admiralty`, `currency`, `people`, `ours`, `airfleet` ... |
| `opening.tsv` | `start text source` | The first page, one paragraph a row |
| `papers.tsv` | `id title text yes later no` | Texts for the acts of `data/states/acts.tsv` that are this state's |
| `questions.tsv` | `quarter topic text choices source` | What there was to decide, quarter by quarter, 1936 to 1941 |
| `record.tsv` | `month by text source` | The record |
| `accounts.tsv` | `date what value unit source confidence note` | Step A: levels and rates at both starts, and what history made of them |

Text goes on screen as it stands: plain English, short sentences. Every number has a source from `data/*/sources.tsv` or the country's own `sources.tsv` (`key title where licence confidence`), or says `ours`. Sources must be ones a sold game may use: facts are free, their wording is not.

## 6. Japan and China

They come when Asia has its ground ([asia.md](asia.md), row I). Their folders are read since 24 December 2026 (`homeNamed`, `homeNeeds`, `homeSays` in `src/states/load.cpp`): a power beyond the chart may have everything that the six have, and it is read **behind** all of `data/states` and `data/world/states`, so that no number, no dice and no saved war is another one because Japan has letters.
`choose.tsv` has them with a word in `later`: they stand on the front page without "Begin". `out/test_powers papers 1936-01-01 Japan 30` begins a war as Japan all the same and prints what lies on its desk; `out/test_letters JP`, `out/test_paths data/states JP`, `out/test_states data/states quick`, `tools/nation/folder.py JP` are the checks, each under a minute.

**One list of what Tokyo does.** What a government led by the computer comes to by itself stands in `data/world/states/acts.tsv` and nowhere else. Whoever leads Japan gets each of these acts as a paper, by the same id (`data/countries/JP/papers.tsv`); silence is what the computer would have done. Acts of the folder's own (`acts.tsv`, kind `own`) only a player takes up.
**Who decides.** Three things make this state another game, and all three are in the tables and not in a rule:
- Officers on the spot begin what nobody in Tokyo has ordered: `officersrise`, `suiyuan`, `khasan`, `khalkhin` have no `desk`. He hears of them when it has begun. How likely they are he can move (`urge`), and it costs resolve and the pace of orders: that is what bringing an army to heel costs.
- Either service can bring down a cabinet by withdrawing its minister. Every answer against the army's wish says so in its price.
- The army plans against Moscow, the navy against America, and both want the same steel.

**China** asks what one can ask of somebody whom one cannot order. Its war may come in any year or in none, so its questions and letters stand in three heaps (docs/questions.md).
- China has two papers of its own, `unitedfront` and `shanghai`. Canton's march, Sian and Wang Ching-wei's flight nobody in Nanking decided: he hears of them. The dykes, Changsha, the recruits, the camps, the New Fourth Army and Honan's grain are on no paper; they are told.
- **A question's id alone is no fact:** `tried:northchina`, not `northchina`. An act alone is one, unless both its powers are of `data/states` (`sovietaid`): those acts are not read beyond the chart. One unknown word stops every government, so nothing is committed that `out/test_letters XX` has not read.
- **Its record** ([record.tsv](../data/countries/CN/record.tsv)) tells what its own State, its governors and the Communists did as plainly as what was done to its people. Three months have no line, because no source that we could read gives one; its head names them. `record_needs.tsv`: "in the war" and "in China" mark what comes only with the war against Japan.

**A war beyond the chart** can be turned by an answer: `afield strikes 60 for 120d`, `afield called 130 for 2`, `afield halt for 90d`, `afield oil 60 in 90d` (days in store). It goes to the campaign as an order "afield:strikes" and so on; `src/campaign/afield.cpp` reads it.

**Never on a paper:** what stands in `record.tsv`. The head of each file says what that is.

## 7. Poland

The seventh country, since 24 December 2026, in both starts. It has no economy folder: its books are made by the rule for everybody ([accounts.md](accounts.md), "Everybody"). All the rest is in `data/countries/PL/`: words, opening, sources, letters, paths, papers, aims, record.

- **1936:** a poor country between two great ones, with a paper from each. Paths: between the two (as it was), an ally who marches, between two seas, with Berlin. Twenty-eight letters, some of which come again.
- **1939:** attacked on the first morning. It is not meant to be won. What counts is told by its account (`src/ui/review.cpp`): how many days the country stood, and the men, ships and gold that were brought out. Any country that is lost gets the same account.
- **Afterwards** its government goes to a friend who still fights, and people go on writing to it: fact `exile:PL`, `every exile:PL` in letters.txt with a `post` of its own. Its divisions in France and Britain come by `data/oob/units_later.tsv`. The long account at the end of the war waits as long as such a government is there.
- **The record** keeps apart what the state did itself (Bereza Kartuska, the peasants shot in 1937, the churches of 1938, the societies of Belarusians and Lithuanians, the Teschen land, the benches for Jews, the marches of September), what crowds and parties did, and what Germany, the Soviet Union and others did to its people. Every line has a source; months without one are named at its head. No letter touches any of it. The account at the end counts a line as the state's own if "Poland" stands in its second column, so nobody else's line may have that word there.
- **Read by a second person** (24 December 2026). What was wrong, and what to look for elsewhere: a massacre under the wrong name because the column asked for a state; great crimes that our own facts.tsv had and the country's record had not; motives that no source names; a row of record_needs.tsv whose words stood in no line; letters with a year in them (a loan, a run on the bank, ships that arrive) but no `from:`; one that knew what somebody would say in September. About ten letters still rest partly on memory and say so.

Not there: decisions about the army under Soviet rule (Anders), the resistance at home, and questions by quarter (`questions.tsv`): the letters do that work.

## 7b. Romania

The eighth country, since 24 December 2026, in both starts, in `data/countries/RO/`; books by the rule.

- **1936:** friends who live far away, three neighbours who want land back, and oil. Paths: a drawer full of treaties (as it was, to the war beside Germany), three neighbours of one neighbour (the Little Entente against everybody), the river is enough (Titulescu's settlement with Moscow), not a metre.
- **1939:** neutral, paid by both sides, and in danger. What Moscow, Budapest and Sofia demand in 1940 are the ordinary crises of `data/states/questions.tsv`; the player answers them himself.
- **Decisions of its own** (`acts.tsv`, `effects.tsv`, kind `own`): oil for gold, talks with Sofia, leave for the harvest, guns around Ploiești, French officers.
- **The record** tells apart what the state did (the citizenship law, the statute of 1940, Dorohoi, Iași, Bessarabia, Transnistria, Odessa, Bogdanovka), what the Iron Guard and the National Christian Party did, and what the Soviet Union and Hungary did to its people. No letter, paper, path or act touches any of it; whoever marches beside Germany is told so on the paper that asks him. From June 1940 on it rests on the final report of the International Commission of 2004, which Yad Vashem serves chapter by chapter; two letters of the war in the east (Maniu at the Dniester, the General before Odessa) say in one plain sentence what the army does beside them, and ask nothing about it.

Not there: a change of government. King Carol goes and Antonescu comes by the calendar of names only; the Iron Guard's rising of January 1941 is not an event of the war.

## 8. The road to a further country

How Poland was made, for whoever makes the next one (Romania, then Turkey, then Sweden). It takes no code.

1. **Files** in `data/countries/<ID>/`: `words.tsv`, `opening.tsv`, `sources.tsv`, `letters.txt`, `paths.txt`, `papers.tsv`, `aims.tsv`, `record.tsv`. No `economy` folder: the books are made by the rule (`lands_*.tsv`).
2. **Rows** in `choose.tsv` and `front.tsv` (this makes it one of the main countries, and takes it out of "Another country"; lengths are in the head of front.tsv), `steps.tsv`, `record_needs.tsv`.
3. **Letters:** `every !war:XX, !beaten:XX` with `post 30-42`, `every war:XX` with `post 3-6`, `every exile:XX` with `post 24-40`. `again 10` to `14` on what can come twice. Some thirty for the years of peace, else `test_letters` finds more than 95 days without a paper.
4. **Effects** that do something with books made by the rule are those Poland uses: `dial floor.*`, `invest.floor`, `steel.civil`, `mix.<design>` of `lands_arms.tsv`, `goods`, `gold`, `alarm`, `favour`, `will`, `drill`, `staff`, `raise`, `dig`, `troops`, `landmark`.
5. **Record:** a source for every line, nothing from memory. What the state did, what parties and crowds did, and what others did to its people have a `by` each. What the country does only because of a war gets rows in `record_needs.tsv`. Lines on other states follow `data/nation/facts.tsv` and the record of that state.
6. **Checks,** seconds each: `out/test_letters XX`, `out/test_letters saves`, `out/test_paths data/states XX 4`, `out/test_aims`, `out/test_lands`, `out/test_powers opens`. Scripts to copy: `tools/dev/pl-test.txt`, `pl36-test.txt`; for a lost war `plsave-test.txt`, then `out/test_lands lose`, then `pllost-test.txt`.


## 9. A demand on one's own country, and who governs after it

**The answer.** Whoever leads a country on which a demand is made has the paper `order:<question>:answer:<day>` on his desk: refuse, or give way (`States::Choice::Answer`, `States::summoned`, text in `src/campaign/chancellery.cpp`). It holds for every country and every demand, for the terms of a conference about it, and for troops that march in where his own government would let them: then he has until the next day. Silence is what his government would have done, on the day on which it would have done it; worlds without an answer are the same as before (`out/test_states data/states quick`). Whoever has refused does not give way later by himself; if the day comes and the other side means it, there is war.

**The government.** `data/states/leaders.tsv`: a row with `needs` comes only for a reason, with a chance and so many days after the land was signed away. `*` is the row for every country that has none of its own. No size of the game hangs on it, and no such change is a gain. `anew:RO` is true from that day on, in every table: letters, `record_needs.tsv`, acts. The words of the state (`words.tsv`) follow it: a government that has not come has not come in the words either (`Campaign::speechDay`).

**To see it** without playing for months: `out/test_lands lead SAVE OUT Romania 25 transylvania` lets a saved war go on, led by that country, until that question is asked of it. Then `WW2_SAVES=<folder of OUT>` and `tools/dev/rosummer-test.txt` (no) or `royields-test.txt` (yes).
