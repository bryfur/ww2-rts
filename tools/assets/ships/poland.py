"""Small ships of the Polish navy in 1939. poland.py NAME [--look]; NAMES below.

Gryf       minelayer, 103.0 x 13.06 x 3.6 m, six 12 cm in two single and two twin mounts     measures: en.wikipedia
Haller     gunboats General Haller and Komendant Pilsudski, 55 x 7 x 2.9 m, two 7.5 cm       en.wikipedia
Jaskolka   minesweepers of the Jaskolka class ("ptaszki"), 45 x 5.5 x 1.7 m, one 7.5 cm       measures from memory
MonitorPL  river monitors of the Vistula and the Pina (Warszawa, Torun, Pinsk, Horodyszcze; near enough for Krakow and Wilno), 34.5 x 5.05 x 0.7 m   measures from memory
where things stand along and across the ships: memory of photographs, +-2 m (monitor +-1 m); heights guessed. Tones ours, no flags.
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *
from destroyers import POL, destroyer

RIVER = dict(hull=(.37, .41, .36), upper=(.42, .46, .40))


def Gryf():
    def more(s):
        for y in (2.6, -2.6):                                            # four rails for mines out over the stern
            for q in (1.0, 1.9):
                with s.m.of('black'), s.m.fine(): s.m.tube([(-50.4, y * q * .62, 3.4), (-24, y * q, 3.4)], .07, 3)
        with s.m.of('steel'):
            for i in range(6):
                for y in (2.1, -2.1):
                    with s.m.at((-47.5 + 1.3 * i, y, 3.4)), s.m.fine(): s.m.cyl(.32, 0, .9, 8)
        crane(s.m, -14.6, 0, 4.4, 5.5, 6.0, 180); s.block(-2.6, 12.0, 4.3, None, 8.0, cut=.6); s.block(-10.5, -2.6, 3.0, None, 6.1, cut=.5)
    return destroyer('Gryf', 103.0, 13.06, 3.6, (3.3, 3.3, 5.8, 7.2), POL, (15.2, 25.4, 4.0, (2.6, 4.9, 7.2)), [(3.2, 15.2, 2.4, 1.6, .02)], [(13.2, 26.0, .02), (-12.6, 20.0, .02)], [(37.4, .1, 0, 's', 6.0), (30.4, 2.4, 0, 't', 6.0), (-22.4, 2.4, 180, 't', 6.0), (-31.8, .1, 180, 's', 6.0)], [],
        houses=[(-26.6, -11.0, 3.2, 2.4), (28.0, 34.2, 2.9, 2.4)], boats=[(6.0, 5.2, 8.4), (-4.6, 5.0, 7.0)], lights=[(-9.6, 2.7)], flak=[(-14.0, 2.0, 2.5, .04, 110), (13.0, 3.6, 2.7, .0132, 60), (-1.0, 3.4, 2.4, .04, 90)], rake=(2.2, 2.6, 1.6), stern=(.62, .35), brk=-10.6, bow=2.3, mines=False, extra=more)


def Haller():
    s = Ship('Haller', 55.0, 7.0, 2.9, [(-27.5, 2.2), (-8, 1.9), (9.5, 1.9), (9.5, 3.7), (18, 3.9), (27.5, 4.5)], colours=POL, fore=(2.0, 1.5), aft=(2.0, 1.6), stern=(.30, .10), mid=(-.12, .06), rake=(1.0, 1.8, 2.4), rows=[(-24, -10, 1.2, 1.8, .15), (10, 23, 2.7, 1.8, .15)])
    s.block(-17.4, 9.6, 2.0, None, 3.9, cut=.5); s.block(9.8, 14.2, 2.1, None, 5.9, bridge=True); s.block(10.6, 13.6, 1.6, 5.9, 7.9, bridge=True); s.windows(10.6, 13.6, .7, 6.9); s.platform(8.6, 13.8, 2.6, 7.8, .9); s.funnel(1.6, 3.9, 10.4, 1.05, .9, (6.6, .1), .05)
    s.mast(9.2, 3.8, 19.0, .15, .03, ((14.6, 3.6),), top=10.8); s.mast(-10.4, 3.8, 15.0, .13, .03, ((11.8, 2.4),)); s.gun(18.6, None, 0, .075, 3.6, shield=True, r=1.1); s.gun(-20.6, None, 180, .075, 3.6, shield=True, r=1.1); s.light(-6.2, 3.95, r=.42)
    for y in (2.6, -2.6): s.boat(-3.6, y, 4.6, 6.0, 1.7, .8); s.boat(5.0, y, 4.6, 4.8, 1.5, .7)
    s.vents([(-7.6, 1.3), (-7.6, -1.3), (4.2, 1.3), (4.2, -1.3)], 1.1, .25, 3.9); s.hatches([(-24, 0, 1.0, .9), (22.6, 0, .9, .8)]); s.deckwork(bow=.39); s.stays([((8.9, 0, 15.5), (25, 0, 4.4)), ((8.9, 0, 15.5), (-10.6, 0, 14)), ((-10.6, 0, 14), (-26, 0, 2.3))]); return s.done(screws=(1.4, -1.4))


def Jaskolka():
    s = Ship('Jaskolka', 45.0, 5.5, 1.7, [(-22.5, 1.7), (-6, 1.7), (7.0, 1.7), (7.0, 3.2), (22.5, 3.9)], colours=POL, fore=(2.0, 1.5), aft=(2.6, 2.2), stern=(.6, .4), mid=(-.15, .06), rake=(1.2, 1.6, .9), boot=(-.35, .25), rows=[(8, 18, 2.3, 1.7, .12), (-20, -8, 1.0, 1.9, .12)])
    s.block(-8.0, 7.2, 1.5, None, 3.4, cut=.4); s.block(6.6, 10.8, 1.7, None, 5.2, bridge=True); s.windows(6.6, 10.8, .8, 4.3); s.platform(6.0, 10.6, 1.8, 5.1, .9); s.funnel(2.2, 3.4, 7.0, .95, .75, None, .08)
    s.mast(5.8, 3.4, 13.0, .1, .04, ((10.4, 2.4),)); s.mast(-9.0, 1.7, 8.0, .08, .03); s.gun(14.4, None, 0, .075, 3.4, shield=True, r=1.0); s.gun(-3.6, 3.4, 180, .0079, 1.0, shield=False, r=.4); s.boat(-1.0, 0, 4.0, 4.6, 1.5, .6, davit=False)
    winches(s.m, [(-12.6, 0)], 1.7); s.vents([(4.6, 1.0), (4.6, -1.0), (-6.4, .9), (-6.4, -.9)], .8, .18, 3.3)
    for y in (1.5, -1.5):
        crane(s.m, -21.0, y, 1.7, 1.4, 2.2, 180)
        for i in range(5):
            with s.m.at((-14.6 - i * 1.0, y * 1.05, 1.7)), s.m.of('black'), s.m.fine(): s.m.cyl(.25, 0, .8, 7)
    s.deckwork(bow=.40); s.stays([((5.6, 0, 11.4), (20.6, 0, 3.8)), ((5.6, 0, 11.4), (-9.0, 0, 7.4))]); return s.done(screws=(1.1, -1.1))


def MonitorPL():
    s = Ship('MonitorPL', 34.5, 5.05, .7, [(-17.25, .9), (0, .75), (17.25, 1.0)], colours=RIVER, fore=(2.6, 2.4), aft=(3.0, 3.0), stern=(.6, .5), mid=(-.28, .24), rake=(.6, .8, .5), boot=(-.12, .08), low=.97, transom=True)
    s.block(-8.8, 5.6, 1.75, None, 2.35, cut=.4); s.block(1.6, 4.8, 1.15, 2.35, 4.1, cut=.45); s.platform(-2.6, 2.0, 1.4, 2.35, .7); s.windows(1.6, 4.8, .6, 3.4, .25)
    p = lambda r: [(r * .92, r * .38), (r * .66, r * .75), (0, r), (-r * .66, r * .75), (-r * .92, r * .38)]
    s.turret(9.0, .95, 1.55, 1.35, ((.38, -.38), 2.4, .075, .7), 0, (-150, 150), p(1.55), up=(-5, 40), base=.2, recoil=.35); s.turret(-11.8, .95, 1.35, 1.35, ((0,), 1.9, .10, .6), 180, (-150, 150), p(1.35), up=(-5, 45), base=.2, recoil=.35)
    s.funnel(-4.6, 2.35, 4.6, .45, .45, None, .0); s.mast(.8, 3.4, 9.0, .07, 0, ((7.4, 1.6),)); s.light(-1.4, 2.7, r=.3); s.gun(-7.2, 2.35, 180, .0079, 1.0, shield=False, r=.35); s.boat(-13.8, 1.3, 1.25, 3.2, 1.2, .45, davit=False)
    s.hatches([(13.4, 0, .8, .7), (-15.2, -.6, .8, .7)]); s.vents([(-6.4, 1.1), (-6.4, -1.1)], .5, .15, 2.35); s.deckwork(bow=.42, anchors=False); return s.done(screws=(.8, -.8))


NAMES = dict(Gryf=(Gryf, 103.0), Haller=(Haller, 55.0), Jaskolka=(Jaskolka, 45.0), MonitorPL=(MonitorPL, 34.5))


def make(name='Gryf'): return NAMES[name][0]()


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), NAMES[n][1], 2048 if NAMES[n][1] > 100 else 1024)
