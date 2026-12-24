#!/usr/bin/env python3
"""Write data/world/owners.tsv: to whom each unit of Natural Earth's admin-1 belonged on 1 January 1936 and 1 September 1939.

    world_owners.py NE_DIR [OHM_DIR]    NE_DIR: the folder with ne_10m_admin_1_states_provinces.{shp,dbf} (version 5.1, public domain)
                                        OHM_DIR: ohm_geom_*.json, the states and colonies of OpenHistoricalMap (CC0) with their lines. A point inside each unit is
                                        looked up there for both days; where it has the same owner, `source` says so and the confidence is high, else it is medium at most

The rules stand here: first the rule for the whole of a present state, then single units. Change them here and run it again; what a unit's
outline cannot show is drawn in data/world/cuts.tsv. Needs pyshp, and numpy and shapely for OHM_DIR.
"""
import glob, json, os, sys
import shapefile

BOX = (-25, 34, 60, 72)            # Europe's present map (docs/map.md): there the owners come from europe.areas, and the rows here are coarse

# present state: 1936 1939 | source | confidence | note        owner(holder)
STATES = """
ABW CUR CUR
AFG AF AF
AGO ANG ANG
AIA LEW LEW
ALB AL AL(IT)
ALD FI FI
AND AD AD
ARE TRU TRU
ARG AR AR
ARM SU SU
ASM ASA ASA
ATA - - | memory | high | Nobody's; claimed in parts by Britain, Australia, New Zealand, France, Norway, and by Germany in 1939
ATC AU AU
ATF MAD MAD | memory | medium | Administered from Madagascar since 1924
ATG LEW LEW
AUS AU AU
AUT AT DE
AZE SU SU
BDI RUU RUU
BEL BE BE
BEN DAH DAH
BFA ICO ICO | memory | medium | Upper Volta was dissolved on 1 January 1933 and divided between Ivory Coast, French Sudan and Niger; by the old districts
BGD IND IND
BGR BG BG
BHR BAH BAH
BHS BHM BHM
BIH YU YU
BLM GDL GDL
BLR SU SU
BLZ BHO BHO
BMU BER BER
BOL BO BO | memory | high | The Chaco: held by Paraguay since the armistice of 12 June 1935; the border of the treaty of 1938 is close to today's
BRA BR BR
BRB BAR BAR
BRN BRU BRU
BTN BT BT
BWA BEC BEC
CAF OUB OUB
CAN CA CA
CHE CH CH
CHL CL CL
CHN CN CN
CIV ICO ICO
CLP FOC FOC | memory | medium | French by the award of 1931
CMR FCM FCM
COD BCO BCO
COG MCO MCO
COK COO COO
COL CO CO
COM CMO CMO
CPV CVE CVE
CRI CR CR
CSI AU AU
CUB CU CU
CUW CUR CUR
CYM JAM JAM | memory | high | Dependency of Jamaica
CYN CYP CYP
CYP CYP CYP
CZE CZ BMV
DEU DE DE
DJI FSO FSO
DMA LEW LEW | memory | high | Dominica was of the Leeward Islands until the end of 1939
DNK DK DK
DOM DO DO
DZA ALG ALG
ECU EC EC | memory | medium | The Oriente was disputed with Peru until the war of 1941; both sides held the posts of the status quo of 1936
EGY EG EG
ERI ERI ERI
ESB CYP CYP
ESP ES ES
EST EE EE
ETH ET ET(IT) | memory | high | Conquered by Italy from October 1935 to May 1936 and annexed on 9 May 1936; parts were never subdued
FIN FI FI
FJI FIJ FIJ
FLK FKL FKL
FRA FR FR
FRO FRO FRO
FSM SSM SSM
GAB GAB GAB
GBR GB GB
GEO SU SU
GGY GB GB
GHA GCO GCO
GIB GIB GIB
GIN GUI GUI
GMB GAM GAM
GNB PGU PGU
GNQ SPG SPG
GRC GR GR
GRD WIN WIN
GRL GRL GRL
GTM GT GT
GUM GUM GUM
GUY BGU BGU
HKG HKG HKG
HMD AU AU | memory | medium | British until 1947
HND HN HN
HRV YU YU
HTI HT HT
HUN HU HU
IDN NEI NEI
IMN GB GB
IND IND IND | memory | high | British provinces and princely states together
IOA STS STS | memory | high | Christmas Island and the Cocos Islands were ruled from Singapore
IOT MAS MAS | memory | high | The Chagos Islands were ruled from Mauritius
IRL IE IE
IRN IR IR
IRQ IQ IQ
ISL IS IS
ISR PAL PAL
ITA IT IT
JAM JAM JAM
JEY GB GB
JOR TRJ TRJ
JPN JP JP
KAB SU SU
KAS IND IND
KAZ SU SU
KEN KEN KEN
KGZ SU SU
KHM CAM CAM
KIR GEI GEI
KNA LEW LEW
KOR KOR KOR
KOS YU YU
KWT KUW KUW
LAO LAO LAO
LBN LEB LEB
LBR LR LR
LBY LBY LBY
LCA WIN WIN
LIE LI LI
LKA CEY CEY
LSO BAS BAS
LTU LT LT
LUX LU LU
LVA LV LV
MAC MAC MAC
MAF GDL GDL
MAR MOR MOR
MCO MC MC
MDA RO RO
MDG MAD MAD
MDV MLD MLD
MEX MX MX
MHL SSM SSM
MKD YU YU
MLI FSU FSU
MLT MLT MLT
MMR BUR BUR | memory | high | A province of India until 1 April 1937
MNE YU YU
MNG MN MN
MNP SSM SSM
MOZ MOZ MOZ
MRT MAU MAU
MSR LEW LEW
MUS MAS MAS
MWI NYA NYA
MYS UMS UMS
NAM SWA SWA
NCL NCA NCA
NER FNI FNI
NFK NFK NFK
NGA NIG NIG
NIC NI NI
NIU COO COO
NLD NL NL
NOR NO NO
NPL NP NP
NRU NAU NAU
NZL NZ NZ
OMN OM OM
PAK IND IND
PAN PA PA
PCN PIT PIT
PER PE PE
PGA COC TAI | memory | medium | France took the islands in 1933; Japan annexed them on 30 March 1939 and put them under Formosa
PHL PHI PHI
PLW SSM SSM
PNG NGM NGM
POL PL PL
PRI PUR PUR
PRK KOR KOR
PRT PT PT
PRY PY PY
PSX PAL PAL
PYF FOC FOC
QAT QAT QAT
ROU RO RO
RUS SU SU
RWA RUU RUU
SAH SPS SPS
SAU SA SA
SDN SUD SUD
SDS SUD SUD
SEN SEN SEN
SGP STS STS
SGS FKL FKL | memory | high | Falkland Islands Dependencies
SHN SHE SHE
SLB BSI BSI
SLE SLE SLE
SLV SV SV
SMR SM SM
SOL BSO BSO
SOM ISO ISO
SPM SPQ SPQ
SRB YU YU
STP STP STP
SUR SUR SUR
SVK CZ SK
SVN YU YU
SWE SE SE
SWZ SWZ SWZ
SXM CUR CUR
SYC SEY SEY
SYR SYR SYR
TCA JAM JAM | memory | high | Dependency of Jamaica
TCD CHD CHD
TGO FTO FTO
THA TH TH
TJK SU SU
TKM SU SU
TLS PTT PTT
TON TGA TGA
TTO TRI TRI
TUN TUN TUN
TUR TR TR
TUV GEI GEI
TWN TAI TAI
TZA TAG TAG
UGA UGA UGA
UKR SU SU
UMI US US
URY UY UY
USA US US
USG US US | memory | high | Leased from Cuba since 1903
UZB SU SU
VAT VA VA
VCT WIN WIN
VEN VE VE
VGB LEW LEW
VIR VIR VIR
VNM ANN ANN
VUT NHE NHE
WLF WAF WAF
WSB CYP CYP
WSM WSA WSA
YEM YE YE
ZAF ZA ZA
ZMB NRH NRH
ZWE SRH SRH
"""

