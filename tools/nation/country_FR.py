# France at war from September 1939: data/countries/FR/economy/ out of accounts.tsv and what Germany's files lend (country.py). Run: country_FR.py ROOT
# Money is kept in Reichsmark as everywhere in the engine: 0.40 dollars, 16 francs of September 1939. The pages show francs.
import sys
from country import *

c = Country(sys.argv[1], 'FR', '1939-09-01')
SEC, BGS, OURS = 'SENAT_SECRET', 'BGS', 'ours'

# ---- What was made, month by month, pieces, September 1939 to June 1940; then what was planned, held level: nobody knows what France would have made. By design, with its price.
D = [   # id, name, kind, shop, from, price_rm, steel, aluminium, rubber, build, learn, stock, fielded, source, note
('mas36', 'MAS 36 and Lebel', 'rifle', 'guns', '1936-01', 70, 22, 0, 0, 0, 0, 200000, 1600000, OURS, 'Price and metal as the Karabiner; what was in store no source we could open says'),
('fm29', 'FM 24/29 and Hotchkiss', 'mg', 'guns', '1930-01', 380, 105, 0, 0, 0, 0, 90000, 80000, SEC, '170,000 automatic weapons of all kinds on 1 September 1939; the division ours'),
('mortar81', '81 mm and 60 mm mortars', 'mortar', 'guns', '1930-01', 620, 225, 0, 0, 0, 0, 1200, 5970, SEC, '4,070 of 60 mm and 3,100 of 81 mm'),
('sa37', '37 mm infantry gun', 'infantry_gun', 'guns', '1916-01', 3000, 900, 0, 0, 0, 0, 1000, 1000, OURS, ''),
('sa34', '25 mm anti-tank gun', 'at_gun', 'guns', '1935-01', 5700, 2200, 0, 0, 0, 0, 400, 3400, SEC, '3,800 on 1 September 1939; price as the 3.7 cm Pak'),
('sa37at', '47 mm anti-tank gun', 'at_gun', 'guns', '1938-01', 10600, 4750, 0, 0, 0, 0, 29, 300, SEC, '329 on 1 September 1939; price as the 5 cm Pak'),
('gun75', '75 mm field gun', 'field_gun', 'guns', '1900-01', 14000, 9000, 0, 0, 0, 0, 1500, 3600, OURS, 'Of 34,600 guns of all calibres (SENAT_SECRET) most lay in store or in works'),
('gun155', '155 mm howitzer and 105 mm gun', 'heavy_howitzer', 'guns', '1917-01', 40000, 31000, 0, 0, 0, 0, 900, 1900, OURS, ''),
('siege', 'Heavy and railway guns', 'siege_gun', 'guns', '1917-01', 90000, 65000, 0, 0, 0, 0, 300, 1200, OURS, ''),
('aa25', '25 mm anti-aircraft gun', 'flak_light', 'guns', '1938-06', 8000, 3000, 0, 0, 0, 0, 0, 78, SEC, '78 on 1 September 1939'),
('aa75', '75 mm anti-aircraft gun', 'flak_heavy', 'guns', '1930-01', 33000, 26000, 0, 0, 0, 0, 0, 1300, OURS, 'How many there were is ours'),
('r35', 'Renault R 35 and Hotchkiss H 39', 'light_tank', 'tanks', '1936-01', 60000, 17000, 0, 80, 0, 0, 500, 1346, 'SENAT_ARMY40', '1,846 modern light tanks; price ours, by weight beside the Panzer II'),
('s35', 'Somua S 35', 'medium_tank', 'tanks', '1937-01', 110000, 31000, 0, 120, 0, 0, 20, 240, SEC, '261'),
('b1', 'Char B1 bis', 'support_tank', 'tanks', '1937-01', 200000, 52000, 0, 200, 0, 0, 13, 150, SEC, '163'),
('amd178', 'Armoured cars and Renault UE', 'carrier', 'tanks', '1935-01', 24000, 8000, 0, 250, 0, 0, 200, 2500, OURS, '202 Panhard cars (SENAT_ARMY40) and the small tractors of the infantry'),
('tractor', 'Tractors', 'tractor', 'trucks', '1930-01', 26000, 9500, 0, 300, 0, 0, 300, 4000, OURS, '161 a month in September 1939 (SENAT_SECRET)'),
('citroen', 'Lorries', 'truck', 'trucks', '1930-01', 7500, 4200, 0, 130, 0, 0, 5000, 130000, OURS, 'The army lived on requisitioned ones'),
('ms406', 'Morane 406 and Bloch 152', 'fighter', 'planes', '1938-06', 86000, 7800, 3300, 60, 0, 300, 250, 500, OURS, 'Price as the Bf 109'),
('d520', 'Dewoitine 520', 'fighter', 'planes', '1940-01', 90000, 7900, 3400, 60, 0, 300, 0, 0, OURS, ''),
('hawk75', 'Curtiss Hawk 75', 'fighter', 'planes', '1938-06', 120000, 7800, 3300, 60, 0, 0, 20, 160, OURS, 'Bought in the United States: not made here'),
('potez63', 'Potez 631 and 637', 'heavy_fighter', 'planes', '1938-06', 150000, 11000, 5500, 90, 0, 200, 10, 90, OURS, ''),
('leo45', 'LeO 45 and Amiot 350', 'bomber', 'planes', '1939-06', 260000, 19000, 11000, 200, 0, 200, 40, 380, OURS, 'Most that stood with the squadrons were Bloch 210 and Amiot 143, of no use by day'),
('db7', 'Martin 167 and Douglas DB-7', 'bomber', 'planes', '1939-10', 300000, 19000, 11000, 200, 0, 0, 0, 0, OURS, 'Bought in the United States: not made here'),
('br693', 'Breguet 693', 'dive_bomber', 'planes', '1939-10', 130000, 10800, 4700, 90, 0, 200, 0, 0, OURS, 'The ground attack of the French'),
('transport', 'Transports', 'transport_plane', 'planes', '1930-01', 140000, 11000, 6000, 130, 0, 0, 0, 80, OURS, ''),
('recon', 'Potez 63.11, Mureaux and trainers', 'other_plane', 'planes', '1935-01', 60000, 4800, 2000, 45, 0, 0, 600, 1500, OURS, 'Reconnaissance aircraft and trainers in one'),
('sousmarin', 'Submarine', 'submarine', 'ships', '1930-01', 4500000, 2200000, 9000, 2500, 13, 0, 0, 77, 'OOB', 'Price ours'),
('navire', 'Warships', 'warship', 'ships', '1930-01', 13000000, 25000000, 30000, 6000, 13, 0, 0, 90, OURS, 'A destroyer\'s price, as in Germany'),
('loco', 'Locomotive', 'locomotive', 'rail', '1930-01', 170000, 130000, 0, 0, 0, 0, 0, 0, 'borrowed', ''),
('wagon', 'Goods wagon', 'wagon', 'rail', '1930-01', 6000, 9500, 0, 0, 0, 0, 0, 0, 'borrowed', ''),
('civil', 'Goods for civilians', 'civil_goods', 'civil', '1930-01', 1000, 1100, 3, 0, 0, 0, 0, 0, 'borrowed', 'One piece is a thousand marks of goods'),
]
head = ['id', 'name', 'kind', 'shop', 'from', 'price_rm', 'steel_kg', 'aluminium_kg', 'rubber_kg', 'build_months', 'learn', 'stock', 'fielded', 'source', 'note']
c.write('designs.tsv', 'Models that France can build or buy. Columns as in data/nation/designs.tsv. Prices in Reichsmark by likeness to German ones, all ours; stock and fielded: on 1 September 1939.', head, D)
price = {d[0]: d[5] for d in D}
M = ['1939-09', '1939-10', '1939-11', '1939-12', '1940-01', '1940-02', '1940-03', '1940-04', '1940-05', '1940-06']
made = {  # pieces a month in these ten months, by accounts.tsv, straight lines between its figures (ours); after June the last full month goes on
'mas36': [6000, 8000, 10000, 12000, 14000, 16000, 18000, 20000, 22000, 22000],
'fm29': [1700, 1940, 2600, 3200, 3790, 4100, 4415, 4600, 4800, 4800],
'mortar81': [120, 150, 180, 210, 240, 270, 300, 330, 350, 350],
'sa34': [50, 58, 100, 140, 177, 230, 281, 300, 320, 320],
'sa37at': [70, 78, 82, 85, 88, 120, 151, 170, 190, 190],
'gun75': [5, 5, 8, 10, 15, 20, 25, 30, 35, 35],
'gun155': [12, 14, 16, 20, 24, 28, 32, 36, 40, 40],
'aa25': [40, 55, 90, 130, 170, 205, 236, 270, 300, 300],
'aa75': [19, 19, 20, 22, 24, 26, 28, 30, 32, 32],
'r35': [80, 85, 90, 82, 100, 115, 130, 145, 150, 150],
's35': [10, 10, 11, 12, 15, 15, 16, 18, 20, 20],
'b1': [9, 10, 12, 15, 20, 24, 28, 32, 35, 35],
'amd178': [150, 160, 170, 180, 200, 210, 220, 230, 240, 240],
'tractor': [161, 200, 250, 300, 380, 460, 547, 560, 580, 580],
'citroen': [1900, 2000, 2400, 3000, 3900, 4600, 6000, 6200, 6400, 6400],
'ms406': [150, 165, 175, 180, 170, 165, 170, 180, 180, 180],
'd520': [0, 0, 0, 0, 5, 20, 45, 85, 120, 150],
'potez63': [15, 15, 15, 10, 5, 0, 0, 0, 0, 0],
'leo45': [10, 14, 18, 22, 28, 34, 40, 50, 62, 62],
'br693': [0, 5, 12, 18, 25, 30, 35, 42, 50, 50],
'transport': [4, 4, 4, 5, 5, 5, 6, 6, 6, 6],
'recon': [155, 165, 180, 190, 200, 210, 220, 240, 260, 260],
'sousmarin': [.5] * 10, 'navire': [1.4] * 10, 'loco': [12] * 10, 'wagon': [700] * 10, 'siege': [2] * 10,
}
# Shells, thousand tonnes: 75 mm at 9 kg a round, 155 mm at 43, mortar bombs at 3.3 (weights ours), bombs; and a third more for the calibres that are not in the source.
def shells(m75, m155, m81, bombs): return round((m75 * 9 + m155 * 43 + m81 * 3.3) / 1000 * 1.33 + bombs, 1)
kt = [shells(243, 41, 221, 1.0), shells(243, 41, 221, 1.0), shells(285, 70, 250, 1.2), shells(330, 98, 285, 1.4), shells(388, 125, 318, 1.6), shells(500, 130, 347, 2.0), shells(1237, 135, 376, 2.4), shells(1600, 150, 400, 2.6), shells(1900, 170, 420, 2.8), shells(1900, 170, 420, 2.8)]
fighting = ('ms406', 'd520', 'potez63', 'leo45', 'br693')

