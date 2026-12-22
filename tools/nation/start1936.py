# Writes data/nation/1936-01-01/ from data/nation: what is different on 1 January 1936, with the record of the years before the war (facts36.py). Run by make, last: it reads the files of the war, the fitted shares among them.
import os,sys,re,datetime
D=sys.argv[1]+'/'; T=D+'1936-01-01/'; os.makedirs(T,exist_ok=True)
O='ours'
def read(n):
    L=[l.rstrip('\n') for l in open(D+n)]; rows=[l.split('\t') for l in L if l and l[0]!='#']; return rows[0],[dict(zip(rows[0],r+['']*(len(rows[0])-len(r)))) for r in rows[1:]]
def w(n,head,cols,rows):
    with open(T+n,'w') as f:
        for l in head.strip().split('\n'): f.write('# '+l+'\n')
        f.write('\t'.join(cols)+'\n')
        for r in rows:
            if isinstance(r,str): f.write('# '+r+'\n'); continue
            if isinstance(r,dict): r=[r.get(c,'') for c in cols]
            r=list(r)+['']*(len(cols)-len(r)); assert len(r)==len(cols),(n,r); f.write('\t'.join('' if x is None else str(x) for x in r)+'\n')
# ---- start: the war's file with other figures, and what only peace needs
h,st=read('start.tsv')
new={ # key: value, source, confidence, note
'stock.coal':(12000,O,'low','Invented'),'ore_flow':(0,O,'low','As much as came in the month before: the works run by what comes'),'ore_days':(450,O,'low','They do not empty their yards: in 1937 they stood still in part with two months of ore lying there'),
'stock.ore':(1900,O,'low','Iron content; 2.5 Mt at the end of 1938 (LONG_STEEL). What lay there in 1936 is ours: so much that want of ore holds the works back in 1937, as it did'),
'stock.steel':(500,O,'low','Invented'),'stock.copper':(60,O,'low','Three months of use: ours'),'stock.aluminium':(15,O,'low','Two months of output: ours'),
'stock.rubber':(15,O,'low','Two months of use: ours'),'stock.explosive':(10,O,'low','Invented'),'stock.avgas':(45,O,'low','Invented: the reserve was bought in the years after'),
'stock.petrol':(260,O,'low','Invented'),'stock.diesel':(130,O,'low','Invented'),'stock.fueloil':(180,O,'low','Invented'),'stock.grain':(17000,O,'low','Invented: the harvest of 1935 was poor'),
'shells.small':(20,O,'low','Invented: what the army of 100,000 had, and two years of new output'),'shells.light':(18,O,'low',''),'shells.heavy':(12,O,'low',''),'shells.armour':(2,O,'low',''),'shells.flak':(3,O,'low',''),'shells.bombs':(4,O,'low',''),
'capacity.mines':(19300,'SJB39','medium','Hard coal equivalent: ours, from coke and briquettes of 1936 against 1938 (35.8 and 43.6 Mt; 36.1 and 44.1) and 1939/40'),
'capacity.oremines':(180,'LONG_STEEL','high','Iron content: 2.26 Mt in 1936'),
'ore_per_steel':(600,'LONG_STEEL','medium','(Imports and ore dug) over steel: 0.57, 0.62 and 0.61 in 1936 to 1938'),'capacity.steelworks':(1930,'MURRAY','medium','In 1937 the works ran at 83 per cent for want of ore (MURRAY): 19.4 Mt made (SJB39), 23.3 Mt a year at full work'),
'capacity.synthetic':(42,'PW_FUEL','low','1.6 Mt in 1938 with benzol; how much of it stood in 1936 is ours'),'capacity.refinery':(150,O,'low',''),
'capacity.buna':(0.1,O,'low','A trial plant: 1 kt in the year'),'capacity.smelters':(7.4,'SJB39','high','97.2 kt in 1936, 70.8 in 1935 by our interpolation'),
'capacity.powder':(5,O,'low','Invented'),
'floor.ammo':(38,O,'low','How the metal industries divide in 1936 is ours, from what was made'),'floor.guns':(14,O,'low',''),'floor.tanks':(5,O,'low',''),'floor.trucks':(34,O,'low',''),'floor.planes':(36,O,'low',''),'floor.ships':(30,O,'low',''),'floor.rail':(20,O,'low',''),'floor.civil':(560,O,'low',''),
'men.farm':(4350,'SJB39','low','Old Reich. 16.19 million insured workers and employees at the end of January 1936, 5.15 million of them women; with farm families and people who work for themselves by our reckoning'),
'men.base':(1050,O,'low',''),'men.arms':(2150,O,'low',''),'men.build':(700,O,'low','In winter'),'men.transport':(1620,O,'low',''),'men.civil':(7550,O,'low',''),
'women.farm':(4750,O,'low',''),'women.base':(80,O,'low',''),'women.arms':(370,O,'low',''),'women.build':(10,O,'low',''),'women.transport':(85,O,'low',''),'women.civil':(6400,O,'low',''),
'service.army':(480,O,'low','Thousands; the class of 1914 had come in November 1935'),'service.air':(90,O,'low',''),'service.navy':(34,O,'low',''),
'export_steel':(230,O,'low','A month, finished'),'coal_export':(3300,'LONG_STEEL','low','Like 1937 and 1938'),'coal_power':(5700,O,'low',''),'coal_homes':(4100,O,'low',''),
'wagons':(590000,O,'low',''),'locomotives':(21600,O,'low',''),'loads_army':(150000,O,'low',''),'loads_industry':(720000,O,'low',''),'loads_food':(900000,O,'low',''),
'transport_workers':(1880,O,'low',''),'civil_workers':(14300,O,'low','Old Reich'),'farm_workers':(9100,O,'low','Old Reich'),'cohort_fit':(340,O,'low','Old Reich'),
'grain_need':(2080,O,'low','67 million people'),'harvest':(26300,O,'low','Old Reich'),'civil_goods_1939':(320000,O,'low',''),'copper_civil':(12,O,'low',''),'rubber_civil':(4.4,O,'low','82.7 kt were imported in 1936 (SJB37)'),
'copper_home':(7.5,'SJB39','low','Mines and scrap'),
'trained_reserve':(20000,O,'low',''),'recruits_in_training':(60000,O,'low',''),'new_men':(9000,O,'low',''),
'petrol_home_army':(5,O,'low',''),'diesel_home_army':(1.5,O,'low',''),'petrol_air_force':(3,O,'low',''),'avgas_training':(4,O,'low',''),'fueloil_navy':(14,O,'low',''),'diesel_navy':(2,O,'low',''),
'petrol_civil':(172,O,'low','2,400 kt a year before the war (USSBS_OIL), less in 1936'),'diesel_civil':(103,O,'low',''),'upkeep_steel':(110,O,'low',''),
'squadrons_fighters':(300,O,'low',''),'squadrons_heavy_fighters':(0,O,'low',''),'squadrons_bombers':(500,O,'low',''),'squadrons_dive_bombers':(60,O,'low',''),'squadrons_transports':(150,O,'low',''),
}
units={r['key']:r['unit'] for r in st}
out=[]
for r in st:
    if r['key'] in new:
        v,src,conf,note=new.pop(r['key']); r=dict(r,value=v,source=src,confidence=conf,note=note)
    out.append(r)
