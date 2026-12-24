# Building it, checking it

## Build

    tools/dev/run --image       # once: the build container, on the build host
    tools/dev/build             # compile; programs land in out/

`tools/dev/run CMD` runs anything in that container. `WW2_BUILD_HOST=HOST` in front of either does it on another
machine that has the same folders. Building the map data is described in [docs/map.md](map.md).

`tools/dev/release-web` makes the version for the browser (docs/webgpu.md).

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
