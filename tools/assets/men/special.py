"""Troops with a dress of their own: Italy's Alpini, Bersaglieri, Blackshirts and colonial troops; Spain's Moroccans, Requetes, Civil Guard and Assault Guard; the mountain, fortress and African troops of
France; the Red Army before its helmet of 1936. Loaded by dress.py. No badges, no emblems of parties or of the regimes.

  Alpini    the army's dress; hat of gray-green felt with a black raven feather at the left (Wikipedia, "Cappello alpino"; TM-E 30-420, paragraph 10); in war the helmet with the feather at its left (Plastic
            Soldier Review 91). The tuft's colour told the battalion: red taken. Big packs and rolled coats: general knowledge.
  Bersaglieri  the army's dress; plumes of black cock feathers at the right of hat and helmet (TM-E 30-420, paragraph 9; Wikipedia), a crimson fez with a blue tassel off duty (Wikipedia; crimson: general knowledge).
  Blackshirts  the army's dress over a black shirt and tie, side cap or a fez (TM-E 30-420, paragraph 183); that the fez was black: general knowledge. The emblem on the collar is left off.
  Colonial troops of Italy   white or khaki cloth, a high red tarbush, a broad woollen sash in the colour of the unit (Wikipedia, "Royal Corps of Colonial Troops"); the Libyans a close cap of garnet felt.
            Puttees and sandals: general knowledge. Red and blue sashes taken.
  Moroccans of Spain   balagan.info, painting guide after Bueno: turban mostly white, some khaki or buff, or a red fez; buff tunic with brown buttons and buff trousers, cream shirt, the unit's sash, puttees mostly
            khaki green, white canvas shoes, brown leather; the chilaba, a hooded cloak, khaki green or striped brown. Officers mostly Spaniards: cap with a red crown, buff cloth, cloak of azure blue.
  Requetes  red beret, at first brown civil clothes with some gear; later the army's dress (the same guide).
  Civil Guard  gray-green, tricorne of shiny black leather or a cap, black leather, braces of buff (the same).  Assault Guard  dark blue, peaked or side cap, black or brown leather, light blue shirt (the same).
  French mountain troops   a very large dark beret (Wikipedia, "Chasseurs alpins"; Chemins de memoire), the MAS 36 (Gun Mart); khaki in the field: general knowledge.
  French fortress troops   a khaki-brown beret (beretandboina.blogspot.com on the Maginot line); a short jacket and trousers of canvas for work inside: general knowledge.
  French African troops    khaki, puttees, the red chechia under a khaki cover (Musee de l'Armee, sheet on a rifleman of Chad); a khaki cloth wound round it by the men of North Africa (a forum, weak); the helmet in
            battle. Sash: general knowledge.
  Red Army of early 1936   helmet SSh-36 only from 1936 on; till then the pointed cloth cap, also a light one for summer (Wikipedia, "Budenovka", "SSh-36"), and some French helmets of the World War (general knowledge).
"""
import numpy as np
import body as b
import gear as g
import corps
import dress as a
from civil import brimmed
from corps import crafts
from dress import (tone, look, on, bandolier, pistol_l, pistol_r, glasses, maps, bread, bottle, twin, three, tools, ystraps, gas_bag, rolled_coat, pack, spade, s_bottle, webbing, neck_strap, i_mask, i_bottle, ITALIAN, I_BELT,
                   I_FIGHT, I_GUNNER, BLACK_BOOT, P_BOOT, FRENCH, F_TUNIC, F_KIT, SOVIET, S_BELT, S_FIGHT, S_GUNNER, S_RIDER)
from early import SPANISH, CARLIST, S_HELMET, SHOE, RED
from five import I_OFFICER, I_PEAK, I_CAP, FINE, KHAKI

LOOKS = {}


