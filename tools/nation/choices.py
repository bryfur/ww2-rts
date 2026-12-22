# Writes events_history.tsv, nations.tsv and the part of choices_history.tsv that is made by hand; the shares of steel and floor behind it are found by out/economy --fit. Run by make after start.py and record.py, whose files it reads.
import sys
out=sys.argv[1]
O='ours'
def w(name,head,cols,rows):
    with open(f'{out}/{name}','w') as f:
        for l in head.strip().split('\n'): f.write('# '+l+'\n')
        f.write('\t'.join(cols)+'\n')
        for r in rows:
            if isinstance(r,str): f.write('# '+r+'\n'); continue
            r=tuple(r)+(None,)*(len(cols)-len(r)); assert len(r)==len(cols),r
            f.write('\t'.join('' if x is None else str(x) for x in r)+'\n')
E=[]
def e(d,k,v,src=O,note=None): E.append((d,k,v,None,src,note))
E.append('The blockade, the routes and the conquests')
for r in ('overseas_oil','overseas_diesel','overseas_copper','overseas_rubber','africa_ore'): e('1939-09-03','route.'+r,0,'LONG_STEEL','British blockade' if r=='overseas_oil' else None)
e('1939-09-01','route.minette',0,'LONG_STEEL','The French border is shut')
e('1939-09-08','region.kattowitz',1000,'USSBS_EFF','Taken almost undamaged; later annexed'); e('1939-10-01','region.galicia',300,O,'The western oil wells; the rest went to the Soviet Union')
e('1940-04-09','route.narvik',0,'LONG_STEEL','Fighting at Narvik; the port is wrecked'); e('1941-01-01','route.narvik',1)
e('1940-06-15','region.luxemburg',1000,'LONG_STEEL'); e('1940-06-15','region.belgium',1000,'LONG_STEEL'); e('1940-06-25','region.saar',1000)
e('1941-07-01','region.galicia',1000); e('1941-11-15','region.krivoirog',1000,'LONG_STEEL','Mines blown up; ore from early 1942')
e('1944-01-15','region.krivoirog',0); e('1944-08-01','region.galicia',0); e('1944-08-25','route.romania_petrol',0,'USSBS_OIL','Romania changes sides')
for r in ('romania_diesel','romania_fuel','danube','balkans'): e('1944-08-25','route.'+r,0)
for r in ('soviet_oil','soviet_diesel','soviet_fuel','soviet_grain','soviet_copper','transsib'): e('1941-06-22','route.'+r,0,'ERICSON','Trade with the Soviet Union ends with the attack on it' if r=='soviet_oil' else None)
e('1944-08-20','route.spain',0); e('1944-09-05','region.belgium',0); e('1944-09-10','region.luxemburg',300); e('1944-11-20','region.luxemburg',0)
e('1944-10-20','route.lulea',0,'LONG_STEEL','152 kt in October, 52 in November, 22 in December'); e('1944-10-20','route.oxelosund',0); e('1944-11-20','route.narvik',0); e('1944-12-10','route.hungary',0)
e('1945-01-25','region.kattowitz',0); e('1945-02-01','region.silesia',150); e('1945-03-10','region.rhine',500); e('1945-03-20','region.saar',0); e('1945-03-28','region.ruhr',300); e('1945-04-05','region.rhine',200); e('1945-04-14','region.ruhr',0); e('1945-04-15','region.middle',450); e('1945-04-20','region.north',500)
E.append('Taken from others. The report names whose it was in the month it is taken. Poland\'s wagons are not here: the count of the end of 1939 in start.tsv may already have them')
for d,a,p,q in (('1940-05-25',60,80,50),('1940-06-10',85,109,70),('1940-06-25',100,120,80)): e(d,'seize.avgas',a*1000,'USSBS_OIL','Table 14: 245,000 t of aviation spirit, 309,000 of petrol, 200,000 of diesel in all' if a==60 else None); e(d,'seize.petrol',p*1000,'USSBS_OIL'); e(d,'seize.diesel',q*1000,'USSBS_OIL')
e('1940-08-15','seize.rubber',9500,O,'Stocks of the west, seized or bought up under occupation; amount ours: 17,000 t of natural rubber came in in 1940 all told (USSBS_EFF), 4,500 of them across Siberia'); e('1941-02-15','seize.rubber',12373,'EBHS','What a German agency documented as its transfers from France in February 1941, a minimum for the year; it called them plundering itself')
e('1940-07-15','seize.wagon',45000,'BACHELIER','Of Alsace, Lorraine and Luxemburg, as the Reichsbahn itself counted them in June 1942; the date is ours')
e('1940-08-15','seize.wagon',35000,'BACHELIER','First order to the French railways, called a hire'); e('1940-08-15','seize.loco',1000,'BACHELIER','The same order')
e('1940-12-15','seize.wagon',25000,'BACHELIER','85,000 French wagons were held by the end of May 1942; the two dates are ours'); e('1941-06-15','seize.wagon',25000,'BACHELIER')
e('1940-07-15','seize.loco',1000,O,'Of Alsace, Lorraine, Luxemburg and Belgium: our estimate'); e('1941-03-15','seize.loco',1500,O,'Later orders in the west: our estimate. Bachelier has another demand for 1,100 in June 1942')
e('1941-08-15','seize.wagon',20000,O,'From the Soviet Union and the Balkans; the numbers are ours'); e('1941-08-15','seize.loco',600,O)
e('1942-07-15','seize.loco',1100,'BACHELIER','Demanded in Paris in June 1942 with 37,500 wagons; whether all came is not in the source'); e('1942-07-15','seize.wagon',37500,'BACHELIER')
E.append('Copper collected inside Germany. What came from occupied countries, about 600,000 t by our reckoning from SCHERNER, is not followed')
for d,v in (('1940-08-01',10),('1940-10-01',10),('1940-12-01',15),('1941-04-01',20),('1941-09-01',20),('1942-03-01',25),('1942-09-01',25),('1943-03-01',25),('1943-09-01',20),('1944-03-01',20)): e(d,'seize.copper',v*1000,'SCHERNER','Church bells, household metal and the like: 210,000 t from 1940 to August 1944; dates ours' if d=='1940-08-01' else None)
E.append('French, Belgian and Luxemburg ore stops coming: 0.50 Mt from France in 1944 after 2.66 in 1943 (LONG_STEEL), after the attacks on the railways there. Thousandths of all ore mines; months and sizes ours, set to the sum of the year, 8.3 Mt dug')
for d,v in (('1944-02-15',120),('1944-04-01',200),('1944-05-01',200),('1944-06-01',200),('1944-07-01',250),('1944-08-01',250)): e(d,'bomb.oremines',v,O,None)
E.append('Bombing: thousandths of the plants put out of action on that day, fitted to the output figures')
for d,k,v,s in (('1943-04-01','steelworks',40,O),('1943-06-01','steelworks',60,O),('1944-05-12','synthetic',250,'USSBS_OIL'),('1944-05-28','synthetic',300,'USSBS_OIL'),('1944-06-20','synthetic',350,'USSBS_OIL'),('1944-07-20','synthetic',350,'USSBS_OIL'),('1944-08-24','synthetic',350,'USSBS_OIL'),('1944-09-12','synthetic',300,'USSBS_OIL'),('1944-10-07','synthetic',200,'USSBS_OIL'),('1944-11-25','synthetic',250,'USSBS_OIL'),('1944-12-12','synthetic',250,'USSBS_OIL'),('1945-01-16','synthetic',300,'USSBS_OIL'),('1945-02-15','synthetic',400,'USSBS_OIL'),
 ('1944-06-24','refinery',150,'USSBS_OIL'),('1944-08-10','refinery',200,'USSBS_OIL'),('1944-10-15','refinery',200,'USSBS_OIL'),('1945-02-01','refinery',300,'USSBS_OIL'),
 ('1944-02-22','planes',150,'USSBS_AIR'),('1944-04-24','planes',80,'USSBS_AIR'),('1944-09-20','rail',80,'WAS150'),('1944-10-20','rail',80,'WAS150'),('1944-11-20','rail',80,'WAS200'),('1944-12-20','rail',170,'WAS200'),('1945-01-20','rail',200,O),('1945-02-24','rail',300,O),('1945-03-20','rail',300,O),
 ('1944-07-28','steelworks',200,'WAS100'),('1944-09-15','steelworks',120,'WAS150'),('1944-10-25','steelworks',130,'WAS200'),('1944-12-05','steelworks',80,'WAS200'),('1943-03-05','civil',80,O),('1943-07-25','civil',150,O),('1943-11-22','civil',150,O),('1944-03-06','civil',150,O),('1944-06-20','civil',150,O),('1944-09-11','civil',200,O),('1944-11-02','civil',250,O),('1945-01-16','civil',250,O),('1945-02-14','civil',300,O),('1945-03-11','civil',300,O),
 ('1944-06-14','buna',250,'USSBS_EFF'),('1944-08-20','buna',300,'USSBS_EFF')): e(d,'bomb.'+k,v,O if s.startswith('WAS') else s,'Ours, no source. First set to '+s[3:]+', changed so that the steel of that month comes near LONG_STEEL: it is put in, not found by the rules' if s.startswith('WAS') else None)
