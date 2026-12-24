# The United Kingdom at war from September 1939: data/countries/GB/economy/ (country.py). Run: country_GB.py ROOT
# Money is kept in Reichsmark: 0.40 dollars; a pound of September 1939 is 4.03 dollars. Two purses: gold and dollars, which also pay Canada; and sterling, which half the world takes on credit.
import sys
from country import *

c = Country(sys.argv[1], 'GB', '1939-09-01')
OURS, DIG, ABS = 'ours', 'DIGEST', 'ABS84'
LT = 1.016                                                      # kilotonnes in a thousand long tons
M = [f'{1939 + (8 + i) // 12}-{(8 + i) % 12 + 1:02d}' for i in range(28)]        # to December 1941

D = [
('no4', 'Lee-Enfield', 'rifle', 'guns', '1900-01', 75, 24, 0, 0, 0, 0, 900000, 500000, OURS, ''),
('bren', 'Bren and Vickers', 'mg', 'guns', '1935-01', 420, 110, 0, 0, 0, 0, 12000, 22000, OURS, 'About 30,000 Brens had been made'),
('mortar3', '3 inch and 2 inch mortars', 'mortar', 'guns', '1935-01', 620, 225, 0, 0, 0, 0, 800, 3200, OURS, ''),
('pdr2', '2 pounder', 'at_gun', 'guns', '1937-01', 9500, 4200, 0, 0, 0, 0, 300, 650, OURS, 'held.guns.antitank: 950'),
('pdr25', '25 pounder and old 18 pounders', 'field_gun', 'guns', '1939-01', 16400, 10500, 0, 0, 0, 0, 370, 1100, OURS, 'held.guns.field: 1,470'),
('medium', 'Medium and heavy guns', 'heavy_howitzer', 'guns', '1917-01', 42000, 32000, 0, 0, 0, 0, 300, 400, OURS, ''),
('siege', 'Heavy and coast guns', 'siege_gun', 'guns', '1917-01', 90000, 65000, 0, 0, 0, 0, 50, 300, OURS, ''),
('bofors', '40 mm Bofors', 'flak_light', 'guns', '1938-01', 24000, 9000, 0, 0, 0, 0, 0, 253, 'COLLIER', '253 ready on 1 September 1939'),
('aa37', '3.7 inch gun', 'flak_heavy', 'guns', '1938-01', 45000, 36000, 0, 0, 0, 0, 0, 695, 'COLLIER', '695 ready, 425 of them modern'),
('mk6', 'Light Tank Mark VI', 'light_tank', 'tanks', '1936-01', 42000, 9000, 0, 60, 0, 0, 360, 640, 'POSTAN', '1,002'),
('cruiser', 'Cruiser tanks', 'medium_tank', 'tanks', '1938-01', 105000, 30000, 0, 200, 0, 300, 10, 69, 'POSTAN', '79; price ours, by weight'),
('matilda', 'Matilda and Valentine', 'support_tank', 'tanks', '1938-01', 140000, 40000, 0, 60, 0, 300, 10, 57, 'POSTAN', '67'),
('carrier', 'Bren carriers and armoured cars', 'carrier', 'tanks', '1936-01', 13000, 5500, 0, 40, 0, 0, 200, 2200, OURS, ''),
('quad', 'Gun tractors', 'tractor', 'trucks', '1938-01', 18000, 6500, 0, 250, 0, 0, 200, 2500, OURS, ''),
('bedford', 'Lorries and trucks', 'truck', 'trucks', '1930-01', 7000, 3600, 0, 140, 0, 0, 5000, 45000, OURS, 'The army took civil lorries as well'),
('hurricane', 'Hurricane and Spitfire', 'fighter', 'planes', '1938-01', 90000, 7800, 3000, 60, 0, 300, 300, 620, 'RICHARDS', '39 fighter squadrons at home; the reserve ours. Price as the Bf 109'),
('curtiss', 'Curtiss Mohawk and Tomahawk', 'fighter', 'planes', '1940-07', 110000, 7800, 3000, 60, 0, 0, 0, 0, OURS, 'Bought in the United States: not made here'),
('wellington', 'Wellington, Whitley and Hampden', 'bomber', 'planes', '1938-01', 330000, 24000, 13500, 260, 0, 200, 120, 330, OURS, 'Price ours, beside the He 111'),
('blenheim', 'Blenheim and Battle', 'bomber', 'planes', '1937-01', 170000, 13000, 7000, 150, 0, 0, 500, 620, OURS, ''),
('hudson', 'Hudson and other American bombers', 'bomber', 'planes', '1939-06', 260000, 18000, 10000, 180, 0, 0, 20, 50, OURS, 'Bought in the United States: not made here'),
('bombay', 'Transports', 'transport_plane', 'planes', '1930-01', 150000, 11000, 6000, 150, 0, 0, 0, 60, OURS, ''),
('trainer', 'Trainers, naval and other aircraft', 'other_plane', 'planes', '1935-01', 52000, 4500, 1800, 40, 0, 0, 900, 2200, OURS, 'Reconnaissance, coastal and naval aircraft among them'),
('tclass', 'Submarine', 'submarine', 'ships', '1930-01', 4200000, 2000000, 9000, 2500, 13, 0, 0, 58, 'OOB', 'Price ours'),
('escort', 'Warships and merchant ships', 'warship', 'ships', '1930-01', 13000000, 25000000, 30000, 6000, 13, 0, 0, 250, OURS, 'A destroyer\'s price, as in Germany; merchant ships and repairs in the same measure'),
('loco', 'Locomotive', 'locomotive', 'rail', '1930-01', 170000, 130000, 0, 0, 0, 0, 0, 0, 'borrowed', ''),
('wagon', 'Goods wagon', 'wagon', 'rail', '1930-01', 6000, 9500, 0, 0, 0, 0, 0, 0, 'borrowed', ''),
('civil', 'Goods for civilians', 'civil_goods', 'civil', '1930-01', 1000, 1100, 3, 0, 0, 0, 0, 0, 'borrowed', 'One piece is a thousand marks of goods'),
]
# Models that wait for the laboratories (data/research/history.tsv, src/research): nobody plans with them, and whoever leads the country can order them once they are ready.
LATER = [
('pdr6', '6 pounder', 'at_gun', 'guns', '1941-11', 15000, 6500, 0, 40, 0, 300, 0, 0, OURS, 'Waits for the laboratories (data/research/history.tsv). Price by weight, 1.1 t, between the 2 and the 25 pounder'),
('pdr17', '17 pounder', 'at_gun', 'guns', '1942-12', 30000, 17000, 0, 90, 0, 300, 0, 0, OURS, 'The same; 3 t'),
('churchill', 'Churchill', 'support_tank', 'tanks', '1941-08', 170000, 58000, 0, 80, 0, 300, 0, 0, OURS, 'The same; by weight, 39 t, from the Matilda'),
('crusader6', 'Crusader with the 6 pounder', 'medium_tank', 'tanks', '1942-05', 115000, 31000, 0, 200, 0, 300, 0, 0, OURS, 'The same; as the cruiser tanks'),
('cromwell', 'Cromwell', 'medium_tank', 'tanks', '1943-12', 140000, 44000, 0, 200, 0, 400, 0, 0, OURS, 'The same; 28 t'),
('firefly', 'Sherman with the 17 pounder', 'medium_tank', 'tanks', '1944-01', 150000, 46000, 0, 180, 0, 300, 0, 0, OURS, 'The same. The hull came from America; here it is built like any other'),
('typhoon', 'Typhoon', 'fighter', 'planes', '1941-09', 150000, 13000, 4800, 90, 0, 300, 0, 0, OURS, 'The same; as the Fw 190, heavier'),
('spit9', 'Spitfire IX', 'fighter', 'planes', '1942-07', 105000, 8400, 3300, 60, 0, 200, 0, 0, OURS, 'The same'),
('mosquito', 'Mosquito', 'bomber', 'planes', '1942-05', 230000, 9000, 4000, 160, 0, 200, 0, 0, OURS, 'The same; the airframe is wood'),
('lancaster', 'Lancaster', 'bomber', 'planes', '1942-03', 520000, 40000, 22000, 400, 0, 300, 0, 0, OURS, 'The same; by weight, 16.7 t empty'),
('meteor', 'Meteor', 'fighter', 'planes', '1944-07', 160000, 14000, 4300, 100, 0, 200, 0, 0, OURS, 'The same; as the Me 262'),
]
c.designs(D + LATER, 'Models that Britain can build or buy. Columns as in data/nation/designs.tsv. Prices in Reichsmark by likeness to German ones, all ours; stock and fielded: on 1 September 1939.')