def troop(name, d, rifle, lmg, sets, gunner, bare, officer=None, leader=None, skins=(0, 1, 2)):
    """sets, bare: (gear, hat) of each variant; officer: (dress, gear, hat) of each."""
    LOOKS[name + 'Rifle'] = [look(d, rifle, s, h, skins[i % len(skins)], i) for i, (s, h) in enumerate(sets)]
    LOOKS[name + 'Lmg'] = [look(d, lmg, gunner, sets[0][1], skins[1 % len(skins)], 1)]
    LOOKS[name + 'Bare'] = [look(d, None, s, h, skins[(i + 1) % len(skins)], i + 2) for i, (s, h) in enumerate(bare)]
    if officer:
        LOOKS[name + 'Officer'] = [look(o, None, s, h, i % 3, i + 1) for i, (o, s, h) in enumerate(officer)]
        o, _, h = officer[-1]
        LOOKS[name + 'Leader'] = [look(o, leader, (pistol_r, glasses, maps, bandolier(1)), h, 0, 0)]


# ---- Italy ----
FELT, STEEL = tone('#666b5d'), tone('#5b6054')
FEATHER, HAT = ('m33_feather', STEEL), ('alpine_hat', FELT, tone('#7a352f'))
A_MARCH = I_BELT + (i_bottle, pack('#74775f', '#6a6f62', wide=0.36, high=0.40, deep=0.16))
O_KIT = (pistol_r, glasses, maps, bandolier(1))
troop('ItalianAlpine', ITALIAN, 'Carcano91', 'Breda30', [(A_MARCH, HAT), (I_FIGHT, FEATHER), (A_MARCH, FEATHER), (I_FIGHT, HAT)], I_GUNNER, [((twin, neck_strap, bread), HAT), ((), HAT)],
      [(I_OFFICER, O_KIT, ('alpine_hat', FINE, tone('#7a352f')))], 'Beretta34')
PLUME = ('m33_plume', STEEL)
troop('ItalianBersagliere', ITALIAN, 'Carcano91', 'Breda30', [(I_FIGHT, PLUME), (I_BELT + (i_bottle,), PLUME), (I_BELT, PLUME)], I_GUNNER, [((twin, neck_strap, bread), PLUME), ((), ('fez', tone('#6f2b2d'), tone('#39446a'), 0.075, True))],
      [(I_OFFICER, O_KIT, ('wide_hat', tone('#2b2826'))), (I_OFFICER, O_KIT, PLUME)], 'Beretta34')
BLACK = tone('#2a2929')
SHIRT_B = dict(ITALIAN, upper='blackshirt_upper', collar=(BLACK, 'cloth'), lapels=tone('#6b7062'))
FEZ_B = ('fez', BLACK, BLACK, 0.085, True)
troop('ItalianBlackshirt', SHIRT_B, 'Carcano91', 'Breda30', [(I_FIGHT, None), (I_BELT + (i_bottle,), FEZ_B), (I_FIGHT, I_CAP)], I_GUNNER, [((twin, neck_strap, bread), FEZ_B), ((), I_CAP)],
      [(dict(I_OFFICER, upper='blackshirt_upper', collar=(BLACK, 'cloth'), lapels=FINE), O_KIT, ('side_cap', FINE))], 'Beretta34')
SAND, SANDAL = tone('#a08d66'), tone('#6a4a34')
I_COL = dict(ITALIAN, coat=SAND, upper='soviet_upper', skirt='soviet_skirt', legs=tone('#9b8862'), collar=(SAND, 'cloth'), lapels=None, straps=None, sash=tone('#74352f'), belt=(SANDAL, '#85806a'), leather=SANDAL, canvas=tone('#94855f'), roll=tone('#8b7c5a'), boots=('wrapped', SANDAL, tone('#93815c')))
TARBUSH, TACHIA = ('fez', tone('#742f2e'), tone('#33384a'), 0.150), ('fez', tone('#64292c'), tone('#3b4a72'), 0.070, True)
troop('ItalianColonial', I_COL, 'Carcano91', 'Breda30', [((twin, bread, i_bottle), TARBUSH), ((twin, rolled_coat), TARBUSH), ((twin, bread), TACHIA)], (tools, bread), [((twin, bread), TARBUSH), ((), TACHIA)],
      [(dict(I_OFFICER, coat=SAND, upper='officer_upper', collar=(corps.SHIRT, 'cloth'), legs=tone('#a39270'), lapels=SAND, straps=(SAND, 'cloth'), stripe=None), O_KIT, ('peaked_cap', SAND, SAND, tone('#1d1b1a')))], 'Beretta34', skins=(4, 4, 3))

