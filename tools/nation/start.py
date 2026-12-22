# Writes start.tsv, designs.tsv, regions.tsv, routes.tsv, types.tsv, establishments.tsv, pipeline.tsv, curves.tsv and cohorts.tsv: Germany on 1 September 1939. Run by make.
# Figures typed in from the works that sources.tsv names, by the key beside each; "ours" is made up, with its reason. Nothing is read but this file.
import sys,re
out=sys.argv[1]
def w(name,head,cols,rows):
    with open(f'{out}/{name}','w') as f:
        for l in head.strip().split('\n'): f.write('# '+l+'\n')
        f.write('\t'.join(cols)+'\n')
        for r in rows:
            if isinstance(r,str): f.write('# '+r+'\n'); continue
            assert len(r)==len(cols),(name,r)
            f.write('\t'.join('' if x is None else str(x) for x in r)+'\n')
O='ours'
# ---------------------------------------------------------------- start
S=[
"Stocks",
('stock.coal',10000,'kt',O,'low','Invented: about two weeks of use'),
('stock.ore',3800,'kt',O,'low','Iron content. 2.5 Mt at the end of 1938 and 3.0 Mt at the end of 1939 (LONG_STEEL); what lay there on 1 September no source says. Set so that the end of the year comes out'),
('stock.steel',600,'kt',O,'low','Invented'),
('stock.copper',194,'kt','SCHERNER','high','Table A1: almost nine months of wartime use'),
('stock.aluminium',45,'kt',O,'low','Invented: two months of output'),
('stock.rubber',14.5,'kt','USSBS_EFF','medium','Natural rubber: 16.8 kt at the end of 1938, 13.4 kt at the end of 1939; between them'),
('stock.explosive',60,'kt',O,'low','Invented'),
('stock.avgas',480,'kt','USSBS_OIL','high','July 1939; enough for 3.1 months of war by the German review'),
('stock.petrol',350,'kt','USSBS_OIL','high','July 1939'),
('stock.diesel',308,'kt','USSBS_OIL','high','July 1939, automotive only'),
('stock.fueloil',760,'kt','USSBS_OIL','medium','July 1939: marine diesel and fuel oil together'),
('stock.grain',22500,'kt',O,'low','Invented: a harvest and a small reserve, in the units of grain_need'),
"Ammunition: rounds held on 1 September 1939 (LONG_AMMO, from Hahn) times our weight of a complete round",
('shells.small',260,'kt','LONG_AMMO','medium','7,320 million rifle rounds, 27.5 million 5 cm and 11.7 million 8 cm mortar bombs'),
('shells.light',305,'kt','LONG_AMMO','medium','11.0 million 10.5 cm howitzer rounds at 19 kg, 5.5 million light infantry gun, others'),
('shells.heavy',325,'kt','LONG_AMMO','medium','5.25 million 15 cm howitzer rounds at 50 kg, heavy infantry gun, 21 cm'),
('shells.armour',64,'kt','LONG_AMMO','medium','6.5 million 3.7 cm, 6.0 million 7.5 cm tank gun rounds'),
('shells.flak',120,'kt',O,'low','Invented except 18 kt of 2 cm; the air force stock was not found'),
('shells.bombs',80,'kt',O,'low','Invented'),
"What the plants of the Reich of 1 September 1939 can make in a month",
('capacity.mines',22600,'kt','USSBS_EFF','medium','Hard coal equivalent: 267.7 Mt in 1939/40, some of it already from Polish pits'),
('capacity.oremines',400,'kt','LONG_STEEL','high','Iron content: 3.93 Mt in the old Reich and 0.85 elsewhere in 1939'),
('capacity.steelworks',1975,'kt','LONG_STEEL','high','23.7 Mt in 1939'),
('capacity.synthetic',122,'kt','USSBS_OIL','high','1,467 kt a year in September 1939, hydrogenation and Fischer-Tropsch'),
('capacity.refinery',212,'kt','USSBS_OIL','medium','Crude refining, tar, alcohol and benzol: 2,699 kt in 1940 with more in the second half'),
('capacity.buna',2.3,'kt','USSBS_EFF','medium','22 kt in 1939, rising through the year'),
('capacity.smelters',20.5,'kt','WW2W','low','239 kt in 1939'),
('capacity.powder',26.5,'kt','USSBS_PE','medium','Powder 6.5, explosives 8, extenders 12 kt a month in 1939'),
"The floor of the metal industries, in million Reichsmark of work a month at 1939 productivity: ours, from workers times rm_per_worker, split by what each branch turned out",
('floor.ammo',165,'MRM',O,'low',None),('floor.guns',27,'MRM',O,'low',None),('floor.tanks',11,'MRM',O,'low',None),('floor.trucks',55,'MRM',O,'low',None),
('floor.planes',95,'MRM',O,'low',None),('floor.ships',62,'MRM',O,'low',None),('floor.rail',38,'MRM',O,'low',None),('floor.civil',783,'MRM',O,'low','Goods for civilians, machinery, and everything for the forces that has no line of its own'),
"People after mobilisation. Totals and sectors: Overy, table 12, for May 1939 and May 1940, women 14.6 and 14.2 million by his table 13; the split into our six groups is ours",
('men.farm',4650,'thousand','OVERY','medium',None),('men.base',1490,'thousand','OVERY','medium','Mining 0.59, iron 0.35, chemicals 0.59, power 0.23 million with women'),
('men.arms',3100,'thousand','OVERY','medium','Metals, machines, electrical, metalware 2.94 and metal crafts 0.88 million, less call-ups'),
('men.build',1980,'thousand','OVERY','medium',None),('men.transport',1930,'thousand','OVERY','medium',None),('men.civil',7300,'thousand','OVERY','medium','Consumer industries, crafts, trade, offices, service'),
('women.farm',5900,'thousand','OVERY','medium',None),('women.base',110,'thousand','OVERY','medium',None),('women.arms',620,'thousand','OVERY','medium',None),
('women.build',20,'thousand','OVERY','medium',None),('women.transport',120,'thousand','OVERY','medium',None),('women.civil',7600,'thousand','OVERY','medium',None),
('foreign.farm',460,None,O,'low','Thousandths of the foreign workers and prisoners who worked there; DHM_ZWANG: about half of all forced workers were on farms. The 46 per cent of HERBERT p. 199 is another thing: of every hundred people employed in farming 46 were foreign (BPB_IZPB). Farm families are among our farm workers, so our share is lower'),
('foreign.base',160,None,O,'low','Split of the rest is ours'),('foreign.arms',250,None,O,'low',None),('foreign.build',70,None,O,'low',None),('foreign.transport',40,None,O,'low',None),('foreign.civil',20,None,O,'low',None),
('service.army',3737,'thousand','WP_WEHR','medium','1939'),('service.air',677,'thousand','GSWW_S','medium','After mobilisation; WP_WEHR has 400,000'),('service.navy',122,'thousand','GSWW_S','medium','After mobilisation; WP_WEHR has 50,000'),
"Rules. Everything below without a source is ours, fitted so that the years 1939 to 1941 come out",
('rm_per_worker',290,None,O,'low','Reichsmark of work a worker in the metal industries turns out in a month at 1939 productivity'),
('shell_price',3300,None,O,'low','Thousandths of a mark a kilogram when a round takes 3.4 times its weight in steel, and less as that falls (curves.tsv): puts ammunition at about a third of all armaments in mid-1940, as in SALAVRAKOS (36 per cent in July 1940)'),
('powder_per_shell',260,None,'USSBS_PE','low','Thousandths of the weight. Capacity against output: 87 kt of powder, explosives and extenders for 279 kt a month in 1944'),
('copper_home',8.4,'kt','SCHERNER','high','A month: 6.4 scrap and 2.0 mines (23.5 kt in 1939)'),
('copper_civil',7.5,'kt',O,'low','When civilian goods get a quarter of the steel. The allotment at the start of the war was 22 kt for everything (SCHERNER)'),
('rubber_civil',1.3,'kt',O,'low','And a month\'s share of whatever is in store'),
('ore_per_steel',620,None,'LONG_STEEL','high','Iron content of ore used per tonne of steel: supply less change of stock, 1940 to 1943, gives 0.60 to 0.64'),
('lean_ore',330,None,'LONG_STEEL','medium','Thousandths of the ore smelted that came from German mines in 1939. They hold 20 to 30 per cent of iron and take up to half as much coke and furnace again'),('lean_loss',600,None,O,'low','Thousandths of steel output lost for each whole of the burden beyond that; it puts 1940 where it was'),
('rolled',720,None,O,'low','Thousandths of raw steel that leave the rolling mills; the rest goes back as scrap'),
('ore_flow',900,'kt',O,'low','A month: what comes in can be used at once'),
('ore_days',20,None,O,'low','And of the stock one part in so many each day'),
('steel_returned',700,None,O,'low','Thousandths of the steel a branch cannot use that comes back; the rest is hoarded or spoiled'),
('steel_buffer_days',35,None,O,'low','A branch keeps no more steel than this many days of its allotment'),
('export_steel',150,'kt',O,'low','A month: below this, deliveries that must be paid for in goods fall off'),
('synthetic_liquid',833,None,'USSBS_OIL','high','Aviation spirit, petrol and diesel in the output of the synthetic plants, 1940 to 1943'),
('refinery_avgas',12,None,'USSBS_OIL','high','Table 6, 1940'),('refinery_petrol',215,None,'USSBS_OIL','high',None),('refinery_diesel',115,None,'USSBS_OIL','high',None),('refinery_fueloil',250,None,'USSBS_OIL','high',None),
"Coal, tonnes a month unless noted",
('mines_own_coal',125,None,'USSBS_EFF','high','Thousandths of output used at the mines'),
('coal_railway',2400,'kt','USSBS_EFF','high','24 to 35 Mt a year for transport'),
('coal_power',7300,'kt','USSBS_EFF','medium','Utilities and industry other than steel and oil'),
('coal_homes',4600,'kt','USSBS_EFF','high','53 to 68 Mt a year'),
('coal_export',2300,'kt','USSBS_EFF','high','Italy, the north and others'),
('coal_per_steel',1700,None,O,'low','Thousandths: tonnes of coal, coke included, per tonne of steel'),
('coal_per_oil',4500,None,'USSBS_OIL','high','4 to 5 tonnes of hard coal per tonne'),
('miners_per_mt',26500,None,'OVERY','medium','0.59 million miners for 22.3 Mt a month'),
('steelmen_per_mt',177000,None,'OVERY','medium','0.35 million for 1.98 Mt'),
('chemists',620000,None,'OVERY','medium','Chemicals and power: 0.82 million in 1939 with the next line'),
('chemists_more',90000,None,O,'low','More for each doubling of synthetic oil or powder'),
"Railway, thousands of wagon loads a month",
('wagons',637255,None,'SJB41','high','Goods wagons of the Reichsbahn at the end of 1939'),
('locomotives',24674,None,'SJB41','high','End of 1939'),
('wagon_turn',5000,None,'SJB41','high','Thousandths of a day between loadings: 46.1 million wagons placed in 1939'),
('loads_per_locomotive',5250,None,O,'low','Thousandths a day'),
('loads_army',330000,None,O,'low','Garrisons, building works, travel'),
('loads_industry',930000,None,O,'low',None),('loads_food',1030000,None,O,'low','Food, farm supplies and everything for civilians'),
('coal_by_rail',560,None,O,'low','Thousandths of the coal mined'),
('front_turn',4600,None,O,'low','Thousandths: a wagon sent to the front is away this many times longer'),
('transport_workers',2050,'thousand','OVERY','medium',None),
('wagon_wear',1500,None,O,'low','Millionths a month'),('locomotive_wear',2000,None,O,'low','Millionths a month'),
('rail_metres_per_1000',500,None,O,'low','Metres of track relaid a day by a thousand men'),
('region_recovery',80,None,O,'low','Thousandths a month: how fast works come back in a region just taken, or returned to'),('avgas_reserve',1400,None,O,'low','Aviation spirit is given out more slowly than petrol and diesel: its stock is to last this much longer, thousandths. It puts the stocks of 1941 to 1943 where they were (USSBS_EFF)'),('diesel_reserve',800,None,O,'low','The same for diesel oil, of which history kept less'),('bomb_repair',12,None,O,'low','Thousandths of the damage made good each day'),
"Building",
('steel_per_builder',190,None,O,'low','Kilograms a month one man can put up'),
('upkeep_steel',150,'kt',O,'low','A month: repairs, barracks, fortifications, shelters. Below this the works run down'),
('cost_mines',900,None,O,'low','Thousandths: kilograms of steel for a kilogram a month of new capacity'),('cost_oremines',2500,None,O,'low',None),('cost_steelworks',7000,None,O,'low',None),
('cost_synthetic',11000,None,'USSBS_OIL','medium','4.38 Mt of steel went to oil projects between July 1937 and April 1944; 0.6 t per tonne a year was the plan'),
('cost_refinery',3000,None,O,'low',None),('cost_buna',45000,None,O,'low',None),('cost_smelters',18000,None,O,'low',None),('cost_powder',9000,None,O,'low',None),
('cost_floor',3300,None,O,'low','Kilograms of steel for floor worth 1,000 Reichsmark of work a month, machine tools included'),
('lead_mines',12,None,O,'low','Months'),('lead_oremines',10,None,O,'low',None),('lead_steelworks',18,None,O,'low',None),('lead_synthetic',18,None,'USSBS_OIL','medium','Plants begun in 1938 were working in 1940; most were months late'),
('lead_refinery',9,None,O,'low',None),('lead_buna',15,None,O,'low',None),('lead_smelters',12,None,O,'low',None),('lead_powder',10,None,O,'low',None),('lead_floor',9,None,O,'low',None),
"Moving factory floor from one kind of work to another",
('floor_grow_most',80,None,O,'low','Thousandths of its floor a branch can take in a month'),('floor_grow_least',4000,None,O,'low','And as many thousand marks more'),
('floor_useful_most',380,None,O,'low','Thousandths of the whole floor: past this a branch gets only a third of what is added. Ammunition had 36 per cent of all armaments at its peak in July 1940 (SALAVRAKOS)'),
('machine_wear',22,None,O,'low','Thousandths of the floor lost in a month in which no machine is replaced'),('machine_need',50,None,O,'low','Thousandths of the floor, a month in marks: machines, tools and repairs, made by the civilian branch'),
('stores_per_man',12,None,O,'low','Reichsmark a month for every man under arms: signals, clothing, engineer stores, spare parts'),('parts_share',420,None,O,'low','Thousandths of the work on weapons that rests on radios, optics, bearings and electrical gear from the same branch'),
('floor_move_most',90,None,O,'low','Thousandths of a branch that can be given up in a month'),
('floor_move_kept',880,None,O,'low','Thousandths that are of use in the new work'),
('floor_move_months',4,None,O,'low',None),('retool_months',2,None,O,'low','A new model in the same shop'),
('ships_under_construction',420,None,O,'low','Thousandths of the starting yards'"' output already on the slips"),
"People",
('comfort_floor',760,None,O,'low','Below this level of civilian life work slackens; history touched 700 (OVERY, table 6)'),
('civil_fuel_least',190,None,'USSBS_OIL','medium','Thousandths of peacetime use, petrol and diesel averaged: the least civilians had, in 1944 (12 and 27 per cent)'),('civil_fuel_loss',160,None,O,'low','Thousandths of work and haulage lost if they had none'),
('farm_diesel_least',270,None,'USSBS_OIL','medium','Diesel of 1944 against peacetime'),('farm_diesel_loss',250,None,O,'low','Thousandths of the harvest lost without any'),
('armed_enough',800,None,O,'low','Run alone: below this share of its weapons the army loses more men for the same work'),('supplied_enough',800,None,O,'low','The same for shells and fuel'),
('new_men',14000,None,'OVERY','medium','A month: boys who start work less men who retire or die; German men at work and under arms together rose from 25.9 to 26.7 million, 1939 to 1943'),
('farm_exempt',560,None,O,'low','Thousandths of farm men not called up'),
('farm_workers',11104,'thousand','OVERY','high','May 1939'),
('shells_wasted',12,None,O,'low','Thousandths of the shells in store a month: fired in training, spoiled, lost with dumps in retreats. Without it the stock outgrows anything the sources know'),('urgent_share',500,None,O,'low','What the word urgent adds to a programme: thousandths of its share of steel and floor; twice that to the pace its floor can grow. Two urgent programmes get a quarter of it each, three a ninth'),('grain_head',31,None,O,'low','Kilograms of grain a head and month, bread and fodder: grain_need over 80 million people'),('foreign_peace',300,'thousand','HERBERT','low','Foreign workers before the war, who came for wages'),('foreign_food',650,None,O,'low','What foreign workers and prisoners eat against a German, thousandths. By the scale of October 1942 (BRECHER) a worker from the east got as much bread, half the meat and half the fat of a German of the first war years (DHM); others got more'),('forces_food',500,None,O,'low','What a man in the forces eats more than at home, thousandths'),('asked_over',1150,None,O,'low','What the offices ask for against what they could use, thousandths'),('training_months',3,None,O,'low',None),('trades_need',120,None,O,'low','Of recruits, from arms works, mines and railways: drivers, fitters, signallers. Below it others are taught a trade first, three months more'),('trained_reserve',260000,None,O,'low',None),('recruits_in_training',420000,None,O,'low',None),
('comb_to_base',250,None,O,'low','Thousandths of the men combed out who go to mines and chemical works'),
('wounded_return',700,None,O,'low','Thousandths, after four months'),('wounded_discharged',87,None,'SJB60','high','455,000 discharged unfit out of 5.24 million wounded'),
('civil_workers',16300,'thousand',O,'low','Trades that serve civilians when life is normal'),
('civil_goods_1939',380000,None,O,'low','Thousand Reichsmark a month that civilians would buy; the rest of that branch works for the forces and industry'),
('cohort_fit',395,None,O,'low','Thousandths of births who are men, alive and fit, with Austrians and Sudeten Germans added'),
('grain_need',2450,'kt',O,'low','A month: bread and fodder, in one measure'),
('harvest',31000,'kt',O,'low','A normal year with all hands'),
('nitrogen_to_powder',90,None,O,'low','Thousandths of the harvest lost for want of fertiliser at the powder output of 1939'),
"Fuel wanted at home, a month",
('petrol_home_army',22,'kt',O,'low',None),('diesel_home_army',8,'kt',O,'low',None),('petrol_air_force',14,'kt',O,'low',None),('avgas_training',13,'kt',O,'low','Schools and home defence'),
('fueloil_navy',78,'kt','SALAVRAKOS','low','The navy put its need at 90 kt in November 1941; it rarely had that'),('diesel_navy',9,'kt',O,'low',None),
('petrol_civil',200,'kt','USSBS_OIL','high','2,400 kt a year before the war'),('diesel_civil',125,'kt','USSBS_OIL','high','1,500 kt a year before the war'),('fueloil_civil',16,'kt',O,'low',None),
('avgas_per_sortie',1100,None,O,'low','Kilograms'),('sorties_per_plane',500,None,O,'low','Thousandths a day'),
"What the squadrons are to hold when the economy is run alone",
('squadrons_fighters',1180,None,O,'low','With the next four about the 2,950 aircraft authorised in September 1939 (MURRAY, table XXI)'),('squadrons_heavy_fighters',400,None,O,'low',None),('squadrons_bombers',1300,None,O,'low',None),('squadrons_dive_bombers',400,None,O,'low',None),('squadrons_transports',500,None,O,'low',None),
]
w('start.tsv',"Germany on 1 September 1939, and the numbers the rules use. Source keys: sources.tsv; \"ours\" marks figures we made up.\nunit: t, kt, Mt (tonnes), thousand, million, MRM (million Reichsmark), empty for plain numbers.",['key','value','unit','source','confidence','note'],S)
# ---------------------------------------------------------------- designs
P='PW_PRICES'; A='WP_AFV'
D=[
# id name kind shop from price steel alu rubber build learn stock fielded source note
('k98k','Karabiner 98k','rifle','guns','1935-01',70,22,0,0,0,0,150000,1700000,P,'Price sourced; stock ours'),
('mg34','MG 34','mg','guns','1936-01',400,112,0,0,0,0,4000,62000,P,'Price with tripod sourced; stock ours'),
('mg42','MG 42','mg','guns','1942-01',250,75,0,0,0,0,0,0,P,'Price sourced'),
('gw34','8 cm and 5 cm mortars','mortar','guns','1935-01',620,225,0,0,0,0,800,11800,P,'Prices 800 and 400 averaged; stock ours'),
('leig18','7.5 cm le.IG 18','infantry_gun','guns','1932-01',7500,2250,0,20,0,0,120,2450,O,'Price and stock ours; the heavy 15 cm gun is counted in'),
('pak36','3.7 cm Pak 35/36','at_gun','guns','1935-01',5730,2250,0,30,0,0,900,8220,'WP_PAK36','9,120 at the start of the war; price PW_PRICES'),
('pak38','5 cm Pak 38','at_gun','guns','1940-04',10600,4750,0,40,0,300,0,0,P,'Price sourced'),
('pak40','7.5 cm Pak 40','at_gun','guns','1942-02',12000,7250,0,50,0,300,0,0,P,'Price sourced'),
('pak43','8.8 cm Pak 43','at_gun','guns','1943-02',26000,18750,0,90,0,300,0,0,P,'Price sourced'),
('lefh18','10.5 cm le.FH 18','field_gun','guns','1935-01',16400,10750,0,40,0,0,250,3800,'SALAVRAKOS','Price sourced; stock ours'),
('sfh18','15 cm s.FH 18','heavy_howitzer','guns','1934-01',40000,31250,0,60,0,0,120,1450,O,'Price ours; stock ours'),
('heavy','10 cm to 42 cm guns','siege_gun','guns','1934-01',90000,65000,0,100,0,0,60,760,O,'A mixture; 10 cm K 18 cost 37,500 and 15 cm K 18 108,000 (SALAVRAKOS)'),
('flak38','2 cm and 3.7 cm Flak','flak_light','guns','1938-01',7000,3000,0,20,0,0,400,7600,O,'Price and stock ours'),
('flak36','8.8 cm and 10.5 cm Flak','flak_heavy','guns','1936-01',36000,32500,0,150,0,0,100,2500,O,'Price and stock ours'),
('pz1','Panzer I','light_tank','tanks','1934-01',38000,8800,0,60,0,0,0,1445,'AXISAFV','1,445 on 1 September 1939; out of production'),
('pz2','Panzer II','light_tank','tanks','1936-01',52640,14500,0,90,0,0,0,1223,A,'Built before the war; price PW_PRICES'),
('pz35t','Panzer 35(t)','medium_tank','tanks','1935-01',60000,16000,0,100,0,0,0,170,'LONG_AFV','244 were taken from Czechoslovakia; how many were in service is ours: 143 in April 1940 (PW_INV). Out of production'),
('pz38t','Panzer 38(t)','medium_tank','tanks','1939-05',62000,16500,0,100,0,0,0,78,A,'Price ours'),
('pz3','Panzer III (3.7 cm)','medium_tank','tanks','1938-01',96163,33500,200,110,0,0,0,98,A,'Price PW_PRICES; metals scaled by weight from the Panzer IV'),
('pz3h','Panzer III (5 cm)','medium_tank','tanks','1940-07',99000,34500,200,115,0,120,0,0,'PW_INV','First with the army in July 1940'),
('pz3l','Panzer III (long 5 cm)','medium_tank','tanks','1941-12',103163,35500,210,115,0,200,0,0,'LONG_AFV','40 built in 1941'),
('pz4','Panzer IV (short)','support_tank','tanks','1938-01',103462,39000,238,116,0,0,0,211,'SALAVRAKOS','Metals: 39 t of steel, 238 kg aluminium, 116 kg rubber; stock WP_AFV'),
('pz4l','Panzer IV (long 7.5 cm)','support_tank','tanks','1942-03',115962,41000,238,116,0,200,0,0,P,'Price sourced'),
('panther','Panther','medium_tank','tanks','1943-01',130000,70000,300,60,0,500,0,0,P,'117,100 without weapons, optics and radio; gun 12,000'),
('tiger','Tiger','heavy_tank','tanks','1942-07',300000,88000,400,200,0,200,0,0,'SALAVRAKOS','Price fully armed'),
('tiger2','Tiger II','heavy_tank','tanks','1944-01',321500,105000,400,80,0,150,0,0,P,'Price sourced'),
('stug3','Sturmgeschütz III (short)','assault_gun','tanks','1940-01',91000,31000,200,110,0,80,0,0,'SPIELBERGER','First accepted January 1940; 82,500 without gun'),
('stug40','Sturmgeschütz (long 7.5 cm)','assault_gun','tanks','1942-03',96000,34000,200,100,0,150,0,0,'SPIELBERGER','First accepted March 1942'),
('marder','Self-propelled guns','tank_hunter','tanks','1942-02',65000,17000,50,80,0,100,0,0,P,'53,000 without weapons for a gun on the 38(t)'),
('jpz38','Jagdpanzer 38(t)','tank_hunter','tanks','1944-04',72000,24000,50,60,0,200,0,0,O,'Price ours; date USSBS_TANK'),
('sdkfz251','Half-tracks and armoured cars','carrier','tanks','1938-01',26000,12500,0,220,0,0,0,1250,P,'Sd.Kfz. 251 22,560, 8-wheeled car 52,980; 806 light and 327 heavy cars in March 1940 (PW_INV)'),
('sdkfz7','Tractors','tractor','trucks','1938-01',30000,11500,0,400,0,0,300,5600,P,'Sd.Kfz. 10 to 9: 15,000 to 60,000; stock ours'),
('opel','Lorries, cars and motorcycles','truck','trucks','1937-01',9500,5200,0,140,0,0,6000,124000,'USSBS_MV','Lorries are counted; the price carries the cars and motorcycles built beside them (820 million marks for 63,296 lorries in 1940). Stock: army lorries on mobilisation, PW_ARMY'),
('bf109','Bf 109','fighter','planes','1937-01',85970,7800,3300,60,0,0,60,1060,'SALAVRAKOS','Price with engine sourced; metals ours'),
('fw190','Fw 190','fighter','planes','1941-06',125000,12000,4600,80,0,300,0,0,O,'Price ours'),
('me262','Me 262','fighter','planes','1944-05',150000,18000,4000,120,0,200,0,0,O,'Price ours'),
('bf110','Bf 110','heavy_fighter','planes','1938-01',190000,14400,7600,120,0,0,10,360,O,'Price ours'),
('he111','He 111','bomber','planes','1937-01',265650,19500,11500,240,0,0,40,780,'SALAVRAKOS','Price with engine sourced'),
('do17','Do 17 and Do 217','bomber','planes','1937-01',250000,18000,10500,220,0,0,20,480,O,'Price ours'),
('ju88','Ju 88','bomber','planes','1939-04',290000,21000,11500,240,0,300,0,20,'SALAVRAKOS','306,950 in 1941; hours a machine fell from 100,000 in October 1939 to 15,317 in August 1941 (BSS)'),
('ju87','Ju 87','dive_bomber','planes','1937-01',131175,10800,4700,90,0,0,30,370,'SALAVRAKOS','Price with engine sourced'),
('ju52','Ju 52','transport_plane','planes','1935-01',163000,12600,7000,150,0,0,20,530,'SALAVRAKOS','Price with engine sourced'),
('trainer','Trainers and others','other_plane','planes','1935-01',52000,4500,1800,40,0,0,1000,2500,O,'A mixture: everything not listed above; stock ours'),
('uboat','U-boat','submarine','ships','1935-06',3600000,1800000,8000,2500,10,0,0,57,O,'Price ours: a type VII, with smaller boats mixed in. Stock SALAVRAKOS'),
('destroyer','Warships','warship','ships','1937-01',13000000,25000000,30000,6000,13,0,0,22,'SALAVRAKOS','A destroyer\'s price; other warships, merchant ships, barges and repairs are counted in the same measure, and most of the steel is theirs'),
('loco','Locomotive','locomotive','rail','1938-01',170000,130000,0,0,0,0,0,0,O,'Price ours'),
('wagon','Goods wagon','wagon','rail','1938-01',6000,9500,0,0,0,0,0,0,O,'Price ours'),
('civil','Goods for civilians','civil_goods','civil','1930-01',1000,1100,3,0,0,0,0,0,O,'One piece is a thousand marks of goods'),
]
w('designs.tsv',"Models that can be built. source: of the price, unless the note says otherwise; what a note calls ours is ours. price_rm: Reichsmark; steel, aluminium and rubber in kilograms per piece, waste included; copper follows steel (curves.tsv).\nbuild_months: from laying down to delivery. learn: pieces after which the extra work of a new model has halved. stock, fielded: pieces on 1 September 1939.\nOnly the Panzer IV's metals are sourced. The others are ours: scaled by weight, with spares, tools and waste.",
 ['id','name','kind','shop','from','price_rm','steel_kg','aluminium_kg','rubber_kg','build_months','learn','stock','fielded','source','note'],D)
