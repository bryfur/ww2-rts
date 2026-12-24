# Italy in peace, from 1 January 1936 and from 1 September 1939: data/countries/IT/economy/ (country.py). Run: country_IT.py ROOT. Both starts come out of the same lists. The wars in Ethiopia and Spain
# are far from its works and do not end its peace, but they eat its stores (rows away.* and spain_*); the war with Britain or France does.
# Money: a Reichsmark is 0.40 dollars; the lira 12.4 to the dollar on 1 January 1936, 19 from October 1936 on (Policy::money): BMS41, IT_CATALANO.
from country import *
import sys

ROOT = sys.argv[1]
OURS, L, IST, WW, MAS, ASI = 'ours', 'low', 'IT_ISTAT55', 'IT_WW2W', 'IT_MASCIA', 'IT_ASI41'
M = months('1936-01', 72)                                       # to December 1941
AT = M.index('1939-09')

D = [  # id, name, kind, shop, from, price, steel, aluminium, rubber, build, learn, (stock, fielded) of 1936, of 1939, source, note
('carcano', 'Carcano 91 and 38', 'rifle', 'guns', '1930-01', 75, 22, 0, 0, 0, 0, (900000, 700000), (1100000, 700000), OURS, ''),
('breda30', 'Breda 30 and Fiat 35', 'mg', 'guns', '1930-01', 520, 100, 0, 0, 0, 0, (8000, 22000), (14000, 30000), OURS, ''),
('brixia', '45 and 81 mm mortars', 'mortar', 'guns', '1935-01', 600, 160, 0, 0, 0, 0, (400, 1200), (1500, 6500), OURS, ''),
('g65', '65/17 gun', 'infantry_gun', 'guns', '1913-01', 6000, 2300, 0, 0, 0, 0, (200, 550), (150, 600), OURS, ''),
('g47', '47/32 gun', 'at_gun', 'guns', '1935-06', 6800, 2300, 0, 0, 0, 40, (0, 0), (50, 723), 'IT_GUNS_S', '773 in September 1939'),
('g75', '75 and 100 mm guns', 'field_gun', 'guns', '1906-01', 22000, 11000, 0, 0, 0, 0, (3400, 2600), (3400, 2650), OURS, 'Field and mountain guns, most of them older than the war of 1915; accounts_more.tsv: held.guns.field'),
('g149', '105, 149 and 210 mm guns', 'heavy_howitzer', 'guns', '1914-01', 75000, 42000, 0, 0, 0, 0, (2100, 900), (2040, 1000), OURS, 'accounts_more.tsv: held.guns.heavy'),
('siege', 'Railway and coast guns', 'siege_gun', 'guns', '1914-01', 150000, 90000, 0, 0, 0, 0, (150, 150), (150, 150), OURS, ''),
('breda20', '20/65 gun', 'flak_light', 'guns', '1935-06', 15000, 2800, 0, 0, 0, 100, (0, 60), (200, 1000), OURS, ''),
('aa75', '75/46 gun', 'flak_heavy', 'guns', '1934-01', 42000, 26000, 0, 0, 0, 0, (0, 900), (0, 1020), 'IT_FENIZIO', '255 batteries in 1939, nearly all with guns of the last war'),
('aa90', '90/53 gun', 'flak_heavy', 'guns', '1940-06', 60000, 34000, 0, 0, 0, 200, (0, 0), (0, 0), OURS, ''),
('l3', 'L3 tankette', 'light_tank', 'tanks', '1933-06', 21000, 3600, 0, 20, 0, 0, (450, 600), (600, 800), 'OOB', '1,050 in 1936, 1,400 in 1939 (IT_FENIZIO)'),
('m11', 'M 11/39', 'medium_tank', 'tanks', '1939-05', 105000, 13500, 0, 60, 0, 30, (0, 0), (0, 0), 'IT_FENIZIO', 'The 70 medium tanks of September 1939 were these and old ones; here they come out of the works of that summer'),
('m13', 'M 13/40', 'medium_tank', 'tanks', '1940-07', 125000, 17000, 0, 70, 0, 80, (0, 0), (0, 0), WW, ''),
('sem75', 'Semovente 75/18', 'assault_gun', 'tanks', '1941-10', 130000, 17500, 0, 70, 0, 150, (0, 0), (0, 0), OURS, ''),
('ab41', 'Armoured cars', 'carrier', 'tanks', '1935-01', 34000, 7500, 0, 250, 0, 0, (20, 60), (20, 80), OURS, ''),
('pavesi', 'Pavesi and other gun tractors', 'tractor', 'trucks', '1930-01', 22000, 7000, 0, 260, 0, 0, (200, 1500), (400, 2600), OURS, ''),
('spa38', 'Lorries', 'truck', 'trucks', '1930-01', 8000, 3900, 0, 150, 0, 0, (2000, 14000), (3000, 24000), OURS, 'Every lorry of the country is made here; the army of 1936 had most of its own in Africa'),
('cr32', 'CR.32', 'fighter', 'planes', '1934-01', 62000, 4600, 1100, 40, 0, 0, (40, 330), (150, 300), OURS, 'Of 1,700 aircraft with the units in 1936 (OOB) and 2,270 of war types in 1939 (accounts_more.tsv)'),
('cr42', 'CR.42', 'fighter', 'planes', '1939-02', 76000, 5200, 1400, 45, 0, 80, (0, 0), (20, 110), OURS, ''),
('c200', 'C.200 and G.50', 'fighter', 'planes', '1938-10', 100000, 6200, 2100, 50, 0, 100, (0, 0), (10, 40), OURS, ''),
('c202', 'C.202', 'fighter', 'planes', '1941-07', 140000, 6800, 2400, 55, 0, 250, (0, 0), (0, 0), OURS, 'Its engine is German, or made after it'),
('sm81', 'SM.81 and older bombers', 'bomber', 'planes', '1935-01', 210000, 11000, 2600, 130, 0, 0, (30, 480), (60, 330), OURS, ''),
('sm79', 'SM.79', 'bomber', 'planes', '1936-10', 235000, 12000, 2600, 130, 0, 150, (0, 0), (50, 390), OURS, ''),
('br20', 'BR.20 and Z.1007', 'bomber', 'planes', '1936-12', 270000, 13500, 5500, 140, 0, 200, (0, 0), (30, 220), OURS, ''),
('p108', 'P.108', 'bomber', 'planes', '1941-06', 700000, 34000, 15000, 350, 0, 100, (0, 0), (0, 0), OURS, 'Four engines; nobody plans with it'),
('ba65', 'Ba.65 and Ca.310', 'dive_bomber', 'planes', '1936-01', 120000, 7000, 2300, 60, 0, 0, (0, 60), (20, 130), OURS, ''),
('ju87it', 'Ju 87', 'dive_bomber', 'planes', '1940-08', 105000, 8600, 3600, 70, 0, 0, (0, 0), (0, 0), 'memory', 'Bought in Germany: 100 in August 1940'),
('sm82', 'Transports', 'transport_plane', 'planes', '1935-01', 190000, 10000, 2600, 120, 0, 0, (0, 60), (0, 110), OURS, ''),
('ro37', 'Ro.37, seaplanes and trainers', 'other_plane', 'planes', '1934-01', 48000, 3600, 800, 35, 0, 0, (100, 1100), (200, 1700), OURS, ''),
('sommergibile', 'Submarine', 'submarine', 'ships', '1930-01', 4200000, 1700000, 8000, 2000, 13, 0, (0, 55), (0, 103), 'OOB', 'Price ours'),
('caccia', 'Warships and merchant ships', 'warship', 'ships', '1930-01', 13000000, 25000000, 30000, 6000, 13, 0, (0, 62), (0, 85), 'OOB', 'A destroyer\'s price, as in Germany; the battleships that are built or rebuilt in the same measure'),
('loco', 'Locomotive', 'locomotive', 'rail', '1930-01', 190000, 110000, 0, 0, 0, 0, (0, 0), (0, 0), 'borrowed', ''),
('wagon', 'Goods wagon', 'wagon', 'rail', '1930-01', 7000, 9500, 0, 0, 0, 0, (0, 0), (0, 0), 'borrowed', ''),
# Models that no plan of these books has; he can order them once they are developed (data/research).
('sem34', 'Semovente 75/34', 'tank_hunter', 'tanks', '1943-04', 150000, 19000, 0, 70, 0, 150, (0, 0), (0, 0), OURS, ''),
('civil', 'Goods for civilians', 'civil_goods', 'civil', '1930-01', 1000, 1100, 3, 0, 0, 0, (0, 0), (0, 0), 'borrowed', 'One piece is a thousand marks of goods'),
]
def models(start): return [(*d[:11], *(d[11] if start == '1936-01-01' else d[12]), d[13], d[14]) for d in D]