# Units: codes without the present state's letters | 1936 1939 | source | confidence | note
UNITS = """
BFA 2823 2822 2818 2806 2808 2807 2802 2801 | FSU FSU | memory | medium | Old districts of Ouahigouya and Tougan, given to French Sudan
BFA 2874 2184 2875 2183 2878 2805 2876 2877 | FNI FNI | memory | medium | Old districts of Fada N'Gourma and Dori, given to Niger
BGR @Dobrich @Silistra | RO RO
BLR @Brest @Grodno | PL PL
CAN 686 | NFL NFL | memory | high | Labrador by the award of 1927
CHN 1839 1828 1813 | MCK MCK
CHN 1838 | SHN SHN | memory | medium | The unit holds four lands of the time; see its cuts. What is left here is Suiyuan
CHN 1811 1155 1816 | HOC CN | memory | medium | The Hopei-Chahar council; from July 1937 in the war
CHN 1805 | SHN SHN
CHN 1804 | NEA CN
CHN 1150 | NEA CN | memory | medium | Yu Xuezhong's 51st Army of the North-eastern Army at Lanchow from the end of 1935
CHN 1803 | MNS MNS | memory | medium | The south of the present unit (Kuyuan, Haiyuan) was Kansu's
CHN 1151 | MTS MTS
CHN 1756 | SIK SIK
CHN 1662 | TIB TIB | memory | medium | As far as the upper Yangtze, the line of the truce of 1932 to 1933
CHN 1809 1154 | SZC CN
CHN 1810 | YUN YUN
CHN 1152 | KWS KWS
CHN 1180 | KTG CN
CHN 1775 | KTG CN(JP) | memory | medium | Japanese landings from 10 February 1939: the coast; the mountains stayed with Chinese and Communist bands
CHN 1814 | SHT CN
PFA 00? | CN CN | memory | medium | Claimed by China and by France for Annam; nobody lived there in 1936; Annamese police since July 1938, Japanese beside them
CMR 1477 799 | BCM BCM
CZE @Karlovarsk @Ústeck @Libereck | CZ DE
CZE @Moravskoslez @Olomouck | CZ BMV
ESP @Ceuta @Melilla | ES ES
FRA 2000 | FGU FGU
FRA 4603 | GDL GDL
FRA 1442 | MQE MQE
FRA 4601 | REU REU
FRA 4602 | CMO CMO
GAB @Haut-Ogoou | MCO MCO | memory | medium | Of Middle Congo from 1925 to 1946
HRV @Istar @Zadar | IT IT
IND 3262 | FRI FRI | memory | high | Pondicherry, Karikal, Mahé, Yanaon; Chandernagore stands in places.tsv
IND 3265 2445 | PTI PTI
IND 3259 | SKM SKM
LTU @Vilni | PL PL
LTU @Klaip | LT DE
MDA @Transn @Stîng | SU SU
MAR 3456 3469 | SPS SPS
MRT 2796 2797 | FSU FSU | memory | medium | The Hodh was French Sudan's until 1944
MYS 4833 1145 1139 | STS STS
MYS 4831 1146 1147 1137 1148 4832 | FMS FMS
MYS 1186 | NBO NBO
MYS 1187 | SAR SAR
NLD 5149 5147 5148 | CUR CUR
NZL 5472 | TOK TOK
NOR 901 | NO NO | memory | high | Svalbard, Norwegian since 1925; Soviet and Norwegian mines
PNG 1249 1244 1252 1254 1256 1246 1248 | PPA PPA
POL 3142 3143 3141 @Opol @Warmi | DE DE
RUS 2616 | SU SU | memory | high | The south of Sakhalin and the Kuriles were Japan's: see the cuts
RUS 2605 | TUV TUV
RUS 2324 | DE DE
TUR @Hatay | ALX TR | memory | high | The Sanjak of Alexandretta; Turkey's from the treaty of 23 June 1939
TWN 3415 | CN CN(JP) | memory | high | Quemoy, of Fukien; taken by the Japanese navy on 26 October 1937
TZA 3380 3383 3381 3337 3384 | ZAN ZAN
UKR @viv @Ternopil @Ivano @Volyn @Rivne | PL PL
UKR @Transcarp | CZ HU
UKR @Chernivtsi | RO RO
USA 3563 | ALA ALA
USA 3517 | HAW HAW
VNM 429 450 451 452 453 454 455 457 458 459 460 461 462 463 464 466 467 468 469 470 471 511 512 5483 4600 | TON TON
VNM 444 483 484 495 497 498 499 500 501 502 503 504 505 506 507 508 509 510 4834 | COC COC
YEM 3511 332 3497 157 336 334 | ADP ADP
YEM 3510 | ADC ADC
"""


