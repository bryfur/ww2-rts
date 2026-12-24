# ww2-rts (working name)

A grand strategy game of the Second World War in real time. You run a country from its cabinet table, and you can go
down from the globe to a single field and see the men who carry out what you signed.

![Europe on 1 September 1939](docs/pictures/war.jpg)

- **Six countries to lead**: Germany, France, the United Kingdom, the Soviet Union, Italy and Spain, from January 1936 or
  from September 1939. Some fifty governments beyond Europe act for themselves.
- **A simulation and not a script.** One set of rules moves every government and every army. Left alone, the war should
  come out fairly close to what happened; nothing makes it do so.
- **Orders are drawn on the map**: a front, a line to reach, an arrow. Staffs work them out, commanders have their own
  heads, and reports can be wrong.
- **What an army needs has to be made, carried and paid for**: steel, shells, petrol, men, and the ships they come in.
- **Weather and ground count**: mud in October, frost, rivers, railways.

| | |
|---|---|
| ![Production](docs/pictures/production.jpg) | ![Where the ground is mud in October](docs/pictures/mud.jpg) |
| ![An evening battle in Poland](docs/pictures/evening.jpg) | The land is Europe at one to one, with the fields, towns, roads and railways of the 1930s, and the men and vehicles of a battle on it. |

The crimes of the states in this war are part of its record. The game tells them in words, with sources, and never makes
them a choice, a bonus or a price.

It is being built, and changes every day. The map data (several gigabytes) is not in this repository.

## Read more

| | |
|---|---|
| How it is played, with every key | [docs/playing.md](docs/playing.md) |
| The plan of the game | [docs/design.md](docs/design.md) |
| How the war is reckoned | [docs/campaign.md](docs/campaign.md), [docs/enemy.md](docs/enemy.md), [docs/commanders.md](docs/commanders.md), [docs/weather.md](docs/weather.md) |
| Economy, research, diplomacy, peace | [docs/economy.md](docs/economy.md), [docs/research.md](docs/research.md), [docs/powers.md](docs/powers.md), [docs/peace.md](docs/peace.md) |
| Where the land comes from | [docs/map.md](docs/map.md) |
| Building it, checking it | [docs/building.md](docs/building.md) |
| On a Mac and on Windows | [docs/ports.md](docs/ports.md) |

C++20 with a renderer of its own on Vulkan, and on WebGPU for the browser.

## Rights

The source can be read here; it is not under an open licence, and all rights in the code, the models, the music and the texts
made for this game are reserved. What comes from others stays under its own licence: [data/CREDITS.md](data/CREDITS.md),
[docs/assets.md](docs/assets.md).