def q(what, times=1.0): return c.monthly(what, M, times)
def blend(points):                                              # a line between [(month index, value)], for shares nobody gives
    out = []
    for i in range(len(M)):
        a = max((p for p in points if p[0] <= i), default=points[0]); b = min((p for p in points if p[0] >= i), default=points[-1])
        out.append(a[1] if a[0] == b[0] else a[1] + (b[1] - a[1]) * (i - a[0]) / (b[0] - a[0]))
    return out
tanks, light, cruiser = q('tanks'), blend([(0, .6), (6, .3), (10, .08), (18, .02), (27, .01)]), blend([(0, .2), (6, .35), (12, .3), (27, .38)])
fighters, bombers, planes = q('fighters_monthly'), q('bombers_monthly'), q('aircraft_monthly')
big = blend([(0, .35), (10, .4), (27, .6)])
made = {
'no4': q('rifles'), 'bren': q('machine_guns'), 'mortar3': blend([(0, 60), (10, 500), (27, 900)]), 'pdr2': q('anti_tank_and_tank_guns', .55),
'pdr25': [max(v, 15) for v in q('field_guns')], 'medium': [2 if m < '1940-01' else v + 1 for m, v in zip(M, c.monthly('medium_and_heavy_guns', [max(m, '1940-01') for m in M]))], 'siege': [2] * len(M),
'bofors': [40 if m < '1940-01' else v for m, v in zip(M, c.monthly('anti_aircraft_guns_light', [max(m, '1940-01') for m in M]))], 'aa37': q('anti_aircraft_guns_heavy'),
'mk6': [t * l for t, l in zip(tanks, light)], 'cruiser': [t * k for t, k in zip(tanks, cruiser)], 'matilda': [t * (1 - l - k) for t, l, k in zip(tanks, light, cruiser)], 'carrier': q('carriers_and_armoured_cars'),
'quad': blend([(0, 250), (12, 600), (27, 800)]), 'bedford': blend([(0, 8000), (4, 9500), (12, 11000), (27, 11500)]),
'hurricane': fighters, 'wellington': [b * s for b, s in zip(bombers, big)], 'blenheim': [b * (1 - s) for b, s in zip(bombers, big)], 'bombay': [3] * len(M),
'trainer': [max(0, p - f - b) for p, f, b in zip(planes, fighters, bombers)],
'tclass': blend([(0, .6), (12, 1.3), (27, 1.8)]), 'escort': blend([(0, 5), (10, 6.5), (27, 7)]), 'loco': [35] * len(M), 'wagon': [2200] * len(M),
}
# Ammunition in thousand tonnes a month: rounds by the Digest, weights ours (25 pounder 16 kg, 3.7 inch 20, medium 55, mortar 4.5), bombs by filled weight; a third more for small arms, the navy's shells and what is not counted.
def later(what, first): return [0 if m < first else v for m, v in zip(M, c.monthly(what, [max(m, first) for m in M]))]
kt = [round((f * 16 + a * 20 + (med or 25) * 55 + (mo or 40) * 4.5) / 1000 * 1.33 + (b or 1700) * .907 / 1000 * 1.0, 1) for f, a, med, mo, b in zip(q('shells_field'), q('shells_anti_aircraft_heavy'), later('shells_medium', '1940-01'), later('mortar_bombs', '1940-01'), later('aircraft_bombs', '1940-01'))]

