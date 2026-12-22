"""For the five countries one can lead besides Germany (France, the United Kingdom, the Soviet Union, Italy, Spain): Italy's officers, orderlies, engineers and drivers, and the crews of the tanks.
Loaded by dress.py.

  Italy     TM-E 30-420, "Handbook on the Italian Military Forces", US War Department 1943 (archive.org), paragraphs 180 to 193: what is said beside ITALIAN in dress.py. Orderlies wear a plain white
            band, the cross is left off as everywhere. Tools of the engineers, and the brown belt of officers: general knowledge.
  Italian crews    a double-breasted three-quarter coat of leather over breeches, overalls with pockets on breast and thighs, a domed helmet with a roll round the brow and a neck guard, or the side cap; the
            bandolier of the cavalry with the pistol at its right; leather leggings (Plastic Soldier Review 2963). Helmet and coat black: Australian War Memorial C1278319 and collectors' descriptions found by
            search; the overalls are called blue there, khaki elsewhere: blue taken.
  French crews     the helmet of 1935 with a pad before and a rim behind, the leather jacket of 1935, one row of buttons, overalls under it, a scarf, a holster at the belt, officers with breeches, leggings
            and a shoulder strap (Plastic Soldier Review 2958). Khaki helmet by 1940 (collectors, Das Panzermuseum). The jacket's brown: general knowledge.
  British crews    the black beret of the Royal Tank Regiment since 1924 (1rtr.net). In France mostly battledress, or overalls of denim (collectors' talk, weak). Black overalls were worn from the King's
            review of July 1935 until the war (search result on the regiment's customs): BritishEarlyTanker. The denim's light brown: a guess.
  British early    until battledress came in 1939 (first parts of the army in France still went in it) the service dress: a khaki tunic with a turned down collar and two breast pockets, trousers and
            puttees; web gear of 1908 (Wikipedia, "British Battledress", "Service Dress"; a dealer's note on the tunic "of 1922"). Two sets of five small pouches, haversack at the left, bottle at the
            right, the brass, the stiff cap: general knowledge. Lewis guns until the Bren came: its making began in September 1937, the regular infantry had all theirs by June 1939 (Hansard,
            27 June 1939).
  Spanish crews    Franco's wore the service dress with a black beret (balagan.info, painting guide after Bueno). For the Republic's only this was found: jackets of brown or black leather and black
            berets were worn in its army (the same); that its crews wore them, and the blue overalls with the padded Soviet helmet, are guesses.
  Spain     the painting guides on balagan.info after Bueno (1971, 1983): Franco's officers greenish khaki, shirt light khaki, riding breeches, black boots, peaked cap; the Republic's army browner, belts
            brown, leather jackets for some, helmets dark greenish gray, or brown ones from France. The medical troops' yellow and the engineers' red piping are too fine to draw. Engineers' tools, the
            leaders' pistols: general knowledge.
  French riders    NO SOURCE FOUND for their dress: helmet, tunic, breeches and leather leggings, bandolier, the Berthier carbine (Wikipedia names it for the cavalry) from general knowledge.
"""
from kit import V, ring
import body as b
import gear as g
from kit import loft
from paint import C
from body import X, Y
from skel import CHEST, HEAD
import corps
from corps import crafts, coat
from dress import (tone, look, on, bandolier, pistol_l, pistol_r, glasses, maps, bread, twin, tools, neck_strap, webbing, i_mask, i_bottle, ITALIAN, I_BELT, I_FIGHT, I_SHOE, BLACK_CLOTH, BLACK_BOOT, P_BOOT, S_BOOT,
                   F_BOOT, FRENCH, BRITISH, SOVIET, S_TANK, b_mask, s_bottle, ystraps, gas_bag, hip, pack, bottle)
from early import SPANISH, MONO, S_HELMET, ADRIAN, RED

LOOKS = {}
LEATHER = tone('#2b2826')


def scarf(colour):
    """Wound round the neck, over the collar."""
    def put(m, q, d):
        if q <= 1:
            m.kind = 'cloth'
            rows = [ring(V(0.002, 0, z), X, Y, f, w, 10 if q == 0 else 6) + V(0.0, 0, 0) for z, f, w in ((1.468, 0.088, 0.094), (1.490, 0.100, 0.102), (1.516, 0.090, 0.092), (1.524, 0.072, 0.074))]
            for r in rows:
                r[:, 2] -= 0.16 * (r[:, 0] + 0.02)
            loft(m, rows, C['cloth'], tone(colour), (CHEST, HEAD, 0.8), crease=70, close=False)
    return put


