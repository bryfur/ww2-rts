# France in peace, from 1 January 1936: data/countries/FR/economy/1936-01-01/ (country.py). Run: country_FR36.py ROOT. It writes the files of 1939 as well, from which it takes models, regions and divisions.
# Money: a Reichsmark is 0.40 dollars all the time; the franc falls (Policy::money): 15.15 to the dollar on the first day, 16.4, 24.7, 34.8 and 39.8 in the mean of 1936 to 1939 (BMS41).
from country_FR import D as LATER, R, T as KINDS, births, own as war, OFFICES, WAYS, E as WAR, c as c39
from country import *
import sys

c = Country(sys.argv[1], 'FR', '1936-01-01')
OURS, SEC, BMS, NBER, L = 'ours', 'SENAT_SECRET', 'BMS41', 'NBER_STEEL', 'low'
M = [f'{1936 + i // 12}-{i % 12 + 1:02d}' for i in range(44)]    # to August 1939
YEAR = {1936: range(0, 12), 1937: range(12, 24), 1938: range(24, 36), 1939: range(36, 44)}

def line(points, total=None):                                   # straight lines between [(month, value)], and stretched to a sum that a source gives
    out = []
    for i in range(len(M)):
        a = max((p for p in points if p[0] <= i), default=points[0]); b = min((p for p in points if p[0] >= i), default=points[-1])
        out.append(a[1] if a[0] == b[0] else a[1] + (b[1] - a[1]) * (i - a[0]) / (b[0] - a[0]))
    return [v * total / sum(out) for v in out] if total else out

# ---- Models: those of 1939 with the pieces of 1936, and the aircraft that still flew then.
held = {  # stock, fielded, source, note
'mas36': (300000, 1500000, OURS, 'Lebels'), 'fm29': (60000, 70000, OURS, ''), 'mortar81': (50, 400, SEC, '300 of 60 mm and 150 of 81 mm in 1936'), 'sa37': (1000, 1000, OURS, ''), 'sa34': (100, 650, OURS, '1,200 in June 1936 by the word of Daladier'), 'sa37at': (0, 0, SEC, ''),
'gun75': (1600, 3500, OURS, ''), 'gun155': (900, 1800, OURS, ''), 'siege': (300, 1200, OURS, ''), 'aa25': (0, 0, SEC, ''), 'aa75': (0, 950, OURS, ''), 'r35': (0, 80, OURS, 'Of 550 tanks with the regiments most were Renaults of 1917 (OOB); these stand for the light ones of the cavalry'),
's35': (0, 0, SEC, 'None in 1936'), 'b1': (0, 17, SEC, '17 in 1936'), 'amd178': (50, 900, OURS, ''), 'tractor': (100, 2500, OURS, ''), 'citroen': (2000, 12000, OURS, ''), 'transport': (0, 60, OURS, ''), 'recon': (200, 1368, 'KIRKLAND', '1,368 for observation'), 'sousmarin': (0, 68, 'OOB', ''), 'navire': (0, 85, OURS, '')}
D = []
for d in LATER:
    if d[0] == 'ms406': D += [('d510', 'Dewoitine 500 and 510', 'fighter', 'planes', '1933-01', 60000, 5200, 2000, 45, 0, 200, 60, 437, 'KIRKLAND', '437 fighters of the first line'), ('b210', 'Bloch 210, Amiot 143 and older bombers', 'bomber', 'planes', '1933-01', 190000, 15000, 6500, 160, 0, 200, 40, 357, 'KIRKLAND', 'What is left of 2,162 aircraft')]
    h = held.get(d[0], (0, 0, d[13], d[14]))
    D.append((*d[:11], *h[:2], h[2], h[3]))
c.designs(D, 'Models that France can build or buy, with the pieces of 1 January 1936. Prices as in ../designs.tsv.')