own = {
'stock.coal': (14783, DIG, 'The first count, at the end of 1939: with users and dealers, without the households'), 'stock.ore': (1460, 'HANCOCK', '2.4 million long tons, at 60 per cent of iron'), 'stock.steel': (1016 * .75, 'HANCOCK', '1.0 million long tons of ingots, 3 September 1939'),
'stock.copper': (80, OURS, 'A quarter of a year; the law of 1937 let the Board of Trade lay in stores'), 'stock.aluminium': (15, OURS, ''), 'stock.rubber': (71.1, OURS, 'accounts_more.tsv: between two ends of a year (ABS84)'), 'stock.explosive': (30, OURS, ''),
'stock.avgas': (600, OURS, 'Of 6.8 Mt of oil in all (HANCOCK); how it divides is ours, here and in the next three'), 'stock.petrol': (1800, OURS, ''), 'stock.diesel': (900, OURS, ''), 'stock.fueloil': (3200, 'BROWN_RN', 'Half of it abroad'),
'stock.grain': (8000, OURS, 'Wheat in the ports and mills 1.43 Mt (HANCOCK) and the harvest just brought in, 6.4 of all grain'),
'shells.small': (45, OURS, 'Shells in store: not found'), 'shells.light': (60, OURS, ''), 'shells.heavy': (70, OURS, 'Much of it left from 1918'), 'shells.armour': (6, OURS, ''), 'shells.flak': (35, OURS, ''), 'shells.bombs': (55, OURS, ''),
'capacity.mines': (19900, DIG, '231.3 million long tons in 1939'), 'capacity.oremines': (365, ABS, '14.5 million long tons of ore in 1939, at some 30 per cent'), 'capacity.steelworks': (1180, DIG, '259 thousand long tons a week in September 1939, and a little more'),
'capacity.synthetic': (12, 'PAYTON', 'Billingham'), 'capacity.refinery': (38, 'PAYTON', 'Benzole and home crude: 0.55 to 0.67 Mt a year with Billingham. Crude from abroad comes in as products, by the routes'), 'capacity.buna': (.01, OURS, 'None'),
'capacity.smelters': (2.1, OURS, 'Fort William; the rest comes from Canada'), 'capacity.powder': (6.2, DIG, '65.5 thousand short tons of propellants and high explosives in 1939'),
'floor.ammo': (46, OURS, 'From what was made, as all floors here'), 'floor.guns': (12, OURS, ''), 'floor.tanks': (12, OURS, ''), 'floor.trucks': (74, OURS, ''), 'floor.planes': (100, OURS, ''), 'floor.ships': (76, OURS, ''), 'floor.rail': (21, OURS, ''), 'floor.civil': (470, OURS, ''),
'men.farm': (880, ABS, '0.95 million at work, June 1939; men and women by branch ours, here and below'), 'men.base': (1240, OURS, '0.87 million in mines (ABS84), ironworks, chemicals and power'), 'men.arms': (2300, OURS, '2.81 million worked metal in June 1939 (ABS84)'),
'men.build': (1290, ABS, ''), 'men.transport': (1150, ABS, ''), 'men.civil': (6300, OURS, 'What is left of 14.66 million men at work, without work or serving'), 'women.farm': (70, OURS, ''), 'women.base': (10, OURS, ''), 'women.arms': (480, OURS, ''), 'women.build': (20, OURS, ''),
'women.transport': (80, OURS, ''), 'women.civil': (4180, OURS, '5.09 million women at work or looking for it (ABS84)'),
'service.army': (897, DIG, '30 September 1939'), 'service.air': (193, DIG, ''), 'service.navy': (180, DIG, ''),
'export_steel': (75, ABS, '1.17 Mt in 1939, finished'), 'ore_per_steel': (540, OURS, 'Much scrap goes into the furnaces'), 'ore_flow': (640, OURS, ''), 'lean_ore': (650, OURS, 'Half the iron comes from lean home ore, for which the works are built'),
'mines_own_coal': (65, OURS, ''), 'coal_railway': (1200, OURS, ''), 'coal_power': (8100, OURS, 'Power, gas and industry'), 'coal_homes': (3900, OURS, ''), 'coal_export': (3000, DIG, '47 Mt in 1939, 27 in 1940; it ends with France'),
'copper_home': (6, OURS, 'Scrap'), 'copper_civil': (12, OURS, ''), 'rubber_civil': (6, OURS, ''), 'chemists': (250000, OURS, ''), 'chemists_more': (25000, OURS, ''), 'miners_per_mt': (39400, OURS, '773 thousand miners in coal'), 'steelmen_per_mt': (195000, OURS, ''),
'wagons': (634500, ABS, '1,269,000 at half the load of a German one'), 'locomotives': (19600, OURS, ''), 'loads_army': (120000, OURS, ''), 'transport_workers': (1230, ABS, ''), 'coal_by_rail': (560, 'borrowed', ''),
'upkeep_steel': (90, OURS, ''), 'new_men': (6000, OURS, ''), 'farm_workers': (950, ABS, ''), 'foreign_peace': (0, OURS, ''), 'trained_reserve': (380000, OURS, 'Territorials and reservists who are in no division of the field army'), 'recruits_in_training': (120000, OURS, ''),
'civil_workers': (10400, OURS, ''), 'civil_goods_1939': (230000, OURS, ''), 'grain_need': (1240, OURS, 'Bread and fodder: harvests and what came in, some 15 Mt a year'), 'harvest': (6370, ABS, '1939: wheat 1.67, all grain 6.4 Mt'),
'petrol_home_army': (14, OURS, ''), 'diesel_home_army': (3, OURS, ''), 'petrol_air_force': (8, OURS, ''), 'avgas_training': (16, OURS, '0.4 Mt for all flying in 1940 (PAYTON)'), 'fueloil_navy': (205, 'PAYTON', '2.6 Mt in 1940'), 'diesel_navy': (8, OURS, ''),
'petrol_civil': (270, 'PAYTON', '3.8 Mt on the roads in 1940'), 'diesel_civil': (120, OURS, ''), 'fueloil_civil': (80, OURS, ''),
'squadrons_fighters': (900, OURS, 'What stood on 1 September, and the plan'), 'squadrons_heavy_fighters': (0, OURS, ''), 'squadrons_bombers': (1050, OURS, ''), 'squadrons_dive_bombers': (0, OURS, ''), 'squadrons_transports': (60, OURS, ''), 'cohort_fit': (360, OURS, ''),
}
c.begin(own, [(['loads_industry', 'loads_food'], .55, 'size'), (['floor_grow_least'], .8, 'size')], 'The United Kingdom on 1 September 1939. Written by tools/nation/country_GB.py; keys as in data/nation/start.tsv. source: a key of ../sources.tsv; ours; borrowed: Germany\'s figure.')
L = 'low'
c.extra([
('at_war', 1, '', OURS, L, ''), ('buys_in_war', 1, '', OURS, L, ''), ('fit_until', 194112, '', OURS, L, 'How far out/economy --fit follows the lists'),
('exchange', 5065, 'MRM', 'FINPOL', 'high', '503 million pounds of gold and dollars on 31 August 1939'), ('exchange_kept', 600, 'MRM', OURS, L, '70 million pounds were left in spring 1941'), ('idle', 1200, 'thousand', ABS, 'high', 'August 1939'),
('export_free', 200, '', OURS, 'medium', 'Thousandths of the exports that bring dollars, Canadian ones among them'), ('export_dumped', 400, '', OURS, L, 'Whisky and cloth to America below cost, in the export drive of 1940'),
('abroad_metals', 50, 'MRM', OURS, L, ''), ('abroad_food', 260, 'MRM', OURS, L, 'Meat, butter, sugar, tea, fruit; grain by its route'), ('abroad_fibres', 170, 'MRM', OURS, L, 'Cotton, wool, timber'), ('abroad_rest', 90, 'MRM', OURS, L, 'All together some 740 a month: 885.5 million pounds in 1939 (ABS84)'),
('abroad_grows', 0, '', OURS, L, ''), ('free_metals', 400, '', OURS, L, ''), ('free_food', 340, '', OURS, L, 'Chosen so that the gold goes as it went: a thousand million Reichsmark left in December 1940'), ('free_fibres', 300, '', OURS, L, ''), ('free_rest', 350, '', OURS, L, ''), ('swap_dearer', 1150, '', OURS, L, 'From the sterling area in place of America, dearer or farther'),
*[(f'swap_{k}', v, '', OURS, L, '') for k, v in (('food', 700), ('fibres', 400), ('ore', 500), ('oil', 350), ('metals', 400), ('rubber', 900), ('rest', 300))],
])
c.names('How the books of the United Kingdom are written. rate: pounds for a Reichsmark, 4.03 dollars and 40 cents.', land='the United Kingdom', people='British men and women', books='the United Kingdom', money='pounds', bank='The Bank of England', boats='Submarines', builders='Builders', rate=0.0993, weak="Much in these books is borrowed from Germany's or estimated. What America lends from March 1941 on comes as history had it, whatever this war has become.")

