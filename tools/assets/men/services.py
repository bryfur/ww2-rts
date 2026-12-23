"""People in uniform who are not soldiers of the line: railwaymen, policemen, firemen, nurses, sailors, airmen. Loaded by dress.py; put together from the soldiers' and civilians' parts.

What is known and what is not: the Polish police wore dark blue by the ordinance of 1920 (Dz.U.; found by search). All else is general knowledge judged by eye and not checked against a
source: navy blue of sailors and railwaymen, green of the German police, black overalls of German ground crews, the canvas suits of airmen, the French sailor's red pompom, firemen's
helmets with a ridge. Badges, numbers and names are left off everywhere, the red cross too, and nothing of the regime's emblems is shown."""
from kit import V, srgb
from skel import HIPS
import body as b
import gear as g
import civil
from dress import tone, look, soldier, on, bandolier, armband, pistol_l, pistol_r, bread, maps, tools, webbing, BLACK_BOOT, GERMAN, POLISH, SOVIET, FRENCH, BRITISH, P_BOOT, S_BOOT

NAVY, WHITE, BLACK = tone('#3c3f4a'), tone('#c9c6ba'), tone('#2a2826')
LOOKS, SIZE = {}, {}


def dressed(coat, legs=None, hat=None, upper='suit_upper', skirt='suit_skirt', boots=('low', BLACK_BOOT, None), leather=BLACK_BOOT, belt=None, straps=None, collar='cloth', **k):
    c = tone(coat)
    return dict(dict(hat=hat, coat=c, upper=upper, skirt=skirt, collar=(c, collar), straps=None if straps is None else (tone(straps), 'cloth'), legs=tone(legs or coat), boots=boots, belt=(leather, belt) if belt else None,
                     leather=leather, canvas=tone('#8b8060'), tin=tone('#5d6250'), felt=tone('#5b4634'), roll=tone(coat)), **k)


round_cap = lambda c, band=None, visor='#1d1b1a': ('peaked_cap', tone(c), tone(band or c), tone(visor))
wear = lambda *all_: [look(d, None, kit, None, i % 3, i) for i, (d, kit) in enumerate(all_)]
bag = on(lambda q, d: g.side_bag(q, d['leather'], 0.26, 0.20, 0.07), 104, 0.93, 0.010, weight=None)


def belted(d, **k):
    return dict(d, belt=(d['leather'], '#8e8f88'), **k)


# ---- The railway ----  uniform jacket and cap; at the engine and on the track overalls
P_RAIL = dressed('#454952', '#3e4148', round_cap('#454952', '#3b3e47'), 'german_upper', 'suit_skirt')
G_RAIL = dressed('#41454d', '#383a3f', round_cap('#41454d', '#353940'), 'german_upper', 'suit_skirt')
OVERALL = dressed('#565b64', None, ('side_cap', tone('#3e4045')), 'mono_upper', None)
LOOKS.update(PolishRailwayman=wear((P_RAIL, (bag,)), (dict(OVERALL, hat=round_cap('#3e4045')), ()), (dict(P_RAIL, upper='coat_upper', skirt='coat_skirt', cut=dict(hem=0.42, z0=0.34, flare=0.040, thick=0.010), sleeve=1.10), ())),
             GermanRailwayman=wear((G_RAIL, (bag,)), (dict(OVERALL, coat=tone('#545a63'), legs=tone('#545a63'), hat=round_cap('#3e4045')), ())),
             # ---- Police ----
             PolishPoliceman=wear((belted(dressed('#464b59', '#464b59', round_cap('#464b59', '#3e424e'), 'polish_upper', 'polish_skirt', ('tall', BLACK_BOOT, None), flare=0.030)), (pistol_r, bandolier(1))),
                                  (belted(dressed('#464b59', '#464b59', round_cap('#464b59', '#3e424e'), 'polish_upper', 'polish_skirt', ('tall', BLACK_BOOT, None), flare=0.030)), (pistol_r, maps))),
             GermanPoliceman=wear((belted(dressed('#616a5a', '#565f4d', round_cap('#616a5a', '#4a3f33'), 'german_upper', 'german_skirt', ('tall', BLACK_BOOT, None), flare=0.030)), (pistol_l, bandolier(-1))),
                                  (belted(dressed('#616a5a', '#565f4d', round_cap('#616a5a', '#4a3f33'), 'german_upper', 'german_skirt', ('tall', BLACK_BOOT, None), flare=0.030)), (pistol_l, maps))),
             # ---- Firemen ----  many of them volunteers of the place
             PolishFireman=wear((belted(dressed('#4a4d50', '#45474a', ('fire_helmet', tone('#8d7a45'), tone('#8d7a45')), 'german_upper', 'german_skirt', ('tall', BLACK_BOOT, None))), (tools,)), (belted(dressed('#6c6450', '#5b5546', ('fire_helmet', tone('#3a3632'), tone('#8d7a45')), 'mono_upper', 'suit_skirt', ('tall', BLACK_BOOT, None))), ())),
             GermanFireman=wear((belted(dressed('#434750', '#38393f', ('fire_helmet', tone('#2d2c2c'), tone('#8e8f88')), 'german_upper', 'german_skirt', ('tall', BLACK_BOOT, None))), (tools,)), (belted(dressed('#5b5f52', '#50534a', ('fire_helmet', tone('#2d2c2c'), tone('#8e8f88')), 'mono_upper', 'suit_skirt', ('tall', BLACK_BOOT, None))), ())))

