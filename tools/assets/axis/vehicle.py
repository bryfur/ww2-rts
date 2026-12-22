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
    'boats': 'BoatSmall BoatLarge AssaultBoat AssaultBoatBare TowBoat PontoonHalf Pontoon_1 PontoonRamp_1 BridgeB FerryB RaftRubber BridgeK TrestleK Footbridge PileDriver PontoonPolish BridgePolish FerryPolish',
    'bridge_train': 'TrailerPontoon TrailerTrestle TrailerBoats WagonPontoon WagonPontoonPolish',
    'traps': 'MineT MineTLaid MineTStack MineS WireReel WireReelStand WireReelCarried WireHeap SpanishRider SignMines SignMinesPolish SignRoad SignRoad.1 SignRoadPolish RoadPole RoadTrestle',
    'civil': 'CivilCar CivilCar.1 CivilCar.2 CivilCar.3 CivilCar.4 CivilCar.5 CivilCar.6 CivilCar.7 CivilCar.8 CivilCarPolish CivilCarPolish.1 CivilCarPolish.2 CivilCarPolish.3 CivilCarPolish.4 Taxi TaxiPolish DeliveryTrike DeliveryTrike.1 Bus Bus.1 BusPolish PostBus Tram TramTrailer TramPolish TramPolishTrailer CivilTruck CivilTruck.1 CivilTruck.2 CivilTruck.3 CivilTruckPolish CivilTruckPolish.1 CivilTruckPolish.2 TankTruck TankTruck.1 FireEngine FireEngine_1938 FireEnginePolish Tractor Tractor.1 TractorPolish CivilMotorcycle CivilMotorcycle.1 CoalCart MilkCart BeerCart',
    'sites': 'Excavator ExcavatorSteam TowerCrane Derrick SteamRoller ConcreteMixer TipWagon TipWagon.1 FieldLoco FieldRail SandHeap GravelHeap',
    'peace': 'Pz1_1936 Pz1_1937 Pz1_1936.1 Pz1_1937.1 PzCommand_1936 PzCommand_1937 PzCommand_1937.1 Pz2_1937 Pz3_1937 Pz3_1937.1 Pz4_1937 Pz35_1937 Pz38_1937 Car222_1937 Car222_1936 Car222_1937.1 Car231_1936 Car231_1937 Car231_1937.1 SdKfz251_1937 HalfTrack_1936 SdKfz7_1936 GermanTruck_1936 GermanTruck_1936.1 GermanTruck_1936.2 GermanTruck_1936.3 SixWheeler CrewCar CrewCar_1936 Kfz13 Kfz13.1 Kfz13_1936 DummyTank DummyTank.1 WagonMg WagonMg_1936 Pz1_1940 Pz1_1940.1 PzCommand_1940 PzCommand_1940.1 Pz2_1940 Pz35_1940 Car222_1940 Car222_1940.1 Car231_1940 Car231_1940.1 Pz4_1940 Kfz13_1937 Kfz13_1940 Lt35 R2 SwissLth SlovakTruck SlovakTruck.1',
    'small_cars': 'Motorcycle MotorcycleSolo Bicycle Kubelwagen Kubelwagen82 Kubelwagen82.1 Kfz15 StaffCar Sokol1000 Fiat508',
    'polish': 'Tks Tks.1 Tk3 Tp7 Tp7.1 VickersTwin Vickers47 Wz34 Wz29 C2P C4P PolishTruck PolishTruck.1 PolishTruck.2'}

names = [a for a in sys.argv[sys.argv.index('--') + 1:] if a[0] != '-' and a not in ('look', 'check', 'open') and '=' not in a]
for n in names:
    m = next((m for m, k in WHERE.items() if n in k.split()), None)
    if not m: raise SystemExit(f'no vehicle {n}')
    b, scheme, seed, *kind = importlib.import_module(m).KINDS[n]; make(n, b, scheme, seed, *kind)
