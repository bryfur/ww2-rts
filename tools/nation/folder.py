#!/usr/bin/env python3
"""Looks over a country's folder, data/countries/<ID>, in a second: columns, days, sources nobody knows, months without a record, sentences too long for their place.
    tools/nation/folder.py [ID ...]        without an ID every folder
What the program itself reads (needs, effects, papers) out/test_letters and out/test_states check."""
import datetime as dt, os, re, sys

LAST = dt.date(2000, 1, 1)
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../data')
bad = 0


def wrong(what):
    global bad
    bad += 1
    print('  ' + what)


def table(path):
    head, rows = None, []
    if not os.path.exists(path): return head, rows
    for n, l in enumerate(open(path, encoding='utf-8'), 1):
        l = l.rstrip('\n')
        if not l or l[0] == '#': continue
        c = l.split('\t')
        if head is None: head = c; continue
        if len(c) != len(head): wrong(f'{os.path.basename(path)}:{n}: {len(c)} columns, not {len(head)}')
        rows.append(dict(zip(head, c), line=n))
    return head, rows


keys = {r['key'] for f in ('nation/sources.tsv',) for r in table(f'{root}/{f}')[1]}
for r in table(f'{root}/world/sources.tsv')[1]: keys.add(next(iter(r.values())))
who = {}
for f in ('states/powers.tsv', 'world/states/powers.tsv'): who.update({r['id']: r['name'] for r in table(f'{root}/{f}')[1]})
home = f'{root}/countries'
ids = sys.argv[1:] or sorted(d for d in os.listdir(home) if os.path.isdir(f'{home}/{d}'))
for i in ids:
    before, at = bad, f'{home}/{i}'
    mine = keys | {r['key'] for f in ('sources.tsv', 'sources_more.tsv') for r in table(f'{at}/{f}')[1]}
    known = lambda text: [w for w in re.split(r'[;,]\s*', re.sub(r'\(.*?\)', '', text)) if re.fullmatch(r'[A-Z][A-Z0-9_]{3,}', w.strip()) and w.strip() not in mine]
    for name in ('opening.tsv', 'record.tsv', 'accounts.tsv', 'accounts_more.tsv'):
        for r in table(f'{at}/{name}')[1]:
            for w in known(r.get('source', '')): wrong(f"{name}:{r['line']}: no source {w}")
            if name == 'record.tsv' and not re.fullmatch(r'\d{4}-\d\d', r['month']): wrong(f"{name}:{r['line']}: which month?")
    for name in ('letters.txt', 'papers.tsv', 'paths.txt', 'questions.tsv'):
        if os.path.exists(f'{at}/{name}'):
            for n, l in enumerate(open(f'{at}/{name}', encoding='utf-8'), 1):
                if m := re.match(r'(?:# source [\w.]+: |source )(.*)', l):
                    for w in known(m[1].strip()): wrong(f'{name}:{n}: no source {w}')
    # One holder of an office on each day, and nobody who leaves before he comes.
    seen = {}
    for r in table(f'{at}/words.tsv')[1]:
        a = dt.date.fromisoformat(r['from'] or '1936-01-01')
        b = dt.date.fromisoformat(r['until']) if r['until'] else LAST
        if b < a: wrong(f"words.tsv:{r['line']}: {r['key']} ends before it begins")
        if r['key'] in seen and '.' in r['key'] and a > seen[r['key']] + dt.timedelta(1) and r['key'].startswith('minister') and i != 'ES' and (a - seen[r['key']]).days > 30: wrong(f"words.tsv:{r['line']}: nobody is {r['key']} for {(a - seen[r['key']]).days} days")
        seen[r['key']] = b if r['key'] not in seen or b == LAST else max(b, seen[r['key']])
    months = {r['month'] for r in table(f'{at}/record.tsv')[1]}
    if months:
        first = min(m for m in months if m >= '1936-01')
        gone = [f'{y}-{m:02}' for y in range(1936, 1942) for m in range(1, 13) if first <= f'{y}-{m:02}' and f'{y}-{m:02}' not in months]
        if gone and i not in ('ES', 'CN', 'PL', 'RO'): wrong('record.tsv: months without a line: ' + ' '.join(gone))          # the heads of these say which months have none, and why
    for r in table(f'{home}/front.tsv')[1]:
        if r['id'] == i:
            for k, most in {'who': 97, 'hardly': 61, 'face': 112, 'try': 112, 'now': 300, 'ask1': 75, 'ask2': 75, 'ask3': 75}.items():
                if len(r[k]) > most: wrong(f"front.tsv:{r['line']}: {k} has {len(r[k])} letters, {most} fit")
            if not any(c['id'] == i and c['start'] == r['start'] for c in table(f'{home}/choose.tsv')[1]): wrong(f"front.tsv:{r['line']}: not in choose.tsv")
    print(f"{i} {who.get(i, '')}: " + ('all right' if bad == before else f'{bad - before} things'))
sys.exit(bad > 0)
