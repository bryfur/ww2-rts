# China from 1 January 1936, in peace, and from 1 September 1939, in the third year of its war: data/countries/CN/economy/ (country.py). Run: country_CN.py ROOT.
# Two countries in one list: in 1936 all of China but Manchuria and Jehol; in 1939 what the government at Chungking still held, fifteen provinces with a railway here and there and hardly a chimney. The first is fitted to June 1937
# and no further: what the war takes from it, it takes on the map, region by region (links.tsv).
# The armies are those that stand under Nanking and Chungking in data/world/units_*.tsv. Kwangsi, Yunnan, Shansi, Szechwan until 1937 and the others keep armies of their own: they are powers of their own on the chart, these books pay
# some of them something and count none of their men, and no dial orders them.
# How recruits were fetched and how many died of it is in the record. The dial counts only those who reached a division and stayed: the army grew by a tenth in a year in which two million were taken.
# Money: a Reichsmark is 0.40 dollars; the yuan 3.36 to the dollar until March 1938. In September 1939 it was worth 6 to 7 cents (Policy::money).
from country import *
import sys

ROOT = sys.argv[1]
OURS, L, MEM, HB, ZH, WAY, YB = 'ours', 'low', 'memory', 'CN_HANDBOOK', 'CN_ZHANG', 'data/world/china_in.tsv', 'CN_YEARBOOKS'
M = months('1936-01', 72)
AT = M.index('1939-09')

D = [  # id, name, kind, shop, from, price, steel, aluminium, rubber, build, learn, (stock, fielded) of 1936, of 1939, source, note
('zhongzheng', 'Chiang Kai-shek and Hanyang rifles', 'rifle', 'guns', '1930-01', 62, 20, 0, 0, 0, 0, (160000, 260000), (40000, 590000), 'data/world/arms_made.tsv', 'All sorts are in these numbers, some of them older than the soldier'),
('zb26', 'Czech light and Maxim heavy machine guns', 'mg', 'guns', '1930-01', 640, 90, 0, 0, 0, 0, (2600, 9500), (2500, 38000), ZH, 'The light one after the Czech pattern, by five arsenals'),
('mortar82', '82 mm mortars', 'mortar', 'guns', '1932-01', 620, 130, 0, 0, 0, 0, (300, 900), (500, 2900), ZH, 'After Brandt\'s; 800 more came from Germany in the first year of the war'),
('type28', 'Grenade dischargers Type 27 and 28', 'mortar', 'guns', '1938-06', 45, 5, 0, 0, 0, 0, (0, 0), (900, 3600), ZH, 'After the Japanese ones, for the shoulder of one man'),
('pak37cn', '37 and 45 mm anti-tank guns', 'at_gun', 'guns', '1935-06', 5700, 1000, 0, 0, 0, 0, (10, 30), (60, 330), ZH, '680 came in the first year and a half of the war. None is made'),
('bofors75', '75 and 76 mm field and mountain guns', 'field_gun', 'guns', '1914-01', 17000, 7000, 0, 0, 0, 0, (60, 330), (90, 620), ZH, 'Bofors, Krupp, Schneider, Japanese ones of 1905, and 160 Soviet ones of 1938'),
('sfh18cn', '105 to 150 mm howitzers', 'heavy_howitzer', 'guns', '1934-01', 60000, 27000, 0, 0, 0, 0, (4, 36), (10, 110), ZH, '116 came in the first year and a half of the war'),
('aa20cn', '20 mm guns and 13 mm machine guns', 'flak_light', 'guns', '1935-06', 6500, 900, 0, 0, 0, 0, (20, 60), (40, 330), ZH, ''),
('aa75cn', '75 and 76 mm guns', 'flak_heavy', 'guns', '1932-01', 38000, 15000, 0, 0, 0, 0, (2, 24), (2, 48), OURS, ''),
('t26cn', 'Vickers, CV 33 and T-26', 'light_tank', 'tanks', '1932-01', 40000, 5200, 0, 30, 0, 0, (4, 40), (6, 140), 'data/world/division_types.tsv', 'All from abroad'),
('sdkfz', 'Armoured cars', 'carrier', 'tanks', '1932-01', 22000, 3600, 0, 150, 0, 0, (2, 30), (2, 40), OURS, ''),
('tractorcn', 'Gun tractors', 'tractor', 'trucks', '1930-01', 20000, 6500, 0, 200, 0, 0, (5, 60), (20, 230), OURS, ''),
('lorry', 'Lorries from abroad', 'truck', 'trucks', '1930-01', 7200, 3000, 0, 170, 0, 0, (200, 1300), (500, 7500), OURS, 'None is made. 3,230 lorries and tractors came in in 1936 by the customs (data/world/china_arms_in.tsv)'),
('hawk3', 'Hawk III, put together at Hangchow and Loiwing', 'fighter', 'planes', '1935-06', 74000, 4300, 1300, 40, 0, 0, (10, 90), (5, 25), 'CN_CAMCO', ''),
('i16cn', 'I-15bis and I-16', 'fighter', 'planes', '1937-10', 72000, 4000, 700, 40, 0, 0, (0, 0), (10, 75), 'data/world/china_arms_in.tsv', 'From the Soviet Union, on credit'),
('martin', 'Martin, Savoia and other bombers', 'bomber', 'planes', '1935-01', 260000, 12000, 5500, 140, 0, 0, (4, 40), (0, 5), OURS, ''),
('sbcn', 'SB and DB-3', 'bomber', 'planes', '1937-10', 260000, 12500, 5500, 140, 0, 0, (0, 0), (5, 40), 'data/world/china_arms_in.tsv', 'From the Soviet Union'),
('gamma', 'Northrop and Douglas attack aircraft', 'dive_bomber', 'planes', '1934-01', 120000, 6500, 2500, 60, 0, 0, (10, 90), (0, 10), OURS, ''),
('dc2', 'Transports', 'transport_plane', 'planes', '1935-01', 200000, 10000, 5000, 120, 0, 0, (0, 12), (0, 12), OURS, ''),
('fleet', 'Trainers and scouts', 'other_plane', 'planes', '1931-01', 26000, 2300, 500, 25, 0, 0, (20, 190), (15, 110), OURS, ''),
('qianting', 'Submarine', 'submarine', 'ships', '1930-01', 4200000, 1800000, 7000, 2000, 13, 0, (0, 0), (0, 0), OURS, 'China has none'),
('paoting', 'River gunboats and steamers', 'warship', 'ships', '1930-01', 3000000, 2500000, 0, 500, 13, 0, (0, 45), (0, 12), OURS, 'The fleet was sunk in the Yangtze in 1937 to close it'),
('loco', 'Locomotive', 'locomotive', 'rail', '1930-01', 180000, 100000, 0, 0, 0, 0, (0, 0), (0, 0), 'borrowed', ''),
('wagon', 'Goods wagon', 'wagon', 'rail', '1930-01', 6500, 9000, 0, 0, 0, 0, (0, 0), (0, 0), 'borrowed', ''),
('civil', 'Goods for civilians', 'civil_goods', 'civil', '1930-01', 1000, 300, 0, 0, 0, 0, (0, 0), (0, 0), 'borrowed', 'One piece is a thousand marks of goods, most of it cotton. What is spun and woven at home is in no book'),
]
def models(early): return [(*d[:11], *(d[11] if early else d[12]), d[13], d[14]) for d in D]
def y(a, b, c, d, e, f): return spread({1936: a, 1937: b, 1938: c, 1939: d, 1940: e, 1941: f}, M)
made = {                                                        # pieces a year: 1937 and 1938 are given together, 1939 to 1941 one by one (CN_ZHANG, table 4); 1936 zmr07
'zhongzheng': y(70800, 73000, 50330, 81670, 54510, 39000), 'zb26': y(6000, 3600, 700, 1242, 4306, 4820), 'mortar82': y(700, 1100, 600, 600, 900, 500), 'type28': y(0, 0, 1000, 10300, 7600, 58000), 'pak37cn': [0] * 72, 'bofors75': y(6, 6, 2, 0, 0, 0), 'sfh18cn': [0] * 72, 'aa20cn': [0] * 72, 'aa75cn': [0] * 72,
't26cn': [0] * 72, 'sdkfz': [0] * 72, 'tractorcn': [0] * 72, 'lorry': [0] * 72, 'hawk3': y(48, 60, 20, 12, 24, 20), 'i16cn': [0] * 72, 'martin': y(2, 2, 0, 0, 0, 0), 'sbcn': [0] * 72, 'gamma': y(12, 10, 0, 0, 0, 0), 'dc2': [0] * 72, 'fleet': y(24, 30, 10, 12, 20, 24),
'qianting': [0] * 72, 'paoting': y(1, 1, 0, 0, 0, 0), 'loco': y(3, 3, 0, 0, 0, 0), 'wagon': y(360, 420, 60, 20, 24, 30),
}
kt = spread({1936: 7.4, 1937: 7.8, 1938: 5.2, 1939: 8.5, 1940: 8.7, 1941: 8.9}, M)            # cartridges at 26 grammes, mortar bombs at 4 kilogrammes, hand grenades at 600 grammes, shells at 6.5: the weights are ours

