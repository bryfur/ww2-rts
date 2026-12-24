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