def y(a, b, c, d, e, f): return spread({1936: a, 1937: b, 1938: c, 1939: d, 1940: e, 1941: f}, M)
def since(line, first, until='9999'):
    out = list(line)
    for year in sorted({m[:4] for m in M}):
        at = [i for i, m in enumerate(M) if m[:4] == year]
        keep = [i for i in at if first <= M[i] <= until]
        if keep and len(keep) < len(at):
            t = sum(out[i] for i in at) / max(1e-9, sum(out[i] for i in keep))
            for i in at: out[i] = out[i] * t if i in keep else 0
        elif not keep:
            for i in at: out[i] = 0
    return out
made = {
'carcano': y(150000, 80000, 60000, 110000, 190000, 240000), 'breda30': y(9000, 5000, 4000, 7000, 12000, 15500), 'brixia': y(1300, 1300, 1600, 2300, 4200, 5400),
'g65': [0] * 72, 'g47': since(y(20, 170, 300, 380, 640, 900), '1936-09'), 'g75': y(90, 110, 220, 190, 270, 400), 'g149': y(20, 25, 60, 60, 110, 190), 'siege': y(6, 6, 6, 6, 6, 6), 'breda20': y(120, 240, 420, 760, 1500, 2400), 'aa75': y(60, 90, 170, 150, 120, 60), 'aa90': since(y(0, 0, 0, 0, 40, 250), '1940-07'),
'l3': since(y(300, 200, 150, 90, 60, 0), '1936-01', '1940-06'), 'm11': since(y(0, 0, 0, 70, 30, 0), '1939-05', '1940-04'), 'm13': since(y(0, 0, 0, 0, 250, 535), '1940-07'), 'sem75': since(y(0, 0, 0, 0, 0, 60), '1941-10'), 'ab41': y(30, 60, 110, 130, 110, 250),
'pavesi': y(600, 500, 500, 700, 1300, 1900), 'spa38': y(16948, 16342, 11777, 13301, 25604, 27777),
'cr32': since(y(400, 480, 260, 60, 0, 0), '1936-01', '1939-08'), 'cr42': since(y(0, 0, 0, 230, 620, 640), '1939-02'), 'c200': since(y(0, 0, 20, 180, 535, 520), '1938-10'), 'c202': since(y(0, 0, 0, 0, 0, 179), '1941-07'),
'sm81': since(y(280, 190, 30, 0, 0, 0), '1936-01', '1938-05'), 'sm79': since(y(35, 270, 330, 330, 395, 430), '1936-10'), 'br20': since(y(5, 110, 150, 180, 245, 300), '1936-12'), 'ba65': y(50, 120, 90, 70, 0, 0), 'sm82': y(20, 20, 25, 45, 90, 102), 'ro37': y(680, 710, 792, 805, 1058, 1065),
'sommergibile': y(14, 15, 14, 9, 11, 10), 'caccia': y(20, 24, 22, 26, 22, 14), 'loco': y(20, 30, 60, 70, 60, 40), 'wagon': y(1500, 1800, 2200, 2400, 2600, 2000),
}
kt = spread({1936: 40, 1937: 26, 1938: 24, 1939: 32, 1940: 62, 1941: 84}, M)                  # shells, bombs and cartridges: nobody counts them for us; ours, by the 230 million lire of shells made in 1938 (IT_CENS37)
TANKS, PLANES, GUNS = ('l3', 'm11', 'm13', 'sem75'), ('cr32', 'cr42', 'c200', 'c202', 'sm81', 'sm79', 'br20', 'ba65', 'sm82', 'ro37'), ('g47', 'g75', 'g149', 'siege', 'aa75', 'aa90')

