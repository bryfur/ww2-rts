"""Builds the men: tools/assets/blender tools/assets/men/men.py [--view OUT.png] ..."""
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
import kit, skel, paint, body, gear, arms, dress


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)