# ---- start.tsv
steel, coal, ore = 763, 4400, 450
pop, works = 0.52, 0.40
own = {
'stock.coal': (c.k('stock.coal', '1939-09')[0], c.k('stock.coal', '1939-09')[1], 'At the mines in July 1939; what users held is not counted'), 'stock.ore': (900, OURS, 'Lorraine lies beside it'), 'stock.steel': (240, 'borrowed', 'By the size of the works'),
'stock.copper': (45, OURS, 'Five months of what came in, BGS'), 'stock.aluminium': (9, OURS, 'Two months of output'), 'stock.rubber': (12, OURS, ''), 'stock.explosive': (20, OURS, ''),
'stock.avgas': (267, 'SENAT_AIR39', '221 with the forces and 46 in refineries and depots on 30 September 1939'),
'stock.petrol': (800, OURS, 'With the next two and aviation spirit about the 1,930 kt that importers had to hold by law (accounts_more.tsv), and some more'), 'stock.diesel': (300, OURS, ''), 'stock.fueloil': (700, OURS, ''),
'stock.grain': (16500, 'ASF51', 'All grain: the harvest of 1939, 15.3 Mt, and 2.6 of wheat carried over, less what August ate'),
'shells.small': (70, OURS, 'Cartridges and mortar bombs'), 'shells.light': (117, SEC, '13 million of 75 mm, 9 kg a round'), 'shells.heavy': (220, SEC, '5.6 million heavy ones; weights ours'),
'shells.armour': (6, OURS, ''), 'shells.flak': (18, OURS, ''), 'shells.bombs': (30, SEC, '40,000 t in store in March 1940'),
'capacity.mines': (coal, BGS, 'Hard coal and lignite; 50.2 Mt in 1939, before the mines lost their men'), 'capacity.oremines': (480, 'ASF45', 'Iron in the ore that was not sold: 10.2 Mt a year less four tenths, and some more'),
'capacity.steelworks': (steel, 'NBER_STEEL', 'The best months of 1939'), 'capacity.synthetic': (.6, OURS, 'Next to nothing'), 'capacity.refinery': (6, BGS, 'Own wells at Pechelbronn, 70 kt a year. What is refined of crude from abroad comes in as products, by the routes'),
'capacity.buna': (.01, OURS, 'None'), 'capacity.smelters': (4.6, BGS, '52.7 kt in 1939'), 'capacity.powder': (6.5, OURS, 'So that the shells of spring 1940 find it'),
'floor.ammo': (62, OURS, 'From what was made, as all floors here'), 'floor.guns': (17, OURS, ''), 'floor.tanks': (24, OURS, ''), 'floor.trucks': (42, OURS, ''), 'floor.planes': (72, OURS, ''), 'floor.ships': (32, OURS, ''),
'floor.rail': (10, OURS, ''), 'floor.civil': (330, OURS, ''),
'men.farm': (2700, OURS, '4.2 million at the census of 1936 (ASF45), after the call-up; which branch gave how many is ours, here and below'), 'men.base': (440, OURS, 'Mines 0.28 and ironworks 0.13 million in 1936 (ASF45), chemicals and power; so that coal and steel of autumn 1939 come out'), 'men.arms': (900, OURS, '1.25 million worked metal in 1936 (ASF45). In March 1940 there were 1.33 in armament and 0.25 in aircraft (SENAT_SECRET, CHAPMAN): they came back from the army and out of other trades, month by month'),
'men.build': (450, OURS, '0.73 million in 1936 (ASF45)'), 'men.transport': (690, OURS, '0.9 million in 1936 (ASF45)'), 'men.civil': (2300, OURS, ''), 'women.farm': (2919, 'ASF45', 'Census of 1936'), 'women.base': (20, OURS, ''), 'women.arms': (200, OURS, '0.13 million in 1936 (ASF45)'), 'women.build': (5, OURS, ''),
'women.transport': (130, 'ASF45', ''), 'women.civil': (3550, OURS, ''),
'service.army': (4500, SEC, 'More than five million were called up, with the air force and the navy'), 'service.air': (190, OURS, '82 thousand on a peace footing (LON_ARMS40)'), 'service.navy': (180, OURS, '83 thousand in peace (LON_ARMS40)'),
'export_steel': (45, OURS, 'Finished steel; much less than in peace'), 'ore_flow': (480, OURS, ''), 'lean_ore': (1000, OURS, 'The furnaces of Lorraine are built for their own poor ore: no loss for it'),
'coal_railway': (900, OURS, ''), 'coal_power': (1350, OURS, 'Power, gas and industry'), 'coal_homes': (1000, OURS, ''), 'coal_export': (60, OURS, ''),
'copper_home': (2, OURS, 'Scrap'), 'copper_civil': (4.5, OURS, ''), 'rubber_civil': (3, OURS, ''),
'chemists': (190000, OURS, ''), 'chemists_more': (20000, OURS, ''), 'miners_per_mt': (56000, OURS, '0.24 million miners for 4.3 Mt a month'),
'wagons': (c.k('railway.wagons', '1939-09')[0], c.k('railway.wagons', '1939-09')[1], '31 December 1938'), 'locomotives': (17075, 'ASF51', 'In service on the mean of 1938'), 'loads_army': (170000, OURS, ''), 'transport_workers': (690, OURS, ''),
'upkeep_steel': (55, OURS, ''), 'new_men': (1000, OURS, 'The hollow classes'), 'farm_workers': (7141, 'ASF45', 'Census of 1936'), 'foreign_peace': (0, OURS, 'Two million foreigners lived in France and are counted among its workers'),
'trained_reserve': (900000, OURS, 'Men with the colours who are in no division'), 'recruits_in_training': (120000, OURS, ''), 'civil_workers': (6900, OURS, ''), 'civil_goods_1939': (150000, OURS, ''),
'grain_need': (1330, OURS, 'Bread and fodder: harvests of the thirties and what came in, 16 Mt a year'), 'harvest': (15500, OURS, ''), 'petrol_home_army': (18, OURS, ''), 'diesel_home_army': (3, OURS, ''), 'petrol_air_force': (6, OURS, ''),
'avgas_training': (9, OURS, ''), 'fueloil_navy': (50, OURS, ''), 'diesel_navy': (2, OURS, ''), 'petrol_civil': (170, OURS, 'Three quarters of peace'), 'diesel_civil': (50, OURS, ''), 'fueloil_civil': (90, OURS, ''),
'squadrons_fighters': (640, OURS, 'What stood in the squadrons on 1 September, and the plan'), 'squadrons_heavy_fighters': (100, OURS, ''), 'squadrons_bombers': (420, OURS, ''), 'squadrons_dive_bombers': (110, OURS, ''), 'squadrons_transports': (80, OURS, ''),
'cohort_fit': (400, OURS, ''),
}
sizes = [(['loads_industry', 'loads_food'], .36, 'size'), (['floor_grow_least', 'lead_*'], 1, 'nothing')]
c.begin(own, sizes, 'France on 1 September 1939. Written by tools/nation/country_FR.py; keys as in data/nation/start.tsv. source: a key of ../sources.tsv; ours; borrowed: Germany\'s figure.')
extra = [
('at_war', 1, '', OURS, 'low', 'It begins at war'), ('buys_in_war', 1, '', OURS, 'low', 'The sea is open: France goes on buying'), ('fit_until', 194012, '', OURS, 'low', 'How far out/economy --fit follows the lists'),
('exchange', 6000, 'MRM', 'BMS41', 'medium', '97,266 million francs of gold on 31 August 1939, at 16 francs'), ('exchange_kept', 2500, 'MRM', OURS, 'low', 'What the Bank of France will not touch'), ('idle', 300, 'thousand', OURS, 'low', ''),
('export_free', 640, '', 'ASF51', 'medium', 'Thousandths of the exports that did not go to the empire in 1940'), ('export_dumped', 300, '', OURS, 'low', ''),
('abroad_metals', 35, 'MRM', OURS, 'low', ''), ('abroad_food', 75, 'MRM', OURS, 'low', ''), ('abroad_fibres', 75, 'MRM', OURS, 'low', ''), ('abroad_rest', 80, 'MRM', OURS, 'low', 'Machine tools from America above all. In all about 330 a month: 43,786 million francs were bought in 1939 and 45,770 in 1940, nearly all before July (ASF51)'), ('abroad_grows', 0, '', OURS, 'low', ''),
('free_metals', 700, '', OURS, 'low', ''), ('free_food', 300, '', OURS, 'low', 'Most of it comes from the empire'), ('free_fibres', 800, '', OURS, 'low', 'Cotton and wool'), ('free_rest', 850, '', OURS, 'low', ''),
('swap_dearer', 1200, '', 'borrowed', 'low', ''), *[(f'swap_{k}', v, '', OURS, 'low', '') for k, v in (('food', 700), ('fibres', 200), ('ore', 300), ('oil', 0), ('metals', 200), ('rubber', 300), ('rest', 300))],
]
with open(c.out + '/start.tsv', 'a', encoding='utf8') as f:
    for r in extra: f.write('\t'.join(map(str, r)) + '\n')

