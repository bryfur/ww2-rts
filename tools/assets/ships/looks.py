"""Writes data/units/ship_looks.tsv: which model stands for which class of data/oob/ships.tsv and submarines.tsv, with the measures of the model. python3 tools/assets/ships/looks.py
It stops when a class has no model, or a model of the list is named nowhere (merchant types are named in their own rows)."""
import os, re, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.join(H, '..', '..', '..')
SIZE = {}
for l in open(H + '/list'):
    f, n, *more = l.split(); t = open(f'{H}/{f}').read()
    if f in ('shipwreck.py', 'naval_air.py', 'deckload.py') or n.startswith('Buoy') or n == 'SeaMine': continue
    if n.startswith('Barge'): SIZE[n] = (62.0, 8.2, 1.9); continue
    m = re.search(r'^    ' + n + r'=dict\((?:transom=True, )?L=([\d.]+), B=([\d.]+), T=([\d.]+)', t, re.M) or re.search(r"(?:Ship|Sub|flotilla|destroyer|merchant)\('" + n + r"', ([\d.]+), ([\d.]+), ([\d.]+)", t)
    if n == 'SchleswigHolstein': SIZE[n] = (127.6, 22.2, 8.25); continue
    SIZE[n] = tuple(float(q) for q in m.groups())
