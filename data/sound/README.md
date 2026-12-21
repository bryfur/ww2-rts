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

Bursts and rounds a minute of a whole company in action (`src/sound/fire.cpp`), loudness (`src/sound/director.cpp`)
and the shape of every sound are ours. The dates and places in the table of fronts in `director.cpp` are from general
knowledge of the campaign and still need a source.

## Recordings looked at, not used

To set crest, decay and spectrum, these from Wikimedia Commons were measured with `tools/sound/look.py`:
`Explosion-LS100155.ogg`, `Explosions-LS100150.ogg`, `Explosions-LS100152.ogg` (Fg2, public domain: gunfire at the
Nikko Toshogu festival), `Explosion 10.ogg` (tcpp, public domain), `Medium rooster crowing.ogg`,
`Small rooster crowing.ogg` (alys, public domain), `Horse sound effect.wav` (Zagzav12, CC0),
`Six Horses Galloping By.ogg` (Bruno Auzet, marked CC0).