# What OpenHistoricalMap calls the lands of our ids
OHM = """
Aden Colony=ADC
Aden Protectorate=ADP
Alawite State=SYR
Albanian Kingdom=AL
Andorra=AD
Anglo-Egyptian Sudan=SUD
Argentina=AR
Ashanti Colony=GCO
Australia=AU NFK NGM PPA
Austria=AT
Bechuanaland Protectorate=BEC
Belgian Congo=BCO
Belgium=BE
Bhutan=BT
Bolivia=BO
Brazil=BR
British Burma=BUR
British Cameroons=BCM
British Ceylon=CEY
British Cyprus=CYP
British Guiana=BGU
British Honduras Colony=BHO
British Hong Kong=HKG
British Kenya=KEN
British Mauritius=MAS
British Protectorate of Brunei=BRU
British Protectorate of Sarawak=SAR
British Raj=ADC BUR IND SKM
British Solomon Islands Protectorate=BSI
British Somaliland=BSO
British Windward Islands=WIN
Canada=CA
Cayman Islands=JAM
Chile=CL
China=CN HOC KTG KWS MNS NEA SHN SHT SIK SZC YUN
Colombia=CO
Colony and Protectorate of Nigeria=NIG
Colony of Barbados=BAR
Colony of Basutoland=BAS
Colony of Bermuda=BER
Colony of French Guiana=FGU
Colony of Guadelupe=GDL
Colony of Jamaica=JAM
Colony of Madagascar and Dependencies=CMO MAD
Colony of Mozambique=MOZ
Colony of Seychelles=SEY
Colony of the Bahamas=BHM
Colony of the Straits Settlement=STS
Commission Government of Newfoundland=NFL
Commonwealth of the Philippines=PHI
Cook Islands=COO
Costa Rica=CR
Crown Colony of Malta=MLT
Cuba=CU
Czechoslovakia=CZ
Denmark=DK FRO GRL IS
Dominican Republic=DO
Dominion of Newfoundland=NFL
Dutch East Indies=NEI
Ecuador=EC
El Salvador=SV
Emirate of Transjordan=TRJ
Empire of Japan=JP KOR SSM TAI
Estonia=EE
Ethiopian Empire=ET
Federated Malay States=FMS
Finland=FI
French Cameroon=FCM
French Equatorial Africa=CHD GAB MCO OUB
French Establishments in Oceania=FOC
French Republic=ALG FR MC
French Settlements in India=FRI
French Somaliland=FSO
French West Africa=DAH FNI FSU FTO GUI ICO MAU SEN
French protectorate in Morocco=MOR
French protectorate of Tunisia=TUN
Gambia Colony and Protectorate=GAM
German Reich=BMV DE
Gibraltar=GIB
Gold Coast Colony=GCO
Greece=GR
Guatemala=GT
Guernsey=GB
Haiti=HT
Hashemite Kingdom of Iraq=IQ
Honduras=HN
Indochinese Union=ANN CAM COC LAO TON
Iran=IR
Ireland=IE
Irish Free State=IE
Isle of Man=GB
Italian East Africa=ERI ET ISO
Italian Eritrea=ERI
Italian Libya=LBY
Italian Somaliland=ISO
Italian protectorate of Albania=AL
Italy=IT
Jabal al-Druze=SYR
Jersey=GB
Johore Protectorate=UMS
Kedah Protectorate=UMS
Kelantan Protectorate=UMS
Kingdom of Afghanistan=AF
Kingdom of Egypt=EG
Kingdom of Hungary=HU
Kingdom of Iceland=IS
Kingdom of Romania=RO
Kingdom of Sine=SEN
Kingdom of Yemen=YE
Kingdom of Yugoslavia=YU
Kingdom of the Netherlands=CUR NL SUR
La Réunion=REU
Latvia=LV
Lebanese Republic=LEB
Liberia=LR
Liechtenstein=LI
Lithuania=LT
Luxembourg=LU
Maldives Protectorate=MLD
Manchukuo=MCK
Mexico=MX
Mongolian People's Republic=MN
Nauru=NAU
Nepal=NP
New Hebrides / Nouvelles-Hébrides=NHE
Nicaragua=NI
North Borneo=NBO
Northern Rhodesia=NRH
Northern Territories=GCO
Norway=NO
Nyasaland Protectorate=NYA
Palestine Mandate=PAL
Panama=PA
Paraguay=PY
Perlis Protectorate=UMS
Peru=PE
Pitcairn Islands=PIT
Poland=PL
Portugal=PT
Portuguese Angola=ANG
Portuguese Cape Verde=CVE
Portuguese Guinea=PGU
Portuguese India=PTI
Portuguese Macau=MAC
Portuguese São Tomé and Príncipe=STP
Portuguese Timor=PTT
Protectorate of Bahrain=BAH
Protectorate of Kuwait=KUW
Protectorate of Qatar=QAT
Protectorate of Tonga=TGA
Protectorate of Uganda=UGA
Ruanda-Urundi=RUU
Saint Helena Crown Colony=SHE
Saint Pierre and Miquelon=SPQ
San Marino=SM
Saudi Arabia=SA
Siam=TH
Sierra Leone Protectorate=SLE
Slovak Republic=SK
Southern Rhodesia=SRH
Spain=ES SPG SPS
Sultanate of Muscat and Oman=OM
Swaziland Protectorate=SWZ
Sweden=SE
Switzerland=CH
Syrian Republic=ALX SYR
Tanganyika Territory=TAG
Territory of Western Samoa=WSA
Thailand=TH
Tibet=TIB
Trengganu Protectorate=UMS
Trinidad and Tobago Colony=TRI
Trucial States=TRU
Tsardom of Bulgaria=BG
Turkey=TR
Tuvan People's Republic=TUV
Union of South Africa=SWA ZA
United Kingdom=GB
United States of Venezuela=VE
Uruguay=UY
Vatican City=VA
Wallis and Futuna Colony=WAF
Zanzibar Protectorate=ZAN
"""