# ---------------------------------------------------------------- regions
R=[
('ruhr','Ruhr and Aachen',480,60,600,440,150,330,60,150,220,1000,1000,'USSBS_EFF','Hard coal 136.7 of 269 Mt'),
('saar','Saar',45,0,105,0,0,0,0,0,15,1000,150,'USSBS_EFF','14.5 Mt in 1938/39; behind the front and partly cleared until June 1940'),
('rhine','Rhineland and south-west',50,100,45,110,130,180,250,60,150,1000,1000,O,None),
('middle','Central Germany and Berlin',190,330,105,400,170,470,430,480,300,1000,1000,'USSBS_EFF','Brown coal'),
('north','North coast',0,300,25,0,350,0,30,170,130,1000,1000,O,None),
('south','Bavaria and Austria',35,210,45,20,130,20,200,90,110,1000,1000,O,None),
('silesia','Upper and Lower Silesia',140,0,35,30,30,0,30,50,45,1000,1000,'USSBS_EFF','32 Mt'),
('bohemia','Bohemia and Moravia',60,0,40,0,40,0,0,0,30,1000,1000,'LONG_STEEL','Protectorate since March 1939'),
('kattowitz','Polish Upper Silesia',215,0,30,0,20,0,0,0,10,0,0,'USSBS_EFF','Upper Silesia rose from 26.9 to 86.4 Mt once it was taken'),
('galicia','Galicia',0,0,0,0,35,0,0,0,0,0,0,O,'Oil wells: 0.4 Mt a year'),
('luxemburg','Luxemburg and Lorraine',25,1010,250,0,20,0,0,0,15,0,0,'LONG_STEEL','Split of 7.4 Mt of steel made outside the old Reich in 1941, and of 5.96 Mt of ore'),
('belgium','Belgium and northern France',0,555,190,0,30,0,80,0,25,0,0,'LONG_STEEL','3.9 Mt of steel in 1941; its coal stayed there'),
('krivoirog','Krivoi Rog and the Dnieper',0,120,15,0,0,0,0,0,0,0,0,'LONG_STEEL','Ore from the Soviet Union: 0.2 to 0.5 Mt of iron'),
]
TAKEN={'bohemia':'Czechoslovakia, occupied since March 1939','kattowitz':'Poland','galicia':'Poland','luxemburg':'Luxemburg and France','belgium':'Belgium and France','krivoirog':'the Soviet Union'}
R=[tuple(x[:13])+(TAKEN.get(x[0]),1000 if x[0]=='belgium' else 0)+tuple(x[13:]) for x in R]
w('regions.tsv',"Where the plants are: thousandths of the Reich's plants of September 1939, so the first eight rows add up to 1000 and conquests come on top.\nfloor: metal industries. held: thousandths in German hands at the start; working: thousandths of it at work. own_ore: thousandths of its steel that is smelted from ore dug there and not counted here: the ore of LONG_STEEL is what the Reich used, 0.60 to 0.64 t of iron for a tonne of the Reich's own steel. taken_from: whose works they were; the report names them.\nNational totals are sourced (start.tsv, history.tsv); how they divide between regions is mostly our estimate.",
 ['id','name','mines','oremines','steelworks','synthetic','refinery','buna','smelters','powder','floor','held','working','taken_from','own_ore','source','note'],R)