S = {  # key: (1936, 1939, source, note)
'stock.coal': (1100, 160, OURS, ''), 'stock.ore': (150, .6, OURS, 'Iron in ore, scrap and pig iron'), 'stock.steel': (70, 38, OURS, 'In 1939 rails above all, and what was carried up the river'), 'stock.copper': (6, 7, OURS, 'Coins too'), 'stock.aluminium': (.1, .2, OURS, ''), 'stock.rubber': (.6, .7, OURS, ''), 'stock.explosive': (.9, 1.5, OURS, ''),
'stock.avgas': (3, 6.5, OURS, ''), 'stock.petrol': (32, 16, OURS, ''), 'stock.diesel': (16, 3, OURS, ''), 'stock.fueloil': (30, 1.5, OURS, ''), 'stock.grain': (72000, 52000, OURS, 'On the farms, nearly all of it'),
'shells.small': (9, 5.5, OURS, '555 million cartridges came in from July 1937 to December 1938, 720 million were spent (CN_ZHANG)'), 'shells.light': (4, 7, OURS, 'Mortar bombs, grenades and field guns'), 'shells.heavy': (.3, 1.6, OURS, ''), 'shells.armour': (.1, 1, ZH, '1.16 million rounds for the anti-tank guns'), 'shells.flak': (.2, .5, OURS, ''), 'shells.bombs': (.8, 1.5, OURS, ''),
'capacity.mines': (1830, 395, HB, '1939: five provinces of the south-west 3,061 kt in the year (CN_HANDBOOK); Hunan, Kiangsi, Shensi, Honan and Kansu, some 2,500, are from memory. 1936: 26 million tonnes without Manchuria, memory'), 'capacity.oremines': (88, .35, OURS, 'Iron in the ore. In 1936 three quarters of it are dug for Japan'), 'capacity.steelworks': (3.5, .15, MEM, 'Some 50 kt a year in 1936; two in 1939, five in 1941. Capacities are for a week of 48 hours'),
'capacity.synthetic': (.02, .25, HB, 'Alcohol out of sugar cane and rice, burnt in place of petrol'), 'capacity.refinery': (.1, .1, 'CN_YUMEN', 'Yumen: 428 tonnes of crude in 1939, 1,346 in 1940, some 11,800 in 1941'), 'capacity.buna': (.01, .01, OURS, 'None'), 'capacity.smelters': (.01, .01, OURS, 'None'), 'capacity.powder': (.25, .28, OURS, 'Some of it, and all that is good, from abroad'),
'floor.ammo': (3.2, 2.7, OURS, 'From what was made, as all floors here'), 'floor.guns': (1.4, .75, OURS, ''), 'floor.tanks': (.02, .02, OURS, ''), 'floor.trucks': (.02, .02, OURS, ''), 'floor.planes': (1.2, .14, OURS, ''), 'floor.ships': (.8, .05, OURS, ''), 'floor.rail': (.9, .1, OURS, ''), 'floor.civil': (105, 11, OURS, 'Works with engines. 1939: 639 works came up the river with 116,000 tonnes of machines, seven tenths of them ran again by 1940 (CN_HANDBOOK)'),
'men.farm': (118000, 59000, OURS, 'Four in five live by the land. Counted as Dawson counts them: some 420 million people without Manchuria, 225 in the fifteen provinces'), 'men.base': (900, 420, OURS, 'Mines, salt wells and smelting, most of it by hand'), 'men.arms': (330, 130, OURS, 'Metal of every kind; the arsenals had some 30,000 in 1935 (data/world/china_arsenals.tsv)'), 'men.build': (2600, 1500, OURS, ''), 'men.transport': (4200, 2600, OURS, 'Bearers, carters, boatmen'), 'men.civil': (17000, 8200, OURS, ''),
'women.farm': (44000, 23000, OURS, ''), 'women.base': (20, 10, OURS, ''), 'women.arms': (12, 14, OURS, ''), 'women.build': (60, 90, OURS, ''), 'women.transport': (150, 160, OURS, ''), 'women.civil': (7500, 3900, OURS, 'Spinning and weaving, in mills and at home'),
'foreign.farm': (0, 0, OURS, 'Nobody is brought by force from abroad'), 'foreign.base': (0, 0, OURS, ''), 'foreign.arms': (0, 0, OURS, ''), 'foreign.build': (1000, 1000, OURS, ''), 'foreign.transport': (0, 0, OURS, ''), 'foreign.civil': (0, 0, OURS, ''), 'foreign_peace': (1000, 1000, OURS, ''),
'service.army': (560, 2250, 'data/world/army_sums.tsv', 'What stands under Nanking and Chungking: a third of the 1.7 million of 1936, and in 1939 what is left of 2,685,000 without Kwangsi, Yunnan, Shansi and the north-west. On paper; about half of them stand in the ranks'), 'service.air': (9, 14, OURS, ''), 'service.navy': (25, 9, OURS, ''),
'rm_per_worker': (120, 110, OURS, 'Old machines, many hands'), 'copper_home': (.05, .1, HB, 'Szechwan, Sikang and northern Yunnan'), 'copper_civil': (.35, .08, OURS, ''), 'rubber_civil': (.15, .1, OURS, ''),
'lean_ore': (1000, 1000, OURS, ''), 'lean_loss': (0, 0, OURS, ''), 'ore_per_steel': (1000, 700, OURS, 'In 1939 scrap and rails'), 'ore_flow': (0, 0, OURS, ''), 'ore_days': (60, 60, OURS, ''), 'rolled': (800, 800, OURS, ''), 'export_steel': (.02, .002, OURS, 'Hoops and nails for what is sold'),
'coal_railway': (225, 14, OURS, ''), 'coal_power': (780, 165, OURS, 'Power, mills, ships, cement'), 'coal_homes': (640, 215, HB, 'Free China 1939 in the south-west: homes 1,588 of 3,059 kt, the salt pans 1,216'), 'coal_export': (110, 0, HB, 'A million tonnes a year and more, half of it to Japan'), 'coal_per_steel': (2600, 3600, OURS, ''), 'mines_own_coal': (80, 80, OURS, ''),
'miners_per_mt': (300000, 420000, OURS, 'Small pits, baskets and backs'), 'steelmen_per_mt': (900000, 4000000, OURS, ''), 'chemists': (40000, 15000, OURS, ''), 'chemists_more': (2000, 2000, OURS, ''),
'refinery_avgas': (0, 0, OURS, ''), 'refinery_petrol': (180, 180, OURS, ''), 'refinery_diesel': (200, 200, OURS, ''), 'refinery_fueloil': (500, 500, OURS, ''),
'wagons': (15500, 2600, YB, 'Nanking\'s railways in 1935 without the South Manchurian; memory of the year book, to be looked up. 1939: ours'), 'locomotives': (1240, 260, YB, ''), 'wagon_turn': (6500, 8000, OURS, ''), 'loads_per_locomotive': (1900, 1400, OURS, ''), 'wagon_wear': (2600, 3000, OURS, ''), 'locomotive_wear': (2400, 3000, OURS, ''),
'loads_army': (3000, 1500, OURS, ''), 'loads_industry': (18000, 3500, OURS, 'The rivers carry more'), 'loads_food': (8000, 700, OURS, ''), 'coal_by_rail': (240, 90, OURS, ''), 'transport_workers': (4350, 2760, OURS, ''), 'farm_workers': (162000, 82000, OURS, ''), 'civil_workers': (24500, 12100, OURS, ''), 'civil_goods_1939': (82000, 9000, OURS, ''), 'steel_per_builder': (3, .6, OURS, ''), 'upkeep_steel': (9, .4, OURS, ''),
'new_men': (4000, 4000, OURS, ''), 'trained_reserve': (12000, 12000, OURS, ''), 'recruits_in_training': (0, 200, OURS, ''), 'cohort_fit': (330, 330, OURS, 'Of a class, thousandths. So many are never found: the registers were wrong, and who could pay stayed at home'), 'floor_grow_least': (150, 150, OURS, ''),
'grain_need': (8900, 4950, OURS, 'Rice, wheat, barley, millet, kaoliang and maize to eat, for seed and beasts: what was harvested, in a mean year'), 'grain_head': (21, 21, OURS, ''), 'harvest': (106400, 60900, HB, 'Mean of 1931 to 1937 in all of China without Manchuria, seven grains; 1939 the fifteen provinces: rice 38,182 and wheat 9,909 kt, the others by their share before the war (data/world/china_harvest_years.tsv)'),
'nitrogen_to_powder': (0, 0, OURS, 'The fields get what they have always got'), 'farm_diesel_least': (0, 0, OURS, 'Not a machine on the fields'), 'farm_diesel_loss': (0, 0, OURS, ''),
'petrol_home_army': (.5, .8, OURS, ''), 'diesel_home_army': (.05, .1, OURS, ''), 'petrol_air_force': (.1, .15, OURS, ''), 'avgas_training': (.4, .25, OURS, ''), 'fueloil_navy': (2, .1, OURS, ''), 'diesel_navy': (.1, .05, OURS, ''), 'petrol_civil': (11, 1.7, HB, '50 million gallons came in a year before the war, 20 in the war, for all of China'), 'diesel_civil': (5, .5, OURS, ''), 'fueloil_civil': (19, .1, OURS, 'Mills and ships at Shanghai'),
'squadrons_fighters': (90, 95, OURS, ''), 'squadrons_heavy_fighters': (0, 0, OURS, ''), 'squadrons_bombers': (40, 45, OURS, ''), 'squadrons_dive_bombers': (90, 10, OURS, ''), 'squadrons_transports': (12, 12, OURS, ''),
'idle': (4500, 2500, OURS, 'Nobody has counted them'), 'reserve': (3000, 2500, OURS, 'Those who were drilled in their villages'), 'reserve_served': (300, 150, OURS, 'Soldiers were hired and stayed; there is no reserve'), 'officers': (32000, 90000, OURS, ''), 'reserve_officers': (6000, 9000, OURS, ''), 'cadets': (500, 2600, OURS, ''), 'officers_other': (0, 0, OURS, ''), 'officers_lost': (30, 900, OURS, ''),
'class_serving': (20, 500, OURS, ''), 'class_age': (14, 14, OURS, ''), 'peace_strength': (820, 700, OURS, ''), 'ration_at': (1000, 1000, OURS, ''),
'export_free': (900, 650, OURS, '1939: the rest pays Moscow\'s credits in tungsten, wool and tea'), 'export_dumped': (900, 900, OURS, ''), 'free_metals': (900, 900, OURS, ''), 'free_food': (950, 900, OURS, ''), 'free_fibres': (950, 900, OURS, ''), 'free_rest': (900, 900, OURS, ''), 'swap_dearer': (1200, 1200, OURS, ''),
**{f'swap_{k}': (v, v, OURS, '') for k, v in (('food', 200), ('fibres', 200), ('ore', 0), ('oil', 300), ('metals', 100), ('rubber', 0), ('rest', 500))},
'exchange': (560, 160, MEM, 'Gold, silver and money abroad. 379 million dollars at the end of June 1937 (A. N. Young, China and the Helping Hand); January 1936 and September 1939 ours'), 'exchange_kept': (200, 90, OURS, 'What stands behind the notes'),
'abroad_metals': (3.5, .3, OURS, ''), 'abroad_food': (12, .5, YB, 'Rice, wheat, sugar, flour'), 'abroad_fibres': (7, 1.4, OURS, 'Cotton, wool, cloth'), 'abroad_rest': (22, 2.2, OURS, 'Machines, chemicals, paper, tobacco'), 'abroad_grows': (0, 0, OURS, ''),
'soldier_costs': (34, 15, OURS, 'A soldier\'s pay is ten yuan and a half a month, less his food; so that the forces cost what the budgets say'), 'fort_costs': (150, 80, OURS, ''), 'credit': (8, 30, OURS, 'The four banks take the loans and print'),
}
WAR36 = {'loads_army': (14000, OURS, ''), 'petrol_home_army': (1.2, OURS, ''), 'diesel_home_army': (.2, OURS, ''), 'petrol_civil': (6, OURS, ''), 'diesel_civil': (3, OURS, ''), 'fueloil_civil': (6, OURS, ''), 'soldier_costs': (20, OURS, 'The dollar buys more of them'), 'credit': (25, OURS, '')}

