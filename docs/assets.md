# Models made in Blender

Men, vehicles, guns, houses and trees are built by Python scripts in `tools/assets/<family>/`, baked and packed into one file,
`models.pack`, which lies with the map data. Whatever is not in it is drawn with the older shapes built in C++, so the game
always runs, also without the file.

    tools/assets/blender tools/assets/axis/pz4.py            # make one model: out/assets/axis/Pz4.wm, and its sheet Pz4.png
    tools/assets/blender tools/assets/axis/pz4.py --draft    # the same, small and quick, to look at the shape

Blender runs on bryan-cc or fpga, two runs at once on each for everybody; the wrapper waits for a place. Shape with `--draft`; one full run at the end.

    tools/assets/make axis                                   # all of a family's scripts (tools/assets/axis/list) whose source changed, then packed
    WW2_MODELS=out/assets/models.pack out/ww2 --view 'Pz4/aim=40/drive=5,T26' --shot a.png:40       # in the game's light: src/app/viewer.cpp
    out/test_pack out/assets/models.pack                     # is the file sound

The finished models are in git too, under `assets/models/<family>/` (Git LFS, 2 GB), so the game's file can be made without Blender:

    tools/assets/keep                                        # finished models that are new or changed go there; then commit them
    tools/assets/pack                                        # out/assets/models.pack out of those; a tree beside the main one holds only pointers and gets the 2 GB here

For the browser a smaller file: `WW2_WEB=1 tools/assets/pack out/assets/web.pack`, with the pages of men from near by at half size; `tools/dev/release-web` takes it if it is there.

The music lies beside them in the same way, `assets/music/`, 22 MB: `tools/sound/score/keep` puts finished pieces there ([sound.md](sound.md)).

A fresh clone from GitHub needs git-lfs (`git lfs install` once), or it has pointers of 130 bytes instead of models. A model that is changed
is stored whole again, for good: keep it when it is finished, not after every try.

## What a script does

    import sys, os; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    from common import scene, mat, track, finish
    scene.clean()
    c = scene.collection('Pz4')
    hull = scene.add(c, 'hull', scene.prism([...], -0.9, 0.9, mat.paint((0.33, 0.35, 0.37)), bevel=0.01))
    turret = scene.add(c, 'turret', mesh, (0.1, 0, 1.72), hull)
    scene.place(c, 'muzzle', (2.4, 0, 2.05), barrel)
    finish(c, family='axis', kind='vehicle')

`finish()` applies modifiers, unwraps, bakes colour, roughness, metal and shadow with Cycles, reduces the levels that are missing,
projects their small far texture from the near model, checks everything, writes the `.wm` file and draws the sheet from that very file.
`tools/assets/common/try_tank.py` is a whole example in forty lines.

## Conventions

