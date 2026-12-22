"""Where a German armoured vehicle wears its cross, by year. Both orders as translated by C. Ankerstjerne, 'German Armor Balkenkreuz' (panzerworld.com/german-armor-balkenkreuz):
13 and 15 July 1939 (bulletin of 21 July, page 230): solid white, arms 100 mm wide, on all four sides; which plate and how large by type, for instance Panzer I and II on the turret's sides and stern, III and IV on driver's plate,
sides of the superstructure and turret's stern. 26 October 1939 (bulletin of 7 November, page 338): none in front any more, none on the turret, only open crosses, white bars about 25 mm wide, on the sides and stern of the superstructure.
Many units filled them with black; so do we. Armoured carriers are not named in the order of July: that they wear one here is assumed."""
import kit
_draw = kit.Part.cross


def cross(s, size, style='white', z=.004, of=None):
    """of=1939: only while the crosses were white; of=1940: only after that; without: both, but from 1940 on not on turrets and not in front."""
    y = s.v.year
    if of and (y >= 1940) != (of >= 1940): return
    if y >= 1940 and (s.name.startswith(('turret', 'gun')) or (s.m.col[2].x > .08 and abs(s.m.col[2].y) < .3)): return
    _draw(s, size, style, z)
kit.Part.cross = cross