R36 = [  # mines oremines steelworks synthetic refinery buna smelters powder floor
('north', 'Hopei and Shantung', 500, 60, 60, 0, 0, 0, 0, 60, 220), ('shansi', 'Shansi', 105, 60, 110, 0, 0, 0, 0, 130, 25), ('yangtze', 'Shanghai and the lower Yangtze', 60, 560, 300, 500, 500, 500, 500, 280, 545), ('centre', 'Hupeh, Hunan and Honan', 240, 320, 480, 100, 0, 0, 500, 360, 105), ('south', 'Kwangtung and Kwangsi', 15, 0, 10, 200, 0, 0, 0, 90, 75), ('west', 'Szechwan and Yunnan', 80, 0, 40, 200, 500, 500, 0, 80, 30)]
R39 = [('west', 'Szechwan and Sikang', 480, 500, 780, 640, 0, 500, 500, 640, 560), ('yunnan', 'Yunnan and Kweichow', 80, 200, 170, 100, 0, 500, 500, 110, 150), ('centre', 'Hunan, Kwangsi and Kiangsi', 260, 200, 50, 160, 0, 0, 0, 150, 190), ('northwest', 'Shensi, Kansu and Honan', 180, 100, 0, 100, 1000, 0, 0, 100, 100)]

T = [('central', 'Central division', 9800, 1800, 12, 'rifle=2700 mg=254 mortar=30 at_gun=2 field_gun=3 truck=5', 0, 'As Su found them in 1938'),
('reorganised', 'Division after the German plan', 11400, 2350, 26, 'rifle=3800 mg=410 mortar=24 at_gun=4 field_gun=12 truck=60', 0, ''),
('provincial', 'Division of a province', 9000, 1100, 9, 'rifle=2550 mg=140 mortar=14 field_gun=1 truck=2', 0, 'Szechwan\'s, Kwangtung\'s, the old armies of the north: under Nanking\'s orders, fed by it, and led by whoever led them before'),
('brigade', 'Independent brigade', 4800, 300, 8, 'rifle=1700 mg=88 mortar=8 truck=1', 0, ''),
('cavalry', 'Cavalry division', 3200, 3000, 14, 'rifle=1800 mg=72 mortar=6 truck=2', 0, ''),
('mechanised', 'Mechanised division', 11000, 300, 30, 'rifle=4500 mg=380 mortar=36 at_gun=12 field_gun=24 truck=450', 0, 'The 200th'),
('tanks', 'Armoured regiment', 2600, 0, 30, 'rifle=700 mg=90 light_tank=110 carrier=30 truck=350', 0, ''),
('corps', 'Artillery of the ministry', 5000, 2500, 20, 'rifle=2500 mg=60 at_gun=24 field_gun=12 heavy_howitzer=12 truck=120 tractor=24', 0, 'Ours'), ('flak', 'Anti-aircraft regiments', 3000, 0, 16, 'rifle=1200 mg=70 flak_heavy=8 flak_light=40 truck=70', 0, 'Ours')]
ARMY36 = {'central': 14, 'reorganised': 8, 'provincial': 18, 'brigade': 4, 'cavalry': 5, 'mechanised': 0, 'tanks': 0, 'corps': 3, 'flak': 2}
ARMY39 = {'central': 87, 'reorganised': 0, 'provincial': 101, 'brigade': 8, 'cavalry': 8, 'mechanised': 1, 'tanks': 1, 'corps': 9, 'flak': 6}

