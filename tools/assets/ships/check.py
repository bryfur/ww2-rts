"""The levels of every ship in the list, checked as finish() will check them, without baking: tools/assets/blender tools/assets/ships/check.py [NAME ...]"""
import sys, os; H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.join(H, '..', 'allies')]
import far
if __name__ == '__main__': far.run(H)