E.append('What the fronts used and lost. shells, petrol, diesel, avgas: tonnes a day; dead (with missing) and hurt: men a month; trains: wagon loads a day; tanks, planes, guns, trucks: thousandths of what is in service lost a month; part_: how the shells divide')
E.append('Dead and missing: monthly totals for all fronts from SJB60; how they divide between fronts is ours. Shells by front are ours unless a source is named')
for f in ('east','west','north','south'):
    for k,v in (('small',180),('light',330),('heavy',300),('armour',50),('flak',50),('bombs',90)): e('1939-09-01',f'need.{f}.part_{k}',v)
e('1939-09-01','need.home.part_flak',950); e('1939-09-01','need.home.part_small',50)
def need(d,f,src=O,note=None,**k):
    for i,v in k.items(): e(d,f'need.{f}.{i}',v,src if i=='dead' or (i=='shells' and src in ('LONG_AMMO','HISKE_S','SALAVRAKOS')) else O,note); note=None
Z=dict(shells=0,petrol=0,diesel=0,avgas=0,dead=0,hurt=0,trains=0,tanks=0,planes=0,guns=0,trucks=0)
need('1939-09-01','home',shells=25)
need('1939-09-01','east','LONG_AMMO','About 61,000 t in the Polish campaign, by rounds in the source and our weights; dead 16,400 and 400 missing SJB60',shells=1900,petrol=3000,diesel=900,avgas=1300,dead=16800,hurt=30000,trains=4000,tanks=72,planes=65,guns=20,trucks=35)
need('1939-09-01','west',shells=40,petrol=400,diesel=100,avgas=200)
need('1939-10-01','east',**{**Z,'petrol':500,'diesel':150,'trains':500})
need('1939-10-01','west','SJB60',shells=110,petrol=1300,diesel=800,avgas=900,dead=1200,hurt=2500,trains=2500,tanks=4,planes=22,guns=2,trucks=8)
need('1940-01-01','west','SJB60',dead=900,trains=1500)
need('1940-04-09','north','SJB60',shells=250,petrol=250,diesel=100,avgas=700,dead=3000,hurt=2500,trains=700,planes=20,trucks=1)
need('1940-05-10','west','HISKE_S','88,460 t in 43 days; dead and missing 22,500 in May and 26,700 in June, SJB60',shells=2060,petrol=4200,diesel=1200,avgas=2900,dead=25000,hurt=56000,trains=5000,tanks=250,planes=150,guns=15,trucks=60)
need('1940-06-01','west',tanks=75,planes=90); need('1940-06-12','north',**Z)
need('1940-06-26','west','SJB60',shells=90,petrol=1500,diesel=450,avgas=2300,dead=1900,hurt=3000,trains=2500,tanks=3,planes=60,guns=2,trucks=8)
need('1940-08-10','west','SJB60',shells=330,avgas=2700,dead=1700,planes=120); need('1940-08-10','west',part_bombs=1500)
need('1940-11-01','west','SJB60',shells=300,avgas=1900,dead=1300,planes=70,petrol=1300); need('1940-11-01','south',petrol=300,diesel=100)
need('1941-01-01','west','SJB60',avgas=2400,dead=1500); need('1941-03-01','south','SJB60',shells=60,petrol=700,diesel=250,avgas=400,trains=1500,dead=400,hurt=800)
need('1941-04-06','south','SJB60',shells=500,petrol=1700,diesel=500,avgas=1200,dead=3800,hurt=6000,tanks=15,planes=60,trucks=20,trains=2500); need('1941-06-02','south','SJB60',shells=90,petrol=500,diesel=300,avgas=500,dead=600,hurt=1200,tanks=3,planes=20,trucks=5,trains=800)
need('1941-04-01','east',trains=4000,petrol=800,diesel=300); need('1941-06-01','west',shells=120,avgas=1100,planes=35,petrol=900)
need('1941-06-22','east','SJB60','Dead and missing by month: 22,900, 54,200, 56,300, 47,400, 44,300, 32,500, 49,500 from June to December 1941, all fronts',shells=1900,petrol=6200,diesel=1900,avgas=3900,dead=60000,hurt=150000,trains=6000,tanks=125,planes=85,guns=28,trucks=32)
need('1941-08-01','east','SJB60',dead=55500,hurt=150000,petrol=5200); need('1941-09-01','east','SJB60',dead=46500,hurt=125000,tanks=80,petrol=4600,avgas=2600); need('1941-10-01','east','SJB60',dead=43500,hurt=115000,tanks=80,diesel=1700)
need('1941-11-01','east','SJB60',dead=31500,hurt=88000,petrol=3500,diesel=1200,shells=1500,avgas=1900,trucks=40); need('1941-12-01','east','SJB60',dead=48000,hurt=95000,tanks=110,guns=45,petrol=2900,avgas=2000,shells=1400)
need('1942-01-01','east','SALAVRAKOS','The army used 1,557 t a day in 1942, 2,453 in 1943, 2,941 in 1944 (Germany and the Second World War V/2, p. 692)',shells=1350,petrol=2600,diesel=1000,avgas=1900,dead=52000,hurt=95000,tanks=80,guns=45,trucks=20,trains=5000)
need('1942-05-08','east','SJB60',shells=1550,petrol=3400,diesel=1500,avgas=3000,dead=33000,hurt=80000,tanks=70,planes=85,guns=18,trucks=18); need('1942-08-01','east','SJB60',dead=56000,hurt=125000); need('1942-10-01','east','SJB60',dead=27000,hurt=70000); need('1942-11-19','east','SJB60',dead=75000,hurt=90000,tanks=150,guns=70,trucks=40,petrol=3000,avgas=2400)
need('1943-02-05','east','SJB60','The dead and missing of January 1943 are 164,600',dead=50000,hurt=80000,tanks=130,guns=40,trucks=30,shells=1900); need('1943-04-01','east','SJB60',dead=17000,hurt=45000,tanks=40,guns=12,trucks=10); need('1943-07-05','east','SJB60',shells=2700,petrol=3200,diesel=1700,avgas=3700,dead=75000,hurt=130000,tanks=150,planes=100,guns=35,trucks=22)
need('1942-01-01','south',shells=130,petrol=700,diesel=250,avgas=700,dead=1500,hurt=3000,tanks=12,planes=25,trucks=5); need('1943-05-01','south','SJB60',dead=60000); need('1943-06-01','south',shells=350,dead=6000,hurt=9000,tanks=18,planes=35,petrol=900)
need('1942-06-01','home',shells=350,avgas=500,planes=10); need('1943-01-01','home',shells=1000,avgas=700,planes=20); need('1943-07-01','home',shells=1900,avgas=1200,planes=45); need('1944-01-01','home',shells=2700,avgas=1800,planes=80)
need('1944-01-01','east','SJB60',shells=2300,petrol=3100,diesel=1300,avgas=2500,dead=65000,hurt=95000,tanks=140,planes=60,guns=50,trucks=28); need('1944-06-06','west','SJB60','All fronts: 369,000 dead and missing in July, 471,600 in August',shells=900,petrol=1700,diesel=1100,avgas=900,dead=45000,hurt=55000,tanks=70,planes=70,guns=30,trucks=20,trains=4000)
need('1944-06-22','east','SJB60',dead=290000,hurt=150000,tanks=150,guns=90,trucks=45,petrol=2600); need('1944-08-01','west','SJB60',dead=180000,hurt=60000,tanks=130,guns=70,trucks=50); need('1944-09-10','west','SJB60',shells=1300,petrol=1200,dead=45000,hurt=45000,tanks=60,guns=25,trucks=15); need('1944-09-01','east','SJB60',dead=75000,hurt=90000,tanks=90,guns=40,trucks=20,petrol=1700,avgas=1100)
need('1944-12-16','west',shells=1400,petrol=1500,tanks=90,dead=60000,hurt=60000); need('1945-01-12','east',shells=2000,dead=250000,hurt=150000,tanks=250,guns=120,trucks=80,petrol=1000,avgas=500); need('1945-03-01','west',shells=700,petrol=500,dead=250000,hurt=50000,tanks=200,guns=120,trucks=90)
NEED={'1940-12-15':'belgium','1941-06-15':'belgium','1941-03-15':'belgium','1941-02-15':'belgium','1940-08-15':'belgium','1942-07-15':'belgium','1940-05-25':'belgium','1940-06-10':'belgium','1940-06-25':'belgium','1940-07-15':'belgium','1941-08-15':'galicia'}
FROM={'1940-05-25':'the Netherlands, Belgium and France','1940-06-10':'the Netherlands, Belgium and France','1940-06-25':'the Netherlands, Belgium and France','1941-08-15':'the Soviet Union and the Balkans'}
def taken(r): return r[1].startswith('seize.') and 'copper' not in r[1]
E=[r if isinstance(r,str) else tuple(r)+((NEED.get(r[0]),FROM.get(r[0],'France, Belgium and Luxemburg')) if taken(r) else (None,None)) for r in E]
def ofwar(d,k):
    if k.startswith('bomb.') or k in('route.overseas_oil','route.overseas_diesel','route.overseas_copper','route.overseas_rubber','route.africa_ore'): return 'United Kingdom'
    if k=='route.minette': return 'France'
    if k.startswith('route.soviet') or k=='route.transsib': return 'Soviet Union'
    if k.startswith(('route.romania','route.danube','route.balkans')): return 'Romania'
    if k=='route.narvik' and d=='1940-04-09': return 'Norway'
    return None