for c in range(2,11):
    s=sum(r[c] for r in R[:8]); 
    if s!=1000: print('regions col',c,s)
# ---------------------------------------------------------------- routes
def flat(v): return [v]*12
def seas(*v): return list(v)
RT=[
('lulea','Swedish ore through Luleå','ore',None,None,*seas(0,0,0,0,460,640,680,680,610,520,420,110),500,1,'LONG_STEEL','Iron content; Germany got 5.3 Mt of iron in Swedish ore in 1940. The Gulf of Bothnia is frozen from December to April. The port shipped 592, 579, 514 and 186 kt of ore from September to December 1939'),
('narvik','Swedish ore through Narvik','ore',None,None,*seas(190,170,190,150,120,120,120,120,85,115,125,150),500,1,'LONG_STEEL','Iron content. Shipments September 1939 to April 1940: 165, 227, 249, 294, 511, 290, 376, 168 kt of ore, not all to Germany'),
('oxelosund','Swedish ore through Oxelösund','ore',None,None,*seas(30,15,30,110,120,120,120,120,110,120,120,110),500,1,'LONG_STEEL','519 kt of ore from September to December 1939, to all buyers; ice from January to March'),
('norway_ore','Norwegian ore','ore','1940-06',None,*flat(15),0,0,'LONG_STEEL',None),
('spain','Spanish ore','ore','1940-08',None,*flat(12),700,0,'USSBS_EFF','3 kt in 1940, 170 in 1941, 728 in 1942 of ore; needs the railway through France'),
('romania_petrol','Romanian petrol','petrol',None,None,*seas(30,30,50,60,60,60,60,60,60,60,60,45),600,1,'USSBS_OIL','Imports of petrol from everywhere: 683 kt in 1940, 1,124 in 1941. The Danube freezes in winter'),
('romania_diesel','Romanian gas oil','diesel',None,None,*seas(16,16,28,34,34,34,34,34,34,34,34,24),600,1,'USSBS_OIL','Imports of diesel from everywhere: 501 kt in 1940, 612 in 1941'),
('romania_fuel','Romanian fuel oil','fueloil',None,None,*seas(8,8,14,18,18,18,18,18,18,18,18,12),600,1,O,None),
('avgas_abroad','Aviation spirit bought abroad','avgas','1940-01',None,*flat(6.5),600,1,'USSBS_OIL','Imports 78, 21, 102, 129, 107 kt, 1940 to 1944'),
('hungary','Hungarian oil','petrol','1941-01',None,*flat(10),600,1,O,None),
('soviet_oil','Soviet oil: petrol','petrol','1940-01',None,*flat(17),900,1,'ERICSON','Oil products 617 kt in 1940 and 254 in the first half of 1941; how they divide is ours'),
('soviet_diesel','Soviet oil: diesel','diesel','1940-01',None,*flat(17),900,1,'ERICSON',None),
('soviet_fuel','Soviet oil: fuel oil','fueloil','1940-01',None,*flat(14),900,1,'ERICSON',None),
('soviet_grain','Soviet grain','grain','1940-02',None,*flat(80),900,1,'ERICSON','821 kt in 1940, 547 in the first half of 1941'),
('soviet_copper','Soviet copper','copper','1940-02',None,*flat(0.9),900,1,'ERICSON','7.1 kt in 1940, 7.2 in the first half of 1941, and transit'),
('transsib','Rubber across Siberia','rubber','1940-03',None,*flat(1.35),0,1,'ERICSON','4.5 kt in 1940, 14.3 in the first five months of 1941'),
('danube','Danube grain','grain',None,None,*seas(20,20,60,90,90,80,80,110,130,130,110,60),600,1,O,None),
('balkans','Copper from Yugoslavia and others','copper',None,None,*flat(3.0),700,1,'SCHERNER','The Germans expected 6.7 kt a month from abroad in wartime; how much came is ours'),
('bauxite','Aluminium metal and scrap bought abroad','aluminium',None,None,*flat(1.5),500,1,O,None),
('blockade_run','Rubber through the blockade','rubber','1941-07','1944-01',*flat(1.6),0,1,'USSBS_EFF','27, 25 and 7 kt of natural rubber imported in 1941, 1942 and 1943'),
('overseas_oil','Oil from overseas','petrol',None,None,*flat(150),0,0,'USSBS_EFF','5.2 Mt of oil was imported in 1939, mostly by sea. Closed by the British blockade on 3 September 1939'),
('overseas_diesel','Gas oil from overseas','diesel',None,None,*flat(110),0,0,'USSBS_EFF',None),
('overseas_copper','Copper from overseas','copper',None,None,*flat(20),500,0,O,'Closed by the blockade'),
('overseas_rubber','Rubber from overseas','rubber',None,None,*flat(7.5),0,0,'USSBS_EFF','92 kt in 1938. Closed by the blockade'),
('africa_ore','Ore from Spain and North Africa by sea','ore',None,None,*flat(130),500,0,'LONG_STEEL','Closed by the blockade'),
('minette','French and Luxemburg ore','ore',None,None,*flat(110),500,0,'LONG_STEEL','1.3 Mt of iron in 1939; closed by the war in the west, then dug by the Germans (regions.tsv)'),
]
# The route of data/oob/sea_routes.tsv on which it sails, and whether it is the blockade that shuts it.
SEA={'lulea':('ore_lulea',''),'narvik':('ore_narvik',''),'oxelosund':('ore_oxelosund',''),'africa_ore':('ore_spain',1),'overseas_oil':('ger_caribbean',1),'overseas_diesel':('ger_caribbean',1),'overseas_copper':('ger_usa',1),'overseas_rubber':('ger_usa',1)}
RT=[r[:-2]+SEA.get(r[0],('',''))+r[-2:] for r in RT]
w('routes.tsv',"What comes in, by the way it comes. Thousand tonnes a month, January to December; ore as iron content. curves.tsv scales some routes over the years.\nfrom, until: dates between which it can run. open: 1 if it runs on 1 September 1939. pay: thousandths of it that fail when German steel for export falls short.\nsea: the route of data/oob/sea_routes.tsv on which the ships sail; when the navies say how much of it gets through, so much comes. blockade: 1 where nothing but the blockade shuts it: then the navies' word takes the place of `open` and of the events of history.",
 ['id','name','good','from','until','jan','feb','mar','apr','may','jun','jul','aug','sep','oct','nov','dec','pay','open','sea','blockade','source','note'],RT)