S = {
'stock.coal': (2900, 2100, 'IT_RISTUCCIA', 'What the railways had in store; in the war it never held more than a month'), 'stock.ore': (260, 650, OURS, 'Iron in ore and in scrap'), 'stock.steel': (150, 160, OURS, ''), 'stock.copper': (30, 26, OURS, ''), 'stock.aluminium': (2.5, 5, OURS, ''), 'stock.rubber': (5, 6, OURS, ''), 'stock.explosive': (6, 9, OURS, ''),
'stock.avgas': (22, 48, OURS, 'How the oil in store divides is ours: 750 kt in 1936 (IT_RISTUCCIA), 1,700 in 1939, nearly all of it the navy\'s'), 'stock.petrol': (120, 150, OURS, ''), 'stock.diesel': (110, 140, OURS, ''), 'stock.fueloil': (500, 1360, OURS, ''), 'stock.grain': (6700, 12000, OURS, 'All grain on the farms and in the mills'),
'shells.small': (26, 22, OURS, 'Shells: not found. A month of battle in June 1940 (IT_FENIZIO)'), 'shells.light': (62, 55, OURS, ''), 'shells.heavy': (70, 66, OURS, ''), 'shells.armour': (.4, 2, OURS, ''), 'shells.flak': (5, 9, OURS, ''), 'shells.bombs': (14, 14, OURS, ''),
'capacity.mines': (118, 290, IST, 'Istria, Sardinia and lignite: 1,576 kt in 1936, 3,124 in 1939, 4,440 in 1941'), 'capacity.oremines': (36, 42, 'BGS', 'Iron in the ore dug: 436 kt in 1936, 614 in 1940'), 'capacity.steelworks': (178, 197, 'IT_CASTRONOVO', '2,500 kt a year in 1939 by the word of the makers; what they reached is less, for want of scrap and power'),
'capacity.synthetic': (.5, 1.2, OURS, 'Spirit and methane'), 'capacity.refinery': (5, 13, MAS, 'Own wells and the Albanian ones. What is refined of crude from abroad comes in as products, by the routes'), 'capacity.buna': (.01, .01, OURS, 'None yet'), 'capacity.smelters': (1.35, 3.1, IST, '15.9 kt in 1936, 34.2 in 1939, 48.2 in 1941'), 'capacity.powder': (1.5, 1.9, OURS, ''),
'floor.ammo': (12, 16, OURS, 'From what was made, as all floors here'), 'floor.guns': (4, 7, OURS, ''), 'floor.tanks': (1, 2.5, OURS, ''), 'floor.trucks': (13, 19, OURS, 'Every lorry of the country, not the army\'s alone'), 'floor.planes': (13, 30, OURS, ''), 'floor.ships': (26, 31, OURS, ''), 'floor.rail': (2.5, 3, OURS, ''), 'floor.civil': (98, 110, OURS, ''),
'men.farm': (6300, 6000, ASI, '8.76 million on farms at the census of 1936; men and women by branch ours, here and below'), 'men.base': (370, 430, ASI, '128 thousand in mines, 73 in ironworks, chemicals and power'), 'men.arms': (790, 850, ASI, '981 thousand in metal with the ironworks and the smiths'), 'men.build': (930, 900, ASI, ''), 'men.transport': (660, 670, ASI, ''), 'men.civil': (3700, 3900, OURS, 'What is left of 18.3 million with an occupation'),
'women.farm': (2450, 2500, ASI, '5.25 million women with an occupation'), 'women.base': (30, 35, OURS, ''), 'women.arms': (90, 120, OURS, ''), 'women.build': (9, 9, OURS, ''), 'women.transport': (42, 45, OURS, ''), 'women.civil': (2626, 2700, OURS, ''),
'service.army': (520, 520, OURS, 'The class with the colours, the career soldiers, the Blackshirts and the colonial troops; who was called back besides for Ethiopia is in the rows recall: a million together in 1936 (OOB)'), 'service.air': (26, 54, 'LON_ARMS40', ''), 'service.navy': (59.8, 85.6, 'IT_RAMOINO', ''),
'rm_per_worker': (195, 205, OURS, 'Small series, old machines, many hands'), 'copper_home': (2.2, 2.2, OURS, 'Scrap; hardly any is dug'), 'copper_civil': (6.4, 6, OURS, ''), 'rubber_civil': (1.4, 1.5, OURS, ''),
'lean_ore': (1000, 1000, OURS, 'Most steel is made of scrap in electric furnaces'), 'ore_per_steel': (500, 500, OURS, 'Iron in ore and scrap bought or dug, over steel made; the rest is scrap of the country\'s own'), 'ore_flow': (0, 0, OURS, ''), 'ore_days': (60, 60, OURS, ''), 'rolled': (760, 760, OURS, ''), 'export_steel': (3, 3, OURS, '71 kt in 1937'),
'coal_railway': (230, 240, OURS, ''), 'coal_power': (520, 640, OURS, 'Gas, industry and what power does not come from water'), 'coal_homes': (90, 95, OURS, ''), 'coal_export': (1, 1, OURS, ''), 'coal_per_steel': (900, 900, OURS, ''), 'mines_own_coal': (40, 40, OURS, ''),
'miners_per_mt': (300000, 240000, OURS, 'Thin seams: 128 thousand in all mines'), 'steelmen_per_mt': (420000, 400000, OURS, '73 thousand in 1938'), 'chemists': (260000, 280000, OURS, ''), 'chemists_more': (15000, 15000, OURS, ''),
'refinery_avgas': (60, 60, OURS, ''), 'refinery_petrol': (240, 240, MAS, ''), 'refinery_diesel': (230, 230, OURS, ''), 'refinery_fueloil': (380, 380, OURS, ''),
'wagons': (132100, 132770, 'IT_ASI37', 'State railways'), 'locomotives': (6220, 6430, ASI, 'With railcars'), 'wagon_turn': (6200, 6200, OURS, ''), 'loads_per_locomotive': (3700, 3700, OURS, ''), 'loads_army': (22000, 26000, OURS, ''), 'loads_industry': (270000, 290000, OURS, ''), 'loads_food': (190000, 195000, OURS, ''), 'coal_by_rail': (700, 700, OURS, ''),
'transport_workers': (702, 715, ASI, ''), 'farm_workers': (8756, 8756, ASI, ''), 'civil_workers': (6330, 6600, OURS, ''), 'civil_goods_1939': (62000, 66000, OURS, ''), 'steel_per_builder': (45, 50, OURS, ''), 'upkeep_steel': (15, 17, OURS, ''), 'new_men': (3000, 3000, OURS, ''), 'trained_reserve': (60000, 60000, OURS, ''), 'recruits_in_training': (0, 0, OURS, ''), 'cohort_fit': (430, 430, OURS, ''),
'floor_grow_least': (1500, 1500, OURS, ''), 'grain_need': (1010, 1035, OURS, 'Bread, seed and fodder: harvests and what came in, some 12.3 Mt a year'), 'grain_head': (24, 24, OURS, ''), 'harvest': (11000, 11000, IST, '10,995 kt of all grain in 1935'), 'nitrogen_to_powder': (40, 40, OURS, ''), 'farm_diesel_least': (200, 200, OURS, ''), 'farm_diesel_loss': (120, 120, OURS, ''),
'petrol_home_army': (4, 4, OURS, ''), 'diesel_home_army': (2, 2, OURS, ''), 'petrol_air_force': (1.5, 1.5, OURS, ''), 'avgas_training': (3, 4.6, MAS, '156 kt a year were reckoned with for a war'), 'fueloil_navy': (44, 46, OURS, 'In the war 60 and more (IT_RMARINA)'), 'diesel_navy': (3, 4, OURS, ''), 'petrol_civil': (28, 34, MAS, ''), 'diesel_civil': (48, 58, OURS, ''), 'fueloil_civil': (78, 105, OURS, ''),
'squadrons_fighters': (560, 900, OURS, ''), 'squadrons_heavy_fighters': (0, 0, OURS, ''), 'squadrons_bombers': (760, 1100, OURS, ''), 'squadrons_dive_bombers': (90, 170, OURS, ''), 'squadrons_transports': (80, 130, OURS, ''),
'idle': (640, 520, OURS, 'The count stopped in 1935'), 'reserve': (900, 700, OURS, 'Soldiers of the war of 1915 who are not yet too old'), 'reserve_served': (3200, 4230, OURS, 'accounts_more.tsv: reserve.trained, and those of them who are called back on the first day'), 'officers': (38000, 46000, OURS, ''), 'reserve_officers': (90000, 110000, OURS, ''), 'cadets': (1800, 2400, OURS, ''), 'officers_other': (120, 160, OURS, ''), 'officers_lost': (90, 110, OURS, ''),
'class_serving': (210, 200, 'IT_ILARI', 'The class of 1914; 282 thousand of that of 1915 could be called, 212 of that of 1919'), 'class_age': (9, 11, OURS, ''), 'peace_strength': (620, 640, 'OOB', 'The mean of its divisions'), 'ration_at': (1050, 1050, OURS, ''),
'export_free': (430, 330, OURS, 'What did not go to the empire or to lands of clearing (IT_ASI37)'), 'export_dumped': (700, 700, OURS, ''), 'free_metals': (650, 600, OURS, ''), 'free_food': (350, 300, OURS, ''), 'free_fibres': (650, 600, OURS, 'Cotton and wool'), 'free_rest': (450, 400, OURS, ''), 'swap_dearer': (1200, 1200, OURS, ''),
**{f'swap_{k}': (v, v, OURS, '') for k, v in (('food', 600), ('fibres', 300), ('ore', 400), ('oil', 250), ('metals', 300), ('rubber', 0), ('rest', 700))},
'exchange': (674, 423, 'BMS41', '269.7 million dollars of gold at the end of 1935, some 169 in September 1939'), 'exchange_kept': (330, 260, OURS, 'What the Bank of Italy will not touch'), 'abroad_metals': (14, 14, OURS, 'Tin, nickel, manganese'), 'abroad_food': (13, 12, OURS, ''), 'abroad_fibres': (26, 28, OURS, 'Cotton 148 kt in 1935, 111 in 1939, wool, timber'), 'abroad_rest': (20, 26, OURS, ''), 'abroad_grows': (900, 100, OURS, ''),
'soldier_costs': (165, 170, OURS, 'So that the forces and the colonies cost what the budgets say'), 'fort_costs': (400, 400, OURS, ''), 'credit': (25, 40, OURS, ''),
}
WAR = {
'export_steel': (3, OURS, ''), 'coal_power': (600, OURS, ''), 'loads_army': (60000, OURS, ''), 'petrol_home_army': (8, OURS, ''), 'diesel_home_army': (5, OURS, ''), 'petrol_air_force': (3, OURS, ''), 'avgas_training': (5, OURS, ''), 'fueloil_navy': (62, 'IT_RMARINA', '672 kt from June 1940 to January 1941; 60 a month in the summer of 1941 for want of more'), 'diesel_navy': (9, OURS, ''),
'petrol_civil': (13, OURS, 'Private cars stand still'), 'diesel_civil': (30, OURS, ''), 'fueloil_civil': (34, OURS, ''), 'copper_civil': (2, OURS, ''), 'copper_home': (4, OURS, 'Pans, wires and later church bells are collected'), 'rubber_civil': (.6, OURS, ''),
'squadrons_fighters': (1000, OURS, ''), 'squadrons_heavy_fighters': (0, OURS, ''), 'squadrons_bombers': (1000, OURS, ''), 'squadrons_dive_bombers': (170, OURS, ''), 'squadrons_transports': (180, OURS, ''),
}
R = [  # mines oremines steelworks synthetic refinery buna smelters powder floor
('northwest', 'Turin, Milan and Genoa', 61, 438, 667, 300, 130, 500, 0, 250, 673), ('northeast', 'Venetia, Trieste and Istria', 425, 0, 22, 200, 100, 0, 900, 100, 141), ('centre', 'The Po plain, Tuscany and Umbria', 366, 443, 217, 300, 270, 500, 100, 450, 117), ('south', 'Naples, Apulia and the islands', 148, 119, 94, 200, 500, 0, 0, 200, 69)]