R = [   # mines oremines steelworks synthetic refinery buna smelters powder floor
('south', 'London and the south', 17, 0, 0, 0, 300, 500, 0, 250, 364), ('midlands', 'The Midlands and Lincolnshire', 222, 787, 270, 0, 100, 500, 0, 150, 217), ('yorkshire', 'Yorkshire', 193, 18, 134, 0, 100, 0, 0, 100, 85), ('northwest', 'Lancashire and Cumberland', 70, 67, 30, 0, 250, 0, 0, 200, 144),
('northeast', 'The north-east coast', 197, 128, 218, 1000, 100, 0, 0, 100, 75), ('wales', 'Wales', 168, 0, 202, 0, 100, 0, 0, 100, 12), ('scotland', 'Scotland', 133, 0, 146, 0, 50, 0, 1000, 100, 103)]
c.regions(R, 'Where Britain works, in thousandths of the whole; coal, ore, steel and metalworking by accounts_more.tsv, the rest ours.')
c.routes([
('ore', 'Iron ore from Sweden, Narvik and North Africa', 'ore', 270, 18.2, 100, 'uk_norway', 'BGS', '3.2 Mt of iron in 1939, 2.8 in 1940, 1.4 in 1941'),
('steel', 'Steel from America', 'steel', 100, 150, 900, 'uk_atlantic', ABS, '1.6 Mt of ingots in 1939, 3.4 in 1940, 3.8 in 1941; here as finished steel'),
('petrol', 'Petrol', 'petrol', 300, 62, 600, 'uk_atlantic', DIG, '3.7 Mt in 1940, aviation spirit among it'), ('avgas', 'Aviation spirit', 'avgas', 50, 130, 700, 'uk_atlantic', 'PAYTON', '0.63 Mt in 1940'),
('heavy', 'Fuel oil', 'fueloil', 330, 30, 500, 'uk_atlantic', DIG, '4.7 Mt in 1940'), ('gasoil', 'Gas oil, kerosene and lubricants', 'diesel', 150, 46, 500, 'uk_atlantic', DIG, ''),
('copper', 'Copper from Canada, Chile and Rhodesia', 'copper', 34, 449, 400, 'uk_atlantic', ABS, '313 kt in 1939, 480 in 1940'), ('rubber', 'Rubber from Malaya', 'rubber', 12, 800, 0, 'uk_south', ABS, '70 kt in 1939, 203 in 1940'),
('aluminium', 'Aluminium from Canada', 'aluminium', 6, 1100, 800, 'uk_atlantic', OURS, 'Amounts not in the accounts'), ('grain', 'Grain from Canada and the Plate', 'grain', 740, 95, 550, 'uk_atlantic', ABS, '8.8 Mt in 1939, 9.1 in 1940, 7.0 in 1941'),
('hudsons', 'Aircraft from America', 'hudson', 100, 260000, 1000, 'uk_atlantic', DIG, 'Table 135: what reached the United Kingdom', '1940-01'), ('curtiss', 'Fighters from America', 'curtiss', 20, 110000, 1000, 'uk_atlantic', OURS, 'How many is ours', '1940-07'),
], 'What Britain buys abroad, thousand tonnes a month, weapons in pieces. price: Reichsmark a tonne or a piece. free: thousandths to be paid in dollars, gold or Canadian dollars. sea: the ships\' route in data/oob/sea_routes.tsv.')
def scale(i, *points): return [(f'route.{i}', m, v, '', s, '') for m, v, s in points]
c.curves([
('harvest', '1939-08', 1000, '', ABS, ''), ('harvest', '1940-08', 1200, '', ABS, '7.6 Mt: grassland under the plough'), ('harvest', '1941-08', 1380, '', OURS, ''),
('exports', '1939-09', 340, 'MRM', ABS, '439.5 million pounds in 1939, 411 in 1940, 365 in 1941'), ('exports', '1940-06', 360, 'MRM', ABS, ''), ('exports', '1941-06', 306, 'MRM', ABS, ''),
('invisibles', '1939-09', 300, 'MRM', OURS, 'Freight, interest and what the sterling area lends by not asking: its balances grew by 180 million pounds in 1940 (FINPOL)'), ('invisibles', '1941-01', 380, 'MRM', OURS, ''),
('invisibles_free', '1939-09', 20, 'MRM', OURS, ''), ('invisibles_free', '1941-02', 20, 'MRM', OURS, ''), ('invisibles_free', '1941-04', 330, 'MRM', OURS, 'Lend-Lease, 11 March 1941: 1,082 million dollars until December. It is America\'s act and stands here by its date, until there is a cause for it'),
('productivity', '1939-09', 900, '', OURS, 'New models and new works; fitted'), ('productivity', '1940-05', 1100, '', OURS, ''), ('productivity', '1941-06', 1150, '', OURS, ''),
*scale('steel', ('1939-09', 900, ABS), ('1940-05', 1500, ABS), ('1940-09', 3200, ABS), ('1941-06', 2400, ABS)), *scale('copper', ('1939-09', 800, ABS), ('1940-03', 1250, ABS), ('1941-06', 1120, ABS)),
*scale('rubber', ('1939-09', 700, ABS), ('1940-06', 1500, ABS), ('1941-06', 1200, ABS)), *scale('ore', ('1939-09', 1000, 'BGS'), ('1940-04', 950, 'BGS'), ('1940-08', 600, 'BGS'), ('1941-06', 430, 'BGS')),
*scale('grain', ('1939-09', 1000, ABS), ('1940-12', 1000, ABS), ('1941-06', 790, ABS)), *scale('hudsons', ('1940-01', 40, DIG), ('1940-05', 250, DIG), ('1940-08', 1700, DIG), ('1940-12', 1250, DIG), ('1941-11', 1200, DIG)),
*scale('aluminium', ('1939-09', 800, OURS), ('1941-01', 2200, OURS)), *scale('avgas', ('1939-09', 700, OURS), ('1941-01', 1500, OURS)),
])
T = [('infantry', 'Infantry division, regular', 13800, 0, 24, 'rifle=9200 mg=700 mortar=126 at_gun=48 field_gun=72 light_tank=28 carrier=140 truck=1360 tractor=140', 5, ''), ('territorial', 'Infantry division, Territorial Army', 13800, 0, 30, 'rifle=9200 mg=560 mortar=90 at_gun=40 field_gun=72 light_tank=14 carrier=96 truck=1300 tractor=140', 12, ''),
('second', 'Infantry division, second line', 12000, 0, 32, 'rifle=8200 mg=300 mortar=40 at_gun=10 field_gun=48 carrier=30 truck=800 tractor=80', 12, 'Raised in 1939, half taught and half armed'), ('armoured', 'Armoured division', 9500, 0, 32, 'rifle=4200 mg=500 at_gun=24 field_gun=24 light_tank=108 medium_tank=200 carrier=80 truck=1400 tractor=60', 1, ''),
('tankbrigade', 'Army tank brigade', 2300, 0, 28, 'rifle=800 mg=160 support_tank=130 light_tank=20 truck=290', 1, ''), ('garrison', 'Garrison or brigade', 4500, 0, 20, 'rifle=3200 mg=160 mortar=20 field_gun=24 truck=120', 2, ''), ('county', 'County division', 10000, 0, 16, 'rifle=8000 mg=300 truck=250', 0, ''),
('recon', 'Armoured reconnaissance brigade', 1500, 0, 24, 'rifle=600 mg=100 light_tank=56 carrier=60 truck=90', 0, '')]
WAYS = dict(turns={'territorial': 'armoured', 'infantry': 'armoured'}, armoured=('armoured', 'tankbrigade'), infantry=('infantry', 'territorial'))
c.types(T, 'Kinds of division: men and guns from data/oob/division_types.tsv, small arms ours. start: how many on 1 September 1939 (data/oob/units.tsv).', **WAYS)
c.pipeline([('powder', '1940-03', .8, 'kt', OURS, L, 'The new Royal Ordnance Factories'), ('powder', '1940-09', 1.2, 'kt', OURS, L, ''), ('powder', '1941-03', 2, 'kt', OURS, L, '')], 'Works on the way in September 1939: the factories of rearmament, dates and sizes ours.')
births = {1893: 1041, 1894: 1015, 1895: 1048, 1896: 1044, 1897: 1050, 1898: 1054, 1899: 1059, 1900: 1059, 1901: 1062, 1902: 1072, 1903: 1082, 1904: 1077, 1905: 1061, 1906: 1066, 1907: 1047, 1908: 1072, 1909: 1043, 1910: 1021, 1911: 1003, 1912: 995, 1913: 1002, 1914: 1003, 1915: 929, 1916: 895, 1917: 765, 1918: 761, 1919: 799, 1920: 1094, 1921: 972, 1922: 896, 1923: 870, 1924: 838, 1925: 815}
def serving(y): return int(births[y] * 1000 * (.17 if 1912 <= y <= 1919 else .05 if 1905 <= y < 1912 else .01 if y < 1905 else 0))
c.cohorts(births, serving, 'Births by year in Great Britain, from memory of the national statistics and to be checked; serving: ours, so that the sum is about the 1.3 million of September 1939.')
dials = {'front.east': 200, 'front.west': 50, 'front.north': 100, 'front.south': 500, 'front.home': 150, 'fuel.fueloil.navy': 720, 'fuel.fueloil.civil': 280, 'callup.army': 70000, 'callup.air': 14000, 'callup.navy': 11000, 'youngest': 1919, 'oldest': 1906, 'protect': 800, 'freeexport': 200,
    'shells.small': 160, 'shells.light': 300, 'shells.heavy': 130, 'shells.armour': 40, 'shells.flak': 220, 'shells.bombs': 150, 'abroad.food': 360, 'abroad.fibres': 190, 'abroad.ore': 10, 'abroad.oil': 80, 'abroad.metals': 130, 'abroad.rubber': 20, 'abroad.rest': 90, 'abroad.arms': 120,
    'invest.mines': 20, 'invest.oremines': 60, 'invest.steelworks': 40, 'invest.synthetic': 0, 'invest.refinery': 10, 'invest.buna': 0, 'invest.smelters': 20, 'invest.powder': 150, 'invest.floor': 700}
