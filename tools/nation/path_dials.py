#!/usr/bin/env python3
"""What the steps of the paths (data/countries/<ID>/paths.txt) that turn a dial of the economy do in the books of that country: out/economy --tilt, at a day on
which a player can stand there, for as long as the dial holds. Two seconds for all six.

    tools/nation/path_dials.py [ID...]        from the tree, after a build; what moves by 3 % or more. *** NOTHING ***: a price or a gain on paper only
    tools/nation/path_dials.py letters ID     the same for every answer of data/countries/<ID>/letters.txt, on a day in 1937, or in 1938 for a letter that waits for Vienna
"""
import re, subprocess, sys
when = {        # the first that a step's name begins with: the start, and the day
 'gb_time5':('1936-01-01','1939-12-01'),'gb_time6':('1936-01-01','1939-12-01'),
 'su_time':('1939-09-01','1940-03-01'),'su_healed':('1936-01-01','1938-03-01'),'su_alone':('1939-09-01','1940-08-01'),
 'it_berlin':('1939-09-01','1940-03-01'),'it_austria':('1936-01-01','1936-09-01'),'it_out':('1936-01-01','1936-09-01'),'it_king':('1939-09-01','1941-01-01'),
 'gb_time':('1936-01-01','1937-01-01'),'gb_army':('1936-01-01','1937-01-01'),'gb_empire':('1936-01-01','1937-01-01'),'gb_moscow':('1939-09-01','1940-08-01'),
 'es_':('1939-09-01','1940-03-01'),
 'fr_out':('1936-01-01','1937-01-01'),'fr_east':('1936-01-01','1937-01-01'),'fr_wall':('1936-01-01','1937-01-01'),'fr_sword':('1939-09-01','1939-11-01'),'fr_union':('1939-09-01','1939-11-01'),
 'de_war':('1936-01-01','1937-01-01'),'de_keep':('1936-01-01','1938-11-01'),'de_officers':('1936-01-01','1938-11-01'),'de_bloc':('1939-09-01','1940-08-01')}
def tilt(ID, dials, start, day):
    folder=[] if ID=='DE' else ['--data',f'data/countries/{ID}/economy']
    d=[(k,v,abs(int(n[:-1]))//91+1 if n.endswith('d') else int(n or 4),int(i or 0)) for k,v,n,i in dials]
    a=['out/economy',*folder,'--start',start,'--from',day,'--for',str(min(30,max(6, 3*max(n for _,_,n,_ in d))))]
    for k,v,_,_ in d: a+=['--tilt',f'{k}={v}']
    r=subprocess.run(a,capture_output=True,text=True)
    out=[re.sub(r'\s+',' ',x.strip()) for x in (r.stdout+r.stderr).splitlines()]
    big=[(m.group(1),m.group(2)) for x in out if (m:=re.match(r'(\S+) .* ([+-]?\d+) %$',x)) and abs(int(m.group(2)))>=3]
    odd=[x for x in out if 'no such' in x or 'unknown' in x or 'cannot' in x]
    return (', '.join(f'{k} {v}%' for k,v in big[:9]) or '*** NOTHING ***')+(' '+' | '.join(odd) if odd else '')
if sys.argv[1:2]==['letters']:
    for ID in sys.argv[2:]:
        name=answer='';day=''
        for l in open(f'data/countries/{ID}/letters.txt'):
            if l.startswith('letter '): name,day=l[7:].strip(),'1937-06-01'
            elif l.startswith('need ') and re.search(r'[ ,](held:austria|tried:|settled:|word:GB)',l.replace('!held:austria','')): day='1938-07-01'
            elif l.startswith('answer '): answer=l[7:].strip()
            elif l.startswith('gives ') and 'dial ' in l:
                for one in re.findall(r'dial (\S+) (=?-?\d+)%?(?: for (\d+d?))?(?: in (\d+))?',l): print(f"{name:14} {answer[:34]:34} {one[0]}={one[1]:4} {tilt(ID,[one],'1936-01-01' if ID in ('FR','GB','IT','SU') else '1939-09-01',day if ID!='ES' else '1940-03-01')}")
    sys.exit()
for ID in sys.argv[1:] or ['DE', 'FR', 'GB', 'SU', 'IT', 'ES']:
    step=''
    for l in open(f'data/countries/{ID}/paths.txt'):
        if l.startswith('step '): step=l[5:].strip()
        if not l.startswith(('gives ','takes ')) or 'dial ' not in l: continue
        d=re.findall(r'dial (\S+) (=?-?\d+)%?(?: for (\d+))?',l)
        start,day=next(v for k,v in when.items() if step.startswith(k))
        folder=[] if ID=='DE' else ['--data',f'data/countries/{ID}/economy']
        a=['out/economy',*folder,'--start',start,'--from',day,'--for',str(max(6, 3*max(int(n or 4) for _,_,n in d)))]
        for k,v,_ in d: a+=['--tilt',f'{k}={v}']
        r=subprocess.run(a,capture_output=True,text=True)
        out=[re.sub(r'\s+',' ',x.strip()) for x in (r.stdout+r.stderr).splitlines()]
        big=[(m.group(1),m.group(2)) for x in out if (m:=re.match(r'(\S+) .* ([+-]?\d+) %$',x)) and abs(int(m.group(2)))>=3]
        odd=[x for x in out if 'no such' in x or 'unknown' in x or 'cannot' in x]
        print(f"{step} {l.split()[0]:5} {' '.join(k+'='+v for k,v,_ in d)}\n      {day}: "+(', '.join(f'{k} {v}%' for k,v in big[:9]) or '*** NOTHING ***')+(' '+' | '.join(odd) if odd else ''))
