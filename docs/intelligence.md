# Intelligence: nobody knows what he has not been told

`src/campaign/belief.cpp` (what is believed), `intel.cpp` (eyes and aircraft), `service.cpp` (agents, wireless, codes, photographs, attachés, deceptions, gatherings), `intelligence.hpp` (their types), `data/intelligence/` (sizes, a row a country), `src/ui/intelligence.cpp` (the page). Tests: `out/test_blind`.

## The rule

A staff, of the computer or of the player, reads what its reports say, and never the enemy's divisions. **The blind test:** move enemy divisions that nobody has seen: no plan changes until a report does.

**A report** (`Report`, one for each foreign division a country has ever heard of) says where, when, how strong, by whom it was brought, and whether its name is known. It can be late (the hour is that of the sighting, not of the letter), wrong (a scout counts a quarter too many) or a lie. A lie is a report about a division that exists and stands elsewhere: so a deception borrows the names of real divisions, as in history, takes them away from where they are thought to be, and falls down when somebody meets them elsewhere. Nothing marks it for whoever reads it.
What is old is not thrown away: half of the trust in it is gone after three weeks, sooner for somebody on the march.

**What has not been seen is not nothing.** For each country there is an estimate of the whole: the yearbook of the last peace, what the neighbours and attachés see being raised, less what one claims to have destroyed. It is renewed once a month in peace and once a week by whoever fights it, with an error of its own that is smaller where the service is good and larger where the country is closed. What the reports do not place of it is spread over where it could be (`haunt()`): behind the fronts it has with its enemies, along the borders by which it could be attacked or attack, in its garrison towns; never where one looks oneself, nor for three weeks where a photograph has shown nobody.

`believed(nation)` is that picture: reports with their trust, and the spread rest. These sums read it and nothing else: the theatres of the supreme command (`picture()`, `answers_()`), the odds of an attack (`stretches()`, `prospect()`, `stopsNow()`, `means()`, `opposite()`), help for an ally (`weighAlly()`), who goes to which border (`spare()`, `posts()`), a neutral's army on the border (`survey()`), and the governments (`states::View::seen`). What a staff sees within a day's march (`seen_`, `fear_`) comes from fresh reports, as before.

**Whoever knows little keeps more back and looks first.** What stands at a place counts an eighth more when nobody has seen it these days (`Stretch::doubt`), and every staff at war sends an aircraft to the place where it means to attack, or else to where it reckons with most and has seen nobody (`flies()`). It does not wait for certainty: the odds are weighed as before.

## Who reports

| Source | What it brings | What it risks |
|---|---|---|
| Troops and patrols | what stands within 16 to 24 km (docs/campaign.md) | men |
| The border, in peace | what stands within 16 km of it, by any neighbour, of anybody | nothing |
| Attachés, in peace | the garrisons, and when somebody has left one; a smaller error of the estimate. **Sent to travel:** the garrisons anew | he is expelled, and there is nobody for a year |
| Aircraft | columns by day. **Photographs of a place:** everything within 30 km, nearly exact, and whether tents are empty | a machine; in peace a protest |
| Listening posts, at war | where a wireless set sends: the division within 16 km, weeks apart | nothing |
| A cipher that is read | the same more often, exact, by name; the place and day of an attack | whoever uses it too openly loses it: the key is changed |
| Agents | divisions round one town, days late; in a capital what its government prepares | he is arrested; then he is shot, or writes what the enemy dictates |
| Allies | all of it, a day later | |

**The player** does with the same things: agents (two to four, two to four months until one can write), a place to photograph, patrols and raids at a front, an attaché who travels, how freely a cipher is used, a deception. What he leaves alone his service does by the same rules as everybody's.

**Codes** (`codes.tsv`: who read whom when the war begins, with source). Reading grows by weeks where a country has codebreakers (the programme "Reading the enemy's cipher"), falls to little when the key changes, jumps when a staff or a boat is taken with its books. Whoever is afraid of the one he reads gives what he has to those who have promised to help him: so Warsaw's bureau comes to London and Paris in the summer of 1939, and not because of a date.

**Deception.** Tents, wireless sets and lorries at a place for some of one's own divisions, or a rumour in a capital. It gives the other's sources reports by the same rates as real troops would. Photographs, agents, a cipher that is read, a patrol that walks into the place, or the division itself met elsewhere, uncover it. The computer's staffs do it before a prepared attack, some more than others (`services.tsv`). The player reads in the diary what he had been made to believe, when it has come out.

**Gatherings.** Every country counts what it believes to stand within 100 km of its border, and what is usual there. More than that is an alarm in its government; much more, and it calls up its covering troops. It does so on reports, so a rumour does it as well: that is how a May 1938 comes about, and why it passes.

## What is true of it

Agents were tortured and shot, by every side's police; resisters and those who had helped the codebreakers too. The page says who did it, and when. Nobody orders torture here, and nothing is gained by it. People who were interned, deported or shot as spies and were none stand in the record (`data/nation/facts.tsv`), with who did it.

## Save

`Report` keeps its bytes (its source and the lie are bits of `flags`); the rest is the optional part 22, before the 1 at the end. A war without it opens: its estimates are made on its first morning.
