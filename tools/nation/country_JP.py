# Japan from 1 January 1936, in peace, and from 1 September 1939, in its war with China: data/countries/JP/economy/ (country.py). Run: country_JP.py ROOT. Both starts come out of the same lists.
# The war in China does not end the peace of these books, as Ethiopia did not end Italy's: it eats shells, petrol, lorries and men (rows away.*) and keeps reservists under arms (recall). The war with
# America, Britain or the Netherlands does: then the routes over the sea are shut, and the oil is what is in the tanks.
# Japan proper alone. Korea, Formosa and Manchuria come by routes that are paid in yen, because Japan rules there; who dug and grew it, and on what terms, is in the record and in the names of the report.
# Koreans brought over for mines and building from the autumn of 1939 on are in the curve `foreign`, by the calendar, in nobody's hand.
# Money: a Reichsmark is 0.40 dollars; the yen 3.45 to the dollar until October 1939, then 4.27 (Policy::money).
from country import *
import sys

ROOT = sys.argv[1]
OURS, L, US, MEM, ARMS, OIL = 'ours', 'low', 'JP_USSBS36', 'memory', 'ussbs64', 'JP_OILYEARS'
M = months('1936-01', 72)                                       # to December 1941
AT = M.index('1939-09')

D = [  # id, name, kind, shop, from, price, steel, aluminium, rubber, build, learn, (stock, fielded) of 1936, of 1939, source, note
('type38', 'Type 38 and Type 99 rifles', 'rifle', 'guns', '1930-01', 60, 20, 0, 0, 0, 0, (900000, 500000), (700000, 1000000), OURS, 'The Type 99 from 1941 on'),
('type92', 'Type 92, 96 and 11 machine guns', 'mg', 'guns', '1930-01', 700, 95, 0, 0, 0, 0, (6000, 16000), (8000, 32000), OURS, ''),
('knee', 'Grenade dischargers and mortars', 'mortar', 'guns', '1930-01', 380, 75, 0, 0, 0, 0, (4000, 6000), (6000, 22000), OURS, ''),
('type41', 'Regimental and battalion guns', 'infantry_gun', 'guns', '1914-01', 5200, 1900, 0, 0, 0, 0, (300, 900), (300, 2000), OURS, '75 mm Type 41, 70 mm Type 92'),
('type94at', '37 mm gun Type 94', 'at_gun', 'guns', '1935-06', 5600, 1100, 0, 0, 0, 40, (20, 40), (80, 560), 'data/world/arms_made.tsv', 'About 3,400 in all'),
('type38f', '75 mm field guns', 'field_gun', 'guns', '1914-01', 17000, 7500, 0, 0, 0, 0, (1500, 900), (1200, 1900), OURS, 'Types 38, 90, 94 and 95, and the 105 mm howitzer Type 91'),
('type96h', '150 mm and 105 mm heavy guns', 'heavy_howitzer', 'guns', '1915-01', 62000, 30000, 0, 0, 0, 0, (250, 200), (260, 560), OURS, 'Types 4, 92 and 96'),
('siege_jp', 'Fortress and siege guns', 'siege_gun', 'guns', '1914-01', 190000, 110000, 0, 0, 0, 0, (200, 150), (200, 160), OURS, ''),
('type98', '20 mm and 25 mm guns', 'flak_light', 'guns', '1936-06', 14000, 2300, 0, 0, 0, 100, (0, 40), (120, 520), OURS, ''),
('type88', '75 mm gun Type 88', 'flak_heavy', 'guns', '1928-01', 38000, 14000, 0, 0, 0, 0, (60, 190), (80, 480), OURS, ''),
('type95l', 'Type 95 light tank and tankettes', 'light_tank', 'tanks', '1934-06', 42000, 5600, 0, 20, 0, 0, (120, 330), (260, 900), 'data/world/arms_made.tsv', 'With the 843 tankettes Type 94'),
('type97', 'Type 89 and Type 97 medium tanks', 'medium_tank', 'tanks', '1931-01', 118000, 15000, 0, 60, 0, 40, (80, 210), (90, 420), 'JP_CHIHA', ''),
('type1at', 'Type 1 gun tank', 'assault_gun', 'tanks', '1941-10', 125000, 15500, 0, 60, 0, 150, (0, 0), (0, 0), OURS, ''),
('type92c', 'Armoured cars', 'carrier', 'tanks', '1932-01', 30000, 4500, 0, 120, 0, 0, (20, 120), (30, 190), OURS, ''),
('type98t', 'Gun tractors', 'tractor', 'trucks', '1930-01', 24000, 6000, 0, 120, 0, 0, (150, 700), (300, 2200), OURS, ''),
('type94t', 'Lorries', 'truck', 'trucks', '1930-01', 7200, 3000, 0, 170, 0, 0, (1500, 5000), (4000, 22000), 'ussbs64', 'Every lorry of the country is made or put together here'),
('ki27', 'Ki-10, A4N and Ki-27', 'fighter', 'planes', '1935-01', 72000, 4200, 1500, 40, 0, 0, (60, 380), (140, 420), OURS, ''),
('a5m', 'A5M', 'fighter', 'planes', '1936-09', 78000, 4400, 1700, 40, 0, 80, (0, 0), (90, 260), 'JP_ZERO', ''),
('a6m', 'A6M and Ki-43', 'fighter', 'planes', '1940-06', 98000, 4800, 2300, 45, 0, 130, (0, 0), (0, 0), 'JP_ZERO', ''),
('ki21', 'Ki-21 and older army bombers', 'bomber', 'planes', '1935-01', 260000, 12500, 6000, 140, 0, 0, (30, 230), (70, 300), OURS, ''),
('g3m', 'G3M and G4M', 'bomber', 'planes', '1936-06', 290000, 13500, 7000, 150, 0, 150, (0, 40), (60, 250), OURS, ''),
('d3a', 'Dive and torpedo bombers', 'dive_bomber', 'planes', '1935-01', 125000, 7000, 3000, 60, 0, 80, (30, 170), (90, 340), OURS, 'D1A, B4Y, B5N, D3A, Ki-30, Ki-51'),
('ki57', 'Transports', 'transport_plane', 'planes', '1935-01', 200000, 10000, 5000, 120, 0, 0, (0, 20), (10, 60), OURS, ''),
('ki15', 'Scouts, seaplanes and trainers', 'other_plane', 'planes', '1934-01', 46000, 3300, 900, 35, 0, 0, (120, 620), (300, 1500), OURS, ''),
('sensuikan', 'Submarine', 'submarine', 'ships', '1930-01', 5600000, 2300000, 9000, 2500, 13, 0, (0, 58), (0, 57), 'data/world/ships_1936-01-01.tsv', 'Large ones, for the ocean; price ours'),
('kuchikukan', 'Warships and merchant ships', 'warship', 'ships', '1930-01', 13000000, 21000000, 30000, 6000, 13, 0, (0, 150), (0, 160), 'data/world/ships_1936-01-01.tsv', 'A destroyer\'s price, as in Germany; battleships, carriers and freighters in the same measure'),
('loco', 'Locomotive', 'locomotive', 'rail', '1930-01', 170000, 90000, 0, 0, 0, 0, (0, 0), (0, 0), 'borrowed', ''),
('wagon', 'Goods wagon', 'wagon', 'rail', '1930-01', 6000, 8000, 0, 0, 0, 0, (0, 0), (0, 0), 'borrowed', ''),
# Models that no plan of these books has; he can order them once they are developed (data/research).
('type47', '47 mm gun Type 1', 'at_gun', 'guns', '1942-01', 9500, 1900, 0, 0, 0, 60, (0, 0), (0, 0), 'JP_CHIHA', ''),
('type3at', 'Gun tank with the 75 mm Type 3', 'tank_hunter', 'tanks', '1944-01', 150000, 18500, 0, 60, 0, 150, (0, 0), (0, 0), OURS, ''),
('civil', 'Goods for civilians', 'civil_goods', 'civil', '1930-01', 1000, 900, 2, 0, 0, 0, (0, 0), (0, 0), 'borrowed', 'One piece is a thousand marks of goods; more cotton and wood in it than iron'),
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
made = {                                                        # data/world/arms_made.tsv, by the month there; what it does not have is ours
'type38': y(45000, 75000, 150000, 230000, 340000, 680000), 'type92': y(2600, 4300, 9000, 14000, 21000, 29000), 'knee': y(1500, 2600, 7000, 9500, 13000, 17000), 'type41': y(130, 150, 170, 290, 470, 640),
'type94at': y(264, 288, 300, 516, 852, 1188), 'type38f': y(230, 260, 300, 480, 780, 980), 'type96h': y(40, 52, 56, 90, 150, 200), 'siege_jp': y(4, 4, 4, 4, 5, 6), 'type98': since(y(20, 60, 140, 260, 480, 800), '1936-06'), 'type88': y(50, 70, 110, 180, 260, 330),
'type95l': y(240, 260, 210, 180, 305, 625), 'type97': y(30, 45, 48, 125, 315, 595), 'type1at': since(y(0, 0, 0, 0, 0, 10), '1941-10'), 'type92c': y(20, 30, 40, 40, 30, 20),
'type98t': y(180, 260, 500, 700, 900, 1100), 'type94t': y(10000, 18000, 21000, 30000, 38056, 46389),
'ki27': y(260, 330, 480, 720, 760, 420), 'a5m': since(y(30, 150, 260, 300, 160, 0), '1936-09', '1940-08'), 'a6m': since(y(0, 0, 0, 0, 90, 660), '1940-06'), 'ki21': y(130, 170, 420, 620, 610, 620), 'g3m': since(y(25, 110, 290, 370, 400, 841), '1936-06'), 'd3a': y(150, 190, 560, 720, 780, 760), 'ki57': y(6, 11, 50, 90, 130, 160), 'ki15': y(580, 550, 1141, 1647, 1838, 1627),
'sensuikan': y(4, 6, 3, 3, 5, 9), 'kuchikukan': y(27, 34, 33, 28, 30, 33), 'loco': y(130, 170, 230, 290, 330, 360), 'wagon': y(3000, 4200, 5600, 6400, 7000, 7600),
}
kt = spread({1936: 11, 1937: 24, 1938: 72, 1939: 84, 1940: 101, 1941: 88}, M)                # shells and cartridges of the army (ussbs64: 5 to 72 kt a year) and, ours, bombs and the navy's
TANKS, PLANES, GUNS = ('type95l', 'type97', 'type1at'), ('ki27', 'a5m', 'a6m', 'ki21', 'g3m', 'd3a', 'ki57', 'ki15'), ('type94at', 'type38f', 'type96h', 'siege_jp', 'type98', 'type88')

S = {
'stock.coal': (900, 1300, US, '698 kt in April 1936, 1,145 in April 1939'), 'stock.ore': (3900, 5900, US, 'Iron in ore, scrap and pig iron: 3,387 kt of scrap in April 1936, 4,821 in April 1939'), 'stock.steel': (420, 520, OURS, ''), 'stock.copper': (22, 55, OURS, ''), 'stock.aluminium': (3, 8, OURS, ''), 'stock.rubber': (14, 18, OURS, ''), 'stock.explosive': (9, 24, OURS, ''),
'stock.avgas': (60, 170, OURS, 'How the oil in store divides is ours: 4,500 kt in 1936, 7,000 in 1939 (accounts.tsv: stock.oil), more than half of it the navy\'s'), 'stock.petrol': (380, 560, OURS, ''), 'stock.diesel': (420, 620, OURS, ''), 'stock.fueloil': (3640, 5650, OURS, ''), 'stock.grain': (9300, 10800, OURS, 'Rice and barley on the farms and in the storehouses, some weeks after the harvest and before it'),
'shells.small': (17, 26, OURS, 'Shells: 110 and 190 kt of the army (ours, before the 250 of January 1941), and the navy\'s bombs'), 'shells.light': (48, 82, OURS, ''), 'shells.heavy': (32, 58, OURS, ''), 'shells.armour': (1, 2, OURS, ''), 'shells.flak': (6, 11, OURS, ''), 'shells.bombs': (14, 26, OURS, ''),
'capacity.mines': (3430, 4420, US, '41,803 kt in the year 1936, 52,409 in 1939'), 'capacity.oremines': (30, 46, OURS, 'Iron in the ore: 620 kt of ore a year in 1936, 840 in 1939'), 'capacity.steelworks': (475, 690, US, '6,153 kt a year of open hearths in 1937, 600 of electric furnaces; what they reached is less'),
'capacity.synthetic': (3, 11, OURS, 'Fushun shale is Manchuria\'s and comes by a route'), 'capacity.refinery': (36, 36, OURS, 'Own crude alone: 350 kt a year. What is refined of crude from abroad comes in as products, by the routes'), 'capacity.buna': (.01, .01, OURS, 'None yet'), 'capacity.smelters': (.5, 2.5, US, '5,707 t in the year 1936, 29,559 in 1939, 71,740 in 1941'), 'capacity.powder': (2.4, 5.2, OURS, ''),
'floor.ammo': (6, 34, OURS, 'From what was made, as all floors here'), 'floor.guns': (3, 11, OURS, ''), 'floor.tanks': (1.9, 3.3, OURS, ''), 'floor.trucks': (8, 21, OURS, 'Every lorry of the country, not the army\'s alone'), 'floor.planes': (15, 56, OURS, ''), 'floor.ships': (44, 52, OURS, ''), 'floor.rail': (6, 11, OURS, ''), 'floor.civil': (190, 180, OURS, ''),
'men.farm': (6500, 5900, 'WP_JPCENSUS', 'Census of 1930: 14.1 million on farms, 7.5 of them women; how men and women divide by branch is ours, here and below'), 'men.base': (640, 1010, OURS, 'Mines, iron, chemicals and power'), 'men.arms': (980, 1850, OURS, 'Metal, machines, ships, aircraft, instruments'), 'men.build': (1050, 1000, OURS, ''), 'men.transport': (1150, 1200, OURS, ''), 'men.civil': (7000, 6100, OURS, 'What is left: textiles, trade, offices, service'),
'women.farm': (7300, 7500, 'WP_JPCENSUS', ''), 'women.base': (75, 120, OURS, 'Women worked underground until 1933, and again from 1939 on'), 'women.arms': (110, 330, OURS, ''), 'women.build': (60, 70, OURS, ''), 'women.transport': (80, 110, OURS, ''), 'women.civil': (4300, 4300, OURS, 'The mills before all'),
'service.army': (238, 555, OURS, 'The classes with the colours and the career soldiers; who was called back for China is in the rows recall: 240 thousand together in 1936, 1,249 in 1939 (data/world/army_sums.tsv)'), 'service.air': (25, 60, OURS, 'The army\'s airmen, counted here apart from it'), 'service.navy': (99, 180, MEM, ''),
'rm_per_worker': (190, 200, OURS, 'Small workshops, old machines, many hands, long days'), 'copper_home': (6.5, 8.8, MEM, 'Ashio, Besshi, Hitachi'), 'copper_civil': (7, 8, OURS, ''), 'rubber_civil': (2.7, 1.2, OURS, ''),
'lean_ore': (1000, 1000, OURS, 'Everybody\'s'), 'ore_per_steel': (900, 900, OURS, 'Iron in ore, scrap and pig iron bought or dug, over steel made; the rest is scrap of the works\' own'), 'ore_flow': (0, 0, OURS, ''), 'ore_days': (60, 60, OURS, ''), 'rolled': (760, 760, OURS, ''), 'export_steel': (45, 55, OURS, 'To Manchuria and China, for railways and works there'),
'coal_railway': (300, 400, OURS, ''), 'coal_power': (2420, 2620, OURS, 'Industry, gas, bunkers of ships, cement, and power where the rivers do not give it'), 'coal_homes': (290, 280, OURS, 'Most hearths burn charcoal and wood'), 'coal_export': (166, 141, US, '1,988 kt in 1936, 1,689 in 1939'), 'coal_per_steel': (1350, 1350, OURS, ''), 'mines_own_coal': (60, 60, OURS, ''),
'miners_per_mt': (75000, 78000, US, '338 thousand for 55.6 million tonnes in 1941 was far more a head; here by the month and with the men above ground'), 'steelmen_per_mt': (330000, 330000, OURS, ''), 'chemists': (330000, 420000, OURS, ''), 'chemists_more': (15000, 15000, OURS, ''),
'refinery_avgas': (20, 20, OURS, ''), 'refinery_petrol': (240, 240, OURS, ''), 'refinery_diesel': (230, 230, OURS, ''), 'refinery_fueloil': (430, 430, OURS, ''),
'wagons': (72000, 88000, MEM, 'State railways, 15 tonnes each, on narrow gauge'), 'locomotives': (3900, 4500, MEM, ''), 'wagon_turn': (4200, 4400, OURS, 'Short ways, and quick'), 'loads_per_locomotive': (4600, 4700, OURS, ''), 'loads_army': (9000, 30000, OURS, ''), 'loads_industry': (260000, 330000, OURS, 'Much goes by coasting ships, which these books do not have'), 'loads_food': (110000, 115000, OURS, ''), 'coal_by_rail': (450, 450, OURS, 'The rest by coasters round the islands'),
'transport_workers': (1230, 1310, OURS, ''), 'farm_workers': (13800, 13400, 'WP_JPCENSUS', ''), 'civil_workers': (11300, 10400, OURS, ''), 'civil_goods_1939': (76000, 70000, OURS, ''), 'steel_per_builder': (40, 45, OURS, ''), 'upkeep_steel': (40, 48, OURS, ''), 'new_men': (3000, 3000, OURS, ''), 'trained_reserve': (90000, 90000, OURS, ''), 'recruits_in_training': (0, 0, OURS, ''), 'cohort_fit': (400, 400, OURS, ''),
'floor_grow_least': (1500, 1500, OURS, ''), 'grain_need': (1260, 1310, OURS, 'Rice, barley and wheat to eat, for seed, sake and fodder: harvests and what came in, some 15.2 Mt a year'), 'grain_head': (17.5, 17.5, OURS, ''), 'harvest': (11600, 13800, MEM, '8,625 kt of rice in 1935, 9,880 in 1938, and 3 million of barley and wheat'), 'nitrogen_to_powder': (40, 40, OURS, ''), 'farm_diesel_least': (900, 900, OURS, 'Hardly a machine on the fields: men, women and oxen'), 'farm_diesel_loss': (20, 20, OURS, ''),
'petrol_home_army': (2.5, 6, OURS, ''), 'diesel_home_army': (1, 3, OURS, ''), 'petrol_air_force': (1, 3, OURS, ''), 'avgas_training': (5, 12, OURS, ''), 'fueloil_navy': (100, 145, OURS, 'More than a million tonnes a year, exercises and what is lost by evaporation with them'), 'diesel_navy': (6, 10, OURS, ''), 'petrol_civil': (62, 42, OURS, 'On tickets since May 1938'), 'diesel_civil': (46, 42, OURS, 'Fishing boats and ships'), 'fueloil_civil': (195, 185, OURS, ''),
'squadrons_fighters': (420, 760, OURS, ''), 'squadrons_heavy_fighters': (0, 0, OURS, ''), 'squadrons_bombers': (290, 640, OURS, ''), 'squadrons_dive_bombers': (190, 400, OURS, ''), 'squadrons_transports': (20, 70, OURS, ''),
'idle': (780, 250, OURS, 'The count of 1936 has 340 thousand; those who went home to the village are not in it'), 'reserve': (900, 700, OURS, 'Men of the second reserve, taken but never trained'), 'reserve_served': (1950, 1500, OURS, 'accounts.tsv: reserve.trained, and those of them who are in China'), 'officers': (13500, 24000, OURS, 'The army\'s career officers'), 'reserve_officers': (28000, 60000, OURS, ''), 'cadets': (1100, 2600, OURS, ''), 'officers_other': (60, 90, OURS, ''), 'officers_lost': (40, 110, OURS, ''),
'class_serving': (110, 420, OURS, 'Of 630 thousand who are looked at: a sixth taken in 1935, half in 1938'), 'class_age': (11, 11, OURS, 'Two years with the colours'), 'peace_strength': (560, 760, OURS, 'The mean of its divisions'), 'ration_at': (1000, 1000, OURS, ''),
'export_free': (760, 520, OURS, 'What did not go to Manchuria and occupied China, which paid in yen (accounts.tsv: exports.bloc)'), 'export_dumped': (700, 700, OURS, ''), 'free_metals': (900, 900, OURS, ''), 'free_food': (250, 200, OURS, 'Rice comes from Korea and Formosa'), 'free_fibres': (950, 930, OURS, 'Cotton from America and India, wool from Australia'), 'free_rest': (650, 700, OURS, 'Machine tools'), 'swap_dearer': (1200, 1200, OURS, ''),
**{f'swap_{k}': (v, v, OURS, '') for k, v in (('food', 700), ('fibres', 100), ('ore', 350), ('oil', 60), ('metals', 150), ('rubber', 0), ('rest', 400))},
'exchange': (1062, 460, 'BMS41', '425 million dollars of gold at the end of 1935; in September 1939 164 and, ours, what lay in New York'), 'exchange_kept': (400, 300, OURS, 'What the Bank of Japan will not touch'), 'abroad_metals': (11, 20, OURS, 'Tin, lead, zinc, nickel, manganese'), 'abroad_food': (11, 11, OURS, 'Sugar, soya, salt'), 'abroad_fibres': (56, 38, OURS, 'Cotton for 850 million yen in 1936, for 460 in 1939; wool, pulp'), 'abroad_rest': (30, 46, OURS, 'Machines, timber, phosphates'), 'abroad_grows': (300, 100, OURS, ''),
'soldier_costs': (150, 170, OURS, 'So that the forces cost what the budgets say'), 'fort_costs': (400, 400, OURS, ''), 'credit': (30, 60, OURS, 'The Bank takes the loans'),
'foreign.farm': (0, 0, OURS, 'Koreans brought over since the autumn of 1939 (JP_LABOUR): how they divide between trades is ours, here and below'), 'foreign.base': (640, 640, OURS, 'Coal and metal mines first'), 'foreign.arms': (80, 80, OURS, 'Ironworks'), 'foreign.build': (260, 260, OURS, 'Dams, harbours, airfields'), 'foreign.transport': (20, 20, OURS, ''), 'foreign.civil': (0, 0, OURS, ''), 'foreign_peace': (1000, 1000, OURS, 'All of them are counted, in peace as in war'),
}
WAR = {
'export_steel': (55, OURS, ''), 'coal_power': (2350, OURS, ''), 'loads_army': (60000, OURS, ''), 'petrol_home_army': (12, OURS, ''), 'diesel_home_army': (8, OURS, ''), 'petrol_air_force': (6, OURS, ''), 'avgas_training': (14, OURS, ''), 'fueloil_navy': (300, OURS, 'The fleet at war: some 3.6 million tonnes in 1942 (memory)'), 'diesel_navy': (22, OURS, ''),
'petrol_civil': (14, OURS, ''), 'diesel_civil': (18, OURS, ''), 'fueloil_civil': (30, OURS, ''), 'copper_civil': (2, OURS, ''), 'copper_home': (9, OURS, ''), 'rubber_civil': (1, OURS, ''),
'squadrons_fighters': (1100, OURS, ''), 'squadrons_heavy_fighters': (0, OURS, ''), 'squadrons_bombers': (800, OURS, ''), 'squadrons_dive_bombers': (600, OURS, ''), 'squadrons_transports': (150, OURS, ''),
}
R = [  # mines oremines steelworks synthetic refinery buna smelters powder floor
('kyushu', 'Kyushu and Yamaguchi', 700, 0, 440, 500, 200, 500, 100, 350, 130), ('kinki', 'Osaka and Kobe', 0, 50, 275, 100, 150, 500, 150, 250, 300), ('chubu', 'Nagoya and the Japan Sea coast', 0, 50, 20, 0, 350, 0, 450, 150, 180), ('kanto', 'Tokyo and Yokohama', 0, 100, 190, 100, 250, 0, 200, 200, 330), ('north', 'Hokkaido and the north', 300, 800, 75, 300, 50, 0, 100, 50, 60)]

T = [('infantry', 'Infantry division', 25200, 8200, 22, 'rifle=11500 mg=620 mortar=330 infantry_gun=36 at_gun=12 field_gun=36 truck=60', 13, 'Four regiments, which marches'),
('triangular', 'Division of three regiments', 15500, 4500, 20, 'rifle=8800 mg=470 mortar=270 infantry_gun=27 at_gun=12 field_gun=36 truck=120', 0, 'From 1938 on'),
('reserve', 'Reserve division', 21000, 6500, 16, 'rifle=9500 mg=420 mortar=200 infantry_gun=30 at_gun=6 field_gun=36 truck=50', 0, 'Men of thirty and more, called up for China'),
('mixed', 'Independent mixed brigade', 5100, 700, 14, 'rifle=3900 mg=180 mortar=110 infantry_gun=6 field_gun=12 truck=20', 1, 'To hold down railways'),
('tank', 'Tank division, 1942', 10500, 0, 30, 'rifle=5000 mg=300 mortar=60 at_gun=18 field_gun=36 flak_light=18 medium_tank=160 light_tank=80 carrier=40 truck=900 tractor=90', 0, 'Until then the tanks stood in regiments'),
('tanks', 'Tank regiment', 850, 0, 26, 'rifle=300 mg=60 medium_tank=30 light_tank=14 truck=70', 3, ''),
('corps', 'Artillery of the armies', 7000, 2500, 14, 'rifle=4500 mg=60 heavy_howitzer=36 truck=90 tractor=60', 5, 'Ours'), ('flak', 'Anti-aircraft command', 4500, 0, 14, 'rifle=2800 mg=80 flak_heavy=40 flak_light=24 truck=70', 4, 'Ours'), ('garrison', 'Border garrison', 7000, 500, 12, 'rifle=5000 mg=220 mortar=60 field_gun=24 siege_gun=4 truck=30', 0, 'In the works on the Soviet border')]
ARMY36 = {'infantry': 17, 'triangular': 0, 'reserve': 0, 'mixed': 2, 'tank': 0, 'tanks': 3, 'corps': 6, 'flak': 4, 'garrison': 4}
ARMY39 = {'infantry': 20, 'triangular': 11, 'reserve': 10, 'mixed': 20, 'tank': 0, 'tanks': 8, 'corps': 14, 'flak': 11, 'garrison': 8}
WAYS = dict(turns={'infantry': 'triangular', 'reserve': 'triangular'}, armoured=('tanks', 'tank'), infantry=('triangular', 'infantry', 'mixed', 'reserve'), since={'triangular': '1938-04-01', 'tank': '1942-06-01', 'reserve': '1937-08-01'}, bodies=('corps', 'flak', 'garrison', 'mixed', 'tanks'))

births = {1891: 1087, 1892: 1207, 1893: 1178, 1894: 1209, 1895: 1246, 1896: 1282, 1897: 1334, 1898: 1370, 1899: 1387, 1900: 1421, 1901: 1502, 1902: 1511, 1903: 1490, 1904: 1440, 1905: 1453, 1906: 1394, 1907: 1614, 1908: 1663, 1909: 1694, 1910: 1713, 1911: 1748, 1912: 1738, 1913: 1757, 1914: 1808, 1915: 1799, 1916: 1805, 1917: 1812, 1918: 1792, 1919: 1779, 1920: 2026, 1921: 1991, 1922: 1969, 1923: 2043, 1924: 1999, 1925: 2086}
def serving(start):
    def f(b):
        fit = births[b] * 1000 * .4
        if start == '1936-01-01': return int(0 if b > 1914 else fit * .78 if b >= 1900 else fit * .85)          # most were never taken: they are counted as not to be had
        return int(0 if b > 1918 else fit * .72 if b >= 1900 else fit * .85)
    return f

ROUTES = [  # tonnes and pieces a month, prices in Reichsmark
('coal_china', 'Coking coal from North China', 'coal', 190, 14, 0, '', US, '6,163 kt of coal came in all in 1936, 10,123 in 1940; 96 per cent of the coking coal of 1941 from North China'), ('coal_manchuria', 'Coal from Manchuria and Karafuto', 'coal', 290, 13, 0, '', US, 'How what came in divides is ours. Who dug it at Fushun is in the record'), ('coal_indochina', 'Coal from Tonkin', 'coal', 33, 20, 600, '', US, ''),
('scrap', 'Scrap from America', 'ore', 125, 60, 1000, '', US, '1,497 kt in the year 1936, 2,420, 1,358, 2,555, 1,391, 203'), ('ore_malaya', 'Iron ore from Malaya and the Philippines', 'ore', 120, 26, 900, '', US, 'Iron in the ore: 56 per cent of 4,023 kt in 1936'), ('ore_china', 'Iron ore from the Yangtze and Korea', 'ore', 75, 22, 100, '', US, '37 per cent of 4,023 kt in 1936; half of it from China in 1941'),
('pig_india', 'Pig iron from India', 'ore', 27, 75, 800, '', US, '1,131 kt of pig iron in 1937, a quarter from India'), ('pig_manchuria', 'Pig iron from Manchuria and Korea', 'ore', 50, 68, 0, '', US, '71 per cent of it from Manchuria in 1941'), ('steel', 'Steel from America and Germany', 'steel', 25, 170, 850, '', OURS, ''),
('oil_america', 'Fuel oil and crude from California', 'fueloil', 205, 26, 1000, '', OIL, '4,740 kt of oil of all kinds in 1936, 5,080 in 1940; how it divides is ours. Three quarters of it American'), ('petrol_america', 'Petrol from California', 'petrol', 52, 60, 1000, '', OIL, ''), ('gasoil_america', 'Gas oil from California', 'diesel', 52, 42, 1000, '', OURS, ''), ('avgas_america', 'Aviation spirit from America', 'avgas', 6, 135, 1000, '', OURS, 'The best of it stopped in August 1940; the next best went on'),
('oil_indies', 'Oil from the Indies and Borneo', 'fueloil', 62, 28, 900, '', OIL, '14.6 per cent of the worth of 1940'), ('petrol_indies', 'Petrol from the Indies', 'petrol', 17, 62, 900, '', OURS, ''), ('shale', 'Shale oil from Fushun, oil from Sakhalin', 'fueloil', 22, 40, 100, '', OURS, 'For the navy'),
('copper', 'Copper from America', 'copper', 3.7, 480, 1000, '', MEM, '44 kt in 1936, 145 in 1940'), ('rubber', 'Rubber from Malaya and the Indies', 'rubber', 5.2, 900, 900, '', MEM, '62 kt in 1936; from Indochina and Siam in 1941'), ('bauxite', 'Aluminium from Canada and Switzerland', 'aluminium', .9, 1500, 1000, '', MEM, 'Bauxite for its own smelters is counted with metals'),
('rice_colonies', 'Rice from Korea and Formosa', 'grain', 171, 95, 0, '', 'JP_RICE', '2,050 kt in 1936. What it left those who had grown it to eat is in the record'), ('rice_south', 'Rice from Indochina, Siam and Burma', 'grain', 5, 80, 700, '', 'JP_RICE', 'More than a million tonnes a year from 1940 on'), ('wheat', 'Wheat from Australia and Canada', 'grain', 26, 72, 900, '', MEM, ''),
('trucks_out', 'Lorries for trade and Manchuria', 'type94t', -560, 0, 0, '', OURS, 'Four fifths of what is made in peace, a third in the war with China'),
]
SEA = ['coal_indochina', 'scrap', 'ore_malaya', 'pig_india', 'steel', 'oil_america', 'petrol_america', 'gasoil_america', 'avgas_america', 'oil_indies', 'petrol_indies', 'copper', 'rubber', 'bauxite', 'wheat']                # what America, Britain or the Netherlands sell, or let pass
def scale(i, *points): return [(f'route.{i}', m, v, '', s, '') for m, v, s in points]
OILS = ('oil_america', 'petrol_america', 'gasoil_america')
EXPORTS = {'1936-01': 152, '1936-06': 160, '1936-12': 186, '1937-06': 194, '1938-02': 158, '1938-08': 162, '1939-02': 190, '1939-09': 230, '1940-03': 222, '1940-10': 214, '1941-03': 186, '1941-08': 128, '1941-12': 110}
CURVES = [('productivity', '1936-01', 1000, '', OURS, ''), ('productivity', '1939-09', 1000, '', OURS, ''), ('productivity', '1941-06', 1000, '', OURS, ''),
('money', '1936-01', 1000, '', 'BMS41', 'The yen against the dollar: 29 cents'), ('money', '1939-10', 1000, '', 'BMS41', ''), ('money', '1939-11', 808, '', 'BMS41', '23.44 cents, once it was tied to the dollar and no longer to the pound'),
*[('power', m, v, '', OURS, 'Coal for industry and power, thousandths of the first day\'s: so that what came in is burnt' if m == '1936-01' else '') for m, v in (('1936-01', 1000), ('1937-06', 1140), ('1938-06', 1240), ('1939-06', 1430), ('1940-06', 1560), ('1941-06', 1480))],
('foreign', '1936-01', 0, 'thousand', OURS, 'Koreans had come for wages before; they are in the other rows'), ('foreign', '1939-10', 4, 'thousand', 'JP_LABOUR', 'Brought over by quota and pressure, held by contract and by the police'), ('foreign', '1940-04', 36, 'thousand', 'JP_LABOUR', '39 thousand by the end of March 1940; less those who died, fled or were sent home, ours'), ('foreign', '1941-04', 74, 'thousand', 'JP_LABOUR', ''), ('foreign', '1941-12', 110, 'thousand', 'JP_LABOUR', ''),
*[('harvest', f'{yy}-10', round(v / f), '', MEM, f'{v} kt of rice, barley and wheat') for yy, v, f in ((1935, 11600, 11.6), (1936, 13151, 11.6), (1937, 13178, 11.6), (1938, 12870, 11.6), (1939, 14025, 11.6), (1940, 13021, 11.6), (1941, 11753, 11.6))],
*[('income', m, v, 'MRM', MEM, n) for m, v, n in (('1936-01', 65, 'Army and navy: 1,078 million yen in the year 1936, 3,278, 5,979, 6,156, 7,963, 12,515 (accounts.tsv: budget.forces)'), ('1937-04', 90, ''), ('1937-09', 260, ''), ('1938-06', 350, ''), ('1939-06', 370, ''), ('1940-06', 470, ''), ('1941-04', 640, ''), ('1941-10', 760, ''))],
*[('exports', m, v, 'MRM', MEM, '2,693 million yen in 1936, 3,175, 2,690, 3,576, 3,656, 2,651, with the yen bloc' if m == '1936-01' else '') for m, v in EXPORTS.items()],
*[('invisibles', m, v, 'MRM', OURS, n) for m, v, n in (('1936-01', 26, 'What Japan lent Manchuria and spent in China in yen'), ('1938-01', 44, ''), ('1940-01', 60, ''))],
*[('invisibles_free', m, v, 'MRM', OURS, n) for m, v, n in (('1936-01', 14, 'Freight, silk on commission, what emigrants send home, and gold out of the mines of Japan and Korea, some 60 million dollars a year: so that the Bank has the gold that it had (BMS41). Put in, not found'), ('1937-01', 8, ''), ('1938-01', 40, 'The gold of the people is bought up'), ('1939-06', 38, ''), ('1940-06', 36, ''), ('1941-08', 2, 'Its money in America, Britain and the Indies is frozen'))],
*[r for i in OILS for r in scale(i, ('1936-01', 960, OIL), ('1937-06', 1080, OIL), ('1938-06', 940, OIL), ('1939-04', 860, OIL), ('1939-12', 960, OIL), ('1940-07', 1220, OIL), ('1940-12', 1050, OIL), ('1941-05', 700, OURS), ('1941-07', 420, OURS), ('1941-08', 0, OIL))],
*scale('avgas_america', ('1936-01', 700, OURS), ('1938-06', 1600, OURS), ('1940-06', 3600, OURS), ('1940-09', 1500, 'JP_PEARL'), ('1941-07', 1100, OURS), ('1941-08', 0, OIL)), *[r for i in ('oil_indies', 'petrol_indies') for r in scale(i, ('1936-01', 1000, OURS), ('1940-06', 1000, OURS), ('1940-11', 1500, 'JP_BATAVIA'), ('1941-07', 1200, OURS), ('1941-08', 0, OIL))], *scale('shale', ('1936-01', 600, OURS), ('1939-06', 1000, OURS), ('1941-06', 1500, OURS)),
*scale('coal_china', ('1936-01', 900, US), ('1937-06', 950, US), ('1937-09', 500, OURS), ('1938-06', 1000, US), ('1939-06', 1500, US), ('1940-06', 1900, US), ('1941-06', 2050, US)), *scale('coal_manchuria', ('1936-01', 1000, US), ('1938-06', 1000, US), ('1939-06', 1150, US), ('1940-06', 1300, US), ('1941-06', 1000, US)), *scale('coal_indochina', ('1936-01', 1000, OURS), ('1940-06', 1000, OURS)),
*scale('scrap', ('1936-01', 1050, US), ('1936-09', 1000, US), ('1937-05', 1750, US), ('1938-02', 1050, US), ('1938-08', 820, US), ('1939-03', 1300, US), ('1939-08', 1850, US), ('1940-05', 1300, US), ('1940-10', 650, 'JP_PEARL'), ('1940-12', 160, US), ('1941-08', 60, US)), *scale('ore_malaya', ('1936-01', 1000, US), ('1937-06', 1450, US), ('1938-06', 1150, US), ('1939-06', 1650, US), ('1940-06', 1750, US), ('1941-05', 1100, US), ('1941-09', 260, US)),
*scale('ore_china', ('1936-01', 1000, US), ('1937-06', 700, US), ('1938-06', 330, US), ('1939-06', 720, US), ('1940-06', 1100, US), ('1941-06', 2100, US)), *scale('pig_india', ('1936-01', 1000, US), ('1939-06', 850, US), ('1941-03', 260, US), ('1941-08', 0, US)), *scale('pig_manchuria', ('1936-01', 900, US), ('1941-06', 1050, US)), *scale('steel', ('1936-01', 1000, OURS), ('1937-08', 2600, OURS), ('1938-06', 900, OURS), ('1940-10', 200, OURS), ('1941-08', 0, OURS)),
*scale('copper', ('1936-01', 1000, MEM), ('1937-06', 1800, MEM), ('1939-06', 2150, MEM), ('1940-06', 3500, MEM), ('1941-03', 1500, MEM), ('1941-08', 200, MEM)), *scale('rubber', ('1936-01', 1000, MEM), ('1938-06', 740, MEM), ('1939-06', 700, MEM), ('1940-06', 580, MEM), ('1941-06', 1100, MEM)), *scale('bauxite', ('1936-01', 900, MEM), ('1938-06', 1700, MEM), ('1940-06', 700, MEM), ('1941-08', 0, MEM)),
*scale('rice_colonies', ('1936-01', 1000, 'JP_RICE'), ('1938-06', 1150, 'JP_RICE'), ('1939-10', 600, 'JP_RICE'), ('1940-06', 330, 'JP_RICE'), ('1941-03', 480, 'JP_RICE')), *scale('rice_south', ('1936-01', 1000, 'JP_RICE'), ('1939-10', 2000, 'JP_RICE'), ('1940-04', 26000, 'JP_RICE'), ('1941-06', 25000, 'JP_RICE')), *scale('wheat', ('1936-01', 1000, MEM), ('1938-06', 300, MEM), ('1940-06', 700, MEM), ('1941-08', 0, MEM)),
*scale('trucks_out', ('1936-01', 1000, OURS), ('1937-06', 1700, OURS), ('1937-12', 1000, OURS), ('1939-06', 1500, OURS), ('1940-06', 1900, OURS), ('1941-06', 2100, OURS))]

RECALL = [('1936-01-01', 0, '', ''), ('1937-07-27', 150, 'Reservists for the war in China', ''), ('1937-09-10', 420, '950 thousand men in the army at the end of 1937 (memory)', ''), ('1937-12-10', 490, '', ''), ('1938-06-15', 580, 'For Hankow: 1,130 thousand by the end of the year', ''), ('1939-06-01', 660, '', ''), ('1939-09-01', 690, '1,249 thousand in all', ''), ('1940-06-01', 650, '', ''), ('1941-07-15', 1100, 'The special exercises of the Kwantung Army', ''), ('1941-11-01', 1430, '2,100 thousand by the end of the year (ussbs64)', '')]
def away(day, front, shells, petrol, diesel, avgas, dead, hurt, trucks, planes, guns, n=''): return [(day, f'away.{front}.{k}', v, '', OURS, n if k == 'shells' else '') for k, v in (('shells', shells), ('petrol', petrol), ('diesel', diesel), ('avgas', avgas), ('dead', dead), ('hurt', hurt), ('trucks', trucks), ('planes', planes), ('guns', guns))]
PART = [('1937-07-28', f'away.west.part_{k}', v, '', OURS, '') for k, v in (('small', 300), ('light', 350), ('heavy', 170), ('armour', 5), ('flak', 15), ('bombs', 160))]
OUT = [*away('1936-01-01', 'west', 0, 0, 0, 0, 0, 0, 0, 0, 0), *PART, *away('1937-07-28', 'west', 160, 380, 70, 120, 3600, 9000, 60, 30, 14, 'The war in China, beyond these books. Shells in tonnes a day, men a month: so that what is in store in 1941 is there (ussbs64). What it cost the Chinese is in the record'),
    *away('1938-06-01', 'west', 200, 620, 110, 190, 3200, 8000, 90, 34, 14), *away('1938-12-01', 'west', 110, 560, 100, 170, 1700, 4200, 80, 22, 7), *away('1939-06-01', 'west', 140, 620, 110, 210, 2600, 5600, 90, 34, 14, 'With the Khalkhin Gol'), *away('1939-10-01', 'west', 95, 560, 100, 160, 1700, 4200, 75, 20, 7), *away('1940-08-01', 'west', 85, 520, 95, 170, 1500, 3800, 70, 20, 6), *away('1941-06-01', 'west', 75, 480, 90, 150, 1200, 3200, 60, 16, 5)]
GREAT = ('United States', 'United Kingdom', 'Netherlands')
WARS = [*[('1941-12-08', 'war', 1, '', 'JP_PEARL', '', '', '', w) for w in GREAT], ('1949-12-31', 'war', 1, '', OURS, 'A war that history had only in August 1945: in the game it comes with its cause and not by this date', '', '', 'Soviet Union'),
    *[('1941-12-08', f'route.{i}', 0, '', OURS, '', '', '', 'United States') for i in SEA if i not in ('oil_indies', 'petrol_indies', 'rubber', 'ore_malaya', 'pig_india', 'coal_indochina')], *[('1941-12-08', f'route.{i}', 0, '', OURS, '', '', '', 'United Kingdom') for i in ('ore_malaya', 'pig_india', 'wheat', 'rubber')], *[('1941-12-08', f'route.{i}', 0, '', OURS, '', '', '', 'Netherlands') for i in ('oil_indies', 'petrol_indies')]]
ALONE = [('1941-12-08', f'need.south.{k}', v, '', OURS, 'For the run without a map: the south' if k == 'shells' else '') for k, v in (('shells', 120), ('petrol', 700), ('diesel', 260), ('avgas', 420), ('dead', 1800), ('hurt', 4000), ('tanks', 25), ('planes', 120), ('guns', 10), ('trucks', 90))] + [('1941-12-08', f'need.south.part_{k}', v, '', OURS, '') for k, v in (('small', 250), ('light', 280), ('heavy', 170), ('armour', 20), ('flak', 80), ('bombs', 200))]

DIAL = {'front.east': 50, 'front.west': 700, 'front.north': 150, 'front.south': 50, 'front.home': 50, 'callup.army': 9500, 'callup.air': 900, 'callup.navy': 1500, 'youngest': 1915, 'oldest': 1914, 'protect': 500, 'freeexport': 755, 'term': 24, 'cadets': 1100, 'courses': 0, 'spares': 80, 'week': 54, 'money': 1000,
    'shells.small': 260, 'shells.light': 300, 'shells.heavy': 190, 'shells.armour': 20, 'shells.flak': 60, 'shells.bombs': 170, 'abroad.food': 60, 'abroad.fibres': 380, 'abroad.ore': 120, 'abroad.oil': 170, 'abroad.metals': 100, 'abroad.rubber': 40, 'abroad.rest': 130, 'abroad.arms': 0,
    'fuel.petrol.army': 180, 'fuel.petrol.air': 40, 'fuel.petrol.civil': 780, 'fuel.diesel.army': 60, 'fuel.diesel.navy': 120, 'fuel.diesel.civil': 820, 'fuel.fueloil.navy': 380, 'fuel.fueloil.civil': 620, 'release': 45,
    'invest.mines': 420, 'invest.oremines': 60, 'invest.steelworks': 200, 'invest.synthetic': 40, 'invest.refinery': 20, 'invest.buna': 0, 'invest.smelters': 50, 'invest.powder': 60, 'invest.floor': 230}
LATER = [(d, k, v, '', s, n) for d, k, v, s, n in (
    ('1936-12-01', 'youngest', 1916, OURS, ''), ('1937-12-01', 'youngest', 1917, OURS, ''), ('1938-12-01', 'youngest', 1918, OURS, ''), ('1939-12-01', 'youngest', 1919, OURS, ''), ('1940-12-01', 'youngest', 1920, OURS, ''),
    ('1937-08-01', 'callup.army', 21000, OURS, ''), ('1938-12-01', 'callup.army', 26000, OURS, ''), ('1941-07-01', 'callup.army', 32000, OURS, ''), ('1938-01-01', 'callup.air', 2200, OURS, ''), ('1938-01-01', 'callup.navy', 3000, OURS, ''), ('1941-01-01', 'callup.navy', 7000, OURS, ''),
    ('1938-01-01', 'freeexport', 565, OURS, 'More and more of what is sold goes to Manchuria and China, for yen'), ('1939-09-01', 'freeexport', 510, OURS, ''), ('1938-01-01', 'cadets', 2600, OURS, ''), ('1938-05-01', 'fuel.petrol.civil', 560, 'JP_COTTON', 'Petrol on tickets'), ('1938-05-01', 'fuel.petrol.army', 380, OURS, ''),
    ('1937-09-15', 'abroad.fibres', 230, 'JP_COTTON', 'The licences: less cotton, more iron and machines'), ('1937-09-15', 'abroad.oil', 210, OURS, ''), ('1937-09-15', 'abroad.ore', 190, OURS, ''), ('1937-09-15', 'abroad.metals', 140, OURS, ''), ('1937-09-15', 'abroad.rest', 170, OURS, ''),
    ('1937-10-01', 'invest.floor', 330, OURS, ''), ('1937-10-01', 'invest.powder', 100, OURS, ''), ('1938-06-01', 'invest.smelters', 90, OURS, ''), ('1937-10-01', 'week', 58, OURS, 'Eleven hours a day in the arms works, two Sundays a month'), ('1939-10-25', 'money', 808, 'BMS41', 'The yen goes with the dollar, no longer with the pound'))]
FIRST36 = {'steel.ammo': 22, 'steel.guns': 14, 'steel.tanks': 4, 'steel.trucks': 14, 'steel.planes': 5, 'steel.ships': 150, 'steel.rail': 40, 'steel.civil': 390, 'steel.building': 240, 'steel.export': 90, 'floor.ammo': 45, 'floor.guns': 45, 'floor.tanks': 15, 'floor.trucks': 60, 'floor.planes': 90, 'floor.ships': 170, 'floor.rail': 40, 'floor.civil': 535, 'comb': 0}
FIRST39 = {'steel.ammo': 60, 'steel.guns': 40, 'steel.tanks': 10, 'steel.trucks': 30, 'steel.planes': 20, 'steel.ships': 160, 'steel.rail': 50, 'steel.civil': 230, 'steel.building': 280, 'steel.export': 90, 'floor.ammo': 130, 'floor.guns': 100, 'floor.tanks': 25, 'floor.trucks': 90, 'floor.planes': 200, 'floor.ships': 150, 'floor.rail': 45, 'floor.civil': 260, 'comb': 4000}

def fiscal(v): return [(v[i] * 9 + v[i - 1] * 3) / 12 if i else v[i] * (0.75 + 0.25 * .9) for i in range(6)]                 # years from April to March, set to calendar years
def hist(first):
    h = []
    def s(k, a, b, v, unit, src, note=''):
        if a >= first: h.append((k, a, b, v, unit, src, note))
    steel, coal, coalin, alu = fiscal([5217, 5798, 6461, 6693, 6855, 6837]), fiscal([41803, 45258, 48684, 52409, 57309, 55602]), fiscal([6163, 6360, 6493, 8285, 10123, 9585]), fiscal([5.7, 14, 20.7, 29.6, 40.9, 71.7])
    imports, exports = [2764, 3783, 2663, 2918, 3453, 2899], [2693, 3175, 2690, 3576, 3656, 2651]
    for n, yy in enumerate(range(1936, 1942)):
        a, b, i = f'{yy}-01', f'{yy}-12', n * 12
        if a < first < b: a = first
        if a < first: continue
        r = range(M.index(a), M.index(b) + 1)
        s('steel', a, b, steel[n] / 12, 'kt', US); s('made.coal', a, b, coal[n] / 12, 'kt', US); s('imported.coal', a, b, coalin[n] / 12, 'kt', US); s('made.aluminium', a, b, alu[n] / 12, 'kt', US)
        rate = 1.38 if yy < 1940 else 1.71
        s('imports', a, b, imports[n] / rate / 12, 'MRM', MEM); s('exports', a, b, exports[n] / rate / 12, 'MRM', MEM)
        for k, what, src in (('tanks', TANKS, 'data/world/arms_made.tsv'), ('aircraft', PLANES, 'data/world/arms_made.tsv'), ('kind.truck', ('type94t',), 'data/world/arms_made.tsv'), ('kind.field_gun', ('type38f',), OURS), ('kind.at_gun', ('type94at',), 'data/world/arms_made.tsv'), ('kind.fighter', ('ki27', 'a5m', 'a6m'), OURS), ('kind.bomber', ('ki21', 'g3m'), OURS)): s(k, a, b, sum(made[w][i] for w in what for i in r) / len(r), 'pieces', src)
        s('ammo', a, b, sum(kt[i] for i in r) / len(r), 'kt', ARMS)
    for m, v in (('1936-12', 1157), ('1937-12', 652), ('1938-12', 430)): s('exchange', m, m, v, 'MRM', 'BMS41')
    for m, v, src in (('1936-01', .24, 'data/world/army_sums.tsv'), ('1937-12', .95, MEM), ('1938-12', 1.13, MEM), ('1939-09', 1.249, 'data/world/army_sums.tsv'), ('1940-12', 1.35, MEM), ('1941-12', 2.1, 'data/world/army_sums.tsv')): s('service.army', m, m, v, 'million', src)
    s('stock.fueloil', '1941-11', '1941-11', 4500, 'kt', MEM, 'Of 5,900 kt of all oil')
    return h

if __name__ == '__main__':
  for start in ('1939-09-01', '1936-01-01'):
    early = start == '1936-01-01'
    c = Country(ROOT, 'JP', start, like='1936-01-01')
    first, when = (0, M) if early else (AT, M[AT:])
    c.designs(models(start), 'Models that Japan can build or buy. Columns as in data/nation/designs.tsv. Written by tools/nation/country_JP.py. Prices in Reichsmark by likeness to German ones: all ours; stock and fielded: on the first day, ours where nothing else stands.')
    own = {k: (v[0 if early else 1], v[2], v[3]) for k, v in S.items()}
    known = {r['key'] for r in read(ROOT + '/data/nation/1936-01-01/start.tsv')[1]}
    for r in read(ROOT + '/data/nation/1936-01-01/start.tsv')[1]:
        k = r['key']
        if k.startswith('war.'): own[k] = (*WAR[k[4:]][:2], WAR[k[4:]][2] or 'Once war has come') if k[4:] in WAR else (*own[k[4:]][:2], 'As in peace') if k[4:] in own else own.get(k, (r['value'], 'borrowed', ''))
    own['norm.synthetic'], own['norm.powder'] = (3, OURS, ''), (5.2, OURS, 'The works of 1939')
    beside = {k: own.pop(k) for k in list(own) if k not in known}
    c.begin(own, [(['lead_*', 'floor_grow_most', 'floor_move_*'], 1, 'nothing')], f'Japan on {start}. Written by tools/nation/country_JP.py; keys as in data/nation/1936-01-01/start.tsv. source: a key of sources.tsv of the country; ours; borrowed: Germany\'s figure.')
    c.extra([(k, v[0], '', v[1], L, v[2]) for k, v in beside.items()] + [('buys_in_war', 1, '', OURS, L, 'From Manchuria, China and whatever is taken'), ('called_at', 20, '', OURS, L, ''), ('called_most', 1200, 'thousand', OURS, L, ''), ('recall_ready', 1, '', OURS, L, ''), ('stores_bought', 100, '', OURS, L, ''), ('flight', 25, 'MRM', OURS, L, 'What leaves in a month when the yen is dearer or cheaper by the whole of its worth than it was in history'),
        ('home_prices', 1000, '', OURS, L, ''), ('week_usual', 54, '', OURS, L, 'Ten hours, and every second Sunday'), ('hoard_fueloil', 30, '', OURS, L, 'Months of use that are laid by: the navy fills its tanks for two years'), ('trucks_home', 40, '', OURS, L, 'Little of the country moves by lorry'), ('gold_from', 0, '', OURS, L, 'The yen bloc and the rest of the world are two purses'), ('trains_usual', 10, '', OURS, L, ''), ('from_land', 25, 'thousand', OURS, L, 'Second sons and daughters go to the towns: 14.1 million on farms in 1930, 13.8 in 1940, while the villages had more children than land'), ('war.trains_usual', 80, '', OURS, L, ''), ('by_region', 1, '', OURS, L, ''), ('fit_until', 194201, '', OURS, L, 'How far out/economy --fit follows the lists')])
    c.regions(R, 'Where Japan proper works, in thousandths of the whole: accounts.tsv, region.*; the rest ours.')
    c.routes(ROUTES, 'What Japan buys and gives, thousand tonnes a month, weapons in pieces; below nothing: it is delivered out of the stores. price: Reichsmark a tonne or a piece. free: thousandths to be paid in gold or money that is taken everywhere; what comes from Korea, Formosa, Manchuria and occupied China is paid in yen, because Japan rules there.', dials=[r[0] for r in ROUTES])
    c.curves(CURVES, '1936-01')
    c.types([(*t[:6], (ARMY36 if early else ARMY39).get(t[0], 0), t[7]) for t in T], 'Kinds of division as the works see them: men and guns after data/world/division_types.tsv, small arms ours. start: how many on the first day (data/world/units_*.tsv).', **WAYS)
    c.pipeline([(p, m, v, 'kt', OURS, L, n) for p, m, v, n in ((('mines', '1936-06', 110, ''), ('mines', '1936-12', 140, ''), ('mines', '1937-08', 160, ''), ('smelters', '1936-09', .35, 'Takao, on Formosa'), ('smelters', '1937-05', .4, ''), ('steelworks', '1936-08', 30, 'Yawata and Kawasaki'), ('steelworks', '1937-03', 35, ''), ('steelworks', '1937-12', 35, ''), ('powder', '1937-09', .8, '')) if early else (('mines', '1939-12', 110, ''), ('mines', '1940-05', 110, ''), ('smelters', '1940-02', .5, ''), ('smelters', '1940-09', .9, ''), ('smelters', '1941-03', 1.2, ''), ('oremines', '1940-03', 8, ''), ('oremines', '1941-01', 8, ''), ('powder', '1940-04', .6, '')))], 'Works on the way on the first day: ours, so that coal, ore and light metal of the years come out.')
    c.cohorts(births, serving(start), 'Births by year, from memory of the national statistics and to be checked; serving: with the colours, trained and at home, or never taken: ours.', 'memory')
    dials = dict(DIAL)
    if not early:
        for d, k, v, *_ in sorted(LATER):
            if d <= start: dials[k] = v
    c.choices(dials, {k: v[first:] for k, v in made.items()}, when, FIRST36 if early else FIRST39, [r for r in LATER if r[0] > start])
    c.called([('1941-12-08', k, v, '', OURS, n) for k, v, n in (('callup.army', 60000, ''), ('callup.air', 6000, ''), ('callup.navy', 14000, ''), ('oldest', 1902, ''), ('youngest', 1922, ''), ('week', 62, ''), ('protect', 700, ''), ('fuel.petrol.army', 560, ''), ('fuel.petrol.civil', 340, ''), ('fuel.diesel.army', 250, ''), ('fuel.diesel.navy', 400, ''), ('fuel.diesel.civil', 350, ''), ('fuel.fueloil.navy', 900, ''), ('fuel.fueloil.civil', 100, ''), ('comb', 8000, ''))])
    c.events([(d, 'recall', v, 'thousand', OURS, n, '', '', w) for d, v, n, w in RECALL if early or d >= '1939-08-25'] + [r for r in OUT if early or r[0] >= '1939-06-01'] + ([] if early else [(start, *r[1:]) for r in PART]) + WARS + ALONE)
    c.history(hist(when[0]), 'What history made, a month. Years of the survey, from April to March, set to calendar years by the fourths.')
    c.names('How the books of Japan are written. rate: yen for a Reichsmark on the first day; the yen falls with the dial `money`.', land='Japan', people='Japanese men and women', books='Japan', money='yen', bank='The Bank of Japan', boats='Submarines', builders='Builders', rate=1.38,
        forced='Koreans brought over by quota', holder='The mines, the contractors and the police', labour='coal, ore, dams and harbours',
        **{'office.army': 'Ministry of War', 'office.arms': 'Ordnance Bureau', 'office.air': 'Air Headquarters', 'office.labour': 'Ministry of Welfare', 'office.fuel': 'Fuel Bureau', 'office.rail': 'Ministry of Railways'})
    if os.path.exists(ROOT + '/data/countries/JP/record.tsv'): c.record({'Japan', 'Japanese', 'JP', ''}, '1936-01' if early else '1939-09', '1939-08' if early else '9999')
    print(f'JP {start}: {c.borrowed} rows of start.tsv borrowed')