# ---- Regions: what is lost together
R = [   # mines oremines steelworks synthetic refinery buna smelters powder floor
('north', 'The North and the Pas-de-Calais', 594, 0, 197, 0, 0, 0, 0, 100, 130), ('lorraine', 'Lorraine', 142, 935, 657, 0, 0, 0, 0, 30, 70), ('alsace', 'Alsace and the Vosges', 0, 0, 0, 0, 1000, 0, 0, 0, 45),
('paris', 'Paris and the lower Seine', 0, 0, 7, 0, 0, 500, 0, 350, 330), ('west', 'Normandy and the west', 0, 60, 57, 0, 0, 0, 0, 80, 110), ('centre', 'The Loire, Le Creusot and Lyon', 170, 0, 64, 1000, 0, 500, 250, 240, 190), ('south', 'The south', 94, 5, 18, 0, 0, 0, 750, 200, 125)]
rh = ['id', 'name', 'mines', 'oremines', 'steelworks', 'synthetic', 'refinery', 'buna', 'smelters', 'powder', 'floor', 'held', 'working', 'taken_from', 'own_ore', 'source', 'note']
c.write('regions.tsv', 'Where France works, in thousandths of the whole of 1939; columns as in data/nation/regions.tsv. Coal, ore and steel by accounts_more.tsv (ASF45, IBRD49); the shares of metalworking ours, but for Paris.', rh, [[*r, 1000, 1000, '', 0, OURS, ''] for r in R])