planes = line([(0, 35), (23, 35), (24, 40), (34, 41), (36, 80), (40, 130), (43, 230)])       # combat aircraft: 35 a month in 1937, 44 in 1938, 100 from January to May 1939, 176 in May (SENAT_SECRET, SENAT_AIR40, CHAPMAN)
new = line([(0, 0), (26, 0), (30, .5), (36, 1), (43, 1)])         # what part of them is of the new types: ours
r35 = line([(0, 3), (6, 20), (10, 45), (16, 45), (22, 30), (30, 38), (36, 55), (43, 75)], 1846 - 80)
made = {
'mas36': line([(0, 0), (12, 0), (14, 1500), (43, 6000)]), 'fm29': line([(0, 900), (43, 1700)]), 'mortar81': line([(0, 60), (12, 120), (43, 250)], 7170 - 450), 'sa34': line([(0, 90), (5, 90), (6, 60), (43, 75)]), 'sa37at': line([(23, 0), (24, 8), (43, 40)], 329),
'gun75': [3] * 44, 'gun155': line([(0, 2), (43, 11)]), 'siege': [1] * 44, 'aa25': line([(34, 0), (36, 3), (43, 25)], 78), 'aa75': line([(0, 4), (24, 8), (43, 18)]), 'r35': r35, 's35': line([(9, 0), (10, 3), (24, 6), (43, 12)], 261), 'b1': line([(0, 0), (12, 2), (30, 4), (43, 8)], 146),
'amd178': line([(0, 40), (43, 140)]), 'tractor': line([(0, 30), (24, 60), (43, 150)]), 'citroen': line([(0, 1700), (12, 1920), (43, 1950)]),
'd510': [p * (1 - n) * .55 for p, n in zip(planes, new)], 'b210': [p * (1 - n) * .45 for p, n in zip(planes, new)], 'ms406': [p * n * .66 for p, n in zip(planes, new)], 'potez63': [p * n * .28 for p, n in zip(planes, new)], 'leo45': [p * n * .06 for p, n in zip(planes, new)],
'transport': [2] * 44, 'recon': line([(0, 25), (24, 35), (36, 70), (43, 150)]), 'sousmarin': [.4] * 44, 'navire': line([(0, 1.1), (43, 1.4)]), 'loco': [8] * 44, 'wagon': [420] * 44}
kt = line([(0, 1.0), (12, 1.2), (30, 2.2), (38, 5), (43, 7.9)])              # shells: what peace made nobody has told us; ours

