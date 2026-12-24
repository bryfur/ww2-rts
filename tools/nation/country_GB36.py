# The United Kingdom in peace, from 1 January 1936: data/countries/GB/economy/1936-01-01/ (country.py). Run: country_GB36.py ROOT. It writes the files of 1939 as well, from which it takes models, regions
# and divisions, and goes on into that war with that war's decisions.
# Money: a Reichsmark is 0.40 dollars; the pound 4.97 dollars in 1936, 4.68 in the summer of 1939 (Policy::money): BMS41. Two purses as in 1939: gold and dollars; and sterling.
from country_GB import D as D39, R, T as KINDS, births, own as war, c as c39, WAYS
from country import *
import sys

c = Country(sys.argv[1], 'GB', '1936-01-01')
OURS, L, DIG, ABS, POS = 'ours', 'low', 'DIGEST', 'ABS84', 'POSTAN'
M = months('1936-01', 44)                                       # to August 1939
def quarters(v):                                                # a month in each quarter
    return [v[min(len(v) - 1, i // 3)] for i in range(len(M))]
def line(points):
    out = []
    for i in range(len(M)):
        a = max((p for p in points if p[0] <= i), default=points[0]); b = min((p for p in points if p[0] >= i), default=points[-1])
        out.append(a[1] if a[0] == b[0] else a[1] + (b[1] - a[1]) * (i - a[0]) / (b[0] - a[0]))
    return out

held = {  # stock, fielded on 1 January 1936, source, note
'no4': (1100000, 250000, OURS, ''), 'bren': (14000, 9000, OURS, 'Lewis and Vickers guns'), 'mortar3': (100, 400, OURS, ''), 'pdr2': (0, 0, POS, 'None in 1936'), 'pdr25': (470, 1000, OURS, 'held.guns.field: 1,470 of the last war'), 'medium': (320, 260, OURS, ''), 'siege': (60, 290, OURS, ''), 'bofors': (0, 0, DIG, ''),
'aa37': (100, 160, 'COLLIER', '60 at home fit for use; the others old or abroad'), 'mk6': (75, 280, POS, '375 tanks, of which 304 were officially obsolete'), 'cruiser': (0, 0, POS, ''), 'matilda': (0, 20, OURS, 'Old medium tanks'), 'carrier': (0, 60, OURS, ''), 'quad': (100, 900, OURS, ''), 'bedford': (500, 5500, OURS, ''),
'hurricane': (0, 0, POS, ''), 'curtiss': (0, 0, OURS, ''), 'wellington': (0, 0, POS, ''), 'blenheim': (0, 0, POS, ''), 'hudson': (0, 0, OURS, ''), 'bombay': (0, 40, OURS, ''), 'trainer': (300, 1100, OURS, ''), 'tclass': (0, 50, POS, ''), 'escort': (0, 180, POS, '')}
D = []
for d in D39:
    if d[0] == 'hurricane': D += [('gladiator', 'Gladiator, Gauntlet and older fighters', 'fighter', 'planes', '1934-01', 52000, 3600, 900, 40, 0, 0, 90, 320, OURS, '1,000 aircraft of the first line at home and overseas (accounts_more.tsv); how they divide is ours')]
    if d[0] == 'wellington': D += [('hind', 'Hind, Hart and older bombers', 'bomber', 'planes', '1932-01', 62000, 4600, 1300, 50, 0, 0, 150, 470, OURS, '')]
    h = held.get(d[0], (0, 0, d[13], d[14]))
    D.append((*d[:11], *h[:2], h[2], h[3]))
c.designs(D, 'Models that Britain can build or buy, with the pieces of 1 January 1936. Prices as in ../designs.tsv.')

planes38 = [161, 140, 210, 158, 213, 163, 210, 202, 326, 348, 364, 332, 445, 579, 712, 634, 702, 681, 695, 568]                      # January 1938 to August 1939, POSTAN appendix 4
fight38 = [29, 15, 36, 3, 24, 11, 24, 47, 40, 43, 49, 50, 78, 107, 117, 111, 140, 127, 114, 83]
bomb38 = [48, 52, 58, 48, 48, 40, 42, 38, 69, 77, 91, 87, 113, 128, 162, 122, 156, 146, 151, 132]
early, f36, b36 = [spread(v, M[:24]) for v in ({1936: 1830, 1937: 2218}, {1936: 210, 1937: 270}, {1936: 258, 1937: 529})]
planes, fighters, bombers = early + planes38, f36 + fight38, b36 + bomb38
newf, newb, big = line([(0, 0), (22, 0), (30, .7), (38, 1)]), line([(0, 0), (12, .05), (20, .7), (28, 1)]), line([(0, .3), (24, .35), (43, .36)])
tanks = [3.5] * 15 + [3.6] * 9 + quarters([0, 25, 48.7, 66, 48.3, 131.3, 58])[:20]
light, cruiser = line([(0, .8), (30, .9), (43, .65)]), line([(0, 0), (30, .05), (36, .15), (43, .18)])
made = {
'no4': [160] * 24 + quarters([503, 564, 1325, 1617, 1255, 2843, 1933])[:20], 'bren': [1] * 18 + [40] * 6 + quarters([103, 147, 623, 953, 1104, 1126, 1364])[:20], 'mortar3': line([(0, 4), (30, 20), (43, 60)]), 'pdr2': [2.4 * .55] * 15 + [11 * .55] * 9 + [v * .55 for v in quarters([17, 25.3, 32.7, 45, 38, 82.7, 113])[:20]],
'pdr25': [0] * 44, 'medium': [0] * 44, 'siege': [1] * 44, 'bofors': [0] * 38 + [4] * 6, 'aa37': [0] * 24 + quarters([1, 12.3, 21, 33.3, 37, 58.7, 75])[:20],
'mk6': [t * l for t, l in zip(tanks, light)], 'cruiser': [t * k for t, k in zip(tanks, cruiser)], 'matilda': [t * (1 - l - k) for t, l, k in zip(tanks, light, cruiser)], 'carrier': [13] * 15 + [17] * 9 + quarters([4.7, 15.3, 86, 121, 135, 171, 184])[:20],
# With them before 1938 ten a month of dragons and old tanks that were rebuilt: ours
'quad': line([(0, 20), (24, 50), (43, 180)]), 'bedford': spread({1936: 107609, 1937: 118116, 1938: 104000, 1939: 102000}, M),
'gladiator': [f * (1 - n) for f, n in zip(fighters, newf)], 'hurricane': [f * n for f, n in zip(fighters, newf)], 'hind': [b * (1 - n) for b, n in zip(bombers, newb)], 'wellington': [b * n * s for b, n, s in zip(bombers, newb, big)], 'blenheim': [b * n * (1 - s) for b, n, s in zip(bombers, newb, big)], 'bombay': [1] * 44,
'trainer': [max(0, p - f - b) for p, f, b in zip(planes, fighters, bombers)], 'tclass': line([(0, .3), (43, .6)]), 'escort': line([(0, 3.4), (18, 4.3), (43, 5)]), 'loco': [35] * 44, 'wagon': [2400] * 44,
}
kt = line([(0, .7), (14, 1.0), (16, 2.3), (24, 3.2), (36, 6), (43, 11.5)])      # 184 thousand rounds for the army from April 1936 to March 1937, 1,157 in the nine months after, 2,618 in 1938 (DIGEST table 123), at our weights, and bombs, cartridges and the navy's shells

own = {
'stock.coal': (13500, OURS, 'With users and dealers, as in 1939'), 'stock.ore': (900, OURS, ''), 'stock.steel': (560, OURS, ''), 'stock.copper': (55, OURS, ''), 'stock.aluminium': (4, OURS, ''), 'stock.rubber': (50, ABS, 'With the works; 212 kt lay in London and Liverpool, public and private (accounts_more.tsv)'), 'stock.explosive': (12, OURS, ''),
'stock.avgas': (60, OURS, 'Of 4.8 Mt of oil in all, 3.05 of it the Admiralty\'s (accounts_more.tsv); how the rest divides is ours'), 'stock.petrol': (900, OURS, ''), 'stock.diesel': (560, OURS, ''), 'stock.fueloil': (3250, 'PAYTON', '3,048 the Admiralty\'s'), 'stock.grain': (4700, OURS, 'On the farms, in mills and ports'),
'shells.small': (32, OURS, 'Shells in store: not found'), 'shells.light': (45, OURS, ''), 'shells.heavy': (62, OURS, 'Left from 1918'), 'shells.armour': (.5, OURS, ''), 'shells.flak': (4, OURS, ''), 'shells.bombs': (10, OURS, ''),
'capacity.mines': (19700, DIG, '232 Mt in 1936, 244 in 1937'), 'capacity.oremines': (345, ABS, 'Iron in the ore dug: 3,871 kt in 1936, 4,332 in 1937'), 'capacity.steelworks': (1101, OURS, '13,209 kt a year (accounts_more.tsv: capacity.steel): as much as is ordered is made'), 'capacity.synthetic': (10, 'PAYTON', 'Billingham'),
'capacity.refinery': (32, OURS, 'Benzole and home oil: 471 kt in 1936 with Billingham'), 'capacity.buna': (.01, OURS, 'None'), 'capacity.smelters': (1.3, OURS, 'Fort William'), 'capacity.powder': (1.4, OURS, '14.5 and 7.6 thousand short tons of propellants and high explosives in 1938'),
'floor.ammo': (3, OURS, 'From what was made, as all floors here'), 'floor.guns': (1.5, OURS, ''), 'floor.tanks': (.6, OURS, ''), 'floor.trucks': (92, OURS, 'Every lorry of the country, not the army\'s alone'), 'floor.planes': (13, OURS, ''), 'floor.ships': (56, OURS, 'Merchant ships most of it'), 'floor.rail': (24, OURS, ''), 'floor.civil': (415, OURS, ''),
'men.farm': (890, OURS, '960 thousand; which branch has how many is ours, here and below (accounts_more.tsv: work.*)'), 'men.base': (1080, OURS, '770 thousand in mines'), 'men.arms': (1560, OURS, '2.02 million in metal'), 'men.build': (1075, OURS, ''), 'men.transport': (1045, OURS, ''), 'men.civil': (6300, OURS, ''),
'women.farm': (70, OURS, ''), 'women.base': (10, OURS, ''), 'women.arms': (340, OURS, ''), 'women.build': (15, OURS, ''), 'women.transport': (75, OURS, ''), 'women.civil': (3850, OURS, ''),
'service.army': (196.1, 'ABSTRACT', 'At home and overseas, without India\'s'), 'service.air': (45.8, 'ABSTRACT', ''), 'service.navy': (98.2, 'ABSTRACT', ''),
'export_steel': (106, ABS, '1.67 Mt in 1936, half-finished and finished'), 'ore_per_steel': (500, OURS, 'Much scrap goes into the furnaces'), 'ore_flow': (640, OURS, ''), 'lean_ore': (700, OURS, 'The works are built for lean home ore'), 'mines_own_coal': (65, OURS, ''), 'coal_railway': (1150, OURS, ''), 'coal_power': (7450, OURS, 'Power, gas and industry'), 'coal_homes': (3900, OURS, ''), 'coal_export': (3950, ABS, '47 Mt in 1936, ships\' fuel among it'),
'copper_home': (5, OURS, 'Scrap'), 'copper_civil': (10, OURS, ''), 'rubber_civil': (5.6, OURS, ''), 'chemists': (240000, OURS, ''), 'chemists_more': (20000, OURS, ''), 'miners_per_mt': (39400, ABS, '770 thousand in coal'), 'steelmen_per_mt': (185000, OURS, ''),
'wagons': (636000, ABS, '1,272,000 at half the load of a German one'), 'locomotives': (20357, ABS, ''), 'loads_army': (15000, OURS, ''), 'transport_workers': (1120, ABS, ''), 'coal_by_rail': (560, 'borrowed', ''), 'upkeep_steel': (95, OURS, ''), 'new_men': (6000, OURS, ''), 'farm_workers': (960, ABS, ''), 'foreign_peace': (0, OURS, ''),
'trained_reserve': (30000, OURS, ''), 'recruits_in_training': (0, OURS, ''), 'civil_workers': (10250, OURS, ''), 'civil_goods_1939': (230000, OURS, ''), 'grain_need': (1240, OURS, 'Bread and fodder: harvests and what came in, some 15 Mt a year'), 'harvest': (6370, ABS, 'As in 1939'), 'floor_grow_least': (1500, OURS, ''),
'petrol_home_army': (3, OURS, ''), 'diesel_home_army': (1, OURS, ''), 'petrol_air_force': (2, OURS, ''), 'avgas_training': (4, OURS, ''), 'fueloil_navy': (92, OURS, '1.1 Mt a year in peace'), 'diesel_navy': (4, OURS, ''), 'petrol_civil': (345, 'BGS', '4,130 kt of petrol came in in 1936'), 'diesel_civil': (190, 'BGS', 'With paraffin'), 'fueloil_civil': (80, OURS, ''),
'squadrons_fighters': (520, OURS, 'The plan of the air staff'), 'squadrons_heavy_fighters': (0, OURS, ''), 'squadrons_bombers': (900, OURS, ''), 'squadrons_dive_bombers': (0, OURS, ''), 'squadrons_transports': (50, OURS, ''), 'cohort_fit': (360, OURS, ''),
'idle': (1888, ABS, 'On the registers in January 1936'), 'reserve': (400, OURS, 'Soldiers of the war of 1914 under 45 and fit'), 'reserve_served': (356.1, OURS, 'accounts_more.tsv: reserves and the Territorial Army'), 'officers': (13500, OURS, 'With 9,000 abroad'), 'reserve_officers': (22000, OURS, ''), 'cadets': (900, OURS, ''), 'officers_other': (15, OURS, ''), 'officers_lost': (45, OURS, ''), 'officers_peace': (60, OURS, ''),
'class_serving': (0, OURS, 'Nobody has to serve'), 'class_age': (3, OURS, ''), 'peace_strength': (560, 'OOB', ''), 'ration_at': (30000, OURS, 'Steel was not rationed before the war'), 'winter_other': (6, OURS, ''), 'trades_hire': (24, OURS, ''),
'export_free': (200, OURS, 'What brings dollars, Canadian ones among them'), 'export_dumped': (400, OURS, ''), 'free_metals': (400, OURS, ''), 'free_food': (260, OURS, 'Two fifths of what was bought came from the empire (ABS84)'), 'free_fibres': (300, OURS, ''), 'free_rest': (350, OURS, ''), 'swap_dearer': (1100, OURS, 'From the sterling area in place of America'),
**{f'swap_{k}': (v, OURS, '') for k, v in (('food', 800), ('fibres', 500), ('ore', 500), ('oil', 450), ('metals', 500), ('rubber', 900), ('rest', 400))},
'exchange': (6076, 'BOE_EEA', '493 million pounds of gold on 1 January 1936, at 4.93 dollars'), 'exchange_kept': (2500, OURS, 'What the Bank and the Treasury will not touch'), 'abroad_metals': (62, OURS, ''), 'abroad_food': (320, OURS, 'Meat, butter, sugar, tea, fruit; grain by its route'), 'abroad_fibres': (235, OURS, 'Cotton, wool, timber'), 'abroad_rest': (100, OURS, 'With the routes some 878 a month: 847.8 million pounds in 1936 (ABS84)'), 'abroad_grows': (200, OURS, ''),
'soldier_costs': (330, OURS, 'So that the forces cost 137 million pounds in 1935 and 186 in 1936 (HANCOCK)'), 'fort_costs': (120, OURS, ''), 'credit': (90, OURS, 'Loans for defence from 1937 on'),
}
for r in c.germany('start.tsv')[1]:                               # what holds once war has come: the figures of 1939
    k = r['key']
    if k.startswith('war.') and k[4:] in war: own[k] = (war[k[4:]][0], war[k[4:]][1], 'Once war has come: ../start.tsv')
own['norm.synthetic'], own['norm.powder'] = (war['capacity.synthetic'][0], OURS, 'The works of 1939'), (war['capacity.powder'][0], OURS, 'The works of 1939')
c.begin(own, [(['loads_industry', 'loads_food', 'war.loads_industry', 'war.loads_food'], .55, 'size'), (['war.ore_days'], 1, 'nothing')], 'The United Kingdom on 1 January 1936. Written by tools/nation/country_GB36.py; keys as in data/nation/1936-01-01/start.tsv. source: a key of ../../sources.tsv or ../../sources_more.tsv; ours; borrowed: Germany\'s figure.')
c.extra([('buys_in_war', 1, '', OURS, L, 'The sea stays open'), ('trucks_home', 80, '', OURS, L, 'What the standard of living loses, thousandths, if trade and farms get none of the lorries they are to have'), ('gold_from', 0, '', OURS, L, 'Clearing and gold are two purses: 0, what clearing cannot pay for is not bought, however much gold there is'), ('trains_usual', 20, '', OURS, L, 'Wagon loads a day for the garrisons, beside loads_army'), ('war.trains_usual', 1500, '', OURS, L, 'As in the books of 1939'), ('volunteers', 1, '', OURS, L, 'Nobody has to serve before May 1939: men enlist, month by month'), ('called_at', 18, '', OURS, L, ''), ('fit_until', 193909, '', OURS, L, 'How far out/economy --fit follows the lists'), ('stores_bought', 100, '', OURS, L, 'How much more than is wanted a full purse buys for the stores, thousandths'), ('war_shifts', 1150, '', OURS, L, 'The second shift comes with the war, so that the works of autumn 1939 are those of ../start.tsv'),
    ('flight', 400, 'MRM', OURS, L, 'What leaves in a month, or comes, when the pound is dearer or cheaper by the whole of its worth than it was in history that month'), ('hoard_fueloil', 20, '', OURS, L, 'Months of use that are laid by: the Admiralty\'s tanks')])
c.regions(R, 'Where Britain works, in thousandths of the whole, as in 1939.')
c.routes([
('ore', 'Iron ore from Sweden, Spain and North Africa', 'ore', 303, 18.2, 100, 'uk_norway', 'BGS', '3.6 Mt of iron in 1936, 4.3 in 1937'), ('steel', 'Steel from the Continent and America', 'steel', 84, 150, 300, 'uk_atlantic', ABS, '1.34 Mt of ingots in 1936; here as finished steel'),
('petrol', 'Petrol', 'petrol', 344, 62, 450, 'uk_atlantic', 'BGS', '4,130 kt in 1936, 4,792 in 1938, aviation spirit among it'), ('avgas', 'Aviation spirit', 'avgas', 6, 130, 700, 'uk_atlantic', OURS, ''), ('heavy', 'Fuel oil', 'fueloil', 170, 30, 350, 'uk_atlantic', 'BGS', '3,188 kt of heavy oils in 1936'), ('gasoil', 'Gas oil, paraffin and lubricants', 'diesel', 200, 46, 350, 'uk_atlantic', 'BGS', ''),
('copper', 'Copper from Canada, Chile and Rhodesia', 'copper', 21.5, 449, 400, 'uk_atlantic', ABS, '228 kt in 1936, 298 in 1937'), ('rubber', 'Rubber from Malaya', 'rubber', 7, 800, 0, 'uk_south', ABS, 'What the works use; in 1936 it came out of the stores in London and more was sold on than came in, 92.5 kt were kept in 1937'), ('aluminium', 'Aluminium from Canada', 'aluminium', 2.2, 1100, 800, 'uk_atlantic', OURS, ''),
('grain', 'Grain from Canada, the Plate and Australia', 'grain', 850, 95, 400, 'uk_atlantic', ABS, '10.2 Mt in 1936, 9.5 in 1938'), ('bofors_buy', 'Bofors guns from Sweden and Poland', 'bofors', 15, 26000, 500, 'uk_norway', OURS, '253 ready in September 1939 (COLLIER), hardly any of them made at home', '1938-02'),
('hudsons', 'Aircraft from America', 'hudson', 25, 260000, 1000, 'uk_atlantic', OURS, '200 Hudsons and as many Harvards ordered in June 1938', '1939-02'), ('curtiss', 'Fighters from America', 'curtiss', 20, 110000, 1000, 'uk_atlantic', OURS, '', '1940-07'),
('trucks_out', 'Lorries for trade and industry', 'bedford', -8250, 0, 0, '', ABS, '76,842 new goods vehicles were registered in 1936; most of the others went abroad. The forces took 34,918 wheeled vehicles in the 41 months to August 1939 (DIGEST)'),
], 'What Britain buys abroad, as ../routes.tsv; below nothing: it is delivered out of the stores.', dials=['ore', 'steel', 'petrol', 'avgas', 'heavy', 'gasoil', 'copper', 'rubber', 'aluminium', 'grain', 'bofors_buy', 'hudsons', 'trucks_out'])

rate = {1936: 4.971, 1937: 4.944, 1938: 4.889, 1939: 4.68}
def rm(million, yy): return million * rate[yy] / .4 / 12
IMP, EXP = {1936: 847.8, 1937: 1028, 1938: 919.5, 1939: 885.5}, {1936: 440.6, 1937: 521.4, 1938: 470.8, 1939: 465}
G = {'1936-01': 290, '1936-03': 420, '1936-07': 560, '1936-12': 330, '1937-06': 330, '1937-12': 180, '1938-04': 60, '1938-07': -60, '1938-10': -140, '1938-12': -20, '1939-03': 100, '1939-06': 60, '1939-08': -300}
if len(sys.argv) > 2: G = eval(sys.argv[2])
steel = spread({1936: 11974, 1937: 13192, 1938: 10565, 1939: (1075, 1180, 1110, 1110)}, M, 3)
arms = line([(0, 190), (24, 245), (43, 320)])            # what the lorries, ships, guns and shells of these books take, raw steel
C = [('productivity', '1936-01', 960, '', OURS, ''), ('productivity', '1937-06', 950, '', OURS, ''), ('productivity', '1938-04', 850, '', OURS, 'New models and new works'), ('productivity', '1938-10', 850, '', OURS, ''), ('productivity', '1939-04', 900, '', OURS, 'As in ../curves.tsv'), ('productivity', '1940-05', 1100, '', OURS, ''), ('productivity', '1941-06', 1150, '', OURS, ''),
('harvest', '1935-08', 742, '', ABS, '4.7 Mt of all grain'), ('harvest', '1936-08', 683, '', ABS, ''), ('harvest', '1937-08', 654, '', ABS, ''), ('harvest', '1938-08', 789, '', ABS, ''), ('harvest', '1939-08', 1000, '', ABS, ''), ('harvest', '1940-08', 1200, '', ABS, ''), ('harvest', '1941-08', 1380, '', OURS, ''),
('money', '1936-01', 1000, '', 'BMS41', 'The pound against the dollar; the days between are ours'), ('money', '1937-06', 994, '', 'BMS41', ''), ('money', '1938-06', 998, '', 'BMS41', ''), ('money', '1938-12', 940, '', 'BMS41', ''), ('money', '1939-08', 938, '', 'BMS41', ''), ('labour_service', '1936-01', 0, 'thousand', OURS, 'There was none'),
('income', '1936-01', 145, 'MRM', 'HANCOCK', 'What the budget gave the forces: 137 million pounds in 1935, 186 in 1936, 262 in 1937, 400 in 1938'), ('income', '1937-04', 210, 'MRM', 'HANCOCK', ''), ('income', '1938-04', 300, 'MRM', 'HANCOCK', ''), ('income', '1939-08', 520, 'MRM', 'HANCOCK', '')]
for yy in rate:
    for m in ('01', '12' if yy < 1939 else '08'): C += [('exports', f'{yy}-{m}', round(rm(EXP[yy], yy), 1), 'MRM', ABS, f'{EXP[yy]} million pounds in the year')]
C += [('invisibles', m, v, 'MRM', OURS, 'Freight, interest, what the City earns, and balances that the empire leaves in London' if m == '1936-01' else '') for m, v in (('1936-01', 170), ('1937-06', 250), ('1938-06', 220), ('1939-08', 220))]
C += [('market', m, round(max(0, s - a) / 1101 * 1000), '', DIG, '' if i else 'Steel made in the year, less the arms: put in, not found; how it runs within the year is ours') for i, (m, s, a) in enumerate(zip(M, steel, arms))] + [('market', '1939-09', 930, '', OURS, 'If it stays peace')]
C += [('invisibles_free', m, v, 'MRM', OURS, 'Money that seeks safety in London and leaves it again: so that the gold is there that was there (BOE_EEA). Put in, not found' if m == '1936-01' else '') for m, v in G.items()]
def scale(i, *points): return [(f'route.{i}', m, v, '', s, '') for m, v, s in points]
C += [*scale('ore', ('1936-01', 960, 'BGS'), ('1937-06', 1180, 'BGS'), ('1938-06', 870, 'BGS'), ('1939-06', 890, 'BGS')), *scale('steel', ('1936-01', 1000, ABS), ('1937-06', 1130, ABS), ('1938-06', 780, ABS), ('1939-06', 1100, ABS)), *scale('petrol', ('1936-01', 980, 'BGS'), ('1938-06', 1140, 'BGS'), ('1939-08', 1250, OURS)), *scale('avgas', ('1936-01', 700, OURS), ('1938-06', 2200, OURS), ('1939-08', 7000, OURS)), *scale('heavy', ('1936-01', 1000, 'BGS'), ('1938-12', 1100, 'BGS')),
    *scale('copper', ('1936-01', 880, ABS), ('1937-06', 1150, ABS), ('1938-06', 1020, ABS), ('1939-06', 1210, ABS)), *scale('rubber', ('1936-01', 1300, OURS), ('1937-06', 1500, OURS), ('1938-06', 1500, ABS), ('1939-06', 1800, OURS)), *scale('aluminium', ('1936-01', 600, OURS), ('1939-08', 2000, OURS)), *scale('grain', ('1936-01', 1000, ABS), ('1938-06', 930, ABS), ('1939-06', 880, ABS)),
    *scale('trucks_out', ('1936-01', 1010, OURS), ('1937-06', 1110, OURS), ('1938-06', 950, OURS), ('1939-08', 880, OURS))]
c.curves(C, '1936-01')
start = {'infantry': 5, 'territorial': 13, 'tankbrigade': 1, 'garrison': 3, 'recon': 1}
c.types([(*t[:6], start.get(t[0], 0), t[7]) for t in KINDS], 'Kinds of division, as in ../types.tsv; start: how many on 1 January 1936 (data/oob/units_1936-01-01.tsv).', **WAYS)
c.pipeline([], 'Works on the way: not found.')
def serving(b): return int(births[b] * 1000 * (.36 * .03 if b <= 1917 else 0))
c.cohorts(births, serving, 'Births by year, as in ../cohorts.tsv; serving: the few who had enlisted, ours.')
dials = {'front.east': 200, 'front.west': 50, 'front.north': 100, 'front.south': 500, 'front.home': 150, 'fuel.petrol.army': 20, 'fuel.petrol.air': 10, 'fuel.petrol.civil': 970, 'fuel.diesel.army': 10, 'fuel.diesel.navy': 30, 'fuel.diesel.civil': 960, 'fuel.fueloil.navy': 540, 'fuel.fueloil.civil': 460, 'release': 45,
    'callup.army': 40, 'callup.air': 830, 'callup.navy': 380, 'youngest': 1918, 'oldest': 1905, 'protect': 500, 'freeexport': 200, 'term': 36, 'cadets': 900, 'courses': 800, 'spares': 160, 'week': 47, 'money': 1000,
    'shells.small': 250, 'shells.light': 200, 'shells.heavy': 80, 'shells.armour': 30, 'shells.flak': 240, 'shells.bombs': 200, 'abroad.food': 400, 'abroad.fibres': 210, 'abroad.ore': 12, 'abroad.oil': 70, 'abroad.metals': 110, 'abroad.rubber': 12, 'abroad.rest': 110, 'abroad.arms': 5,
    'invest.mines': 200, 'invest.oremines': 60, 'invest.steelworks': 160, 'invest.synthetic': 5, 'invest.refinery': 15, 'invest.buna': 0, 'invest.smelters': 20, 'invest.powder': 60, 'invest.floor': 480}
first = {'steel.ammo': 6, 'steel.guns': 3, 'steel.tanks': 3, 'steel.trucks': 45, 'steel.planes': 5, 'steel.ships': 125, 'steel.rail': 45, 'steel.civil': 380, 'steel.building': 245, 'steel.export': 143, 'floor.ammo': 5, 'floor.guns': 3, 'floor.tanks': 2, 'floor.trucks': 129, 'floor.planes': 24, 'floor.ships': 95, 'floor.rail': 41, 'floor.civil': 701, 'comb': 0}
more = [(d, k, v, '', s, n) for d, k, v, s, n in (('1937-06-01', 'money', 994, 'BMS41', ''), ('1938-06-01', 'money', 998, 'BMS41', ''), ('1938-12-01', 'money', 940, 'BMS41', 'The pound gives way after Munich'), ('1939-08-25', 'money', 938, 'BMS41', ''), ('1937-04-01', 'callup.air', 1150, OURS, ''), ('1937-01-01', 'spares', 250, OURS, 'Works that are being laid out for new models and make engines for the reserve'), ('1938-01-01', 'spares', 300, OURS, ''), ('1938-09-01', 'spares', 220, OURS, ''), ('1939-02-01', 'spares', 130, OURS, ''), ('1938-04-01', 'callup.air', 2300, OURS, ''), ('1939-04-01', 'callup.air', 3600, OURS, ''), ('1938-04-01', 'callup.navy', 900, OURS, ''),
    ('1936-10-01', 'courses', 1300, OURS, 'The Territorial Army: 141 thousand in October 1936, 186 in October 1938 (ABSTRACT)'), ('1938-04-01', 'courses', 2700, OURS, ''), ('1939-04-01', 'courses', 42000, 'HC_TA39', 'Twice as large by the word of 29 March 1939: 407 thousand in July'), ('1939-07-15', 'callup.army', 34000, 'PARKER', 'The Military Training Act: the first militiamen come in July'), ('1938-04-01', 'invest.floor', 700, OURS, 'Shadow factories'), ('1938-04-01', 'invest.powder', 160, OURS, ''), ('1939-03-01', 'abroad.arms', 30, OURS, ''), ('1938-04-01', 'cadets', 1500, OURS, ''))]
c.choices(dials, made, M, first, more)
c.events([('1939-09-03', 'war', 1, '', OURS, 'The Territorial Army and the reserves are called up on 1 September'), ('1939-09-03', 'route.trucks_out', 0, '', OURS, 'The forces take what is made', '', '', 'Germany'), ('1940-05-10', 'need.home.dead', 300, '', OURS, ''), ('1940-05-10', 'need.home.hurt', 500, '', OURS, '')])

h = []
coal, sy = {1936: 232119, 1937: 244268, 1938: 230658, 1939: 235050}, {1936: 11974, 1937: 13192, 1938: 10565}
def rng(a, b): return range(M.index(a), M.index(b) + 1)
for yy in rate:
    a, b = f'{yy}-01', '1939-08' if yy == 1939 else f'{yy}-12'
    r = rng(a, b)
    if yy < 1939: h += [('steel', a, b, sy[yy] / 12, 'kt', DIG)]
    h += [('made.coal', a, b, coal[yy] / 12, 'kt', DIG), ('imports', a, b, rm(IMP[yy], yy), 'MRM', ABS), ('exports', a, b, rm(EXP[yy], yy), 'MRM', ABS), ('tanks', a, b, sum(tanks[i] for i in r) / len(r), 'pieces', DIG), ('kind.at_gun', a, b, sum(made['pdr2'][i] for i in r) / len(r), 'pieces', DIG, 'What goes into tanks taken off, ours'), ('kind.flak_heavy', a, b, max(.1, sum(made['aa37'][i] for i in r) / len(r)), 'pieces', DIG),
        ('kind.truck', a, b, sum(made['bedford'][i] for i in r) / len(r), 'pieces', ABS), ('ammo', a, b, sum(kt[i] for i in r) / len(r), 'kt', DIG, 'By our weights of a round')]
    for k, v in (('aircraft', planes), ('kind.fighter', fighters), ('kind.bomber', bombers)): h.append((k, a, b, sum(v[i] for i in r) / len(r), 'pieces', DIG if yy < 1938 else POS))
for m, v, x in (('1936-06', 620, 5.02), ('1936-12', 703, 4.91), ('1937-06', 792, 4.93), ('1937-12', 825, 5.0), ('1938-06', 795, 4.96), ('1938-12', 615, 4.67), ('1939-06', 542, 4.68), ('1939-08', 503, 4.4)): h.append(('exchange', m, m, v * x / .4, 'MRM', 'BOE_EEA'))
for m, v in (('1936-09', .1923), ('1937-09', .1908), ('1938-09', .1933), ('1939-08', .2377)): h.append(('service.army', m, m, v, 'million', 'ABSTRACT'))
for m, v in (('1937-03', .0562), ('1938-03', .0695), ('1939-08', .1125)): h.append(('service.air', m, m, v, 'million', ABS))
c.history(h, 'What history made, a month.')
c.record({'United Kingdom', 'Britain', 'GB', ''}, '1936-01', '1939-08')
c.names('How the books of the United Kingdom are written in peace. rate: pounds for a Reichsmark on the first day, 4.97 dollars and 40 cents.', land='the United Kingdom', people='British men and women', books='the United Kingdom', money='pounds', bank='The Bank of England', boats='Submarines', builders='Builders', rate=0.0805)
print(f'GB 1936: {c.borrowed} rows of start.tsv borrowed')
