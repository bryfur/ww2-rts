# How the game speaks

Everything a player reads has one voice. Whoever adds a text writes it so.

**The voice.** A good staff officer who also reads well: plain, exact, calm. Warm where people are concerned; dry humour rarely. Modern British English (*mobilise, armour, defence*), active verbs, short sentences of different lengths. No proverbs, no riddles, no old-fashioned word order. "We" is the country, "you" the player.
The player reads about the war, never about the program: no estimates of ours, no missing data, no "the table says".

**One word for one thing.**

| Say | For, and not |
|---|---|
| Pause, Save, Load, Settings, Continue, Quit | the clock stands; open; leave; carry on |
| Close, Cancel, Discard | put away; drop; rub out |
| Paths; a path has steps, one *begins* a step and *gives up* a path | focus, tree, branch, mission |
| Production, Recruitment, Supply, Trade, Government, Objectives, Decisions, Diplomacy, Readiness | the books, the economy page; what we are after; what we could do; the world; tonight |
| army group, army, corps, division | staff, formation, command (only a commander's staff *thinks*, and then it is "its commander" or "the General Staff") |
| front, attack, breakthrough, reserve | stretch, push, drive |
| stop, resume, call off | halt, go on, let rest |
| order; plan (not yet ordered) | directive; pencil |
| factory, workshop, shipyard | works, floor |
| fortifications, field works | works |
| mobilise, reservists | wave, the call |
| in reserve, barrage, morale, identified, supplies | in hand, shoot, heart, known by name, shells and bread |
| tonnes, km, 72 %, 1 in 3, "about 90 divisions" | t, parts in a hundred, "worth 93 full ones" |
| the United Kingdom, London; Germany, Berlin | both once in a text, then "it" or the capital |

**Length.** A button: one to three words that say what happens. A hint: one line, no full stop. A slip: two lines, the news first, then why it matters. A paper: what has happened; what it means for us; what we can do, each answer with its price. Nothing the reader knows already, no reason twice on one screen.

**We and us.** The country the player leads is never named where a sentence speaks of it: "France no longer trusts us", "We declare war on Poland". `States::we, us, does, told` and `phrase::ours, toUs` do it. The enemy is "the enemy", "it", never "he" or "they" alone.

**Sentences the program builds.** They must read as if written. Reasons are joined (`and`, `but`, `because`), never strung up with semicolons; a name is said once and then shortened; what two countries do alike is said of both together; doubt is said in words ("will probably", "may"). Helpers: `src/states/phrase.hpp`.

**Numbers.** As exact as a staff would give them, and no more: round what is only estimated ("some 40,000 men"). At most three in a sentence.

**Truth.** A sentence says only what the program has reckoned. Read the code that chooses it before changing it.

**Crimes of states** (persecution, camps, forced labour, plunder, shootings, hunger): who did it, to whom, how many, where, when, by which source. Plain verbs, active voice: *the army shot*, not *people were lost*. Never softer, never shorter by a fact, no adjective of ours, no irony, no sentence beside it that jokes or praises. No opening praises a state.

**Capitals.** Sentence case everywhere: "Call up reservists". Names of armies as their own country has them, in English. Ranks and offices small unless part of a name. Towns are Warsaw, Vienna, Copenhagen in every sentence (`campaign::english`, in `place()` already), and Warszawa, Wien, København on the map only.