T = [('infantry', 'Infantry division', 12979, 3424, 18, 'rifle=10000 mg=430 mortar=150 infantry_gun=8 at_gun=8 field_gun=36 truck=120 tractor=10', 49, 'Two regiments since 1938, three before; the numbers are those of two'),
('alpine', 'Alpine division', 14786, 5327, 22, 'rifle=11500 mg=420 mortar=130 field_gun=24 truck=240 tractor=12', 5, ''), ('fast', 'Fast division', 7310, 2154, 22, 'rifle=5200 mg=250 mortar=20 at_gun=8 field_gun=24 light_tank=61 truck=400 tractor=18', 3, 'Horsemen, Bersaglieri on bicycles and tankettes'),
('motor', 'Motorised division', 10500, 0, 20, 'rifle=8000 mg=380 mortar=80 at_gun=24 field_gun=24 flak_light=8 truck=490 tractor=40', 2, ''), ('armoured', 'Armoured division', 7439, 0, 26, 'rifle=4300 mg=300 mortar=9 at_gun=8 field_gun=24 flak_light=16 light_tank=184 truck=540 tractor=40', 2, 'With tankettes'),
('armoured40', 'Armoured division, 1940', 8600, 0, 26, 'rifle=5000 mg=400 mortar=18 at_gun=24 field_gun=36 flak_light=24 medium_tank=138 light_tank=46 carrier=20 truck=900 tractor=60', 0, 'With the M 13/40'),
('corps', 'Artillery of the corps and armies', 9000, 1200, 14, 'rifle=6000 mg=80 heavy_howitzer=44 truck=220 tractor=80', 22, 'Ours'), ('flak', 'Anti-aircraft command', 5000, 0, 14, 'rifle=3000 mg=160 flak_heavy=68 flak_light=40 truck=80', 13, 'Militia; stands for its batteries; ours'), ('coast', 'Coast and frontier guard', 8000, 400, 10, 'rifle=6500 mg=180 infantry_gun=12 field_gun=24 truck=40', 10, 'Ours')]
ARMY36 = {'infantry': 32, 'alpine': 5, 'fast': 3, 'motor': 0, 'armoured': 0, 'corps': 14, 'flak': 11, 'coast': 6}
WAYS = dict(turns={'infantry': 'motor', 'fast': 'armoured armoured40', 'motor': 'armoured40', 'armoured': 'armoured40'}, armoured=('armoured', 'armoured40'), infantry=('infantry', 'alpine', 'motor', 'fast'), since={'armoured40': '1940-07-01'}, bodies=('corps', 'flak', 'coast'))

births = {1891: 1132, 1892: 1111, 1893: 1127, 1894: 1103, 1895: 1093, 1896: 1096, 1897: 1102, 1898: 1071, 1899: 1089, 1900: 1067, 1901: 1058, 1902: 1093, 1903: 1042, 1904: 1086, 1905: 1085, 1906: 1071, 1907: 1062, 1908: 1139, 1909: 1116, 1910: 1144, 1911: 1093, 1912: 1134, 1913: 1122, 1914: 1114, 1915: 1109, 1916: 882, 1917: 691, 1918: 655, 1919: 771, 1920: 1158, 1921: 1163, 1922: 1176, 1923: 1155, 1924: 1124, 1925: 1110}
def serving(start):
    def f(b):
        fit = births[b] * 1000 * .43
        if start == '1936-01-01': return int(0 if b > 1914 else fit * .55 if b >= 1900 else fit * .6)
        return int(0 if b > 1918 else fit * .62 if b >= 1900 else fit * .6)
    return f

