"""Who wears what. Everything is put together from body.py, gear.py and arms.py by soldier(); an army is a table of colours and a list of things.

LOOKS: name of the model -> list of variants, each a function of the level q. Names as in enum Model, else plain ones.
What each army wore in September 1939, and where that is from:
  Germans   field blouse M36 with dark green collar and shoulder straps, stone grey trousers, marching boots, helmet M35 (Wikipedia, "Uniforms of the German Army
            (1935-1945)"); black jacket and padded beret of the tank crews: usual descriptions.
  Poles     blouse wz. 36, khaki between brown and green, helmet wz. 31 with rough "Salamandra" paint, brown leather, ankle boots, light khaki canvas; the cavalry still
            in the crested French helmet, breeches and high brown boots, spurs (Warlord Games' uniform guide; Wikipedia, "Helm wz. 31"). Sabres hung on the saddle.
  Soviets   the shirt-tunic of 1935, wide breeches, helmet SSh-36 or side cap, boots with puttees, a greatcoat rolled over the shoulder (Plastic Soldier Review on sets of
            1939-41; Wikipedia, "SSh-36"). The pointed cap was a winter cap by then and is kept for the winter dress.
  French    single-breasted greatcoat of 1938, breeches, puttees to the knee; a third had the leather gear of 1935 by June 1940 (reviews of figures and Gun Mart's article, found by search);
            old Lebel and Berthier rifles for most (Wikipedia). Pack, bags and their places: a guess.
  British   battledress and the web gear of 1937, the gas mask high on the breast (film of the BEF described by the Imperial War Museum; Wikipedia, "1937 pattern web equipment"). Some still had
            the older service dress. Pack and tones: a guess.
  Slovaks   the Czechoslovak helmet of 1932 (Wikipedia, "Czechoslovak M32 helmet"); arms from Czechoslovak stocks, vz. 24 and ZB (general knowledge); the rest of the dress after the Polish one: a guess.
  Hungarians  the helmet a copy of the German one, painted field brown (Royal Hungarian Army, Osprey, introduction); the rest a guess.
  Italians  helmet of 1933 and puttees of 1928 (Wikipedia, "M33 helmet"; a supplier of re-enactors); grey-green tone and gear a guess.
  Romanians rifle vz. 24, ZB 30, khaki near the British (Goonhammer, North Star Figures); helmet from memory.
Guesses for all: the girth of clothes, exact places on the belt, every tone.
All tones are judged by eye, a little lighter than cloth in a cupboard, so that men stand out from the ground. No insignia of the German regime anywhere."""
import numpy as np
from kit import Mesh, V, srgb
from paint import C
from skel import *
import body as b
import gear as g
import arms

tone = lambda h: srgb(h) / 0.80                 # the picture's cloth is 0.8 light on average
SKINS = [tone('#c79a7c'), tone('#b98a69'), tone('#d0a88c'), tone('#a87c5e'), tone('#63483a')]          # the last two: men of North and of West and East Africa


def settle(m, deep=0.014):
    """Sets the head a little deeper between the shoulders, and what the hands hold where its bone rests."""
    p = np.concatenate(m.p)
    bone = np.array(m.b0)
    for k in (WEAPON, PROP, STRAP, STRAP + 1, STRAP + 2, BILEG, BILEG + 1):
        p[bone == k] += JOINT[WEAPON] if STRAP <= k < BILEG else JOINT[k]
    on = np.array(m.b0) == HEAD
    p[on, 2] -= deep * np.array(m.w)[on]
    m.p = [p]
    return m