births = {1896: 14200, 1897: 14300, 1898: 14400, 1899: 14400, 1900: 14300, 1901: 14600, 1902: 14700, 1903: 14800, 1904: 14900, 1905: 15000, 1906: 15100, 1907: 15200, 1908: 15300, 1909: 15300, 1910: 15400, 1911: 15300, 1912: 15400, 1913: 15500, 1914: 15600, 1915: 15700, 1916: 15800, 1917: 15900, 1918: 15900, 1919: 16000, 1920: 16000, 1921: 16000, 1922: 16100, 1923: 16200, 1924: 16300, 1925: 16300}
def serving(early):
    def f(b):
        fit = births[b] * 1000 * .33
        return int(0 if b > 1919 else fit * .9 if early else fit * (.93 if b <= 1908 else .9))        # who is never to be had, and who is in another army; in 1939 the occupied half of the country too
    return f

R1936 = [  # tonnes in thousands and pieces a month, prices in Reichsmark
('steel', 'Steel from Britain, Belgium, Germany and Japan', 'steel', 42, 150, 950, '', MEM, 'Some 500 to 600 kt of iron and steel in 1936'), ('scrap_in', 'Scrap and pig iron', 'ore', 4, 60, 950, '', OURS, ''), ('ore_japan', 'Iron ore for Japan', 'ore', -62, 22, 900, '', 'JP_USSBS36', '31 per cent of the 4,023 kt that Japan brought in in 1936, by contracts of 1913 and later; iron in the ore'),
('petrol', 'Petrol from America and the Indies', 'petrol', 12.5, 72, 1000, '', HB, '50 million gallons a year before the war'), ('gasoil', 'Gas oil', 'diesel', 5.5, 46, 1000, '', OURS, 'Kerosene for the lamps, 110 million gallons, is counted with other goods'), ('fueloil', 'Fuel oil', 'fueloil', 22, 28, 1000, '', OURS, ''), ('avgas', 'Aviation spirit', 'avgas', .55, 140, 1000, '', OURS, ''),
('rubber', 'Rubber', 'rubber', .25, 900, 1000, '', OURS, ''), ('aluminium', 'Light metal and parts for aircraft', 'aluminium', .03, 2600, 1000, '', OURS, ''), ('copper', 'Copper', 'copper', .5, 470, 1000, '', OURS, ''), ('powder', 'Powder and explosives', 'explosive', .12, 2500, 800, '', OURS, ''), ('rice', 'Rice and wheat', 'grain', 45, 85, 1000, '', MEM, 'A year of good harvests: some 540 kt; 2,100 in 1935'),
('trucks', 'Lorries from America', 'lorry', 250, 7200, 1000, '', 'data/world/china_arms_in.tsv', '3,230 lorries and tractors in 1936'), ('trucks_out', 'Lorries for trade and the provinces', 'lorry', -175, 0, 0, '', OURS, ''),
('mg_in', 'Machine guns from Brno and Liège', 'zb26', 330, 640, 700, '', 'CN_FALKENHAUSEN', 'How many a month is ours; 11,829 came from three countries in the first year and a half of the war (CN_ZHANG)'), ('guns_in', 'Field guns', 'bofors75', 3, 17000, 500, '', OURS, 'For tungsten'), ('at_in', 'Anti-tank guns from Germany', 'pak37cn', 7, 5700, 500, '', OURS, 'For tungsten'), ('flak_in', '20 mm guns', 'aa20cn', 5, 6500, 600, '', OURS, ''), ('heavy_in', 'Heavy howitzers from Germany', 'sfh18cn', 1, 60000, 500, '', OURS, ''),
('planes_in', 'Fighters from America and Italy', 'hawk3', 5, 74000, 1000, '', OURS, ''), ('bombers_in', 'Bombers from America, Italy and Germany', 'martin', 1.5, 260000, 900, '', OURS, ''), ('trainers_in', 'Trainers', 'fleet', 5, 26000, 1000, '', OURS, ''),
]
R1939 = [
('steel', 'Steel over Haiphong and Rangoon', 'steel', 2.2, 220, 1000, '', WAY, 'How the tonnes of data/world/china_in.tsv divide by goods is ours, here and below'), ('copper', 'Copper', 'copper', .3, 520, 1000, '', OURS, ''), ('powder', 'Powder and explosives', 'explosive', .55, 2600, 800, '', WAY, 'On the railway from Haiphong until June 1940, then on the road'), ('rubber', 'Tyres', 'rubber', .15, 1000, 1000, '', OURS, ''), ('aluminium', 'Light metal and parts for aircraft', 'aluminium', .006, 3000, 1000, '', OURS, ''),
('petrol', 'Petrol by the railway and the road', 'petrol', 2.4, 160, 1000, '', WAY, 'A quarter of what goes over the road to Burma (frus1940v04: d737)'), ('gasoil', 'Gas oil', 'diesel', .7, 110, 1000, '', OURS, ''), ('fueloil', 'Fuel oil', 'fueloil', .25, 80, 1000, '', OURS, ''), ('avgas', 'Aviation spirit, on camels too', 'avgas', .5, 260, 700, '', OURS, ''),
('trucks', 'Lorries from America', 'lorry', 330, 7200, 900, '', WAY, '2,669 went from Rangoon to Lashio from February 1939 to October 1940; those of Haiphong are ours'), ('trucks_out', 'Lorries that are worn out, and those of trade', 'lorry', -230, 0, 0, '', OURS, 'The road eats them'),
('moscow_fighters', 'Fighters from the Soviet Union', 'i16cn', 13, 0, 0, '', 'data/world/china_arms_in.tsv', 'Some 1,000 aircraft from October 1937 to June 1941, most of them by 1939. On credit, paid later in tungsten, wool and tea'), ('moscow_bombers', 'Bombers from the Soviet Union', 'sbcn', 5, 0, 0, '', 'data/world/china_arms_in.tsv', ''), ('moscow_guns', 'Field guns from the Soviet Union', 'bofors75', 10, 0, 0, '', 'data/world/china_arms_in.tsv', 'By sea to Rangoon in October 1939, over the desert in 1941; how many is ours'), ('moscow_mg', 'Machine guns from the Soviet Union', 'zb26', 180, 0, 0, '', OURS, ''),
('trainers_in', 'Trainers from America', 'fleet', 4, 26000, 1000, '', OURS, ''),
]
def scale(i, *points): return [(f'route.{i}', m, v, '', s, '') for m, v, s in points]
IRON = 'Grenades and mortar bombs of cast iron, and cartridges: far less steel to a tonne than in the shells of others'
C36 = [('steel_shell', '1936-01', 1300, '', OURS, IRON), ('copper_shell', '1936-01', 130, '', OURS, ''), ('productivity', '1936-01', 1000, '', OURS, ''), ('money', '1936-01', 1000, '', 'CN_FAPI', '29.75 cents to the yuan until March 1938'), ('power', '1936-01', 1000, '', OURS, ''), ('power', '1937-06', 1120, '', OURS, ''),
('harvest', '1935-10', 1000, '', HB, ''), ('harvest', '1936-10', 1060, '', MEM, 'The best for years; how good is ours'), ('harvest', '1937-10', 960, '', OURS, ''),
('income', '1936-01', 33, 'MRM', MEM, '555 million yuan for the forces in the year to June 1937 (A. N. Young)'), ('income', '1937-01', 38, 'MRM', MEM, ''), ('exports', '1936-01', 40, 'MRM', MEM, '706 million yuan in 1936, 838 in 1937 (Maritime Customs)'), ('exports', '1936-11', 50, 'MRM', MEM, ''), ('exports', '1937-06', 60, 'MRM', MEM, ''),
('invisibles', '1936-01', 1, 'MRM', OURS, 'What Germany lends for arms'), ('invisibles_free', '1936-01', 26, 'MRM', MEM, 'What Chinese abroad send home, some 320 million yuan in 1936, silver sold to America, less interest'), ('invisibles_free', '1936-07', 34, 'MRM', OURS, 'So that the reserve is there that there was. Put in, not found'), ('invisibles_free', '1937-06', 38, 'MRM', OURS, ''),
*scale('ore_japan', ('1936-01', 1000, 'JP_USSBS36'), ('1937-06', 700, 'JP_USSBS36')), *scale('rice', ('1936-01', 1300, MEM), ('1936-09', 700, MEM), ('1937-06', 1500, MEM))]
C39 = [('steel_shell', '1939-09', 1000, '', OURS, IRON), ('copper_shell', '1939-09', 100, '', OURS, ''), ('productivity', '1939-09', 1000, '', OURS, ''), ('productivity', '1941-12', 930, '', OURS, 'Bombs, worn tools, hungry men'), ('money', '1939-09', 1000, '', OURS, 'Set anew: 6 to 7 cents a yuan in September 1939, on the free market'), ('money', '1940-06', 830, '', MEM, ''), ('money', '1941-08', 800, '', MEM, 'Held by the funds of London and Washington'), ('power', '1939-09', 1000, '', OURS, ''), ('power', '1941-12', 1180, '', OURS, ''),
('harvest', '1939-10', 1000, '', HB, 'Rice 38,182 kt and wheat 9,909 in the fifteen provinces'), ('harvest', '1940-10', 868, '', HB, '30,943 and 10,056'), ('harvest', '1941-10', 855, '', HB, '32,176 and 8,256. What came of it in Honan is in the record'),
('income', '1939-09', 50, 'MRM', MEM, 'The forces took three fifths of all that was spent; in marks ours, for the money melts'), ('income', '1941-12', 62, 'MRM', OURS, ''), ('exports', '1939-09', 7.5, 'MRM', OURS, 'Tungsten, tin, antimony, tung oil, tea, bristles: Free China\'s part, by our reckoning'), ('exports', '1940-07', 5.5, 'MRM', OURS, ''), ('exports', '1941-12', 5.5, 'MRM', OURS, ''),
('invisibles', '1939-09', 2.5, 'MRM', OURS, 'Moscow\'s credits, for what has no route of its own'), ('invisibles', '1941-07', 0, 'MRM', OURS, ''), ('invisibles_free', '1939-09', 2.7, 'MRM', OURS, 'What Chinese abroad send, and the loans: 25 million dollars on tung oil, 20 on tin, 25 and 50 in 1940, and ten million pounds of London (CN_CHENKP)'), ('invisibles_free', '1940-10', 4.6, 'MRM', OURS, ''), ('invisibles_free', '1941-06', 7.2, 'MRM', OURS, ''),
*[r for i in ('steel', 'copper', 'powder', 'rubber', 'petrol', 'gasoil', 'fueloil') for r in scale(i, ('1939-09', 1000, WAY), ('1940-05', 1250, WAY), ('1940-06', 1000, WAY), ('1940-07', 550, WAY), ('1940-08', 90, WAY), ('1940-10', 200, WAY), ('1940-11', 600, WAY), ('1941-02', 850, WAY), ('1941-05', 1200, WAY), ('1941-08', 1000, WAY), ('1941-11', 1700, WAY))], *scale('avgas', ('1939-09', 1000, OURS), ('1940-08', 500, OURS), ('1941-06', 900, OURS), ('1941-12', 1300, OURS)),
*[r for i in ('trucks', 'trucks_out') for r in scale(i, ('1939-09', 1000, WAY), ('1940-08', 200, WAY), ('1940-12', 700, WAY), ('1941-06', 1700, WAY), ('1941-11', 2300, WAY))],
*[r for i in ('moscow_fighters', 'moscow_bombers') for r in scale(i, ('1939-09', 1000, OURS), ('1940-01', 500, OURS), ('1940-10', 200, OURS), ('1941-02', 1500, 'CN_CHUIKOV'), ('1941-05', 600, OURS), ('1941-07', 0, WAY))], *[r for i in ('moscow_guns', 'moscow_mg') for r in scale(i, ('1939-09', 600, OURS), ('1939-11', 1500, OURS), ('1940-03', 300, OURS), ('1941-02', 2000, 'CN_CHUIKOV'), ('1941-07', 0, WAY))]]