steel, slack = [c39.v('steel_monthly', m) for m in M[:43]], None
steel.append(steel[-1] * .82)                                     # August 1939: the holidays, ours
need = {k: line(p) for k, p in {'week': [(0, 48), (10, 48), (15, 40), (34, 40), (38, 45), (43, 47)]}.items()}
own = {
'stock.coal': (4154, 'STJB55', 'At the mines'), 'stock.ore': (900, OURS, ''), 'stock.steel': (240, OURS, ''), 'stock.copper': (35, OURS, ''), 'stock.aluminium': (5, OURS, ''), 'stock.rubber': (10, OURS, ''), 'stock.explosive': (12, OURS, ''),
'stock.avgas': (40, OURS, 'Of 1,570 kt of oil that importers had to hold by law (accounts_more.tsv); how it divides is ours'), 'stock.petrol': (700, OURS, ''), 'stock.diesel': (230, OURS, ''), 'stock.fueloil': (600, OURS, ''), 'stock.grain': (12600, OURS, '7,700 of wheat (accounts_more.tsv) and the oats and barley of 1935'),
'shells.small': (60, OURS, 'Shells in store in 1936 nobody has found; here the stock of 1939 less what was made until then'), 'shells.light': (105, OURS, ''), 'shells.heavy': (205, OURS, ''), 'shells.armour': (1, OURS, ''), 'shells.flak': (8, OURS, ''), 'shells.bombs': (12, OURS, ''),
'capacity.mines': (4300, 'NBER_COAL', '4,172 in January 1936, at 48 hours'), 'capacity.oremines': (480, 'ASF45', 'As in 1939'), 'capacity.steelworks': (808, OURS, '9,700 kt a year (accounts_more.tsv: capacity.steel): most of it stood idle for want of orders'), 'capacity.synthetic': (.6, OURS, ''), 'capacity.refinery': (6, 'BGS', 'Own wells'),
'capacity.buna': (.01, OURS, 'None'), 'capacity.smelters': (2.9, 'BGS', '29.7 kt in 1936, 45.3 in 1938'), 'capacity.powder': (2, OURS, ''),
'floor.ammo': (7, OURS, 'From what was made, as all floors here'), 'floor.guns': (7, OURS, ''), 'floor.tanks': (5, OURS, ''), 'floor.trucks': (21, OURS, '23,000 lorries a year (LON_SY39); 466 a month of them for the army in 1939'), 'floor.planes': (12, OURS, ''), 'floor.ships': (24, OURS, ''), 'floor.rail': (7, OURS, ''), 'floor.civil': (285, OURS, ''),
'men.farm': (4222, 'ASF45', 'Census of 1936'), 'men.base': (470, OURS, '276 thousand in mines and 130 in ironworks (ASF45, ASF51), chemicals and power'), 'men.arms': (1126, 'ASF45', '1,386 thousand in metal less the ironworks and 130 thousand women'), 'men.build': (735, 'ASF45', ''), 'men.transport': (900, 'ASF45', '1,036 with the women'),
'men.civil': (4600, OURS, 'What is left of 20.3 million with an occupation'), 'women.farm': (2919, 'ASF45', ''), 'women.base': (20, OURS, ''), 'women.arms': (130, 'ASF45', ''), 'women.build': (10, OURS, ''), 'women.transport': (136, OURS, ''), 'women.civil': (4105, OURS, ''),
'service.army': (545.3, 'ASF34', 'At home and overseas'), 'service.air': (31.9, 'ASF34', ''), 'service.navy': (67.4, 'ASF34', ''),
'copper_home': (2, OURS, ''), 'copper_civil': (4.7, OURS, 'So that what came in is used'), 'rubber_civil': (4.2, OURS, ''), 'lean_ore': (1000, OURS, 'The furnaces of Lorraine are built for their own poor ore'), 'ore_flow': (480, OURS, ''), 'export_steel': (105, 'IBRD49', '1,260 kt in 1936'),
'coal_railway': (850, OURS, ''), 'coal_power': (1700, OURS, 'Power, gas and industry'), 'coal_homes': (1380, OURS, ''), 'coal_export': (90, OURS, ''), 'mines_own_coal': (80, OURS, ''), 'miners_per_mt': (56000, OURS, ''), 'chemists': (150000, OURS, ''), 'chemists_more': (15000, OURS, ''),
'wagons': (505000, OURS, 'accounts_more.tsv'), 'locomotives': (19618, 'ASF51', ''), 'loads_army': (40000, OURS, ''), 'transport_workers': (1036, 'ASF45', ''), 'farm_workers': (7141, 'ASF45', ''), 'civil_workers': (8705, OURS, ''), 'civil_goods_1939': (190000, OURS, ''), 'foreign_peace': (0, OURS, 'Counted among the workers of France'),
'upkeep_steel': (55, OURS, ''), 'steel_per_builder': (150, OURS, ''), 'new_men': (1000, OURS, ''), 'trained_reserve': (45000, OURS, 'Men with the colours who are in no division'), 'recruits_in_training': (60000, OURS, ''), 'cohort_fit': (400, OURS, ''),
'grain_need': (1330, OURS, 'Bread and fodder, 16 Mt a year'), 'harvest': (15500, OURS, ''), 'petrol_home_army': (6, OURS, ''), 'diesel_home_army': (1, OURS, ''), 'petrol_air_force': (2, OURS, ''), 'avgas_training': (3, OURS, ''), 'fueloil_navy': (25, OURS, ''), 'diesel_navy': (1, OURS, ''),
'petrol_civil': (228, 'BGS', '2,390 kt refined and 542 brought in in 1938'), 'diesel_civil': (66, OURS, ''), 'fueloil_civil': (120, OURS, ''), 'squadrons_fighters': (437, 'KIRKLAND', ''), 'squadrons_heavy_fighters': (0, OURS, ''), 'squadrons_bombers': (357, 'KIRKLAND', ''), 'squadrons_dive_bombers': (0, OURS, ''), 'squadrons_transports': (60, OURS, ''),
'idle': (465.9, 'LON_SY40', 'Who asked the labour offices for work; 864 thousand said at the census that they had none'), 'reserve': (900, OURS, 'Soldiers of the war of 1914 under 48'), 'reserve_served': (3400, OURS, 'accounts_more.tsv: men trained since the war'), 'officers': (29000, OURS, 'So that an army of 545,000 has what the German staff reckoned that it needs'),
'reserve_officers': (110000, OURS, ''), 'cadets': (1500, OURS, ''), 'officers_other': (60, OURS, ''), 'officers_lost': (150, OURS, ''), 'class_serving': (90, OURS, 'The classes of 1935, less those who serve longer by their own will'), 'class_age': (3, OURS, ''), 'peace_strength': (600, 'OOB', ''), 'ration_at': (30000, OURS, 'Steel was not rationed before the war'),
'export_free': (640, OURS, 'What did not go to the empire (ASF51: 33 per cent did in 1936)'), 'export_dumped': (300, OURS, ''), 'free_metals': (700, OURS, ''), 'free_food': (300, OURS, 'Most of it comes from the empire'), 'free_fibres': (800, OURS, ''), 'free_rest': (850, OURS, ''), 'swap_dearer': (1200, 'borrowed', ''),
**{f'swap_{k}': (v, OURS, '') for k, v in (('food', 700), ('fibres', 200), ('ore', 300), ('oil', 0), ('metals', 200), ('rubber', 300), ('rest', 300))},
'exchange': (10940, BMS, '66,296 million francs of gold on 27 December 1935, 4,376 million dollars'), 'exchange_kept': (2500, OURS, 'What the Bank of France will not touch'), 'abroad_metals': (35, OURS, ''), 'abroad_food': (78, OURS, ''), 'abroad_fibres': (72, OURS, ''), 'abroad_rest': (62, OURS, 'So that with the routes 3,880 million Reichsmark are bought in 1936 (ASF51: 25,398 million francs)'), 'abroad_grows': (0, OURS, ''),
'soldier_costs': (300, OURS, 'So that the forces of 1936 cost some 15,000 million francs (LON_ARMS40)'), 'fort_costs': (500, OURS, 'Reichsmark of work for the forces with each tonne of steel for building: one of many builders'), 'credit': (60, OURS, ''),
}
for r in c.germany('start.tsv')[1]:                               # what holds once war has come: the figures of 1939
    k = r['key']
    if k.startswith('war.') and k[4:] in war: own[k] = (war[k[4:]][0], war[k[4:]][1], 'Once war has come: ../start.tsv')