# ---------------------------------------------------------------- types
T=[
('infantry','Infantry division',17500,4800,16,'rifle=12600 mg=500 mortar=138 infantry_gun=26 at_gun=75 field_gun=36 heavy_howitzer=12 truck=600 tractor=20',35,'OOB','First wave; also the eleventh and twelfth. Men, horses, lorries, guns and anti-tank guns: data/oob/division_types.tsv. Small arms ours'),
('reserve','Infantry division, reservists',15300,4600,11,'rifle=11200 mg=440 mortar=120 infantry_gun=22 at_gun=70 field_gun=36 heavy_howitzer=12 truck=490 tractor=10',30,'OOB','Second, fourth, seventh and eighth waves'),
('landwehr','Infantry division, older men',17500,5900,10,'rifle=12800 mg=420 mortar=60 infantry_gun=18 at_gun=65 field_gun=36 heavy_howitzer=12 truck=230',21,'OOB','Third, fifth and sixth waves: few lorries, many horses'),
('static','Division for guard duty',12000,1600,9,'rifle=8800 mg=280 mortar=70 at_gun=14 field_gun=30 truck=130',0,'OOB','Ninth, thirteenth to fifteenth waves'),
('mountain','Mountain division',14500,4000,20,'rifle=12500 mg=430 mortar=120 infantry_gun=24 at_gun=60 field_gun=16 heavy_howitzer=8 truck=520 tractor=20',3,'WP_WELLE',None),
('motor','Motorised division',16445,0,22,'rifle=10500 mg=480 mortar=120 infantry_gun=24 at_gun=72 field_gun=36 heavy_howitzer=12 truck=1690 tractor=110 carrier=30',4,'WP_WELLE',None),
('light','Light division',10800,0,22,'rifle=7000 mg=460 mortar=60 infantry_gun=20 at_gun=54 field_gun=24 truck=1300 tractor=80 carrier=100 light_tank=70 medium_tank=20',4,'WP_WELLE','All four became Panzer divisions after Poland'),
('panzer','Panzer division',11800,0,26,'rifle=7500 mg=500 mortar=60 infantry_gun=12 at_gun=48 field_gun=24 truck=1400 tractor=140 carrier=140 light_tank=140 medium_tank=60 support_tank=26',6,'OOB','Five and one put together in East Prussia'),
('panzer41','Panzer division, 1941',13600,0,26,'rifle=9500 mg=640 mortar=80 infantry_gun=20 at_gun=54 field_gun=24 heavy_howitzer=12 truck=1950 tractor=170 carrier=180 light_tank=55 medium_tank=85 support_tank=22',0,O,'More infantry, fewer but heavier tanks'),
('assault','Assault gun battalion',620,0,16,'rifle=400 mg=30 truck=90 tractor=8 carrier=12 assault_gun=20',0,O,None),
('hvytank','Heavy tank battalion',1000,0,18,'rifle=600 mg=60 truck=130 tractor=16 heavy_tank=45',0,O,None),
('flak','Anti-aircraft brigade',6000,0,14,'rifle=4000 mg=60 flak_light=180 flak_heavy=96 truck=350 tractor=60',22,O,'Air force; stands for all its anti-aircraft regiments'),
('corps','Corps and army troops',14000,2200,14,'rifle=8000 mg=200 mortar=20 field_gun=18 heavy_howitzer=30 siege_gun=30 at_gun=30 truck=1400 tractor=90',24,O,'Heavy artillery, engineers, supply columns'),
('garrison','Security division',9500,900,10,'rifle=7500 mg=180 mortar=30 at_gun=12 field_gun=12 truck=180',0,O,'For the rear of the army in the east. These divisions took part in the murder of Jews and other civilians there (USHMM_CTX), so they are raised as history had it and stand on no dial'),
]
def pat(t,p,fr,n,tr,note=None): return (t,'German '+p,fr,n,tr,'OOB',note)
ES=[pat('infantry','infantry division, 1st wave','1939-08-01',35,20),pat('infantry','infantry division, 11th and 12th wave','1940-08-01',0,20),
pat('reserve','infantry division, 2nd wave','1939-08-01',16,10),pat('reserve','infantry division, 4th wave','1939-08-02',14,10),pat('reserve','infantry division, 7th and 8th wave','1939-12-01',0,10),
pat('landwehr','infantry division, 3rd wave','1939-08-01',21,0,'With the Landwehr division, which was much like them'),pat('landwehr','infantry division, 5th and 6th wave','1939-09-01',0,0),
pat('static','garrison division, 9th wave','1939-08-01',0,0),pat('static','garrison division, 13th and 14th wave','1940-11-01',0,0),pat('static','occupation division, 15th wave','1941-04-01',0,0),
pat('mountain','mountain division, 1st','1939-08-01',1,20),pat('mountain','mountain division, 2nd','1939-08-02',1,20),pat('mountain','mountain division, 3rd','1939-08-03',1,20),pat('mountain','mountain division, 1940 pattern','1940-06-01',0,20),
pat('motor','motorised infantry division','1939-08-01',4,110),pat('motor','motorised infantry division, 1940 pattern','1940-01-01',0,80),
pat('light','light division, 1st','1939-08-01',1,80),pat('light','light division, 2nd','1939-08-02',1,80),pat('light','light division, 3rd','1939-08-03',1,80),pat('light','light division, 4th','1939-08-04',1,80),
pat('panzer','panzer division, 1st','1939-08-01',1,140),pat('panzer','panzer division, 2nd','1939-08-02',1,140),pat('panzer','panzer division, 3rd','1939-08-03',1,140),pat('panzer','panzer division, 4th','1939-08-04',1,140),pat('panzer','panzer division, 5th','1939-08-05',1,140),pat('panzer','Panzer Division Kempf','1939-08-06',1,100,'Put together in East Prussia for the campaign. The 10th, half formed in August, is left out: it had few tanks'),pat('panzer','panzer division, 1940 pattern','1939-10-01',0,150),
pat('garrison','security division','1941-03-01',0,0)]
w('establishments.tsv',"What a division of a type (types.tsv) consists of, by date: a pattern of data/oob, taken apart to the last company in data/oob/structure.tsv. The rules add up its weapons; men, horses and lorries are those of division_types.tsv.\nA new division is built after the newest pattern of its type, and one that is refitted is changed to it. start: how many stand on 1 September 1939. tractor: ours; they are taken from the lorries. Types without a row here keep the numbers of types.tsv.",['type','pattern','from','start','tractor','source','note'],ES)
w('types.tsv',"Divisions and larger bodies as the economy sees them: men, weeks of training, and equipment by kind. start: how many there are on 1 September 1939.\nThe counts of divisions are sourced; establishments are rounded averages of ours. division: 0 for bodies not counted as divisions. service: whose men they are. becomes: what it can be turned into. The orders of battle are in data/oob.",
 ['id','name','men','horses','weeks','equipment','start','division','service','becomes','source','note'],[r[:7]+(0 if r[0] in ('assault','hvytank','flak','corps') else 1,'air' if r[0]=='flak' else 'army','panzer' if r[0]=='light' else None)+r[7:] for r in T])