assert not new,new
only=[('idle',2508,'thousand','SJB39','high','Unemployed at the end of December 1935; 1,592,655 in the mean of 1936, 912,312 of 1937, 429,461 of 1938'),
('reserve',1450,'thousand',O,'low','Soldiers of the war of 1914 who are not yet 45 and can be spared'),('reserve_served',150,'thousand','OOB','low','Volunteers of the Reichswehr and of 1933 to 1935: 100,000 to 200,000 (armies_1936.tsv)'),('officers',9900,'','OOB','medium','6,553 regular ones on 15 October 1935, 3,073 recalled old ones on 1 November (officers.tsv)'),('reserve_officers',44000,'',O,'low','Officers of the old war who have reported again; 48,756 of the reserve in August 1939 (OOB)'),('cadets',1600,'','OOB','high','A year; two years to a commission'),('officers_other',155,'',O,'low','A month. 65 are old officers recalled: 3,073 in 1935, 6,009 in 1939 (OOB). 90 come from the ranks, the police and the special branches: ours, from what is left between the counts of 1935 and 1937'),('officers_lost',17,'','OOB','high','200 a year'),('officers_of_class',35,'',O,'low','Of a thousand men who go home, those who become officers of the reserve'),('officers_joined',29,'','OOB','medium','Of a thousand soldiers of an annexed country: 1,600 of the 55,000 of Austria'),('officers_peace',44,'','OOB','high','Of a thousand men: the General Staff\'s reckoning of June 1936, 33,950 for 763,000'),('officers_war',22,'','OOB','high','The mobilisation plan had 99,000 for 4,556,000'),('winter_build',800,'',O,'low','Thousandths of the building that stops in the hardest frost: from the unemployed of January and July (SJB39)'),('trades_hire',35,'',O,'low','Thousandths of those without work'),('aircraft_worn',32,'',O,'low','Thousandths of the combat aircraft that crash or are worn out in a month of peace'),('aircraft_retired',45,'',O,'low','And of a model no longer built that go to the schools'),('fit_least',450,'','MURRAY','medium','Thousandths of the combat aircraft that fly without any spares: so that a tenth of the works on spares gives the 57 in a hundred of August 1938'),('peace_strength',680,'','OOB','medium','Thousandths of its war establishment that a division has in peace: strength_pct of units_1936-01-01.tsv'),('ration_at',1100,'',O,'low','Steel is rationed when for two months a tenth more is ordered than there is, thousandths'),('winter_other',18,'',O,'low','Of a thousand men in other trades, who loses his work in a month of the hardest frost'),('hired_of',9,'',O,'low','One of so many who look for work fits what is offered in a month'),('export_free',90,'',O,'low','Thousandths of the exports that are paid in free currency. 6 to 7 per cent of all trade in 1935 (FRUS35), and sterling under the payments agreement with Britain; ours'),('export_dumped',1000,'',O,'low','What each mark more of it costs'),('free_metals',300,'',O,'low','Thousandths that only free currency buys: nickel, tin, tungsten'),('free_food',90,'',O,'low','Fats and fodder from overseas'),('free_fibres',90,'',O,'low','American cotton, Australian wool'),('free_rest',40,'',O,'low',''),('swap_dearer',1250,'',O,'low','What costs a mark abroad costs so much in clearing, thousandths'),('swap_food',700,'',O,'low','Thousandths that can be had in clearing instead'),('swap_fibres',500,'',O,'low',''),('swap_ore',300,'',O,'low',''),('swap_oil',200,'',O,'low','Romania sells more, at a price'),('swap_metals',300,'',O,'low',''),('swap_rubber',100,'',O,'low',''),('swap_rest',800,'',O,'low',''),('class_serving',250,'thousand',O,'low','The class of 1914, called up in November 1935'),('class_age',2,'',O,'low','Months it has served'),
('exchange',87.7,'MRM','RITSCHL','high','Gold and foreign exchange of the Reichsbank at the end of 1935; 72.2, 76.3 and 76.2 at the end of the next three years'),('exchange_kept',72,'MRM',O,'low','What the Reichsbank will not touch'),
('abroad_metals',26,'MRM',O,'low','Metals and ores the rules do not follow, a month: from 478 million for ores and metals in 1936, less iron ore and copper (SJB37)'),
('abroad_food',118,'MRM','SJB39','medium','1,499 million for food in 1936 less 44 for grain'),('abroad_fibres',118,'MRM','SJB39','medium','1,208 million in 1936 for textile raw materials, yarn, hides and timber: 101 a month, and more was wanted'),
('abroad_rest',68,'MRM',O,'low','What is left of 4,218 million'),
('abroad_grows',420,'',O,'low','How much more is wanted from abroad when all have work, thousandths: imports rose by 29 per cent in 1937'),('soldier_costs',330,'',O,'low','Reichsmark a month for a man: pay, food, clothing, quarters'),('fort_costs',2700,'',O,'low','Reichsmark of work for the forces with each tonne of steel for building: barracks, airfields, later the Westwall'),
('credit',260,'MRM',O,'low','What savings banks, insurance and the money market take up a month without prices moving'),('price_weight',30000000,'',O,'low','')]
fact={'thousand':1,'MRM':1}
war=['export_steel','rubber_civil','copper_civil','copper_home','coal_export','coal_power','coal_homes','loads_army','loads_industry','loads_food','petrol_home_army','diesel_home_army','petrol_air_force','avgas_training','fueloil_navy','diesel_navy','petrol_civil','diesel_civil','upkeep_steel','civil_goods_1939','new_men','ore_per_steel']+[r['key'] for r in st if r['key'].startswith('squadrons_')]
war+=['ore_flow','ore_days']
for r in read('start.tsv')[1]:
    if r['key'] in war: only.append(('war.'+r['key'],r['value'],r['unit'],r['source'],r['confidence'],'Once war has come: ../start.tsv'))
