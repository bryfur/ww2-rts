# Shared by all model scripts. A script begins with:
#   import sys, os; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
#   from common import scene, mat, track, finish
# builds collections of objects, and ends with finish([...], family='axis'). docs/assets.md says what a model must look like.
from . import scene, mat, track
from .finish import finish, finish_sheet, atlas
