# Paths

The long aims of a country: page "Government" in the bar (key F2), with the decisions of the day beside them. Each of the six has three to five, each path four to seven steps. A step takes days to months, costs something on the day it is begun, brings something on the day it is done, and may need something that is true in this war.

**The rule.** A step works through what is there already: words given, alarm, stakes, treaties, firmness, the economy's dials, training, staffs, works, divisions for an ally. No bonus that nothing explains, no date, no script. Whoever has to say yes is asked like in Diplomacy and answers by his own sum (`States::weigh`); the page shows what he would say today and why. What earlier steps did for him counts in that sum (`favour`).

**History's path** is the world as it is reckoned. A government led by the computer that is on it does nothing beside its acts of `data/states/acts.tsv`: such a world is the same as without paths. Its steps are done when what they speak of has come about. The page marks it "As it was".

**What a state did to people** is never a step, a price or a gain. A path that keeps the regime says that the Report runs on. Three paths end one (`ends`: Germany's officers, the King's order, Spain's republic): then the record gets its last entry (`record`) and stops, `src/ui/record.cpp`. No path is praised by the text; what is an invention of ours is what somebody of the time wanted, and `wanted` says who.

## Files

| Where | What |
|---|---|
| `data/countries/<ID>/paths.txt` | all paths of one country, words and rules |
| `src/states/paths.cpp`, `load_paths.cpp` | walking, failing, what the computer chooses; reading |
| `src/campaign/paths.cpp` | what is ordered on the map: `drill staff works send` |
| `tools/nation/path_dials.py [ID]` | what every step that turns a dial does in the books, two seconds: a price that moves nothing is none |
| `src/ui/paths.cpp` | the page |
| `src/ui/front.cpp`, `drawWorks` | field works of ours on the map, manned or not |
| `data/ui/pages.tsv`, rows `path.*` | front pages of the great turns, `src/ui/moments.cpp` |
| `out/test_paths [data/states] [ID] [worlds]` | walks every path on rough armies, a minute for all with one world each; with an ID it tells each step and every sum of those who are asked |

## One line, one thing

A path: `path ID`, `title`, `aim` (one sentence), `text` (may come twice), `wanted` (who wanted it), `won`, `picture` (a name in data/pictures), `history` (this is the one that was), `start 1936` or `1939` (only there), `weight N` and `more N FACTS` (points for the computer), `against ID ID` (cannot be walked at the same time), `fails FACTS = what is told`, `source`.

A step: `step ID`, `title`, `text`, `days N`, `need FACTS = words`, `takes EFFECTS`, `gives EFFECTS`, `ask KIND POWER` (`word alliance pact passage join peace`; `peace *`: everybody we fight), `enough N`, `odds N`, `odds +N FACTS = words`, `lost` (told when it fails), `soft` (a failure is a no and can be tried again after 90 days; otherwise the path ends), `told` (the diary, in the third person), `page` (front page), `leader`, `ends`, `record`. Or instead of days: `act ID` (it is that act of acts.tsv), `when FACTS` (it is done once they hold, by whatever hand).

FACTS are those of acts.tsv; `a|b` one of the two. A step that is done is a fact with its ID, and every table can speak of it: `troubles.tsv` lifts "Poland and Romania, which let no Soviet troops through" when a road has been opened.

EFFECTS are those of `effects.tsv` (docs/questions.md). For paths were added:

| Word | What it does |
|---|---|
| `favour X N text` | N points whenever we ask X for something; after "we have" |
| `guard X N`, `alarm * N` | we trust X less by N points; everybody trusts us less |
| `firm X N`, `pledge X N Y` | X is firmer; X gives us its word, against Y |
| `stake QUESTION N` | a question is worth more to our government (`on:PL`: an attack on Poland) |
| `rest ACT`, `urge ACT N`, `drop QUESTION` | our government comes no more to that act by itself; wants it more or less; lets a claim go |
| `drill N`, `staff N` | experience of every division, thousandths; orders take N % of the time |
| `works X N`, `send X N` | field works along the border with X; N more divisions meant for ally X |
| `renounce X`, `war X`, `anew` | takes back our word; declares war; a new government is not judged by the old one's word |

## What the computer does

Once a week each government that is led by the computer adds up its paths: `weight` and what holds of `more`. One throw for the whole of a world decides among them, in proportion to e^(points / 10), so it stays with its choice until something has happened that speaks for another. History has 70 points, most others 8 to 18: about one country in forty leaves history's path while the world is as it was. It begins a step that is possible with a chance of 45 in 100 a week, and gives up after 400 days without one.
In 120 worlds from 1936 to the end of 1940 (`out/test_paths data/states all 1`, 24 December) a country leaves history's path in 16. Germany's officers begin in six and succeed in five of them. The mark of docs/prewar.md, section 8, that moves farthest by it is the guarantee to Poland: 108 worlds without paths, 98 with them.

## To look at a great turn

A coup needs years. To see its front page, its diary line and the last record at once: in `paths.txt` give the steps before it `days 1`, take out their `need` and `odds`, play two weeks, and put the file back. A failure: `odds 1`.

## Sizes

All ours. A temptation should be won by a player who hurries in a third to two thirds of the worlds, and fail for a reason he can read: the officers because the land was given away without a war, the East because Moscow signed first, Stresa because Paris will not have a third promise.
