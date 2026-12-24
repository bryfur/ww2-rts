# Sound

Every noise in the game is computed at start-up (`src/sound/bank.cpp`; the facts behind them: `data/sound/README.md`). Only the music is played from files.

| Part | Where | What it does |
|---|---|---|
| Director | `director.cpp`, `raid.cpp`, `sea.cpp`, `troop.cpp`, `fire.cpp`, `ground.cpp` | decides what is to be heard of fighting, troops, land and weather |
| Mixer | `mixer.cpp` | places, delays, echoes and adds up; a thread of its own, no locks, no allocation |
| Music, Programme | `music.cpp` | plays the score; decides which piece, and above all when none |
| Layer | `sound.cpp` | the device; tells the others what is on the screen |
| For everybody else | `cue.hpp` | `sound::play(Cue)`, volumes, `sound::event(Event)` |

## The mix

What was measured in the running game on 24 December 2026 (`HERE=1 ENVS="WW2_HEAR=FILE.wav WW2_TALLY=1" tools/dev/plays mix`, then `mixnear`, `mixland`, `mixevent`; the log says every ten seconds which sounds carry how much), LUFS over some seconds, volumes as
they are at first. Change one thing and look at all of it again: it is one place.

| Where | Loudness |
|---|---|
| The title, with its music | -31 to -34 |
| The map from 400 km, wind only | -38 to -40 |
| The same with music | -23 to -31, as the piece goes |
| A village at night; a street of Berlin; a field in the morning | -40; -38; -36 |
| Beside a machine gun that fires, from 2 km, 700 m, 200 m, 100 m; by the minute 3 dB either way | -30, -29, -25, -21 |
| The front page of a great event, its piece, once the silence is over | -29 |

At the fight by Mokra II, 08:47 (24 December 2026, some seconds each, RMS): from 2 km -33 dB, 700 m -27, 200 m -24, 60 m -21, 25 m -23; peak -0.5 dB, nothing clipped. Still to do: at 700 m the burning houses (-34) are louder than the
machine guns (-38); standing the far fires back by 7 dB from 900 m on changed nothing there and was taken out again, for these burn nearer to the ear than that.

The battle is ridden: the ear gets used to noise, so a loud one is held back and a faint one helped, but by no more than 4 dB, or 200 metres would be as loud as two kilometres. The rumble that stands for all shots of a battle steps
back by 9 dB for whoever is down among them and hears them one by one. A sound of the desk that comes again and again within a quarter of a minute grows softer each time.

## The score

Eleven pieces of ours, half an hour. One motif goes through them all: up a third and halt, down again further than one came from (D F, E A), three to the bar with the weight
on the second beat. Grave, sparing; no marches, no fanfares, no national songs, no quotation of anything that exists.

| Piece | File | When |
|---|---|---|
| What was asked | `title` | front page |
| The land in peace | `peace` | peace |
| While they talk | `nearing` | others are at war, or a crisis has come to talks |
| The map table | `war` | war, by day |
| Lamps out | `night` | war, at night where one looks |
| Snow on the wire | `winter` | winter, first of all when hardly anybody attacks |
| Under the guns | `battle` | the camera is down at a fight |
| It is war | `alarm` | `Event::War` |
| What is left | `lament` | `Event::CapitalLost`, `CapitalTaken`: the same for both; `Lost`, before the last |
| The roll is called | `dead` | `Event::Armistice` |
| Afterwards | `end` | `Event::Won`, `Lost` |

**When.** A piece is played once, then nothing for one and a half to four minutes; none comes back within a quarter of an hour, the title's excepted. If all that fit were heard
lately there is silence. Going down to a fight fades the map's music out over seven seconds: the first thing one hears there is the fight. An event fades whatever plays
over two seconds, leaves a second of silence, then its piece; `eventOver()` lets that go on more softly to its end. Rules and numbers: `Programme` in `music.cpp`.