for r in read('start.tsv')[1]:
    if r['key'] in('capacity.powder','capacity.synthetic'): only.append(('norm.'+r['key'][9:],r['value'],r['unit'],r['source'],r['confidence'],'The works of 1939, by which hands and fertiliser are measured: ../start.tsv'))
for k,v,u,s,c,n in only: out.append(dict(key=k,value=v,unit=u,source=s,confidence=c,note=n))
w('start.tsv',"Germany on 1 January 1936. The rules and their constants are those of the war (../start.tsv); this file has them all, with the figures of 1936 where they differ.\nSources: ../sources.tsv; ours marks figures we made up, most of them by scaling what stood in 1939 to what was made in 1936.",h,out)
# ---- models
h,ds=read('designs.tsv')
frm={'opel':'1933-01','loco':'1930-01','wagon':'1930-01','flak38':'1934-01','sdkfz7':'1934-01','pz3':'1937-05','pz4':'1937-10','sdkfz251':'1935-01','destroyer':'1934-01','pz35t':'1939-03'}
have={'k98k':(40000,420000),'mg34':(500,12000),'gw34':(100,900),'leig18':(20,500),'pak36':(80,1000),'lefh18':(20,420),'sfh18':(10,200),'heavy':(5,80),'flak38':(30,700),'flak36':(5,220),'pz1':(0,480),'sdkfz251':(0,120),'sdkfz7':(20,500),'opel':(500,17000),'ju52':(10,330),'trainer':(200,1700),'uboat':(0,14),'destroyer':(0,8)}
for r in ds:
    r['from']=frm.get(r['id'],r['from']); s,f=have.get(r['id'],(0,0)); r['stock'],r['fielded']=s,f
    if s or f: r['note']='Pieces on 1 January 1936: ours. '+r['note'] if r['id']!='uboat' else '14 boats were in commission at the end of 1935 (data/oob/submarines.tsv)'
base={r['id']:r for r in ds}
def old(i,name,kind,frm,price,steel,al,st_,fl): ds.append(dict(base['bf109'],id=i,name=name,kind=kind,**{'from':frm},price_rm=price,steel_kg=steel,aluminium_kg=al,stock=st_,fielded=fl,learn=0,source=O,note='A model of before 1937, all of its figures ours'))
old('ar68','He 51 and Ar 68','fighter','1933-01',45000,3800,900,10,230); old('do23','Do 23 and Ju 86','bomber','1934-01',170000,11500,6500,10,270); old('hs123','Hs 123','dive_bomber','1936-01',70000,5500,1700,0,30)
w('designs.tsv',"Models, as in ../designs.tsv, with the pieces of 1 January 1936 and those that were built before the war's models.",h,ds)
# ---- regions
h,rg=read('regions.tsv')
cap39={r['key'][9:]:float(r['value']) for r in read('start.tsv')[1] if r['key'].startswith('capacity.')}
pl=['mines','oremines','steelworks','synthetic','refinery','buna','smelters','powder','floor']
aus=dict(mines=3,oremines=125,steelworks=28,synthetic=0,refinery=25,buna=0,smelters=25,powder=5,floor=38)      # thousandths of 1939
sud=dict(mines=40,oremines=0,steelworks=3,synthetic=0,refinery=0,buna=0,smelters=0,powder=5,floor=14)
R=[]
for r in rg:
    if r['held']=='1000' and not r['taken_from']:
        if r['id']=='south':
            for p in pl: r[p]=max(0,int(r[p])-aus[p])
            r['name']='Bavaria'
        if r['id']=='silesia':
            for p in pl: r[p]=max(0,int(r[p])-sud[p])
    R.append(r)
home=[r for r in R if r['held']=='1000' and not r['taken_from']]
for p in pl:
    s=sum(int(r[p]) for r in home); done=0
    for r in home: r[p]=int(r[p])*1000//s; done+=r[p]
    home[3][p]+=1000-done
for r in R:
    if r['id'] in('saar',): r['working']=1000
    if r['id']=='bohemia': r['held']=r['working']=0; r['taken_from']='Czechoslovakia'