own['norm.synthetic'], own['norm.powder'] = (war['capacity.synthetic'][0], OURS, 'The works of 1939'), (war['capacity.powder'][0], OURS, 'The works of 1939')
c.begin(own, [(['loads_industry', 'loads_food', 'war.loads_industry', 'war.loads_food'], .4, 'size'), (['war.ore_per_steel', 'war.ore_days'], 1, 'nothing'), (['war.*'], .45, 'size'), (['winter_other', 'trades_hire'], .25, 'size')], 'France on 1 January 1936. Written by tools/nation/country_FR36.py; keys as in data/nation/1936-01-01/start.tsv. source: a key of ../../sources.tsv; ours; borrowed: Germany\'s figure.')
c.extra([('buys_in_war', 1, '', OURS, L, 'The sea stays open'), ('fit_until', 193909, '', OURS, L, ''), ('stores_bought', 100, '', OURS, L, 'How much more than is wanted a full purse buys for the stores, thousandths'), ('war_shifts', 1450, '', OURS, L, 'France worked one shift until the war: what the same floor counts for with the second, so that the works of autumn 1939 are those of ../start.tsv'), ('flight', 550, 'MRM', OURS, L, 'What leaves in a month, or comes back, when the franc is dearer or cheaper by the whole of its worth than it was in history that month')])
c.regions(R, 'Where France works, in thousandths of the whole, as in 1939.')

