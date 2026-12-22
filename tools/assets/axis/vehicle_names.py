"""Where each vehicle is written, for wreck.py: read out of vehicle.py without running it."""
import ast, importlib, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
def where():
    for node in ast.parse(open(os.path.join(HERE, 'vehicle.py')).read()).body:
        if isinstance(node, ast.Assign) and node.targets[0].id == 'WHERE': return ast.literal_eval(node.value)
def find(name):
    m = next((m for m, k in where().items() if name in k.split()), None)
    if not m: raise SystemExit(f'no vehicle {name}')
    return importlib.import_module(m).KINDS[name]
def asked(): return [a for a in sys.argv[sys.argv.index('--') + 1:] if a[0] != '-' and a not in ('look', 'check', 'open') and '=' not in a]