eyes = lambda m, q, d: g.goggles(m, q)

# ---- Italy ----
I_CAP = ('side_cap', tone('#6b7062'))
LOOKS.update(crafts('Italian', ITALIAN, I_CAP, 'Carcano91', I_BELT))
FINE = tone('#7b7f73')                          # the officers' lighter and greyer cloth
I_STRAP = tone('#5a4334')
I_OFFICER = dict(ITALIAN, coat=FINE, legs=tone('#777b6f'), collar=(tone('#80857a'), 'cloth'), straps=(FINE, 'cloth'), stripe=BLACK_CLOTH, flare=0.036, boots=('tall', BLACK_BOOT, None), belt=(I_STRAP, '#8a7a55'), leather=I_STRAP)
I_PEAK = ('peaked_cap', FINE, FINE * 0.93, tone('#1d1b1a'))
I_WORK = dict(ITALIAN, belt=None, coat=tone('#74787a'), legs=tone('#707476'), lapels=tone('#74787a'))
LOOKS.update(
    ItalianOfficer=[look(I_OFFICER, None, (pistol_r, glasses, maps, bandolier(1)), I_PEAK, 1, 1), look(I_OFFICER, None, (pistol_r, maps), ('side_cap', FINE), 2, 0)],
    ItalianLeader=[look(I_OFFICER, 'Beretta34', (pistol_r, glasses, maps, bandolier(1)), None, i, i) for i in (0, 1)],
    ItalianStaffOfficer=[look(I_OFFICER, None, (maps,), I_PEAK, 2, 3), look(dict(I_OFFICER, belt=None), None, (), I_PEAK, 1, 0)],
    ItalianDriver=[look(coat(ITALIAN, '#666b5e', lapels=None) | dict(boots=('tall', BLACK_BOOT, None), belt=None), None, (), I_CAP, 1, 1), look(dict(ITALIAN, boots=('tall', BLACK_BOOT, None), belt=None), None, (), I_CAP, 2, 2)],
    ItalianRest=[look(dict(ITALIAN, belt=None), None, (), I_CAP, 1, 1), look(ITALIAN, None, (bread,), I_CAP, 2, 2), look(I_WORK, None, (), I_CAP, 0, 0)])       # gray for work: the handbook