E=[r if isinstance(r,str) else tuple(r)+(ofwar(r[0],r[1]),) for r in E]
w('events_history.tsv',"What the war did to the economy, as it went; used when the economy runs without the campaign (out/economy).\nwar: comes of the war with that country. The campaign lets a blockade begin when that war does and drops bombs only while it lasts; dates without it are history's.\nregion.X: thousandths held. route.X: 1 open, 0 shut. seize.X: tonnes or pieces taken. bomb.X: thousandths of the plants put out of action. need.FRONT.WHAT: see below; a value holds until the next one.\nneeds: for the campaign, the region that must be held; what is taken with it comes as many days after it falls as here after the first of its rows. from: whose it was.",['date','key','value','unit','source','note','needs','from','war'],E)

N=[]
def n(nat,d,what,a,src,conf,note=None): N.append((nat,d,what,a,src,conf,note))
N.append('Poland: what the factories made in August 1939 had no time to reach the front; the numbers are ours')
n('Poland','1939-09-01','men',60000,O,'low','Reservists still arriving in the first weeks; ends when the depots are lost'); n('Poland','1939-09-01','tanks',10,O,'low'); n('Poland','1939-09-01','aircraft',30,O,'low'); n('Poland','1939-09-01','guns',60,O,'low'); n('Poland','1939-09-01','shells',3000,O,'low','Tonnes')
for x in ('men','tanks','aircraft','guns','shells'): n('Poland','1939-10-06',x,0,O,'medium','The last units surrendered at Kock' if x=='men' else None)
N.append('France: 98 divisions mobilised in September 1939 are in data/oob; these came after. 117 by May 1940')
n('France','1939-09-01','men',45000,O,'low'); n('France','1939-09-01','tanks',111,'WP_FRAFV','medium','445 taken over from September to December 1939'); n('France','1940-01-01','tanks',235,'WP_FRAFV','medium','1,245 taken over from January to the middle of June 1940')
n('France','1939-09-01','aircraft',264,'WP_AIR','medium','3,163 in 1939'); n('France','1940-01-01','aircraft',370,'WP_AIR','medium','2,113 in 1940 to June'); n('France','1939-09-01','guns',180,O,'low'); n('France','1939-09-01','shells',18000,O,'low','Tonnes'); n('France','1940-03-01','shells',30000,O,'low')
for d,t,a,c in (('1939-10-20','infantry',3,'medium'),('1939-12-01','infantry',3,'medium'),('1940-01-16','armoured',2,'medium'),('1940-02-01','cavalry_armoured',1,'medium'),('1940-02-15','infantry',4,'medium'),('1940-03-20','armoured',1,'medium'),('1940-04-10','infantry',4,'medium'),('1940-05-15','armoured',1,'medium')): n('France',d,'division:'+t,a,'WP_BOF',c,'19 more divisions by May 1940 in the source; the four Divisions cuirassées are named there; dates and the rest are ours' if d=='1939-10-20' else None)
for x in ('men','tanks','aircraft','guns','shells'): n('France','1940-06-25',x,0,'WP_BOF','high','Armistice' if x=='men' else None)
N.append('Britain: divisions arriving in France, then at home. The first four are in data/oob if it has them on the map on 1 September')
n('United Kingdom','1939-09-01','men',60000,O,'low'); n('United Kingdom','1940-06-01','men',95000,O,'low'); n('United Kingdom','1939-09-01','aircraft',662,'WP_AIR','medium','7,940 in 1939'); n('United Kingdom','1940-01-01','aircraft',1254,'WP_AIR','medium','15,049 in 1940'); n('United Kingdom','1941-01-01','aircraft',1674,'WP_AIR','medium','20,094 in 1941'); n('United Kingdom','1942-01-01','aircraft',1973,'WP_AIR','medium','23,672 in 1942')
n('United Kingdom','1939-09-01','tanks',70,O,'low','Yearly totals not found in a source we could open'); n('United Kingdom','1940-06-01','tanks',150,O,'low'); n('United Kingdom','1941-01-01','tanks',400,O,'low'); n('United Kingdom','1942-01-01','tanks',720,O,'low')
n('United Kingdom','1939-09-01','guns',60,O,'low'); n('United Kingdom','1940-06-01','guns',250,O,'low'); n('United Kingdom','1941-01-01','guns',700,O,'low'); n('United Kingdom','1939-09-01','shells',9000,O,'low','Tonnes'); n('United Kingdom','1940-06-01','shells',30000,O,'low')
for d,t,a,c,note in (('1939-10-03','infantry',2,'high','1st and 2nd take over a sector in France'),('1939-10-12','infantry',2,'high','3rd and 4th'),('1939-12-20','infantry',1,'medium','5th, in December'),('1940-01-20','infantry',2,'low','Territorial divisions: 13 divisions at most in May; dates ours'),('1940-02-20','infantry',1,'low',None),('1940-04-15','infantry',2,'low',None),('1940-04-25','infantry',3,'low','Half-trained, for labour'),('1940-05-20','armoured',1,'medium','1st Armoured, south of the Somme')): n('United Kingdom',d,'division:'+t,a,'WP_BEF',c,note)
N.append('Soviet Union: 303 divisions in June 1941')
n('Soviet Union','1939-09-01','men',110000,'WP_RED','low','From about 1.3 million in 1937 to about 5 million in June 1941; the spread is ours'); n('Soviet Union','1939-09-01','tanks',245,O,'low'); n('Soviet Union','1940-01-01','tanks',233,'HARRISON','high','2,800 in 1940'); n('Soviet Union','1941-01-01','tanks',280,'HARRISON','medium','6,600 in 1941, most in the second half'); n('Soviet Union','1941-07-01','tanks',820,'HARRISON','medium'); n('Soviet Union','1942-01-01','tanks',2058,'HARRISON','high','24,700 in 1942')
n('Soviet Union','1939-09-01','aircraft',865,'WP_AIR','medium','10,382 in 1939'); n('Soviet Union','1940-01-01','aircraft',880,'WP_AIR','medium','10,565 in 1940'); n('Soviet Union','1941-01-01','aircraft',1000,'WP_AIR','medium','15,735 in 1941, more in the second half'); n('Soviet Union','1941-07-01','aircraft',1620,'WP_AIR','medium'); n('Soviet Union','1942-01-01','aircraft',2120,'WP_AIR','medium','25,436 in 1942')
n('Soviet Union','1939-09-01','guns',1200,'HARRISON','low'); n('Soviet Union','1940-01-01','guns',1250,'HARRISON','high','15,000 in 1940'); n('Soviet Union','1941-07-01','guns',5580,'HARRISON','medium','41,000 in 1941'); n('Soviet Union','1942-01-01','guns',10700,'HARRISON','high','128,000 in 1942'); n('Soviet Union','1939-09-01','shells',45000,O,'low','Tonnes')
for d,t,a,note in (('1939-09-20','infantry',30,'Mobilised in September 1939; 98 rifle and mountain divisions early that year, 161 planned in May 1940. Dates and steps ours'),('1940-01-15','infantry',20,None),('1940-04-15','infantry',13,None),('1940-07-20','armoured',18,'Eight mechanised corps of two tank divisions and one motorised, and two tank divisions more, from 6 July 1940'),('1940-07-20','motorised',8,None),('1940-10-15','infantry',12,None),('1941-03-15','infantry',23,'To about 196 rifle divisions'),('1941-03-20','armoured',43,'Twenty more mechanised corps, begun in spring 1941 and far from complete in June'),('1941-03-20','motorised',23,None)): n('Soviet Union',d,'division:'+t,a,'WP_RED','low',note)
w('nations.tsv',"The other powers, as a calendar of arrivals. what: men, tanks, aircraft, guns (pieces), shells (tonnes): a rate a month that holds until the next line; division:TYPE: whole divisions on that day, beyond those of data/oob.\nThe campaign multiplies the rates by the share of its country and industry a nation still holds.",['nation','date','what','amount','source','confidence','note'],N)

