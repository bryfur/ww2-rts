# What the scripts of the other countries share: they make an economy of the engine out of data/countries/<ID>/accounts.tsv and Germany's files (docs/accounts.md, step A).
# Every row says where its figure is from: a key of the country's sources, `ours`, or `borrowed`, which is Germany's figure, as it is or by the size named in the note.
import os, re

def read(path):
    head, rows = None, []
    for l in open(path, encoding='utf8'):
        l = l.rstrip('\n')
        if not l or l[0] == '#': continue
        c = l.split('\t')
        if head is None: head = c; continue
        rows.append(dict(zip(head, c + [''] * (len(head) - len(c)))))
    return head, rows

# The months from `first` on, and what was made in each when only the years are known: {1936: pieces in the year, ..., 1941: [a month in each quarter]}. The line is smooth and the
# sum of every year is the source's; how it runs within the year is ours.
def months(first, n): return [f'{int(first[:4]) + (int(first[5:]) - 1 + i) // 12}-{(int(first[5:]) - 1 + i) % 12 + 1:02d}' for i in range(n)]
def spread(years, when, rounds=6):
    of = {}
    for y, v in years.items():
        for m in range(12): of[(y, m)] = v[m // 3] if isinstance(v, (list, tuple)) else v / 12
    keys = sorted(of)
    x = [of[k] for k in keys]
    for _ in range(rounds):
        x = [sum(x[max(0, i - 2):i + 3]) / len(x[max(0, i - 2):i + 3]) for i in range(len(x))]
        for y, v in years.items():
            at = [i for i, k in enumerate(keys) if k[0] == y]
            parts = [at[q:q + 3] for q in (0, 3, 6, 9)] if isinstance(v, (list, tuple)) else [at]
            for q, p in enumerate(parts):
                want, got = v[q] * 3 if len(parts) > 1 else v, sum(x[i] for i in p)
                for i in p: x[i] = x[i] * want / got if got else 0
    value = dict(zip(keys, x))
    return [max(0, value[(int(m[:4]), int(m[5:]) - 1)]) for m in when]

class Country:
    def __init__(self, root, ident, start, like=None):          # like: the start whose list of rows it has in start.tsv; a country that is at peace on 1 September 1939 has that of 1936
        self.root, self.id, self.start, self.like = root, ident, start, like or start
        self.german = os.path.join(root, 'data/nation')
        self.out = os.path.join(root, 'data/countries', ident, 'economy', *([start] if start != '1939-09-01' else []))
        os.makedirs(self.out, exist_ok=True)
        path = os.path.join(root, 'data/countries', ident, 'accounts.tsv')
        if not os.path.exists(path): path = os.path.join(root, '../countries/data/countries', ident, 'accounts.tsv')
        self.accounts = read(path)[1]
        more = path.replace('accounts.tsv', 'accounts_more.tsv')    # rows by the keys of ACCOUNTS.md
        self.keyed = [r for r in (read(more)[1] if os.path.exists(more) else []) + self.accounts if r.get('key')]
        self.borrowed = 0

    # A row of the accounts by the researcher's name and the beginning of its date; its value and its source.
    def a(self, what, date):
        for r in self.accounts:
            if r['what'] == what and r['date'].startswith(date): return float(r['value'].replace(',', '')), r['source']
        raise SystemExit(f'{self.id}: accounts.tsv has no {what} at {date}')
    def v(self, what, date): return self.a(what, date)[0]
    # The same by the key of ACCOUNTS.md.
    def k(self, key, date):
        for r in self.keyed:
            if r['key'] == key and r['date'].startswith(date): return float(r['value'].replace(',', '')), r['source']
        raise SystemExit(f'{self.id}: the accounts have no {key} at {date}')

    # What a row of a year, a quarter or some months gives for each of these months: `what` of accounts.tsv, by its unit.
    def monthly(self, what, months, times=1.0):
        spans = []
        for r in self.accounts:
            if r['what'] != what: continue
            u = r['unit']
            n = 12 if 'a year' in u else 3 if 'quarter' in u else 2 if 'two months' in u else 4 if 'four months' in u else 6 if 'six months' in u else 1
            y, m = int(r['date'][:4]), int(r['date'][5:7] or 1)
            spans.append((n, y * 12 + m - 1, float(r['value'].replace(',', '')) / n))
        out = []
        for q in months:
            t = int(q[:4]) * 12 + int(q[5:7]) - 1
            fit = sorted((n, -at, v) for n, at, v in spans if at <= t < at + n)        # the shortest span knows best
            if not fit: raise SystemExit(f'{self.id}: nothing says how many {what} in {q}')
            out.append(fit[0][2] * times)
        return out

    def germany(self, name):
        own = os.path.join(self.german, self.start, name)
        return read(own if self.start != '1939-09-01' and os.path.exists(own) else os.path.join(self.german, name))

    def write(self, name, about, head, rows):
        with open(os.path.join(self.out, name), 'w', encoding='utf8') as f:
            for l in about.split('\n'): f.write('# ' + l + '\n')
            f.write('\t'.join(head) + '\n')
            for r in rows: f.write('\t'.join(str(r.get(h, '') if isinstance(r, dict) else r[i]) for i, h in enumerate(head)) + '\n')

    # start.tsv: our own rows {key: (value, source, note)}, sizes [(prefixes, factor, of what)] for the rest, which are Germany's.
    def begin(self, own, sizes, about):
        head, rows = read(os.path.join(self.german, *([self.like] if self.like != '1939-09-01' else []), 'start.tsv'))
        left, out = dict(own), []
        for r in rows:
            k = r['key']
            if k in left:
                v, source, note = left.pop(k)
                out.append({**r, 'value': fig(v), 'source': source, 'confidence': 'medium' if source not in ('ours', 'borrowed') else 'low', 'note': note})
                continue
            f, of = next(((f, of) for names, f, of in sizes if any(k == n or (n.endswith('*') and k.startswith(n[:-1])) for n in names)), (None, ''))
            if f is None: out.append({**r, 'source': 'borrowed', 'confidence': 'low', 'note': 'As in Germany'})
            else: out.append({**r, 'value': fig(float(r['value']) * f), 'source': 'borrowed', 'confidence': 'low', 'note': f'Germany\'s by {of}, {f:.3g}'})
            self.borrowed += 1
        if left: raise SystemExit(f'{self.id}: Germany has no such rows: {", ".join(left)}')
        self.write('start.tsv', about, head, out)

    def extra(self, rows):                                      # rows that Germany's start of 1939 does not have
        with open(self.out + '/start.tsv', 'a', encoding='utf8') as f:
            for r in rows: f.write('\t'.join(map(str, r)) + '\n')

    def designs(self, rows, about):
        self.price = {d[0]: d[5] for d in rows}
        self.write('designs.tsv', about, ['id', 'name', 'kind', 'shop', 'from', 'price_rm', 'steel_kg', 'aluminium_kg', 'rubber_kg', 'build_months', 'learn', 'stock', 'fielded', 'source', 'note'], rows)

    def regions(self, rows, about):                             # id, name, eight plants and the floor in thousandths
        self.write('regions.tsv', about, ['id', 'name', *PLANTS, 'floor', 'held', 'working', 'taken_from', 'own_ore', 'moves', 'source', 'note'], [[*r[:11], 1000, 1000, '', 0, r[11] if len(r) > 11 else 0, 'ours', r[12] if len(r) > 12 else ''] for r in rows])

    # id, name, good, tonnes or pieces a month, price, thousandths in free currency, route at sea, source, note, from, until; `blockade`: ids that nothing but a blockade shuts.
    # dials: how much of these is bought or sold the player can say, by the name route.ID.
    def routes(self, rows, about, shut=(), dials=()):
        out = []
        for i, name, good, v, price, free, sea, source, note, *when in rows:
            start, until = (when + ['', ''])[:2]
            out.append([i, name, good, start, until, *(v if isinstance(v, (list, tuple)) else [v] * 12), price, free, 0, 0 if i in shut else 1, sea, '', *([1 if i in dials else 0] if dials else []), source, note])
        self.write('routes.tsv', about, ['id', 'name', 'good', 'from', 'until', 'jan', 'feb', 'mar', 'apr', 'may', 'jun', 'jul', 'aug', 'sep', 'oct', 'nov', 'dec', 'price', 'free', 'pay', 'open', 'sea', 'blockade', *(['dial'] if dials else []), 'source', 'note'], out)

    # Curves of its own; metal in shells and arms and the weather on the railways are Germany's, and nobody is brought to work by force.
    def curves(self, own, at='1939-09'):
        have = {r[0] for r in own}
        base = [('productivity', at, 1000, '', 'ours', ''), ('steel_shell', at, 3400, '', 'borrowed', ''), ('copper_shell', at, 40, '', 'borrowed', ''), ('copper_arms', at, 21.4, '', 'borrowed', ''), ('foreign', at, 0, 'million', 'ours', 'Nobody is brought by force in these books'),
                ('camps', at, 0, 'thousand', 'ours', ''), ('invisibles', at, 0, 'MRM', 'ours', ''), ('invisibles_free', at, 0, 'MRM', 'ours', '')]
        rows = [r for r in base if r[0] not in have] + list(own) + [(r['id'], r['month'], r['value'], r['unit'], 'borrowed', '') for r in self.germany('curves.tsv')[1] if r['id'] == 'rail_weather' and 'rail_weather' not in have]
        self.write('curves.tsv', 'Columns as in data/nation/curves.tsv.', ['id', 'month', 'value', 'unit', 'source', 'note'], rows)

    # id, name, men, horses, weeks, equipment, start, note. turns: {id: 'into these'}, what a player can have one turned into; armoured, infantry: which he can raise, by the sort they are offered as; since: from which day; bodies: what is not counted as a division.
    def types(self, rows, about, turns={}, armoured=(), infantry=(), since={}, bodies=()):
        offer = {**{k: 'armoured' for k in armoured}, **{k: 'infantry' for k in infantry}}
        self.write('types.tsv', about, ['id', 'name', 'men', 'horses', 'weeks', 'equipment', 'start', 'division', 'service', 'becomes', 'turns', 'offer', 'since', 'source', 'note'], [[*t[:7], 0 if t[0] in bodies else 1, 'army', '', turns.get(t[0], ''), offer.get(t[0], ''), since.get(t[0], ''), 'OOB', t[7]] for t in rows])
        self.write('establishments.tsv', 'None by date yet.', ['type', 'pattern', 'from', 'start', 'tractor', 'source', 'note'], [])
        self.write('food.tsv', 'Nothing is taken from others.', ['id', 'name', 'region', '1939', '1940', '1941', '1942', '1943', '1944', 'workers', 'since', 'source', 'note'], [])

    def pipeline(self, rows, about):
        self.write('pipeline.tsv', about, ['plant', 'month', 'value', 'unit', 'source', 'confidence', 'note'], rows)

    def cohorts(self, births, serving, about, source='ours'):   # births by year, thousands
        self.write('cohorts.tsv', about, ['born', 'births', 'serving', 'source', 'note'], [[y, round(b * 1000), serving(y), source, ''] for y, b in sorted(births.items())])

    # What history decided. dials: {key: value} on the first day; made: {design: pieces a month} in the months given: times its price they are the shares of the models. Steel and floor stay as
    # out/economy --fit left them; `first`: where it begins to look.
    def choices(self, dials, made, months, first, more=()):
        day = self.start
        rows = [(day, k, v, '', 'borrowed', '') for k, v in COMMON.items() if k not in dials] + [(day, k, v, '', 'ours', '') for k, v in dials.items()]
        last = {}
        for i, m in enumerate(months):
            for k, v in made.items():
                rm = round(v[i] * self.price[k] / 1000)
                if rm != last.get(k): rows.append((f'{m}-01', f'mix.{k}', rm, '', 'ours', '')); last[k] = rm
        rows += [(day, 'mix.civil', 1, '', 'borrowed', ''), *more]
        path, fitted = self.out + '/choices_history.tsv', ''
        if os.path.exists(path):
            t = open(path, encoding='utf8').read()
            if '# Fitted by' in t: fitted = t[t.index('# Fitted by'):]
        if not fitted: fitted = ''.join(f'{day}\t{k}\t{v}\t\tfit\t\n' for k, v in first.items())
        self.write('choices_history.tsv', 'What the country decided, month by month; keys as in data/nation/choices_history.tsv. The shares of the models are what was made times its price; steel and floor are fitted to it by out/economy --fit.', ['date', 'key', 'value', 'unit', 'source', 'note'], sorted(rows, key=lambda r: r[0]))
        open(path, 'a', encoding='utf8').write(fitted)

    # What the state's plan asked for in a year (only where there was one): year, series as in history.tsv, words, value in the year, unit, scale from the engine's unit to that one, source, note.
    def targets(self, rows):
        self.write('targets.tsv', 'What the plan asked for in a year, for the report, which sets it beside what was made. No rule reads it.', ['year', 'series', 'words', 'value', 'unit', 'scale', 'source', 'note'], rows)

    # What it decides once war has come, counted from the day of the first row: that is the day it begins, whenever that is.
    def called(self, rows):
        self.write('choices_war.tsv', 'What the country decides once its great war has come; the first date stands for the day it begins, the others follow it at the same distance. Keys as in choices_history.tsv.', ['date', 'key', 'value', 'unit', 'source', 'note'], rows)

    def events(self, rows):
        self.write('events_history.tsv', 'What the war did, for running the economy alone.', ['date', 'key', 'value', 'unit', 'source', 'note', 'needs', 'from', 'war'], [[*r, *([''] * (9 - len(r)))] for r in rows])

    def history(self, rows, about):                             # series, from, to, a month, unit, source, note
        self.write('history.tsv', about, ['series', 'from', 'to', 'per_month', 'unit', 'source', 'confidence', 'note'], [[r[0], r[1], r[2], round(r[3], 2), r[4], r[5], 'medium', r[6] if len(r) > 6 else ''] for r in rows])

    def names(self, about, **words):
        self.write('names.tsv', about, ['key', 'text'], list({'weak': "Much in these books is borrowed from Germany's or estimated.", **words}.items()))

    def record(self, mine, since='1939-09', until='9999'):                    # out of record.tsv; whoever is not in `mine` is named
        path = os.path.join(self.root, 'data/countries', self.id, 'record.tsv')
        if not os.path.exists(path): path = os.path.join(self.root, '../countries/data/countries', self.id, 'record.tsv')
        mine, of = set(mine), lambda r: {n.strip() for n in re.split('[,;]| and ', r['by'])}
        self.write('facts.tsv', f'The record of data/countries/{self.id}/record.tsv from {since} on, in the form of data/nation/facts.tsv.', ['month', 'text', 'source', 'confidence', 'place', 'by', 'own'],
            [[r['month'][:7], r['text'], r['source'], '', '', '' if r['by'] in mine else r['by'], 1 if of(r) & mine or not r['by'] else ''] for r in read(path)[1] if since <= r['month'][:7] <= until])

PLANTS = ['mines', 'oremines', 'steelworks', 'synthetic', 'refinery', 'buna', 'smelters', 'powder']
FRONTS = ('east', 'west', 'north', 'south', 'home')
COMMON = {'fuel.avgas.air': 1000, 'fuel.petrol.army': 480, 'fuel.petrol.air': 40, 'fuel.petrol.civil': 480, 'fuel.diesel.army': 300, 'fuel.diesel.navy': 60, 'fuel.diesel.civil': 640, 'fuel.fueloil.navy': 500, 'fuel.fueloil.civil': 500,
    **{f'fuel.{a}.{b}': 0 for a, bs in (('avgas', 'army navy civil'), ('petrol', 'navy'), ('diesel', 'air'), ('fueloil', 'army air')) for b in bs.split()},
    'release': 70, 'avgas': 0, 'petrol': 600, 'rail.army': 400, 'rail.coal': 250, 'rail.industry': 200, 'rail.food': 150, 'railtroops': 5,
    **{f'air.{f}.{m}': v for f in FRONTS for m, v in zip(('superiority', 'support', 'interdiction', 'strategic'), (1000, 0, 0, 0) if f == 'home' else (450, 250, 250, 50))}}

def fig(v):
    if isinstance(v, str): return v
    if v == int(v): return str(int(v))
    return f'{v:.4g}' if abs(v) < 100 else str(round(v))