# ---- The crews of the tanks ----
overalls = lambda c, **k: dict(MONO, **dict(dict(coat=tone(c), legs=tone(c), collar=(tone(c), 'cloth'), boots=('low', BLACK_BOOT, None), belt=None, lapels=None, stripe=None), **k))
I_HELMET, I_BLUE = ('tank_helmet', LEATHER), '#4c5362'
breast = lambda m, q, d: g.bandolier_pouches(m, q, tone('#6f7460'))
holster_r = on(lambda q, d: g.holster(q, tone('#6f7460')), -74, 1.06, 0.010)
I_COAT = dict(ITALIAN, coat=LEATHER, upper='coat_upper', skirt='coat_skirt', cut=dict(hem=0.58, z0=0.34, flare=0.030, thick=0.012), sleeve=1.10, stuff='leather', collar=(tone('#747969'), 'cloth'), lapels=LEATHER, straps=None, belt=None, boots=('tall', BLACK_BOOT, None))
F_LEATHER, F_KHAKI = tone('#4a372b'), tone('#80764f')
F_JACKET = dict(FRENCH, hat=('f35', tone('#565a41'), tone('#4a3323')), coat=F_LEATHER, upper='capote_upper', skirt='suit_skirt', cut=dict(hem=0.76, thick=0.010), sleeve=1.08, stuff='leather', collar=(F_LEATHER, 'cloth'), straps=None, legs=F_KHAKI, flare=0.0, boots=('low', F_BOOT, None))
B_BERET, B_WEB = ('beret', tone('#262627'), False), dict(belt=BRITISH['belt'], leather=BRITISH['leather'], canvas=BRITISH['canvas'])
S_PADDED = ('tank_helmet', tone('#3a332d'), 4)
LOOKS.update(
    ItalianTanker=[look(I_COAT, None, (breast, holster_r, eyes), I_HELMET, 1, 1), look(overalls(I_BLUE, lapels=tone(I_BLUE)), None, (breast, holster_r), I_HELMET, 2, 2), look(overalls(I_BLUE), None, (), I_CAP, 1, 0)],
    FrenchTanker=[look(F_JACKET, None, (pistol_r, scarf('#b0a57f')), None, 0, 1), look(overalls('#80764f', hat=F_JACKET['hat'], belt=FRENCH['belt'], leather=FRENCH['leather'], boots=('low', F_BOOT, None)), None, (pistol_r, eyes), None, 1, 0),
                  look(dict(F_JACKET, legs=FRENCH['legs'], flare=0.032, boots=('tall', F_BOOT, None)), None, (pistol_r, bandolier(1), scarf('#a79b78')), None, 2, 2)],
    BritishTanker=[look(BRITISH, None, (pistol_l,), B_BERET, 0, 1), look(overalls('#8a7d5c', **B_WEB), None, (pistol_l,), B_BERET, 1, 0), look(dict(BRITISH, belt=None), None, (scarf('#6f6a55'),), B_BERET, 2, 2)],
    BritishEarlyTanker=[look(overalls('#333436', **B_WEB), None, (pistol_l,), B_BERET, 0, 0), look(overalls('#333436'), None, (), B_BERET, 2, 1)],
    SovietTanker=[look(S_TANK, None, (pistol_r,), S_PADDED), look(S_TANK, None, (eyes,), S_PADDED, 1)],
    SpanishTanker=[look(dict(SPANISH, boots=('wrapped', BLACK_BOOT, tone('#726e4c'))), None, (pistol_r,), B_BERET, 0, 3),
                   look(dict(SPANISH, coat=tone('#3f3129'), upper='capote_upper', skirt='suit_skirt', cut=dict(hem=0.76, thick=0.010), stuff='leather', collar=(tone('#3f3129'), 'cloth')), None, (pistol_r,), B_BERET, 2, 1),
                   look(overalls('#474d5e', boots=('low', P_BOOT, None)), None, (eyes,), S_PADDED, 1, 2)])

# ---- Britain before battledress ----
SERVICE = dict(BRITISH, coat=tone('#756848'), upper='polish_upper', skirt='suit_skirt', legs=tone('#716546'), collar=(tone('#756848'), 'cloth'), straps=(tone('#756848'), 'cloth'), flare=0.012)
STIFF = ('peaked_cap', tone('#756848'), tone('#706344'), tone('#61553a'))


def ten(m, q, d):
    """The ten pouches of the web gear of 1908: five on either side."""
    for s in (1, -1):
        on(lambda q, d: g.three_pouches(q, d['canvas']), s * 36, 1.040, 0.008)(m, q, d)
        if q == 0:
            on(lambda q, d: g.two_pouches(q, d['canvas']), s * 36, 1.125, 0.012)(m, q, d)


haversack = on(lambda q, d: g.side_bag(q, d['canvas'], 0.27, 0.24, 0.07), 100, 1.01, 0.008, weight=hip(0))
E_OFFICER = dict(SERVICE, coat=tone('#7a6d4e'), upper='officer_upper', skirt='polish_skirt', collar=(corps.SHIRT, 'cloth'), lapels=tone('#7a6d4e'), legs=tone('#8d8464'), flare=0.030, boots=('tall', P_BOOT, None), belt=(tone('#6a4630'), '#a08d5a'), leather=tone('#6a4630'))
E_KIT = (ten, ystraps, haversack, s_bottle)
E_MARCH = E_KIT + (pack('#8a8760', None, wide=0.37, high=0.35, deep=0.13),)
LOOKS.update(
    BritishEarlyRifle=[look(SERVICE, 'LeeEnfield', E_KIT, None, 0, 0), look(SERVICE, 'LeeEnfield', E_MARCH, None, 1, 1), look(SERVICE, 'LeeEnfield', E_KIT, STIFF, 2, 2)],
    BritishEarlyLmg=[look(SERVICE, 'Lewis', (pistol_r, tools, ystraps, haversack), None, 1, 1), look(SERVICE, 'Lewis', (pistol_r, tools, ystraps, haversack), STIFF, 2, 3)],
    BritishEarlyBren=[look(SERVICE, 'Bren', (pistol_r, tools, ystraps, haversack), h, i, i + 1) for i, h in ((1, None), (2, STIFF))],
    BritishEarlyBare=[look(SERVICE, None, (ten, haversack), None, 0, 2), look(SERVICE, None, (), STIFF, 1, 0)],
    BritishEarlyOfficer=[look(E_OFFICER,
                              None, (pistol_l, maps, bandolier(1)) + ((glasses,) if i else ()), None if i else ('peaked_cap', tone('#7a6d4e'), tone('#756848'), tone('#5d5139')), i + 1, i) for i in (0, 1)],
    BritishEarlyLeader=[look(E_OFFICER, 'Nagant95', (pistol_l, glasses, maps, bandolier(1)), None, i, i) for i in (0, 1)],
    BritishEarlyRest=[look(dict(SERVICE, belt=None), None, (), STIFF, 0, 1), look(SERVICE, None, (haversack,), STIFF, 1, 2)],
    BritishEarlyDriver=[look(coat(SERVICE, '#6f6349'), None, (), STIFF, 1, 1), look(dict(SERVICE, belt=None), None, (), STIFF, 2, 0)])
