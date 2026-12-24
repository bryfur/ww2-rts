#!/usr/bin/env python3
"""Writes data/arsenal/yards.tsv and laid.tsv: the slips of the six navies, and which ship was laid down on which, when. Days and builders out of Wikidata (CC0), the answer to laid.sparql saved as CSV:
     curl -A "ship-table/1.0" -H "Accept: text/csv" --data-urlencode query@tools/arsenal/laid.sparql https://query.wikidata.org/sparql -o laid.csv
     tools/arsenal/laid.py laid.csv
Where Wikidata has no day it is reckoned back from the day she was commissioned, and says so. Slips are from memory of the yards' articles, and never fewer than history needed at a time."""
import collections, csv, datetime, os, re, sys, unicodedata
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
NAVY = {'Kriegsmarine': 'Germany', 'Reichsmarine': 'Germany', 'Royal Navy': 'United Kingdom', 'French Navy': 'France', 'Soviet Navy': 'Soviet Union', 'Royal Italian Navy': 'Italy', 'Italian Navy': 'Italy', 'Spanish Navy': 'Spain'}
SIX = ['Germany', 'France', 'United Kingdom', 'Soviet Union', 'Italy', 'Spain']
# id, nation, name, town, slips: great (over 200 m), middle (over 125 m), small; the article to look it up in
YARDS = """bv|Germany|Blohm & Voss|Hamburg|2|1|8|Blohm+Voss
kmw|Germany|Navy Yard|Wilhelmshaven|1|1|4|Kriegsmarinewerft Wilhelmshaven
dwk|Germany|Deutsche Werke|Kiel|1|2|5|Deutsche Werke
gw|Germany|Germania|Kiel|1|1|8|Friedrich Krupp Germaniawerft
weser|Germany|AG Weser|Bremen|1|2|8|AG Weser
vulkan|Germany|Bremer Vulkan|Bremen-Vegesack|0|1|4|Bremer Vulkan
howald|Germany|Howaldt|Kiel|0|1|3|Howaldtswerke-Deutsche Werft
dw|Germany|Deutsche Werft|Hamburg|0|1|4|Deutsche Werft
flender|Germany|Flender|Lübeck|0|0|3|Flender Werke
schichau|Germany|Schichau|Elbing and Danzig|0|1|6|Schichau-Werke
danzig|Germany|Danziger Werft|Danzig|0|0|3|Gdańsk Shipyard
stuelcken|Germany|Stülcken|Hamburg|0|0|3|H. C. Stülcken Sohn
emden|Germany|Nordseewerke|Emden|0|0|3|Nordseewerke
flensburg|Germany|Flensburger|Flensburg|0|0|3|Flensburger Schiffbau-Gesellschaft
brown|United Kingdom|John Brown|Clydebank|2|1|4|John Brown & Company
walker|United Kingdom|Vickers-Armstrongs, Walker|Newcastle|2|1|5|Vickers-Armstrongs
barrow|United Kingdom|Vickers-Armstrongs|Barrow-in-Furness|1|2|8|Vickers-Armstrongs
laird|United Kingdom|Cammell Laird|Birkenhead|2|1|6|Cammell Laird
fairfield|United Kingdom|Fairfield|Govan|1|1|5|Fairfield Shipbuilding and Engineering Company
harland|United Kingdom|Harland & Wolff|Belfast|2|2|6|Harland and Wolff
swan|United Kingdom|Swan Hunter|Wallsend|1|1|5|Swan Hunter
hawthorn|United Kingdom|Hawthorn Leslie|Hebburn|0|1|5|R. & W. Hawthorn, Leslie and Company
scotts|United Kingdom|Scotts|Greenock|0|1|5|Scotts Shipbuilding and Engineering Company
stephen|United Kingdom|Alexander Stephen|Linthouse|0|1|4|Alexander Stephen and Sons
thorny|United Kingdom|Thornycroft|Southampton|0|0|4|John I. Thornycroft & Company
white|United Kingdom|J. Samuel White|Cowes|0|0|4|J. Samuel White
yarrow|United Kingdom|Yarrow|Scotstoun|0|0|5|Yarrow Shipbuilders
denny|United Kingdom|Denny|Dumbarton|0|0|4|William Denny and Brothers
smiths|United Kingdom|Smith's Dock|South Bank|0|0|6|Smiths Dock Company
chatham|United Kingdom|Chatham Dockyard|Chatham|0|1|3|Chatham Dockyard
devonport|United Kingdom|Devonport Dockyard|Plymouth|0|1|2|HMNB Devonport
portsmouth|United Kingdom|Portsmouth Dockyard|Portsmouth|0|1|1|HMNB Portsmouth
brest|France|Naval Dockyard|Brest|1|1|2|Brest Arsenal
nazaire|France|Penhoët and Loire|Saint-Nazaire|2|1|5|Chantiers de l'Atlantique
lorient|France|Naval Dockyard|Lorient|0|2|3|Arsenal de Lorient
cherbourg|France|Naval Dockyard|Cherbourg|0|0|4|Arsenal de Cherbourg
seyne|France|Forges et Chantiers de la Méditerranée|La Seyne|0|1|4|Société Nouvelle des Forges et Chantiers de la Méditerranée
gironde|France|Forges et Chantiers de la Gironde|Bordeaux|0|1|2|Forges et Chantiers de la Gironde
nantes|France|Bretagne and Dubigeon|Nantes|0|0|5|Ateliers et Chantiers de Bretagne
normand|France|Augustin Normand|Le Havre|0|0|3|Chantiers et Ateliers Augustin Normand
sestri|Italy|Ansaldo|Genoa|2|1|4|Gio. Ansaldo & C.
trieste|Italy|Cantieri Riuniti dell'Adriatico|Trieste|1|1|2|Cantieri Riuniti dell'Adriatico
monfalcone|Italy|Cantieri Riuniti dell'Adriatico|Monfalcone|0|1|8|Cantieri Riuniti dell'Adriatico
livorno|Italy|Odero-Terni-Orlando|Livorno|0|1|4|Cantiere navale fratelli Orlando
muggiano|Italy|Odero-Terni-Orlando|La Spezia|0|0|6|OTO Melara
riva|Italy|Cantieri del Tirreno|Riva Trigoso|0|1|4|Cantieri navali del Tirreno e Riuniti
ancona|Italy|Cantieri Navali Riuniti|Ancona and Palermo|0|1|2|Cantiere navale di Ancona
taranto|Italy|Tosi|Taranto|0|0|4|Franco Tosi Meccanica
fiume|Italy|Quarnaro|Fiume|0|0|3|3. Maj
baltic|Soviet Union|Baltic Works|Leningrad|1|1|6|Baltic Shipyard
marti|Soviet Union|Marti Yard|Leningrad|1|1|4|Admiralty Shipyard
zhdanov|Soviet Union|Zhdanov Yard|Leningrad|0|0|8|Severnaya Verf
nikolayev|Soviet Union|Marti Yard|Nikolayev|1|2|6|Black Sea Shipyard
communards|Soviet Union|61 Communards|Nikolayev|0|1|6|Mykolaiv Shipyard
severodvinsk|Soviet Union|Yard 402|Molotovsk|2|0|2|Sevmash
sormovo|Soviet Union|Krasnoye Sormovo|Gorky|0|0|8|Krasnoye Sormovo Factory No. 112
fareast|Soviet Union|Yards of the Far East|Vladivostok and Komsomolsk|0|1|6|Amur Shipbuilding Plant
ferrol|Spain|Naval Dockyard|Ferrol|1|1|2|Navantia
cartagena|Spain|Naval Dockyard|Cartagena|0|0|5|Navantia"""
PLACE = {'Hamburg': (9.96, 53.54), 'Wilhelmshaven': (8.13, 53.52), 'Kiel': (10.16, 54.32), 'Bremen': (8.76, 53.12), 'Bremen-Vegesack': (8.62, 53.17), 'Lübeck': (10.70, 53.89), 'Elbing and Danzig': (19.38, 54.17), 'Danzig': (18.65, 54.37), 'Emden': (7.19, 53.35), 'Flensburg': (9.43, 54.80),
    'Clydebank': (-4.40, 55.90), 'Newcastle': (-1.53, 54.97), 'Barrow-in-Furness': (-3.23, 54.11), 'Birkenhead': (-3.01, 53.38), 'Govan': (-4.31, 55.87), 'Belfast': (-5.91, 54.61), 'Wallsend': (-1.53, 54.99), 'Hebburn': (-1.52, 54.98), 'Greenock': (-4.74, 55.94), 'Linthouse': (-4.33, 55.87),
    'Southampton': (-1.38, 50.89), 'Cowes': (-1.29, 50.76), 'Scotstoun': (-4.35, 55.88), 'Dumbarton': (-4.57, 55.94), 'South Bank': (-1.17, 54.59), 'Chatham': (0.53, 51.40), 'Plymouth': (-4.18, 50.38), 'Portsmouth': (-1.11, 50.80), 'Brest': (-4.50, 48.38), 'Saint-Nazaire': (-2.20, 47.28),
    'Lorient': (-3.35, 47.74), 'Cherbourg': (-1.63, 49.64), 'La Seyne': (5.88, 43.10), 'Bordeaux': (-0.55, 44.86), 'Nantes': (-1.57, 47.21), 'Le Havre': (0.12, 49.49), 'Genoa': (8.85, 44.42), 'Trieste': (13.76, 45.62), 'Monfalcone': (13.53, 45.79), 'Livorno': (10.30, 43.55), 'La Spezia': (9.85, 44.09),
    'Riva Trigoso': (9.42, 44.26), 'Ancona and Palermo': (13.50, 43.62), 'Taranto': (17.22, 40.48), 'Fiume': (14.42, 45.33), 'Leningrad': (30.25, 59.93), 'Nikolayev': (31.99, 46.95), 'Molotovsk': (39.82, 64.57), 'Gorky': (43.88, 56.36), 'Vladivostok and Komsomolsk': (131.9, 43.1), 'Ferrol': (-8.23, 43.48), 'Cartagena': (-0.98, 37.60)}