def agree(units, folder):
    """The units (code, outline, owner on both days) to which OpenHistoricalMap gives the same owners."""
    import numpy as np
    from shapely.geometry import shape
    ids = {}
    for line in OHM.strip().splitlines():
        name, _, of = line.partition("=")
        ids[name] = set(of.split())
    at, same = [], [[False, False] for _ in units]
    for _, outline, _ in units:
        g = shape(outline.__geo_interface__)
        g = max(getattr(g, "geoms", [g]), key=lambda q: q.area)
        p = g.buffer(0).representative_point()
        at.append((p.x, p.y))
    at = np.array(at)
    for file in sorted(glob.glob(os.path.join(folder, "ohm_geom_*.json"))):
        for e in json.load(open(file, encoding="utf-8"))["elements"]:
            t, b = e["tags"], e["bounds"]
            days = [t.get("start_date", "0") <= day < t.get("end_date", "9999") for day in ("1936-01-01", "1939-09-01")]
            who = ids.get(t.get("name:en") or t.get("name"))
            ways = [np.array([(v["lon"], v["lat"]) for v in m["geometry"] if v]) for m in e["members"] if m["type"] == "way" and m.get("role") in ("outer", "inner", "")]
            if not who or not any(days) or not ways:
                continue
            p, q = np.concatenate([w[:-1] for w in ways]), np.concatenate([w[1:] for w in ways])
            for i in np.nonzero((at[:, 0] >= b["minlon"]) & (at[:, 0] <= b["maxlon"]) & (at[:, 1] >= b["minlat"]) & (at[:, 1] <= b["maxlat"]))[0]:
                x, y = at[i]
                over = (p[:, 1] > y) != (q[:, 1] > y)
                a, c = p[over], q[over]
                if (a[:, 0] + (y - a[:, 1]) / (c[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0]) > x).sum() % 2:
                    for k in (0, 1):
                        same[i][k] |= days[k] and units[i][2][k] in who
    return {u[0] for u, s in zip(units, same) if all(s)}