# --- choices by hand
C=[]
def c(d,k,v,src=O,note=None): C.append((d,k,v,None,src,note))
C.append('Fuel: shares of each day\'s issue')
for d,F,note in (('1939-09-01',{'avgas':(0,1000,0,0),'petrol':(600,90,0,310),'diesel':(300,30,60,610),'fueloil':(0,0,850,150)},'USSBS_OIL: civilians got 71,000 t of petrol a month in 1940 after 200,000 before the war'),
  ('1941-01-01',{'petrol':(700,90,0,210),'diesel':(440,20,50,490)},'53,000 t of petrol a month'),('1942-01-01',{'petrol':(740,90,0,170),'diesel':(530,20,50,400)},'29,000 t of petrol a month'),('1943-01-01',{'petrol':(750,100,0,150),'diesel':(570,20,50,360)},'25,000 t of petrol a month')):
    for f,s in F.items():
        for k,v in zip(('army','air','navy','civil'),s): c(d,f'fuel.{f}.{k}',v,'USSBS_OIL' if v and k=='civil' else O,note if (f,k)==('petrol','civil') else None)
c('1939-09-01','release',70); c('1940-05-01','release',42); c('1940-07-01','release',90); c('1941-06-22','release',47); c('1942-01-01','release',50); c('1943-04-01','release',58); c('1944-05-15','release',38); c('1944-09-15','release',66,O,'What came out of the works that autumn was saved for the offensive of December')
for d,v in (('1939-09-01',315),('1941-01-01',325),('1942-01-01',415),('1943-01-01',446),('1944-01-01',485),('1944-06-01',390)): c(d,'avgas',v,'USSBS_OIL','Table 6: aviation spirit from the synthetic plants, thousandths of their output' if d<'1940' else None)
for d,v in (('1939-09-01',490),('1941-01-01',425),('1942-01-01',270),('1943-01-01',355),('1944-01-01',395),('1944-06-01',470)): c(d,'petrol',v,'USSBS_OIL','Table 6: petrol against diesel in what is left' if d<'1940' else None)
C.append('Fronts, railway, air')
for k,v in zip(('east','west','north','south','home'),(400,300,50,100,150)): c('1939-09-01','front.'+k,v)
c('1939-10-01','front.east',50); c('1939-10-01','front.west',700); c('1941-06-01','front.east',700); c('1941-06-01','front.west',100); c('1944-06-01','front.east',500); c('1944-06-01','front.west',350)
for k,v in zip(('army','coal','industry','food'),(400,250,200,150)): c('1939-09-01','rail.'+k,v)
c('1939-09-01','railtroops',10); c('1941-06-22','railtroops',90); c('1942-06-01','railtroops',50); c('1944-08-01','railtroops',20)
for f,m in (('east',(250,450,250,50)),('west',(350,250,250,150)),('north',(300,200,400,100)),('south',(300,300,300,100)),('home',(1000,0,0,0))):
    for k,v in zip(('superiority','support','interdiction','strategic'),m): c('1939-09-01',f'air.{f}.{k}',v)