ROUTES = [
('coal_ruhr_sea', 'German coal by sea from Rotterdam', 'coal', 430, 23, 0, '', 'IT_RISTUCCIA', 'Paid in goods, by clearing. In the winter of 1940 Britain stops the ships: from March on it has to come by rail', '1930-01', '1940-03'), ('coal_ruhr_rail', 'German coal over the Brenner and the Gotthard', 'coal', 160, 27, 0, '', 'IT_CATALANO', '12,000 kt a year were agreed on 24 February 1940', '1930-01'),
('coal_britain', 'Coal from Cardiff', 'coal', 160, 22, 1000, 'coal_uk_italy', IST, 'None while there are sanctions; later what London will sell for goods and aircraft it wants'), ('coal_poland', 'Polish and Turkish coal', 'coal', 170, 21, 500, 'coal_poland_west', OURS, 'How what came in divides is ours but for the German coal'),
('scrap', 'Scrap from America and France', 'ore', 33, 48, 850, '', IST, '400 kt in 1936, 633 in 1938, 191 in 1941'), ('ore', 'Iron ore from Spain, Algeria and Greece', 'ore', 4, 30, 400, '', OURS, 'accounts_more.tsv: import.ore'), ('steel', 'Steel and pig iron', 'steel', 13, 150, 300, '', IST, '135 kt in 1936, 314 in 1940'), ('steel_ruhr', 'German steel', 'steel', 8, 150, 0, '', OURS, 'How it divides is ours', '1937-01'),
('petrol', 'Petrol and crude from overseas', 'petrol', 34, 62, 850, '', MAS, '3,150 kt of oil of all kinds in 1936, 4,484 in 1939; how it divides is ours'), ('avgas', 'Aviation spirit from overseas', 'avgas', 4.2, 130, 1000, '', MAS, ''), ('gasoil', 'Gas oil', 'diesel', 52, 46, 850, '', OURS, ''), ('fueloil', 'Fuel oil for the fleet and the works', 'fueloil', 125, 30, 850, '', OURS, ''),
('oil_romania', 'Oil from Romania', 'fueloil', 36, 36, 300, 'rom_oil_med', MAS, 'The only oil that does not pass Gibraltar'), ('petrol_romania', 'Petrol and gas oil from Romania', 'petrol', 13, 66, 300, 'rom_oil_med', OURS, ''), ('gasoil_romania', 'Gas oil from Romania', 'diesel', 14, 50, 300, 'rom_oil_med', OURS, ''),
('copper', 'Copper', 'copper', 7.2, 449, 750, '', IST, '86.5 kt in 1936, 77.8 in 1939, 15 in 1941'), ('rubber', 'Rubber', 'rubber', 1.5, 800, 1000, '', IST, '18 kt in 1936, 41.3 in 1938, 23.2 in 1939'), ('copper_ruhr', 'Copper from Germany', 'copper', 1.3, 480, 0, '', IST, '15 kt were brought in in 1941', '1940-07'), ('rubber_ruhr', 'Rubber from Germany', 'rubber', 1.2, 900, 0, '', IST, '14.2 kt in 1941; made there or brought through the blockade', '1940-07'), ('petrol_ruhr', 'Petrol and gas oil from Germany', 'petrol', 6, 70, 0, '', OURS, '', '1940-09'),
('grain', 'Wheat and maize from abroad', 'grain', 66, 95, 450, '', IST, '790 kt in 1936, 1,811 in 1937, 387 in 1938, 822 in 1939'),
('stukas', 'Dive bombers from Germany', 'ju87it', 25, 105000, 0, '', 'memory', '', '1940-08', '1940-12'),
('trucks_out', 'Lorries for trade and farms', 'spa38', -820, 0, 0, '', 'IT_ASI37', '79,085 on the roads in 1936, 93,231 in 1939'),
('spain_fighters', 'Fighters for Franco', 'cr32', -13, 0, 0, '', 'OOB', '763 aircraft of all kinds, 157 tankettes, 1,801 guns, 6,791 lorries (data/oob/spain_aid.tsv); how they fall on the months is ours. They were to be paid for, and two thirds of it were let off', '1936-08', '1939-04'), ('spain_bombers', 'Bombers for Franco', 'sm79', -5, 0, 0, '', 'OOB', '', '1937-02', '1939-04'), ('spain_tanks', 'Tankettes for Franco', 'l3', -5, 0, 0, '', 'OOB', '', '1936-08', '1939-04'), ('spain_guns', 'Guns for Franco', 'g75', -52, 0, 0, '', 'OOB', '', '1936-08', '1939-04'), ('spain_lorries', 'Lorries for Franco', 'spa38', -210, 0, 0, '', 'OOB', '', '1936-08', '1939-04'),
('aircraft_out', 'Aircraft sold abroad', 'ro37', -12, 60000, 700, '', OURS, 'To Sweden, Belgium, Hungary and South America', '1937-01', '1940-06'),
('coal_allied', 'Coal of the new allies', 'coal', 900, 23, 0, 'coal_uk_italy', OURS, 'Only if Italy is at war with Germany: Britain then sends what Germany sent. Ours, there was none'),
]
SEA = ['coal_britain', 'coal_poland', 'scrap', 'ore', 'steel', 'petrol', 'avgas', 'gasoil', 'fueloil', 'copper', 'rubber', 'grain']      # what passes Gibraltar or Suez, or is Britain's
def scale(i, *points): return [(f'route.{i}', m, v, '', s, '') for m, v, s in points]
EXPORTS = {'1936-01': 58, '1936-06': 62, '1936-08': 86, '1936-12': 118, '1937-06': 114, '1938-06': 115, '1939-06': 117, '1940-02': 126, '1940-06': 118, '1940-12': 121, '1941-03': 160, '1941-12': 180}
CURVES = [('productivity', '1936-01', 1000, '', OURS, ''), ('productivity', '1939-09', 1000, '', OURS, ''), ('productivity', '1941-06', 1040, '', OURS, ''),
('money', '1936-01', 1000, '', 'BMS41', 'The lira against the dollar'), ('money', '1936-09', 1000, '', 'BMS41', ''), ('money', '1936-10', 652, '', 'IT_CATALANO', 'Devalued on 5 October 1936 to 59 per cent of its gold; the dollar of the first day was dearer than that of 1934'), *[('power', m, v, '', OURS, 'Coal for gas, power and industry, thousandths of the first day\'s: so that what came in is burnt' if m == '1936-01' else '') for m, v in (('1936-01', 900), ('1936-09', 1000), ('1937-06', 1380), ('1938-06', 1440), ('1939-08', 1440), ('1940-06', 1520))], ('labour_service', '1936-01', 0, 'thousand', OURS, 'None'),
*[('harvest', f'{yy}-08', round(v / 11 * f), '', IST, f'{v} kt of all grain') for yy, v, f in ((1935, 10995, 1), (1936, 9966, 1), (1937, 12457, 1), (1938, 12138, 1), (1939, 11488, 1), (1940, 11475, 1.05), (1941, 10652, 1.14))],
*[('income', m, v, 'MRM', 'IT_ASI37', n) for m, v, n in (('1936-01', 250, 'The ministries of War, the Navy and the Air: 14,710 million lire in 1936, 21,504 in 1939, and the colonies beside'), ('1936-08', 170, ''), ('1938-12', 175, ''), ('1939-12', 240, ''), ('1940-06', 420, ''))],
*[('exports', m, v, 'MRM', IST, '5,542 million lire in 1936, 10,444 in 1937, 11,519 in 1940' if m == '1936-01' else '') for m, v in EXPORTS.items()],
*[('invisibles', m, v, 'MRM', OURS, n) for m, v, n in (('1936-01', 6, 'Travellers, and what Germany lets stand'), ('1937-01', 14, ''), ('1938-01', 12, ''), ('1939-06', 8, ''), ('1940-03', 12, 'Coal on credit'), ('1941-01', -8, 'Germany does not pay for all that it gets'))],
*[('invisibles_free', m, v, 'MRM', OURS, n) for m, v, n in (('1936-01', 2, 'Money sent home by emigrants, travellers and freight, less what the wars far away cost in foreign money: so that the bank has the gold that it had (BMS41). Put in, not found'), ('1936-05', 14, ''), ('1936-10', 32, ''), ('1937-12', 30, ''), ('1938-12', 20, ''), ('1939-08', 6, ''), ('1939-10', 0, ''), ('1940-06', 4, ''))],
*scale('coal_ruhr_sea', ('1936-01', 1160, 'IT_RISTUCCIA'), ('1936-05', 760, 'IT_RISTUCCIA'), ('1936-12', 850, 'IT_RISTUCCIA'), ('1937-06', 1250, OURS), ('1938-06', 1050, OURS), ('1939-08', 1000, OURS), ('1939-10', 820, OURS), ('1940-02', 700, OURS)),
*scale('coal_ruhr_rail', ('1936-01', 900, OURS), ('1939-09', 1100, OURS), ('1940-02', 3000, OURS), ('1940-06', 5600, OURS), ('1940-10', 6400, 'IT_CATALANO'), ('1941-03', 6400, 'IT_CARAMEL'), ('1941-10', 6600, OURS)),
*scale('coal_britain', ('1936-01', 0, OURS), ('1936-06', 0, OURS), ('1936-09', 350, OURS), ('1937-06', 1350, OURS), ('1938-12', 1150, OURS), ('1939-10', 1500, OURS), ('1940-05', 900, OURS)), *scale('coal_poland', ('1936-01', 900, OURS), ('1937-06', 1000, OURS), ('1939-08', 900, OURS), ('1939-10', 330, OURS)),
*scale('scrap', ('1936-01', 900, IST), ('1937-06', 1370, IST), ('1938-06', 1600, IST), ('1939-06', 1530, IST), ('1940-03', 1300, IST), ('1940-08', 480, IST)), *scale('ore', ('1936-01', 400, OURS), ('1937-06', 2100, OURS), ('1938-06', 4100, OURS), ('1939-12', 4300, OURS)), *scale('steel', ('1936-01', 860, IST), ('1937-06', 850, IST), ('1940-03', 1100, IST)), *scale('steel_ruhr', ('1937-01', 700, OURS), ('1940-01', 1000, OURS), ('1940-07', 2800, OURS), ('1941-02', 350, IST)),
*[r for i in ('petrol', 'gasoil') for r in scale(i, ('1936-01', 900, MAS), ('1937-06', 1230, OURS), ('1938-06', 1200, MAS), ('1939-07', 1430, ASI), ('1939-12', 1000, OURS), ('1940-05', 800, MAS))], *scale('fueloil', ('1936-01', 880, OURS), ('1937-06', 1200, OURS), ('1938-06', 1130, OURS), ('1939-07', 1900, OURS), ('1939-12', 1500, OURS), ('1940-05', 1300, OURS)), *scale('avgas', ('1936-01', 900, OURS), ('1938-06', 1100, OURS), ('1939-09', 1800, MAS), ('1940-05', 1500, OURS)),
*[r for i in ('oil_romania', 'petrol_romania', 'gasoil_romania') for r in scale(i, ('1936-01', 1000, OURS), ('1939-12', 900, OURS), ('1940-08', 1000, OURS), ('1941-06', 1250, 'IT_RMARINA'))], *scale('copper', ('1936-01', 1000, IST), ('1939-06', 900, IST), ('1940-03', 1000, IST)), *scale('rubber', ('1936-01', 800, IST), ('1937-06', 1680, IST), ('1938-06', 2300, IST), ('1939-06', 1250, IST), ('1940-03', 1700, IST)),
*scale('grain', ('1936-01', 900, IST), ('1936-10', 1500, IST), ('1937-06', 3200, IST), ('1937-12', 1100, IST), ('1938-06', 380, IST), ('1939-06', 1050, IST), ('1940-03', 1700, IST)), *scale('trucks_out', ('1936-01', 700, OURS), ('1936-12', 1000, OURS), ('1938-06', 800, OURS), ('1939-09', 750, OURS), ('1940-06', 350, OURS))]