# (nation or *, class) -> model; '=' before the name: made for that class; '~': the nearest there is
SHIPS = {'Germany': {'Admiral Hipper': '=Hipper', 'Bismarck': '=Bismarck', 'Braunschweig': '~SchleswigHolstein', 'Deutschland': '=Deutschland', 'Gazelle': '~Emden', 'Graf Zeppelin': '~ArkRoyal', 'Holland': '~NielsJuel', 'Jade': '~Illustrious', 'Königsberg': '=Konigsberg', 'Leipzig': '=Leipzig', 'Scharnhorst': '=Scharnhorst',
        'Type 1934': '=Z1934', 'Type 1934A': '=Z1934', 'Type 1936': '=Z1936', 'Type 1936A ("Narvik")': '~Z1936', 'Type 1936B': '~Z1936', 'Type 1936C': '~Z1936', 'Type 1942': '~Z1936', 'Wittelsbach': '~SchleswigHolstein', 'Ålesund': '~Sleipner'},
    'United Kingdom': {**{c: '=ClassAI' for c in 'ABCDEFGHI'}, 'Havant': '~ClassAI', 'O': '~ClassJKN', 'P': '~ClassJKN', 'J': '=ClassJKN', 'K': '=ClassJKN', 'N': '=ClassJKN', 'L': '~ClassJKN', 'M': '~ClassJKN', 'Tribal': '=Tribal', 'Abdiel': '~Tribal', 'Town': '~ClassVW', 'River': '~ClassAI', 'V (Admiralty leader)': '=ClassVW', 'V (Admiralty)': '=ClassVW',
        'V (Thornycroft)': '=ClassVW', 'W (Admiralty)': '=ClassVW', 'W (Thornycroft)': '=ClassVW', 'S (Admiralty)': '~ClassVW', 'R (Admiralty)': '~ClassVW', 'Admiralty type': '~ClassVW', 'Thornycroft type': '~ClassVW', 'prototype': '~ClassAI', 'Admiral': '=Hood', 'Almirante Latorre': '~Courageous', 'Arethusa': '=Arethusa', 'Dido': '=Dido', 'Birmingham': '~Danae',
        'C (Caledon)': '~Ceres', 'C (Carlisle)': '~Ceres', 'C (Caroline)': '~Ceres', 'C (Ceres)': '=Ceres', 'Danae': '=Danae', 'Emerald': '~Danae', 'Hawkins': '=Hawkins', 'County (Kent)': '=County', 'County (London)': '=County', 'County (Norfolk)': '=County', 'York': '=York', 'Courageous': '=Courageous', 'Crown Colony (Fiji)': '=Fiji', 'Town (Edinburgh)': '=Town',
        'Town (Gloucester)': '=Town', 'Town (Southampton)': '=Town', 'Illustrious': '=Illustrious', 'Iron Duke': '~Revenge', 'King George V': '=KingGeorgeV', 'Leander': '=Leander', 'Leander (Amphion)': '=Leander', 'Long Island': '~Illustrious', 'Nelson': '=Nelson', 'Pegasus': '~Passenger', 'Queen Elizabeth': '=Warspite', 'Renown': '=Renown', 'Revenge': '=Revenge',
        'ex-SS Conte Rosso': '~Courageous', 'ex-SS Hannover': '~Illustrious'},
    'France': {'Aigle': '~Guepard', 'Bourrasque': '=Bourrasque', "L'Adroit": '=Bourrasque', 'Bretagne': '=Bretagne', 'Chacal': '=Chacal', 'Courbet': '=Courbet', 'Danton': '~Courbet', 'Duguay-Trouin': '=DuguayTrouin', 'Dunkerque': '=Dunkerque', 'Duquesne': '~Suffren', 'Guépard': '=Guepard', 'La Galissonniere': '=Galissonniere', 'La Galissonnière': '=Galissonniere',
        'Le Fantasque': '=Fantasque', 'Le Hardi': '~Soldati', 'Mogador': '~Fantasque', 'Normandie': '~Courageous', 'Richelieu': '=Richelieu', 'Suffren': '=Suffren', 'Vauquelin': '~Guepard'},
    'Poland': {'Grom': '=Grom', 'Wicher': '=Wicher', 'N': '~ClassJKN'}, 'Denmark': {'Hekla': '~Danae', 'Herluf Trolle': '=PederSkram'}, 'Finland': {'Väinämöinen': '=Vainamoinen'}, 'Norway': {'Draug': '=Draug', 'Eidsvold': '=Eidsvold', 'Sleipner': '=Sleipner', 'Tordenskjold': '=Tordenskjold', 'Town': '~ClassVW'},
    'Soviet Union': {'Admiral Hipper': '~Hipper', 'Admiral Nakhimov': '=KrasnyKrym', 'Bogatyr': '~KrasnyKrym', 'Svetlana': '=KrasnyKrym', 'Pallada': '~KrasnyKrym', 'Gangut': '=Gangut', 'Gnevny': '=Gnevny', 'Storozhevoy': '~Gnevny', 'prototype': '~Gnevny', 'Kirov (Project 26)': '=Kirov', 'Kirov (Project 26bis)': '=Kirov', 'Leningrad': '=Leningrad', 'Tashkent': '~Leningrad', 'Sovetsky Soyuz': '~Littorio',
        **{c: '~Novik' for c in ('Derzky', 'Fidonisy', 'Izyaslav', 'Kazarskii', 'Novik')}, 'Orfey': '=Novik'},
    'Italy': {'Andrea Doria': '~Cavour', 'Conte di Cavour': '=Cavour', 'Littorio': '=Littorio', 'Zara': '=Zara', 'Trento': '=Trento', 'San Giorgio': '~Gangut', 'Capitani Romani': '~Navigatori', "Comandanti Medaglie d'Oro": '~Soldati', 'Condottieri (Alberto di Giussano)': '~Condottieri', 'Condottieri (Cadorna)': '~Condottieri', "Condottieri (Duca d'Aosta)": '~Condottieri',
        'Condottieri (Duca degli Abruzzi)': '~Condottieri', 'Condottieri (Montecuccoli)': '=Condottieri', 'Magdeburg': '~Danae', 'Pillau': '~Danae', 'Soldati': '=Soldati', 'Oriani': '=Soldati', 'Maestrale': '=Soldati', 'Dardo': '~Soldati', 'Folgore': '~Soldati', 'Navigatori': '=Navigatori', 'Turbine': '=Turbine', 'Sauro': '=Turbine', 'Sella': '~Turbine', 'Leone': '~Navigatori', 'Mirabello': '~Turbine',
        'ex-': '~Danae', 'ex-Città di Messina': '~Passenger'},
    'Netherlands': {'Admiralen': '~ClassAI', 'Gerard Callenburgh': '~ClassAI', 'Java': '=Java', 'Koningin Regentes': '~NielsJuel', 'Tromp': '=Tromp'}, 'Greece': {'Aetos': '~Novik', 'Chao Ho': '~Danae', 'G': '~ClassAI', 'Kountouriotis': '~Soldati', 'Mississippi': '~Bretagne', 'Niki': '~BoatT24', 'Pisa': '~Gangut', 'Thyella': '~Draug'},
    'Romania': {'Bistrița': '~BoatT24', 'Regele Ferdinand': '~ClassVW', 'Vifor': '~Navigatori'}, 'Spain': {'Alessandro Poerio': '~Turbine', 'Almirante Cervera': '~DuguayTrouin', 'Alsedo': '~ClassVW', 'Blas de Lezo': '~Danae', 'Canarias': '~County', 'Churruca': '~ClassVW', 'Vifor': '~Navigatori'}, 'Portugal': {'Douro': '~ClassAI', 'Guadiana': '~Draug'},
    'Sweden': {'Göteborg': '=Goteborg', 'Klas': '~Goteborg', 'Ehrensköld': '~Goteborg', 'Hugin': '~Draug', 'Wrangel': '~Draug', 'Oscar II': '~Eidsvold', 'Äran': '~Eidsvold', 'Sverige': '=Sverige', 'Psilander': '~Turbine', 'Romulus': '~Sleipner'},
    'Turkey': {'Adatepe': '~ClassAI', 'Tinaztepe': '~Soldati', 'Demirhisar': '~ClassAI', 'Brandenburg': '~SchleswigHolstein', 'Moltke': '~Courbet', 'Peyk-i Şevket': '~Draug'}, 'Yugoslavia': {'Beograd': '~Bourrasque', 'Gazelle': '~Emden'}}
