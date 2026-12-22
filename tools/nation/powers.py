# Writes powers.tsv: how strong the others were, 1933 to 1939, for the governments that ask. Run by make.
import sys
D=sys.argv[1]+'/'
R=[]
def y(n,what,vals,src,conf='high',note='',div=1):
    for t,v in vals.items():
        t=str(t); R.append((n,t if '-' in t else t+'-07',what,round(v/div,1) if div!=1 else v,src,conf,note)); note=''
S='SJB39'
def steel(n,vals,note=''): y(n,'steel',vals,S,'high',note,12)
steel('Germany',{1933:9204,1934:13646,1935:16144,1936:18756,1937:19356,1938:21826},'Raw steel, thousand tonnes a month: a twelfth of the year; for comparing, the economy has its own')
steel('France',{1933:6577,1934:6155,1935:6255,1936:6708,1937:7920,1938:6186})
steel('United Kingdom',{1933:7314,1934:9192,1935:10208,1936:12210,1937:13455,1938:10733})
steel('Soviet Union',{1933:6842,1934:9693,1935:12520,1936:16338,1937:17824,1938:18022,1939:18796})
steel('United States',{1933:23605,1934:26730,1935:34640,1936:48534,1937:51381,1938:28805})
steel('Italy',{1933:1771,1934:1832,1935:2212,1936:2026,1937:2099,1938:2307})
steel('Poland',{1933:833,1934:856,1935:946,1936:1145,1937:1451,1938:1441})
steel('Czechoslovakia',{1933:476,1934:638,1935:830,1936:1059,1937:1553,1938:1297},'The works of Bohemia and Moravia as they stood in 1939, without those of the Sudeten lands and of Teschen')
steel('Belgium',{1933:2731,1934:2944,1935:3023,1936:3168,1937:3863,1938:2285}); steel('Luxembourg',{1933:1845,1934:1932,1935:1837,1936:1981,1937:2510,1938:1437})
steel('Sweden',{1933:642,1934:879,1935:919,1936:1002,1937:1132,1938:995}); steel('Hungary',{1933:228,1934:315,1935:446,1936:552,1937:665,1938:648})
steel('Romania',{1933:155,1934:175,1935:213,1936:220,1937:239,1938:280}); steel('Yugoslavia',{1936:125,1937:169,1938:220}); steel('Spain',{1933:508,1934:649,1935:586,1936:287,1937:99,1938:470})
steel('Japan',{1933:3201,1934:3903,1935:4937,1936:5654,1937:6000,1938:6500})
H='HARRISON_D'
y('Soviet Union','aircraft',{1933:2952,1934:3109,1935:1612,1936:2688,1937:4435,1938:5469,1939:10758},H,'high','Taken by the forces, a month; table A-6. The works made more',12)
y('Soviet Union','tanks',{1933:3819,1934:3559,1935:2994,1936:3935,1937:1558,1938:2270,1939:2986},H,'high','A month; table A-3',12)
y('Soviet Union','men',{'1933-01':885,'1934-01':940,'1935-01':1067,'1936-01':1300,'1937-01':1433,'1938-01':1513,'1939-01':1900},H,'medium','Thousand with the colours, all forces; table 2. The last from 2,099 in the course of 1939, ours')
y('United Kingdom','aircraft',{'1936-01':90,'1938-01':150,'1938-03':210,'1938-07':200,'1939-01':445,'1939-02':579,'1939-03':712},'POSTAN_2','medium','Delivered in the month; before 1938 ours')
y('France','aircraft',{'1936-01':45,'1938-01':30,'1939-01':90,'1939-09':264},'TRUELLE','low','Some 30 a month at the beginning of 1938; the others ours, the last as in nations.tsv')
A='OOB'
def arm(n,m36,a36,t36,m38=None,a38=None,t38=None,note=''):
    y(n,'men',{'1936-01':m36,**({'1938-10':m38} if m38 else {})},A,'medium',note or ('Thousand with the colours in peace: armies_1936.tsv, armies_1938.tsv, the middle of the span' if n=='Poland' else ''))
    y(n,'squadrons',{'1936-01':a36,**({'1938-10':a38} if a38 else {})},A,'medium','Aircraft with the squadrons' if n=='Poland' else ''); y(n,'armour',{'1936-01':t36,**({'1938-10':t38} if t38 else {})},A,'medium','Tanks fit to use' if n=='Poland' else '')
arm('Poland',255,450,350); arm('Czechoslovakia',182,500,60,208,576,418); arm('France',512,1300,550,563,1200,1250); arm('United Kingdom',201,1175,375); arm('Italy',1000,1700,1050); arm('Austria',33,80,76); arm('Belgium',66,150,65)
y('Soviet Union','squadrons',{'1936-01':4000},A,'low'); y('Soviet Union','armour',{'1936-01':8000},A,'low'); arm('Hungary',75,105,75); arm('Romania',155,400,92); arm('Yugoslavia',120,400,55)
y('Germany','men',{'1936-01':410,'1938-10':775},A,'low','For comparing: the economy has its own'); y('Germany','squadrons',{'1936-01':625,'1938-10':3307},A,'low'); y('Germany','armour',{'1936-01':1100,'1938-10':2608},A,'medium')
key=lambda r:(r[0]!='Germany',r[0],r[2],r[1]); R.sort(key=key)
with open(D+'powers.tsv','w') as f:
    f.write('# How strong the powers were, for governments that ask each other (docs/prewar.md, 5.4). Measured points; between two the course is a straight line, before the first and after the last it stands still.\n# steel: thousand tonnes raw a month. aircraft, tanks: made for the forces in a month. men: thousand with the colours. squadrons, armour: aircraft and tanks with the troops. A run begins with what stands here; what a government then votes is src/states.\n')
    f.write('\t'.join(['nation','month','what','value','source','confidence','note'])+'\n')
    for r in R: f.write('\t'.join(map(str,r))+'\n')