def reg(i,n,d,note): return dict(id=i,name=n,held=0,working=0,own_ore=0,source=O,note=note,taken_from='',**{p:d[p] for p in pl})
R+= [dict(reg('austria','Austria',aus,'Ore of the Erzberg, steel of Donawitz; shares ours'),taken_from='Austria, annexed'),dict(reg('sudeten','Sudeten lands',sud,'Brown coal, textiles, glass; shares ours'),taken_from='Czechoslovakia, by the Munich agreement')]
s36={r['key']:float(r['value']) for r in out if r['key'].startswith(('capacity.','floor.'))}
f39=sum(float(r['value']) for r in read('start.tsv')[1] if r['key'].startswith('floor.'))
for p in pl:
    k=(f39/sum(v for q,v in s36.items() if q.startswith('floor.'))) if p=='floor' else cap39[p]/s36['capacity.'+p]
    for r in R:
        if r not in home: r[p]=min(30000,round(int(r[p])*k))
w('regions.tsv',"Where the plants are, as in ../regions.tsv: thousandths of the old Reich's plants, so the first eight rows add up to 1000. Austria, the Sudeten lands and the Czech lands are there to be held, if it comes to that; their shares, and those of the conquests of the war, are larger here because the plants of 1936 they are measured by were fewer.",h,R)
# ---- routes: with prices in foreign exchange
h,rt=read('routes.tsv')
price={'ore':18.2,'copper':449,'aluminium':1100,'rubber':800,'petrol':62,'diesel':46,'fueloil':30,'avgas':130,'grain':95}
hh=h[:h.index('pay')]+['price','free']+h[h.index('pay'):]
months=['jan','feb','mar','apr','may','jun','jul','aug','sep','oct','nov','dec']
def flat(r,v):
    for m in months: r[m]=v
RT=[]
for r in rt:
    r['price']=price[r['good']]; i=r['id']; r['free']={'africa_ore':800,'overseas_oil':900,'overseas_diesel':900,'overseas_copper':400,'overseas_rubber':450}.get(i,0)
    if i in('norway_ore','spain','blockade_run','transsib') or i.startswith('soviet'): r['open']=0 if not i.startswith('soviet') and i not in('transsib',) else r['open']
    if i=='africa_ore': flat(r,107); r['open']=1; r['note']='Spain, Norway, North Africa, Newfoundland and others; LONG_STEEL: 1.29 Mt of iron in 1936'
    if i=='minette': flat(r,185); r['open']=1; r['note']='LONG_STEEL: 2.06 Mt of iron from France and 0.17 from Luxemburg in 1936'
    if i=='overseas_oil': flat(r,78); r['open']=1; r['note']='3,235 kt of fuels and lubricants came in 1936, 851 of them from Romania (SJB37)'
    if i=='overseas_diesel': flat(r,52); r['open']=1
    if i=='overseas_copper': flat(r,21); r['open']=1; r['note']='195 kt of copper and 48 in ore in 1936 (SJB37); more was wanted'
    if i=='overseas_rubber': flat(r,9.0); r['open']=1; r['note']='82.7 kt in 1936 (SJB37), 92 in 1938'
    if i.startswith('romania'): 
        for m in months: r[m]=round(float(r[m])*.62,1)
    if i=='danube':
        for m in months: r[m]=round(float(r[m])*.8)
    RT.append(r)
w('routes.tsv',"What comes in, as in ../routes.tsv, before the blockade. price: Reichsmark a tonne in foreign exchange, for ore by its iron: values and weights of 1936 (SJB37). free: thousandths that must be paid in free currency; the rest is goods against goods; ours. As much comes as is paid for (../../../src/nation/peace.cpp).",hh,RT)
# ---- curves: the war's, and the years before
h,cv=read('curves.tsv')
C=[]
def cur(i,pts,unit,src,note=None):
    for k,(m,v) in enumerate(pts): C.append((i,m,v,unit,src,note if k==0 else ''))
cur('exports',[('1936-01',410),('1936-07',432),('1937-01',500),('1937-09',575),('1938-01',515),('1938-07',478),('1939-01',470),('1939-08',480)],'MRM','SJB39','4,768 million in 1936, 5,911 in 1937, 5,257 in 1938 (RITSCHL for the balance); months ours, and a little more than that, for they lose something when fibres and steel are short')
cur('invisibles_free',[('1936-01',-3),('1936-12',-3),('1937-01',-62),('1937-12',-62),('1938-01',-12),('1939-08',-12)],'MRM',O,'How the invisibles divide between free currency and clearing: ours, so that what was sold abroad in 1937 paid the debts of that year')
cur('labour_service',[('1936-01',208),('1936-07',205),('1937-07',251),('1938-07',293),('1939-07',347)],'thousand','SJB39','Men in the labour service at mid-year, p. 654')
cur('invisibles',[('1936-01',-44),('1936-12',-44),('1937-01',-40),('1937-12',-40),('1938-01',-55),('1939-08',-55)],'MRM','RITSCHL','In clearing, with ../invisibles_free the whole. Interest, clearing debts, freight and what is not explained: exports less imports, less what the reserve moved and what was sold of holdings abroad')
cur('income',[('1936-01',330),('1937-01',480),('1938-01',620),('1939-01',800),('1939-08',900)],'MRM',O,'What taxes left for the forces; the rest of 9.0, 10.85 and 15.5 thousand million (GHDI) was Mefo bills and loans')
first={}
for r in cv:
    if r['id'] not in first:
        first[r['id']]=r
