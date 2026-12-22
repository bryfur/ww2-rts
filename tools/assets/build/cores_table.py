#!/usr/bin/env python3
# Writes data/map/cores.tsv: python3 tools/assets/build/cores_table.py. How cities were built about 1939, by ellipses laid over them: the map fills them with closed blocks, whatever stands there today.
# Places, sizes and directions are ours, set down from general knowledge of these cities; nothing is measured from a plan. Azimuths here are degrees clockwise from north; in the table they are counter-clockwise from the map's x axis.
import math, os
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../data/map/cores.tsv')
K = 'general knowledge'
# kind, lon, lat, half length, half width, azimuth of the length, azimuth of the streets (None: the map finds it from the streets it has)
C = {
'Warszawa': [('rows', 21.000, 52.238, 5200, 3600, 343, 342), ('inner', 21.001, 52.2375, 2800, 1750, 342, 342), ('inner', 21.038, 52.2535, 1350, 700, 322, 322), ('inner', 20.970, 52.2360, 1100, 450, 83, 83), ('inner', 21.0215, 52.2040, 950, 420, 356, 356), ('inner', 20.984, 52.2170, 800, 480, 58, 58),
  ('works', 20.962, 52.2300, 850, 520, 83, 83), ('works', 21.066, 52.2480, 950, 650, 60, None), ('works', 21.0345, 52.2405, 330, 180, 330, None), ('villas', 21.055, 52.2320, 900, 430, 320, 320), ('villas', 20.985, 52.2700, 750, 600, 350, None), ('villas', 21.0075, 52.2145, 380, 300, 342, 342), ('old', 21.0110, 52.2510, 560, 260, 332, 332),
  *(('square', x, y, r, r, 0, n) for n, x, y, r in (('Pilsudski square', 21.0118, 52.2408, 95), ('Theatre square', 21.0107, 52.2436, 60), ('Castle square', 21.0131, 52.2472, 45), ('Napoleon square', 21.0136, 52.2352, 45), ('Three Crosses square', 21.0230, 52.2285, 60), ('Union of Lublin square', 21.0212, 52.2134, 50),
    ('Saviour square', 21.0178, 52.2199, 40), ('Grzybowski square', 21.0035, 52.2366, 45), ('Krasinski square', 21.0055, 52.2487, 45), ('Kercelak market', 20.9845, 52.2385, 80), ('Old Town market', 21.0122, 52.2497, 38), ('Narutowicz square', 20.9855, 52.2185, 50), ('Polytechnic square', 21.0117, 52.2200, 45), ('Iron Gate square', 21.0020, 52.2400, 50)))],
'Łódź': [('rows', 19.458, 51.768, 3900, 2300, 351, 351), ('inner', 19.457, 51.7655, 2400, 1050, 351, 351), ('inner', 19.453, 51.7850, 750, 600, 351, None), ('works', 19.479, 51.7550, 750, 480, 80, 80), ('works', 19.4445, 51.7800, 420, 320, 80, None), ('square', 19.4546, 51.7768, 42, 42, 0, 'Liberty square')],
'Kraków': [('inner', 19.938, 50.0610, 1500, 1200, 0, None), ('inner', 19.946, 50.0500, 650, 520, 0, None), ('old', 19.938, 50.0610, 700, 460, 0, 352), ('square', 19.9373, 50.0617, 100, 100, 0, 'Main market')],
'Poznań': [('inner', 16.918, 52.4040, 1600, 1150, 90, None), ('old', 16.934, 52.4080, 420, 360, 0, None), ('square', 16.9342, 52.4083, 70, 70, 0, 'Old market')],
'Lwów': [('inner', 24.024, 49.8390, 1750, 1300, 0, None), ('old', 24.0322, 49.8419, 360, 300, 0, None), ('square', 24.0315, 49.8417, 66, 66, 0, 'Market')],
'Wilno': [('inner', 25.275, 54.6860, 1200, 800, 90, None), ('old', 25.287, 54.6800, 850, 560, 0, None)],
'Danzig': [('inner', 18.647, 54.3530, 1150, 650, 350, None), ('old', 18.6535, 54.3495, 950, 480, 350, 350)],
'Gdynia': [('inner', 18.536, 54.5190, 950, 560, 320, None)], 'Lublin': [('inner', 22.557, 51.2475, 950, 480, 85, None), ('old', 22.5685, 51.2478, 330, 240, 90, None)], 'Częstochowa': [('inner', 19.123, 50.8120, 950, 480, 88, None)],
'Toruń': [('old', 18.606, 53.0105, 720, 360, 100, None)], 'Katowice': [('inner', 19.022, 50.2590, 950, 650, 90, None)], 'Bydgoszcz': [('inner', 18.004, 53.1270, 900, 700, 0, None), ('old', 18.001, 53.1220, 330, 240, 90, None)],
'Berlin': [('inner', 13.400, 52.5150, 6200, 4600, 90, None), ('works', 13.263, 52.5380, 1300, 700, 90, None), ('works', 13.330, 52.5270, 700, 450, 90, None), ('villas', 13.270, 52.4830, 2300, 1500, 0, None), ('villas', 13.290, 52.4560, 1500, 1200, 0, None),
  *(('square', x, y, r, r, 0, n) for n, x, y, r in (('Alexanderplatz', 13.4130, 52.5219, 90), ('Potsdamer and Leipziger Platz', 13.3775, 52.5096, 95), ('Gendarmenmarkt', 13.3927, 52.5137, 85), ('Lustgarten', 13.3990, 52.5185, 95), ('Pariser Platz', 13.3785, 52.5162, 60), ('Belle-Alliance-Platz', 13.3915, 52.4980, 80)))],
'Wien': [('inner', 16.362, 48.2070, 3900, 3300, 0, None), ('old', 16.3715, 48.2090, 820, 640, 130, None), ('square', 16.3635, 48.2062, 130, 130, 0, 'Heldenplatz'), ('square', 16.3725, 48.2085, 38, 38, 0, 'Stephansplatz')],
'Praha': [('inner', 14.434, 50.0800, 2100, 1500, 135, None), ('old', 14.421, 50.0870, 820, 620, 90, None), ('old', 14.404, 50.0880, 420, 350, 0, None), ('square', 14.4212, 50.0873, 56, 56, 0, 'Old Town square')],
'Budapest': [('inner', 19.066, 47.5010, 2900, 1900, 0, None), ('old', 19.033, 47.5015, 700, 250, 325, None)],
'Königsberg': [('inner', 20.505, 54.7110, 1900, 1400, 90, None), ('old', 20.511, 54.7080, 850, 560, 90, None)], 'Stettin': [('inner', 14.548, 53.4300, 1400, 950, 0, None), ('old', 14.5605, 53.4255, 480, 300, 20, None)],
'Breslau': [('inner', 17.035, 51.1050, 2300, 1700, 90, None), ('old', 17.033, 51.1105, 760, 520, 90, None), ('square', 17.0316, 51.1100, 95, 95, 0, 'Ring')],
'Hamburg': [('inner', 9.995, 53.5540, 2700, 1700, 90, None), ('old', 9.982, 53.5475, 700, 420, 90, None)], 'München': [('inner', 11.573, 48.1400, 2300, 1900, 0, None), ('old', 11.5755, 48.1373, 650, 560, 0, None), ('square', 11.5755, 48.1372, 42, 42, 0, 'Marienplatz')],
'Leipzig': [('inner', 12.375, 51.3370, 2100, 1700, 0, None), ('old', 12.3745, 51.3405, 460, 380, 0, None)], 'Dresden': [('inner', 13.742, 51.0470, 2200, 1500, 90, None), ('old', 13.7385, 51.0505, 620, 480, 90, None), ('inner', 13.747, 51.0630, 900, 650, 0, None)],
'Köln': [('inner', 6.950, 50.9380, 2300, 1300, 0, None), ('old', 6.957, 50.9375, 1100, 650, 0, None)], 'Frankfurt am Main': [('inner', 8.680, 50.1150, 2000, 1400, 90, None), ('old', 8.683, 50.1120, 850, 420, 90, None)],
'Paris': [('inner', 2.342, 48.8620, 5200, 4200, 100, None), *(('square', x, y, r, r, 0, n) for n, x, y, r in (('Place de la Concorde', 2.3212, 48.8656, 140), ('Etoile', 2.2950, 48.8738, 120), ('Place Vendome', 2.3295, 48.8675, 65), ('Place de la Republique', 2.3636, 48.8675, 85), ('Place de la Bastille', 2.3692, 48.8532, 90)))],
'Amsterdam': [('inner', 4.893, 52.3670, 2700, 2200, 90, None), ('old', 4.895, 52.3710, 1250, 950, 0, None)], 'Rotterdam': [('inner', 4.478, 51.9200, 2300, 1300, 90, None), ('old', 4.488, 51.9215, 900, 480, 90, None)],
'Bruxelles': [('inner', 4.355, 50.8450, 2500, 2100, 0, None), ('old', 4.352, 50.8465, 800, 620, 0, None)], 'Antwerpen': [('inner', 4.412, 51.2150, 2100, 1500, 0, None), ('old', 4.402, 51.2195, 750, 450, 0, None)],
'København': [('inner', 12.565, 55.6790, 2700, 2000, 45, None), ('old', 12.577, 55.6800, 900, 640, 60, None)], 'Oslo': [('inner', 10.745, 59.9150, 1500, 1000, 90, None)],
'Riga': [('inner', 24.119, 56.9540, 1450, 1050, 45, None), ('old', 24.107, 56.9490, 450, 330, 135, None)], 'Kaunas': [('inner', 23.913, 54.8980, 900, 360, 95, None), ('old', 23.888, 54.8970, 430, 280, 95, None)],
'London': [('rows', -0.110, 51.5130, 11000, 8500, 90, None), ('inner', -0.125, 51.5130, 4300, 2300, 85, None), ('inner', -0.090, 51.5140, 1500, 900, 85, None)], 'Milano': [('inner', 9.190, 45.4650, 2500, 2300, 0, None)], 'Roma': [('inner', 12.487, 41.8990, 3000, 2400, 0, None), ('old', 12.474, 41.8980, 1100, 850, 0, None)],
'Beograd': [('inner', 20.463, 44.8140, 1500, 950, 135, None)], 'București': [('inner', 26.099, 44.4360, 1900, 1500, 0, None)], 'Moskva': [('inner', 37.617, 55.7550, 2900, 2600, 0, None)], 'Leningrad': [('inner', 30.335, 59.9330, 3700, 2900, 0, None)], 'Kyiv': [('inner', 30.516, 50.4490, 1700, 1000, 0, None)],
}
STEMS = {'Polish': 'Warszawa Łódź Kraków Lwów Wilno Lublin Częstochowa Gdynia Kaunas Beograd București', 'Prussian': 'Poznań Danzig Toruń Bydgoszcz Königsberg Stettin', 'Silesian': 'Katowice', 'German': 'Berlin Wien Praha Budapest Breslau Hamburg München Leipzig Dresden Köln Frankfurt_am_Main',
         'French': 'Paris Bruxelles', 'Mediterranean': 'Milano Roma', 'Russian': 'Moskva Leningrad Kyiv', 'British': 'London', 'Dutch': 'Amsterdam Rotterdam Antwerpen', 'Nordic': 'København Oslo Riga'}