ALIAS = {'Blohm+Voss': 'bv', 'Friedrich Krupp Germaniawerft': 'gw', 'AG Weser': 'weser', 'Deutsche Werke': 'dwk', 'Deutsche Schiff- und Maschinenbau': 'weser', 'Bremer Vulkan': 'vulkan', 'Howaldtswerke-Deutsche Werft': 'howald', 'Deutsche Werft': 'dw', 'Flender Werke': 'flender',
    'Schichau-Werke': 'schichau', 'Kriegsmarinewerft Wilhelmshaven': 'kmw', 'Danziger Werft': 'danzig', 'Nordseewerke': 'emden', 'H. C. Stülcken Sohn': 'stuelcken', 'Flensburger Schiffbau-Gesellschaft': 'flensburg', 'Cammell Laird': 'laird', 'Fairfield Shipbuilding and Engineering Company': 'fairfield',
    'Scotts Shipbuilding and Engineering Company': 'scotts', 'R. & W. Hawthorn, Leslie and Company': 'hawthorn', 'John I. Thornycroft & Company': 'thorny', 'John Brown & Company': 'brown', 'Swan Hunter': 'swan', 'Alexander Stephen and Sons': 'stephen', 'Chatham Dockyard': 'chatham', 'J. Samuel White': 'white',
    'Yarrow Shipbuilders Limited': 'yarrow', 'William Denny and Brothers': 'denny', 'Harland and Wolff': 'harland', 'HMNB Devonport': 'devonport', "His Majesty's Naval Base, Portsmouth": 'portsmouth', 'Vickers Shipbuilding and Engineering': 'barrow', 'Ateliers et Chantiers de la Loire': 'nazaire', 'Naval Group': 'cherbourg',
    'Brest Arsenal': 'brest', "Chantiers de l'Atlantique": 'nazaire', 'Forges et Chantiers de la Gironde': 'gironde', 'Société Nouvelle des Forges et Chantiers de la Méditerranée': 'seyne', 'Ateliers et Chantiers de Bretagne': 'nantes', 'Chantiers et Ateliers Augustin Normand': 'normand', 'Severnaya Verf': 'zhdanov',
    'Baltic Shipyard': 'baltic', 'Black Sea Shipyard': 'nikolayev', 'Mykolayiv Shipyard': 'communards', 'OTO Melara': 'muggiano', "Cantieri Riuniti dell'Adriatico": 'monfalcone', 'Odero-Terni-Orlando': 'livorno', 'Cantieri Navali del Tirreno Riuniti': 'riva', 'Cantieri navali Tosi di Taranto': 'taranto',
    'Franco Tosi Meccanica': 'taranto', 'Ansaldo': 'sestri'}
