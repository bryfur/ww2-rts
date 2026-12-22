"""What horse-drawn things and trailers share: wooden wheels, pole and swingletrees, drawbars; and letters for signs.
Harness as agreed between a-guns and a-men (guns/wagons.py): a pair stands with the middle of its backs `horses` ahead, .42 m to each side; its traces end 1.15 m behind that, .88 m high."""
import math
import colours
from kit import T, R, frame, plate, Vector
SIDE, TRACE, HIGH = .42, 1.15, .88


def wood_wheel(v, name, at, r, w=.065, spokes=12, mat='wood', iron='steel', like=None):
    if like: return v.copy(name, like, at, at[1] < 0)
    p = v.part(name, at, radius=r); L = v.level; n = v.seg(16)
    with p.at(T(*at)):
        if L == 3: p.lathe([(-w / 2, 0), (-w / 2, r), (w / 2, r), (w / 2, 0)], 5, axis='y', mat=mat, lod=3); return
        q = r - .085; p.lathe([(-w / 2, q), (-w / 2, r), (w / 2, r), (w / 2, q), (-w / 2, q)], max(9, n), axis='y', mat=[mat, iron, mat, mat], lod=2, smooth=False)
        p.lathe([(-.15, 0), (-.15, .055), (-.05, .085), (.05, .085), (.15, .055), (.17, 0)] if L == 0 else [(-.12, .07), (.15, .06), (.15, 0)], v.seg(8), axis='y', mat=mat, lod=1)
        m = spokes if L < 2 else 5
        for i in range(m): a = 2 * math.pi * (i + .5) / m; p.tube([(math.cos(a) * .06, 0, math.sin(a) * .06), (math.cos(a) * (q + .01), 0, math.sin(a) * (q + .01))], .024, 4 if L == 0 else 3, mat, 2, caps=False)


def team(v, h, x0, z0, horses=3.0, tip=.95, wood='wood', pairs=1):
    """Pole from the fore carriage at (x0, z0), swingletrees, the places of the horses. pairs=2: a second pair in front, on long traces."""
    xs = horses - TRACE; a = (x0, 0, z0); b = (horses + .92, 0, tip); L = v.level
    h.tube([a, b], .045, v.seg(6), wood, 3, r2=.03); h.tube([(xs - .17, -SIDE - .2, HIGH - .02), (xs - .17, SIDE + .2, HIGH - .02)], .032, v.seg(5), wood, 2)
    for i, s in ((1, 1), (2, -1)):
        h.tube([(xs, s * SIDE - .36, HIGH), (xs, s * SIDE + .36, HIGH)], .024, v.seg(5), wood, 1); h.tube([(xs - .17, s * SIDE, HIGH), (xs, s * SIDE, HIGH)], .012, 3, 'steel', 0)
        for k in range(pairs): v.place(f'horse_{i + 2 * k}', (horses + k * 3.0, s * SIDE, 0)); v.place(f'swing_{i + 2 * k}', (xs + k * 3.0, s * SIDE, HIGH))
    v.place('pole', b)


def carriage(h, x, r, half, z, wood='wood'):
    """An axle bed with its bolster, up to a body lying at z."""
    h.box(x - .055, x + .055, -half, half, r - .055, r + .055, wood, 2); h.box(x - .06, x + .06, -half + .16, half - .16, z - .12, z, wood, 1)
    for s in (1, -1): h.box(x - .04, x + .04, s * (half - .32) - .05, s * (half - .32) + .05, r, z - .1, wood, 1)


# Letters as strokes on a field two wide and four high; no font is used
STROKES = {'A': '0 0 1 4 2 0;.5 1.5 1.5 1.5', 'B': '0 0 0 4 1.5 4 2 3 1.5 2 0 2;1.5 2 2 1 1.5 0 0 0', 'C': '2 3.3 1.4 4 .6 4 0 3.2 0 .8 .6 0 1.4 0 2 .7', 'D': '0 0 0 4 1.2 4 2 3 2 1 1.2 0 0 0', 'E': '2 0 0 0 0 4 2 4;0 2 1.5 2', 'F': '0 0 0 4 2 4;0 2 1.5 2',
    'G': '2 3.3 1.4 4 .6 4 0 3.2 0 .8 .6 0 2 0 2 1.8 1.2 1.8', 'H': '0 0 0 4;2 0 2 4;0 2 2 2', 'I': '1 0 1 4', 'K': '0 0 0 4;2 4 0 1.8;.7 2.5 2 0', 'L': '0 4 0 0 2 0', 'M': '0 0 0 4 1 1.6 2 4 2 0', 'N': '0 0 0 4 2 0 2 4', 'O': '.6 0 0 .8 0 3.2 .6 4 1.4 4 2 3.2 2 .8 1.4 0 .6 0',
    'P': '0 0 0 4 1.5 4 2 3 1.5 2 0 2', 'R': '0 0 0 4 1.5 4 2 3 1.5 2 0 2;1 2 2 0', 'S': '2 3.4 1.4 4 .6 4 0 3.2 .4 2.3 1.6 1.7 2 .8 1.4 0 .6 0 0 .6', 'T': '0 4 2 4;1 4 1 0', 'U': '0 4 0 .8 .6 0 1.4 0 2 .8 2 4', 'Ü': '0 3.4 0 .8 .6 0 1.4 0 2 .8 2 3.4;.5 4.4 .5 4;1.5 4.4 1.5 4', 'J': '2 4 2 .8 1.4 0 .6 0 0 .8', 'V': '0 4 1 0 2 4', 'W': '0 4 .5 0 1 2.6 1.5 0 2 4', 'X': '0 0 2 4;0 4 2 0', 'Y': '0 4 1 2 2 4;1 2 1 0', 'Z': '0 4 2 4 0 0 2 0'}
def write(p, text, h, mat='black', z=.005, x0=None, w=None):
    """Words on a plate, in its frame, middle at the origin."""
    u = h / 4; step = u * 2.9; x = -(len(text) * step - u * .9) / 2 if x0 is None else x0
    for ch in text:
        for s in STROKES.get(ch, '').split(';'):
            q = [float(k) for k in s.split()]; pts = [(x + a * u, (b - 2) * u) for a, b in zip(q[::2], q[1::2])]
            if len(pts) > 1: p.line(pts, w or h * .15, mat, closed=False, z=z)
        x += step * (.6 if ch == ' ' else 1)