def soldier(q, d, weapon=None, hat=None, gear=(), skin=0, build=0):
    """d: the dress. hat: (name, tints...) if not that of the dress. gear: functions of (mesh, level, dress)."""
    m = Mesh()
    stout = (0.0, 0.009, -0.006, 0.004)[build % 4]           # one man is stouter than another, and each has his own face
    b.THICK, b.FACE = d.get('cut', {}).get('thick', 0.0) + stout, b.FACES[build % 4]
    name, *tints = hat or d['hat']
    b.SHAPE = d.get('shape')
    put, covered = g.HATS[name]
    s = SKINS[skin]
    b.head(m, q, s, covered)
    b.hands(m, q, s * (1.0 if skin != 1 else 1.05))
    tall, leather, wrap = d['boots']            # 'tall', 'wrapped' or 'low', their leather, the tint of puttees
    b.trousers(m, q, d['legs'], grow=1 + stout * 7, flare=d.get('flare', 0.0), shins=leather if tall == 'tall' else wrap if tall == 'wrapped' else d['legs'], low=0.388 if tall != 'low' else 0.10)
    if tall == 'tall':
        b.boots(m, q, leather)
    elif tall == 'wrapped':
        b.boots(m, q, leather, chart='puttee', shin=wrap, shin_kind='cloth')
    else:
        b.boots(m, q, leather, shaft=0.17)
    b.pelvis(m, q, d['legs'], full=d['skirt'] is None)
    if d.get('stripe') is not None:
        g.stripes(m, q, d['stripe'], d.get('flare', 0.0), 1 + stout * 7)
    since = len(m.kinds)
    b.jacket(m, q, d['coat'], d['upper'], d['skirt'], **dict(d.get('cut', {}), thick=b.THICK))
    b.sleeves(m, q, d['coat'], grow=d.get('sleeve', 1.0) + stout * 7)
    b.collar(m, q, d['collar'][0], d['collar'][1])
    if d.get('lapels') is not None:             # the collar of an open tunic, lying round the neck
        g.lying_collar(m, q, d['lapels'])
    if d.get('stuff'):                          # a coat of leather
        m.kinds[since:] = [d['stuff']] * (len(m.kinds) - since)
    if d.get('straps') is not None:
        b.shoulder_straps(m, q, d['straps'][0], d['straps'][1])
    put(m, q, *tints)
    if name in g.HELMETS:
        g.chin_strap(m, q, tone('#8a8262') if name in ('mk1', 'ssh36') else d['leather'])
    if d.get('sash') is not None:               # a broad woollen sash under the belt
        at = len(m.kinds)
        b.belt(m, q, d['sash'], z=1.060, high=0.115, buckle=None)
        m.kinds[at:] = ['cloth'] * (len(m.kinds) - at)
    if d.get('belt') is not None:
        b.belt(m, q, d['belt'][0], buckle=d['belt'][1])
    for f in gear:
        f(m, q, d)
    if weapon:
        arms.GUNS[weapon](m, q)
    b.SHAPE = None
    return settle(m)


# ---- Things, by the dress's colours ----
def on(make, angle, z, off=0.0, lean=0.0, weight=None, far=1):
    """Something hung on the belt or back, up to the level `far`."""
    def put(m, q, d):
        if q <= far:
            b.hang(m, make(q, d), angle, z, off, lean, weight)
    return put


hip = lambda s: (HIPS, THIGH + LEG[s], 0.55)    # what hangs low on the hip gives way to the thigh
WOOD = tone('#8a6a45')


def three(m, q, d):
    for s in (1, -1):
        on(lambda q, d: g.three_pouches(q, d['leather']), s * 34, 1.040, 0.008)(m, q, d)


def twin(m, q, d):
    for s in (1, -1):
        on(lambda q, d: g.two_pouches(q, d['leather']), s * 38, 1.040, 0.008)(m, q, d)


bread = on(lambda q, d: g.bread_bag(q, d['canvas']), -118, 1.030, 0.004)
bottle = on(lambda q, d: g.canteen(q, d['felt']), -150, 1.030, 0.012)
spade = on(lambda q, d: g.spade(q, d['leather'], WOOD), 96, 1.030, 0.008, weight=hip(0))
tin = on(lambda q, d: g.gas_tin(q, d['tin']), 168, 1.090, 0.066, lean=8)
mess = on(lambda q, d: g.mess_tin(q, d['tin']), 180, 1.215, 0.004)
pistol_l, pistol_r = on(lambda q, d: g.holster(q, d['leather']), 72, 1.045, 0.008), on(lambda q, d: g.holster(q, d['leather']), -76, 1.045, 0.008)
tools = on(lambda q, d: g.pouch(q, d['leather'], 0.13, 0.13, 0.055), -34, 1.035, 0.008)
glasses = on(lambda q, d: g.pouch(q, d['leather'], 0.13, 0.15, 0.06), 30, 1.030, 0.010)
maps = on(lambda q, d: g.side_bag(q, d['leather'], 0.22, 0.20, 0.03), 108, 0.99, 0.010, weight=hip(0))
ystraps = lambda m, q, d: g.y_straps(m, q, d['leather'])
bandolier = lambda side: lambda m, q, d: g.cross_strap(m, q, d['leather'], side)
webbing = lambda side: lambda m, q, d: g.cross_strap(m, q, d['canvas'], side, 0.035)


