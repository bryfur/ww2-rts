"""Who wears what. A soldier is put together from body.py, gear.py and arms.py; DRESS holds the armies, LOOKS every model of the game."""
import numpy as np
from kit import Mesh, V, srgb
from paint import C
from skel import *
import body as b
import gear as g
import arms

SKIN = srgb('#c79a7c') / 0.80
tone = lambda h: srgb(h) / 0.80                # the picture's cloth is 0.8 light on average

# Field grey of the M36 field blouse with its dark green collar, stone grey trousers (worn until 1940), boots of blackened leather, helmet still in
# smooth dark "apple green": Reibert 1938/39 and Wikipedia, "Uniforms of the German Army (1935-1945)". The tones themselves are judged by eye.
GERMAN = dict(coat=tone('#6d6f5a'), collar=tone('#33473a'), legs=tone('#74736c'), leather=tone('#2b2622'), helmet=tone('#4b5044'), canvas=tone('#77755a'), tin=tone('#5d6250'), felt=tone('#5b4634'))


def german(m, q, d, pack='assault', weapon=None):
    b.head(m, q, SKIN, 1.70)
    b.hands(m, q, SKIN)
    b.trousers(m, q, d['legs'], shins=d['leather'])
    b.pelvis(m, q, d['legs'])
    b.boots(m, q, d['leather'])
    b.jacket(m, q, d['coat'], 'german_upper', 'german_skirt')
    b.sleeves(m, q, d['coat'])
    b.collar(m, q, d['collar'])
    b.shoulder_straps(m, q, d['collar'])
    g.stahlhelm(m, q, d['helmet'])
    b.belt(m, q, d['leather'])
    if q <= 1:
        for s in (1, -1):
            b.hang(m, g.three_pouches(q, d['leather']), s * 34, 1.040, 0.008)
        b.hang(m, g.bread_bag(q, d['canvas']), -118, 1.030, 0.004)
        b.hang(m, g.canteen(q, d['felt']), -150, 1.030, 0.012)
        b.hang(m, g.gas_tin(q, d['tin']), 168, 1.090, 0.066, lean=8)
        b.hang(m, g.spade(q, d['leather'], tone('#8a6a45')), 96, 1.030, 0.008, weight=(HIPS, THIGH, 0.45))
        g.y_straps(m, q, d['leather'])
        if pack == 'assault':                   # shelter cloth and mess tin on the straps
            b.hang(m, g.roll(q, 0.40, 0.056, d['canvas'] * 0.92, d['leather']), 180, 1.335, 0.0)
            b.hang(m, g.mess_tin(q, d['tin']), 180, 1.215, 0.004)
    elif q == 2:
        m.kind = 'gear'
        b.hang(m, g.roll(2, 0.40, 0.056, d['canvas'] * 0.75), 180, 1.335, 0.0)
    if weapon:
        arms.GUNS[weapon](m, q)


def settle(m):
    """Sets the head a little deeper between the shoulders, and what the hands hold where its bone rests."""
    p = np.concatenate(m.p)
    for k in (WEAPON, PROP):
        p[np.array(m.b0) == k] += JOINT[k]
    on = np.array(m.b0) == HEAD
    p[on, 2] -= 0.014 * np.array(m.w)[on]
    m.p = [p]
    return m


def german_rifle(q):
    m = Mesh()
    german(m, q, GERMAN, weapon='Kar98k')
    return settle(m)


LOOKS = {'GermanRifle': german_rifle}