# ---- Spain ----
BUFF, GREENISH = tone('#a48d64'), tone('#6f6d4a')
MOOR = dict(SPANISH, coat=BUFF, upper='polish_upper', skirt='suit_skirt', collar=(BUFF, 'cloth'), legs=tone('#9c8760'), flare=0.045, sash=tone('#74352f'), boots=('wrapped', SHOE, GREENISH), roll=GREENISH)
CLOAK = dict(MOOR, coat=GREENISH, upper='capote_upper', skirt='coat_skirt', flare=0.012, cut=dict(hem=0.42, z0=0.34, flare=0.06, thick=0.014), sleeve=1.18, collar=(GREENISH, 'cloth'), sash=None)
STRIPED = dict(CLOAK, coat=tone('#6a5442'), collar=(tone('#6a5442'), 'cloth'))
cowl = lambda m, q, d: g.hood(m, q, d['coat'])
WHITE_T, BUFF_T, RED_FEZ = ('turban', tone('#aea793')), ('turban', tone('#a08b62')), ('fez', tone('#773230'), tone('#33384a'), 0.095)
S_KIT = (twin, bread, bottle)
LOOKS.update(
    MoroccanRifle=[look(MOOR, 'Mauser93', S_KIT, WHITE_T, 3, 0), look(dict(MOOR, sash=tone('#3c4b68')), 'Mauser93', (twin, rolled_coat), RED_FEZ, 3, 1), look(CLOAK, 'Mauser93', (twin, cowl), WHITE_T, 1, 2), look(dict(MOOR, sash=tone('#4c6147')), 'Mauser93', S_KIT, BUFF_T, 3, 3),
                   look(STRIPED, 'Mauser93', (twin, cowl), WHITE_T, 3, 1)],
    MoroccanLmg=[look(MOOR, 'Breda30', (tools, bread), WHITE_T, 3, 1)],
    MoroccanBare=[look(MOOR, None, (twin, bread), WHITE_T, 3, 2), look(MOOR, None, (), RED_FEZ, 3, 0)],
    MoroccanOfficer=[look(dict(MOOR, upper='officer_upper', skirt='polish_skirt', collar=(corps.SHIRT, 'cloth'), lapels=BUFF, sash=None, flare=0.034, boots=('tall', BLACK_BOOT, None)), None, (pistol_r, glasses, bandolier(1)), ('peaked_cap', tone('#773230'), BUFF, tone('#2a2420')), 0, 1),
                     look(dict(CLOAK, coat=tone('#47607c'), collar=(tone('#47607c'), 'cloth'), boots=('tall', BLACK_BOOT, None), belt=None), None, (cowl,), ('peaked_cap', tone('#773230'), BUFF, tone('#2a2420')), 1, 0)],
    MoroccanLeader=[look(dict(MOOR, upper='officer_upper', skirt='polish_skirt', collar=(corps.SHIRT, 'cloth'), lapels=BUFF, sash=None, flare=0.034, boots=('tall', BLACK_BOOT, None)), 'Vis35', (pistol_r, glasses, maps, bandolier(1)), ('peaked_cap', tone('#773230'), BUFF, tone('#2a2420')), 0, 0)])
