# The great moments

A war declared, a capital fallen, an armistice, an army cut off or lost: these come as the front page of a newspaper of our own, *The Meridian*, and not as a slip. It comes rarely, stops the clock, shows one photograph, two to four true sentences, and below them, on a slip of the player's own staff, what there is to decide now and one button that leads there. Everything smaller stays a slip or a line in the diary.

| What | Where |
|---|---|
| Which event gets a page, what is true, how it looks | `src/ui/moments.cpp`: `great()` (events), `storyHour()` (armies lost and shut in, once an hour), `tellStory()` (the facts), `storyPage()` (the page) |
| Every word on it | `data/ui/pages.tsv`: rows for each key; a row with a word that is not known today is left out, so that no sentence says what is not so |
| The photographs, what they show, for whom they fit | `data/pictures/*.jpg`, `data/pictures/pictures.tsv` |
| How each was taken | `tools/pictures/shots.tsv`; again with `tools/pictures/take NAME` |
| The end of a campaign and of a war | `src/ui/review.cpp`: one sheet for every country |

**When.** Wars: on us, by us, on our side, on a friend, a side changed; of strangers' wars those of an army of 250,000 or more. Capitals: ours, a friend's, an enemy's, taken back; of others only where a larger army fell. A country that lays down its arms or signs an armistice. Three divisions of ours or more cut off or lost near one place in three days (more, the larger the army), five or more of theirs. An ally's force that lands or goes home. A battle he has seen company by company, if it was great. What happens in the same hour shares a page: several who do the same are named together, the lesser news stands below as "Also today". The lesser kinds come at most once in a day and a half; the next one is a slip. A power of 250,000 men or more that comes in on our side always has its page.

Pages are known by the event (its kind, countries, unit, square), never by the words of its text; the one exception is that a war whose event does not say "declares war" is an attack without a declaration, and is told as one.

**Where he is.** At a battle or behind another page a slip tells him, and the page lies there when he is back on the map, if that is within two days. With the setting "a country enters the war" at less than "stop" wars come as slips.

**What is known.** Our own losses and our friends' are exact, the enemy's rounded, his divisions counted by what has been seen. The books hold killed and wounded in one figure; the review takes one in three of them as killed, as the economy does (`economy.cpp`). Civilian dead are not counted by the game and therefore not claimed.

**The place in the head of the paper** is the capital while it is ours, then the largest town still held, then the capital of the strongest friend.

**Photographs.** Taken in this game with our own models, land and weather, then developed (`tools/pictures/develop.py`): what film saw in 1939, contrast, a soft lens, dust. No real persons, no faces near, nothing after a real photograph, no party signs. Smoke is painted in by `develop.py`. **Never a picture for a crime or its victims:** those have the monthly record (`record.cpp`), in words alone, without music, without this page. 1152 x 768, grey, about 0.1 MB each. Four lie on the graphics card at a time (`src/render/photos.*`); a browser fetches each when it is first wanted.
To take new ones: a man's eye is `--stand 1.7`, his lens `--lens 50..85`, no names on the land `--no-names`, a column on a road `--view 'FrenchRifle/road=1/files=3/count=90/clip=March'` (`src/app/viewer.cpp`). Low sun against the camera gives black figures and long shadows; noon makes clay of them.

A print of a photograph also lies half behind a paper of state (`paper.` in pages.tsv: `Ui::clipped`) and on the page of the divisions (`division.`: `Ui::pictured`), and nowhere else.

**Music.** `sound::event()` once when the page comes, `sound::eventOver()` when it is put away; an army lost or cut off has only silence.

**Scripts** (`src/app/play.hpp`): a page that comes while a script does something else is put away before its next click or key, and the clock stands as before; `meet @story:on` waits for one, `until H:M later` puts it away. With `--bare` nobody could put it away, and none comes.

**Try it:** `HERE=1 tools/dev/plays pages`. To look at pages without waiting for a war to bring them: `WW2_PAGE=shut.ours,lands.friend` (or `all`) before a scripted game; each comes when the last has been put away (`meet @story:on`, `shot`, `key Escape`, and nothing else between).