C.append(('route.lulea','1936-01','620','','LONG_STEEL','4.95 Mt of iron from Sweden in 1936, 5.45 in 1937, 5.40 in 1938')); C.append(('route.lulea','1937-01','740','','LONG_STEEL','')); C.append(('route.lulea','1939-08','740','','LONG_STEEL',''))
for m,v in(('1936-01',1000),('1936-12',1000),('1937-06',1350),('1938-06',2200),('1939-08',2200)): C.append(('route.africa_ore',m,v,'','LONG_STEEL','Other ore than Swedish and French: 1.29, 1.89 and 2.35 Mt of iron, 1936 to 1938; what was brought in on top of it is ours' if m=='1936-01' else ''))
C.append(('foreign','1936-01','200','thousand',O,'Foreign workers in peace: 381,000 in the spring of 1939; free to leave, most of them')); C.append(('foreign','1938-12','300','thousand',O,''))
C.append(('harvest','1935-08','930','',O,'')); C.append(('harvest','1936-08','960','',O,'')); C.append(('harvest','1937-08','960','',O,'')); C.append(('harvest','1938-08','1080','',O,'Good harvests in 1938 and 1939 (DHM)'))
for y in (1936,1937,1938,1939):
    for m,v in (('01',940),('03',980),('04',1000),('11',1000),('12',960)): C.append(('rail_weather',f'{y}-{m}' if not(y==1939 and m in('11','12')) else None,v,'',O,''))
C=[c for c in C if c[1]]
key=lambda m:int(m[:4])*12+int(m[5:7])
rows=[list(c) for c in C]+[[r[k] for k in h] for r in cv if True]
order=[]
for r in rows:
    if r[0] not in order: order.append(r[0])
seen=set(); R2=[]
for i in order:
    pts=sorted([r for r in rows if r[0]==i],key=lambda r:key(r[1]))
    last=None
    for p in pts:
        if p[1]==last: continue
        last=p[1]; R2.append(p)
w('curves.tsv',"What changes with the calendar: the war's (../curves.tsv) and the years before it.",h,R2)
# ---- divisions
h,ty=read('types.tsv')
n36={'infantry':(17000,5000,24,'rifle=12000 mg=420 mortar=60 infantry_gun=20 at_gun=36 field_gun=24 heavy_howitzer=12 truck=430 tractor=20'),'panzer':(12000,0,3,'rifle=5500 mg=350 mortar=30 at_gun=36 field_gun=24 truck=1400 tractor=100 carrier=60 light_tank=290')}
for r in ty:
    if r['id'] in n36: r['men'],r['horses'],r['start'],r['equipment']=n36[r['id']]; r['source']='OOB'; r['note']='As data/oob/division_types_1936.tsv has them; small arms ours'
    else: r['start']=0
    r['wave']={'reserve':1,'landwehr':2,'static':2}.get(r['id'],0)
    if r['id']=='flak': r['start']=3
    if r['id']=='corps': r['start']=6
    if r['id']=='mountain': r['start']=0
w('types.tsv',"Kinds of division, as in ../types.tsv, and how many there are on 1 January 1936.\nwave: divisions that in peace are only weapons in a store and names on a list. At mobilisation the reserve fills them: 1 with men who have served first, 2 with the older ones first.",h[:h.index('source')]+['wave']+h[h.index('source'):],ty)
h,es=read('establishments.tsv')
for r in es: r['start']=0
ren={'1939-08-01':{'infantry':'1938-10-01','reserve':'1936-01-01','landwehr':'1936-01-01','static':'1936-01-01','mountain':'1936-01-01','motor':'1937-10-01','light':'1937-10-01','panzer':'1938-10-01'}}
for r in es:
    f=ren.get(r['from'],{}).get(r['type'])
    if f: r['from']=f
w('establishments.tsv',"Patterns of divisions, as in ../establishments.tsv. Those of 1936 stand in types.tsv until the first of their kind here comes into use.",h,es)
# ---- plants on the way
P=[(p,f'{1936+(m//12)}-{m%12+1:02d}',v,'kt',s,'low',n) for p,m,v,s,n in
 [('synthetic',5,10,O,'Works begun in 1934 and 1935: Leuna, Boehlen, Magdeburg, Scholven'),('synthetic',11,14,O,None),('synthetic',17,14,O,None),('smelters',4,1.2,O,None),('smelters',9,1.2,O,None),('smelters',15,1.2,O,None),('powder',4,1.2,O,None),('powder',9,1.5,O,None),('powder',15,1.5,O,None),('oremines',6,15,O,None),('oremines',12,20,O,None),('oremines',18,30,O,None),('oremines',22,40,O,'Salzgitter'),('buna',14,.25,O,'Schkopau')]]
w('pipeline.tsv',"Works being built on 1 January 1936.",['plant','month','amount','unit','source','confidence','note'] if False else read('pipeline.tsv')[0],[dict(zip(['plant','month','value','unit','source','confidence','note'],x)) for x in P])
# ---- events: annexations, then the war's
h,ev=read('events_history.tsv')
E=[]
def e(d,k,v,src=O,note='',needs='',frm=''): E.append(dict(date=d,key=k,value=v,source=src,note=note,needs=needs,**{'from':frm}))
for y,q in((1937,780),(1938,0)):
    for m in range(1,13):
        if q: e(f'{y}-{m:02d}-01','gain.exchange',round(q*1000/12),'RITSCHL','780 million in 1937 from securities and other holdings abroad that were sold' if m==1 else '')