# ships without a class, or whose own model differs from that of their class
NAMES = {'Emden': '=Emden', 'Krasny Kavkaz': '=KrasnyKavkaz', 'De Ruyter': '=DeRuyter', 'Admiral Graf Spee': '=GrafSpee', 'Admiral Scheer': '=GrafSpee', 'Schleswig-Holstein': '=SchleswigHolstein', 'Schlesien': '=SchleswigHolstein', 'Barham': '=Barham', 'Malaya': '=Barham', 'Ark Royal': '=ArkRoyal', 'Hermes': '~Courageous', 'Albatross': '~Passenger', 'Adventure': '~Danae', 'Commandant Teste': '~Passenger', 'Algérie': '=Algerie', 'Émile Bertin': '~Galissonniere',
    'Pluton': '~DuguayTrouin', "Jeanne d'Arc": '~DuguayTrouin', 'Bolzano': '~Trento', 'Bałtyk': '=Baltyk', 'Niels Juel': '=NielsJuel', 'Jacob van Heemskerck': '~NielsJuel', 'Soerabaja': '~NielsJuel', 'Regele Carol I': '~Passenger', 'Navarra': '~Danae', 'Dristigheten': '~Eidsvold', 'Clas Fleming': '~Danae', 'Fylgia': '~Danae', 'Gotland': '~Arethusa', 'Wale': '~Draug',
    'Mecidiye': '~Danae', 'Hamidiye': '~Danae', 'Dubrovnik': '~Leningrad'}
SUBS = {'Germany': {**{f'Type II{c}': '=BoatUII' for c in 'ABCD'}, **{f'Type VII{c}': '=BoatUVII' for c in 'ABC'}, 'Type VIID': '~BoatUVII', **{f'Type IX{c}': '=BoatUIX' for c in 'ABC'}, 'Type IA': '~BoatUIX', 'Type XB': '~BoatUIX', 'Type XIV': '~BoatUIX', '*': '~Adua'}, 'United Kingdom': {'T': '=TBoatRN', 'S (First Group)': '=SBoatRN', 'S (Second Group)': '=SBoatRN', 'U': '~SBoatRN', 'H': '~SBoatRN', 'R': '~SBoatRN', 'S (Holland design)': '~SBoatRN', 'S (Navy design)': '~SBoatRN',
        'Type VIIC': '~BoatUVII', 'Oruç Reis': '~SBoatRN', '*': '~TBoatRN'}, 'France': {'Redoutable': '=Redoutable', 'Requin': '~Redoutable', 'Saphir': '~Wilk', '*': '~SBoatRN'}, 'Poland': {'Orzeł': '=Orzel', 'Wilk': '=Wilk', '*': '~SBoatRN'}, 'Soviet Union': {'Shchuka': '=Shchuka', 'Malyutka': '=Malyutka', 'Srednyaya (IX series)': '=Stalinets', 'Srednyaya (IX-bis series)': '=Stalinets', 'U': '~SBoatRN', '*': '~Stalinets'},
    'Italy': {'Adua': '=Adua', 'Perla': '=Adua', 'Sirena': '=Adua', 'Argonauta': '=Adua', 'Acciaio': '=Adua', 'CB': '~Malyutka', 'H': '~SBoatRN', '*': '~Adua'}, 'Netherlands': {'*': '~Orzel'}, 'Norway': {'*': '~SBoatRN'}, 'Finland': {'Vetehinen': '~BoatUVII', '*': '~BoatUII'}, 'Estonia': {'*': '~SBoatRN'}, 'Latvia': {'*': '~SBoatRN'}, 'Sweden': {'*': '~SBoatRN'}, 'Denmark': {'*': '~SBoatRN'}, 'Greece': {'*': '~Wilk'},
    'Portugal': {'*': '~SBoatRN'}, 'Romania': {'*': '~BoatUVII'}, 'Spain': {'*': '~Adua'}, 'Turkey': {'*': '~TBoatRN'}, 'Yugoslavia': {'*': '~SBoatRN'}}