R_BERET = ('beret', tone('#773230'), False)
R_LATE = dict(SPANISH, hat=R_BERET)
blanket = (twin, rolled_coat)
LOOKS.update(
    RequeteRifle=[look(CARLIST, 'Mauser93', blanket, R_BERET, 0, 0), look(dict(CARLIST, upper='vest_upper', skirt=None, coat=tone('#6a5540'), collar=(tone('#c4bca6'), 'cloth')), 'Mauser93', (twin, bread), R_BERET, 1, 1), look(R_LATE, 'Mauser93', blanket, None, 2, 2), look(R_LATE, 'Mauser93', (twin, bread, ystraps), None, 0, 3)],
    RequeteLmg=[look(R_LATE, 'Breda30', (tools, bread), None, 1, 1)],
    RequeteBare=[look(CARLIST, None, (twin,), R_BERET, 0, 2), look(R_LATE, None, (), None, 1, 0)],
    RequeteOfficer=[look(dict(SPANISH, boots=('tall', BLACK_BOOT, None), flare=0.032, upper='officer_upper', skirt='polish_skirt', collar=(corps.SHIRT, 'cloth'), lapels=KHAKI), None, (pistol_r, glasses, bandolier(1)), R_BERET, 2, 1)])
GUARD, G_BUFF = tone('#5c6455'), tone('#a38c58')
braces = lambda m, q, d: g.y_straps(m, q, G_BUFF)
CIVIL_GUARD = dict(SPANISH, coat=GUARD, upper='polish_upper', skirt='suit_skirt', collar=(GUARD, 'cloth'), legs=tone('#586051'), leather=BLACK_BOOT, belt=(BLACK_BOOT, '#8e8f88'), boots=('tall', BLACK_BOOT, None), flare=0.024)
TRI, G_CAP = ('tricorne', tone('#242323')), ('tassel_cap', GUARD, RED)
NAVY = tone('#373e4b')
ASSAULT = dict(CIVIL_GUARD, coat=NAVY, legs=NAVY, collar=(NAVY, 'cloth'))
A_PEAK, A_CAP = ('peaked_cap', NAVY, NAVY * 0.9, tone('#1d1b1a')), ('tassel_cap', NAVY, tone('#c4bfb0'))
LOOKS.update(
    CivilGuardRifle=[look(CIVIL_GUARD, 'Mauser93', (twin, braces), TRI, 0, 0), look(CIVIL_GUARD, 'Mauser93', (twin, braces, rolled_coat), TRI, 1, 1), look(CIVIL_GUARD, 'Mauser93', (twin, braces), G_CAP, 2, 2)],
    CivilGuardBare=[look(CIVIL_GUARD, None, (twin, braces), TRI, 1, 2), look(CIVIL_GUARD, None, (), G_CAP, 0, 1)],
    CivilGuardOfficer=[look(dict(CIVIL_GUARD, flare=0.032), None, (pistol_r, bandolier(1)), TRI, 1, 1)],
    AssaultGuardRifle=[look(ASSAULT, 'Mauser93', (twin,), A_PEAK, 1, 0), look(ASSAULT, 'Mauser93', (twin, bandolier(1)), A_CAP, 0, 1), look(ASSAULT, 'Mauser93', (twin, bread), S_HELMET, 2, 2)],
    AssaultGuardBare=[look(ASSAULT, None, (twin,), A_PEAK, 0, 2), look(dict(ASSAULT, coat=tone('#7c8690'), upper='blouse_upper', skirt=None, collar=(tone('#7c8690'), 'cloth')), None, (), A_CAP, 1, 1)],
    AssaultGuardOfficer=[look(dict(ASSAULT, flare=0.032), None, (pistol_r, bandolier(1)), A_PEAK, 2, 1)])