e('1936-03-07','cause.held:rhineland',1,'OOB','Causes of the plan (causes.tsv), on their days; the campaign asks its governments')
E.append('Austria. What comes with a country comes if it is held, whenever that is: needs names the region')
e('1938-03-13','cause.held:austria',1,'OOB'); e('1938-03-13','region.austria',1000,'RITSCHL','A date of history; the campaign holds the region itself')
for m in range(4,13): e(f'1938-{m:02d}-01','gain.exchange',round(390*1000/9),O,'Gold and exchange of Austria\'s national bank: 78,267 kg of gold (its own history, seen as an extract), and foreign money by our guess. RITSCHL has 1,000 million from all such sources in 1938; the rest was squeezed out of people, Jews above all, and is in no sum of this economy' if m==4 else '','austria','Austria')
e('1938-03-20','gain.workers',2900,O,'Thousand men and women at work, and','austria'); e('1938-03-20','gain.men',400,O,'thousand without work','austria'); e('1938-04-01','gain.trained',55,O,'Thousand soldiers of the Austrian army','austria')
E.append('The Sudeten lands'); e('1938-10-01','cause.held:sudetenland',1,'OOB'); e('1938-10-05','region.sudeten',1000,O); e('1938-10-15','gain.workers',1450,O,'','sudeten'); e('1938-10-15','gain.men',190,'SJB39','196,076 unemployed in January 1939','sudeten')
E.append('The Czech lands'); e('1939-03-15','cause.held:prague',1,'OOB'); e('1939-03-16','region.bohemia',1000,O)
for m,v in((4,107),(5,107),(6,107)): e(f'1939-{m:02d}-01','gain.exchange',v*1000,'RITSCHL','From 321 million in 1939, the state bank of Prague: what was robbed from Jews is not counted','bohemia','Czechoslovakia')
for g,v in(('k98k',1090000),('mg34',43000),('lefh18',800),('sfh18',400),('heavy',150),('pz35t',170),('pz38t',0),('flak38',300),('flak36',200)):
    if v: e('1939-03-25','seize.'+g,v,'WP_CZECH','The Czech army\'s arms: 2,175 guns, 469 tanks, 500 anti-aircraft guns, 43,000 machine guns, 1,090,000 rifles by Hitler\'s speech; how they divide, and that half the guns are not counted as fit, is ours' if g=='k98k' else '','bohemia','Czechoslovakia')
E.append('Mobilisation, on its day in history'); e('1939-08-26','war',1,O,'The reserve is called up and trade by exchange ends')
cut=False
for r in ev:
    if r['date']>='1939-09-01' : E.append(r)
E=[x for x in E if isinstance(x,str) or not(x['key']=='region.bohemia' and x['date']>='1939-09')]
w('events_history.tsv',"What happened, as it went, for running alone: the years of peace, then the war's (../events_history.tsv).\ngain.exchange: thousands of Reichsmark. gain.workers, gain.men, gain.trained: thousands of people at work, without work, and soldiers. war: the reserve is called up. For the rest see ../events_history.tsv.",h,E)
# ---- the plan of the army: which steps of data/oob/growth_1936_1939.tsv the economy follows, and what has to be so for each
w('causes.tsv','What has to come about before a step of the plan begins, in the words of data/states, and the day on which it did. The day is only the zero from which the plan counts: in a run the governments decide.\naugustprogramme is the decision programme of choices_history.tsv; level:DE-3 is general mobilisation.',['cause','history','source'],
 [('held:rhineland','1936-03-07','OOB'),('augustprogramme','1936-08-01','OOB'),('held:austria','1938-03-13','OOB'),('held:sudetenland','1938-10-01','OOB'),('held:prague','1939-03-15','OOB')])
A='augustprogramme'
w('steps.tsv','Steps by which the army grows; the divisions of each, their parents and days are in data/oob/raising.tsv. type: of types.tsv. units: which of the step, where not all. needs: causes.tsv, all of them. turns: standing divisions that become this type.\nfirst, last: when the plan begins them, evenly between; empty: as long before the day on which each stood as it has to learn. Reserve and Landwehr divisions are begun when weapons are laid by for them.',['step','type','units','needs','turns','first','last','source','note'],[
 ('ger_21div','infantry','','','','','','OOB','The 21 divisions of 1934'),('ger_1935','infantry','ger_d*','','','','','OOB',''),('ger_1935','panzer','ger_pz*','','','','','OOB',''),
 ('ger_1936','infantry','ger_d*','','','','','OOB','Law before the first day: they come unless he stops them'),('ger_1936','mountain','ger_gb*','','','','','OOB',''),
 ('ger_rhine36','infantry','','held:rhineland','','','','OOB',''),('ger_motor','motor','ger_d2m,ger_d13m,ger_d20m,ger_d29m',A,1,'1937-07-01','','OOB','Lorries for four infantry divisions'),
 ('ger_august','light','',A,'','','','OOB',''),('ger_panzer38','panzer','ger_pz4,ger_pz5',A,'','','','OOB',''),('ger_panzer38','light','ger_le*',A,'','','','OOB',''),('ger_panzer38','panzer','ger_pz10',A+',held:prague','','','','OOB',''),
 ('ger_austria','infantry','ger_d*','held:austria','','','','OOB',''),('ger_austria','mountain','ger_gb*','held:austria','','','','OOB',''),('ger_austria','light','ger_le*','held:austria','','','','OOB',''),('ger_sudeten','infantry','','held:sudetenland','','','','OOB',''),
 ('ger_wave2','reserve','',A,'','1937-01-01','1938-06-01','ours','Years ours'),('ger_wave4','reserve','',A,'','1938-07-01','1939-07-01','ours',''),('ger_frontier','reserve','',A,'','1939-01-01','','ours',''),('ger_wave3','landwehr','',A,'','1937-10-01','1939-06-01','ours','')])
# ---- what Germany decided
h,ch=read('choices_history.tsv')
X=[]
def c(d,k,v,src=O,note=''): X.append(dict(date=d,key=k,value=v,source=src,note=note))
for r in ch:
    if r['date']=='1939-09-01' and not r['key'].startswith(('mix.','steel.','floor.','callup','raise','youngest','oldest','protect','comb','invest','release','avgas','petrol','shells.','fuel.')): c('1936-01-01',r['key'],r['value'],r['source'],r['note'])
