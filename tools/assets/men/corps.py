"""Special troops and those who are not riflemen: engineers, signallers, drivers, medical orderlies, the wounded, officers of the west, naval infantry, border troops and police under arms.
Loaded by dress.py; put together from the same parts.

Known:
  KOP       the frontier corps of Poland wore the army's dress and gear; only its round cap was its own: khaki with a dark blue band 6.5 cm wide, a black peak with a metal edge, piped in green
            (Muzeum Polskich Formacji Granicznych, "Umundurowanie zolnierzy KOP"); in the field they were to look like other troops.
  Customs   the Border Guard (Straz Graniczna) had the same cap with a green band (the same page says that today's guard took it over from them); the rest here after the army's: a guess.
  Danzig    the police had field grey uniforms and German helmets from the winter of 1936 on (alexanderandsonsrestorations.com on the Danzig police helmet).
  Schleswig-Holstein's assault company was more an assault engineer unit than infantry (Wikipedia, "Marinestosstruppkompanie"); its dress was not found: field grey with the army's gear is assumed
            for it, blue pea jacket and helmet for sailors sent ashore. The garrison of Westerplatte were soldiers of the army: PolishRifle.
  Hel, Gdynia  the dress of the naval rifle battalions and of sailors ashore was not found: army khaki with a dark blue beret for the first, blue jackets and the army's helmet for the others are guesses.
  10th Motorised Cavalry Brigade of Poland: German helmets of the World War (Wikipedia, "Stahlhelm": M1918 in September 1939); a photograph of October 1938 shows officers of its anti-tank squadron in
            black leather jackets and black helmets "wz. 16" (article in Krzysztofory, journals.akademicka.pl). That all wore the helmet black, and khaki cloth under it, is assumed.
White bands without the cross, no eagles, no emblems."""
from kit import V, srgb
import body as b
import gear as g
import civil, services
from dress import (tone, look, soldier, armed, on, hip, bandolier, armband, webbing, pistol_l, pistol_r, glasses, maps, bread, bottle, tin, spade, mess, tools, three, twin, ystraps, gas_bag, rolled_coat, pack, shelter_roll, s_bottle, s_spade, p_spade, belt_kit,
                   GERMAN, G_OFFICER, G_CAP, G_COAT, G_FIGHT, G_GUNNER, POLISH, P_COAT, P_CAP, P_TANK, P_FIGHT, P_GUNNER, P_BELT, UHLAN, SOVIET, S_CAP, S_BELT, S_GUNNER, S_TANK, FRENCH, F_TUNIC, BRITISH, B_KIT, b_mask, b_pouch, SLOVAK, BLACK_BOOT, P_BOOT, S_BOOT)

LOOKS = {}
WHITE = '#cfcabd'
F_CAP, B_CAP = ('side_cap', tone('#7a6f50')), ('side_cap', tone('#6d6146'))
SK_CAP = ('side_cap', tone('#6f6e50'))
LANDS = dict(German=(GERMAN, G_CAP, 'Kar98k', (three, bread, bottle, tin)), Polish=(POLISH, P_CAP, 'Kb29', (three, bread, gas_bag(98))), Soviet=(SOVIET, S_CAP, 'Mosin', S_BELT), French=(F_TUNIC, F_CAP, 'Mas36', (three, bread, gas_bag(98))),
             British=(BRITISH, B_CAP, 'LeeEnfield', (b_pouch, b_mask)))
