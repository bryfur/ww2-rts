# Writes sources.tsv, history.tsv, food.tsv and facts.tsv (the lines are in facts.py and events.py). Run by make.
# sources.tsv is the list of all works read, with where they lie, their licence and how far to trust them.
import sys
out=sys.argv[1]
def w(name,head,cols,rows):
    with open(f'{out}/{name}','w') as f:
        for l in head.strip().split('\n'): f.write('# '+l+'\n')
        f.write('\t'.join(cols)+'\n')
        for r in rows:
            if isinstance(r,str): f.write('# '+r+'\n'); continue
            r=tuple(r)+(None,)*(len(cols)-len(r))
            assert len(r)==len(cols),(name,r)
            f.write('\t'.join('' if x is None else str(x) for x in r)+'\n')
O='ours'
SRC=[
('USSBS_OIL','United States Strategic Bombing Survey, Oil Division: Strategic Air Attack on the German Oil Industry; tables 2 to 6, 14 and 15, and the text on stocks','web.archive.org copy of sturmvogel.orbat.com/ussbsoil.html','public domain (US government)','high'),
('USSBS_PE','USSBS, Oil Division, appendix D: Strategic Air Attack on the Powder and Explosives Industries, table D1 (Krauch\'s figures)','web.archive.org copy of sturmvogel.orbat.com/ussbsappd.html','public domain','high'),
('USSBS_TANK','USSBS, Tank Industry Report, exhibit A (Speer document 7) and text','web.archive.org copy of sturmvogel.orbat.com/tankrep.html','public domain','high'),
('USSBS_AIR','USSBS, Aircraft Division Industry Report, chapters III, VI and VII','web.archive.org copy of sturmvogel.orbat.com/airrep.html','public domain','high'),
('USSBS_MV','USSBS, German Motor Vehicles Industry Report, tables 1 to 7','web.archive.org copy of sturmvogel.orbat.com/motvehrep.html','public domain','high'),
('USSBS_EFF','USSBS, The Effects of Strategic Bombing on the German War Economy (1945), as tabulated by C. Ankerstjerne: fuel, coal, iron, rubber','panzerworld.com/german-fuel-statistics, /german-coal-statistics, /german-iron-statistics, /german-rubber-statistics','figures public domain','high'),
('PW_TRUCKS','Lorries taken over by the Heeres-Waffenamt, by month (C. Ankerstjerne from the ordnance office\'s returns)','panzerworld.com/truck-production-numbers','facts only','high'),
('PW_INV','German vehicle inventory, March to September 1940 (NARA T78 R143)','panzerworld.com/german-vehicle-inventory-1940','facts only','high'),
('PW_LABOUR','Workforce statistics (NARA T78 R145, R155; BArch R 3/1730)','panzerworld.com/german-workforce-statistics','facts only','high'),
('PW_ARMY','German army strength after mobilisation, 1 March 1939','panzerworld.com/german-army-strength-march-1939','facts only','high'),
('PW_PRICES','Prices of weapons and vehicles','panzerworld.com/product-prices','facts only','medium'),
('LONG_STEEL','J. Long: Steel, Coal and the German War Economy, from M. Fritz, German Steel and Swedish Iron Ore 1939-1945 (1974), and S.-O. Olsson, German Coal and Swedish Fuel (1975)','web.archive.org copy of sturmvogel.orbat.com/SteelCoal.html','facts only','high'),
('LONG_WEAPONS','J. Long: German Weapon and Ammunition Production, from Das Deutsche Reich und der Zweite Weltkrieg 5/1 (monthly table) and F. Hahn, Waffen und Geheimwaffen','web.archive.org copy of sturmvogel.orbat.com/GermWeapProd.html','facts only','high'),
('LONG_AMMO','J. Long: German Ammunition Consumption during the Polish Campaign, from Hahn','web.archive.org copy of sturmvogel.orbat.com/GermAmmoPoland.html','facts only','high'),
('LONG_AFV','J. Long: German AFV Production, from Chamberlain and Doyle, and Kliment and Francev','web.archive.org copy of sturmvogel.orbat.com/GermAFVProd.html','facts only','high'),
('SPIELBERGER','Monthly acceptances of the Sturmgeschütz, from Spielberger','web.archive.org copy of alternatewars.com/BBOW/Stats/WW2_GER_Tank_Monthly.htm','facts only','high'),
('OVERY','R. J. Overy: "Blitzkriegswirtschaft"? Vierteljahrshefte für Zeitgeschichte 36 (1988) 3, tables 1, 6 to 8, 12 to 15','ifz-muenchen.de/heftarchiv/1988_3_1_overy.pdf','facts only','high'),
('OVERY_S','Overy (1994), output per head in armaments, quoted in SALAVRAKOS p. 117','see SALAVRAKOS','facts only','medium'),
('SALAVRAKOS','I.-D. Salavrakos: A Re-assessment of the German Armaments Production during World War II, Scientia Militaria 44 (2016) 2; tables 3 to 11 (prices from Kay, Varsamis, Gander, Eichholtz; U-boats from Germany and the Second World War VI)','scientiamilitaria.journals.ac.za/pub/article/download/1178/1204','open access','medium'),
('EICHHOLTZ_S','D. Eichholtz: Geschichte der deutschen Kriegswirtschaft II/2, ammunition output in tonnes, as quoted by Salavrakos (researchgate.net/publication/313958145); the same figures in Overy, The Bombing War, table 7.1. Seen only as quoted; one other quotation has 1,170 for 1942','see note','facts only','medium'),
('SCHERNER','J. Scherner: Preparing for the Next Blockade: Non-ferrous Metals and the Strategic Economic Policy of the Third Reich, English Historical Review 137 (2022) 585, tables 3, A1 and A2','academic.oup.com/ehr/article/137/585/475/6576229','open access','high'),
('HARRISON','M. Harrison: Industrial Mobilisation for World War II: a German Comparison (2000), table 5.1','warwick.ac.uk/markharrison/public/opk2000mobilisation.pdf','facts only','high'),
('BSS','L. Budrass, J. Scherner, J. Streb: Demystifying the German Armament Miracle (Yale Economic Growth Center 905, 2005)','ageconsearch.umn.edu/record/28473','facts only','high'),
('MURRAY','W. Murray: Strategy for Defeat: The Luftwaffe 1933-1945 (Air University Press, 1983), tables XX to XXIII','ibiblio.org/hyperwar/AAF/AAF-Luftwaffe','public domain','high'),
('SJB41','Statistisches Jahrbuch für das Deutsche Reich 1941/42, pp. 240 and 66*','digi.bib.uni-mannheim.de/fileadmin/statjahrb/514401303_1941','out of copyright official publication','high'),
('SJB60','Statistisches Jahrbuch für die Bundesrepublik Deutschland 1960, p. 78: strength and losses of the Wehrmacht','digi.bib.uni-mannheim.de/fileadmin/statjahrb/514402342_1960','official publication','high'),
('USHMM_NUMBERS','United States Holocaust Memorial Museum, Holocaust Encyclopedia: Documenting Numbers of Victims of the Holocaust and Nazi Persecution','encyclopedia.ushmm.org/content/en/article/documenting-numbers-of-victims-of-the-holocaust-and-nazi-persecution','facts only','high'),
('USHMM_DATES','USHMM, Holocaust Encyclopedia: The Holocaust and World War II: Key Dates','encyclopedia.ushmm.org/content/en/article/the-holocaust-and-world-war-ii-key-dates','facts only','high'),
('USHMM_1942','USHMM, Holocaust Encyclopedia: 1942: Key Dates','encyclopedia.ushmm.org/content/en/article/1942-key-dates','facts only','high'),
('USHMM_SHOOT','USHMM, Holocaust Encyclopedia: Mass Shootings of Jews during the Holocaust','encyclopedia.ushmm.org/content/en/article/mass-shootings-of-jews-during-the-holocaust','facts only','high'),
('USHMM_ERNTEFEST','USHMM, Holocaust Encyclopedia: Aktion "Erntefest" (Operation "Harvest Festival")','encyclopedia.ushmm.org/content/en/article/aktion-erntefest-operation-harvest-festival','facts only','high'),
('USHMM_MAJDANEK','USHMM, Holocaust Encyclopedia: Lublin/Majdanek Concentration Camp: Conditions','encyclopedia.ushmm.org/content/en/article/lublin-majdanek-concentration-camp-conditions','facts only','high'),
('KRANZ','T. Kranz, State Museum at Majdanek: Bookkeeping of Death and Prisoner Mortality at Majdanek, Yad Vashem Studies 35 (2007); the figures as reported by the Auschwitz museum, 2005','auschwitz.org/en/museum/news/majdanek-victims-enumerated-changes-in-the-history-textbooks,44.html','facts only','high'),
('USHMM_ROMA','USHMM, Holocaust Encyclopedia: Genocide of European Roma (Gypsies), 1939-1945','encyclopedia.ushmm.org/content/en/article/genocide-of-european-roma-gypsies-1939-1945','facts only','high'),
('USHMM_T4','USHMM, Holocaust Encyclopedia: Euthanasia Program and Aktion T4','encyclopedia.ushmm.org/content/en/article/euthanasia-program','facts only','high'),
('USHMM_POLES','USHMM, Holocaust Encyclopedia: Polish Victims','encyclopedia.ushmm.org/content/en/article/polish-victims','facts only','high'),
('USHMM_BERGA','USHMM, Holocaust Encyclopedia: Berga-Elster ("Schwalbe V"): prisoners in the Geilenberg programme. Encyclopedia of Camps and Ghettos (muse.jhu.edu/document/1981): about 15,000 in all','encyclopedia.ushmm.org/content/en/article/berga-elster-schwalbe-v','facts only','high'),
('USHMM_GHETTOS','USHMM, Holocaust Encyclopedia: Ghettos','encyclopedia.ushmm.org/content/en/article/ghettos','facts only','high'),
('USHMM_MARCHES','USHMM, Holocaust Encyclopedia: Death Marches','encyclopedia.ushmm.org/content/en/article/death-marches-1','facts only','high'),
('USHMM_BARB','USHMM, Holocaust Encyclopedia: Invasion of the Soviet Union, June 1941','encyclopedia.ushmm.org/content/en/article/invasion-of-the-soviet-union-june-1941','facts only','high'),
('USHMM_POW','USHMM, Holocaust Encyclopedia: Nazi Persecution of Soviet Prisoners of War','encyclopedia.ushmm.org/content/en/article/nazi-persecution-of-soviet-prisoners-of-war','facts only','high'),
('USHMM_POWTREAT','USHMM, Holocaust Encyclopedia: The Treatment of Soviet POWs: Starvation, Disease, and Shootings, June 1941-January 1942','encyclopedia.ushmm.org/content/en/article/the-treatment-of-soviet-pows-starvation-disease-and-shootings-june-1941january-1942','facts only','high'),
('USHMM_COMMISSAR','USHMM, Holocaust Encyclopedia: Commissar Order','encyclopedia.ushmm.org/content/en/article/commissar-order','facts only','high'),
('USHMM_WEHR','USHMM, Holocaust Encyclopedia: The German Military and the Holocaust','encyclopedia.ushmm.org/content/en/article/the-german-military-and-the-holocaust','facts only','high'),
('USHMM_GERJEWS','USHMM, Holocaust Encyclopedia: German Jews during the Holocaust','encyclopedia.ushmm.org/content/en/article/german-jews-during-the-holocaust','facts only','high'),
('USHMM_LIDICE','USHMM, Holocaust Encyclopedia: Lidice','encyclopedia.ushmm.org/content/en/article/lidice','facts only','high'),
('USHMM_ORADOUR','USHMM, Holocaust Encyclopedia: Oradour-sur-Glane','encyclopedia.ushmm.org/content/en/article/oradour-sur-glane','facts only','high'),
('USHMM_SALONIKA','USHMM, Holocaust Encyclopedia: Salonika','encyclopedia.ushmm.org/content/en/article/salonika','facts only','high'),
('USHMM_GREECE','USHMM, Holocaust Encyclopedia: Greece','encyclopedia.ushmm.org/content/en/article/greece','facts only','high'),
('USHMM_ARDEATINE','USHMM, Holocaust Encyclopedia: Ardeatine Caves Massacre','encyclopedia.ushmm.org/content/en/article/ardeatine-caves-massacre','facts only','high'),
('USHMM_FORCED','USHMM, Holocaust Encyclopedia: Forced Labor: An Overview','encyclopedia.ushmm.org/content/en/article/forced-labor-an-overview','facts only','high'),
('USHMM_DORA','USHMM, Holocaust Encyclopedia: Dora-Mittelbau: Overview','encyclopedia.ushmm.org/content/en/article/dora-mittelbau-overview','facts only','high'),
('USHMM_EXPERIMENTS','USHMM, Holocaust Encyclopedia: Nazi Medical Experiments','encyclopedia.ushmm.org/content/en/article/nazi-medical-experiments','facts only','high'),
('WP_DORA','English Wikipedia: Mittelbau-Dora','en.wikipedia.org/wiki/Mittelbau-Dora_concentration_camp','facts only','medium'),
('USHMM_BELSEN','USHMM, Holocaust Encyclopedia: Bergen-Belsen','encyclopedia.ushmm.org/content/en/article/bergen-belsen','facts only','high'),
('USHMM_1939','USHMM, Holocaust Encyclopedia: 1939: Key Dates','encyclopedia.ushmm.org/content/en/article/1939-key-dates','facts only','high'),
('USHMM_1940','USHMM, Holocaust Encyclopedia: 1940: Key Dates','encyclopedia.ushmm.org/content/en/article/1940-key-dates','facts only','high'),
('USHMM_1941','USHMM, Holocaust Encyclopedia: 1941: Key Dates','encyclopedia.ushmm.org/content/en/article/1941-key-dates','facts only','high'),
('USHMM_1943','USHMM, Holocaust Encyclopedia: 1943: Key Dates','encyclopedia.ushmm.org/content/en/article/1943-key-dates','facts only','high'),
('USHMM_1944','USHMM, Holocaust Encyclopedia: 1944: Key Dates','encyclopedia.ushmm.org/content/en/article/1944-key-dates','facts only','high'),
('USHMM_KRAG','USHMM, photo archives: caption to the mass execution at Kragujevac, October 1941','collections.ushmm.org/search/catalog/pa1140017','facts only','high'),
('USHMM_CTX','USHMM: Resources on the German Military and the Holocaust, context sheets (after W. W. Beorn, Marching into Darkness, 2014)','ushmm.org/m/pdfs/German-military-context-sheets.pdf','facts only','high'),
('DHM_LENIN','Deutsches Historisches Museum, LeMO: Belagerung von Leningrad','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/belagerung-von-leningrad','facts only','high'),
('DHM_WARSAW','DHM, LeMO: Der Warschauer Aufstand 1944; the lower counts for Wola as noted in our review, not opened','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/warschauer-aufstand-1944','facts only','high'),
('DHM_EUROPE','DHM, LeMO: Europa unter deutscher Besatzung','dhm.de/lemo/kapitel/zweiter-weltkrieg/kriegsverlauf/europa-unter-deutscher-besatzung','facts only','high'),
('DHM_MURDER','DHM, LeMO: Völkermord','dhm.de/lemo/kapitel/zweiter-weltkrieg/voelkermord','facts only','high'),
('DHM_POLAND','DHM, LeMO: Das deutsche Besatzungsregime in Polen','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/besatzungsregime-in-polen','facts only','high'),
('DHM_COLONY','DHM, LeMO: Kolonisierung und Vertreibung in Polen','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/kolonisierung-und-vertreibung-in-polen','facts only','high'),
('DHM_POW','DHM, LeMO: Kriegsgefangenschaft','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/kriegsgefangenschaft','facts only','high'),
('DHM_OST','DHM, LeMO: Der Partisanenkrieg im Osten','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/partisanenkrieg-im-osten','facts only','high'),
('DHM_YUGO','DHM, LeMO: Der Partisanenkrieg in Jugoslawien','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/partisanenkrieg-in-jugoslawien','facts only','high'),
('DHM_GREECE','DHM, LeMO: Der Partisanenkrieg in Griechenland','dhm.de/lemo/kapitel/der-zweite-weltkrieg/kriegsverlauf/partisanenkrieg-in-griechenland','facts only','high'),
('DHM_ZWANG','DHM, LeMO: Zwangsarbeit','dhm.de/lemo/kapitel/der-zweite-weltkrieg/industrie-und-wirtschaft/zwangsarbeit','facts only','high'),
('BARCH_ZWANG','Bundesarchiv: Zwangsarbeit im NS-Staat, Begriffe und Zahlen (after M. Spoerer, Zwangsarbeit unter dem Hakenkreuz)','bundesarchiv.de/zwangsarbeit/geschichte/auslaendisch/begriffe','facts only','high'),
('BPB_ZWANG','Bundeszentrale für politische Bildung: Kriegswirtschaft und Zwangsarbeit','bpb.de/themen/nationalsozialismus-zweiter-weltkrieg/der-zweite-weltkrieg/199405','facts only','high'),
('BPB_IZPB','Bundeszentrale für politische Bildung, Informationen zur politischen Bildung: foreigners were 46 per cent of those employed in farming, almost 40 per cent in industry','bpb.de/shop/zeitschriften/izpb/239456','facts only','high'),
('NSZA','Nazi Forced Labour Documentation Centre, Berlin: Italian military internees. Their dead: about 50,000, 50,000 to 60,000 or 25,000 in three German institutions, seen as search extracts','ns-zwangsarbeit.de/en/italian-military-internees','facts only','medium'),
('MONTESOLE','NS-Täter in Italien: the Monte Sole massacre','ns-taeter-italien.org/en/massacres/monte-sole','facts only','high'),
('KARLSHORST','Museum Berlin-Karlshorst and partners: burnt villages of Belarus, teaching material 2 (2022); quotes the jurisdiction decree of 13 May 1941','museum-karlshorst.de','facts only','high'),
('SIKORA','M. Sikora, Institute of National Remembrance: the army and the new rules of war, the massacre of civilians in Częstochowa (Polish)','ipn.gov.pl/pl/historia-z-ipn/229251','facts only','high'),
('BACHELIER',"C. Bachelier: La SNCF sous l'Occupation allemande 1940-1944, documentary report (1996), summary",'ahicf.com (Rails et histoire, online 2015)','facts only','high'),
('IPN_POMERANIA','Institute of National Remembrance: The Pomeranian Crime (exhibition book, Warsaw 2018); its figures by region after J. Böhler','przystanekhistoria.ipn.gov.pl/download/166/147596/Zbrodniapomorskaeng.pdf','facts only','high'),
('POHL','D. Pohl: Die Herrschaft der Wehrmacht, Institut für Zeitgeschichte, Munich 2008 (open access), pp. 53, 149-150, 256, 275, 328-329','open.ifz-muenchen.de/bitstreams/5c6c2db7-5499-448e-85ed-26990e3f9147','facts only','high'),
('IPN_EVENTS','Institute of National Remembrance: articles on Złoczew, Szczuczki and Częstochowa, the close of the inquiry into Katowice (2005), brochure on the defenders of the Polish post office; read by the armies agent, see data/oob/sources.tsv','ipn.gov.pl','facts only','high'),
('IPN_KATYN','S. Kalbarczyk, Institute of National Remembrance: The Katyn Massacre','eng.ipn.gov.pl/en/news/3996','facts only','high'),
('DZIEJE','Polish Museum of History and PAP: the deportations of Polish citizens into the Soviet Union (Polish), with the figures of the NKVD','dzieje.pl/node/9409','facts only','high'),
('MELTYUKHOV','M. Meltyukhov: The Soviet-Polish wars, part 3, from Soviet army files (Russian)','militera.lib.ru/research/meltyukhov2/03.html','facts only','high'),
('SCIENCESPO','Sciences Po, Mass Violence and Resistance: Babi Yar; read by the armies agent','sciencespo.fr/mass-violence-war-massacre-resistance','facts only','high'),
('ASTASHKIN','D. Astashkin: murders in psychiatric hospitals of north-west Russia, 2022; read by the armies agent','spbiiran.ru','facts only','high'),
('GEDENKORTE','Gedenkorte Europa 1939-1945: Nea Kerdyllia; read by the armies agent','gedenkorte-europa.eu','facts only','high'),
('DLF_SCHECK','Deutschlandfunk: Massaker an schwarzen französischen Soldaten, after R. Scheck; read by the armies agent','deutschlandfunk.de','facts only','high'),
('USHMM_SOBIBOR','USHMM, Holocaust Encyclopedia: Sobibor uprising; read by the armies agent','encyclopedia.ushmm.org','facts only','high'),
('UNWCC','United Nations War Crimes Commission: History (1948); read by the armies agent','phdn.org/archives/www.ess.uwe.ac.uk/WCC/warcrimgenrls.htm','facts only','high'),
('GODDI','F. Goddi on General Francesco Zani, Istorijski zapisi 1-2/2022','istorijskizapisi.me','facts only','high'),
('HYYTIA','MTV Uutiset, 2 September 2008, on O. Hyytiä, Suomalainen Itä-Karjala 1941-1944 (Finnish)','mtvuutiset.fi/artikkeli/1963640','facts only','high'),
('BPB_REDARMY','Bundeszentrale für politische Bildung: Verhalten der Roten Armee gegenüber der Bevölkerung','bpb.de/themen/deutsche-teilung/ddr-kompakt/521066','facts only','high'),
('GEBHARDT','M. Gebhardt: Als die Soldaten kamen (2015), reading sample','bpb.de/system/files/dokument_pdf/Leseprobe%20Gebhardt.pdf','facts only','medium'),
('USHMM_ODESSA', 'USHMM, Holocaust Encyclopedia: Odesa', 'encyclopedia.ushmm.org/content/en/article/odessa', 'facts only', 'high'),
('USHMM_POGROMS', 'USHMM, Holocaust Encyclopedia: Pogroms', 'encyclopedia.ushmm.org/content/en/article/pogroms', 'facts only', 'high'),
('USHMM_LVOV', 'USHMM, Holocaust Encyclopedia: Lvov', 'encyclopedia.ushmm.org/content/en/article/lvov', 'facts only', 'high'),
('USHMM_KOVNO', 'USHMM, Holocaust Encyclopedia: Kovno', 'encyclopedia.ushmm.org/content/en/article/kovno', 'facts only', 'high'),
('USHMM_BULGARIA', 'USHMM, Holocaust Encyclopedia: Bulgaria', 'encyclopedia.ushmm.org/content/en/article/bulgaria', 'facts only', 'high'),
('USHMM_JASENOVAC', 'USHMM, Holocaust Encyclopedia: Jasenovac', 'encyclopedia.ushmm.org/content/en/article/jasenovac', 'facts only', 'high'),
('JEDWABNE', 'Polish Radio, 10 July 2026, on the inquiry of the Institute of National Remembrance (R. Ignatiew, 2000 to 2003) and the work of A. Żbikowski', 'polskieradio.pl/395/7784/Artykul/3707179', 'facts only', 'medium'),
('IPN_VOLHYNIA', "Institute of National Remembrance: Neighbours' blood. Genocide in Volhynia and Galicia 1943-1945 (exhibition, English)", 'bydgoszcz.ipn.gov.pl/download/324/881388', 'facts only', 'high'),
('IPN_LWOW', "PAP on the closed inquiry of the Institute of National Remembrance, Katowice, into the NKVD's murders in the prisons of Lwów (Polish)", 'dzieje.pl/node/128161', 'facts only', 'high'),
('DZIEJE_TORZ', 'PAP: 70th and 73rd anniversary of the murders at Torzeniec, with a witness and the text of the monument (Polish)', 'dzieje.pl/node/2212; node/11165', 'facts only', 'high'),
('YAHAD_SZCZ', 'Yahad-In Unum, map of execution sites: Szczucin; 25 Jews shot after they had buried Polish soldiers whom Germans had murdered', 'yahadmap.org/en/szczucin-lesser-poland-poland/village-1239', 'facts only', 'medium'),
('YAHAD_BT', 'Yahad-In Unum, map of execution sites: Bila Tserkva, with the testimony of the SS officer in command', 'yahadmap.org/en/bila-tserkva-kyiv/village-1971', 'facts only', 'high'),
('EHRI', "European Holocaust Research Infrastructure, online course: Lieutenant Groscurth's report of 21 August 1941", 'training.ehri-project.eu/node/78', 'facts only', 'high'),
('DH_VINKT', 'La Dernière Heure, 26 May 2015: Le massacre de Vinkt, with a German soldier who saw it', 'dhnet.be/archives-journal/2015/05/26', 'facts only', 'medium'),
('ROH', 'Roll-of-Honour: Le Paradis, the text of the Ministry of Defence', 'roll-of-honour.com/Overseas/leparadis.html', 'facts only', 'medium'),
('HISTORYNET', 'HistoryNet: the Wormhoudt massacre, 80 years ago', 'historynet.com/undying-bravery-the-wormhoudt-massacre-80-years-ago', 'facts only', 'medium'),
('ILPOST', 'Il Post, 16 February 2023: Domenikon, after V. Sinapi, Domenikon 1943 (Italian)', 'ilpost.it/2023/02/16/strage-domenikon-seconda-guerra-mondiale-grecia', 'facts only', 'medium'),
('KLATT','W. Klatt: Progress of Agricultural Recovery in Germany, 7th International Conference of Agricultural Economists (1949), pp. 202-203 and 212-213, from the statistical handbook of the German Minister of Food','ageconsearch.umn.edu/record/209441','facts only','high'),
('BRECHER','Zwangsarbeit in Worms (project of the University of Mainz on forced labour in Rhineland-Palatinate): official rations of Soviet workers from October 1942','zwangsarbeit.rlp.geschichte.uni-mainz.de/Forschung_Brecher.pdf','facts only','high'),
('GLAUNING','C. Glauning, Stiftung Saechsische Gedenkstaetten: rations of Soviet workers and prisoners raised to those of other prisoners in August 1944','stsg.de/cms/sites/default/files/dateien/texte/Glauning.pdf','facts only','high'),
('USHMM_ANTIJ', 'USHMM, Holocaust Encyclopedia: Anti-Jewish Legislation in Prewar Germany', 'encyclopedia.ushmm.org/content/en/article/anti-jewish-legislation-in-prewar-germany', 'facts only', 'high'),
('USHMM_ROMA33', 'USHMM, Holocaust Encyclopedia: Persecution of Roma (Gypsies) in Prewar Germany, 1933-1939', 'encyclopedia.ushmm.org/content/en/article/persecution-of-roma-gypsies-in-prewar-germany-1933-1939', 'facts only', 'high'),
('USHMM_CAMPS', 'USHMM, Holocaust Encyclopedia: Concentration Camps, 1933-39', 'encyclopedia.ushmm.org/content/en/article/concentration-camps-1933-39', 'facts only', 'high'),
('USHMM_DACHAU', 'USHMM, Holocaust Encyclopedia: Dachau', 'encyclopedia.ushmm.org/content/en/article/dachau', 'facts only', 'high'),
('USHMM_SACHS', 'USHMM, Holocaust Encyclopedia: Sachsenhausen', 'encyclopedia.ushmm.org/content/en/article/sachsenhausen', 'facts only', 'high'),
('USHMM_BUCH', 'USHMM, Holocaust Encyclopedia: Buchenwald', 'encyclopedia.ushmm.org/content/en/article/buchenwald', 'facts only', 'high'),
('USHMM_ARYAN', 'USHMM, Holocaust Encyclopedia: Aryanization', 'encyclopedia.ushmm.org/content/en/article/aryanization', 'facts only', 'high'),
('USHMM_KRIST', 'USHMM, Holocaust Encyclopedia: Kristallnacht', 'encyclopedia.ushmm.org/content/en/article/kristallnacht', 'facts only', 'high'),
('USHMM_REFUGEES', 'USHMM, Holocaust Encyclopedia: German Jewish Refugees, 1933-1939', 'encyclopedia.ushmm.org/content/en/article/german-jewish-refugees-1933-1939', 'facts only', 'high'),
('USHMM_STERIL', 'USHMM, Holocaust Encyclopedia: Forced Sterilization: A Form of Nazi Persecution', 'encyclopedia.ushmm.org/content/en/article/forced-sterilization-a-form-of-nazi-persecution', 'facts only', 'high'),
('USHMM_BIO', 'USHMM, Holocaust Encyclopedia: The Biological State: Nazi Racial Hygiene, 1933-1939', 'encyclopedia.ushmm.org/content/en/article/the-biological-state-nazi-racial-hygiene-1933-1939', 'facts only', 'high'),
('USHMM_AFRO', 'USHMM, Holocaust Encyclopedia: Afro-Germans during the Holocaust', 'encyclopedia.ushmm.org/content/en/article/afro-germans-during-the-holocaust', 'facts only', 'high'),
('WEINDLING', 'P. Weindling, American Journal of Public Health 2022, on the sterilisation of the children of the Rhineland; seen as a search extract', 'pmc.ncbi.nlm.nih.gov/articles/PMC8802574', 'facts only', 'medium'),
('USHMM_P175', 'USHMM, Holocaust Encyclopedia: Paragraph 175 and the Nazi Campaign against Homosexuality', 'encyclopedia.ushmm.org/content/en/article/paragraph-175-and-the-nazi-campaign-against-homosexuality', 'facts only', 'high'),
('BARCH_175', 'Bundesarchiv: Die Gründung der Reichszentrale zur Bekämpfung der Homosexualität und der Abtreibung', 'bundesarchiv.de/themen-entdecken/online-entdecken/dokumente-zur-zeitgeschichte', 'facts only', 'high'),
('DHM_175', 'DHM, LeMO: Die Verfolgung von Homosexuellen', 'dhm.de/lemo/kapitel/ns-regime/ausgrenzung-und-verfolgung/homosexuellenverfolgung.html', 'facts only', 'high'),
('GRAU', 'G. Grau (ed.): The Hidden Holocaust?, chapter The Consequences: 5,310 men convicted in 1936, 8,562 in 1938, 22,143 in the three years; seen as a search extract', 'doi.org/10.4324/9781315073880', 'facts only', 'medium'),
('WP_RAB', 'English Wikipedia: Reichsautobahn (citing Schütz and Gruber, Lärmer, Vahrenkamp and others)', 'en.wikipedia.org/wiki/Reichsautobahn', 'facts only', 'medium'),
('WP_RAB_DE', 'German Wikipedia: Reichsautobahn', 'de.wikipedia.org/wiki/Reichsautobahn', 'facts only', 'medium'),
('PETZINA', 'D. Petzina: Die Mobilisierung deutscher Arbeitskräfte vor und während des Zweiten Weltkrieges, Vierteljahrshefte für Zeitgeschichte 18 (1970)', 'ifz-muenchen.de/heftarchiv/1970_4_6_petzina.pdf', 'facts only', 'high'),
('CAMB_WALL', 'The Construction of the Westwall, 1938: An Exemplar for National Socialist Policymaking, Central European History; the decree of 22 June 1938 seen as a search extract', 'cambridge.org/core/journals/central-european-history', 'facts only', 'medium'),
('LPB_WALL', 'Landeszentrale für politische Bildung Rheinland-Pfalz: Der Westwall II; seen as a search extract, the server was busy', 'lpb.rlp.de/fileadmin/user_upload/52418_Westwall_II_kompl-end-web-ro.pdf', 'facts only', 'medium'),
('DHM_ASR', 'DHM, LeMO: Die "Aktion Arbeitsscheu Reich" 1938', 'dhm.de/lemo/kapitel/ns-regime/ausgrenzung-und-verfolgung/aktion-arbeitsscheu-reich-1938.html', 'facts only', 'high'),
('BUCH_ASR', 'Buchenwald Memorial: Mass arrests', 'buchenwald.de/en/geschichte/chronologie/konzentrationslager/massenverhaftungen', 'facts only', 'high'),
('BORAK', 'M. Borák: Události křišťálové noci (on the borderlands of the Czech lands in autumn 1938)', 'mecislavborak.cz/dokumenty/publikace/sborniky/28-Udalosti_kristalove_noci.pdf', 'facts only', 'medium'),
('BENDA', 'J. Benda: on the German Social Democratic party and the refugees from the occupied borderlands, Paginae historiae 20/1 (2012), National Archives, Prague', 'nacr.cz/wp-content/uploads/2024/05/PH_20_1_2012_Benda.pdf', 'facts only', 'high'),
('TAZ_SUDETEN', 'taz: Jahrestag des Münchner Abkommens (2023), on the Sudeten German Social Democrats', 'taz.de/Jahrestag-des-Muenchner-Abkommens/!5959920', 'facts only', 'medium'),
('WP_SUDETEN', 'English Wikipedia: The Holocaust in the Sudetenland (citing Osterloh, Gruner, Kocourek, Frankl)', 'en.wikipedia.org/wiki/The_Holocaust_in_the_Sudetenland', 'facts only', 'medium'),
('WP_DSAP', "English Wikipedia: German Social Democratic Workers' Party in the Czechoslovak Republic", 'en.wikipedia.org/wiki/German_Social_Democratic_Workers%27_Party_in_the_Czechoslovak_Republic', 'facts only', 'medium'),
('FRUS35','Foreign Relations of the United States 1935, volume II: of German trade 6 to 7 per cent brings free foreign exchange; seen as a search extract','search.library.wisc.edu/digital/AVOF447LRWI4Q58U','public domain','medium'),
('HARRISON_D','M. Harrison and R. W. Davies: The Soviet Military-Economic Effort during the Second Five-Year Plan (1933-1937), Europe-Asia Studies 49 (1997), postprint, tables 2, A-3 and A-6','warwick.ac.uk/markharrison/public/eas97a_postprint.pdf','facts only','high'),
('POSTAN_2','M. M. Postan: British War Production (HMSO, 1952), chapter 2 and table 3','ibiblio.org/hyperwar/UN/UK/UK-Civil-WarProduction','Crown copyright, facts only','high'),
('TRUELLE','J. Truelle on French aircraft production: some 30 a month early in 1938, about 800 in May 1940; seen as a search extract','see note','facts only','medium'),
('WP_LOANS','English Wikipedia: Marriage loan (law of 1 June 1933; 1,121,000 loans by the end of 1938, 800,000 of them on condition that the wife gave up her work)','en.wikipedia.org/wiki/Marriage_loan','facts only','medium'),
('USHMM_SPAIN', 'USHMM, Holocaust Encyclopedia: Spanish Civil War', 'encyclopedia.ushmm.org/content/en/article/spanish-civil-war', 'facts only', 'high'),
('USHMM_VIENNA', 'USHMM, Holocaust Encyclopedia: Vienna', 'encyclopedia.ushmm.org/content/en/article/vienna', 'facts only', 'high'),
('USHMM_CZECHO', 'USHMM, Holocaust Encyclopedia: Czechoslovakia', 'encyclopedia.ushmm.org/content/en/article/czechoslovakia', 'facts only', 'high'),
('USHMM_STLOUIS', 'USHMM, Holocaust Encyclopedia: Voyage of the St. Louis', 'encyclopedia.ushmm.org/content/en/article/voyage-of-the-st-louis', 'facts only', 'high'),
('USHMM_K36', 'USHMM, Holocaust Encyclopedia: 1936: Key Dates', 'encyclopedia.ushmm.org/content/en/article/1936-key-dates', 'facts only', 'high'),
('USHMM_K37', 'USHMM, Holocaust Encyclopedia: 1937: Key Dates', 'encyclopedia.ushmm.org/content/en/article/1937-key-dates', 'facts only', 'high'),
('USHMM_K38', 'USHMM, Holocaust Encyclopedia: 1938: Key Dates', 'encyclopedia.ushmm.org/content/en/article/1938-key-dates', 'facts only', 'high'),
('USHMM_K39', 'USHMM, Holocaust Encyclopedia: 1939: Key Dates', 'encyclopedia.ushmm.org/content/en/article/1939-key-dates', 'facts only', 'high'),
('DHM_CONDOR', 'DHM, LeMO: Die Legion Condor', 'dhm.de/lemo/kapitel/ns-regime/aussenpolitik/legion-condor', 'facts only', 'high'),
('WERTH', 'N. Werth, Sciences Po, Mass Violence and Resistance: The NKVD Mass Secret Operation no. 00447 (August 1937 to November 1938)', 'sciencespo.fr/mass-violence-war-massacre-resistance', 'facts only', 'high'),
('RUIZ', 'J. Ruiz: The Red Terror and the Spanish Civil War (Cambridge 2014), excerpt', 'assets.cambridge.org/97811070/54547/excerpt', 'facts only', 'high'),
('HUGHES', 'M. Hughes: The banality of brutality, English Historical Review 2009; read by the armies agent', 'academic.oup.com/ehr', 'facts only', 'high'),
('TOLEDO', 'City of Toledo and Asociación Manuel Azaña: report on the burials of 1936; read by the armies agent', 'see data/oob/sources.tsv', 'facts only', 'medium'),
('WP_ETHIOPIA', 'Wikipedia: Second Italo-Ethiopian War', 'en.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('WP_YEKATIT', 'Wikipedia: Yekatit 12, with the figure of I. L. Campbell (2017)', 'en.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('WP_BADAJOZ', 'Wikipedia: Badajoz massacre', 'en.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('WP_PARACUELLOS', 'Wikipedia: Paracuellos massacres', 'en.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('WP_GUERNICA', 'Wikipedia: Bombing of Guernica', 'en.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('WP_CZECH', "Wikipedia: German occupation of Czechoslovakia, with the figures of Hitler's speech", 'en.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('WP_CONSCR', 'Wikipedia: Conscription in Germany; the term of two years of August 1936 is from memory', 'en.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('SJB37', 'Statistisches Jahrbuch für das Deutsche Reich 1937: foreign trade by goods and countries, 1936 (pp. 252-256)', 'digi.bib.uni-mannheim.de/fileadmin/statjahrb/514401303_1937', 'official statistics, facts only', 'high'),
('SJB39', 'Statistisches Jahrbuch für das Deutsche Reich 1939/40: unemployment by month 1929 to 1940 (p. 389), employment (p. 374), iron, steel and metals 1932 to 1938 (pp. 170-173), foreign trade (pp. 268-273)', 'digi.bib.uni-mannheim.de/fileadmin/statjahrb/514401303_1939', 'official statistics, facts only', 'high'),
('RITSCHL', 'A. Ritschl: Die deutsche Zahlungsbilanz 1936-1941 und das Problem des Devisenmangels vor Kriegsbeginn, Vierteljahrshefte für Zeitgeschichte 39 (1991), tables 1 to 4', 'ifz-muenchen.de/heftarchiv/1991_1_4_ritschl.pdf', 'facts only', 'high'),
('GHDI', 'B. Sösemann (ed.): Propaganda, vol. 2 (2011), document 521: arms spending 1928 to 1943, in German History in Documents and Images', 'germanhistorydocs.org/de/deutschland-nationalsozialismus-1933-1945/ghdi:image-5237', 'facts only', 'medium'),
('HOMZE_S', 'Aircraft made 1933 to 1939: 368, 1,968, 3,183, 5,112, 5,606, 5,235, 8,295, as given after E. Homze, Arming the Luftwaffe (seen only as a search extract; MURRAY has the last two)', 'see note', 'facts only', 'medium'),
('PW_FUEL', 'German fuel statistics: sources of oil 1938 to 1943 (C. Ankerstjerne from the USSBS)', 'panzerworld.com/german-fuel-statistics', 'facts only', 'high'),
('WP_NKVD','Wikipedia: NKVD prisoner massacres','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_EVENTS','Wikipedia, articles on the single massacres named in the text; read by the armies agent. A better source is wanted for each','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('IPN_TANNENBERG','Institute of National Remembrance, Poznań: Operation Tannenberg, Einsatzgruppen in Poland 1939, five charts','eng.ipn.gov.pl/download/2/47692/INFOGRAPHICSOTEN05.pdf','facts only','high'),
('YV_EG','Yad Vashem, Shoah Resource Center: Einsatzgruppen','wwv.yadvashem.org/yv/pdf-drupal/Einsatzgruppen.pdf','facts only','high'),
('JEDYNAK','K. Jedynak: German repressions in the Częstochowa area during the Second World War, Totalitarian and 20th Century Studies (Pilecki Institute, 2019), pp. 404-420','totalitarianstudies.instytutpileckiego.pl','facts only','high'),
('NIEWIADOMSKI','I. M. Niewiadomski: The situation of civilians in Kreishauptmannschaft Ostrów Mazowiecka 1939-1940, Totalitarian and 20th Century Studies (Pilecki Institute, 2022), pp. 228-249','totalitarianstudies.instytutpileckiego.pl','facts only','high'),
('YAHAD','Yahad-In Unum, map of execution sites: Przemyśl; Ostrów Mazowiecka','yahadmap.org/en/przemy-l-subcarpathia-poland/village-1026; village-1324','facts only','high'),
('KUBICKI','M. Kubicki, Institute of National Remembrance: the psychiatric hospital of Kocborowo in the Second World War (Polish)','ipn.gov.pl/pl/historia-z-ipn/229860','facts only','high'),
('NOTES_PATIENTS','Notes from Poland, 23 April 2025: The forgotten extermination of Polish psychiatric patients in WW2','notesfrompoland.com/2025/04/23/the-forgotten-extermination-of-polish-psychiatric-patients-in-ww2','facts only','medium'),
('T4_DENKMAL','Memorial and information point for the victims of National Socialist euthanasia killings, Berlin: Murders in Poland','t4-denkmal.de/eng/Murders-in-Poland','facts only','high'),
('HERBERT','U. Herbert: Forced Laborers in the Third Reich: An Overview, International Labor and Working-Class History 58 (2000), pp. 193 to 206','library.fes.de/libalt/journals/swetsfulltext/14895169.pdf','facts only','high'),
('ERICSON','E. E. Ericson: Feeding the German Eagle (1999), tables as given in Wikipedia','en.wikipedia.org/wiki/Nazi–Soviet_economic_relations_(1934–1941)','CC BY-SA text, facts only','medium'),
('GSWW_S','Germany and the Second World War V/1, strength after mobilisation, as quoted on the Axis History Forum (seen only as a search extract)','forum.axishistory.com/viewtopic.php?t=163421','facts only','medium'),
('HISKE_S','Der Munitionsverbrauch im 2. Weltkrieg: 88,460 t used by the army in the west in 1940 (seen only as a search extract)','michaelhiske.de','facts only','medium'),
('TOOZE_Q','A. Tooze: The Wages of Destruction, pp. 575-576, as quoted: ammunition output followed the steel given to it almost exactly from September 1939 to the end of 1943','chris-intel-corner.blogspot.com/2013/05','facts only','medium'),
('OILIRON_S','Oil and Iron: Romania and Sweden from the perspective of the great powers: Romanian oil to Germany 1,272 kt in 1939, 1,196 in 1940, about 2,900 in 1941 (seen only as a search extract; forum figures range from 2,114 to 3,174 for 1941)','ejournals.eu','facts only','low'),
('EBHS','P. Schmelzing: rubber from the occupied west: 12,373 t documented for February 1941 alone (Essays in Economic and Business History 35, 2017)','ebhsoc.org/journal/index.php/ebhs/article/download/353/330','open access','medium'),
('DHM','Deutsches Historisches Museum, LeMO: Alltagsleben im Zweiten Weltkrieg; weekly rations of a normal consumer','dhm.de/lemo/kapitel/zweiter-weltkrieg/alltagsleben','facts only','high'),
('HANSARD','House of Commons written answer, 22 April 1943: rations in enemy countries','api.parliament.uk/historic-hansard/written_answers/1943/apr/22','Open Parliament Licence','medium'),
('WW2W','German arms production: a compilation, sources not named by line','ww2-weapons.com/german-arms-production','facts only','low'),
('AXISAFV','German armour development: 3,195 tanks on 1 September 1939, 1,445 of them Panzer I and 211 Panzer IV','axisafvs.blogspot.com/2015/07','facts only','low'),
('WP_AFV','Wikipedia: German armoured fighting vehicle production during World War II','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_LUFT','Wikipedia: German aircraft production during World War II','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_WEHR','Wikipedia: Wehrmacht, strength by service and year (after Müller-Hillebrand)','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_WELLE','Wikipedia: Aufstellungswelle, the waves of infantry divisions; and German Army (1935-1945)','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('OOB','Establishments and orders of battle gathered by the oob area (Niehorster, Mueller-Hillebrand and others)','data/oob/division_types.tsv and data/oob/sources.tsv','see there','high'),
('WP_PAK36','Wikipedia: 3.7 cm Pak 36','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_DEM','Wikipedia: Demographics of Germany, live births by year (Statistisches Bundesamt)','en.wikipedia.org','CC BY-SA text, facts only','high'),
('WP_AIR','Wikipedia: World War II aircraft production','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_FRAFV','Wikipedia: French combat vehicle production during World War II','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_BEF','Wikipedia: British Expeditionary Force (World War II)','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_BOF','Wikipedia: Battle of France; 98 divisions mobilised in September 1939, 117 in May 1940; Germany 157','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('WP_RED','Wikipedia: Red Army; 303 divisions and 5.5 million men in June 1941. May 1940: 161 rifle divisions planned; July 1940: eight mechanised corps (search extract)','en.wikipedia.org','CC BY-SA text, facts only','medium'),
('BBC_PL','Polish mobilisation: data/oob/units.tsv has the divisions; here only the flow of men and goods','data/oob','see there','low'),
('GERSTEIN','Persecution: figures as summed up by HERBERT pp. 196 and 205-206','see HERBERT','facts only','high'),
('ours','Made up by us to make the rules work','','','low'),
('ELSALTO_STUKA', 'El Salto: "Stuka", the Nazi experiment that laid waste four villages of the Maestrazgo (36 bombs, more than 40 dead); read 24 December 2026', 'elsaltodiario.com/memoria-historica/experimento-stuka-nazi-devasto-cuatro-pueblos-maestrazgo', 'facts only', 'medium'),
('EWN_STUKA', 'Euro Weekly News, 11 May 2018, and El Independiente: the four villages (38 dead); seen as extracts', 'euroweeklynews.com/2018/05/11; elindependiente.com/?p=303661', 'facts only', 'low'),
('WP_DAF', 'German Wikipedia: Deutsche Arbeitsfront; read 24 December 2026', 'de.wikipedia.org/wiki/Deutsche_Arbeitsfront', 'CC BY-SA text, facts only', 'medium'),
('WP_VW', 'Wikipedia: Volkswagen, and German Wikipedia: Volkswagenwerk Wolfsburg; read 24 December 2026', 'en.wikipedia.org/wiki/Volkswagen; de.wikipedia.org', 'CC BY-SA text, facts only', 'medium'),
('WP_PETSCHEK', 'German Wikipedia: Ignaz Petschek and Julius Petschek; read 24 December 2026', 'de.wikipedia.org/wiki/Ignaz_Petschek', 'CC BY-SA text, facts only', 'medium'),
('WP_WOHLTHAT', 'Wikipedia: Helmuth Wohlthat; read 24 December 2026', 'en.wikipedia.org/wiki/Helmuth_Wohlthat', 'CC BY-SA text, facts only', 'medium'),
('AUSCHWITZ_III', 'Memorial and Museum Auschwitz-Birkenau: Auschwitz III-Monowitz, living conditions and number of victims; read 24 December 2026', 'auschwitz.org/en/history/auschwitz-iii/living-conditions-and-number-of-victims', 'facts only', 'high'),
('BASF_MONOWITZ', 'BASF: Forced labour at the I.G. Farben factory in Auschwitz (some 41,000 prisoners with the outer camps, about 30,000 dead); seen as an extract', 'basf.com/global/en/who-we-are/history', 'facts only', 'medium'),
]
SRC=[r for r in SRC if r[0] not in ('BBC_PL','GERSTEIN')]
w('sources.tsv',"Where the numbers come from. Keys are used in every other file of this folder.\nconfidence: of the source as a whole; single figures may be marked lower. Names ending in _S were seen only as quoted by someone else.",['key','title','where','licence','confidence'],SRC)

H=[]
def s(series,fr,to,v,unit,src,conf='high',note=None): H.append((series,fr,to,v,unit,src,conf,note))
def year(series,vals,unit,src,conf='high',note=None,div=12):
    for y,v in vals.items():
        s(series,f'{y}-01',f'{y}-12',round(v/div,3),unit,src,conf,note); note=None
H.append('Steel, thousand tonnes a month: Reich with annexed lands and occupied Europe')
s('steel','1939-09','1939-12',1975,'kt','LONG_STEEL','medium','The mean of 1939; no monthly figure found. Call-ups and the clearing of the Saar must have cost something')
year('steel',{1940:21500,1941:32100,1942:31900,1943:34500},'kt','LONG_STEEL')
for m,v in zip(range(1,13),(3000,3000,3200,2900,2800,2700,2800,2200,2000,1700,1300,1000)): s('steel',f'1944-{m:02d}',f'1944-{m:02d}',v,'kt','LONG_STEEL')
H.append('Ammunition, thousand tonnes')
s('ammo','1939-09','1939-12',41,'kt',O,'low','The tonnage of 1940 scaled by rounds a month for the 10.5 cm and 15 cm howitzers, 528 and 135 thousand against 912 and 246 (LONG_WEAPONS)')
year('ammo',{1940:865,1941:540,1942:1270,1943:2558,1944:3350},'kt','EICHHOLTZ_S','medium')
H.append('Tanks, assault guns and self-propelled guns, pieces')
s('tanks','1939-09','1939-12',92,'pieces','USSBS_TANK','medium','62 a month in German works and about 30 Panzer 38(t)')
year('tanks',{1940:1643,1941:3806,1942:6174,1943:11961},'pieces','USSBS_TANK')
for m,v in zip(range(1,13),(1284,1370,1520,1542,1715,1697,1680,1616,1566,1612,1770,1854)): s('tanks',f'1944-{m:02d}',f'1944-{m:02d}',v,'pieces','USSBS_TANK')
year('kind.medium_tank',{1940:275+895,1941:698+1845},'pieces','USSBS_TANK')
year('kind.support_tank',{1940:280,1941:480,1942:964,1943:3073,1944:3371},'pieces','USSBS_TANK')
stug={1940:(1,3,6,10,10,12,12,10,29,35,35,21),1941:(44,30,30,47,48,56,34,50,38,71,46,46)}
for y,q in stug.items():
    for i in range(4): s('kind.assault_gun',f'{y}-{i*3+1:02d}',f'{y}-{i*3+3:02d}',round(sum(q[i*3:i*3+3])/3,2),'pieces','SPIELBERGER')
H.append('Weapons, pieces; monthly in the source, by quarter here')
def quarters(series,months,first,src,note=None):
    i=0
    y,m=first
    while i<len(months):
        n=min(3-((m-1)%3),len(months)-i); seg=months[i:i+n]
        s(series,f'{y}-{m:02d}',f'{y}-{m+n-1:02d}',round(sum(seg)/n,2),'pieces',src,'high',note); note=None
        i+=n; m+=n
        if m>12: m-=12; y+=1
quarters('kind.rifle',[87243,88883,81016,79767,96319,93124,104168,102782,109653,114398,120615,107480,102154,109053,120442,113531,121543,125773,121006,118907,124963,123959,105063,101479,106647,78884,66514,76565],(1939,9),'LONG_WEAPONS')
quarters('kind.mg',[3526,2948,3300,3318,3801,3522,3821,3828,5222,4388,4990,4897,4954,5718,6062,5071,7587,9074,6766,10167,7374,6620,6377,6304,5733,5853,3933,3424],(1939,9),'LONG_WEAPONS')
quarters('kind.field_gun',[83,137,134,137,122,92,121,139,163,137,111,105,95,106,110,130,147,102,127,140,132,89,101,130,79,45,45,21],(1939,9),'LONG_WEAPONS')
quarters('kind.heavy_howitzer',[51,64,35,40,33,28,50,65,49,48,39,40,36,65,57,52,63,57,64,46,53,38,41,45,32,39,10,10],(1939,9),'LONG_WEAPONS')
quarters('kind.at_gun',[302,271,290,371,318,287,307,320,306,292,258,289,333,271,306,278,297,339,313,358,317,372,298,399,255,308,243,222],(1939,9),'LONG_WEAPONS','3.7, 4.7 and 5 cm')
quarters('kind.flak_heavy',[52,48,75,46,110,66,87,84,85,121,108,110,124,116,131,129,112,99,123,179,182,184,195,216,161,207,214,193],(1939,9),'LONG_WEAPONS','8.8 and 10.5 cm')
H.append('Lorries pieces')
s('kind.truck','1939-09','1939-12',4600,'pieces',O,'low','Between the 8,480 a month of the whole of 1939 and the 5,275 of 1940; civilian output was stopped when the war began (USSBS_MV)')
year('kind.truck',{1940:63296,1941:62400,1942:81279,1943:109085},'pieces','USSBS_MV')
year('kind.tractor',{1940:6435,1941:8821,1942:10733,1943:17535},'pieces','USSBS_MV')
H.append('Aircraft, pieces')
s('aircraft','1939-09','1939-12',691,'pieces','USSBS_AIR','medium','The mean of 1939')
year('aircraft',{1940:10286,1941:11776,1942:15556,1943:25527,1944:39807},'pieces','USSBS_AIR','high','MURRAY table XX has 10,826 for 1940')
s('kind.fighter','1939-09','1939-12',112,'pieces','WP_LUFT','medium')
year('kind.fighter',{1940:1667,1941:3018,1942:4583,1943:9508,1944:26117},'pieces','WP_LUFT','medium','With fighter-bombers and reconnaissance versions of the same models from 1941. MURRAY table XXII: 156 a month in 1940, 243 and 231 in the halves of 1941')
s('kind.bomber','1939-09','1939-12',184,'pieces','WP_LUFT','medium')
year('kind.bomber',{1940:3182,1941:3941,1942:4904,1943:5043,1944:3287},'pieces','WP_LUFT','medium','With the reconnaissance versions of the Ju 88')
s('kind.dive_bomber','1939-09','1939-12',33,'pieces','WP_LUFT','medium')
year('kind.dive_bomber',{1940:603,1941:500,1942:960,1943:1672,1944:1012},'pieces','WP_LUFT','medium')
H.append('U-boats, pieces')
for m,v in (('1939-09',1),('1939-11',2),('1940-01',2),('1940-05',3),('1940-06',3),('1940-11',6),('1940-12',9),('1941-03',11),('1941-06',14),('1941-08',19),('1941-09',24),('1941-12',22),('1942-02',16),('1942-04',17),('1942-06',21),('1942-09',18),('1942-11',23),('1942-12',23),('1943-01',22),('1943-03',27),('1943-05',26),('1943-06',25),('1943-09',21),('1943-10',25),('1943-11',25),('1943-12',28)): s('kind.submarine',m,m,v,'pieces','SALAVRAKOS','medium','Months given in table 11, captured boats (printed as +n) left out, from Germany and the Second World War VI. By the year the sources disagree: 1940 has 40 (HARRISON) or 68 (Overy, in SALAVRAKOS table 10), 1941 has 196 or 129' if m=='1939-09' else None)
H.append('Railway, pieces')
year('kind.locomotive',{1940:1688,1941:1918,1942:2637,1943:5243,1944:3495},'pieces','WW2W','low')
year('kind.wagon',{1940:28200,1941:44845,1942:60892,1943:66263,1944:45189},'pieces','WW2W','low')
H.append('Fuel, thousand tonnes: production in Germany, then use, then the stock at the end of the year')
year('made.avgas',{1940:643,1941:889,1942:1370,1943:1788,1944:998},'kt','USSBS_OIL'); year('made.petrol',{1940:1138,1941:1160,1942:1002,1943:1133,1944:935},'kt','USSBS_OIL'); year('made.diesel',{1940:781,1941:1114,1942:1285,1943:1358,1944:889},'kt','USSBS_OIL')
year('used.avgas',{1940:863,1941:1274,1942:1426,1943:1825,1944:1403},'kt','USSBS_EFF'); year('used.petrol',{1940:1811,1941:2504,1942:2089,1943:2101,1944:1805},'kt','USSBS_EFF'); year('used.diesel',{1940:1335,1941:1856,1942:1519,1943:1744,1944:1435},'kt','USSBS_EFF')
for y,(a,b,c) in {1939:(511,280,150),1940:(613,599,296),1941:(254,379,164),1942:(324,313,138),1943:(440,436,244),1944:(146,118,121)}.items():
    s('stock.avgas',f'{y}-12',f'{y}-12',a,'kt','USSBS_EFF'); s('stock.petrol',f'{y}-12',f'{y}-12',b,'kt','USSBS_EFF'); s('stock.diesel',f'{y}-12',f'{y}-12',c,'kt','USSBS_EFF')
year('civil.petrol',{1940:851,1941:640,1942:345,1943:298,1944:285},'kt','USSBS_OIL')
H.append('Other materials, thousand tonnes')
year('made.rubber',{1940:40,1941:69,1942:98,1943:117},'kt','USSBS_EFF'); year('made.aluminium',{1940:265.3,1941:315.6,1942:420,1943:432,1944:470},'kt','WW2W','low')
for y,v in {1940:7373,1941:13379,1942:13142,1943:14418,1944:8269}.items(): s('made.ore',f'{y}-01',f'{y}-12',round(v/12,1),'kt','LONG_STEEL','high','Iron content: dug in the Reich, and in occupied countries for it' if y==1940 else None)
for y,v in {1939:3000,1940:3100,1941:4800,1942:4600,1943:5700,1944:2000}.items(): s('stock.ore',f'{y}-12',f'{y}-12',v,'kt','LONG_STEEL')
s('imported.ore','1939-09','1939-12',500,'kt',O,'low','Iron content: the three named Swedish ports shipped 499 kt a month to all buyers (LONG_STEEL); other ports are left out')
year('imported.ore',{1940:6005,1941:5325,1942:5011,1943:5832},'kt','LONG_STEEL','high','Iron content')
H.append('People, millions, on 31 May')
for y,(g,wo) in {1940:(34.40,14.24),1941:(32.72,13.94),1942:(31.16,14.33),1943:(30.27,14.77),1944:(28.98,14.95)}.items():
    s('people.german',f'{y}-05',f'{y}-05',g,'million','OVERY'); s('people.women',f'{y}-05',f'{y}-05',wo,'million','OVERY','high','Table 12 times the share in table 13' if y==1940 else None)
for y,v in {1940:10.007,1941:9.262,1942:9.252,1943:9.008,1944:8.708}.items(): s('people.farm',f'{y}-05',f'{y}-05',v,'million','OVERY')
for y,(a,l,n) in {1940:(4.55,1.2,.25),1941:(5.0,1.68,.404),1942:(5.8,1.7,.58),1943:(6.55,1.7,.78),1944:(6.51,1.5,.81)}.items():
    s('service.army',f'{y}-06',f'{y}-06',a,'million','WP_WEHR','medium'); s('service.air',f'{y}-06',f'{y}-06',l,'million','WP_WEHR','medium'); s('service.navy',f'{y}-06',f'{y}-06',n,'million','WP_WEHR','medium')
for k,v in (('army',7.4),('air',2.0),('navy',.82)): s('service.'+k,'1944-07','1944-07',v,'million','SJB60','high','Peak strengths of July 1944: field army 4.4, replacement army 2.5 and Waffen-SS 0.5 counted together. Another series than the years before, which leave the Waffen-SS out: 0.6 million in 1944' if k=='army' else None)
H.append('Civilian consumption a head, 1938 = 1000')
for y,v in {1940:884,1941:819,1942:753,1943:753,1944:700}.items(): s('comfort',f'{y}-01',f'{y}-12',v,'index','OVERY','high','Table 6: old Reich' if y==1940 else None)
H.append('The army of spring 1940: vehicles in the army\'s hands on 1 May, pieces')
for d,v in (('pz1',1077),('pz2',1109),('pz35t',143),('pz38t',238),('pz3',381),('pz4',290),('stug3',23),('sdkfz251',None)):
    if v: s('held.'+d,'1940-04','1940-04',v,'pieces','PW_INV')
s('divisions','1940-05','1940-05',157,'divisions','WP_BOF','medium')
w('history.tsv',"What really happened, to compare the run with. per_month: the mean over the months from..to, both counted; stocks, strengths and holdings: the value at the end of the month.",['series','from','to','per_month','unit','source','confidence','note'],H)

exec(open(__file__.replace('record.py','facts.py')).read())
exec(open(__file__.replace('record.py','events.py')).read())
w('facts.tsv',"The record: what Germany and its helpers did, month by month, and what the forces of other states did in the lands of this war, with what the economy took by force. Statements of history in plain words, perpetrators named. The rules never read this file, and nothing the player does changes the numbers of foreign workers (docs/economy.md).\nEvery month has a line. confidence: empty is high; the report says when a figure is uncertain. place: longitude and latitude, where it is one place. by: the state or the army whose men did it, where it was not Germany.",['month','text','source','confidence','place','by'],F)

w('food.tsv',"Food taken from others: thousand tonnes a month of grain or its worth, by harvest year, August to July. The rules take it as far as the region named is held; no decision touches it.\nKLATT: as much as 25 million tonnes of flour equivalent in five years, eaten by the forces abroad or brought to Germany; 4 to 5 million tonnes of grain in 1943/44 from the Soviet Union and eastern Poland. How it divides between lands and years is ours.\nworkers: thousandths of the foreign workers and prisoners who came from there, from the month since on: ours, after HERBERT. None come from a land that was never held.",['id','name','region','1939','1940','1941','1942','1943','1944','workers','since','source','note'],[
('poland','Poland','kattowitz',40,70,80,115,115,80,270,'1939-10','KLATT','Division ours'),
('west','western and northern Europe','belgium',120,140,180,240,210,0,300,'1940-08','KLATT','Division ours. The west and Denmark; much was bought with money the occupied were made to pay'),
('soviet','the Soviet Union','krivoirog',0,0,230,330,700,0,430,'1941-12','KLATT','4 to 5 million tonnes in 1943/44 with eastern Poland, in history all of it before the Dnieper was lost in January 1944; the earlier years are ours'),
])