# ---- Nurses ----  light frock, white apron and kerchief
nurse = lambda frock, face=0, more=(): civil.woman(civil.has(g.coif, WHITE), frock, frock, '#cfccc2', hem=0.42, low='long_skirt', flare=0.040, stockings='#c0bbb0', shoes='#3a3632', face=face, more=more)
for land, frock in (('Polish', '#989fa6'), ('German', '#93959b'), ('French', '#b9bab8'), ('Soviet', '#b5b4ac'), ('British', '#8c93a0')):
    LOOKS[land + 'Nurse'] = [lambda q, d=nurse(frock, i): civil.person(q, d) for i in ((0, 2) if land in ('Polish', 'German') else (1,))]
    SIZE[land + 'Nurse'] = 0.93

# ---- Sailors ----  blue in the cool, white in summer; a jacket over it on watch
def sailor(cloth, legs=None, cap=None, band='#26272a', **k):
    return dressed(cloth, legs, cap or ('sailor_cap', tone(cloth), tone(band)), 'sailor_upper', 'suit_skirt', cut=dict(hem=0.86), leg=1.1, **k)


pea = lambda cap: dressed('#36393f', '#36393f', cap, 'coat_upper', 'suit_skirt', cut=dict(hem=0.70, thick=0.008))
LOOKS.update(GermanSailor=wear((sailor('#3e414a'), ()), (sailor('#c4c1b5', cap=('sailor_cap', tone('#c4c1b5'), tone('#26272a'))), ()), (pea(('sailor_cap', tone('#3e414a'), tone('#26272a'))), ())),
             PolishSailor=wear((sailor('#3f434d', cap=('sailor_cap', tone('#c4c1b5'), tone('#26272a'))), ()), (sailor('#c4c1b5', '#c4c1b5', ('sailor_cap', tone('#c4c1b5'), tone('#26272a'))), ()), (pea(('sailor_cap', tone('#3f434d'), tone('#26272a'))), ())),
             BritishSailor=wear((sailor('#3c404b', cap=('sailor_cap', tone('#c4c1b5'), tone('#26272a'))), ()), (pea(('sailor_cap', tone('#3c404b'), tone('#26272a'))), ())),
             FrenchSailor=wear((sailor('#414652', cap=('pompom_cap', tone('#414652'), tone('#31353c'), tone('#9c4138'))), ()), (pea(('pompom_cap', tone('#414652'), tone('#31353c'), tone('#9c4138'))), ())),
             SovietSailor=wear((sailor('#c4c1b5', '#3b3f46', ('sailor_cap', tone('#3b3f46'), tone('#26272a')), belt='#8a7a55'), ()), (pea(('sailor_cap', tone('#3b3f46'), tone('#26272a'))), ())))

# ---- Airmen ----  suit and leather helmet for the air; on the ground the service dress and overalls
chute = tone('#a39f8c')


def seat(m, q, d):
    """The parachute: straps over the shoulders and the pack one sits on."""
    g.y_straps(m, q, chute, 0.036)
    if q <= 2:
        b.hang(m, g.side_bag(q, tone('#8a866f'), 0.36, 0.24, 0.13), 180, 0.955, 0.004, weight=(HIPS, HIPS, 1))


linen = {'Italian': ('#aca694',)}               # suit and helmet of light white cotton for the summer (Smithsonian, gifts of Felice Figus); service dress of a medium blue gray (a dealer's description)
suit = lambda c, helmet='#4a372a': belted(dressed(c, None, ('flying_helmet', tone(helmet)), 'mono_upper', None, ('tall', tone('#3a302a'), None), leather=tone('#5b4634'), sleeve=1.12, cut=dict(thick=0.008)))
for land, air, ground, cap in (('German', '#8a8468', '#686f78', ('side_cap', tone('#686f78'))), ('Polish', '#847a5c', '#686e77', round_cap('#686e77')), ('Soviet', '#595e6a', '#87805a', ('side_cap', tone('#636978'))), ('French', '#6f5a43', '#4e535e', round_cap('#4e535e')),
                               ('British', '#6d6f63', '#676d78', ('side_cap', tone('#676d78'))), ('Italian', '#a7a292', '#6b7178', ('side_cap', tone('#6b7178')))):
    LOOKS[land + 'Airman'] = wear((suit(air, *linen.get(land, ())), (seat,)), (suit(air, *linen.get(land, ())), ()))
    LOOKS[land + 'Groundman'] = wear((dressed({'German': '#3a3a3b', 'Polish': '#646970', 'Soviet': '#5a5f6a', 'French': '#585e6b', 'British': '#5d6470', 'Italian': '#5c6167'}[land], None, cap, 'mono_upper', None), ()),
                                     (belted(dressed(ground, None, cap, 'german_upper', 'german_skirt', ('tall', BLACK_BOOT, None) if land in ('German', 'Soviet') else ('low', BLACK_BOOT, None))), ()))
