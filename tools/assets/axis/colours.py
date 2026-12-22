"""More paints and stuffs, beside paint.py so that a change here bakes only what uses it: boats, civil cars, building sites, the army of 1936."""
import paint

def one(c): return dict(c=(c, (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1)

paint.SCHEMES.update({
    # The army's coat from 1927 to 1937, 'Buntfarbenanstrich': RAL 17 earth yellow, 18 brown, 28 green, sprayed in waves, another pattern on each vehicle, the borders feathered or drawn in black; the sheets left unpainted
    # (C. Ankerstjerne, 'German Armor Camouflage', panzerworld.com/german-armor-camouflage). Here feathered. Shades and shares: ours.
    'german1936': dict(c=((.335, .378, .305), (.530, .460, .325), (.368, .290, .235)), share=(.36, .30), size=2.2, soft=.045),
    # Czech tanks: green, brown and ochre in patches, as a-guns' CZECH; Romania's R-2 in one green; the Swiss ones grey-green. Shades from memory.
    'czech': dict(c=((.345, .375, .240), (.565, .490, .335), (.330, .245, .185)), share=(.33, .30), size=2.0, soft=.03), 'romanian': one((.370, .370, .250)), 'swiss': one((.350, .375, .330)),
    # Civil: guesses after colour photographs of streets before the war. Most cars were dark.
    'black': one((.135, .135, .140)), 'maroon': one((.315, .125, .120)), 'navy': one((.140, .180, .265)), 'bottle': one((.150, .235, .190)), 'cream': one((.735, .690, .560)), 'mouse': one((.470, .465, .440)),
    'bus_ivory': one((.760, .715, .580)), 'bus_red': one((.560, .190, .150)), 'fire_red': one((.500, .105, .090)), 'fire_green': one((.170, .260, .195)), 'machine': one((.300, .355, .330)), 'iron': one((.250, .250, .245)), 'lanz': one((.330, .380, .400)),
    'site_yellow': one((.640, .500, .200)), 'site_red': one((.440, .190, .140)), 'post': one((.690, .540, .150)), 'coal': one((.260, .255, .245)), 'milk': one((.700, .715, .690))})
paint.LOOK.update({
    'hoop': ((.250, .255, .260), .50, .7, .5), 'seat': ((.330, .315, .250), .93, 0, .6), 'gum': ((.300, .310, .275), .82, 0, .5), 'gum2': ((.400, .400, .350), .85, 0, .5), 'plank': ((.505, .430, .320), .90, 0, .5), 'oldplank': ((.400, .365, .315), .95, 0, .6), 'log': ((.350, .275, .200), .95, 0, .5), 'galvan': ((.500, .515, .520), .50, .5, .6),
    'bridge': ((.345, .365, .365), .65, .2, .7), 'roof': ((.590, .585, .560), .80, 0, .6), 'brass': ((.560, .430, .200), .40, .8, .3), 'coal': ((.085, .085, .090), .75, .1, .2), 'sand': ((.610, .530, .390), 1.0, 0, 0), 'cement': ((.560, .550, .520), 1.0, 0, .3),
    'second': ((.700, .660, .540), .60, 0, .7), 'maroon': ((.330, .130, .120), .60, 0, .6), 'warn': ((.800, .640, .150), .75, 0, .4), 'ply': ((.560, .440, .290), .70, 0, .5), 'blue': ((.180, .260, .380), .70, 0, .5), 'milkcan': ((.620, .630, .630), .40, .7, .3)})