# ---- France ----
TART = ('wide_beret', tone('#2f333f'))
M_KIT = F_KIT[:-1] + (pack('#8a8260', '#766b4e', wide=0.36, high=0.40, deep=0.16),)
K_TROUSERS = dict(F_TUNIC, belt=(tone('#7a5536'), '#8a7a55'))
F_OPEN = dict(corps.F_OPEN, boots=('tall', P_BOOT, None), flare=0.034)
F_ADRIAN = ('adrian', tone('#565a41'), tone('#565a41'))
troop('FrenchAlpine', K_TROUSERS, 'Mas36', 'Fm2429', [(M_KIT, TART), (F_KIT[:-1] + (rolled_coat,), TART), (M_KIT, F_ADRIAN)], F_KIT[1:-1], [((three, bread), TART), ((), TART)], [(F_OPEN, O_KIT, TART)], 'Vis35')
CANVAS_F, K_BERET = tone('#857a58'), ('beret', tone('#6a5a42'), False)
FORT = dict(F_TUNIC, coat=CANVAS_F, upper='blouse_upper', skirt=None, legs=tone('#80754f'), collar=(CANVAS_F, 'cloth'), boots=('low', P_BOOT, None), flare=0.0)
troop('FrenchFortress', FORT, 'Mas36', 'Fm2429', [((three, gas_bag(98)), K_BERET), ((three, gas_bag(98), bread), F_ADRIAN), ((three,), K_BERET)], (tools, gas_bag(98)), [((gas_bag(98),), K_BERET), ((), K_BERET)], [(F_OPEN, (pistol_r, maps), K_BERET)], 'Vis35')
AFRICAN = dict(FRENCH, sash=tone('#74352f'))
CHECHIA, WOUND = ('fez', tone('#7d7150'), None, 0.090, True), ('turban', tone('#8f8259'), tone('#773230'))
A_KIT, A_FIELD = (three, bread, gas_bag(98), ystraps, rolled_coat), (three, bread, bottle, gas_bag(98), webbing(-1), ystraps)
LOOKS.update(
    FrenchAfricanRifle=[look(AFRICAN, 'Berthier07', A_KIT, CHECHIA, 4, 0), look(FRENCH, 'Berthier07', A_FIELD, F_ADRIAN, 4, 1), look(AFRICAN, 'Berthier07', A_KIT, WOUND, 3, 2), look(FRENCH, 'Berthier07', A_KIT, F_ADRIAN, 3, 3)],
    FrenchAfricanLmg=[look(FRENCH, 'Fm2429', A_FIELD, F_ADRIAN, 4, 1), look(FRENCH, 'Fm2429', A_FIELD, F_ADRIAN, 3, 2)],
    FrenchAfricanBare=[look(AFRICAN, None, (three, bread), CHECHIA, 4, 2), look(AFRICAN, None, (three,), WOUND, 3, 0)])

# ---- The Red Army until 1936 ----
SUMMER, M15 = ('budenovka', tone('#87805a')), ('adrian', tone('#5a5d45'), tone('#5a5d45'))
LOOKS.update(
    SovietEarlyRifle=[look(SOVIET, 'Mosin', S_FIGHT, SUMMER, 0, 0), look(SOVIET, 'Mosin', S_BELT, SUMMER, 1, 1), look(SOVIET, 'Mosin', S_FIGHT, M15, 2, 2), look(SOVIET, 'Mosin', S_FIGHT, a.S_CAP, 0, 3)],
    SovietEarlyLmg=[look(SOVIET, 'DP', S_GUNNER, SUMMER, 1, 1)],
    SovietEarlyBare=[look(SOVIET, None, S_BELT, SUMMER, 0, 2), look(SOVIET, None, (), a.S_CAP, 1, 0)],
    SovietEarlyOfficer=[look(S_RIDER, None, (pistol_r, glasses, maps, bandolier(1)), SUMMER, 1, 1), look(S_RIDER, None, (pistol_r, maps, bandolier(1)), ('peaked_cap', tone('#87805a'), tone('#6e3a34'), tone('#1d1b1a')), 2, 0)])