# ---- What comes in
mon = ['jan', 'feb', 'mar', 'apr', 'may', 'jun', 'jul', 'aug', 'sep', 'oct', 'nov', 'dec']
def route(i, name, good, v, price_, free, sea, source, note, start='', until=''): return [i, name, good, start, until, *([v] * 12), price_, free, 0, 1, sea, '', source, note]
RT = [
route('coal_britain', 'British coal', 'coal', 1000, 22, 0, 'coal_uk_france', 'accounts.tsv: rate.coal_imports', 'Britain has to give what came from Germany and Poland; paid within the alliance'),
route('petrol', 'Petrol and crude from overseas', 'petrol', 240, 62, 900, 'uk_atlantic', BGS, 'Refined at home 2,644 kt in 1939, and more brought in; from America and the Gulf'),
route('oil_iraq', 'Oil from Iraq', 'fueloil', 130, 30, 300, 'iraq_oil', BGS, 'Crude from Kirkuk by Tripoli; 1,794 kt of fuel oil made in 1939'),
route('gasoil', 'Gas oil', 'diesel', 70, 46, 900, 'uk_atlantic', OURS, ''), route('avgas', 'Aviation spirit from America', 'avgas', 22, 130, 1000, 'uk_atlantic', 'SENAT_AIR39', '650 kt a year were planned; what came is ours'),
route('copper', 'Copper', 'copper', 9.4, 449, 700, 'uk_atlantic', BGS, '112 kt in 1939, 160 in the first half of 1940 and after'), route('rubber', 'Rubber from Indochina', 'rubber', 6.3, 800, 200, 'uk_south', 'ASF45', '75.7 kt in 1939, three tenths of it from the empire'),
route('grain', 'Grain from North Africa', 'grain', 84, 95, 160, 'fra_africa', 'ASF45', '1,012 kt in 1939, 84 per cent from the empire'),
route('curtiss', 'Curtiss fighters', 'hawk75', 20, 120000, 1000, 'uk_atlantic', 'CHAPMAN', '650 ordered (SENAT_AIR40)', '1939-09'), route('martin', 'American bombers', 'db7', 30, 300000, 1000, 'uk_atlantic', 'CHAPMAN', '341 Martin and 370 Douglas ordered; 170 aircraft of all kinds a month in May 1940 (KIRKLAND)', '1939-11'),
]
c.write('routes.tsv', 'What France buys abroad, thousand tonnes a month, weapons in pieces; columns as in data/nation/1936-01-01/routes.tsv. price: Reichsmark a tonne or a piece. free: thousandths to be paid in dollars or gold. sea: the ships\' route in data/oob/sea_routes.tsv.',
    ['id', 'name', 'good', 'from', 'until', *mon, 'price', 'free', 'pay', 'open', 'sea', 'blockade', 'source', 'note'], RT)

