# People at work in the villages

What people in the country do, where and when, so that it can be built in one go. Written by a-men (models and movements) with `ground` (who stands where), who has agreed
to it on 22 December and builds his part once the works rules are done and the coordinator gives the word; `units` draws them. **Nobody here is a target, a number or a lever.** They have no counter and no name, no total is shown or kept, no order, goal or sum depends on them, and no fire of the
game hits them. Nothing in the war reads the list.

**Found:** cattle went to the pasture, women did the washing on Saturday and there was church on Sunday *in the very days of the fighting*; from 3 September people from the west came through on
farm carts, bicycles and on foot, prams among them, and were fed and put up for the night; housewives buried their best things in chests; windows were blacked out; during a battle families
lay on the floor of the inner room; cows were let off their chains when a house burned; afterwards country people walked about the field (H. Dudzińska, *Wspomnienia o wrześniu 1939 roku*, Rocznik
Kolbuszowski 5, 2001, p. 9-49). Summer hot, the harvest early and rich (W. Szymański, *Human Traces*, found by search). Rye is sown from 15 to 30 September (advice of today, not of 1939). Market day in
Przytyk was Monday, with farmers from all round (dzieje.pl). **From general knowledge, not looked up:** everything else, above all the hours, the shares and the distances.

## The year (Poland, Germany; the south two or three weeks earlier, the north later, as `tilled()` in shaders/terrain.frag has it)

| When | On the fields | In yards and meadows |
|---|---|---|
| November to March | hardly anybody; dung carted out on frost | threshing in the barn, wood, water; indoors by four o'clock; winter clothes |
| April, May | ploughing, sowing, potatoes set | cattle out from May |
| June | hoeing beet and potatoes | hay: scythes, rakes, cocks |
| July to mid August | harvest: men mow, women bind and set up stooks, everybody is out | carts to the barn until dark |
| Mid August to mid September | stubble; last stooks carted; ploughing begins | threshing; cattle on stubble and meadow |
| Mid September to mid October | potatoes and then beet lifted, whole families with baskets; rye sown on fields just ploughed | fires of potato haulm; cabbage |

**1 September 1939:** the corn is in, stooks only here and there. Ploughs and dung carts; few potatoes yet, in gardens. **From about the 12th** potatoes everywhere it is quiet, from the 15th rye.
*For `map`:* the shader turns winter corn's stubble to earth only in October (`turn_` 10.0); spread by field from 9.2 to 10.0 it would show ploughing in the right weeks.
And its thresholds should stand once in src/map/land.hpp beside `fieldAt()`, for people and fields to agree.

## The day and the week

- Out at sunrise, back at sunset. Milking at first light and at dusk; at noon an hour in the shade or at home. Rain: yards and barns, nobody in the field.
- **Sunday:** no field work. An hour before and after mass people in town dress on the way to the church and before its door; talk, children play. Protestant and Orthodox villages the same.
- **Saturday:** Jewish shops and stalls are shut, people walk to the synagogue in the morning, where the map has one; elsewhere washing and sweeping.
- **Market** in small towns, one day a week by the place's own number (never Sunday; not Saturday where there is a synagogue), eight to one o'clock: 10 to 25 carts, stalls, 40 to 80 people of town and country.
- School from September on: children in the morning at the school, in the afternoon with geese and cows, and in the potatoes.

## Who stands where (all names are in the pack; a prop is drawn in the same pose)

`u` is unit(Field::id) as in `tilled()`; Field::lie, the direction across the rows, gives the line in which people work.

| Place | People | Movement |
|---|---|---|
| Field `u` 0.64-0.86 (potatoes), mid September on | a FarmMan ahead who lifts, behind him 4 to 10 in a row across the field, 1.5 m apart: FarmWoman, Boy, Girl | LiftPotatoes + Prop_Fork (Hoe + Prop_Hoe on small plots), Gather + Prop_Basket |
| Field `u` below 0.44, just ploughed | one FarmMan walking along the furrows | Sow + Prop_Basket |
| Stubble to be ploughed | one FarmMan, a horse before him: HorseDraught with its origin 3.4 m ahead of his | Plough + Prop_Plough; HorsePull before it: both take the same seconds a metre |
| Meadow (June), headland | 2 to 4 FarmMan in echelon, 3 m apart; women behind them | Scythe + Prop_Scythe, Rake + Prop_Rake |
| Corn at harvest | men who mow, women 5 m behind, two to a man | Scythe, BindSheaf + Prop_Sheaf |
| Barn floor or yard, August to winter | two or three round a heap, out of step | Flail + Prop_Flail |
| Well | one woman, now and then one waiting 1.5 m off | DrawWater, StandEasy.1 |
| Yard, before Stable and Barn | one or two | MilkCow, Sweep + Prop_Broom, LoadUp at a cart, OldStand + Prop_Stick on the bench side |
| Village street | 2 to 6, more at noon and evening | Walk, Talk, CarryChild, Play, OldWalk + Prop_Stick |
| Pasture, stubble | a Boy or OldMan; 3 to 8 Cow, a Calf now and then, 4 to 10 m apart, heads one way | Drove + Prop_Stick; CowGraze, CowStand, CowLie, CowWalk (1.40 m a round, times the size 0.87) |
| Church on Sunday, market | TownMan, TownWoman, FarmMan, FarmWoman, all ages | Talk, StandEasy, Trade, Walk, Greet; before a cross or the church door Pray, KneelPray |