for f,(a,l,n,z) in dict(avgas=(0,1000,0,0),petrol=(80,40,0,880),diesel=(40,10,30,920),fueloil=(0,0,700,300)).items():
    for k,v in zip(('army','air','navy','civil'),(a,l,n,z)): c('1936-01-01',f'fuel.{f}.{k}',v)
c('1936-01-01','release',45); c('1936-01-01','avgas',90); c('1937-06-01','avgas',150); c('1938-06-01','avgas',230); c('1936-01-01','petrol',560)
for k,v in zip(('small','light','heavy','armour','flak','bombs'),(260,290,280,50,60,60)): c('1936-01-01','shells.'+k,v)
c('1936-01-01','youngest',1914,'WP_CONSCR','Conscription since 16 March 1935: a class a year'); c('1936-01-01','oldest',1913); c('1936-01-01','protect',300); c('1936-01-01','comb',0)
c('1936-01-01','term',12,O,'A year with the colours'); c('1936-08-24','term',24,'WP_CONSCR','Two years by the decree of 24 August 1936')
c('1936-01-01','callup.army',19000,O,'Twelve times this many are called up in October, a class at a time; officers and sergeants who stay are among them'); c('1937-01-01','callup.army',16000); c('1938-01-01','callup.army',19000)
c('1936-01-01','callup.air',6500); c('1938-01-01','callup.air',9000); c('1936-01-01','callup.navy',1100)
c('1936-01-01','spares',100,O,'A tenth of the aircraft works, as the prices reckon'); c('1936-01-01','freeexport',90); c('1936-10-01','courses',24000,'OOB','808,000 half-trained men by August 1939 (growth_1936_1939.tsv)')
for d,n in(('1936-01-01',1600),('1937-10-01',2000),('1938-10-01',2200)): c(d,'cadets',n,'OOB','Cadets a year (officers.tsv)')
for d,m in(('1936-01-01',(14,13,3,6,34,25,5)),('1936-10-01',(18,16,4,8,28,21,5)),('1938-01-01',(18,16,4,9,30,18,5))):
    for k,v in zip(('ore','metals','rubber','oil','food','fibres','rest'),m): c(d,'abroad.'+k,v,O,'Shares of foreign exchange: the New Plan of 1934' if d=='1936-01-01' and k=='ore' else 'From the autumn of 1936 the Four Year Plan puts raw materials for arms first' if d=='1936-10-01' and k=='ore' else '')
for d,I in(('1936-01-01',dict(mines=110,oremines=30,steelworks=40,synthetic=160,refinery=20,buna=10,smelters=30,powder=30,floor=600)),('1936-11-01',dict(mines=110,oremines=40,steelworks=50,synthetic=230,refinery=20,buna=40,smelters=25,powder=50,floor=440)),('1938-07-01',dict(mines=110,oremines=60,steelworks=60,synthetic=240,refinery=20,buna=60,smelters=25,powder=120,floor=360))):
    for k,v in I.items(): c(d,'invest.'+k,v)
def r(d,t,n,src='WP_WELLE',note=''): c(d,'raise.'+t,n,src,note)
c('1936-01-01','cadre',1,O,'New divisions were made by splitting old ones'); c('1939-08-01','cadre',0); c('1936-08-01','half',1,O,'The new divisions of 1936 had to begin with a part of their weapons'); c('1936-12-01','half',0)
# Divisions come by the plan (steps.tsv); what is ordered here is what no list has by name.
c('1936-08-01','programme',1,'OOB','The August programme: decisions.tsv, augustprogramme')
for d,n in(('1936-09-01',3),('1937-09-01',5),('1938-06-01',7),('1939-02-01',4)): r(d,'flak',n,O)
for d,n in(('1936-09-01',4),('1937-09-01',4),('1938-09-01',5),('1939-05-01',5)): r(d,'corps',n,O)
# shares of steel and floor by hand, to be fitted
for d,S_ in(('1936-01-01',(52,14,3,22,12,40,30,400,235,200)),('1937-01-01',(74,18,4,26,15,55,28,362,238,190)),('1938-01-01',(126,24,7,32,18,60,30,283,262,162)),('1939-01-01',(150,26,10,34,22,62,34,258,260,150))):
    for k,v in zip(('ammo','guns','tanks','trucks','planes','ships','rail','civil','building','export'),S_): c(d,'steel.'+k,v)
for d,F in(('1936-01-01',(56,19,3,46,45,41,27,763)),('1937-01-01',(95,24,4,50,64,48,28,687)),('1938-01-01',(176,26,6,48,66,53,30,595)),('1939-01-01',(206,24,9,46,82,54,33,546))):
    for k,v in zip(('ammo','guns','tanks','trucks','planes','ships','rail','civil'),F): c(d,'floor.'+k,v)
mix={'1936-01-01':dict(k98k=2300,mg34=900,gw34=330,leig18=330,pak36=900,lefh18=900,sfh18=900,heavy=500,flak38=420,flak36=1100,pz1=800,pz2=75,sdkfz251=260,opel=30000,sdkfz7=2200,trainer=11500,ju52=5000,ar68=2600,do23=6400,hs123=500,uboat=13500,destroyer=22000,loco=3400,wagon=7000,civil=1),
'1937-03-01':dict(ar68=700,do23=1500,hs123=300,bf109=5200,he111=9200,do17=5400,ju87=1500,ju52=5200,trainer=12300,pz1=150,pz2=1500,pz3=80,pz4=80,uboat=4500),
'1938-01-01':dict(ar68=0,do23=0,hs123=0,bf109=6100,bf110=500,he111=14500,do17=8800,ju87=2600,ju52=4300,trainer=9800,pz1=0,pz2=2200,pz3=190,pz4=900,sdkfz251=1000,uboat=9500),
'1939-01-01':dict(bf109=10500,bf110=5200,he111=20000,do17=11000,ju87=5400,ju88=1500,ju52=8500,trainer=14500,pz2=1100,pz3=700,pz4=1300,pz38t=900,uboat=12000)}
mix['1936-02-01']=dict(uboat=300)
for d,m in sorted(mix.items()):
    for k,v in m.items(): c(d,'mix.'+k,v,O,'Shares of the work, ours, set so that the numbers of the years come out' if d=='1936-01-01' and k=='k98k' else '')