**Beside the rest.** `Bus::Music` steps back by up to 14 dB behind guns and by 5 dB for a moment behind the telephone, the wire and the typewriter; close over the land it is 3 dB softer. Volumes are in the settings
(music 0.7 of 1 at first); V, or the line "Music" there, switches it off and on.

**Files.** Ogg Vorbis, 48 kHz, stereo, 22 MB together, in the folder `music` beside `models.pack`, else `assets/music` (Git LFS). A file that is missing is passed over; without any
the game is silent. In a browser each is fetched when it is to be played, by ranges, behind everything else that is wanted and never before the first picture stands. Unpacked by stb_vorbis (public domain) five seconds ahead.

## Making it

The notes stand in `tools/sound/score/pieces/*.txt`, and a program plays them. It needs Python with numpy, scipy, soundfile, numba, matplotlib and pyloudnorm, ffmpeg, and the samples (below).

    tools/sound/score/all title war          # renders: wave files and spectrograms in $OUT; without names all of them, two minutes for three
    tools/sound/score/pack title             # Ogg Vorbis into out/assets/music, where the game of this tree finds them
    tools/sound/score/keep title             # a finished piece into assets/music; then commit it. Not every try: each version keeps its full size for good
    python check.py pieces/war.txt --chords  # what grates between two parts, and the harmony bar by bar
    python joins.py pieces/title.txt cello   # one part alone: holes and bumps where notes join, pitch of the long notes, vibrato, repeated recordings
    python hear.py FILE.wav --png=DIR        # loudness, range, true peak, octave bands, clicks, silence at the ends

| File | What |
|---|---|
| `instruments.py` | measures every recording once (pitch, begin, end, loudness, its own swelling and wandering, which are taken out again) and cleans off the air of the studio |
| `play.py` | the players: entries that are not together, phrases that grow and fall, changes of bow, the pedal, a tempo that is not a clock's |
| `room.py` | the hall, worked out and not recorded: 27 by 17 by 11 metres, everybody on his own chair |

### The language of the scores

| Line | Meaning |
|---|---|
| `metre 1:3` | three beats from bar 1; further changes behind it |
| `tempo 1:50 9:47` | beats a minute at these bars, gliding between; `9:47=` jumps |
| `breath 9:0.35` | before bar 9 everybody broadens and waits so many seconds |
| `level -20`, `ends 7` | loudness of the whole, LUFS; seconds after the last beat |
| `part vc by=cellos seat=cellos gain=-3` | a part: its instrument, its chair, dB. `desks=`, `vibrato=`, `arch=`, `attack=`, `pedal=bar` |
| `vc @13 pp D3:3 \| Bb2:2 A2:1 \|` | that part from bar 13: note, colon, beats; the length holds until another is given. Bars must add up |
| `A4+C5` chord, `r` rest, `_:3` held on | |
| `'` a breath after it, `~` a slide, `.` short, `^` leant on, `"` spread, `!` not spread | behind a note |
| `ppp` to `ff`, `<` and `>` to the next of them | |
| `*` pedal up, `=` pedal stays down over the bar | piano and harp |

### Samples

All CC0 1.0, read at the source on 23 December 2026. Two gigabytes; not in git. They lie in `/home/bryan/ww2-scratch/sound/samples` on bryan-cc (`WW2_SAMPLES` names another folder), as their repositories have them:

| Library | From | State | Used |
|---|---|---|---|
| VSCO 2 Community Edition, Versilian Studios | https://github.com/sgossner/VSCO-2-CE | 440300901dfe | strings, harp, clarinet, bassoon, horn |
| Versilian Community Sample Library | https://github.com/sgossner/VCSL | c1ea7bcc3c73 | Grand Piano, Steinway B |
| Karoryfer x bigcat cello, played by Kamila Borowiak | https://github.com/sfzinstruments/karoryfer-bigcat.cello | 6fd75fbfc1db | the solo cello |

Recordings of real orchestras were measured to compare spectrum and range with ours (Grieg's Holberg suite and others, from Wikimedia Commons and Musopen). Nothing of them is in the game.