A quiet village of 60 houses has some 15 to 25 people in sight, its fields within 1.5 km another 10 to 30 in season, most of them in three or four groups. At most 250 people in sight, the nearest
first; on small graphics cards 80, as far as 300 m. Seen from below 600 m only; each has his place by the place's own number, so that he is there again when one comes back, and changes with the hour, not before one's eyes. Dress by region: Polish, German, French, Eastern; `...Winter` from November to March.

## Near a front

The war's squares are 8 km wide; `rear.cpp` knows for each how near an enemy is who can come there (`Side::threat`). Finer only where a battle is laid out.

| Stage | Seen |
|---|---|
| more than 7 squares off | everything as above; no light after dark; groups at the inn and the shop (Talk) on the first days |
| 3 to 7 squares | half the hands in the fields; carts loaded in yards (LoadUp, CarryBundle), chests dug in (Dig); some set out in the evening. Refugees of other places rest by the wall (SitWait) and are given water |
| 1 or 2 squares, or a battle laid out within 25 km (guns heard) | fields empty; cattle in the yard or gone; a few men at doors looking (LookSky, StandEasy); old people stay |
| the same square, or a battle laid out here | nobody outdoors, no light, doors shut: they are in cellars, in the inner room, in the woods. Nothing shows them |
| aircraft low over it | RunShelter, Huddle, Shield; nobody left outside after half a minute |
| the square changed hands 6 hours to 2 days ago | women and old people in the yards, a loose cow, people before a burnt house (StandEasy, SitWait, OldStand); no children at play, nobody in the fields |
| later | potatoes and cattle again, since both must be got in; no market or church talk for a week. Men of military age are fewer |

- **Soldiers near:** nobody of them within 400 m of a company that fights or is in touch with the enemy, whatever the stage. From all others (staffs, hospitals, columns on the road) 60 m: else a village on a supply road
  would be empty for days. While a column passes, people step into their yards.
- **Refugees passing:** the people of the list step aside; the two are not mixed, else they stand in the carts.
- **A battle laid out from one hour to the next:** the list is empty at once; whoever is in sight walks to the nearest door (Walk) and only then fades.
- **When a square changed hands** is remembered only while the program runs. A loaded game begins with the quiet stage; no field in the save for this.

What the occupier did to people in villages belongs to the record (docs/economy.md, docs/depth.md), told there with its sources and not acted out here.

## Who builds what

- `ground`: a list of people near the camera from place, hour, weekday, season, weather and stage: name of the model, place, bearing, movement, prop, home, and a number of its own that stays the same, by which `units` fades.
  Made in the thread of `rear.cpp`, each hour and when the camera has moved a few kilometres.
  Each entry has: number, group number, model, movement, place, bearing, from and until in minutes; for whoever walks a second place with the two times he leaves and arrives. Those who belong together (the man, his plough and his horse;
  a mower and his binders; a child led by the hand) are one entry or carry the number of the first, so that they come and go together.
- `units`: draws them as it draws refugees; what the hands hold follows from the movement, the size from the pack, steps from the way made; fades by `until`, or when an entry goes.
- a-men: cow and calf, dog, geese and hens, plough, flail, rake, fork, sheaf, prayer and greeting are made (22 December). Dog: DogStand, DogTrot, DogLie. Goose and Hen have a skeleton of their own, `Bird`:
  BirdStand, BirdWalk (0.46 m a round, times the size), BirdPeck, BirdFlap; geese in a line of 6 to 12 with a child, hens by 4 to 8 in every yard.
- a-guns (made 22 December, not yet seen with people): `MarketStall_1` (cloth), `_2` (vegetables), `_3` (crockery on straw), the customers' side towards +x, behind the table `crew_seller` (Trade) and `crew_seller_2` (StandEasy);
  `PotatoHeap`, `SacksAndBaskets`; `VillageBench` with `seat_1` to `seat_3` (SitWait, SitSeat, SitWait), its back towards -x, against the wall. Every `seat_` place is at the height of the seat (0.47 m on the bench); whoever draws the figure takes off what its movement needs: SitWait 0.38 m, SitSeat nothing, Drive 0.75 m; `Harrow`, 1.4 m wide, hook at (0.8, 0, 0.15), `crew_1` 2 m behind it (Walk);
  `HayCart`, a ladder wagon half loaded, and `PeasantCart.1`, the same fully loaded.