STEM = {c.replace('_', ' '): k for k, v in STEMS.items() for c in v.split()}
def turn(lon, lat, az): return round((90 - az + (lon - 20) * math.sin(math.radians(lat))) % 180, 1)          # the map's north leans away from true north to either side of 20 degrees east
rows = ['# How cities were built about 1939: ellipses in which the map builds as it was then. Written by tools/assets/build/cores_table.py; all of it is ours, from general knowledge, measured from no plan. Later rows win over earlier ones.',
        '# old: narrow streets and gabled houses; inner: closed blocks of four to six storeys; rows: houses in rows; works; villas; square: kept free and paved, half_length its radius. bearing, grid: degrees counter-clockwise from the map\'s x axis; grid empty: as the streets lie. stem: whose houses stand there, Lot_STEM_1 ..., whatever the region has.',
        'kind\tcity\tlon\tlat\thalf_length\thalf_width\tbearing\tgrid\tpeople\tsource\tstem']
for city, L in C.items():
    for kind, lon, lat, a, b, az, grid in L: rows.append('\t'.join(str(x) for x in (kind, city, lon, lat, a, b, turn(lon, lat, az), '' if grid is None or kind == 'square' else turn(lon, lat, grid), '', f'{K}: {grid}' if kind == 'square' else K, {'Polish': 'Old', 'Prussian': 'Hanse'}.get(STEM[city], 'Hanse' if city in ('Breslau', 'Hamburg', 'Köln', 'Riga', 'Leipzig') else STEM[city]) if kind == 'old' else STEM[city])))
open(OUT, 'w').write('\n'.join(rows) + '\n'); print(len(rows) - 3, 'rows')