# ---- Curves
C = [('productivity', '1939-09', 1000, '', OURS, 'That output rose until June 1940 comes from the workers who return, in these books'), ('steel_shell', '1939-09', 3400, '', 'borrowed', ''), ('copper_shell', '1939-09', 40, '', 'borrowed', ''), ('copper_arms', '1939-09', 21.4, '', 'borrowed', ''),
('foreign', '1939-09', 0, 'million', OURS, 'Nobody is brought by force in these books; the workers drafted in the colonies are in the record'), ('camps', '1939-09', 0, 'thousand', OURS, ''),
('harvest', '1939-08', 1000, '', OURS, ''), ('harvest', '1940-08', 750, '', OURS, 'With the men away'), ('harvest', '1941-08', 750, '', OURS, ''),
('exports', '1939-09', 165, 'MRM', 'ASF51', '31,590 million francs in 1939 at 39.84 to the dollar'), ('exports', '1940-06', 145, 'MRM', OURS, '17,511 million in 1940, nearly all of it before July'), ('invisibles', '1939-09', 0, 'MRM', OURS, ''), ('invisibles_free', '1939-09', 0, 'MRM', OURS, '')]
_, gc = c.germany('curves.tsv')
C += [(r['id'], r['month'], r['value'], r['unit'], 'borrowed', '') for r in gc if r['id'] == 'rail_weather']
c.write('curves.tsv', 'Columns as in data/nation/curves.tsv.', ['id', 'month', 'value', 'unit', 'source', 'note'], C)

