"""Dress of the years before the war, for a start in 1936. Loaded by dress.py.

  Germans   the helmets of 1916 and 1918 were still worn beside the new one of 1935 (Wikipedia, "Stahlhelm"; valka.cz, "Helmet M16"); the older blouse had a collar of the cloth's own
            field grey, the dark green one came from late 1935 on (found by search, collectors' pages). The recruits' drill suit of undyed twill: general knowledge, no source found.
  Austria   "Handbuch der oesterreichischen Uniformen", 1937, part I (Wikimedia Commons): since 1 June 1933 the dress of the army of 1918: blouse field grey with a standing collar and patches in the
            regiment's colour, trousers iron grey, long for the infantry and drawn in over ankle boots, the helmet with its lugs, coat field grey, a stiff cap with a small peak; plate I shows it.
            Rifle Mannlicher 95, machine gun by Solothurn: general knowledge.
  Czechoslovakia  khaki, helmet of 1932 (Wikipedia; older patterns were still about: armedconflicts.com), woollen blouse with a folding collar and tabs (the same), side cap. Puttees and tones: a guess.
  Spain     both sides began with the stocks of the old army: greenish khaki, side cap with piping and tassel, helmet of 1926, full trousers over puttees or gaiters, brown leather, white canvas shoes for
            many; the Legion grey-green; red berets of the Carlists over brown civil clothes; the militia in overalls, mostly dark blue, or their own clothes, with side caps; Adrian helmets from
            France later (balagan.info, painting guides after Bueno and others; Wikipedia, "M1926 helmet"). Women stood in the militia's ranks in the first months: general knowledge. The Moroccan troops
            are not made: no source. Emblems of parties are left off on both sides."""
import numpy as np
from kit import V, srgb
import civil
import dress as a
from dress import tone, look, GERMAN, POLISH, BLACK_BOOT, P_BOOT, belt_kit, three, twin, bread, bottle, tin, spade, ystraps, mess, tools, pistol_l, pistol_r, glasses, maps, bandolier, gas_bag, pack, rolled_coat, webbing, s_bottle

LOOKS = {}
M18 = ('m18', tone('#5a5f54'))
OLD = dict(GERMAN, collar=(tone('#6d6f5a'), 'patches'), hat=M18, tin=tone('#5d6250'))
LOOKS.update(
    GermanEarlyRifle=[look(OLD, 'Kar98k', a.G_FIGHT, None, 0, 0), look(OLD, 'Kar98k', a.G_MARCH, None, 1, 1), look(GERMAN, 'Kar98k', belt_kit + (mess,), M18, 2, 2), look(GERMAN, 'Kar98k', a.G_MARCH2, None, 0, 3)],
    GermanEarlyLmg=[look(OLD, 'MG34', a.G_GUNNER, None, 1, 1)],
    GermanEarlyBare=[look(OLD, None, (three, bread, bottle, tin), None, 0, 1), look(OLD, None, (three, bread), a.G_CAP, 2, 2)],
    GermanRecruit=[look(dict(GERMAN, coat=tone('#b5ae97'), upper='mono_upper', skirt='suit_skirt', straps=None, collar=(tone('#b5ae97'), 'cloth'), legs=tone('#b0a992'), belt=b), 'Kar98k' if r else None, (), h, i, i)
                   for i, (r, h, b) in enumerate(((1, M18, GERMAN['belt']), (0, a.G_CAP, GERMAN['belt']), (0, a.G_CAP, None)))])

# ---- Austria ----
A_BOOT = tone('#4a372a')
AUSTRIAN = dict(GERMAN, hat=('m18', tone('#59604f')), coat=tone('#6b6f62'), upper='polish_upper', skirt='suit_skirt', collar=(tone('#6b6f62'), 'patches'), straps=(tone('#6b6f62'), 'cloth'), legs=tone('#63676b'), boots=('low', A_BOOT, None), belt=(tone('#5f4330'), '#85806a'), leather=tone('#5f4330'),
                canvas=tone('#7d785f'))