first = {'steel.ammo': 90, 'steel.guns': 20, 'steel.tanks': 20, 'steel.trucks': 90, 'steel.planes': 25, 'steel.ships': 190, 'steel.rail': 50, 'steel.civil': 300, 'steel.building': 140, 'steel.export': 75, 'floor.ammo': 60, 'floor.guns': 15, 'floor.tanks': 15, 'floor.trucks': 90, 'floor.planes': 130, 'floor.ships': 95, 'floor.rail': 26, 'floor.civil': 569, 'comb': 30000}
c.choices(dials, made, M, first, [(f'{m}-01', k, v, '', OURS, '') for m, k, v in (('1940-06', 'callup.army', 90000), ('1940-06', 'callup.air', 28000), ('1941-02', 'callup.army', 45000), ('1941-06', 'youngest', 1922), ('1940-06', 'oldest', 1903), ('1940-07', 'shells.bombs', 200), ('1941-01', 'shells.bombs', 330), ('1941-01', 'shells.flak', 170))])
c.events([('1940-05-10', 'need.home.dead', 300, '', OURS, ''), ('1940-05-10', 'need.home.hurt', 500, '', OURS, '')])
h = [('steel', '1939-09', '1939-12', 1125 * LT, 'kt', DIG), ('steel', '1940-01', '1940-12', 12975 / 12 * LT, 'kt', DIG), ('steel', '1941-01', '1941-12', 12312 / 12 * LT, 'kt', DIG), ('made.coal', '1940-01', '1940-12', 224299 / 12 * LT, 'kt', DIG), ('made.coal', '1941-01', '1941-12', 206344 / 12 * LT, 'kt', DIG),
    ('stock.grain', '1939-12', '1939-12', 5600, 'kt', OURS), ('exchange', '1940-12', '1940-12', 1000, 'MRM', 'FINPOL'), ('exchange', '1941-03', '1941-03', 705, 'MRM', 'FINPOL'), ('service.army', '1939-12', '1939-12', 1.128, 'million', DIG)]
for i, m in enumerate(M):
    h += [('ammo', m, m, kt[i], 'kt', DIG, 'By our weights of a round'), ('tanks', m, m, tanks[i], 'pieces', DIG), ('aircraft', m, m, planes[i], 'pieces', 'POSTAN')]
c.history(h, 'What history made, a month.')
c.record({'United Kingdom', 'Britain', 'GB', ''})
print(f'GB: {c.borrowed} rows of start.tsv borrowed; shells', kt[::3])