def shelter_roll(m, q, d):
    if q <= 2:
        b.hang(m, g.roll(q, 0.40, 0.056, d['canvas'] * (0.92 if q <= 1 else 0.75), d['leather']), 180, 1.335, 0.0)


def pack(colour, blanket=None, hide=None, **size):
    """A pack high on the back."""
    def put(m, q, d):
        if q <= 2:
            b.hang(m, g.back_pack(q, tone(colour), leather=d['leather'], blanket=None if blanket is None else tone(blanket), hide=None if hide is None else tone(hide), **size), 180, 1.420, -0.004)
    return put


def rolled_coat(m, q, d):
    g.coat_roll(m, q, d['roll'])


def armband(colour, side=0):
    return lambda m, q, d: g.armband(m, q, tone(colour), side)


def gas_bag(angle=100, z=0.985):
    return on(lambda q, d: g.side_bag(q, d['canvas']), angle, z, 0.006, weight=hip(0 if angle > 0 else 1))


# ---- Germany ----
BLACK_BOOT = tone('#2b2622')
GERMAN = dict(hat=('stahlhelm', tone('#4b5044')), coat=tone('#676d61'), upper='german_upper', skirt='german_skirt', collar=(tone('#33473a'), 'collar'), straps=(tone('#33473a'), 'straps'), legs=tone('#74736c'),
              boots=('tall', BLACK_BOOT, None), belt=(BLACK_BOOT, '#8e8f88'), leather=BLACK_BOOT, canvas=tone('#77755a'), tin=tone('#5d6250'), felt=tone('#5b4634'))
G_CAP = ('side_cap', tone('#676d61'))
G_OFFICER = dict(GERMAN, coat=tone('#70735f'), legs=tone('#777870'), flare=0.030, hat=('peaked_cap', tone('#70735f'), tone('#33473a'), tone('#1d1b1a')))
G_TANK = dict(GERMAN, hat=('beret', tone('#2d2c2c')), coat=tone('#343333'), upper='tank_upper', skirt=None, collar=(tone('#343333'), 'cloth'), straps=(tone('#343333'), 'straps'), legs=tone('#343333'), boots=('low', BLACK_BOOT, None))
G_COAT = dict(GERMAN, coat=tone('#676a58'), upper='coat_upper', skirt='coat_skirt', cut=dict(hem=0.36, z0=0.34, flare=0.045, thick=0.012), sleeve=1.12)
belt_kit = (three, bread, bottle, tin, spade, ystraps)
G_FIGHT = belt_kit + (shelter_roll, mess)
G_MARCH, G_MARCH2 = (belt_kit + (pack('#6d6b52', '#6a6d5b', h),) for h in ('#553f2e', '#3d2f23'))      # the pack of 1934 with its flap of hide and the rolled greatcoat
G_MARCH3 = belt_kit + (pack('#6d6b52', '#6a6d5b'),)              # and one of canvas alone
G_GUNNER = (tools, pistol_l, bread, bottle, tin, spade, ystraps, mess)

# ---- Poland ----
P_BOOT = tone('#4d3626')
POLISH = dict(hat=('wz31', tone('#626044')), coat=tone('#7a7150'), upper='polish_upper', skirt='polish_skirt', collar=(tone('#77704f'), 'patches'), straps=(tone('#7a7150'), 'cloth'), legs=tone('#72694a'),
              boots=('wrapped', P_BOOT, tone('#6d6547')), belt=(tone('#5f4330'), '#85806a'), leather=tone('#6a4a34'), canvas=tone('#8b8060'), tin=tone('#6a6749'), felt=tone('#77704f'), roll=tone('#6f6549'))