RECALL = [('1936-01-01', 480, 'For Ethiopia, and beside the British fleet: with them a million men (OOB)', ''), ('1936-06-15', 330, 'Addis Ababa is taken in May; many stay', ''), ('1936-10-01', 200, '', ''), ('1937-01-10', 170, 'Garrisons in Ethiopia, and those who are sent to Spain as volunteers', ''), ('1938-09-20', 260, '', ''), ('1938-11-01', 150, '', ''), ('1939-04-05', 270, 'For Albania', ''), ('1939-08-25', 610, 'Called back for a war that Rome then stays out of: 1,137 thousand in September (IT_ILARI)', ''), ('1939-12-01', 420, '', ''), ('1940-04-01', 520, '', ''), ('1940-05-15', 1000, '', '')]
def away(day, front, shells, petrol, diesel, avgas, dead, hurt, trucks, planes, guns, n=''): return [(day, f'away.{front}.{k}', v, '', OURS, n if k == 'shells' else '') for k, v in (('shells', shells), ('petrol', petrol), ('diesel', diesel), ('avgas', avgas), ('dead', dead), ('hurt', hurt), ('trucks', trucks), ('planes', planes), ('guns', guns))]
OUT = [*[('1936-01-01', f'away.south.part_{k}', v, '', OURS, '') for k, v in (('small', 450), ('light', 330), ('heavy', 60), ('armour', 10), ('flak', 10), ('bombs', 140))], *away('1936-01-01', 'south', 130, 620, 160, 75, 650, 1500, 45, 25, 6, 'The war in Ethiopia, beyond this map. 4,350 Italians were killed until the end of 1936 (WP_ETHIOPIA); what it cost the Ethiopians is in the record'),
    *away('1936-06-01', 'south', 35, 380, 110, 40, 150, 400, 26, 9, 2, 'The war against those who go on fighting in Ethiopia'), *away('1938-01-01', 'south', 25, 260, 80, 26, 90, 260, 18, 6, 1), *away('1939-09-01', 'south', 18, 200, 60, 16, 60, 180, 12, 4, 1),
    *[('1937-01-01', f'away.west.part_{k}', v, '', OURS, '') for k, v in (('small', 250), ('light', 400), ('heavy', 180), ('armour', 20), ('flak', 20), ('bombs', 130))], *away('1937-01-01', 'west', 75, 90, 30, 45, 110, 330, 4, 8, 1, 'Spain'), *away('1939-04-01', 'west', 0, 0, 0, 0, 0, 0, 0, 0, 0)]
WARS = [('1940-06-10', 'war', 1, '', 'OOB', '', '', '', 'United Kingdom'), ('1940-06-10', 'war', 1, '', 'OOB', '', '', '', 'France'), ('1949-12-31', 'war', 1, '', OURS, 'A war that history did not have: in the game it comes with its cause and not by this date', '', '', 'Germany'), *[('1940-06-10', f'route.{i}', 0, '', OURS, 'Britain has Gibraltar and Suez' if i == 'coal_britain' else '', '', '', 'United Kingdom') for i in SEA],
    *[('1949-12-31', f'route.{i}', 0, '', OURS, 'This day never came', '', '', 'Germany') for i in ('coal_ruhr_sea', 'coal_ruhr_rail', 'steel_ruhr', 'copper_ruhr', 'rubber_ruhr', 'petrol_ruhr', 'stukas')], ('1949-12-31', 'route.coal_allied', 1, '', OURS, '', '', '', 'Germany')]
ALONE = [('1940-06-10', 'need.south.shells', 90, '', OURS, 'For the run without a map: Libya, Greece, East Africa'), *[('1940-06-10', f'need.south.part_{k}', v, '', OURS, '') for k, v in (('small', 230), ('light', 330), ('heavy', 190), ('armour', 50), ('flak', 90), ('bombs', 110))], *[('1940-06-10', f'need.south.{k}', v, '', OURS, '') for k, v in (('petrol', 420), ('diesel', 260), ('avgas', 190), ('dead', 1500), ('hurt', 2500), ('tanks', 30), ('planes', 45), ('guns', 5), ('trucks', 20))],
    ('1940-10-28', 'need.south.dead', 9000, '', 'IT_CARRIER', 'Greece and the loss of Cyrenaica'), ('1940-10-28', 'need.south.hurt', 13000, '', OURS, ''), ('1940-10-28', 'need.south.shells', 330, '', OURS, ''), ('1940-12-10', 'need.south.dead', 60000, '', 'IT_PLAYFAIR', '130,000 prisoners in Libya until February'), ('1940-12-10', 'need.south.tanks', 180, '', 'IT_PLAYFAIR', ''), ('1941-02-10', 'need.south.dead', 9000, '', OURS, ''), ('1941-02-10', 'need.south.tanks', 45, '', OURS, ''), ('1941-05-01', 'need.south.dead', 5000, '', OURS, ''), ('1941-05-01', 'need.south.hurt', 6000, '', OURS, ''), ('1941-05-01', 'need.south.shells', 200, '', OURS, '')]