DIAL = {'front.east': 500, 'front.west': 50, 'front.north': 250, 'front.south': 150, 'front.home': 50, 'protect': 300, 'freeexport': 900, 'term': 36, 'courses': 0, 'week': 60, 'money': 1000, 'oldest': 1914, 'abroad.arms': 60,
    'fuel.petrol.air': 20, 'fuel.diesel.army': 60, 'fuel.diesel.navy': 20, 'fuel.diesel.civil': 920, 'fuel.fueloil.navy': 90, 'fuel.fueloil.civil': 910, 'release': 0, 'spares': 60,
    'invest.synthetic': 40, 'invest.refinery': 20, 'invest.buna': 0, 'invest.smelters': 0, 'invest.oremines': 20}
DIAL36 = {**DIAL, 'callup.army': 6200, 'callup.air': 60, 'callup.navy': 60, 'youngest': 1916, 'cadets': 500, 'shells.small': 560, 'shells.light': 330, 'shells.heavy': 10, 'shells.armour': 0, 'shells.flak': 10, 'shells.bombs': 90, 'abroad.food': 200, 'abroad.fibres': 130, 'abroad.ore': 160, 'abroad.oil': 120, 'abroad.metals': 60, 'abroad.rubber': 10, 'abroad.rest': 260,
    'fuel.petrol.army': 60, 'fuel.petrol.civil': 920, 'invest.mines': 200, 'invest.steelworks': 80, 'invest.powder': 60, 'invest.floor': 580}
