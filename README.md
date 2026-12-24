# ww2-rts (working name)

A real-time strategy game of the Second World War in Europe, from 1 September 1939. You run Germany, and zoom from
the whole continent down to one field. The plan is in [docs/design.md](docs/design.md).

Now: the map, and the Battle of Mokra on it.

## Run

    out/ww2                     # needs the map data in ~/ww2-data, or --data DIR

| Input | Does |
|---|---|
| The row of buttons at top left | Every page: army, air, navy, economy, other countries, aims, choices, tonight, report, menu; at a battle its orders and the way back. Bottom right: supply, country colours, plans, papers. The pointer says the key |
| Wheel | Zoom towards the pointer |
| Right drag, WASD, arrows | Move the map; Shift is faster |
| Middle drag, Q and E (held), R and F | Turn and tilt |
| E (tapped) | Germany's war economy |
| Home, C | To the front, and again to all of Europe; to the units selected |
| Space, 1 to 4, + and - | Pause; your speed. Below 20 km it is the field's (1, 3, 10 or 60 times real time), above 30 km the map's (a day in 2 minutes, 30, 10 or 5 seconds); each is remembered. Looking closely slows the clock, and it says so |
| K | Lock the clock at your speed, however close you look |
| Left click, left drag, double click | Select a company, all in a box, a battalion; Shift adds or takes out |
| Ctrl and Shift with 1 to 9 | Make a control group; select it |
| Right click | Move there, or attack an enemy there; with Ctrl attack in any case |
| M, T, H, B | Move and attack (then click the place), hold here, fall back |
| Z | With armies in hand, on the map of the war: click a border or a front, or draw along it: they hold it from then on, wherever it moves, in peace too. Without armies: back to where one was; Shift+Z always |
| X, C | With armies in hand, on the map of the war: paint a goal line or an arrow (out of a front they hold, part of them keeps it; how hard and when is on the slip, and Stop); paint a line to hold; drawn along the front it is the front, as with Z. Either button. Shift keeps the tool |
| Ctrl+Z | Take back the last stroke | 
| Return | Send what is in pencil, for all armies in hand (the button says Start) |
| L | Give the companies back to their battalion; until then it leaves them alone |
| Return, Delete | Approve the battalion's changed orders; strike out the chosen line |
| O, Tab | The other battalions' plans: faint, full, none; the papers around the map: on or off |
| G, Z | Go to what the last call spoke of; back to where one was |
| N | Run on to the next event. In the field an hour at most. On the map the days go by until something needs you: a month at most, a day while a front of yours moves; any key or click stops them |
| P, F1, F11 | Country colours, timings, full screen |
| Ctrl+M; V | All sound off and on; the music alone |
| Esc | Step back: the tool in hand, a changed plan, the selection, the battle; then the menu, where Q leaves |

From above, the same keys command divisions, corps, armies and army groups: M and T with a click, H, L back to the
staff above, Return signs a changed directive. The flag beside "Germany" lists the other countries.

Wars are saved in the system's place for such files (`~/.local/share/ww2/saves`), or where `WW2_SAVES` says: by hand
from the menu, by itself every morning at 05:00 and on leaving.

Above about 100 km, or away from the battle, the papers are the war's: the armies, the war diary, losses, the morning report.
There a click takes a division or a headquarters, a second click the next of a stack, a double click all of it, and a right click
sends the divisions chosen somewhere. F6 shows supply.

A battalion's orders open when all of it is selected. Its start line, the end of that line and its objective can be dragged;
times change with the buttons or the wheel. Nothing is sent until it is approved, and then it takes time to arrive.
A line can wait for something instead of a time: an enemy seen near a place, another battalion's success or failure.
With an artillery battalion selected, the same slip is the fire plan: shells and smoke, by place and time.
The watch on the war diary opens the list of events that slow or stop the clock.

## Build

    tools/dev/run --image       # once: the build container, on the build host
    tools/dev/build             # compile; programs land in out/

`tools/dev/run CMD` runs anything in that container. `WW2_BUILD_HOST=bryan-ld` in front of either uses the
faster machine; there, `ssh bryan-ld` and `WW2_DATA=/mnt/games/ww2-data/map40 out/ww2 ...` runs the game on its RTX 5090. Building the map data is described in [docs/map.md](docs/map.md).