GONE = [('1938-07-01', 'gain.workers', -37, '', 'IT_CARAMEL', 'They leave for work in Germany, by agreement: 37,095 in 1938, 46,411 in 1939, 98,719 in 1940, 228,563 in 1941'), ('1939-05-01', 'gain.workers', -20, '', 'IT_CARAMEL', ''), ('1940-05-01', 'gain.workers', -60, '', 'IT_CARAMEL', ''), ('1941-04-01', 'gain.workers', -130, '', 'IT_CARAMEL', '')]

DIAL = {'front.east': 100, 'front.west': 150, 'front.north': 100, 'front.south': 600, 'front.home': 50, 'callup.army': 18500, 'callup.air': 600, 'callup.navy': 600, 'youngest': 1915, 'oldest': 1913, 'protect': 500, 'freeexport': 430, 'term': 18, 'cadets': 1800, 'courses': 0, 'spares': 100, 'week': 44, 'money': 1000,
    'shells.small': 300, 'shells.light': 270, 'shells.heavy': 190, 'shells.armour': 40, 'shells.flak': 70, 'shells.bombs': 130, 'abroad.food': 90, 'abroad.fibres': 210, 'abroad.ore': 60, 'abroad.oil': 250, 'abroad.metals': 300, 'abroad.rubber': 30, 'abroad.rest': 200, 'abroad.arms': 0,
    'fuel.petrol.army': 260, 'fuel.petrol.air': 40, 'fuel.petrol.civil': 700, 'fuel.diesel.army': 90, 'fuel.diesel.navy': 60, 'fuel.diesel.civil': 850, 'fuel.fueloil.navy': 380, 'fuel.fueloil.civil': 620, 'release': 45,
    'invest.mines': 330, 'invest.oremines': 60, 'invest.steelworks': 170, 'invest.synthetic': 20, 'invest.refinery': 30, 'invest.buna': 0, 'invest.smelters': 40, 'invest.powder': 60, 'invest.floor': 240}
LATER = [(d, k, v, '', s, n) for d, k, v, s, n in (
    ('1936-10-05', 'money', 652, 'IT_CATALANO', 'The lira is devalued'), ('1936-09-01', 'youngest', 1915, OURS, ''), ('1937-09-01', 'youngest', 1916, OURS, ''), ('1938-09-01', 'youngest', 1917, OURS, ''), ('1939-09-01', 'youngest', 1918, OURS, ''), ('1940-09-01', 'youngest', 1920, OURS, ''), ('1941-02-01', 'youngest', 1921, OURS, ''),
    ('1939-09-01', 'freeexport', 330, OURS, 'Most of what is sold goes to lands of clearing'), ('1939-09-01', 'callup.army', 17000, OURS, ''), ('1938-09-01', 'callup.air', 1500, OURS, ''), ('1938-09-01', 'callup.navy', 1300, OURS, ''), ('1937-01-01', 'cadets', 2400, OURS, ''), ('1938-06-01', 'invest.mines', 250, OURS, 'Autarky: Sardinian coal and every seam of lignite'), ('1941-03-01', 'invest.mines', 250, OURS, ''), ('1939-01-01', 'invest.powder', 120, OURS, ''), ('1939-01-01', 'invest.floor', 330, OURS, ''), ('1940-06-01', 'week', 48, OURS, 'The forty hours of 1937 are given up'))]
FIRST36 = {'steel.ammo': 100, 'steel.guns': 10, 'steel.tanks': 3, 'steel.trucks': 55, 'steel.planes': 8, 'steel.ships': 220, 'steel.rail': 20, 'steel.civil': 330, 'steel.building': 230, 'steel.export': 24, 'floor.ammo': 72, 'floor.guns': 24, 'floor.tanks': 6, 'floor.trucks': 78, 'floor.planes': 78, 'floor.ships': 155, 'floor.rail': 15, 'floor.civil': 572, 'comb': 0}

def hist(first):
    h = []
    def s(k, a, b, v, unit, src, note=''):
        if a >= first: h.append((k, a, b, v, unit, src, note))
    steel, coal = {1936: 2024.6, 1937: 2086.9, 1938: 2322.9, 1939: 2283.4, 1940: 2257.8, 1941: 2062.6}, {1936: 1575.6, 1937: 2024.1, 1938: 2353.5, 1939: 3123.6, 1940: 4396.9, 1941: 4439.8}
    coalin, alu = {1936: 9263.6, 1937: 12926.7, 1938: 12139.7, 1939: 11275.7, 1940: 12529.5, 1941: 11581.6}, {1936: 15.9, 1937: 22.9, 1938: 25.8, 1939: 34.2, 1940: 38.8, 1941: 48.2}
    rate, imports, exports = {1936: 13.71, 1937: 19.01, 1938: 19.01, 1939: 19.25, 1940: 19.84, 1941: 19.72}, {1936: 6039, 1937: 13943, 1938: 11273, 1939: 10309, 1940: 13220, 1941: 11467}, {1936: 5542, 1937: 10444, 1938: 10497, 1939: 10823, 1940: 11519, 1941: 14514}
    for yy in range(1936, 1942):
        a, b, i = f'{yy}-01', f'{yy}-12', (yy - 1936) * 12
        if a < first < b: a = first
        if a < first: continue
        r = range(M.index(a), M.index(b) + 1)
        s('steel', a, b, steel[yy] / 12, 'kt', IST); s('made.coal', a, b, coal[yy] / 12, 'kt', IST); s('imported.coal', a, b, coalin[yy] / 12, 'kt', IST); s('made.aluminium', a, b, alu[yy] / 12, 'kt', IST)
        s('imports', a, b, imports[yy] / rate[yy] * 2.5 / 12, 'MRM', IST); s('exports', a, b, exports[yy] / rate[yy] * 2.5 / 12, 'MRM', IST)
        for k, what, src in (('tanks', TANKS, WW), ('aircraft', PLANES, WW), ('kind.truck', ('spa38',), IST), ('kind.field_gun', ('g75',), OURS), ('kind.at_gun', ('g47',), OURS), ('kind.fighter', ('cr32', 'cr42', 'c200', 'c202'), WW), ('kind.bomber', ('sm81', 'sm79', 'br20'), WW)): s(k, a, b, sum(made[w][i] for w in what for i in r) / len(r), 'pieces', src)
        s('ammo', a, b, sum(kt[i] for i in r) / len(r), 'kt', OURS)
    for m, v in (('1936-12', 520), ('1937-12', 525), ('1938-12', 483), ('1939-12', 360), ('1940-12', 300)): s('exchange', m, m, v, 'MRM', 'BMS41')
    for m, v, src in (('1936-01', 1.0, 'OOB'), ('1939-09', 1.137, 'IT_ILARI'), ('1940-06', 1.635, 'IT_ILARI'), ('1940-10', 2.21, 'IT_ROCHAT85')): s('service.army', m, m, v, 'million', src)
    s('stock.fueloil', '1941-01', '1941-01', 1000, 'kt', 'IT_RMARINA', 'The navy\'s'); s('stock.fueloil', '1941-12', '1941-12', 200, 'kt', 'IT_RMARINA', 'The navy\'s')
    return h