c('1940-07-10','air.west.superiority',400); c('1940-07-10','air.west.support',0); c('1940-07-10','air.west.interdiction',100); c('1940-07-10','air.west.strategic',500)
C.append('Men')
for d,a,l,m,note in (('1939-09-01',88000,52000,12500,'Net of men sent back. SJB60 has 7.4 million called up from June 1939 to May 1941, 6.6 to May 1943, 3.9 to April 1945. GSWW_S: 720,000 to the army, 437,000 to the air force, 72,000 to the navy and 103,000 to the SS from September 1939 to the middle of June 1940; the SS is counted with the army'),('1940-06-01',48000,44000,15000,'Net of soldiers sent back to the factories'),('1941-06-01',125000,8000,15000,None),('1942-01-01',150000,8000,16000,None),('1943-01-01',120000,4000,14000,None),('1943-07-01',100000,0,8000,None),('1944-01-01',90000,0,2000,None),('1944-08-01',190000,0,0,None)):
    c(d,'callup.army',a,'GSWW_S' if d<'1940' else O,note); c(d,'callup.air',l,'GSWW_S' if d<'1940' else O); c(d,'callup.navy',m,'GSWW_S' if d<'1940' else O)
for d,y,o,p in (('1939-09-01',1920,1900,820),('1940-06-01',1921,1903,860),('1941-01-01',1922,1903,850),('1942-01-01',1923,1901,800),('1943-01-01',1925,1897,780),('1944-01-01',1926,1894,760),('1944-08-01',1927,1894,650)): c(d,'youngest',y); c(d,'oldest',o); c(d,'protect',p)
C.append('Divisions: waves of infantry WP_WELLE, armour USSBS_TANK and WP_WELLE; the losses of divisions are not followed when the economy runs alone')
def r(d,t,v,s='WP_WELLE',note=None): c(d,'raise.'+t,v,s,note)
r('1939-09-01','landwehr',5,note='Fifth wave'); r('1939-10-01','landwehr',4,note='Sixth wave'); c('1939-10-01','convert.light',4,'WP_WELLE','The light divisions become the 6th to 9th Panzer Divisions'); r('1940-01-01','reserve',16,note='Seventh wave'); r('1940-02-01','reserve',10,note='Eighth wave'); r('1940-03-01','static',9,note='Ninth wave'); r('1939-11-01','motor',2,O); r('1940-02-01','assault',2,O)
r('1939-10-01','corps',4,O); r('1939-12-01','flak',4,O)
c('1940-07-01','disband.static',9,'WP_WELLE',None); c('1940-07-01','disband.landwehr',9,'WP_WELLE','After France the army was to shrink; then the plan changed'); r('1940-08-01','panzer41',10,note='Ten more Panzer divisions, with fewer tanks each'); r('1940-08-01','motor',5); r('1940-10-01','infantry',10,note='Eleventh wave'); r('1940-11-01','infantry',9,note='Twelfth wave'); r('1940-11-01','mountain',3); r('1940-12-01','static',17,note='Thirteenth and fourteenth waves'); r('1941-04-01','static',15,note='Fifteenth wave'); r('1941-03-01','garrison',9,O); r('1940-10-01','assault',9,O); r('1940-09-01','flak',10,O); r('1941-10-01','panzer41',4,O); r('1941-12-01','infantry',9,note='Seventeenth and eighteenth waves'); r('1942-03-01','infantry',4); r('1942-07-01','infantry',3); r('1942-06-01','hvytank',3,O); r('1942-10-01','flak',12,O); r('1943-03-01','hvytank',6,O); r('1943-03-01','assault',15,O); r('1943-10-01','infantry',8); r('1943-12-01','infantry',10); r('1944-01-01','infantry',9); r('1944-04-01','infantry',4); r('1944-06-01','infantry',5); r('1944-07-01','infantry',21); r('1944-08-01','infantry',36); r('1945-01-01','infantry',10); r('1945-02-01','infantry',5)
c('1944-07-01','half',1,O,'The late waves went to the front after weeks')
C.append('Ammunition by class')
for d,m in (('1939-09-01',(190,300,280,40,110,80)),('1940-02-01',(180,300,300,35,95,90)),('1940-08-01',(140,250,220,40,220,130)),('1941-01-01',(130,230,160,60,280,140)),('1942-01-01',(170,320,210,60,170,70)),('1943-01-01',(170,320,190,70,180,70)),('1944-01-01',(190,320,180,80,190,40))):
    for k,v in zip(('small','light','heavy','armour','flak','bombs'),m): c(d,'shells.'+k,v,'LONG_WEAPONS' if k in ('light','heavy') else O,'Follows rounds a year for the 10.5 and 15 cm howitzers' if k=='light' and d<'1940' else None)