c.routes([
('coal_britain', 'British, Polish and Belgian coal', 'coal', 900, 22, 300, 'uk_france', 'BGS', '18.6 Mt of coal and 2.6 of coke in 1936 from all; how it divides is ours'),
('coal_ruhr', 'Coal and coke of the Ruhr', 'coal', 880, 24, 0, '', 'BGS', 'The furnaces of Lorraine live on it; paid in goods, by clearing. It ends with a war against Germany'),
('petrol', 'Petrol and crude from overseas', 'petrol', 240, 62, 900, 'fra_atlantic', 'BGS', '6,009 kt of crude and 584 of petrol in 1936'), ('oil_iraq', 'Oil from Iraq', 'fueloil', 145, 30, 300, 'iraq_oil', 'BGS', ''), ('gasoil', 'Gas oil', 'diesel', 70, 46, 900, 'fra_atlantic', OURS, ''), ('avgas', 'Aviation spirit from America', 'avgas', 5, 130, 1000, 'fra_atlantic', OURS, ''),
('copper', 'Copper', 'copper', 10.3, 449, 700, 'fra_atlantic', 'BGS', '123 kt in 1936, 108 in 1938'), ('rubber', 'Rubber from Indochina', 'rubber', 5.6, 800, 200, 'fra_east', 'STJB57', '67 kt in 1936'), ('grain', 'Grain from North Africa', 'grain', 136, 95, 160, 'fra_africa', 'STJB57', '1,635 kt in 1936'),
('curtiss', 'Curtiss fighters', 'hawk75', 20, 120000, 1000, 'fra_atlantic', 'CHAPMAN', '100 ordered in May 1938, more in December', '1938-12'), ('martin', 'American bombers', 'db7', 30, 300000, 1000, 'fra_atlantic', 'CHAPMAN', '341 Martin and 370 Douglas ordered', '1939-10'),
], 'What France buys abroad, as ../routes.tsv.')

rate = {1936: 16.36, 1937: 24.72, 1938: 34.75, 1939: 39.84}
def rm(what, y): return c39.k(what, str(y))[0] / rate[y] * 2.5 / 12
out = {1936: 0, 1937: 0, 1938: 0, 1939: 0}
gold = {1936: 6340 - 9360, 1937: 0, 1938: 0, 1939: 0}
C = [('productivity', '1936-01', 950, '', OURS, ''), ('productivity', '1939-08', 1000, '', OURS, ''), ('harvest', '1935-08', 940, '', 'ASF51', '14.6 Mt of all grain'), ('harvest', '1936-08', 863, '', 'ASF51', ''), ('harvest', '1937-08', 880, '', 'ASF51', ''), ('harvest', '1938-08', 1157, '', 'ASF51', ''), ('harvest', '1939-08', 987, '', 'ASF51', ''), ('harvest', '1940-08', 750, '', OURS, 'With the men away'),
('money', '1936-01', 1000, '', BMS, 'The franc against the dollar, mean of the year; the days between are ours'), ('money', '1936-09', 1000, '', BMS, '6.34 cents'), ('money', '1936-10', 708, '', BMS, '4.67 cents: the devaluation of 1 October'), ('money', '1937-06', 690, '', BMS, ''), ('money', '1937-07', 575, '', BMS, ''), ('money', '1938-04', 480, '', BMS, ''), ('money', '1938-05', 420, '', BMS, ''), ('money', '1939-08', 400, '', BMS, ''),
('labour_service', '1936-01', 0, 'thousand', OURS, 'There was none'), ('income', '1936-01', 215, 'MRM', OURS, 'What the taxes left for the forces'), ('income', '1938-01', 215, 'MRM', OURS, ''), ('income', '1939-01', 300, 'MRM', OURS, ''), ('income', '1939-08', 400, 'MRM', OURS, '')]
for y in rate:
    for m in ('01', '12' if y < 1939 else '08'): C += [('exports', f'{y}-{m}', round(rm('exports', y), 1), 'MRM', 'ASF51', f'{c39.k("exports", str(y))[0]:.0f} million francs in the year'), ]
    s = c39.k('import.grain', str(y))[0] / 1635 * 1000 if y > 1936 else 1000
    C += [('route.grain', f'{y}-01', round(s), '', 'STJB57', ''), ('route.coal_britain', f'{y}-01', round(c.v('coal_imports', str(y)) / 18638 * 1000), '', 'BGS', '')]