A_CAP = ('stiff_cap', tone('#6b6f62'), tone('#1d1b1a'))
A_KIT = (twin, bread, s_bottle, ystraps)
LOOKS.update(
    AustrianRifle=[look(AUSTRIAN, 'Mannlicher95', A_KIT + (spade,), None, 0, 0), look(AUSTRIAN, 'Mannlicher95', A_KIT + (pack('#7d785f', '#666a5e'),), None, 1, 1), look(AUSTRIAN, 'Mannlicher95', A_KIT, A_CAP, 2, 2)],
    AustrianLmg=[look(AUSTRIAN, 'Solothurn31', (tools, pistol_l, bread, ystraps), None, 1, 1)],
    AustrianBare=[look(AUSTRIAN, None, (twin, bread), None, 0, 2), look(AUSTRIAN, None, (), A_CAP, 1, 0)],
    AustrianWinter=[look(a.winter(AUSTRIAN, '#686c60'), 'Mannlicher95', A_KIT, None, i, i) for i in (0, 1)],
    AustrianOfficer=[look(dict(AUSTRIAN, boots=('tall', BLACK_BOOT, None), flare=0.030), None, (pistol_r, glasses, maps), A_CAP, 2, 1)])

# ---- Czechoslovakia ----
CZECH = dict(POLISH, hat=('vz32', tone('#555b41')), coat=tone('#726c4c'), upper='polish_upper', legs=tone('#6e6849'), collar=(tone('#726c4c'), 'patches'), straps=(tone('#726c4c'), 'cloth'), boots=('wrapped', P_BOOT, tone('#686346')), roll=tone('#69644a'))
C_CAP = ('side_cap', tone('#726c4c'))
LOOKS.update(
    CzechRifle=[look(CZECH, 'Vz24', (twin, bread, ystraps, spade), None, 0, 0), look(CZECH, 'Vz24', (twin, bread, ystraps, pack('#857d5d', '#69644a')), None, 1, 1), look(CZECH, 'Vz24', (twin, bread, gas_bag(98), ystraps), None, 2, 2)],
    CzechLmg=[look(CZECH, 'Zb26', (tools, pistol_l, bread, ystraps), None, 1, 1)],
    CzechBare=[look(CZECH, None, (twin, bread), None, 0, 2), look(CZECH, None, (), C_CAP, 1, 0)],
    CzechWinter=[look(a.winter(CZECH, '#6d6748'), 'Vz24', (twin, bread, ystraps), None, i, i) for i in (0, 1)],
    CzechOfficer=[look(dict(CZECH, boots=('tall', P_BOOT, None), flare=0.030), None, (pistol_r, glasses, maps, bandolier(1)), ('peaked_cap', tone('#726c4c'), tone('#726c4c'), tone('#3a2c22')), 2, 1)])

# ---- Spain ----
SHOE, RED = tone('#b9b2a0'), tone('#8e3a33')
SPANISH = dict(POLISH, hat=('tassel_cap', tone('#77734f'), RED), coat=tone('#77734f'), upper='soviet_upper', skirt='soviet_skirt', collar=(tone('#77734f'), 'cloth'), straps=None, legs=tone('#726e4c'), flare=0.022, boots=('wrapped', P_BOOT, tone('#726e4c')), belt=(tone('#64452f'), '#8a7a55'),
               leather=tone('#64452f'), canvas=tone('#8b8060'), roll=tone('#7b5f45'))
