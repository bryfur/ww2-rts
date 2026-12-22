"""Makes vehicles by name:  tools/assets/blender tools/assets/axis/vehicle.py Pz4 [more names]
With `look`: only quick pictures of the shape in out/assets/axis/look (`only=q1,top` to choose among side, front, top, rear, q1, q2, levels; `open`: hatches open).
Without: textures, the file for the game and its sheet by common/ (which knows --draft and --no-sheet)."""
import sys, os, importlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import make

WHERE = {
    'panzer1': 'Pz1 Pz1.1 Pz1.2 PzCommand', 'panzer2': 'Pz2 Pz2.1 Pz2.2', 'panzer3': 'Pz3 Pz3.1 PzCommand.1 Pz3F Pz3G Pz3H Pz3J', 'panzer4': 'Pz4 Pz4.1 Pz4.2 Pz4D Pz4D.1 Pz4E Pz4F', 'panzer_t': 'Pz35 Pz38 Pz38B Pz38E', 'stug': 'StuG3 StuG3.1', 'open_guns': 'PzJager1 SIG33',
    'armoured_cars': 'Car222 Car222.1 Car231 Car231.1', 'halftracks': 'HalfTrack SdKfz10 SdKfz7 SdKfz251 SdKfz251_10 SdKfz251_3 SdKfz251_1940 SdKfz250 SdKfz250.1 SdKfz250.2',
    'lorries': 'GermanTruck GermanTruck.1 GermanTruck.2 GermanTruck.3 GermanTruck.4 GermanTruck.5 GermanTruck.6 GermanTruck.7 GermanTruck.8 GermanTruck.9',
    'ambulances': 'Ambulance AmbulancePolish',
    'small_cars': 'Motorcycle MotorcycleSolo Bicycle Kubelwagen Kubelwagen82 Kubelwagen82.1 Kfz15 StaffCar Sokol1000 Fiat508',
    'polish': 'Tks Tks.1 Tk3 Tp7 Tp7.1 VickersTwin Vickers47 Wz34 Wz29 C2P C4P PolishTruck PolishTruck.1 PolishTruck.2'}

names = [a for a in sys.argv[sys.argv.index('--') + 1:] if a[0] != '-' and a not in ('look', 'check', 'open') and '=' not in a]
for n in names:
    m = next((m for m, k in WHERE.items() if n in k.split()), None)
    if not m: raise SystemExit(f'no vehicle {n}')
    b, scheme, seed, *kind = importlib.import_module(m).KINDS[n]; make(n, b, scheme, seed, *kind)