- Metres; x forward, y left, z up; origin on the ground under the middle. No scale left on objects. Houses: x along the street, front door towards -y, foundations down to -1.5 m.
- A collection per model, named as in `enum Model` (src/units/models.hpp) where there is one; levels in child collections `Pz4_0` to `Pz4_3`. Most triangles by level: `LIMITS` in tools/assets/common/parts.py. Men seen from near by have a fifth, below.
- Moving parts are objects of their own, parented to what carries them, origin at the pivot. The name says what it does (Blender's `.001` is ignored; the property `part` overrides the name). Anything else belongs to the part it hangs on.

  | Name | Moves | Properties |
  |---|---|---|
  | `hull`, `body` | not at all | |
  | `turret`, `turret_2`... | about its z | `arc` = [least, most] degrees |
  | `gun`, `gun_2`... | up and down about its y | `arc`, else -8 to 30 |
  | `barrel` | slides back | `recoil`, metres |
  | `wheel_l1`, `wheel_r1`... | about its y with the way made | `radius` |
  | `track_l`, `track_r` | links run round, if the mesh has `to_next` | `pitch`, metres |
  | `screw` | about its x | |
  | `trail_l`, `trail_r`... | only by `stow` | |
  | `hatch_1`... | open by `stow`; shut in the model | |

  Any part may have `stow` = [x, y, z, turn x, y, z]: metres and degrees from firing to the road. A towed gun is the same model with stow at 1.
- `Pz4_wreck`: burnt out; shown in place of `Pz4` once the fire has died down.
- A place may carry `clip`, the movement a man does there (`Serve`, `LoadHigh`, `LaySeat`); a field work `depth`, metres below the ground at which one stands in it.
- Variants: `GermanTruck`, `GermanTruck.1`, `GermanTruck.2` (one or two digits): the game picks one by chance and stays with it.
- Ships (kind `ship`): origin amidships at the waterline, the hull below it; textures are packed as fine as they are made (up to 2048).
- `thin` = 1 on a collection: fences, wire, railings; the outlines of its levels are not compared.
- `aside` = 1: a thing that rightly does not stand in the middle, such as a motorcycle with its sidecar.
- `size` on a collection (1 if none): how large the game draws it, with whatever it holds; women and children move on the men's skeleton. A walk's `metres` shrink with it.
- `weight` on a collection (10 if none): how often the map takes this house or tree among its like; 1 is rare.
- Places are empties, x pointing the way the thing points: `muzzle`, `muzzle_mg`, `hitch`, `seat_1`, `crew_1`, `hatch_commander` (the rim he looks out of), `exhaust`, `smoke`, `load` (middle of a lorry's bed: one of the models `Load_*` is put there).
  `seat_*`: on top of the seat in its middle, x the way the man faces; steering wheel 0.42 m ahead and 0.33 m above, feet 0.62 m ahead and 0.33 m below. `hatch_commander`: middle of the opening at the height of the rim, 0.45 m of room. `crew_*` of guns: on the ground where the man stands or kneels; his hands work 0.38 m ahead at 0.77 m, a round is swung in 0.6 m ahead at 0.98 m.
- Materials are procedural and end in a Principled BSDF. Base colour, roughness, metallic and alpha are baked. The property `mask` (0 to 1), or a reroute node labelled `mask`, says how far the game may recolour it.
- `bake_only` = 1 on an object: rivets, seams, crosses a few millimetres above a plate; baked into the plate under it and dropped.
- Men and horses: an armature of up to 32 bones, vertex groups by bone name, two bones a vertex; every action becomes a movement of that name, with properties `metres`, `seconds`, `loop` and, where he fires, `kick` (the share of the movement at which the shot falls); one-shot movements also `from` and `to`, the movements they begin and end in.
  A bone's `group` (`legs`, `chest`, `head`) says what it turns with; without it the name decides.
- Models that share one texture made by hand (trim sheets, leaves): `finish(..., atlas='build')`, UV map `uv`, colours `col`, and once `atlas('build', family, base, surface)`.
- No swastikas, runes or other insignia of the regime. Every model and texture is ours, with one exception, the body under the men's clothes:

  | What | From | Licence |
  |---|---|---|
  | `tools/assets/men/base/body.npz`: the base mesh hm08 of a human body, 352 shapes to mould it by (age, build, features) and which bone holds which part. No picture of it, no line of its program | MakeHuman, github.com/makehumancommunity/makehuman, `makehuman/data/3dobjs/base.obj`, `data/targets/**`, `data/rigs/default*`, fetched on 24 December 2026 at commit `a8bc2d54ff0a`; `tools/assets/men/base/take.py` makes the file out of a checkout | CC0 1.0 Universal. `LICENSE.md` there, part C: "The base mesh and proxies / Targets and modifiers [...] have been released under CC0 1.0 Universal"; the text in `LICENSE.ASSETS.md`; each target file says at its head "This asset was explicitly released as CC0 in september 2020"; the rig and its weights carry `"license": "CC0"`. Part D: no claim on what is made with it. The program itself is AGPL and is not used |

## Men from near by

    tools/assets/blender tools/assets/men/men.py --near German       # out/assets/men/near_german.wm and the page of textures its men share, atlas_men_german.wm
    tools/assets/blender tools/assets/men/try_near.py out/near/x German GermanRifle,GermanLmg.1 0 Run@0.4     # some men side by side: page, names, level, movement and moment
    tools/assets/blender tools/assets/men/tailor.py -- jacket        # sews a garment again, one to four minutes, into tools/assets/men/sewn
    tools/assets/blender tools/assets/men/stud.py                    # moulds the horses again

Such a man has five levels instead of four, 10,000, 2,800, 730, 160 and 40 triangles; the finest is for less than 45 m (`Models::kClose`, times `fine`). That there are five
(`Pack::Model::fine()`) also says how his textures are read: the surface map holds which way folds and seams face, x in red, y in opacity (BC7 mode 5), and the opacity
of the colours what stuff it is: below 0.45 steel, to 0.6 skin, 0.68 leather, 0.76 paint, 0.84 canvas, from 0.9 wool, which alone takes the colour that differs from man to man (`page.py`, `shaders/models_light.glsl`).

| File in `tools/assets/men` | What it does |
|---|---|
| `anatomy.py` | the body, moulded from the base mesh and brought onto our skeleton, hands closed about something |
| `tailor.py` | cuts a garment from the suit round that body, lets it fall while he bends elbows and knees half way, carries it back into the pose everything is built in |
| `faces.py` | twelve heads after nobody, three skins |
| `page.py` | one picture of 2048 x 2048 an army: painting in metres and millimetres |
| `near.py` | garments on the page, bodies, boots, collars: the shapes of a man |
| `cuts.py` | how a garment is cut: seams, pockets, buttons, wear; one function for each `upper` and `skirt` of `dress.py` |
| `wardrobe.py` | dresses the men of `dress.py` and `civil.py` anew: while a man is built, the functions of `body.py` and `gear.py` are changed for finer ones |
| `armies.py`, `folk.py` | which men share a page, and what each army or people has for itself |
| `stud.py` | horses and mules: one skin with muscles over the animal of `horse.py` |

Who wears what still stands in `dress.py`, `corps.py`, `civil.py` and the rest: a new man there is dressed for a near look by himself, if his name begins as one of `armies.NATIONS`.
The painted pages are kept in `out/near` until something they are painted from changes; `Wardrobe.PAINT` goes up when a painter in `wardrobe.py` or `armies.py` does.

A model in a file `near_*` takes the place of one of the same name in the older files when they are packed, and its movements those of all men.

## What of it is on the graphics card

The pack is larger than what a card should hold. Always there, about 50 MB: the far levels of every model, and of every page of textures a
picture of 128 x 128 and below. So anything can be drawn at once, coarse and blurred at worst. The rest comes when it is seen:

- **Shapes**, the first two levels, in pieces of 100,000 vertices at most (2.4 MB with their indices); all of them on a card of its own, up to
  400 MB, 100 MB on a small one.
- **Textures**, in pages of 2048 x 2048 (11 MB): 22, or 44 at half the size on a small card. A battle at Mokra wants 5 to 13.

`src/render/shelf.hpp` decides who gets a place: worth is the pixels a thing covers; what is wanted takes the place of something worth less than
half as much; out of sight, worth halves every 0.7 s. What lies in one piece or on one page is set by `tools/assets/groups`: things that are met
together stand together, so give a new family of models its line there.

- Each `--shot` says how many pieces and pages it wanted and how many had no room; in a script for `--play`, `models` fails if there was one.
- `WW2_PAGES=4` tries it with little room, `WW2_FAR=1` as if the file came from a server. `--rain 5` sets a wet sky for pictures.
- The file has version 3; the engine also reads version 2, whose shapes are one piece.

## What there is and what is wanted

`tools/assets/state` compares the packed file with what the game asks for: the names in `enum Model`, the weapons and vehicles of the orders of battle
(`data/units/looks.tsv`), houses by region. The scripts of a family stand in its `list`; `tools/assets/order` says which are baked first.

State of 21 December 2026, written by the five modellers, not all baked yet:

| Family | Written | Wanted next |
|---|---|---|
| men | armies of Germany, Poland, the Soviet Union, France, Britain, Slovakia, Romania, Hungary, Italy; before the war also Austria, Czechoslovakia, both sides of Spain, the German army with the older helmet and its recruits; officers, crews, medics, winter dress; railwaymen, policemen, firemen, nurses, sailors, airmen; country and town people of Poland, Germany, France and the east; horses; things for the hands; 168 movements of men, 14 of horses | Finnish, Yugoslav, Greek, Norwegian, Dutch, Belgian dress; tropical dress |
| axis | Panzer I to IV, 35(t), 38(t), command tank, armoured cars, half-tracks, lorries with loads, motorcycles, staff cars; Poland's tankettes, 7TP, Vickers, cars and lorries | wrecks (`Pz4_wreck`); Sd.Kfz. 231 six-wheeler; later marks from 1940 |
| allies | T-26, BT, T-28, T-35, T-34, KV-1, T-37/38, BA-10/20, lorries, tractors; France's and Britain's tanks and lorries | Italy, Hungary, Romania; wrecks |
| guns | nearly all guns of Germany, Poland, the Soviet Union, France, Britain; mortars, machine guns, limbers, wagons, kitchens | armoured train, Ju 87 and other aircraft (begun) |
| build | farms, towns, churches by region; 60 trees; bridge parts, works, ruins, field works | undergrowth, more forms of crowns, stations; map places the new kinds |

## Great cities: landmarks and houses of their own

    python tools/assets/build/landmarks_table.py                                     # writes data/map/landmarks.tsv; the great cities stand in cities_table.py, always behind what is there
    uv run --with numpy,pillow,zstandard tools/assets/build/plan.py 2.3345 48.8612 480 plan.png    # the streets of the map there with the landmarks on them, to see whether each stands where it belongs
    tools/assets/blender tools/assets/build/stone.py                                  # the page `stone`: limestone, slate, zinc, windows, doors, carvings, railings, all painted by numbers
    tools/assets/blender tools/assets/build/paris.py 0                                # nine landmarks at a time; homes_paris.py page, then homes_paris.py for the houses
    tools/assets/blender tools/assets/build/rome.py all                               # from Moscow on: all files of a city in one run; homes_rome.py both: page and houses

- `stone.py` paints a page: every texel has a height, and light, shadow and soot come out of that. `arch.py` builds with it: walls round any plan, rows of windows, cornices that turn corners, mansards, columns, domes, vaults,
  girders. `gothic.py`: great churches from numbers. `shapes.py`: what several cities need (palaces round a court, domes, onions, minarets, Ottoman mosques, riders). `bridges.py`: whole bridges. `paris.py` and its like: the landmarks, with their sources at the head.
- `homes.py`: a street front is written down once as a list; near by it is built from it, from afar the house wears a picture painted from the same list. Within a city all cornices lie at one height. `data/map/city_houses.tsv` gives a
  city its stems (`Lot_Paris_1` ...) and the colours the ground has for its roofs from afar: `homes_paris.py colours` prints them.
- `plaster.py`: houses of plaster for any city from a list of numbers (height of the eaves, tints of eight fronts, shutters, balconies, kind of roof): Moscow, Rome, Vienna, Prague and Budapest have a file each, the others stand in `homes_cities.py`. Those of the East (`eastern`: no cornice, plain party walls, workshops at the street, a flat roof) are Cairene with lattice bays of turned wood, Levantine of dressed stone, Maghrebi of limewash, Baghdadi of yellow brick; Cairo is the new town of the khedives. A flat roof is a picture (`roofscape`): the parapet's shade, the stair's head, a washing line.
- `europe.py`: one to three landmarks for each of fifty other towns (117 models) out of a few forms with numbers: `minster` (a cathedral), `hall` (a church of the north), `big` (a palace or town hall). `orient.py`: Jerusalem with its walls, Damascus, Baghdad, Alexandria, Tripoli, Tunis. Buildings by architects dead for less than 70 years in lands without freedom of panorama are plain masses: Derzhprom.
- `farm_orient.py`: villages and small towns of the same lands, `Nile`, `Levant` and `Maghreb` in `data/map/regions.tsv`, with a village mosque each; `src/map/world.hpp` allows `kMostRegions` of all regions and city families together, and towns with the same stems share one.
- A bridge that carries rails has a width in the column `depth`. One model stands for both of its lines, or both carriageways of a road.
- A row `ground` of landmarks.tsv is a garden or a square (`lawn`, `grove`, `gravel`, `square`), where no house comes. A bridge whose model begins with `Landmark_` is one model for all of it. A building may have the days on which it stands there.
- A landmark changes its level of detail up to six times farther off than a house and is drawn as long as it is three points wide (`src/render/marks.cpp`). Under one longer than 60 m the ground is level.
- Limits: 20,000, 9,000, 2,000 and 800 triangles.

Everything is ours, made after written measures and descriptions; positions are Wikidata's (CC0) or read off the map's own streets. **France, Italy, Greece and others let nobody sell pictures of a building whose architect has not been
dead for seventy years.** Of such buildings only a plain mass stands here:

| Building | Architects | What stands |
|---|---|---|
| Palais de Chaillot, Paris (1937) | L.-H. Boileau (died 1948), J. Carlu (1963), L. Azéma (1978) | two curved wings and two blocks without any division |
| Pont de la Tournelle, Paris (1928) | P. and L. Guidetti (dates not known to us); the statue by P. Landowski (1961) | three plain arches, no statue |
| Sacré-Coeur, Paris | P. Abadie (1884), L. Magne (1916); finished by L.-J. Hulot (1959) | what Abadie and Magne designed |

In Rome, Athens and the other cities of these countries only buildings stand whose architects died before 1955 (Victor Emmanuel monument: G. Sacconi, 1905; Palace of Justice: G. Calderini, 1916; the Academy in Athens: Th. von Hansen, 1891). The new
quarters of the thirties in Rome are left out. Whether Egypt allows it we have not looked up: all we show there is older than 1910 but the Qasr el-Nil Bridge of 1933.

Left out for the same reason until somebody has looked: the Pont du Carrousel of 1939, the museums of modern art on the quay (1937). Britain, Germany and Russia allow it (Copyright, Designs and Patents Act 1988, section 62; section 59 UrhG; Civil Code, article 1276).
No emblem of the National Socialists stands on anything; their buildings are plain masses.

## Asia: what serves and what is missing

Written on 24 December 2026 from the companies of `data/world/company_types.tsv` and the files in `assets/models`. In the order in which a battle of 1937 to 1941 would miss them.

| What | Serves already | Missing |
|---|---|---|
| **Men, Japan** | nothing | the army's dress of 1930 and 1938, summer and winter: helmet of 1932, field cap, puttees, the straps of the load; officer with sword; cavalry; the navy's landing party with its own helmet and gaiters; crews. No badge of the Kempeitai |
| **Men, China** | the German helmet of 1935 for the reorganised divisions | grey and blue-grey cotton with puttees and cloth shoes; field cap; summer shorts; the British and French helmets of single armies; straw hat and sandals for Szechwan; the great sword on the back of the 29th Army; the Communists' cap; horsemen of the Ma family; bearers with poles |
| **Men, others** | British and French dress, but for Europe's climate | tropical dress (wanted already) for Indians with turban and helmet, British, Australians, Dutch and Javanese, Tonkinese, Siamese; Filipinos with guinit helmet, Philippine Scouts and Americans with the flat helmet of 1917; Mongols and Manchukuo's soldiers; the people of the land |
| **Small arms, Japan** | nothing alike | Type 38 rifle and its long bayonet, Type 99 rifle, Type 11 with its hopper, Type 96 with curved magazine, Type 92 heavy machine gun with its carrying poles, Type 89 grenade discharger |
| **Small arms, China** | the Mauser rifles (Hanyang 88 nearly, Chiang Kai-shek rifle as the Czech and German ones), ZB 26, `GermanHmg08` for the Type 24 Maxim, `Mortar` for the Type 20, `Flak20` for the Solothurn, C96 pistol | the great sword; the Type 27 discharger |
| **Guns, Japan** | `Howitzer150Skoda25` at a distance for the Type 4 | Type 92 battalion gun, Type 41 regimental gun, Type 94 mountain gun, Type 94 37 mm gun, Type 38 and Type 90 field guns, Type 91 10 cm and Type 96 15 cm howitzers, Type 88 7 cm flak, Type 98 20 mm; pack horses for them |
| **Guns, China** | `Pak36_1936`, `InfGun75_1936`, `Bofors37`, `Howitzer122`, `Field76`, `Howitzer150_1936` (32 long ones came), `Mountain75` in place of the Bofors | the Bofors mountain gun of 75 mm; Krupp's of 1900 to 1910 |
| **Tanks, Japan** | nothing | Type 95 light, Type 97 medium, Type 89 medium, Type 94 tankette, Type 97 tankette, Type 92 car of the cavalry; wrecks; bridging and engineers' tanks last |
| **Tanks, China** | `Vickers47`, `VickersTwin`, `Pz1_1936`, `L3`, `T26`, `Car222_1936`, `Ba10`, `Ba20` | Vickers amphibious tank (`T37` is near), Carden-Loyd tankette (`Tks` is near); painted blue sun on the turret |
| **Tanks, others** | `LightMkII`, `Mk6` (also the Dutch Vickers), `Carrier`, `FT`, `Bt7`, `T26` | M3 light tank and half-track (Luzon, December 1941), Marmon-Herrington, Rolls-Royce and Lanchester cars of Malaya and Hong Kong |
| **Lorries** | `ZIS5`, `GermanTruck` (Henschel, Büssing), British lorries | Type 94 six-wheeler, Ford and Chevrolet of 1937 to 1940, the wood-gas lorry of the Burma Road; handcart, wheelbarrow, ox cart, junk and sampan |
| **Aircraft, Japan** | nothing | A5M, G3M, B5N, D3A, A6M, G4M; Ki-10, Ki-27, Ki-43, Ki-21, Ki-30, Ki-32, Ki-15, Ki-36, Ki-48; He 112 and BR.20 (`BR20` serves) |
| **Aircraft, China** | `I15`, `I15bis`, `I16`, `SB`, `TB3`, `DB3`, `Gladiator`, `H75`, `D510`, `CR32`, `Martin167`'s kin | Curtiss Hawk II and III, Boeing 281, Northrop 2EC, Vultee V-11, Martin 139, I-153, P-40 with the shark's mouth |
| **Ships** | British, French, Dutch and American ones as far as there are | Japan's whole navy; China's gunboats and the two cruisers Ning Hai and Ping Hai; river gunboats, landing boats of the Daihatsu kind, sampans |

### Where the measurements of the guns come from

Each script in `tools/assets/guns/` says it at its head: the written measures with their source, the photographs by their names on Wikimedia Commons, and what is guessed. In short for the pieces of 1936:

| Model | Written measures | Photographs | Guessed |
|---|---|---|---|
| `Minenwerfer76` (7.58 cm, 1916) | English Wikipedia: barrel, shell | 111-SC-19295, 111-SC-30168 (US National Archives, 1918) | the scale of the pictures (barrel 0.105 m thick), so wheels and platform; that wheels and axle come off in one piece |
| `Minenwerfer170` (17 cm, 1916) | English Wikipedia: barrel, weight | 111-SC-33707, 111-SC-33729 beside soldiers, Bundesarchiv 102-10891 (Reichswehr, 1930), Australian War Memorial, Hill 60 | the third recoil cylinder, the track, that wheels and axle come off in one piece |
| `Flak3inch` (British 3-inch 20 cwt) | English Wikipedia: barrel, weight, platform of 1930 | Imperial War Museums: Hayes Common 1940, on the road in 1934, France in October 1939; Oulu | height of the deck, jacks, tow bar, width |
