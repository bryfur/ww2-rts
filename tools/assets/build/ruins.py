# Burnt and shelled houses: KIND_STEM_Ruin_n for the kinds that stand in thousands.
# Sources: burnt Polish villages of September 1939 as photographs commonly show them: of a timber house under straw nothing is left but the sill, charred logs and the limed chimney
# with its stove; masonry keeps its walls with empty windows, broken gables and charred rafters. Shapes are ours, by chance numbers.
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from works import *
CHAR, ASH = (.022, .019, .017), (.13, .125, .12)
def ash(m, l, L, D, col=ASH, seed=1, high=.35):
    r = random.Random(seed); n = (14, 9, 6, 5)[l]; P = [(L * .56 * math.cos(6.283 * k / n) * r.uniform(.92, 1.12), D * .60 * math.sin(6.283 * k / n) * r.uniform(.92, 1.12), .015) for k in range(n)]; Q = [(p[0] * .55 + r.uniform(-.4, .4), p[1] * .55 + r.uniform(-.3, .3), high * r.uniform(.5, 1.3)) for p in P]
    for k in range(n): j = (k + 1) % n; c = dim(col, r.uniform(.6, 1.15)); m.poly([P[k], P[j], Q[j]], 'flat', c); m.poly([P[k], Q[j], Q[k]], 'flat', c)
    c = (sum(q[0] for q in Q) / n, sum(q[1] for q in Q) / n, high * .8)
    for k in range(n): m.poly([Q[k], Q[(k + 1) % n], c], 'flat', dim(col, r.uniform(.6, 1.1)))