UHLAN = dict(POLISH, hat=('adrian', tone('#666347'), tone('#726d50')), boots=('tall', P_BOOT, None), flare=0.030)
P_CAP = ('rogatywka', tone('#7a7150'))
P_COAT = dict(POLISH, coat=tone('#756b4c'), upper='coat_upper', skirt='coat_skirt', cut=dict(hem=0.36, z0=0.34, flare=0.045, thick=0.012), sleeve=1.12)
P_TANK = dict(POLISH, hat=('adrian', tone('#4a4236')), coat=tone('#4b4037'), upper='coat_upper', skirt='coat_skirt', cut=dict(hem=0.58, z0=0.34, flare=0.02, thick=0.008), collar=(tone('#4b4037'), 'cloth'), straps=None, boots=('low', P_BOOT, None))
p_spade = on(lambda q, d: g.spade(q, d['leather'], WOOD), 110, 1.030, 0.008, weight=hip(0))
P_BELT = (three, bread, gas_bag(98), ystraps)
P_FIGHT = P_BELT + (p_spade,)
P_MARCH = P_FIGHT + (pack('#8b8060', '#6f6549', wide=0.31, high=0.32),)      # the canvas pack wz. 33 with the rolled greatcoat
P_GUNNER = (tools, pistol_l, bread, gas_bag(98), ystraps)
U_KIT = (three, bread, gas_bag(98), bandolier(1))

# ---- Soviet Union ----
S_BOOT = tone('#2f2925')
SOVIET = dict(hat=('ssh36', tone('#545a41')), coat=tone('#87805a'), upper='soviet_upper', skirt='soviet_skirt', collar=(tone('#837c57'), 'patches'), straps=None, legs=tone('#736d4c'), flare=0.030, cut=dict(hem=0.775),
              boots=('wrapped', S_BOOT, tone('#45433a')), belt=(tone('#5b4030'), '#8a7a55'), leather=tone('#60432f'), canvas=tone('#827b59'), tin=tone('#5e6147'), felt=tone('#757050'), roll=tone('#726a5c'))
S_RIDER = dict(SOVIET, boots=('tall', S_BOOT, None))
S_CAP = ('side_cap', tone('#87805a'))
S_TANK = dict(SOVIET, hat=('beret', tone('#35302b'), False), coat=tone('#4c4f57'), legs=tone('#4c4f57'), straps=None, collar=(tone('#4c4f57'), 'cloth'), flare=0.0, boots=('low', S_BOOT, None))
S_WINTER = dict(SOVIET, hat=('budenovka', tone('#77705f')), coat=tone('#756e60'), upper='coat_upper', skirt='coat_skirt', cut=dict(hem=0.34, z0=0.34, flare=0.045, thick=0.012), sleeve=1.12)
S_QUILT = dict(SOVIET, hat=('ushanka', tone('#77705f'), tone('#8d8678')), coat=tone('#7b7456'), upper='quilt_upper', skirt='quilt_skirt', cut=dict(hem=0.72, thick=0.016), sleeve=1.16)
s_bottle = on(lambda q, d: g.canteen(q, d['canvas']), -112, 1.030, 0.008)
s_spade = on(lambda q, d: g.spade(q, d['canvas'], WOOD), -140, 1.030, 0.008, weight=hip(1))
S_BELT = (twin, gas_bag(96, 0.97), webbing(-1), s_bottle)
S_FIGHT = S_BELT + (rolled_coat,)
S_PACK = S_BELT + (s_spade, pack('#827b59', '#726a5c', wide=0.30, high=0.30, deep=0.13))        # the canvas knapsack of 1938 with the coat folded round it
sack = lambda m, q, d: (b.hang(m, g.duffel(q, d['canvas'] * 1.03), 180, 1.400, -0.002), g.y_straps(m, q, d['canvas'], 0.030)) if q <= 2 else None
S_SACK = (twin, gas_bag(96, 0.97), s_bottle, s_spade, sack)
s_pans = on(lambda q, d: g.pouch(q, d['canvas'], 0.24, 0.24, 0.09), -100, 0.98, 0.006, weight=hip(1))       # the bag with spare pans
S_GUNNER = (tools, gas_bag(96, 0.97), webbing(-1), s_pans, rolled_coat)