# What the market orders of the steelworks, thousandths of what they could make: the steel of each month (NBER) less what the arms works took.
# September 1939 stands for every month of a peace that goes on.
arms = line([(0, 38), (24, 48), (43, 95)])
C += [('market', m, round(max(0, s - a) / 808 * 1000 ), '', NBER, '' if i else 'Steel made, less the arms: put in, not found') for i, (m, s, a) in enumerate(zip(M, steel, arms))] + [('market', '1939-09', 790, '', OURS, 'If it stays peace: the mean of April to July')]
G = {'1936-01': -60, '1936-03': -60, '1936-04': -230, '1936-09': -360, '1936-10': -150, '1936-12': -150, '1937-01': -10, '1937-12': -10, '1938-01': 60, '1938-12': 60, '1939-01': 105, '1939-08': 105}
if len(sys.argv) > 2: G = eval(sys.argv[2])
C += [('invisibles_free', m, v, 'MRM', OURS, 'Travellers, freight, what is owed, and gold that leaves and comes back: so that the Bank has the gold that it had (BMS41). Put in, not found' if m == '1936-01' else '') for m, v in G.items()] + [('invisibles', '1936-01', 25, 'MRM', OURS, 'Travellers and the empire')]
c.curves(C, '1936-01')

start = {'infantry': 24, 'motor': 7, 'cavalry': 4, 'dlm': 1, 'fortress': 3}
c.types([(*t[:6], start.get(t[0], 0), t[7]) for t in KINDS], 'Kinds of division, as in ../types.tsv; start: how many on 1 January 1936 (data/oob/units_1936-01-01.tsv), those of Africa among the infantry.', **WAYS)
c.pipeline([], 'Works on the way: not found.')
def serving(y): return births[y] * 400 if y < 1915 else births[y] * 200 if y == 1915 else 0
c.cohorts(births, serving, 'Births by year, as in ../cohorts.tsv; serving: who has served or serves, all until the class of 1914 and half of 1915: ours.')

dials = {'front.east': 700, 'front.west': 50, 'front.north': 100, 'front.south': 100, 'front.home': 50, 'callup.army': 8800, 'callup.air': 900, 'callup.navy': 1300, 'youngest': 1915, 'oldest': 1900, 'protect': 700, 'freeexport': 640, 'term': 18, 'cadets': 1500, 'courses': 0, 'spares': 100, 'week': 48, 'money': 1000,
    'shells.small': 300, 'shells.light': 250, 'shells.heavy': 200, 'shells.armour': 100, 'shells.flak': 80, 'shells.bombs': 70, 'abroad.food': 24, 'abroad.fibres': 22, 'abroad.ore': 0, 'abroad.oil': 8, 'abroad.metals': 12, 'abroad.rubber': 2, 'abroad.rest': 18, 'abroad.arms': 5,
    'fuel.petrol.army': 30, 'fuel.petrol.air': 10, 'fuel.petrol.civil': 960, 'fuel.diesel.army': 15, 'fuel.diesel.navy': 15, 'fuel.diesel.civil': 970, 'fuel.fueloil.navy': 170, 'fuel.fueloil.civil': 830,
    'invest.mines': 60, 'invest.oremines': 0, 'invest.steelworks': 0, 'invest.synthetic': 0, 'invest.refinery': 0, 'invest.buna': 0, 'invest.smelters': 90, 'invest.powder': 60, 'invest.floor': 500}