def split(text):
    owner, _, holder = text.partition("(")
    return ("" if owner == "-" else owner), holder.rstrip(")")


def rows(ne):
    states, units, names = {}, {}, []
    for line in STATES.strip().splitlines():
        part = [p.strip() for p in line.split("|")] + ["", "", ""]
        a3, was, then = part[0].split()
        states[a3] = (split(was), split(then), part[1] or "memory", part[2] or "high", part[3])
    for line in UNITS.strip().splitlines():
        part = [p.strip() for p in line.split("|")] + ["", "", "", ""]
        a3, *codes = part[0].split()
        was, then = part[1].split()
        rule = (split(was), split(then), part[2] or "memory", part[3] or "high", part[4])
        for c in codes:
            if c[0] == "@":
                names.append([a3, c[1:], rule, 0])
            else:
                units[(a3, c)] = rule
    seen = set()
    reader = shapefile.Reader(os.path.join(ne, "ne_10m_admin_1_states_provinces.shp"), encoding="utf-8")
    for s in reader.iterShapeRecords():
        r, box = s.record, s.shape.bbox
        code, a3 = r["adm1_code"], r["adm0_a3"]
        rule, key = states[a3], (code[:3], code[4:])
        if key in units:
            rule = units[key]
            seen.add(key)
        for n in names:
            if n[0] == a3 and n[1] in (r["name"] or ""):
                rule, n[3] = n[2], n[3] + 1
        inside = box[0] >= BOX[0] and box[1] >= BOX[1] and box[2] <= BOX[2] and box[3] <= BOX[3]
        apart = box[0] > BOX[2] or box[2] < BOX[0] or box[1] > BOX[3] or box[3] < BOX[1]
        yield s.shape, code, r["name"] or r["admin"], rule, "europe" if inside else "world" if apart else "edge"
    for u in set(units) - seen:
        print("no such unit:", u, file=sys.stderr)
    for n in names:
        if not n[3]:
            print("no such name:", n[0], n[1], file=sys.stderr)


