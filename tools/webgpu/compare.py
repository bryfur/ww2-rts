#!/usr/bin/env python3
"""Compare two folders of pictures: how many pixels differ, by how much. A third argument is a folder for pictures of the differences (times 8)."""
import sys, pathlib, numpy as np
from PIL import Image
a, b = map(pathlib.Path, sys.argv[1:3])
worst = 0
for f in sorted(a.glob("*.png")):
    if not (b / f.name).exists(): print(f"{f.stem:10} missing"); worst = 255; continue
    p, q = (np.asarray(Image.open(d / f.name).convert("RGB")).astype(int) for d in (a, b))
    if p.shape != q.shape: print(f"{f.stem:10} other size"); worst = 255; continue
    d = np.abs(p - q).max(axis=2)
    worst = max(worst, d.max())
    print(f"{f.stem:10} differ {np.mean(d > 0) * 100:7.3f} %   by more than 2: {np.mean(d > 2) * 100:7.3f} %   by more than 16: {np.mean(d > 16) * 100:7.4f} %   most {d.max():3}   mean {np.abs(p - q).mean():.4f}")
    if len(sys.argv) > 3: out = pathlib.Path(sys.argv[3]); out.mkdir(exist_ok=True); Image.fromarray(np.clip(np.abs(p - q) * 8, 0, 255).astype(np.uint8)).save(out / f.name)
sys.exit(worst > 0)