S_HELMET = ('m26', tone('#5c615a'))
canvas_shoes = lambda d: dict(d, boots=('low', SHOE, None), flare=0.0)
LEGION = dict(SPANISH, coat=tone('#6f7862'), legs=tone('#6b735e'), hat=('tassel_cap', tone('#6b735e'), RED), collar=(tone('#7d8671'), 'cloth'), boots=('wrapped', BLACK_BOOT, tone('#6b735e')), leather=BLACK_BOOT, belt=(BLACK_BOOT, '#8e8f88'))
CARLIST = dict(SPANISH, hat=('beret', tone('#84403a'), False), coat=tone('#75634c'), upper='mono_upper', legs=tone('#635543'))
MONO = dict(SPANISH, coat=tone('#53596a'), upper='mono_upper', skirt=None, legs=tone('#53596a'), collar=(tone('#53596a'), 'cloth'), flare=0.0, boots=('low', SHOE, None))
mono = lambda c, **k: dict(MONO, coat=tone(c), legs=tone(c), collar=(tone(c), 'cloth'), **k)
CIVIL = dict(MONO, coat=tone('#6b5a45'), upper='vest_upper', skirt=None, legs=tone('#5b5040'), collar=(tone('#b9b09a'), 'cloth'), boots=('low', P_BOOT, None))
ADRIAN = ('adrian', tone('#6a5b45'), tone('#6a5b45'))
blanket = (twin, rolled_coat)                   # a blanket rolled over the shoulder
black_red = ('tassel_cap', tone('#3a3432'), RED)
LOOKS.update(
    # those who rose, with the old army's dress, the Legion and the Carlists
    NationalRifle=[look(SPANISH, 'Mauser93', (twin, bread, rolled_coat), None, 0, 0), look(SPANISH, 'Mauser93', (twin, bread, ystraps), S_HELMET, 1, 1), look(canvas_shoes(SPANISH), 'Mauser93', (twin, bottle, rolled_coat), None, 1, 2), look(LEGION, 'Mauser93', (twin, bread, ystraps), None, 2, 3),
                   look(CARLIST, 'Mauser93', blanket, None, 1, 1)],
    NationalLmg=[look(SPANISH, 'Breda30', (tools, bread, ystraps), S_HELMET, 1, 1)],
    NationalBare=[look(SPANISH, None, (twin, bread), None, 0, 2), look(LEGION, None, (twin,), None, 1, 0)],
    NationalOfficer=[look(dict(SPANISH, boots=('tall', BLACK_BOOT, None), upper='polish_upper', skirt='polish_skirt'), None, (pistol_r, glasses, bandolier(1)), ('peaked_cap', tone('#77734f'), tone('#77734f'), tone('#2a2420')), 1, 1)],
    # those who stood by the Republic: first the militia, from the autumn on an army
    MilitiaRifle=[look(MONO, 'Mauser93', blanket, None, 1, 0), look(CIVIL, 'Mauser93', (twin, bread), ('beret', tone('#313336'), False), 0, 1), look(mono('#6d6a5c'), 'Mauser93', (twin,), black_red, 1, 2), look(mono('#677280'), 'Mauser93', blanket, S_HELMET, 2, 3),
                  look(dict(mono('#585e70'), shape=civil.WOMAN, sleeve=0.9), 'Mauser93', (twin,), None, 2, 0)],
    MilitiaLmg=[look(MONO, 'Zb26', (tools, bread), S_HELMET, 0, 1)],
    MilitiaBare=[look(MONO, None, (twin,), None, 0, 2), look(CIVIL, None, (), black_red, 1, 0)],
    RepublicRifle=[look(SPANISH, 'Mauser93', (twin, bread, rolled_coat), S_HELMET, 0, 0), look(dict(SPANISH, coat=tone('#7a6a4c'), legs=tone('#6e6148')), 'Mosin', (twin, bread, ystraps), ADRIAN, 1, 1), look(dict(CARLIST, legs=tone('#726e4c')), 'Mosin', blanket, ('beret', tone('#4b4238'), False), 1, 2)],
    RepublicLmg=[look(dict(SPANISH, coat=tone('#7a6a4c')), 'DP', (tools, bread, ystraps), ADRIAN, 1, 1)],
    RepublicBare=[look(SPANISH, None, (twin, bread), S_HELMET, 0, 2), look(dict(SPANISH, coat=tone('#7a6a4c')), None, (twin,), ('beret', tone('#4b4238'), False), 1, 0)])