for x in ch:
    if x['date']>='1939-09-01' and not(x['date']=='1939-09-01' and x['key'].startswith('raise')): X.append(x)
w('choices_history.tsv',"What Germany decided in the years before the war, then the war's decisions (../choices_history.tsv). In peace nothing here says what must come: it is what was done.",h,X)
# ---- what to compare with
H=[]
def s(series,a,b,v,unit,src,conf='high',note=''): H.append((series,a,b,v,unit,src,conf,note))
def yr(series,vals,unit,src,note='',div=12,conf='high'):
    for y,v in vals.items(): s(series,f'{y}-01',f'{y}-12',round(v/div,3),unit,src,conf,note); note=''
yr('steel',{1936:18756,1937:19356,1938:22660},'kt','SJB39','Raw steel and castings: 18,591 and 165 kt in 1936; 1938 with Austria')
yr('made.aluminium',{1936:97.2,1937:127.2,1938:165.5},'kt','SJB39')
yr('made.ore',{1936:2259,1937:2759,1938:3360},'kt','LONG_STEEL','Iron content')
yr('imported.ore',{1936:8467,1937:9217,1938:10365},'kt','LONG_STEEL','Iron content')
yr('exports',{1936:4768,1937:5911,1938:5257},'MRM','SJB39','With what came from Austria in 1938 left out',12)
yr('imports',{1936:4218,1937:5468,1938:5449},'MRM','SJB39')
yr('outlay',{1936:9000,1937:10850,1938:15500},'MRM','GHDI','What the forces cost')
yr('idle',{1936:1.592655*12,1937:.912312*12},'million','SJB39','Mean of the month ends')
for m_,v_ in dict(zip(['1936-%02d'%i for i in(1,4,7,9,12)]+['1937-%02d'%i for i in(1,4,7,9,12)]+['1938-01','1938-02'],(2520,1763,1170,1035,1479,1853,961,563,469,995,1052,946))).items(): s('idle',m_,m_,v_/1000,'million','SJB39','high','End of the month; the old Reich')
s('officers','1937-10','1937-10',16.6,'thousand','OOB','medium','12,000 regular ones and 4,595 recalled'); s('officers','1938-11','1938-11',20.8,'thousand','OOB')
s('held.tanks','1938-09','1938-09',2608,'pieces','OOB','medium','1 October 1938'); s('held.fighting','1938-09','1938-09',3194,'pieces','OOB','medium','Combat aircraft on 1 October 1938')
s('divisions','1938-09','1938-09',46,'divisions','OOB','medium','Active divisions on 1 October 1938'); s('service.army','1939-07','1939-07',.730,'million','OOB','medium')
s('exchange','1936-12','1936-12',72.2,'MRM','RITSCHL'); s('exchange','1937-12','1937-12',76.3,'MRM','RITSCHL'); s('exchange','1938-12','1938-12',76.2,'MRM','RITSCHL')
s('stock.ore','1938-12','1938-12',2500,'kt','LONG_STEEL'); s('stock.rubber','1938-12','1938-12',16.8,'kt','USSBS_EFF')
yr('aircraft',{1936:5112,1937:5606,1938:5235},'pieces','HOMZE_S','All types',12,'medium')
yr('kind.submarine',{1936:21,1937:1,1938:9},'pieces','OOB','Commissioned: data/oob/submarines.tsv',12,'medium')
s('held.pz1','1939-08','1939-08',1445,'pieces','AXISAFV','low','1 September 1939'); s('held.pz2','1939-08','1939-08',1223,'pieces','AXISAFV','low'); s('held.pz3','1939-08','1939-08',98,'pieces','AXISAFV','low'); s('held.pz4','1939-08','1939-08',211,'pieces','AXISAFV','low')
for g,v in(('small',260),('light',305),('heavy',325),('armour',64)): pass
s('shells','1939-08','1939-08',1154,'kt','LONG_AMMO','medium','All ammunition in store on 1 September 1939; bombs and shells for flak ours')
s('stock.copper','1939-08','1939-08',194,'kt','SCHERNER'); s('stock.avgas','1939-07','1939-07',480,'kt','USSBS_OIL'); s('stock.petrol','1939-07','1939-07',350,'kt','USSBS_OIL'); s('stock.diesel','1939-07','1939-07',308,'kt','USSBS_OIL')
s('divisions','1936-12','1936-12',39,'divisions','WP_WELLE','medium','36 of infantry and 3 Panzer'); s('divisions','1938-12','1938-12',51,'divisions','WP_WELLE','medium')
h2,hist=read('history.tsv')
w('history.tsv',"What really happened between January 1936 and August 1939, then the war's figures (../history.tsv).",h2,[dict(zip(h2,x)) for x in H]+hist)

# ---- births: who is with the colours is not there to be called up
h,co=read('cohorts.tsv')
for r in co: r['serving']=0
for r in co:
    if r['born']=='1914': r['serving']=250000
    if int(r['born'])<=1913: r['serving']=int(float(r['births'])*.30)
w('cohorts.tsv',"Births to men fit to serve, as in ../cohorts.tsv. serving: on 1 January 1936, the class of 1914, and the older ones who were never trained and are too old for a first call: ours.",h,co)

exec(open(__file__.replace('start1936.py','facts36.py')).read())
w('facts.tsv',"The record of the years before the war, beside ../facts.tsv, which goes on from September 1939. Columns and rules as there.",['month','text','source','confidence','place','by'],P)