BARROW = {'Illustrious', 'Indomitable', 'Nigeria', 'Jamaica'}
# Ships that lay on a slip, or were ordered for one, and are in no list of data/oob because they were not in commission by the end of 1941: they take their place there all the same. nation, name, kind, class, tons, laid, launched, commissioned, yard, article, confidence
MORE = """United Kingdom|Anson|battleship|King George V|39100|1937-07-20|1940-02-24|1942-06-22|swan|HMS Anson (79)|medium
United Kingdom|Howe|battleship|King George V|39100|1937-06-01|1940-04-09|1942-08-29|fairfield|HMS Howe (32)|medium
United Kingdom|Lion|battleship|Lion|41200|1939-07-04|||walker|Lion-class battleship (1938)|medium
United Kingdom|Temeraire|battleship|Lion|41200|1939-06-01|||laird|Lion-class battleship (1938)|medium
United Kingdom|Vanguard|battleship|Vanguard|45200|1941-10-02|1944-11-30|1946-05-12|brown|HMS Vanguard (23)|medium
United Kingdom|Implacable|aircraft carrier|Implacable|23800|1939-02-21|1942-12-10|1944-08-28|fairfield|HMS Implacable (R86)|medium
United Kingdom|Indefatigable|aircraft carrier|Implacable|23800|1939-11-03|1942-12-08|1944-05-03|brown|HMS Indefatigable (R10)|medium
United Kingdom|Jamaica|light cruiser|Crown Colony (Fiji)|8530|1939-04-28|1940-11-16|1942-06-29|barrow|HMS Jamaica (44)|medium
United Kingdom|Gambia|light cruiser|Crown Colony (Fiji)|8530|1939-07-24|1940-11-30|1942-02-21|swan|HMS Gambia (48)|medium
Germany|H|battleship|H|55500|1939-07-15|||bv|H-class battleship proposals|medium
Germany|J|battleship|H|55500|1939-09-01|||weser|H-class battleship proposals|medium
Germany|Lützow (sold)|heavy cruiser|Admiral Hipper|15910|1937-08-02|1939-07-01||weser|German cruiser Lützow (1939)|medium
Germany|Carrier B|aircraft carrier|Graf Zeppelin|23200|1938-08-01|||gw|German aircraft carrier Graf Zeppelin|low
France|Jean Bart|battleship|Richelieu|37850|1936-12-12|1940-03-06||nazaire|French battleship Jean Bart (1940)|medium
France|Clemenceau|battleship|Richelieu|37850|1939-01-17|||brest|French battleship Clemenceau (1939)|medium
France|Joffre|aircraft carrier|Joffre|18000|1938-11-26|||nazaire|French aircraft carrier Joffre|medium
France|De Grasse|light cruiser|De Grasse|8000|1939-08-28|||lorient|French cruiser De Grasse|medium
Italy|Roma|battleship|Littorio|40992|1938-09-18|1940-06-09|1942-06-14|trieste|Italian battleship Roma (1940)|medium
Soviet Union|Sovetskaya Belorussiya|battleship|Sovetsky Soyuz|65150|1939-12-21|||severodvinsk|Sovetsky Soyuz-class battleship|medium
Soviet Union|Kronshtadt|battleship|Kronshtadt|35240|1939-11-30|||marti|Kronshtadt-class battlecruiser|medium
Soviet Union|Sevastopol|battleship|Kronshtadt|35240|1939-11-05|||nikolayev|Kronshtadt-class battlecruiser|medium
Soviet Union|Chapayev|light cruiser|Chapayev|11130|1939-10-08|1941-04-28|1950-05-16|baltic|Chapayev-class cruiser|low
Soviet Union|Frunze|light cruiser|Chapayev|11130|1939-08-29|1940-12-30|1950-12-19|nikolayev|Chapayev-class cruiser|low"""
# Days that Wikidata does not have, from memory of the articles, to be checked. id-less: nation, name, laid, yard
KNOWN = """Soviet Union|Sovetsky Soyuz|1938-07-15|marti
Soviet Union|Sovetskaya Ukraina|1938-10-31|nikolayev
Soviet Union|Sovetskaya Rossiya|1940-07-22|severodvinsk
Soviet Union|Voroshilov|1935-10-15|nikolayev
Italy|Vittorio Veneto|1934-10-28|trieste
France|La Galissonnière|1931-12-15|brest
France|George Leygues|1933-09-21|nazaire
Italy|Luigi di Savoia Duca degli Abruzzi|1933-12-28|muggiano
Italy|Caio Mario|1939-09-28|livorno
Italy|Cornelio Silla|1939-10-12|sestri
Italy|Ottaviano Augusto|1939-09-23|ancona
Germany|Admiral Graf Spee|1932-10-01|kmw
Spain|Canarias|1928-08-15|ferrol"""
USUAL = {'battleship': (1400, .52), 'battlecruiser': (1300, .52), 'aircraft carrier': (1250, .50), 'heavy cruiser': (1080, .52), 'light cruiser': (900, .50), 'cruiser': (900, .5), 'minelaying cruiser': (640, .6), 'destroyer': (660, .48), 'submarine': (500, .60), 'seaplane carrier': (700, .5), 'escort carrier': (330, .4)}
NOT = {'escort carrier', 'seaplane carrier'}                    # merchantmen that were changed: they have no slip of their own

