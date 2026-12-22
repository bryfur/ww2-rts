# People at work in the villages

What people in the country do, where and when, so that it can be built in one go. Written by a-men (models and movements) for `ground` (who stands where) and `units` (who draws them); a proposal
until `ground` has agreed. **Nobody here is a target, a number or a lever.** They have no counter and no name, no total is shown or kept, no order, goal or sum depends on them, and no fire of the
game hits them. Where a fight comes, they have gone before it begins.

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

## The day and the week

- Out at sunrise, back at sunset. Milking at first light and at dusk; at noon an hour in the shade or at home. Rain: yards and barns, nobody in the field.
- **Sunday:** no field work. An hour before and after mass people in town dress on the way to the church and before its door; talk, children play. Protestant and Orthodox villages the same.
- **Saturday:** Jewish shops and stalls are shut, people walk to the synagogue in the morning, where the map has one; elsewhere washing and sweeping.
- **Market** in small towns, one day a week by the place's own number (never Sunday; not Saturday where there is a synagogue), eight to one o'clock: 10 to 25 carts, stalls, 40 to 80 people of town and country.
- School from September on: children in the morning at the school, in the afternoon with geese and cows, and in the potatoes.

## Who stands where (all names are in the pack; a prop is drawn in the same pose)

| Place | People | Movement |
|---|---|---|
| Field `u` 0.64-0.86 (potatoes), mid September on | 4 to 10 in a row across the field, 1.5 m apart: FarmWoman, Boy, Girl, one FarmMan with Hoe | Gather + Prop_Basket, Hoe + Prop_Hoe |
| Field `u` below 0.44, just ploughed | one FarmMan walking along the furrows | Sow + Prop_Basket |
| Stubble to be ploughed | one FarmMan behind plough and horse | **missing**, see below |
| Meadow (June), headland | 2 to 4 FarmMan in echelon, 3 m apart | Scythe + Prop_Scythe |
| Well | one woman, now and then one waiting 1.5 m off | DrawWater, StandEasy.1 |
| Yard, before Stable and Barn | one or two | MilkCow, Sweep + Prop_Broom, LoadUp at a cart, OldStand + Prop_Stick on the bench side |
| Village street | 2 to 6, more at noon and evening | Walk, Talk, CarryChild, Play, OldWalk + Prop_Stick |
| Pasture, stubble | a Boy or OldMan, cattle | Drove + Prop_Stick |
| Church on Sunday, market | TownMan, TownWoman, FarmMan, FarmWoman, all ages | Talk, StandEasy, Trade, Walk |

A quiet village of 60 houses has some 15 to 25 people in sight, its fields within 1.5 km another 10 to 30 in season, most of them in three or four groups. Seen from below 600 m only; each has his place by
the place's own number, so that he is there again when one comes back, and changes with the hour, not before one's eyes. Dress by region: Polish, German, French, Eastern; `...Winter` from November to March.

## Near a front (distance to the nearest enemy who can come here, and what was heard)

| Stage | Seen |
|---|---|
| over 60 km | everything as above; no light after dark; groups at the inn and the shop (Talk) on the first days |
| 60 to 25 km | half the hands in the fields; carts loaded in yards (LoadUp, CarryBundle), chests dug in (Dig); some set out in the evening. Refugees of other places rest by the wall: SitWait, and are given water |
| 25 to 8 km, or guns heard | fields empty; cattle in the yard or gone; a few men at doors looking (LookSky, StandEasy); old people stay |
| under 8 km, or a battle laid out here | nobody outdoors, no light, doors shut: they are in cellars, in the inner room, in the woods. Nothing shows them |
| aircraft low over it | RunShelter, Huddle, Shield; nobody left outside after half a minute |
| the front has passed, 6 hours to 2 days | women and old people in the yards, a loose cow, people before a burnt house (StandEasy, SitWait, OldStand); no children at play, nobody in the fields |
| later | potatoes and cattle again, since both must be got in; no market or church talk for a week. Men of military age are fewer |

What the occupier did to people in villages belongs to the record (docs/economy.md, docs/depth.md), told there with its sources and not acted out here.

## Who builds what

- `ground`: a list of people near the camera from place, hour, weekday, season, weather and stage: like `Game::things`, name, place, bearing, movement, prop, home. Stage from the squares of the war; read once an hour, in the thread of `rear.cpp`; nothing in the war looks at it.
- `units`: draws them as it draws refugees; size of the model, step by size, fades when the hour changes.
- a-men: **cow, calf and geese with walking and grazing; plough and harrow behind the farm horse with the man who leads them; rake and flail, binding sheaves, threshing, lifting potatoes with the fork, praying and greeting with the hat.** None of these exists yet.
- a-build or a-guns: market stalls, a bench, sacks and baskets, a heap of potatoes.