DIAL39 = {**DIAL, 'callup.army': 38000, 'callup.air': 250, 'callup.navy': 60, 'youngest': 1921, 'oldest': 1903, 'cadets': 2600, 'freeexport': 650, 'shells.small': 300, 'shells.light': 650, 'shells.heavy': 10, 'shells.armour': 0, 'shells.flak': 0, 'shells.bombs': 40, 'abroad.food': 20, 'abroad.fibres': 130, 'abroad.ore': 60, 'abroad.oil': 330, 'abroad.metals': 100, 'abroad.rubber': 30, 'abroad.rest': 270,
    'fuel.petrol.army': 480, 'fuel.petrol.civil': 500, 'invest.mines': 260, 'invest.steelworks': 130, 'invest.synthetic': 160, 'invest.powder': 90, 'invest.floor': 340}
LATER36 = [('1936-12-01', 'youngest', 1917, '', OURS, '')]
LATER39 = [('1939-09-02', 'steel.export', 12, '', OURS, 'Hoops for the tea chests: --fit leaves nothing for them'), ('1940-01-01', 'youngest', 1922, '', OURS, ''), ('1941-01-01', 'youngest', 1923, '', OURS, ''), ('1939-09-01', 'callup.army', 38000, '', OURS, 'Those who stayed. Nearly two million a year were taken by the lists; what became of most of them stands in the record')]
FIRST36 = {'steel.ammo': 40, 'steel.guns': 14, 'steel.tanks': 1, 'steel.trucks': 1, 'steel.planes': 6, 'steel.ships': 40, 'steel.rail': 100, 'steel.civil': 520, 'steel.building': 277, 'steel.export': 1, 'floor.ammo': 24, 'floor.guns': 10, 'floor.tanks': 1, 'floor.trucks': 1, 'floor.planes': 7, 'floor.ships': 8, 'floor.rail': 9, 'floor.civil': 940, 'comb': 0}
FIRST39 = {'steel.ammo': 440, 'steel.guns': 130, 'steel.tanks': 1, 'steel.trucks': 1, 'steel.planes': 10, 'steel.ships': 4, 'steel.rail': 20, 'steel.civil': 200, 'steel.building': 154, 'steel.export': 40, 'floor.ammo': 190, 'floor.guns': 70, 'floor.tanks': 1, 'floor.trucks': 1, 'floor.planes': 24, 'floor.ships': 4, 'floor.rail': 7, 'floor.civil': 703, 'comb': 0}