# ---- France, Britain, Slovakia ----  first versions
F_BOOT = tone('#4a3527')
FRENCH = dict(hat=('adrian', tone('#565a41'), tone('#565a41')), coat=tone('#776b4d'), upper='capote_upper', skirt='coat_skirt', cut=dict(hem=0.44, z0=0.34, flare=0.055, thick=0.010), sleeve=1.10, collar=(tone('#776b4d'), 'patches'), straps=None,
              legs=tone('#746a4f'), flare=0.030, boots=('wrapped', F_BOOT, tone('#6c6248')), belt=(tone('#7a5536'), '#8a7a55'), leather=tone('#7a5536'), canvas=tone('#8a8260'), tin=tone('#5a5d45'), felt=tone('#7a7152'), roll=tone('#6e6348'))
# On the march the front corners of the skirts were buttoned back. The older coat with two rows of buttons was the commoner one until 1940, the new one had one row (Plastic Soldier Review on a
# set of 1939-40, which also names the pouches of 1916, the water bottle of 1935, the gas mask's bag at the side, puttees).
FRENCH = dict(FRENCH, cut=dict(FRENCH['cut'], turned=True))
F_OLD = dict(FRENCH, coat=tone('#7c7153'), upper='coat_upper', collar=(tone('#7c7153'), 'patches'))
F_TUNIC = dict(FRENCH, coat=tone('#7a6f50'), upper='polish_upper', skirt='suit_skirt', cut=dict(hem=0.74), sleeve=1.0, collar=(tone('#7a6f50'), 'patches'))
F_KIT = (three, bread, bottle, gas_bag(98), webbing(-1), ystraps, pack('#8a8260', '#766b4e', wide=0.30, high=0.30))
F_FIELD = (three, bread, bottle, gas_bag(98), webbing(-1), ystraps, rolled_coat)          # packs left behind, the blanket over the shoulder
BRITISH = dict(hat=('mk1', tone('#585b42')), coat=tone('#6d6146'), upper='battle_upper', skirt=None, collar=(tone('#6d6146'), 'cloth'), straps=(tone('#6d6146'), 'cloth'), legs=tone('#6a5f45'), boots=('wrapped', S_BOOT, tone('#8f8863')),
               belt=(tone('#8a8760'), '#a08d5a'), leather=tone('#8a8760'), canvas=tone('#8a8760'), tin=tone('#585b42'), felt=tone('#7a704f'), roll=tone('#6d6146'))
b_pouch = lambda m, q, d: [on(lambda q, d: g.pouch(q, d['canvas'], 0.12, 0.20, 0.07, (0.95, 1)), s * 36, 1.10, 0.008)(m, q, d) for s in (1, -1)]
b_mask = on(lambda q, d: g.side_bag(q, d['canvas'], 0.26, 0.24, 0.09), 6, 1.33, 0.004, weight=(CHEST, CHEST, 1), far=2)         # the respirator worn high on the breast
B_KIT = (b_pouch, b_mask, ystraps, s_bottle, on(lambda q, d: g.side_bag(q, d['canvas'], 0.28, 0.25, 0.10), 180, 1.36, 0.004, weight=(CHEST, SPINE, 0.8), far=2))
cape = lambda m, q, d: b.hang(m, g.roll(q, 0.34, 0.045, tone('#6f6d48'), None), 180, 1.425, 0.060) if q <= 1 else None      # the gas cape rolled on top of the small pack
B_CAPE = B_KIT + (cape,)
B_MARCH = (b_pouch, b_mask, ystraps, s_bottle, pack('#8a8760', None, wide=0.38, high=0.36, deep=0.14))                 # marching order with the large pack; the haversack at the left hip
B_MARCH += (on(lambda q, d: g.side_bag(q, d['canvas'], 0.28, 0.25, 0.09), 100, 1.00, 0.008, weight=hip(0)),)
SLOVAK = dict(POLISH, hat=('vz32', tone('#545a41')), coat=tone('#6f6e50'), legs=tone('#6c6a4d'), collar=(tone('#6f6e50'), 'patches'), straps=(tone('#6f6e50'), 'cloth'), boots=('wrapped', P_BOOT, tone('#66644a')))