# ---- Divisions as the works see them
T = [('infantry', 'Infantry division, active', 17200, 5300, 18, 'rifle=11500 mg=560 mortar=60 at_gun=60 field_gun=36 heavy_howitzer=24 truck=480 tractor=20', 28, 'With North African, colonial and alpine ones'),
('seriesa', 'Infantry division, reservists, series A', 17000, 5300, 14, 'rifle=11500 mg=520 mortar=54 at_gun=42 field_gun=36 heavy_howitzer=24 truck=450', 15, ''),
('seriesb', 'Infantry division, reservists, series B', 16500, 5500, 10, 'rifle=11500 mg=460 mortar=36 at_gun=24 field_gun=36 heavy_howitzer=24 truck=350', 18, 'Older men'),
('motor', 'Motorised infantry division', 17000, 0, 20, 'rifle=11000 mg=560 mortar=60 at_gun=60 field_gun=36 heavy_howitzer=24 carrier=110 truck=1600 tractor=60', 7, ''),
('cavalry', 'Cavalry division', 11000, 4500, 24, 'rifle=6500 mg=360 mortar=30 at_gun=40 field_gun=12 heavy_howitzer=12 light_tank=20 carrier=40 truck=880 tractor=20', 3, ''),
('dlm', 'Light mechanised division', 10800, 0, 28, 'rifle=5500 mg=380 mortar=30 at_gun=34 field_gun=24 heavy_howitzer=12 light_tank=90 medium_tank=88 carrier=88 truck=1500 tractor=60', 2, ''),
('dcr', 'Armoured division', 6500, 0, 24, 'rifle=2500 mg=140 at_gun=24 field_gun=12 heavy_howitzer=12 light_tank=90 support_tank=68 carrier=60 truck=950 tractor=50', 0, 'The first two in January 1940'),
('dlc', 'Light cavalry division', 10500, 2200, 20, 'rifle=6000 mg=340 mortar=30 at_gun=36 field_gun=12 heavy_howitzer=12 light_tank=12 carrier=50 truck=1150', 0, ''),
('fortress', 'Fortress sector', 12000, 3000, 14, 'rifle=8000 mg=500 mortar=30 at_gun=60 field_gun=40 heavy_howitzer=20 truck=150', 22, 'Beside the guns of the works')]
c.write('types.tsv', 'Kinds of division: men, horses and guns from data/oob/division_types.tsv, small arms ours. start: how many on 1 September 1939 (data/oob/units.tsv).',
    ['id', 'name', 'men', 'horses', 'weeks', 'equipment', 'start', 'division', 'service', 'becomes', 'source', 'note'], [[*t[:7], 1, 'army', '', 'OOB', t[7]] for t in T])
