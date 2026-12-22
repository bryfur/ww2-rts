"""What ships are made of: grey paint with rust and salt, wooden and steel decks, the red bottom. By formula from the place on the ship (metres; z = 0 is the waterline)."""
import os, sys; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'allies'))
import mats
from mats import Surface, lin, X

RUST = (.36, .22, .14)
GREY, DECK, PALE = .86, .74, .80               # how much darker than the tones written in the scripts: on the game's dark sea and in its light everything stood out too bright (looked at in the viewer off Danzig, December 2026)


def dull(rgb, k): return tuple(v * k for v in rgb)


def painted(name, rgb, rows=(), wear=.5, streak=1.0, rough=.62):
    """painted steel. rows: portholes: (x from, x to, z, distance, radius)"""
    s = Surface(name); c = s.shade(dull(rgb, GREY), .88 + .20 * s.noise(.10, 3, 3.1)); c = s.shade(c, .92 + .16 * s.noise(.9, 4, 7.7))
    side = 1.0 - s.up.abs().step(.5, .85)
    run = s.noise(.9, 4, 1.3, (1, 1, .06)).step(.52, .74) * side * streak
    c = s.shade(c, 1.0 - run * .16)
    rusty = (s.noise(.7, 5, 5.5, (1, 1, .10)).step(.60, .72) * side + s.noise(.35, 5, 2.2).step(.66, .74) * .5) * wear
    c = s.mix((rusty * .55).clamp(), c, RUST)
    c = s.shade(c, 1.0 - s.up.step(.7, .95) * .20)                          # roofs: soot and feet
    c = s.mix((s.up.step(.8, 1.0) * .14 * s.noise(.4, 3, 9.0)).clamp(), c, (.62, .62, .60))
    corner = 1.0 - s.ao(1.2).step(.25, .95); c = s.mix((corner * .40).clamp(), c, (.15, .15, .15))
    seen = None
    for x0, x1, z, d, r in rows:                                    # portholes: dark discs with a lighter rim, on what stands upright
        u = (s.x / d - (s.x / d).round()).abs() * d; q = (u * u + (s.z - z) * (s.z - z)).op('SQRT'); on = s.x.gt(x0) * s.x.lt(x1) * side
        a = q.step(r, r * .8) * on; seen = a if seen is None else seen.max(a)
    if seen is not None: c = s.mix(seen, c, (.07, .075, .08))
    return s.done(c, rough, 0.0, (1.0 - (rusty * .5).clamp()) if seen is None else ((1.0 - (rusty * .5).clamp()) * (1.0 - seen)))


def planks(name='deck', rgb=(.565, .515, .43), width=.35):
    """a scrubbed wooden deck: seams every width metres along the ship, butts now and then"""
    s = Surface(name); f = s.y / width; seam = (f - f.round()).abs()                 # 0 in the middle of a seam
    c = s.shade(dull(rgb, DECK), .80 + .40 * s.noise(2.2, 3, 2.0, (.10, 1 / width * .5, 1))); c = s.shade(c, .85 + .30 * s.noise(.18, 3, 6.0))
    c = s.mix(seam.step(.16, .05) * .35, c, (.20, .17, .13)); corner = 1.0 - s.ao(1.5).step(.2, .95)
    return s.done(s.mix((corner * .45).clamp(), c, (.16, .14, .11)), .88)


def steel_deck(name='plate', rgb=(.34, .355, .365)):
    s = Surface(name); c = s.shade(rgb, .82 + .36 * s.noise(.5, 4, 2.0)); c = s.mix(s.noise(.6, 5, 4.4).step(.60, .72) * .35, c, RUST); corner = 1.0 - s.ao(1.2).step(.2, .95)
    return s.done(s.mix((corner * .45).clamp(), c, (.13, .13, .13)), .80, 0.0, 1.0 - s.noise(.6, 5, 4.4).step(.60, .72) * .5)


def bottom(name='bottom', rgb=(.36, .15, .12)):
    s = Surface(name); c = s.shade(rgb, .75 + .5 * s.noise(.6, 4, 2.0)); return s.done(s.mix(s.z.step(-1.5, -.2) * .5 * s.noise(1.2, 4, 1.0), c, (.20, .26, .17)), .85)


def common(hull, upper, rows=(), upper_rows=(), deck=(.565, .515, .43), extra=None):
    m = {'paint': painted('paint', upper, upper_rows), 'hull': painted('hull', hull, rows, wear=.7), 'deck': planks('deck', deck), 'plate': steel_deck(), 'bottom': bottom(),
         'black': mats.plain('black', (.095, .095, .10), .85, vary=.4, dust=0), 'dark': mats.plain('dark', (.055, .055, .06), .9, dust=0), 'canvas': mats.plain('canvas', dull((.62, .60, .53), PALE), .95, vary=.4, dust=0),
         'wood': mats.plain('wood', (.47, .36, .23), .7, dust=0), 'steel': mats.plain('steel', (.33, .34, .35), .55, .3, dust=0), 'white': mats.plain('white', dull((.80, .79, .75), PALE), .8, dust=0),
         'glass': mats.plain('glass', (.16, .20, .22), .15, vary=.1, dust=0), 'brass': mats.plain('brass', (.50, .40, .22), .4, .6, dust=0)}
    m.update(extra or {}); return m