OTHER = [('minesweeper M35', 'BoatM35'), ('S-boat', 'BoatS'), ('R-boat', 'BoatR'), ('torpedo boat 1923', 'BoatT23'), ('torpedo boat 1924', 'BoatT24'), ('torpedo boat 1935', 'BoatT35'), ('minelayer Gryf', 'Gryf'), ('gunboat General Haller', 'Haller'), ('minesweeper Jaskółka', 'Jaskolka'), ('river monitor', 'MonitorPL'), ('supply tanker Altmark', 'Uckermark'), ('aviso Grille', 'Grille'), ('escort F1', 'BoatF'), ('gunnery training ship Bremse', 'Bremse'), ('minesweeper M1915', 'BoatM15'), ('gunnery training ship Mazur', 'Mazur'), ('river patrol boat Nieuchwytny', 'Nieuchwytny'), ('river cutter KU', 'CutterKU'), ('landing barge', 'Prahm'), ('galeas', 'Galeas'), ('fishing smack', 'Smack'), ('tjalk', 'Tjalk'), ('Thames barge', 'ThamesBarge'), ('caique', 'Caique'),
    ('barge with coal', 'BargeCoal'), ('barge with timber', 'BargeTimber'), ('barge with grain', 'BargeGrain'), ('tank barge', 'TankBarge'), ('log raft', 'LogRaft'), ('lightship', 'Lightship'), ('escort trawler', 'VBoot'),
    ('tramp', 'Tramp'), ('coaster', 'Coaster'), ('collier', 'Collier'), ('tanker', 'Tanker'), ('ore ship', 'OreShip'), ('liner', 'Liner'), ('passenger steamer', 'Passenger'), ('train ferry', 'Ferry'), ('trawler', 'Trawler'), ('fishing boat', 'FishingBoat'), ('tug', 'Tug'), ('Rhine barge', 'RhineBarge'), ('Danube barge', 'DanubeBarge'), ('paddle tug', 'PaddleTug'), ('lighter', 'Lighter')]


def table(f): t = [l.rstrip('\n').split('\t') for l in open(f'{R}/data/oob/{f}.tsv') if l.strip() and l[0] != '#']; return [dict(zip(t[0], r)) for r in t[1:]]


rows, used, bad = [], set(), []
def row(tab, nation, cls, name, m):
    if m[1:] not in SIZE: bad.append(f'no model {m}'); return
    used.add(m[1:]); rows.append((tab, nation, cls, name, m[1:], *('%g' % v for v in SIZE[m[1:]]), 'own' if m[0] == '=' else 'near'))
for f, T in (('ships', SHIPS), ('submarines', SUBS)):
    done = set()
    for r in table(f):
        n, c = r['nation'], r['class']; k = T.get(n, {})
        if f == 'ships' and r['name'] in NAMES and (not c or r['name'] in ('Admiral Graf Spee', 'Admiral Scheer', 'Schleswig-Holstein', 'Schlesien', 'Barham', 'Malaya', 'Krasny Kavkaz')): row(f, n, c, r['name'], NAMES[r['name']]); continue
        if (n, c) in done: continue
        done.add((n, c)); m = k.get(c) or k.get('*')
        if m: row(f, n, c, '', m)
        else: bad.append(f'{f}: {n} {c!r} {r["name"]}')
for c, m in OTHER: row('types', '', c, '', '=' + m)
rest = set(SIZE) - used
if bad or rest: print(*bad, sep='\n'); sys.exit(f'without a model: {len(bad)}; models named nowhere: {sorted(rest)}')
with open(f'{R}/data/units/ship_looks.tsv', 'w') as o:
    o.write('table\tnation\tclass\tname\tmodel\tlength\tbeam\tdraught\tfit\n# Which ship model (tools/assets/ships, out/assets/ships/NAME) is shown for which class of data/oob/ships.tsv and submarines.tsv. Written by tools/assets/ships/looks.py: change it there.\n'
            '# A row with a name is for that ship alone and goes before the row of its class; table "types" has the vessels that no list names yet. length, beam, draught: metres, of the model. fit: own = made for this class, near = the nearest there is.\n')
    for r in sorted(set(rows), key=lambda r: (r[0], r[1], r[2], r[3])): o.write('\t'.join(r) + '\n')
print(len(set(rows)), 'rows,', sum(r[-1] == 'near' for r in set(rows)), 'near')
