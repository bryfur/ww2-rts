# Sounds: where they come from

There are no recordings in the game. Every sound is computed at start-up by `src/sound/bank.cpp`, so there is nothing
to license.

## Facts used

| What | Value | Source |
|---|---|---|
| MG 34 | 800-900 rounds a minute, bursts of 7 to 10, about 15 bursts a minute; 765 m/s | Wikipedia "MG 34", quoting the US Intelligence Bulletin of May 1944, "German Views on Use of the MG 42" |
| MG 13 (Panzer I) | 600 a minute | Wikipedia "MG 13" |
| ckm wz. 30 | 600 a minute, 845 m/s | Wikipedia "Ciężki karabin maszynowy wz. 30" |
| rkm wz. 28 | 600 a minute, 853 m/s | Wikipedia "Rkm wz. 28" |
| Hotchkiss (TKS) | 450-600 a minute | Wikipedia "Hotchkiss Mle 1914 machine gun" |
| 2 cm KwK 30 | 260 a minute | Wikipedia "2 cm KwK 30" |
| wz. 35 anti-tank rifle | 8-10 a minute, 1,275 m/s | Wikipedia "Wz. 35 anti-tank rifle" |
| 37 mm Bofors, Pak 36 | 12 and 13 a minute; 800-870 and 762 m/s | Wikipedia, articles of those names |
| 75 mm wz. 02/26 | 10-12 a minute, 593 m/s | Wikipedia "Armata 75 mm wz.02/26" |
| 7.5 cm KwK 37 | 385 m/s | Wikipedia "7.5 cm KwK 37" |
| 10.5 cm leFH 18 | 6-8 a minute, 470 m/s | Wikipedia "10.5 cm leFH 18" |
| Engines | Panzer I A four cylinders, I B and II six, IV twelve | Wikipedia "Panzer I", "Panzer II", "Panzer IV" |
| Dive bombers | Ju 87, as the battle has them; whether they carried sirens in September 1939 is not settled, so the howl is modest | no source yet |

Bursts and rounds a minute of a whole company in action (`src/sound/fire.cpp`), loudness (`src/sound/director.cpp`)
and the shape of every sound are ours. The dates and places in the table of fronts in `director.cpp` are from general
knowledge of the campaign and still need a source.

## Recordings that were measured

**Nothing of any recording is in the game**: no samples, no pieces cut out, no data derived from them that the game
reads, and no copies in this repository. They were downloaded from Wikimedia Commons and put through
`tools/sound/look.py`; the numbers and spectrograms were compared with ours, and parameters in `bank.cpp` and
`synth.hpp` then changed by hand. Licences as stated on Commons on 21 December 2026.

| File on Commons | Author | Licence | What it was compared with |
|---|---|---|---|
| Explosion-LS100155.ogg | Fg2 | public domain (author) | guns: a sharp peak some 19 dB over the mean, then a tail around 125-250 Hz |
| Explosions-LS100150.ogg, Explosions-LS100152.ogg | Fg2 | public domain (author) | the same; all three made at the Toshogu spring festival, Nikko. The pages say "explosions", not what they were |
| Explosion 10.ogg | tcpp | public domain (author) | bursts; the page does not say how it was made |
| Medium rooster crowing.ogg, Small rooster crowing.ogg | alys, pdsounds.org | public domain | the cock: pitch, harmonics, length |
| Horse sound effect.wav | Zagzav12 | CC0 | neighing: harmonics and their fall |
| Horse in Antefasy.wav | Gasybeaugosse2020 | CC0 | the same |
| Six Horses Galloping By.ogg | Bruno Auzet, by way of Freesound and Pixabay | CC0 on Commons; doubtful, since the page it came from has other terms | hooves: balance of the octave bands |
| Civil defense siren and missile explosions sounds in Israel during Iran war 2026.ogg | יורם שורק | CC0 | downloaded, not measured |

No recording was found of the rifles, machine guns, guns, tanks or aircraft themselves. Those follow the facts above and
general knowledge of such sounds. Nobody has listened to any of them yet.