# ---------------------------------------------------------------- pipeline
PL=[('synthetic','1939-12',10,'kt','USSBS_OIL','high','1,854 kt a year in May 1940 against 1,467 in September 1939'),('synthetic','1940-03',11,'kt','USSBS_OIL','high',None),('synthetic','1940-05',11,'kt','USSBS_OIL','high',None),
('synthetic','1940-07',14,'kt','USSBS_OIL','medium',None),('synthetic','1940-09',18,'kt','USSBS_OIL','medium','Zeitz, Boehlen, delayed 11 to 16 months'),('synthetic','1940-12',18,'kt','USSBS_OIL','medium','Plants begun before the war were to reach 3,729 kt a year; many were late'),('synthetic','1941-05',18,'kt','USSBS_OIL','medium',None),
('refinery','1940-04',8,'kt','USSBS_OIL','medium',None),('refinery','1940-10',8,'kt','USSBS_OIL','medium',None),
('buna','1940-01',0.6,'kt','USSBS_EFF','medium','40 kt in 1940'),('buna','1940-06',0.9,'kt','USSBS_EFF','medium',None),('buna','1940-11',1.0,'kt','USSBS_EFF','medium','Hüls'),('buna','1941-02',1.0,'kt','USSBS_EFF','medium',None),
('smelters','1940-05',2.5,'kt','WW2W','low','265 kt in 1940'),('smelters','1940-12',3.0,'kt','WW2W','low','316 kt in 1941'),
('powder','1939-12',3,'kt','USSBS_PE','medium','36 kt a month in 1940'),('powder','1940-03',4,'kt','USSBS_PE','medium',None),('powder','1940-06',4,'kt','USSBS_PE','medium',None),
('mines','1940-04',400,'kt',O,'low',None),('steelworks','1940-06',25,'kt',O,'low','Linz and Salzgitter'),('oremines','1940-01',60,'kt','LONG_STEEL','medium','The Reich rose from 4.78 Mt in 1939 to 7.37 in 1940, 1.1 of it by our reckoning from Luxemburg and Lorraine; months ours'),('oremines','1940-03',60,'kt','LONG_STEEL','medium',None),('oremines','1940-06',20,'kt','LONG_STEEL','medium',None)]
w('pipeline.tsv',"Plants already being built when the war began, and paid for: capacity added a month, with the month it starts to work.",['plant','month','value','unit','source','confidence','note'],PL)
# ---------------------------------------------------------------- curves
C=[]
def cur(i,pts,unit,src,note):
    first=True
    for m,v in pts: C.append((i,m,v,unit,src,note if first else None)); first=False