# ---- Romania, Hungary, Italy ----  first versions: Romanian khaki close to the British (Goonhammer's painting guide), rifle vz. 24 and ZB 30 (North Star Figures);
# all the rest from general knowledge, not checked against a source
ROMANIAN = dict(POLISH, hat=('m27', tone('#5a5c42')), coat=tone('#75694a'), legs=tone('#6f6446'), collar=(tone('#75694a'), 'patches'), straps=(tone('#75694a'), 'cloth'), boots=('wrapped', P_BOOT, tone('#6b6045')), roll=tone('#6e6349'))
HUNGARIAN = dict(POLISH, hat=('stahlhelm', tone('#625a43')), coat=tone('#7a6b4b'), legs=tone('#75674a'), collar=(tone('#7a6b4b'), 'patches'), straps=(tone('#7a6b4b'), 'cloth'), boots=('wrapped', P_BOOT, tone('#6e6247')), roll=tone('#6e6249'))
# Italy, by the US Army's handbook TM-E 30-420 of 1943, paragraphs 181 to 193: gray-green; until June 1940 (and until the stocks were worn out) a black collar on the open coat; gray-green shirt and tie,
# wrapped leggings, black shoes; officers a cap with a black leather peak, a lighter and greyer cloth, broad black stripes on the breeches, black boots; since then the same coat for all. The gas mask T.35 in
# its round canvas bag at the hip, the haversack on a strap (found by search: the masks' wiki, a museum of Lombardy). Leather painted gray-green, the pouches' strap round the neck: general knowledge.
# Badges of the arms, the stars on the collar and the emblems of the regime's own militia are left off.
I_SHOE, BLACK_CLOTH = tone('#2f2b28'), tone('#2c2c2c')
ITALIAN = dict(POLISH, hat=('m33', tone('#5b6054')), coat=tone('#6b7062'), upper='italian_upper', legs=tone('#696e61'), flare=0.025, collar=(tone('#747969'), 'cloth'), lapels=BLACK_CLOTH, straps=(tone('#6b7062'), 'cloth'), belt=(tone('#6f7460'), '#85806a'),
               leather=tone('#6f7460'), boots=('wrapped', I_SHOE, tone('#666b5e')), canvas=tone('#7c7d68'), roll=tone('#6a6f62'), felt=tone('#6b6f5f'), tin=tone('#686c5c'))
neck_strap = lambda m, q, d: g.neck_strap(m, q, d['leather'])
i_mask = on(lambda q, d: g.gas_tin(q, d['canvas']), 104, 1.030, 0.045, lean=6, weight=hip(0))
i_bottle = on(lambda q, d: g.canteen(q, d['felt']), -104, 1.030, 0.012)
I_BELT = (twin, neck_strap, bread, i_mask)
I_FIGHT = I_BELT + (i_bottle, rolled_coat)          # the pack left behind, the blanket and tent over the shoulder
I_MARCH = I_BELT + (i_bottle, pack('#74775f', '#6a6f62', wide=0.31, high=0.32))
I_GUNNER = (tools, pistol_l, neck_strap, bread, i_mask)


def look(d, weapon=None, gear=(), hat=None, skin=0, build=None):
    f = lambda q: soldier(q, d, weapon, hat, gear, skin, skin if build is None else build)
    f.how = dict(d=d, weapon=weapon, gear=gear, hat=hat, skin=skin, build=skin if build is None else build)         # for near.py, which dresses the same man anew
    return f