first = {'steel.ammo': 25, 'steel.guns': 10, 'steel.tanks': 10, 'steel.trucks': 15, 'steel.planes': 5, 'steel.ships': 70, 'steel.rail': 40, 'steel.civil': 420, 'steel.building': 250, 'steel.export': 155, 'floor.ammo': 20, 'floor.guns': 20, 'floor.tanks': 15, 'floor.trucks': 18, 'floor.planes': 40, 'floor.ships': 65, 'floor.rail': 20, 'floor.civil': 802, 'comb': 0}
more = [(d, 'week', v, '', OURS, n) for d, v, n in (('1936-11-01', 45, 'The law of forty hours of 21 June 1936, trade by trade: mines in November, metal in December; how it averages is ours'), ('1936-12-01', 42, ''), ('1937-03-01', 40, ''), ('1938-09-01', 42, 'Armament works'), ('1938-12-01', 45, 'The decrees of November 1938'), ('1939-04-01', 47, ''))]
more += [(d, 'money', v, '', BMS, '') for d, v in (('1936-10-01', 708), ('1937-07-01', 575), ('1938-01-01', 520), ('1938-05-05', 420), ('1939-08-01', 400))]
more += [(d, k, v, '', OURS, '') for d, k, v in (('1936-09-01', 'youngest', 1916), ('1937-04-01', 'term', 24), ('1937-09-01', 'youngest', 1917), ('1938-09-01', 'youngest', 1918), ('1939-04-01', 'youngest', 1919), ('1938-04-01', 'invest.floor', 700), ('1938-04-01', 'callup.air', 2300), ('1938-12-01', 'abroad.arms', 25))]
c.choices(dials, made, M, first, more)
c.events([('1939-09-03', 'war', 1, '', OURS, 'The reserve is called up'), ('1939-09-03', 'route.coal_ruhr', 0, '', OURS, 'The border is shut', '', '', 'Germany')] + WAR)

h = [('steel', m, m, s, 'kt', NBER) for m, s in zip(M[:43], steel)]
for y, r in YEAR.items():
    a, b = M[r[0]], M[r[-1]]
    if y < 1939: h += [('made.coal', a, b, c39.v('coal', str(y)) / 12, 'kt', 'BGS'), ('made.aluminium', a, b, c39.v('aluminium', str(y)) / 12000, 'kt', 'BGS'), ('imports', a, b, rm('imports', y), 'MRM', 'ASF51'), ('exports', a, b, rm('exports', y), 'MRM', 'ASF51')]
    for k, what in (('tanks', ('r35', 's35', 'b1')), ('aircraft', ('d510', 'b210', 'ms406', 'potez63', 'leo45', 'transport', 'recon'))): h.append((k, a, b, sum(made[w][i] for w in what for i in r) / len(r), 'pieces', SEC, 'Between the source\'s months ours; trainers ours'))
    h.append(('ammo', a, b, sum(kt[i] for i in r) / len(r), 'kt', OURS))
h += [('exchange', m, m, v, 'MRM', BMS, 'By the weight of the franc of that month') for m, v in (('1936-09', 8270), ('1936-12', 7450), ('1937-12', 6385), ('1938-12', 6075), ('1939-08', 6440))]
h += [('service.army', '1938-06', '1938-06', .563, 'million', 'OOB'), ('service.army', '1939-08', '1939-08', .629, 'million', 'LON_ARMS40')]
c.history(h, 'What history made, a month.')
c.record({'France', 'French', 'FR', 'France (Vichy)', ''}, '1936-01', '1939-08')
print(f'FR 1936: {c.borrowed} rows of start.tsv borrowed')
c.names('How the books of France are written in peace. rate: francs for a Reichsmark on the first day, 15.15 to the dollar; it falls with the dial `money`.', land='France', people='French men and women', books='France', money='francs', bank='The Bank of France', boats='Submarines', builders='Builders', rate=6.06, **OFFICES)