cur('productivity',[('1939-09',1000),('1940-07',876),('1941-07',759),('1942-07',996),('1943-07',1316),('1944-07',1600),('1945-01',1500)],None,'OVERY_S','Output a worker in armaments, 1939 = 1000: 87.6, 75.9, 99.6, 131.6, 160 for 1940 to 1944, put at the middle of the year; 1945 ours. Not the player\'s to change')
cur('steel_shell',[('1939-09',3400),('1941-12',3400),('1943-01',2700),('1944-06',2000)],None,'SALAVRAKOS','Kilograms of steel for 1000 g of ammunition. Mierzejewski: material fell from 4 to 2 times the weight of the product between 1941 and 1944; ours is a little lower at the start')
cur('copper_shell',[('1939-09',40),('1940-02',24),('1941-02',13),('1941-05',17.6),('1941-08',12.3),('1941-11',7),('1942-02',2.1),('1942-11',1.8),('1943-05',1.3)],None,'SCHERNER','Table A2: copper for each 1000 of steel in ammunition')
cur('copper_arms',[('1939-09',21.4),('1940-02',17),('1941-02',13),('1941-08',11.3),('1941-11',8.6),('1942-02',7.3),('1942-05',4.8),('1942-11',4),('1943-05',2.2)],None,'SCHERNER','Table A2: weapons and equipment')
cur('foreign',[('1939-09',0.3),('1939-12',0.5),('1940-05',1.2),('1940-11',1.8),('1941-04',2.9),('1941-10',3.1),('1942-05',4.0),('1942-12',5.4),('1943-08',6.66),('1943-11',7.2),('1944-08',7.65),('1944-11',7.6),('1945-02',7.0)],'million','HERBERT','Foreign civilian workers and prisoners of war at work in the Reich. 0.3 and over 1 million Poles by May 1940, just under 3 million in spring 1941, 7.6 million in summer 1944; 1943 and 1944 PW_LABOUR; 1942 and 1945 between')
cur('camps',[('1942-09',110),('1943-04',203),('1944-08',524),('1944-12',600)],'thousand','HERBERT','Prisoners held in the concentration camps, pp. 202 and 204: held, not all of them put to work. Not among the foreign workers above; the report names them, the rules do not count them')
cur('harvest',[('1939-08',1000),('1940-08',890),('1941-08',840),('1942-08',800),('1943-08',840),('1944-08',820)],None,O,'What a harvest brings against a normal year with all hands: weather, and fewer horses, machines and fertiliser than our rules count. Set so that Germans eat nine tenths of what they ate before the war (KLATT)')
def year(y,d=930): return [(f'{y}-{m:02d}',v) for m,v in ((3,1000),(11,1000),(12,960))]
cur('rail_weather',[('1939-09',1000),('1939-12',950),('1940-01',830),('1940-02',830),('1940-03',930),('1940-04',1000),('1940-11',1000),('1941-01',930),('1941-02',950),('1941-03',1000),('1941-11',980),('1942-01',860),('1942-02',870),('1942-03',950),('1942-04',1000),('1942-11',1000),('1943-01',960),('1943-03',1000),('1943-11',1000),('1944-01',960),('1944-03',1000),('1944-08',1000),('1944-12',950)],None,O,'Ice, snow and dark; the winters of 1940 and 1942 were the bad ones')
cur('route.romania_petrol',[('1939-09',900),('1940-06',900),('1940-12',1300),('1941-06',1700),('1942-06',1550),('1943-06',1300),('1944-04',1200),('1944-06',500),('1944-08',200)],None,'USSBS_OIL','Imports of petrol 683, 1,124, 1,021, 804, 542 kt, 1940 to 1944')
cur('route.romania_diesel',[('1939-09',850),('1940-06',900),('1940-12',1300),('1941-06',1650),('1942-01',700),('1942-06',560),('1943-06',1200),('1944-04',1100),('1944-06',500),('1944-08',200)],None,'USSBS_OIL','Imports of diesel 501, 612, 208, 435, 371 kt')
cur('route.narvik',[('1939-09',1000),('1940-12',1000),('1941-01',250),('1942-01',350),('1943-01',600),('1943-12',600),('1944-01',480)],None,'LONG_STEEL','Share of Narvik in Swedish shipments: 13, 8, 13, 19 and 24 per cent, 1940 to 1944; the port was wrecked in April 1940')
cur('route.oxelosund',[('1939-09',670),('1939-12',670),('1940-04',1000),('1943-12',1000),('1944-01',600)],None,'LONG_STEEL','519 kt of ore shipped from September to December 1939')
cur('route.lulea',[('1939-09',580),('1939-10',665),('1939-11',730),('1939-12',1000),('1940-04',800),('1940-06',1000),('1941-12',1000),('1942-04',800),('1942-12',800),('1943-04',1080),('1943-12',1080),('1944-04',400)],None,'LONG_STEEL','Follows the iron in Swedish ore: 5.34, 5.03, 4.21, 5.57 and 2.63 Mt, 1940 to 1944')
cur('route.avgas_abroad',[('1940-01',1000),('1940-12',800),('1941-06',250),('1942-01',900),('1942-07',1300),('1943-07',1650),('1944-04',1900),('1944-09',500)],None,'USSBS_OIL',None)
cur('route.transsib',[('1940-03',300),('1940-12',400),('1941-01',1200),('1941-05',4000)],None,'ERICSON',None)
cur('route.soviet_copper',[('1940-02',800),('1941-01',1300)],None,'ERICSON',None)
w('curves.tsv',"Values that change with the calendar and not with the player's decisions; straight lines between the months given.",['id','month','value','unit','source','note'],C)
# ---------------------------------------------------------------- cohorts
B={1894:1841205,1895:1877278,1896:1914749,1897:1926690,1898:1964731,1899:1980304,1900:1996139,1901:2032313,1902:2024735,1903:1983078,1904:2025847,1905:1987153,1906:2022477,1907:1999933,1908:2015052,1909:1978278,1910:1924778,1911:1870729,1912:1869636,1913:1838750,1914:1818596,1915:1382546,1916:1029484,1917:912109,1918:926813,1919:1260500,1920:1599287,1921:1581130,1922:1424804,1923:1318489,1924:1290763}
lost={**{y:.62 for y in range(1894,1900)},1900:.8}      # the first war took its share
serv={1894:150,1895:150,1896:150,1897:140,1898:110,1899:60,1900:20,1901:60,1902:60,1903:60,1904:60,1905:70,1906:80,1907:90,1908:110,1909:130,1910:210,1911:240,1912:290,1913:390,1914:480,1915:430,1916:330,1917:290,1918:230,1919:140,1920:20}
B[1925]=1311259;B[1926]=1245471;B[1927]=1178892
rows=[(y,int(B[y]*lost.get(y,1)),serv.get(y,0)*1000,'WP_DEM',None) for y in sorted(B)]
print('serving',sum(serv.values()))
w('cohorts.tsv',"Boys born in the Reich, by year: births (1894 to 1900 less the dead of the first war, at our guess), and how many of them were already under arms on 1 September 1939.\nThe 4.5 million under arms are sourced; how they divide by age is ours. start.tsv, cohort_fit, turns births into men fit to serve.",['born','births','serving','source','note'],rows)