def armed(name, d, rifle, lmg, sets, gunner, bare_sets=None, hats=None):
    """The three models of a dress: with the rifle, the light machine gun, bare hands. sets: the gear of each variant."""
    hats = hats or [None] * len(sets)
    LOOKS[name + 'Rifle'] = [look(d, rifle, s, h, i % 3, i) for i, (s, h) in enumerate(zip(sets, hats))]
    LOOKS[name + 'Lmg'] = [look(d, lmg, gunner, h, (i + 1) % 3, i + 1) for i, h in enumerate(hats[:2])]
    LOOKS[name + 'Bare'] = [look(d, None, s, h, i % 3, i + 2) for i, (s, h) in enumerate(zip(bare_sets or sets, hats))]


LOOKS = {}
armed('German', GERMAN, 'Kar98k', 'MG34', [G_FIGHT, belt_kit + (mess,), G_MARCH3, G_MARCH, G_FIGHT, G_MARCH2], G_GUNNER, [(three, bread, bottle, tin), (three, bread, bottle, tin, ystraps), (three, tin)])
armed('Polish', POLISH, 'Kb29', 'Wz28', [P_FIGHT, P_MARCH, P_FIGHT + (bottle,)], P_GUNNER, [(three, bread, gas_bag(98)), (three, gas_bag(98))])
armed('Uhlan', UHLAN, 'Kbk29', 'Wz28', [U_KIT, U_KIT + (bottle,)], (tools, pistol_l, bread, gas_bag(98), bandolier(1)))
armed('Soviet', SOVIET, 'Mosin', 'DP', [S_FIGHT, S_FIGHT, S_PACK, S_BELT, S_SACK, S_SACK], S_GUNNER, [S_BELT, S_BELT, S_BELT], [None, S_CAP, None, S_CAP, None, S_CAP])
armed('SovietRider', S_RIDER, 'Mosin', 'DP', [(twin, webbing(-1), bandolier(1)), (twin, webbing(-1), bandolier(1))], (tools, webbing(-1), s_pans), None, [None, S_CAP])
armed('French', FRENCH, 'Lebel86', 'Fm2429', [F_KIT] * 4, F_KIT[1:])
for i, rifle in enumerate(('Lebel86', 'Berthier07', 'Berthier07', 'Mas36')):         # old rifles for most, the new one for some
    LOOKS['FrenchRifle'][i] = look((F_OLD, F_OLD, FRENCH, F_TUNIC)[i], rifle, F_KIT if i != 1 else F_FIELD, None, i % 3, i)
LOOKS['FrenchBare'] = LOOKS['FrenchBare'][:3]
armed('British', BRITISH, 'LeeEnfield', 'Bren', [B_KIT, B_CAPE, B_MARCH], B_KIT)
armed('Slovak', SLOVAK, 'Vz24', 'Zb30', [P_FIGHT, P_MARCH], P_GUNNER)
armed('Romanian', ROMANIAN, 'Vz24', 'Zb30', [P_FIGHT, P_MARCH], P_GUNNER)
armed('Hungarian', HUNGARIAN, 'Mannlicher35', 'Solothurn31', [P_FIGHT, P_MARCH], P_GUNNER)
armed('Italian', ITALIAN, 'Carcano91', 'Breda30', [I_FIGHT, I_MARCH, I_BELT + (i_bottle,)], I_GUNNER, [(twin, neck_strap, bread), (twin, i_mask), (bread,)])

def winter(d, colour, hem=0.36):
    """The same man in his greatcoat."""
    return dict(d, coat=tone(colour), lapels=None, upper='coat_upper', skirt='coat_skirt', cut=dict(hem=hem, z0=0.34, flare=0.045, thick=0.012), sleeve=1.12, collar=(tone(colour), 'patches'))


for name, d, rifle, colour, kit in (('Slovak', SLOVAK, 'Vz24', '#6c6a4d', P_FIGHT), ('Romanian', ROMANIAN, 'Vz24', '#716548', P_FIGHT), ('Hungarian', HUNGARIAN, 'Mannlicher35', '#766748', P_FIGHT), ('Italian', ITALIAN, 'Carcano91', '#676c5f', I_BELT),
                                    ('British', BRITISH, 'LeeEnfield', '#6f6349', (three, b_mask, s_bottle)), ('French', dict(FRENCH, roll=tone('#6e6348')), 'Berthier07', '#6f6449', F_KIT[:-1] + (rolled_coat,))):
    LOOKS[name + 'Winter'] = [look(winter(d, colour), rifle, kit, None, i, i) for i in (0, 1)]
