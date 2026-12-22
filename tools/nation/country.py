# What the scripts of the other countries share: they make an economy of the engine out of data/countries/<ID>/accounts.tsv and Germany's files (docs/accounts.md, step A).
# Every row says where its figure is from: a key of the country's sources, `ours`, or `borrowed`, which is Germany's figure, as it is or by the size named in the note.
import os

def read(path):
    head, rows = None, []
    for l in open(path, encoding='utf8'):
        l = l.rstrip('\n')
        if not l or l[0] == '#': continue
        c = l.split('\t')
        if head is None: head = c; continue
        rows.append(dict(zip(head, c + [''] * (len(head) - len(c)))))
    return head, rows

class Country:
    def __init__(self, root, ident, start):
        self.root, self.id, self.start = root, ident, start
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
        head, rows = self.germany('start.tsv')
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

def fig(v):
    if isinstance(v, str): return v
    if v == int(v): return str(int(v))
    return f'{v:.4g}' if abs(v) < 100 else str(round(v))