LOOKS.update(crafts('BritishEarly', SERVICE, STIFF, 'LeeEnfield', (ten, ystraps, haversack)))

# ---- French riders ----
RIDER = dict(corps.F_TUNIC, boots=('tall', F_BOOT, None), flare=0.034)
R_KIT = (bandolier(1), gas_bag(98), bread)
LOOKS.update(
    FrenchRiderRifle=[look(RIDER, 'Mousqueton', R_KIT, None, 0, 0), look(RIDER, 'Mousqueton', (bandolier(1), gas_bag(98), bottle), None, 1, 1), look(dict(RIDER, coat=tone('#7e7356')), 'Mousqueton', R_KIT, None, 2, 2)],
    FrenchRiderLmg=[look(RIDER, 'Fm2429', (tools, gas_bag(98), bandolier(1)), None, 1, 1)],
    FrenchRiderBare=[look(RIDER, None, R_KIT, None, 0, 2), look(RIDER, None, (bandolier(1),), corps.F_CAP, 1, 0)])

# ---- Spain, both sides ----
KHAKI, BROWN = tone('#77734f'), tone('#7a6a4c')
PISTOL = 'Vis35'                                # stands for the Spanish pistols
S_BAG = (twin, bread)
for land, cloth, cap, helmet, legs in (('National', KHAKI, ('tassel_cap', KHAKI, RED), S_HELMET, '#726e4c'), ('Republic', BROWN, ('beret', tone('#4b4238'), False), ADRIAN, '#6e6148')):
    d = dict(SPANISH, coat=cloth, legs=tone(legs), collar=(cloth, 'cloth'), hat=helmet)
    LOOKS.update(crafts(land, d, cap, 'Mauser93' if land == 'National' else 'Mosin', S_BAG))
    peak = ('peaked_cap', cloth, cloth, tone('#2a2420'))
    o = dict(d, upper='officer_upper', skirt='polish_skirt', collar=(corps.SHIRT, 'cloth'), lapels=cloth, straps=None, flare=0.032, boots=('tall', BLACK_BOOT if land == 'National' else P_BOOT, None))
    jacket = dict(o, coat=tone('#43332a'), upper='capote_upper', skirt='suit_skirt', cut=dict(hem=0.76, thick=0.010), stuff='leather', collar=(tone('#43332a'), 'cloth'), lapels=None)
    LOOKS.update({land + 'Officer': [look(o, None, (pistol_r, glasses, bandolier(1)), peak, 1, 1), look(o if land == 'National' else jacket, None, (pistol_r, maps), cap if land == 'National' else peak, 0, 0)],
                  land + 'Leader': [look(o, PISTOL, (pistol_r, glasses, maps, bandolier(1)), None, i, i) for i in (0, 1)],
                  land + 'Rest': [look(dict(d, belt=None), None, (), cap, 1, 1), look(d, None, (bread,), cap, 0, 2)],
                  land + 'Driver': [look(dict(d, belt=None), None, (), cap, 2, 0), look(overalls('#5a6070', boots=('low', P_BOOT, None)), None, (), cap, 1, 1)]})
LOOKS['BritishAtRifle'] = [look(BRITISH, 'Boys', (pistol_l, b_mask, ystraps, s_bottle), None, 1, 1)]         # the Boys rifle, made by a-guns