c.write('establishments.tsv', 'None by date yet.', ['type', 'pattern', 'from', 'start', 'tractor', 'source', 'note'], [])
c.write('pipeline.tsv', 'Works on the way in September 1939: not found.', ['plant', 'month', 'value', 'unit', 'source', 'confidence', 'note'], [])
c.write('food.tsv', 'Nothing is taken from others.', ['id', 'name', 'region', '1939', '1940', '1941', '1942', '1943', '1944', 'workers', 'since', 'source', 'note'], [])
births = {1891: 866, 1892: 855, 1893: 874, 1894: 855, 1895: 834, 1896: 865, 1897: 859, 1898: 843, 1899: 847, 1900: 827, 1901: 857, 1902: 845, 1903: 826, 1904: 818, 1905: 807, 1906: 806, 1907: 773, 1908: 791, 1909: 769, 1910: 774, 1911: 742, 1912: 750, 1913: 745, 1914: 594, 1915: 387, 1916: 313, 1917: 343, 1918: 399, 1919: 403, 1920: 834, 1921: 811, 1922: 760, 1923: 761, 1924: 753, 1925: 770}
def serving(y): return 0 if y > 1919 else int(births[y] * 1000 * .4 * (.93 if y >= 1905 else .75 if y >= 1900 else .45))
c.write('cohorts.tsv', 'Births by year in France, from memory of the national statistics and to be checked; serving: how many of a class were with the colours in September 1939, ours, so that the sum is about 5 million.',
    ['born', 'births', 'serving', 'source', 'note'], [[y, b * 1000, serving(y), OURS, ''] for y, b in sorted(births.items())])

# ---- What history decided: prices times pieces are the shares of the models; out/economy --fit finds steel and floor.
H = [('1939-09-01', k, v, '', 'borrowed', '') for k, v in (('fuel.avgas.air', 1000), ('fuel.petrol.army', 480), ('fuel.petrol.air', 40), ('fuel.petrol.civil', 480), ('fuel.diesel.army', 300), ('fuel.diesel.navy', 60), ('fuel.diesel.civil', 640), ('fuel.fueloil.navy', 500), ('fuel.fueloil.civil', 500),
    *[(f'fuel.{a}.{b}', 0) for a, bs in (('avgas', 'army navy civil'), ('petrol', 'navy'), ('diesel', 'air'), ('fueloil', 'army air')) for b in bs.split()],
    ('release', 70), ('avgas', 0), ('petrol', 600), ('front.east', 700), ('front.west', 50), ('front.north', 100), ('front.south', 100), ('front.home', 50), ('rail.army', 400), ('rail.coal', 250), ('rail.industry', 200), ('rail.food', 150), ('railtroops', 5),
    *[(f'air.{f}.{m}', v) for f in ('east', 'west', 'north', 'south', 'home') for m, v in zip(('superiority', 'support', 'interdiction', 'strategic'), (1000, 0, 0, 0) if f == 'home' else (450, 250, 250, 50))])]
H += [('1939-09-01', k, v, '', OURS, '') for k, v in (('callup.army', 9000), ('callup.air', 2500), ('callup.navy', 1000), ('youngest', 1920), ('oldest', 1900), ('protect', 700), ('freeexport', 640),
    ('shells.small', 160), ('shells.light', 380), ('shells.heavy', 270), ('shells.armour', 30), ('shells.flak', 60), ('shells.bombs', 100), ('abroad.food', 20), ('abroad.fibres', 14), ('abroad.ore', 0), ('abroad.oil', 25), ('abroad.metals', 14), ('abroad.rubber', 5), ('abroad.rest', 7), ('abroad.arms', 15),
    ('invest.mines', 40), ('invest.oremines', 0), ('invest.steelworks', 40), ('invest.synthetic', 0), ('invest.refinery', 0), ('invest.buna', 0), ('invest.smelters', 60), ('invest.powder', 160), ('invest.floor', 700))]
last = None
for i, m in enumerate(M):
    for k, v in made.items():
        rm = round(v[i] * price[k] / 1000)
        if last is None or rm != last.get(k): H.append((f'{m}-01', f'mix.{k}', rm, '', OURS, ''))
    last = {k: round(v[i] * price[k] / 1000) for k, v in made.items()}
H.append(('1939-09-01', 'mix.civil', 1, '', 'borrowed', ''))
import os
path, fitted = c.out + '/choices_history.tsv', ''
if os.path.exists(path):
    t = open(path, encoding='utf8').read()
    if '# Fitted by' in t: fitted = t[t.index('# Fitted by'):]