def embers(m, l, L, D, n, seed, up=1.6):                                # charred beams lying across one another
    r = random.Random(seed)
    for i in range(n // (1, 2, 4, 8)[l]):
        x, y, a = r.uniform(-.42, .42) * L, r.uniform(-.40, .40) * D, r.uniform(0, 3.14); q = r.uniform(1.4, 3.6); z = r.uniform(.15, .5); m.beam((x - math.cos(a) * q / 2, y - math.sin(a) * q / 2, z), (x + math.cos(a) * q / 2, y + math.sin(a) * q / 2, z + r.uniform(-.1, up)), .18, .20, 'flat', CHAR, ends=l == 0)
def burnt(L, D, seed, chimneys=((0.0, 5.2),), stand=.0, wall='logs', clay=False):
    """A timber house after the fire. stand: how much of the walls is left, 0 to 1."""
    def f(l):
        m = Mesh(0); m.coarse = l > 1; r = random.Random(seed); ash(m, l, L, D, seed=seed)
        for k in 'fbrl':
            al, o = SIDES[k]; S = L if k in 'fb' else D; h = (D if k in 'fb' else L) / 2; n = max(1, round(S / (1.6, 3.2, 6, 20)[l]))
            for i in range(n):
                z = r.uniform(.4, 2.2) if clay else r.uniform(.15, .45) + stand * 2.4 * max(0, r.gauss(.35, .5)); u0, u1 = -S / 2 + S * i / n, -S / 2 + S * (i + 1) / n; q = lambda u, z, d: (al[0] * u + o[0] * (h - d), al[1] * u + o[1] * (h - d), z)
                t, mat, ti = (.5, 'plaster', r.uniform(.45, .85)) if clay else (.22, wall, r.uniform(.12, .28)); m.poly([q(u0, -.8, 0), q(u1, -.8, 0), q(u1, z, 0), q(u0, z, 0)], mat, ti); m.poly([q(u1, 0, t), q(u0, 0, t), q(u0, z, t), q(u1, z, t)], mat, ti * .7); m.poly([q(u0, z, 0), q(u1, z, 0), q(u1, z, t), q(u0, z, t)], mat, ti * 1.1)
                if l < 2: m.poly([q(u1, 0, 0), q(u1, 0, t), q(u1, z, t), q(u1, z, 0)], mat, ti * .9); m.poly([q(u0, 0, t), q(u0, 0, 0), q(u0, z, 0), q(u0, z, t)], mat, ti * .9)
        for x, h in chimneys:
            m.box(x - .32, -.32, 0, x + .32, .32, h, 'plaster', .62, top='felt')
            if l < 3: m.box(x - 1.2, -.9, 0, x + .32, .7, 1.35, 'plaster', .55)
            if l < 2: m.box(x - 1.9, -.5, 0, x - 1.2, .7, .85, 'brick', .55)
        embers(m, l, L, D, 22, seed + 3); m.shadow(rays=20 if l < 2 else 8); return m
    return f
def gutted(L, D, H, st, front, seed, mat='plaster', tint=.72, low=.55, page=1, chimneys=()):
    """A masonry house without roof and floors: empty windows, broken gables, rafters fallen in."""
    def f(l):
        m = Mesh(page); m.coarse = l > 1; tops = shell(m, l, L, D, H, mat, tint, seed, low=low); h = House(m, l, L, D, H, mat, tint); rr = front.split('/')
        for k in 'fb':
            for i, row in enumerate(rr[:-1] if len(rr) > 1 else rr):
                q = row.split()
                for j, c in enumerate(q):
                    u, w, t, z = -L * .48 + L * .96 * (j + .5) / len(q), 1.1 if c not in 'PA' else 2.2, 1.6 if c not in 'DPA' else 2.2, i * st + (.9 if c not in 'DPA' else .05); t = min(t, min(tops[k](u - w / 2), tops[k](u + w / 2)) - z - .15)
                    if c != '.' and t > .4: h.cell(k, u, z, w, t, 'dark', 2, .035)      # only as high as the wall still stands
        if l < 2: r = random.Random(seed); [m.beam((r.uniform(-.4, .4) * L, -D * .42, H * r.uniform(.4, .8)), (r.uniform(-.4, .4) * L, D * r.uniform(.0, .4), r.uniform(.5, 2)), .18, .22, 'flat', CHAR, ends=False) for _ in range((9, 5)[l])]
        if l < 3: [m.box(x - .35, -.3, 0, x + .35, .3, z, 'brick', .6, top='felt') for x, z in chimneys]; s = Mesh(page); rubble(s, l, L * .5, 2.0, 1.0, seed + 9, mat, .6, 26); m.put(s, 0, (L * .1, -D / 2 - 1.2, 0))
        m.shadow(rays=20 if l < 2 else 8); return m
    return f
MODELS = {
 'Cottage_Polish_Ruin_1': burnt(11.4, 5.9, 1, ((.1, 5.6),)), 'Cottage_Polish_Ruin_2': burnt(12.4, 6.1, 2, ((-.4, 5.4),), .55), 'Cottage_Polish_Ruin_3': burnt(10.3, 4.9, 3, ((.9, 5.0),), 0, 'logs', True), 'Barn_Polish_Ruin_1': burnt(15, 8, 4, (), .12, 'boards'),
 'Cottage_Log_Ruin_1': burnt(12.6, 6.6, 5, ((-.6, 5.4),), .15), 'Cottage_Log_Ruin_2': burnt(10.6, 5.8, 6, ((.4, 5.2),), .7), 'Barn_Log_Ruin_1': burnt(15.4, 8.2, 7, (), .25), 'Cottage_Ukrainian_Ruin_1': burnt(11.6, 6.0, 8, ((.6, 5.0),), 0, 'logs', True), 'Cottage_Carpathian_Ruin_1': burnt(12.4, 7.2, 9, ((-.3, 5.4),), .3),
 'Cottage_Prussian_Ruin_1': gutted(12.6, 8.0, 5.6, 3.4, 'w w D w w', 11, 'brick', .75, .5, 1, ((-2.2, 7.5),)), 'Cottage_Silesian_Ruin_1': gutted(12.2, 7.4, 5.4, 3.3, 'w w D w', 12, 'plaster', .68, .5, 1, ((-.4, 7.2),)), 'Cottage_German_Ruin_1': gutted(11.8, 7.6, 5.4, 2.8, 'w w D w/w w w w', 13, 'plaster', .66, .45, 1, ((-.6, 8.0),)), 'Cottage_French_Ruin_1': gutted(12.4, 8.0, 5.6, 2.8, 'w D A/w w w', 14, 'rubble', .85, .45),
 'Barn_Prussian_Ruin_1': gutted(17.4, 9.2, 3.4, 3.4, 'A . A', 15, 'fieldstone', .7, .25), 'Barn_Silesian_Ruin_1': gutted(15.6, 8.6, 4.6, 4.2, '. A . .', 16, 'brick', .7, .4), 'Barn_French_Ruin_1': gutted(16.6, 8.8, 4.8, 4.8, 'w A w', 17, 'rubble', .8, .4),
 'TownHouse_Polish_Ruin_1': gutted(12.3, 9.8, 7.4, 3.3, 'P D P w/w w w w/w w w w', 18, 'plaster', .66, .55, 1, ((-4.4, 10.5),)), 'TownHouse_Polish_Ruin_2': gutted(12.3, 9.6, 6.6, 3.3, 'w D w P/w w w w', 19, 'plaster', (.70, .62, .46), .35, 1, ((4.4, 9.5),)), 'TownHouse_Log_Ruin_1': burnt(12.2, 8.6, 20, ((-2, 6.4), (2.6, 6.2)), .2, 'boards'),
 'TownHouse_Silesian_Ruin_1': gutted(12.3, 10, 8.8, 2.95, 'w w D w w/w w w w w/w w w w w', 21, 'brick', .72, .5), 'TownHouse_German_Ruin_1': gutted(12.2, 9.8, 7.0, 3.2, 'P D w w/w w w w/w w w w', 22, 'plaster', .66, .4, 1, ((-3.6, 11.0),)),
 'Tenement_Polish_Ruin_1': gutted(15.8, 12.6, 14.6, 3.6, 'P D P P/w w w w w w/w w w w w w/w w w w w w', 23, 'plaster', .62, .6, 1, ((-6.8, 16.5),)), 'Tenement_Polish_Ruin_2': gutted(15.8, 12.8, 13.0, 3.6, 'P A P P/w w w w w/w w w w w/w w w w w', 24, 'plaster', (.62, .55, .42), .3), 'Tenement_German_Ruin_1': gutted(15.8, 12.6, 14.0, 3.5, 'P D P P/w w w w w/w w w w w/w w w w w', 25, 'brick', .7, .5),
}
def build(only=None): return {n: model(n, [f(l) for l in range(4)], thin=int(f.__qualname__.startswith('burnt')), kind='big') for n, f in MODELS.items() if not only or n in only}
if __name__ == '__main__': start(); export('ruins', build().values(), 'big')