LOOKS.update(
    GermanAtRifle=[look(GERMAN, 'PzB38', G_GUNNER)],
    GermanLeader=[look(G_OFFICER, 'P08', (pistol_l, glasses, maps), ('stahlhelm', tone('#4b5044')), i, i) for i in (0, 1)],          # officers in the fight, pistol in hand
    PolishLeader=[look(UHLAN, 'Vis35', (pistol_r, glasses, maps, bandolier(1)), ('wz31', tone('#626044')), i, i) for i in (0, 1)],
    SovietLeader=[look(S_RIDER, 'Nagant95', (pistol_r, glasses, maps, bandolier(1)), S_CAP if i else None, i, i) for i in (0, 1)],
    GermanOfficer=[look(G_OFFICER, None, (pistol_l, glasses, maps, bandolier(-1))), look(G_OFFICER, None, (pistol_l, maps), ('stahlhelm', tone('#4b5044')), 1)],
    GermanNco=[look(GERMAN, 'MP38', (tools, glasses, maps, bread, tin, ystraps), None, 1)],
    GermanMedic=[look(GERMAN, None, (tools, glasses, bread, bottle, tin, armband('#cfcabd')), None, 2)],        # a plain white band; the red cross itself is protected and left off
    GermanTanker=[look(G_TANK, None, (pistol_l,)), look(G_TANK, None, (), None, 1), look(G_TANK, None, (pistol_l,), ('side_cap', tone('#343333')), 2)],
    GermanRest=[look(GERMAN, None, (), G_CAP), look(GERMAN, None, (bread,), G_CAP, 1), look(dict(GERMAN, belt=None), None, (), G_CAP, 2)],
    GermanWinter=[look(G_COAT, 'Kar98k', G_FIGHT), look(G_COAT, 'Kar98k', belt_kit, None, 1)],
    PolishOfficer=[look(UHLAN, None, (pistol_r, glasses, maps, bandolier(1)), P_CAP)],
    PolishAtRifle=[look(POLISH, 'Wz35', P_GUNNER)],
    PolishTanker=[look(P_TANK, None, (pistol_r,)), look(P_TANK, None, (), None, 1)],
    PolishRest=[look(POLISH, None, (), P_CAP), look(POLISH, None, (bread,), P_CAP, 1), look(dict(POLISH, belt=None), None, (), P_CAP, 2)],
    PolishWinter=[look(P_COAT, 'Kb29', P_FIGHT), look(P_COAT, 'Kb29', P_FIGHT, P_CAP, 1)],
    SovietOfficer=[look(S_RIDER, None, (pistol_r, glasses, maps, bandolier(1)), ('peaked_cap', tone('#87805a'), tone('#6e3a34'), tone('#1d1b1a')))],
    SovietTanker=[look(S_TANK, None, (pistol_r,)), look(S_TANK, None, (), None, 1)],
    SovietRest=[look(SOVIET, None, (), S_CAP), look(SOVIET, None, (s_bottle,), S_CAP, 1), look(dict(SOVIET, belt=None), None, (), S_CAP, 2)],
    SovietWinter=[look(S_WINTER, 'Mosin', S_BELT), look(S_QUILT, 'Mosin', S_BELT, None, 1)])
LOOKS.update({name: [lambda q, f=f: settle(f(q))] for name, f in g.PROPS.items()})
import civil, services, early, corps, five, special      # noqa: E402  people without uniform; services; dress of 1936; special troops and all who are not riflemen; Italy, Spain and the crews of tanks
LOOKS.update({**civil.LOOKS, **services.LOOKS, **early.LOOKS, **corps.LOOKS, **five.LOOKS, **special.LOOKS})
LANDS5 = {**five.LOOKS, **special.LOOKS}           # a job of their own in men.py
SIZE = {**civil.SIZE, **services.SIZE}                             # how large the game draws a model, where it is not 1