if __name__ == '__main__':
  for start in ('1939-09-01', '1936-01-01'):
    early = start == '1936-01-01'
    c = Country(ROOT, 'IT', start, like='1936-01-01')
    first, when = (0, M) if early else (AT, M[AT:])
    c.designs(models(start), 'Models that Italy can build or buy. Columns as in data/nation/designs.tsv. Written by tools/nation/country_IT.py. Prices in Reichsmark by likeness to German ones and dearer, for small series: all ours; stock and fielded: on the first day.')
    own = {k: (v[0 if early else 1], v[2], v[3]) for k, v in S.items()}
    for r in read(ROOT + '/data/nation/1936-01-01/start.tsv')[1]:
        k = r['key']
        if k.startswith('war.'): own[k] = (*WAR[k[4:]][:2], WAR[k[4:]][2] or 'Once war has come') if k[4:] in WAR else (*own[k[4:]][:2], 'As in peace') if k[4:] in own else own.get(k, (r['value'], 'borrowed', ''))
    own['norm.synthetic'], own['norm.powder'] = (1.2, OURS, ''), (1.9, OURS, 'The works of 1939')
    c.begin(own, [(['lead_*', 'floor_grow_most', 'floor_move_*'], 1, 'nothing')], f'Italy on {start}. Written by tools/nation/country_IT.py; keys as in data/nation/1936-01-01/start.tsv. source: a key of sources.tsv or sources_more.tsv of the country; ours; borrowed: Germany\'s figure.')
    c.extra([('buys_in_war', 1, '', OURS, L, 'Over land, and what passes the Straits'), ('called_at', 21, '', 'IT_ILARI', L, ''), ('called_most', 1080, 'thousand', OURS, L, 'So that 1,635 thousand are under arms in June 1940 (IT_ILARI)'), ('recall_ready', 1, '', OURS, L, ''), ('stores_bought', 100, '', OURS, L, ''), ('flight', 40, 'MRM', OURS, L, 'What leaves in a month when the lira is dearer or cheaper by the whole of its worth than it was in history'),
        ('home_prices', 1000, '', OURS, L, ''), ('week_usual', 44, '', OURS, L, ''), ('hoard_fueloil', 9, '', OURS, L, 'Months of use that are laid by: the navy fills its tanks for a war'), ('trucks_home', 80, '', OURS, L, 'What the standard of living loses, thousandths, if trade and farms get none of the lorries they are to have'), ('gold_from', 0, '', OURS, L, 'Clearing and gold are two purses: 0, what clearing cannot pay for is not bought, however much gold there is'), ('trains_usual', 20, '', OURS, L, 'Wagon loads a day for the garrisons, beside loads_army'), ('war.trains_usual', 100, '', OURS, L, ''), ('by_region', 1, '', OURS, L, ''), ('fit_until', 194201, '', OURS, L, 'How far out/economy --fit follows the lists')])
    c.regions(R, 'Where Italy works, in thousandths of the whole: accounts_more.tsv, region.*; the rest ours. Refineries: only for own and Albanian crude, which lands in the south.')
    c.routes(ROUTES, 'What Italy buys and gives, thousand tonnes a month, weapons in pieces; below nothing: it is delivered out of the stores. price: Reichsmark a tonne or a piece, 0: given. free: thousandths to be paid in gold or money that is taken everywhere. sea: the ships\' route in data/oob/sea_routes.tsv.', shut=['coal_allied'], dials=[r[0] for r in ROUTES if r[0] != 'coal_allied'])
    c.curves(CURVES, '1936-01')
    c.types([(*t[:6], ARMY36.get(t[0], 0) if early else t[6], t[7]) for t in T], 'Kinds of division as the works see them: men and guns from data/oob/division_types.tsv, small arms ours. start: how many on the first day (data/oob/units*.tsv).', **WAYS)
    c.pipeline([(p, m, v, 'kt', OURS, L, n) for p, m, v, n in ((('mines', '1936-04', 14, 'Carbonia and Arsa'), ('mines', '1936-12', 18, ''), ('mines', '1937-10', 18, ''), ('smelters', '1936-12', .5, 'Marghera and Bolzano'), ('oremines', '1936-10', 5, 'Autarky'), ('steelworks', '1937-10', 12, '')) if early else (('mines', '1939-12', 45, 'Carbonia and lignite'), ('mines', '1940-05', 45, ''), ('smelters', '1940-01', .3, ''), ('smelters', '1940-10', .7, ''), ('oremines', '1940-02', 9, ''), ('oremines', '1940-11', 8, ''), ('powder', '1940-06', .8, ''), ('powder', '1941-02', .8, '')))], 'Works on the way on the first day: ours, so that coal, ore and light metal of the years come out.')
    c.cohorts(births, serving(start), 'Births by year, from memory of the national statistics and to be checked; serving: with the colours, trained and at home, or not to be spared: ours.')
    dials = dict(DIAL)
    if not early:
        for d, k, v, *_ in sorted(LATER):
            if d <= start: dials[k] = v
        dials['money'] = 652
    c.choices(dials, {k: v[first:] for k, v in made.items()}, when, FIRST36, [r for r in LATER if r[0] > start])
    c.called([('1940-06-10', k, v, '', OURS, n) for k, v, n in (('callup.army', 135000, 'From the reserve first: 2,210 thousand in October 1940 (IT_ROCHAT85)'), ('callup.air', 4500, ''), ('callup.navy', 4500, ''), ('oldest', 1901, ''), ('youngest', 1920, ''), ('protect', 700, ''), ('fuel.petrol.army', 560, ''), ('fuel.petrol.civil', 400, ''), ('fuel.diesel.army', 330, ''), ('fuel.diesel.navy', 170, ''), ('fuel.diesel.civil', 500, ''), ('fuel.fueloil.navy', 700, ''), ('fuel.fueloil.civil', 300, ''), ('comb', 8000, ''))]
        + [('1940-10-10', 'callup.army', 12000, '', OURS, 'Six hundred thousand were sent home for the harvest and the works in the weeks before Greece; these books only stop calling more'), ('1941-01-10', 'callup.army', 45000, '', OURS, '')])
    c.events((([] if not early else []) + [(d, 'recall', v, 'thousand', OURS if 'IT_' not in n else 'IT_ILARI', n, '', '', w) for d, v, n, w in RECALL if early or d >= '1939-08-25'] + [r for r in OUT if early or r[0] >= '1939-09-01' or 'part_' in r[1] and '.south.' in r[1]] + [r for r in GONE if early or r[0] > start] + WARS + ALONE))
    c.history(hist(when[0]), 'What history made, a month.')
    c.names('How the books of Italy are written. rate: lire for a Reichsmark on the first day; the lira falls with the dial `money`.', land='Italy', people='Italian men and women', books='Italy', money='lire', bank='The Bank of Italy', boats='Submarines', builders='Builders', rate=4.96 if early else 5.02,
        **{'office.army': 'Ministry of War', 'office.arms': 'General Commissariat for War Production', 'office.air': 'Ministry of the Air Force', 'office.labour': 'Ministry of Corporations', 'office.fuel': 'Fuel Office', 'office.rail': 'State Railways'})
    c.record({'Italy', 'Italian', 'IT', ''}, '1936-01' if early else '1939-09', '1939-08' if early else '9999')
    print(f'IT {start}: {c.borrowed} rows of start.tsv borrowed')