def hist(early):
    h = []
    def s(k, a, b, v, unit, src, note=''): h.append((k, a, b, v, unit, src, note))
    spans = [(1936, '1936-01', '1936-12'), (1937, '1937-01', '1937-06')] if early else [(1939, '1939-09', '1939-12'), (1940, '1940-01', '1940-12'), (1941, '1941-01', '1941-12')]
    coal, steel = {1936: 2180, 1937: 2300, 1939: 465, 1940: 480, 1941: 545}, {1936: 4.2, 1937: 4.6, 1939: .17, 1940: .25, 1941: .42}
    bought, sold = {1936: 58.4, 1937: 66, 1939: 9.5, 1940: 7.5, 1941: 10}, {1936: 43.8, 1937: 58, 1939: 7.5, 1940: 6.2, 1941: 5.5}
    for yy, a, b in spans:
        r = range(M.index(a), M.index(b) + 1)
        s('made.coal', a, b, coal[yy], 'kt', HB if not early else MEM); s('steel', a, b, steel[yy], 'kt', MEM); s('imports', a, b, bought[yy], 'MRM', MEM if early else OURS); s('exports', a, b, sold[yy], 'MRM', MEM if early else OURS)
        for k, what, src in (('kind.rifle', ('zhongzheng',), ZH if yy > 1936 else 'data/world/arms_made.tsv'), ('kind.mg', ('zb26',), ZH), ('kind.mortar', ('mortar82', 'type28'), ZH), ('kind.fighter', ('hawk3',), OURS)): s(k, a, b, sum(made[w][i] for w in what for i in r) / len(r), 'pieces', src)
        s('ammo', a, b, sum(kt[i] for i in r) / len(r), 'kt', ZH if yy > 1936 else OURS)
    for m, v, src in ((('1936-12', 830, OURS), ('1937-06', 948, MEM)) if early else (('1940-12', 125, OURS), ('1941-11', 150, OURS))): s('exchange', m, m, v, 'MRM', src)
    for m, v in ((('1937-06', .62),) if early else (('1940-12', 2.45), ('1941-12', 2.55))): s('service.army', m, m, v, 'million', OURS)
    return h