C.append('Building')
for d,I in (('1939-09-01',dict(mines=90,oremines=15,steelworks=60,synthetic=280,refinery=20,buna=50,smelters=60,powder=110,floor=330)),('1941-01-01',dict(mines=80,oremines=5,steelworks=60,synthetic=260,refinery=20,buna=60,smelters=90,powder=130,floor=380)),('1942-04-01',dict(mines=70,oremines=3,steelworks=60,synthetic=200,refinery=20,buna=40,smelters=30,powder=150,floor=520)),('1944-01-01',dict(mines=40,oremines=0,steelworks=30,synthetic=300,refinery=30,buna=20,smelters=10,powder=130,floor=430))):
    for k,v in I.items(): c(d,'invest.'+k,v,'USSBS_OIL' if k=='synthetic' else O)
Pr=dict(k98k=.070,mg34=.4,mg42=.25,gw34=.62,leig18=7.5,pak36=5.73,pak38=10.6,pak40=12,pak43=26,lefh18=16.4,sfh18=40,heavy=90,flak38=7,flak36=36,pz2=52.64,pz38t=62,pz3=96.2,pz3h=99,pz3l=103.2,pz4=103.5,pz4l=116,panther=130,tiger=300,tiger2=321.5,stug3=91,stug40=96,marder=65,jpz38=72,sdkfz251=26,sdkfz7=30,opel=9.5,bf109=86,fw190=125,me262=150,bf110=190,he111=265.7,do17=250,ju88=290,ju87=131.2,ju52=163,trainer=52,uboat=3600,destroyer=13000,loco=170,wagon=6)
M={
'1939-09':dict(k98k=84227,mg34=3273,gw34=788*2,leig18=88,pak36=307,lefh18=123,sfh18=48,heavy=26,flak38=450,flak36=55, pz2=4,pz38t=30,pz3=40,pz4=12,sdkfz251=85, sdkfz7=350,opel=4600, bf109=112,bf110=39,he111=113,do17=60,ju88=17,ju87=33,ju52=36,trainer=280, uboat=5,destroyer=2.4, loco=140,wagon=2300),
'1940-01':dict(k98k=100800,mg34=4100,gw34=970*2,leig18=84,pak36=283,lefh18=129,sfh18=46,heavy=36,flak38=610,flak36=86, pz2=1,pz38t=6,pz3=36,pz4=10,stug3=3,sdkfz251=75, sdkfz7=500,opel=5250, bf109=139,bf110=90,he111=63,do17=29,ju88=175,ju87=50,ju52=32,trainer=280, uboat=9,destroyer=2.4, loco=140,wagon=2350),
'1940-04':dict(k98k=108900,mg34=4500,gw34=1000*2,leig18=92,pak36=275,pak38=10,lefh18=146,sfh18=54,heavy=36,flak38=600,flak36=97, pz2=2,pz38t=27,pz3=72,pz4=21,stug3=11,sdkfz251=75, sdkfz7=500,opel=5250, bf109=139,bf110=90,he111=63,do17=29,ju88=185,ju87=50,ju52=32,trainer=300, uboat=11,destroyer=2.4, loco=140,wagon=2350),
'1940-06':dict(k98k=113000,mg34=5150,gw34=900*2,leig18=104,pak36=200,pak38=45,lefh18=113,sfh18=50,heavy=33,flak38=500,flak36=118, pz2=2,pz38t=31,pz3=20,pz3h=74,pz4=30,stug3=23,sdkfz251=85, sdkfz7=570,opel=5280, bf109=139,bf110=88,he111=63,do17=20,ju88=185,ju87=50,ju52=32,trainer=300, uboat=16,destroyer=2.2, loco=145,wagon=2700),
'1940-10':dict(k98k=114000,mg34=5600,gw34=850*2,leig18=105,pak36=160,pak38=96,lefh18=115,sfh18=58,heavy=33,flak38=390,flak36=125, pz2=5,pz38t=42,pz3h=105,pz4=32,stug3=30,sdkfz251=100, sdkfz7=600,opel=5280, bf109=175,bf110=80,he111=68,do17=22,ju88=195,ju87=48,ju52=35,trainer=270, uboat=18,destroyer=2.2, loco=150,wagon=3000),
'1941-01':dict(k98k=122000,mg34=7900,gw34=1200*2,leig18=152,pak36=145,pak38=150,lefh18=123,sfh18=53,heavy=36,flak38=800,flak36=145, pz2=15,pz38t=55,pz3h=140,pz4=36,stug3=43,sdkfz251=130, sdkfz7=700,opel=5300, bf109=248,bf110=65,he111=79,do17=24,ju88=226,ju87=42,ju52=42,trainer=230, uboat=20,destroyer=2.2, loco=160,wagon=3700),
'1941-07':dict(k98k=89000,mg34=5300,gw34=530*2,leig18=116,pak36=60,pak38=200,lefh18=70,sfh18=30,heavy=27,flak38=720,flak36=197, pz2=24,pz38t=62,pz3h=165,pz4=44,stug3=48,sdkfz251=140, sdkfz7=770,opel=5150, bf109=215,fw190=36,bf110=50,he111=79,do17=24,ju88=226,ju87=42,ju52=42,trainer=230, uboat=20,destroyer=2, loco=160,wagon=3800),
'1941-10':dict(k98k=74000,mg34=4400,gw34=230*2,leig18=87,pak36=14,pak38=243,lefh18=37,sfh18=20,heavy=21,flak38=680,flak36=205, pz2=24,pz38t=62,pz3h=170,pz4=46,stug3=54,sdkfz251=140, sdkfz7=770,opel=5150, bf109=215,fw190=36,bf110=50,he111=79,do17=24,ju88=226,ju87=42,ju52=42,trainer=230, uboat=20,destroyer=2, loco=160,wagon=3800),
'1942-01':dict(k98k=95800,mg34=6500,mg42=300,gw34=1546,leig18=140,pak38=370,pak40=180,lefh18=100,sfh18=53,heavy=30,flak38=1290,flak36=290, pz2=20,pz38t=16,pz3l=205,pz4=20,pz4l=60,stug40=66,marder=100,sdkfz251=230, sdkfz7=900,opel=6770, bf109=222,fw190=160,bf110=48,he111=111,do17=47,ju88=258,ju87=80,ju52=48,trainer=300, uboat=23,destroyer=1.6, loco=220,wagon=5070),
'1942-10':dict(k98k=110000,mg34=6500,mg42=3000,gw34=1900,leig18=180,pak38=250,pak40=450,lefh18=180,sfh18=60,heavy=36,flak38=1700,flak36=390, pz3l=165,pz4l=120,panther=20,tiger=20,stug40=130,marder=120,sdkfz251=350, sdkfz7=1100,opel=7800, bf109=330,fw190=240,bf110=55,he111=115,do17=48,ju88=260,ju87=110,ju52=65,trainer=420, uboat=25,destroyer=1.4, loco=330,wagon=5300),
'1943-06':dict(k98k=170000,mg34=5000,mg42=10000,gw34=2300,leig18=250,pak40=950,pak43=110,lefh18=400,sfh18=100,heavy=50,flak38=1950,flak36=520, pz4l=270,panther=190,tiger=60,stug40=290,marder=230,sdkfz251=700, sdkfz7=1500,opel=9100, bf109=560,fw190=290,bf110=66,he111=117,do17=55,ju88=265,ju87=139,ju52=86,trainer=450, uboat=21,destroyer=1.2, loco=430,wagon=5500),
'1944-01':dict(k98k=190000,mg34=5000,mg42=18000,gw34=2450,leig18=450,pak40=970,pak43=170,lefh18=740,sfh18=200,heavy=60,flak38=1700,flak36=640, pz4l=280,panther=330,tiger=80,tiger2=3,stug40=480,marder=140,jpz38=60,sdkfz251=1000, sdkfz7=800,opel=8000, bf109=1067,fw190=620,bf110=20,he111=63,ju88=250,ju87=84,ju52=37,trainer=540, uboat=19,destroyer=1, loco=330,wagon=4000),
'1944-07':dict(k98k=190000,mg34=5000,mg42=20000,gw34=2450,leig18=600,pak40=970,pak43=200,lefh18=780,sfh18=230,heavy=60,flak38=1500,flak36=600, pz4l=220,panther=340,tiger=40,tiger2=40,stug40=520,marder=60,jpz38=280,sdkfz251=900, sdkfz7=500,opel=6000, bf109=1200,fw190=700,me262=100,ju88=150,ju87=20,ju52=20,trainer=350, uboat=18,destroyer=.8, loco=250,wagon=3600),
}
# Pieces by month: the rows above, scaled so that every sourced series of history.tsv is met over its period, by kind and in all.
KIND=dict(k98k='rifle',mg34='mg',mg42='mg',pak36='at_gun',pak38='at_gun',pak40='at_gun',pak43='at_gun',lefh18='field_gun',sfh18='heavy_howitzer',flak36='flak_heavy',pz3='medium_tank',pz3h='medium_tank',pz3l='medium_tank',pz38t='medium_tank',panther='medium_tank',pz4='support_tank',pz4l='support_tank',stug3='assault_gun',stug40='assault_gun',sdkfz7='tractor',opel='truck',bf109='fighter',fw190='fighter',me262='fighter',he111='bomber',do17='bomber',ju88='bomber',ju87='dive_bomber',loco='locomotive',wagon='wagon')
DES={l.split('\t')[0]:l.split('\t')[2] for l in open(sys.argv[1]+'/designs.tsv') if l[0]!='#'}
KIND={k:DES.get(k,v) for k,v in KIND.items()}
TANKS='pz2 pz38t pz3 pz3h pz3l pz4 pz4l panther tiger tiger2 stug3 stug40 marder jpz38'.split(); PLANES='bf109 fw190 me262 bf110 he111 do17 ju88 ju87 ju52 trainer'.split()
def mon(m): y,k=m.split('-')[:2]; return (int(y)-1939)*12+int(k)-9
HIST=[l.rstrip('\n').split('\t') for l in open(sys.argv[1]+'/history.tsv') if l[0]!='#' and not l.startswith('series')]
NM=68; dates=sorted(M); P={}
for m in range(NM):
    q=M[[d for d in dates if mon(d)<=m][-1]]
    for k,v in q.items(): P.setdefault(k,[0]*NM)[m]=float(v)