def norm(s):
    s = re.sub(r'^(HMS|German (battleship|cruiser|destroyer|submarine|torpedo boat|aircraft carrier)|French (battleship|cruiser|destroyer|submarine)|Soviet (cruiser|destroyer|battleship|submarine)|Italian (battleship|cruiser|destroyer|submarine)|USS) ', '', s)
    s = unicodedata.normalize('NFKD', re.sub(r'\(.*?\)', '', s)).encode('ascii', 'ignore').decode().lower()
    return re.sub(r'[^a-z0-9]', '', s)
def day(s):
    p = (s.split('-') + ['7', '1'])[:3] if s.count('-') == 0 else (s.split('-') + ['1'])[:3]
    return datetime.date(int(p[0]), int(p[1]), int(p[2]))
def rows(path):
    head = None
    for l in open(os.path.join(ROOT, 'data', 'oob', path), encoding='utf8'):
        l = l.rstrip('\n')
        if not l or l[0] == '#': continue
        c = l.split('\t')
        if head is None: head = c; continue
        yield dict(zip(head, c))
def size(kind, tons):
    return 0 if kind in ('battleship', 'battlecruiser', 'aircraft carrier') and tons > 15000 or tons > 14500 else 1 if 'cruiser' in kind or tons > 3800 else 2