if not fitted: fitted = ''.join(f'1939-09-01\t{k}\t{v}\t\tfit\t\n' for k, v in (('steel.ammo', 90), ('steel.guns', 30), ('steel.tanks', 40), ('steel.trucks', 60), ('steel.planes', 20), ('steel.ships', 80), ('steel.rail', 40), ('steel.civil', 350), ('steel.building', 190), ('steel.export', 100),
    ('floor.ammo', 80), ('floor.guns', 30), ('floor.tanks', 40), ('floor.trucks', 65), ('floor.planes', 110), ('floor.ships', 50), ('floor.rail', 18), ('floor.civil', 607), ('comb', 20000)))
c.write('choices_history.tsv', 'What France decided, month by month; keys as in data/nation/choices_history.tsv. The shares of the models are what was made times its price; steel and floor are fitted to it by out/economy --fit.', ['date', 'key', 'value', 'unit', 'source', 'note'], sorted(H, key=lambda r: r[0]))
open(path, 'a', encoding='utf8').write(fitted)

# ---- The fronts for a run without a map: a quiet war until May, then what the campaign took. Ours.
E = [('1939-09-05', 'need.east.dead', 60, '', OURS, ''), ('1939-09-05', 'need.east.hurt', 100, '', OURS, ''), ('1940-05-10', 'need.east.dead', 1500, '', 'WP_ARMISTICE_ARMY', '60,000 dead until June'), ('1940-05-10', 'need.east.hurt', 3500, '', OURS, '')]
c.write('events_history.tsv', 'What the war did, for running the economy alone.', ['date', 'key', 'value', 'unit', 'source', 'note', 'needs', 'from', 'war'], [[*e, '', '', ''] for e in E])

# ---- What it is compared with
h = []
def s(series, a, b, v, unit, source, note=''): h.append((series, a, b, round(v, 2), unit, source, 'medium', note))
s('steel', '1939-09', '1939-12', c.v('rate.steel', '1939-09'), 'kt', 'BGS'); s('steel', '1940-01', '1940-05', c.v('steel', '1940') * .72 / 5, 'kt', 'BGS', '4,413 kt in 1940; that seven tenths were made by the end of May is ours')
s('made.coal', '1939-09', '1939-12', c.v('rate.coal', '1939-09'), 'kt', 'BGS'); s('made.aluminium', '1939-09', '1939-12', c.v('aluminium', '1939') / 12000, 'kt', 'BGS')
for i, m in enumerate(M[:9]):
    s('ammo', m, m, kt[i], 'kt', SEC, 'By our weights of a round'); s('tanks', m, m, made['r35'][i] + made['s35'][i] + made['b1'][i], 'pieces', 'WP_FRAFV', 'Lines between the figures ours')
    s('aircraft', m, m, sum(made[k][i] for k in (*fighting, 'transport', 'recon')), 'pieces', SEC, 'Combat aircraft by the source, the others ours')
    s('kind.at_gun', m, m, made['sa34'][i] + made['sa37at'][i], 'pieces', SEC)
for m in ('1940-06', '1940-12'): pass
s('ammo', '1940-06', '1940-12', kt[8], 'kt', OURS, 'What would have been made: the level of May held'); s('tanks', '1940-06', '1940-12', 205, 'pieces', OURS, 'The same'); s('aircraft', '1940-06', '1940-12', sum(made[k][9] for k in (*fighting, 'transport', 'recon')), 'pieces', OURS, 'The same')
c.write('history.tsv', 'What history made, a month. From June 1940 on it is what the last month before the campaign would have gone on to make: ours, for the shares, and no measure.', ['series', 'from', 'to', 'per_month', 'unit', 'source', 'confidence', 'note'], h)

# ---- Names
c.write('names.tsv', 'How the books of France are written. rate: francs for a Reichsmark, 2.51 cents and 40.', ['key', 'text'], [('land', 'France'), ('people', 'French men and women'), ('books', 'France'), ('money', 'francs'), ('bank', 'The Bank of France'), ('boats', 'Submarines'), ('builders', 'Builders'), ('rate', '16')])

# ---- The record
_, rec = read(os.path.join(c.root, 'data/countries/FR/record.tsv') if os.path.exists(os.path.join(c.root, 'data/countries/FR/record.tsv')) else os.path.join(c.root, '../countries/data/countries/FR/record.tsv'))
mine = {'France', 'French', 'FR', ''}
c.write('facts.tsv', 'The record of data/countries/FR/record.tsv from September 1939 on, in the form of data/nation/facts.tsv.', ['month', 'text', 'source', 'confidence', 'place', 'by'],
    [[r['month'][:7], r['text'], r['source'], '', '', '' if r['by'] in mine else r['by']] for r in rec if r['month'] >= '1939-09'])
print(f'FR: {c.borrowed} rows of start.tsv borrowed')
