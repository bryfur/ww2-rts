"""PMZ-A-750, the heavy motorcycle of the Red Army from 1934, with a sidecar on the right; built with the machine of cars.py.
Run: tools/assets/blender tools/assets/allies/moto_su.py [--look]

2.085 m long, 0.89 wide, 0.95 high without the sidecar                 en.wikipedia (PMZ-A-750); two cylinders in V; the shape after its picture on a stamp of 2019; the sidecar from memory, +-8 cm"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cars import *
from soviet import paint


def pmz(M):
    m, f, b = machine(M, 1.40, .345, 'twin', -1, False, (.125, .20)); r = .345; y, yw, xw = .70, 1.14, -.28
    M.same('wheel_r3', 'wheel_l1', (xw, -yw, r), math.pi); side_frame(m, -1, y, -.38, .55, yw, xw, r)
    ring = lambda w, z0, z1: [(-y + w * a, z0 + (z1 - z0) * c) for a, c in ((.50, 0), (.85, .12), (1, .60), (.96, .94), (.60, 1), (-.60, 1), (-.96, .94), (-1, .60), (-.85, .12), (-.50, 0))]
    rows = [(-.86, ring(.21, .46, .74)), (-.55, ring(.27, .38, .80)), (.05, ring(.27, .36, .80)), (.50, ring(.24, .38, .82)), (.88, ring(.15, .48, .74)), (1.02, ring(.07, .56, .68))]
    with m.core(2): body(m, rows)
    with m.last(): m.hexa([(-.82, -y - .25, .40), (.55, -y - .25, .38), (.55, -y + .25, .38), (-.82, -y + .25, .40)], [(-.82, -y - .24, .80), (1.0, -y - .08, .72), (1.0, -y + .08, .72), (-.82, -y + .24, .80)], False)
    with m.at((0, -y, 0)):
        with m.of('dark'): m.poly([(-.36, -.20, .806), (.26, -.20, .818), (.26, .20, .818), (-.36, .20, .806)])
        with m.of('leather'):
            m.tube([(-.38, -.21, .81), (.27, -.215, .824), (.31, 0, .83), (.27, .215, .824), (-.38, .21, .81)], .018, 5)
            with m.core(2): m.hexa([(-.46, -.20, .76), (-.36, -.20, .76), (-.36, .20, .76), (-.46, .20, .76)], [(-.53, -.19, .99), (-.46, -.19, 1.00), (-.46, .19, 1.00), (-.53, .19, .99)])
        with m.of('steel'): m.tube([(.34, -.18, .83), (.32, -.17, .92), (.32, .17, .92), (.34, .18, .83)], .010, 4)       # the grip before the passenger
        with m.at((-.95, 0, .66)): spare(m, .345)
        tarp(m, .66, 0, .30, .055, 'y', z=.77)
    with m.core(2), m.at((0, -yw, 0)): guard(m, xw, r, r + .05, -5, 185, .085, 8)
    M.place('seat_2', (-.14, -y, .55))


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    M = Bike('PMZ750', mats.common({'paint': paint(mud_top=.5, dust=.6)})); pmz(M); sheet.done(M, 3.0)