def group(s): return TANKS if s=='tanks' else PLANES if s=='aircraft' else [k for k,x in KIND.items() if 'kind.'+x==s]
kinds=sorted([(h[0],mon(h[1]),mon(h[2]),float(h[3])) for h in HIST if h[0] in ('tanks','aircraft') or h[0].startswith('kind.') and h[0]!='kind.submarine'],key=lambda x:x[0] in ('tanks','aircraft'))
for sweep in range(80):
    for s,a0,b0,v in kinds:
        ks=[k for k in group(s) if k in P]
        got=sum(P[k][m] for k in ks for m in range(a0,min(b0,NM-1)+1))/(b0-a0+1)
        if got:
            for k in ks:
                for m in range(a0,min(b0,NM-1)+1): P[k][m]*=v/got
for s,a0,b0,v in kinds:
    ks=[k for k in group(s) if k in P]; got=sum(P[k][m] for k in ks for m in range(a0,min(b0,NM-1)+1))/(b0-a0+1)
    if abs(got/v-1)>.03: print('mix misses',s,a0,b0,v,round(got,1))
new={'1939-09':dict(ju88=2),'1940-01':dict(ju88=1.8,stug3=3),'1940-04':dict(ju88=1.35,stug3=2.2,pak38=2.8),'1940-06':dict(ju88=1.2,stug3=1.6,pak38=1.9,pz3h=1.45),'1940-10':dict(pak38=1.6,stug3=1.3,pz3h=1.2,ju88=1.1),'1941-01':dict(pak38=1.4,stug3=1.15,pz3h=1.08,ju88=1.05),'1941-07':dict(pak38=1.15,fw190=1.6),'1941-10':dict(pak38=1.1,fw190=1.4)}   # a new model takes more work at first
C.append('Models: the pieces of history.tsv, by month, at their price, in marks a month. How a kind divides between its models, and models without a series of their own, are ours. Until 1941 new models weigh more, for the extra work of the first pieces')
was={}
def name(m): y=1939+(m+8)//12; return f'{y}-{(m+8)%12+1:02d}-01'
for m in range(NM):
    d=[x for x in dates if mon(x)<=m][-1]
    for k in sorted(P):
        v=round(P[k][m]*Pr[k]*new.get(d,{}).get(k,1))
        if P[k][m]>0: v=max(1,v)
        if k in was and (was[k]==v or (v and was[k] and abs(v/was[k]-1)<.004)): continue
        if v==0 and k not in was: continue
        c(name(m),'mix.'+k,v,'history.tsv' if k in KIND or k in TANKS or k in PLANES else O); was[k]=v
c('1939-09-01','mix.civil',1)
w('choices_history.tsv',"What Germany decided, month by month, so that the run follows history. Keys as nation::set() knows them; a value holds until the next one.\nsource \"fit\": found by out/economy --fit, which looks for the shares of steel and factory floor that give the output of history.tsv; not evidence of anything by themselves.",['date','key','value','unit','source','note'],C)