satchel = on(lambda q, d: g.side_bag(q, tone('#5b4030'), 0.25, 0.21, 0.09), 100, 1.00, 0.008, weight=hip(0))           # the orderly's bag of dressings
satchel_r = on(lambda q, d: g.side_bag(q, d['canvas'], 0.22, 0.20, 0.08), -100, 1.00, 0.008, weight=hip(1))
phone_box = on(lambda q, d: g.side_bag(q, tone('#4a3a2c'), 0.24, 0.24, 0.10), 104, 0.98, 0.008, weight=hip(0))
cutters = on(lambda q, d: g.pouch(q, d['leather'], 0.10, 0.24, 0.05), -34, 1.02, 0.008)
long_spade = lambda m, q, d: b.hang(m, g.spade(q, d['leather'], tone('#8a6a45')), 150, 1.42, 0.020) if q <= 1 else None
reel = lambda m, q, d: (b.hang(m, g.reel(q, d['canvas']), 180, 1.400, -0.002), g.y_straps(m, q, d['canvas'], 0.030)) if q <= 2 else None
wireless = lambda c: lambda m, q, d: (b.hang(m, g.set_box(q, tone(c)), 180, 1.400, -0.002), g.y_straps(m, q, d['leather'], 0.030)) if q <= 2 else None
arm_tied = lambda side: lambda m, q, d: g.armband(m, q, tone(WHITE), side)
in_sling = lambda m, q, d: g.lace(m, q, tone(WHITE))
linen = ('head_bandage', tone(WHITE))

RADIO = {'German': '#5d6250', 'Polish': '#6a6749', 'Soviet': '#5e6147', 'French': '#5a5d45', 'British': '#585b42', 'Italian': '#666a5c', 'BritishEarly': '#585b42'}


def crafts(land, d, cap, rifle, belt):
    """The medical orderlies, the hurt, engineers and signallers of a country, from its rifleman's dress."""
    bare, out = dict(d, belt=None), {}
    out[land + 'Medic'] = [look(d, None, (satchel, satchel_r, armband(WHITE)), None, 2, 1), look(d, None, (satchel, armband(WHITE)), cap, 1, 0)]
    # Who is hurt lays his gear down: no helmet, no pouches, a bandage. Nothing more is shown.
    out[land + 'Wounded'] = [look(bare, None, (), linen, 0, 1), look(bare, None, (in_sling,), cap, 1, 2), look(d, None, (arm_tied(1),), linen, 2, 0), look(bare, None, (arm_tied(0),), cap, 0, 3)]
    out[land + 'Engineer'] = [look(d, rifle, belt + (cutters, long_spade), None, i, i + 1) for i in (0, 1)]
    out[land + 'EngineerBare'] = [look(d, None, (tools, cutters), None, 1, 3), look(bare, None, (), cap, 2, 0)]
    out[land + 'Signaller'] = [look(d, None, (reel, tools), None, 0, 2), look(d, None, (wireless(RADIO.get(land, '#5f6250')), tools), None, 1, 1), look(d, None, (phone_box,), cap, 2, 0)]
    out[land + 'Wireless'] = [look(bare, None, (), ('headset', cap[1]), 1, 2)]
    return out


for land, parts in LANDS.items():
    LOOKS.update(crafts(land, *parts))