`tools/dev/release` puts a playable copy of the last commit on bryan-ld: `/mnt/games/WW2/play`, also in its menu.

## Check

    out/maptest ~/ww2-data/europe.map ~/ww2-data/europe.vec     # the map against itself and known places
    out/test_deploy                                             # every company in its place, nobody jumps; needs the map
    out/test_rear                                               # columns, wounded, prisoners and refugees behind the front; needs the map
    out/test_orders                                             # direct orders, changed plans and formations, without the map
    out/ww2 --size 1280x720 --play tools/dev/ui-test.txt        # selecting, orders, plans, guns and the clock, by a script; no window needed
    out/ww2 --size 1280x720 --play tools/dev/battle-test.txt    # Mokra inside the war, and another fight led in person
    out/ww2 --size 1280x720 --play tools/dev/call-test.txt      # calls, and running on to the next event
    out/ww2 --size 1280x720 --play tools/dev/stand-test.txt     # a division in no battle, down to its companies
    out/ww2 --staff --play tools/dev/staff-test.txt             # the staff's proposals, which are off in the game
    out/ww2 --size 1280x720 --play tools/dev/war-test.txt       # the same for the war above the battles
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/desk-test.txt    # front page, saved wars, decisions of state; an empty folder
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/choose-test.txt  # every country from the front page, in both starts
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/paint-test.txt  # orders painted over the map: goal line, arrow, line, undo, saved in pencil
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/strike-test.txt # an attack out of a front: who goes, how hard, when, Stop, why it has stopped; strikes-test: three armies; strikefr-test: France
    WW2_LEARN=1 WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/lesson-test.txt # the lesson: a front, an attack, Start; lessonfr-test: in the peace of 1936
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/evening-test.txt # what waits comes in the evening together, and nobody asks twice; pencil-test: an order not sent is said
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/border-test.txt # as France: a line along a neutral border, and one goal line for two armies
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/neutral-test.txt # others go to war: told once, and not again when the war is opened from a file
    WW2_LAST_DAY=1939-09-06 out/ww2 --front --play tools/dev/account-test.txt   # the record of what was done opens on the last day, though the war goes on
    out/ww2 --country Poland --play tools/dev/poland-test.txt   # a war that is lost, its account, and a new one from there
    out/ww2 --companies --play tools/dev/bridge-test.txt        # charges at a bridge: laid, held back and fired
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/paper-test.txt   # Poland to its end, and the papers after it
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/record-test.txt  # the monthly record, read and put away; an older save opened
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/crisis-test.txt  # a crisis between governments on the desk, and how a war is told
    WW2_GOVERNED=1 out/ww2 --front --play tools/dev/govern-test.txt         # the same when war and peace are not the player's to decide
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/steel-test.txt   # the steel of a quarter as a paper, answered
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/before-test.txt  # from the leaf of January 1936 into its summer, saved and opened
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/chancellery-test.txt  # 1936: a paper of the own government put off, and the page of the year
    WW2_SAVES=shots/saves out/ww2 --front --play tools/dev/tonight-test.txt # what could march tonight, in 1936 and 1939; F8 in the game
    out/ww2 --play tools/dev/sea-test.txt                                  # squadrons, their orders, and ships from near
    out/ww2 --play tools/dev/air-test.txt                                  # the air commands and their orders
    tools/dev/run tools/dev/ui-test                             # the same script with a real mouse and keyboard, in a window
    tools/dev/run tools/dev/window-test                         # the real window, mouse and keyboard, under validation
    out/test_sound                                              # the mix without a sound device; --wav and --bank write files to look at or hear
    WW2_HEAR=a.wav out/ww2 --play SCRIPT                        # what is heard while the script is played, into a file
    tools/sound/clips && tools/sound/listen                     # half a minute each of a dozen places, and shots/listen.html to judge them by ear
    tools/sound/ear.py shots/clip_*.wav                         # clicks, repeats, left and right, limit (needs numpy)
    out/ww2 --bench                                             # timings from Europe to a field and back
    out/ww2 --shot a.png:18.9:50.97:1500                        # a picture: file, longitude, latitude, distance in metres
    WW2_STANDS=1 out/ww2 --shot ...                             # also prints which companies stand where near the camera, for the next picture