def main():
    yards = [y.split('|') for y in YARDS.split('\n')]
    of = {y[0]: y for y in yards}
    wiki = collections.defaultdict(list)
    for r in csv.DictReader(open(sys.argv[1], encoding='utf8')): wiki[norm(r['shipLabel'])].append(r)
    known = {(a, b): (c, d) for a, b, c, d in (k.split('|') for k in KNOWN.split('\n'))}
    out, tally = [], collections.Counter()
    for f in ('ships.tsv', 'submarines.tsv'):
        for r in rows(f):
            n, kind, cm = r['nation'], 'submarine' if f == 'submarines.tsv' else r['kind'], r['commissioned']
            if n not in SIX or kind in NOT or (cm and cm < '1936-01-01') or (not cm and r.get('state') not in ('building', 'planned', 'later')): continue
            if r['id'].startswith(('uit', 'ger_u_uit')) or re.match(r'(UIT|ZN)', r['name']) or r['name'] in ('U-570', 'Thunderbolt', 'Petropavlovsk') or 'Town' in r.get('class', ''): continue            # taken over, not built for it
            tons = float(r.get('tons') or 700)
            c = [w for w in wiki[norm(r['name'])] if NAVY.get(w['navyLabel']) == n or not w['navyLabel'] or (cm and w['service'][:7] == cm[:7])]
            if cm: c = [w for w in c if '1931' <= w['laid'][:4] <= cm[:4] and w['laid'][:10] < cm]
            c.sort(key=lambda w: (w['builderLabel'] not in ALIAS and 'Vickers' not in w['builderLabel'], w['builderLabel'], w['laid']))
            laid = yard = ''
            source, sure = 'wikidata', 'medium'
            launched = r.get('launched', '')
            if c:
                w = c[0]
                laid, yard = w['laid'][:10], ALIAS.get(w['builderLabel'], '')
                if w['builderLabel'] == 'Vickers-Armstrongs': yard = 'barrow' if kind == 'submarine' or r['name'] in BARROW else 'walker'
                if not launched: launched = w['launch'][:10]
            if (n, r['name']) in known: (laid, yard), source, sure = known[(n, r['name'])], 'enwiki', 'low'
            usual, slip = USUAL.get(kind, (660, .5))
            if n == 'Germany' and kind == 'submarine': usual = 330
            if not laid or (cm and (day(cm) - day(laid)).days < 60):
                if not cm: continue
                laid, source, sure = str(day(cm) - datetime.timedelta(usual)), 'ours: reckoned back from the day she was commissioned', 'low'
            if launched and day(launched) <= day(laid): launched = ''
            if not launched and cm: launched = str(day(laid) + (day(cm) - day(laid)) * slip)
            s = size(kind, tons)
            if n == 'Spain' and kind in ('destroyer', 'submarine'): yard = 'cartagena'
            if not yard or int(of[yard][4 + s]) == 0 and all(int(of[yard][4 + k]) == 0 for k in range(s + 1)):
                fits = [y for y in yards if y[1] == n and int(y[4 + s])]
                yard, sure = fits[sum(map(ord, r['id'])) % len(fits)][0], 'low'
                source += '; the yard is ours'
            out.append([r['id'], n, r['name'], kind, r.get('class', ''), str(int(tons)), laid, launched, cm, yard, source, sure])
            tally[n, sure] += 1
    for m in MORE.split('\n'):
        n, name, kind, cls, tons, laid, launched, cm, yard, article, sure = m.split('|')
        out.append(['', n, name, kind, cls, tons, laid, launched, cm, yard, 'enwiki: ' + article, sure]), tally[n, sure] == 0
        tally[n, sure] += 1
    out.sort(key=lambda o: (SIX.index(o[1]), o[6], o[2]))
    # As many slips as history had ships on at a time.
    need = collections.Counter()
    for y in yards:
        for s in range(3):
            ev = []
            for o in out:
                if o[9] == y[0] and size(o[3], float(o[5])) == s:
                    end = day(o[7]) if o[7] else datetime.date(1942, 1, 1)
                    ev += [(day(o[6]), 1), (end, -1)]
            n = most = 0
            for d, k in sorted(ev, key=lambda e: (e[0], e[1])): n += k; most = max(most, n)
            need[y[0], s] = most
    head = lambda f, t: f.write(t.strip('\n') + '\n')
    with open(os.path.join(ROOT, 'data/arsenal/yards.tsv'), 'w', encoding='utf8') as f:
        head(f, '''
# Yards that built warships of destroyer size, submarines and larger, and their slips: great ones take ships over 200 metres, middle ones over 125, small ones the others. Written by tools/arsenal/laid.py.
# From memory of the articles named, to be checked (low); never fewer great and middle ones than history had ships on at one time. Of the small ones as many as in 1936: they grow to what history had (src/arsenal, slips()). Slips on which only merchant ships were built are left out.''')
        f.write('id\tnation\tname\ttown\tlon\tlat\tgreat\tmiddle\tsmall\tsource\tconfidence\n')
        for y in yards:
            f.write('\t'.join(y[:4] + [str(PLACE[y[3]][0]), str(PLACE[y[3]][1])] + [str(max(int(y[4 + s]), need[y[0], s] if s < 2 else 0)) for s in range(3)] + ['enwiki: ' + y[7], 'low']) + '\n')
    with open(os.path.join(ROOT, 'data/arsenal/laid.tsv'), 'w', encoding='utf8') as f:
        head(f, '''
# When and where each warship of the six navies was laid down that was not yet in commission on 1 January 1936. Written by tools/arsenal/laid.py; its head says how.
# id: of data/oob/ships.tsv or submarines.tsv; empty: a ship no list there has, because she was not in commission by the end of 1941: she takes her slip all the same. launched: the day she left the slip; empty: she never did. commissioned: empty: never.
# source: wikidata: its statements "keel laying", "manufacturer", "ship launching" (CC0), read on 24 December 2026. confidence: medium, where the day of laying down stands there or in the article; low, where it is reckoned back or the yard is ours.''')
        f.write('id\tnation\tname\tkind\tclass\ttons\tlaid\tlaunched\tcommissioned\tyard\tsource\tconfidence\n')
        for o in out: f.write('\t'.join(o) + '\n')
    print(len(out), dict(tally))
    print({k: v for k, v in need.items() if v > int(of[k[0]][4 + k[1]])})
main()