coat = lambda d, c, **k: dict(d, coat=tone(c), upper='coat_upper', skirt='coat_skirt', cut=dict(hem=0.36, z0=0.34, flare=0.045, thick=0.012), sleeve=1.12, collar=(tone(c), 'cloth'), straps=None, **k)
SHIRT = tone('#998d6b')
F_OPEN = dict(F_TUNIC, upper='officer_upper', collar=(SHIRT, 'cloth'), lapels=tone('#7a6f50'))
LOOKS.update(
    GermanDriver=[look(coat(GERMAN, '#5f6256'), None, (), G_CAP, 1, 1), look(dict(GERMAN, belt=None), None, (), G_CAP, 0, 2)],
    PolishDriver=[look(P_TANK, None, (), ('rogatywka', tone('#7a7150')), 1, 1), look(dict(POLISH, belt=None), None, (), P_CAP, 0, 2)],
    SovietDriver=[look(S_TANK, None, (), S_CAP, 1, 1), look(dict(SOVIET, belt=None), None, (), S_CAP, 0, 2)],
    FrenchDriver=[look(coat(FRENCH, '#4b4037', boots=('low', S_BOOT, None)), None, (), F_CAP, 1, 1)],
    BritishDriver=[look(coat(BRITISH, '#6f6349'), None, (), B_CAP, 1, 1), look(dict(BRITISH, belt=None), None, (), B_CAP, 2, 0)],
    # officers: open tunic, breeches and high boots or leggings, the tall round cap of the French, the flat one of the British
    FrenchOfficer=[look(dict(F_OPEN, coat=tone('#80755a'), lapels=tone('#80755a'), boots=('tall', P_BOOT, None), flare=0.034, belt=(tone('#7a5536'), '#8a7a55')), None, (pistol_r, glasses, maps, bandolier(1)), ('stiff_cap', tone('#80755a'), tone('#2a2420'), tone('#6b5f45')), 0, 1),
                   look(dict(F_OPEN, boots=('tall', P_BOOT, None), flare=0.034), None, (pistol_r, maps), None, 1, 0)],
    FrenchLeader=[look(dict(F_OPEN, boots=('tall', P_BOOT, None), flare=0.034), 'Vis35', (pistol_r, glasses, maps, bandolier(1)), None, i, i) for i in (0, 1)],
    FrenchRest=[look(dict(F_TUNIC, belt=None), None, (), F_CAP, 0, 1), look(F_TUNIC, None, (bread,), F_CAP, 1, 2), look(dict(FRENCH, belt=None, cut=dict(FRENCH['cut'], turned=False)), None, (), F_CAP, 2, 0)],
    BritishOfficer=[look(dict(BRITISH, coat=tone('#74684a'), upper='officer_upper', collar=(SHIRT, 'cloth'), lapels=tone('#74684a'), skirt='polish_skirt', legs=tone('#8d8464'), flare=0.026, boots=('tall', P_BOOT, None), belt=(tone('#6a4630'), '#a08d5a'), leather=tone('#6a4630')), None, (pistol_l, maps, bandolier(1)), ('peaked_cap', tone('#74684a'), tone('#74684a'), tone('#5d5139')), 2, 1),
                    look(BRITISH, None, (pistol_l, glasses, maps, b_mask), None, 1, 0)],
    BritishLeader=[look(BRITISH, 'Nagant95', (pistol_l, glasses, maps, b_mask), None, i, i) for i in (0, 1)],
    BritishRest=[look(dict(BRITISH, belt=None), None, (), B_CAP, 0, 1), look(BRITISH, None, (b_mask,), B_CAP, 1, 2)],
    SlovakOfficer=[look(dict(SLOVAK, boots=('tall', P_BOOT, None), flare=0.030), None, (pistol_r, glasses, maps, bandolier(1)), ('peaked_cap', tone('#6f6e50'), tone('#6f6e50'), tone('#2a2420')), 1, 1)],
    SlovakLeader=[look(dict(SLOVAK, boots=('tall', P_BOOT, None), flare=0.030), 'Vis35', (pistol_r, glasses, maps, bandolier(1)), None, 0, 2)],
    SlovakRest=[look(dict(SLOVAK, belt=None), None, (), SK_CAP, 0, 0), look(SLOVAK, None, (bread,), SK_CAP, 1, 1)],
    # staff officers: carmine stripes would be too fine to see; bareheaded or in the cap, with maps, no field gear
    GermanStaffOfficer=[look(G_OFFICER, None, (maps,), None, 1, 1), look(dict(G_OFFICER, belt=None), None, (), None, 2, 0)],
    PolishStaffOfficer=[look(dict(UHLAN, belt=POLISH['belt']), None, (maps, bandolier(1)), P_CAP, 1, 1), look(dict(UHLAN, belt=None), None, (), P_CAP, 2, 0)])


def names(name, d, rifle, lmg, sets, gunner, hats=None, bare=None):
    hats = hats or [None] * len(sets)
    LOOKS[name + 'Rifle'] = [look(d, rifle, s, h, i % 3, i) for i, (s, h) in enumerate(zip(sets, hats))]
    if lmg:
        LOOKS[name + 'Lmg'] = [look(d, lmg, gunner, hats[0], 1, 1)]
    LOOKS[name + 'Bare'] = [look(d, None, s, h, (i + 1) % 3, i + 2) for i, (s, h) in enumerate(zip(bare or sets[:2], hats))]