if __name__ == '__main__':
  for start in ('1939-09-01', '1936-01-01'):
    early = start == '1936-01-01'
    c = Country(ROOT, 'CN', start, like='1936-01-01')
    first, when = (0, M[:18]) if early else (AT, M[AT:])
    c.designs(models(early), 'Models that China has, buys or builds. Columns as in data/nation/designs.tsv. Written by tools/nation/country_CN.py. Prices in Reichsmark by likeness to German ones: all ours; stock and fielded: on the first day, after data/world/division_types.tsv, ours where nothing else stands.')
    own = {k: (v[0 if early else 1], v[2], v[3]) for k, v in S.items()}
    known = {r['key'] for r in read(ROOT + '/data/nation/1936-01-01/start.tsv')[1]}
    war = WAR36 if early else {}
    for r in read(ROOT + '/data/nation/1936-01-01/start.tsv')[1]:
        k = r['key']
        if k.startswith('war.'): own[k] = (*war[k[4:]][:2], war[k[4:]][2] or 'Once war has come') if k[4:] in war else (*own[k[4:]][:2], 'As in peace' if early else 'It is war') if k[4:] in own else own.get(k, (r['value'], 'borrowed', ''))
    own['norm.synthetic'], own['norm.powder'] = (.25, OURS, ''), (.28, OURS, '')
    beside = {k: own.pop(k) for k in list(own) if k not in known}
    c.begin(own, [(['lead_*', 'floor_grow_most', 'floor_move_*'], 1, 'nothing')], f'China on {start}{"" if early else ", what Chungking held of it"}. Written by tools/nation/country_CN.py; keys as in data/nation/1936-01-01/start.tsv. source: a key of sources.tsv of the country; ours; borrowed: Germany\'s figure.')
    c.extra([(k, v[0], '', v[1], L, v[2]) for k, v in beside.items()] + [('buys_in_war', 1, '', OURS, L, 'Whatever still gets through'), ('called_at', 20, '', OURS, L, ''), ('called_most', 900 if early else 50, 'thousand', OURS, L, 'Whom one can feed on the way'), ('recall_ready', 1, '', OURS, L, ''), ('stores_bought', 0, '', OURS, L, ''), ('flight', 20 if early else 3, 'MRM', OURS, L, 'What leaves in a month when the yuan is dearer or cheaper by the whole of its worth than it was in history'),
        ('home_prices', 1000, '', OURS, L, ''), ('week_usual', 60, '', OURS, L, 'Ten hours, and a day off when there is a feast'), ('trucks_home', 25, '', OURS, L, 'Little of the country has ever seen a lorry'), ('gold_from', 1, '', OURS, L, ''), ('trains_usual', 10, '', OURS, L, ''), ('war.trains_usual', 60, '', OURS, L, ''), ('from_land', 60, 'thousand', OURS, L, 'More would come than there is work for'), ('by_region', 1, '', OURS, L, ''), ('fit_until', 193707 if early else 194201, '', OURS, L, 'How far out/economy --fit follows the lists')])
    c.regions(R36 if early else R39, 'Where China works, in thousandths of the whole: ours, by the coal fields, the arsenals (data/world/china_arsenals.tsv) and the mills of Shanghai.' if early else 'Where Free China works, in thousandths of the whole: coal by the handbook of 1943, the arsenals round Chungking; the rest ours.')
    routes = R1936 if early else R1939
    c.routes(routes, 'What China buys and sells, thousand tonnes a month, weapons in pieces; below nothing: it is delivered out of the stores. price: Reichsmark a tonne or a piece, 0: on credit. free: thousandths to be paid in gold or money that is taken everywhere.', dials=[r[0] for r in routes])
    c.curves(C36 if early else C39, start[:7])
    c.types([(*t[:6], (ARMY36 if early else ARMY39)[t[0]], t[7]) for t in T], 'Kinds of division as the works see them, after data/world/division_types.tsv. start: how many on the first day under Nanking or Chungking (data/world/units_*.tsv).', turns={'provincial': 'central', 'central': 'reorganised', 'brigade': 'central'}, armoured=('mechanised', 'tanks'), infantry=('central', 'reorganised', 'provincial'), bodies=('brigade', 'tanks', 'corps', 'flak'))
    c.pipeline([(p, m, v, 'kt', OURS, L, n) for p, m, v, n in ((('mines', '1936-07', 40, ''), ('mines', '1937-02', 50, ''), ('steelworks', '1936-11', .3, '')) if early else (('mines', '1940-06', 15, ''), ('mines', '1941-02', 80, ''), ('steelworks', '1940-04', .08, 'Works from Hanyang, carried up the river and set up again near Chungking'), ('steelworks', '1941-03', .16, ''), ('synthetic', '1940-03', .35, 'Stills in the sugar country of Szechwan'), ('synthetic', '1941-02', .5, ''), ('refinery', '1941-04', .9, 'Yumen')))], 'Works on the way on the first day: ours, so that the coal, steel and spirit of the years come out.')
    c.cohorts(births, serving(early), 'Births by year: nobody counted them. Ours, some 36 in a thousand people. serving: never to be had, or in the army of a governor: ours.', OURS)
    c.choices(DIAL36 if early else DIAL39, {k: v[first:] for k, v in made.items()}, when, FIRST36 if early else FIRST39, LATER36 if early else LATER39)
    if early: c.called([('1937-07-07', k, v, '', OURS, n) for k, v, n in (('callup.army', 90000, 'Those who reached a division and stayed'), ('week', 66, 'By lamp light, in caves later'), ('callup.air', 300, ''), ('oldest', 1903, ''), ('youngest', 1920, ''), ('fuel.petrol.army', 380, ''), ('fuel.petrol.civil', 600, ''), ('fuel.diesel.army', 200, ''), ('fuel.diesel.civil', 780, ''), ('abroad.arms', 300, ''), ('abroad.rest', 120, ''))])
    def need(day, front, *v): return [(day, f'need.{front}.{k}', x, '', OURS, 'For the run without a map: the front' if k == 'shells' else '') for k, x in zip(('shells', 'petrol', 'diesel', 'avgas', 'dead', 'hurt', 'trucks', 'planes', 'guns'), v)]
    def parts(day, front): return [(day, f'need.{front}.part_{k}', v, '', OURS, '') for k, v in (('small', 330), ('light', 610), ('heavy', 25), ('armour', 5), ('flak', 5), ('bombs', 25))]
    NEVER = 'The day of history. In the game it comes with its cause'
    if early: c.events([('1937-07-07', 'war', 1, '', 'CN_BRIDGE', NEVER, '', '', 'Japan')] + [('1937-08-25', f'route.{i}', 0, '', 'CN_WAR', 'The coast is shut to Chinese ships; what comes over Hong Kong goes on', '', '', 'Japan') for i in ('ore_japan', 'fueloil')] + parts('1937-08-13', 'east') + need('1937-08-13', 'east', 60, 60, 8, 25, 26000, 38000, 60, 45, 25) + need('1938-11-01', 'east', 26, 45, 5, 14, 11000, 16000, 40, 14, 6))
    else: c.events([('1939-09-01', 'war', 1, '', 'CN_WAR', 'It is war since 7 July 1937', '', '', 'Japan')] + parts('1939-09-01', 'east') + need('1939-09-01', 'east', 24, 42, 5, 11, 15000, 22000, 40, 13, 6) + need('1940-02-01', 'east', 20, 38, 4, 9, 10000, 15000, 35, 9, 5) + need('1940-05-01', 'east', 27, 42, 5, 11, 15000, 22000, 40, 14, 7) + need('1940-11-01', 'east', 20, 30, 4, 6, 9000, 14000, 30, 7, 5) + need('1941-09-01', 'east', 26, 40, 4, 8, 13000, 19000, 35, 9, 6))
    c.history(hist(early), 'What history made, a month. Rifles, machine guns and mortars of 1939 to 1941 by the archives of the arsenals; how a year divides into months is ours.')
    c.names('How the books of China are written. rate: yuan for a Reichsmark on the first day.', land='China', people='Chinese men and women', books='China', money='yuan', bank='The Central Bank of China', boats='Submarines', builders='Builders', rate=1.34 if early else 5.9,
        **{'office.army': 'Ministry of War', 'office.arms': 'Ordnance Office', 'office.air': 'Commission on Aeronautical Affairs', 'office.labour': 'Conscription Office' if not early else 'Ministry of Industries', 'office.fuel': 'National Resources Commission', 'office.rail': 'Ministry of Railways' if early else 'Ministry of Communications'})
    if os.path.exists(ROOT + '/data/countries/CN/record.tsv'): c.record({'China', 'CN', ''}, start[:7], '1939-08' if early else '9999')
    print(f'CN {start}: {c.borrowed} rows of start.tsv borrowed')