def cuts(path):
    of = {}
    if os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            if line.startswith("#") or line.startswith("id\t"):
                continue
            c = line.rstrip("\n").split("\t")
            for u in c[2].split(";"):
                of.setdefault(u, []).append(c[0])
    return lambda code: ";".join(i for u, ids in of.items() if u == code or u[-1:] == "*" and code.startswith(u[:-1]) for i in ids)


HEAD = """# To whom each unit of Natural Earth's admin-1 (10 m, version 5.1, public domain) belonged on 1 January 1936 and 1 September 1939. Written by tools/oob/world_owners.py, where the rules
# stand by state and by unit; change them there. adm1: the field adm1_code of its file.
# owner   id of countries.tsv, the smallest land that has one (a colony, not its master; countries.tsv says who holds it). Empty: nobody's
# holder  whose army stood there as the master, where it was not the owner's
# map     europe: whole inside the present map of Europe, where the owners come from europe.areas and these rows are coarse; edge: partly; world: outside
# source  ohm: OpenHistoricalMap has the same owner at a point inside the unit on both days
# cut     rows of cuts.tsv that divide the unit. Where one of them names an owner, it goes before the unit's
"""

if __name__ == "__main__":
    here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../data/world/")
    of = cuts(here + "cuts.tsv")
    units = list(rows(sys.argv[1]))
    same = agree([(code, outline, (rule[0][0], rule[1][0])) for outline, code, _, rule, _ in units], sys.argv[2]) if len(sys.argv) > 2 else set()
    out = []
    for _, code, name, (was, then, source, sure, note), where in units:
        if code in same:
            source, sure = "ohm" if source == "memory" else source + "; ohm", "high" if sure == "high" or not note else sure
        elif source == "memory" and sure == "high":
            sure = "medium"
        out.append("\t".join([code, name, *was, *then, where, of(code), source, sure, note]) + "\n")
    open(here + "owners.tsv", "w", encoding="utf-8").write(HEAD + "adm1\tname\towner_1936\tholder_1936\towner_1939\tholder_1939\tmap\tcut\tsource\tconfidence\tnote\n" + "".join(sorted(out)))
    print(len(out), "units,", len(same), "as in OpenHistoricalMap")