# ---- The fleets' men ashore ----
BLUE = tone('#33394a')
JACKET = dict(coat=tone('#30353f'), upper='coat_upper', skirt='suit_skirt', cut=dict(hem=0.70, thick=0.008), collar=(tone('#30353f'), 'cloth'), straps=None, legs=tone('#30353f'))
G_BLUE, P_BLUE = dict(GERMAN, **JACKET), dict(POLISH, **dict(JACKET, legs=tone('#33384a')), boots=('low', P_BOOT, None))
names('GermanMarine', GERMAN, 'Kar98k', 'MG34', [belt_kit, belt_kit + (long_spade,), (three, bread, tin, ystraps, cutters)], G_GUNNER)
names('GermanLanding', G_BLUE, 'Kar98k', 'MG34', [(three, bread, tin), (three, bread), (three, tin, ystraps)], G_GUNNER, [None, ('sailor_cap', tone('#363c4a'), tone('#23252a')), None])
names('PolishMarine', POLISH, 'Kb29', 'Wz28', [P_FIGHT, P_FIGHT, P_BELT], P_GUNNER, [('beret', tone('#343a4a'), False), None, ('beret', tone('#343a4a'), False)])
names('PolishLanding', P_BLUE, 'Kb29', 'Wz28', [(three, bread, gas_bag(98)), (three, bread), (three, gas_bag(98), bandolier(1))], P_GUNNER, [None, ('sailor_cap', tone('#373d4d'), tone('#23252a')), None])

# ---- On the frontier and in the streets ----
KOP = ('peaked_cap', tone('#7a7150'), tone('#343a4e'), tone('#1d1b1a'))
GUARD = dict(POLISH, coat=tone('#6d7050'), legs=tone('#676a4c'), collar=(tone('#5b6b4a'), 'cloth'), boots=('tall', P_BOOT, None), flare=0.026, hat=('peaked_cap', tone('#6d7050'), tone('#4c6147'), tone('#1d1b1a')))
names('PolishFrontier', POLISH, 'Kb29', 'Wz28', [(three, bread, ystraps), (three, bread, gas_bag(98)), P_FIGHT], P_GUNNER, [KOP, None, KOP])
names('PolishBorderGuard', GUARD, 'Kbk29', None, [(three, bandolier(1)), (three, maps)], ())
P_POLICE = dict(POLISH, coat=tone('#454a59'), legs=tone('#454a59'), collar=(tone('#454a59'), 'cloth'), straps=None, boots=('tall', BLACK_BOOT, None), flare=0.026, leather=BLACK_BOOT, belt=(BLACK_BOOT, '#8e8f88'))
names('PolishPolice', P_POLICE, 'Kbk29', None, [(three, bandolier(1)), (three, gas_bag(98))], (), [('peaked_cap', tone('#454a59'), tone('#3c4150'), tone('#1d1b1a')), None])
names('GermanPolice', dict(GERMAN, coat=tone('#646b5a'), collar=(tone('#54483c'), 'cloth'), legs=tone('#646b5a')), 'Kar98k', 'MP38', [(three, bread, tin), (three, bandolier(-1))], (three, bread))
names('PolishMotor', dict(POLISH, hat=('m18', tone('#3d3d3b')), boots=('low', P_BOOT, None)), 'Kb29', 'Wz28', [(three, bread, gas_bag(98), ystraps), P_FIGHT, (three, bread, gas_bag(98))], P_GUNNER)
LOOKS['PolishMotorOfficer'] = [look(dict(UHLAN, coat=tone('#32302e'), upper='coat_upper', skirt='suit_skirt', cut=dict(hem=0.70, thick=0.008), collar=(tone('#32302e'), 'cloth'), straps=None), None, (pistol_r, glasses, maps, bandolier(1)), ('m18', tone('#3d3d3b')) if i == 0 else ('beret', tone('#2f2e2c'), False), i, i)
                               for i in (0, 1)]
