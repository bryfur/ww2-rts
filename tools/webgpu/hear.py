#!/usr/bin/env python3
"""What a recording is like, for comparing the page's sound with the game's own: hear.py FILE.wav... [--last SECONDS]
Loudness (as RMS, dB below full scale), peak, share of clipped samples, silence within the sound (blocks that came too late), jumps, and where the
power lies by octaves. The native game records itself with WW2_HEAR=FILE.wav; browse.py's step `hear SECONDS NAME` records the page."""
import sys, wave
import numpy as np
args = sys.argv[1:]
last = float(args.pop(args.index("--last") + 1)) if "--last" in args else 0
for f in (a for a in args if a != "--last"):
    with wave.open(f) as w: rate, a = w.getframerate(), np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, w.getnchannels()) / 32768
    if last: a = a[-int(last * rate):]
    if not len(a) or not a.any(): print(f"{f}: SILENCE, {len(a) / rate:.1f} s"); continue
    db = lambda v: 10 * np.log10(max(float(v), 1e-12))
    sec = [db((a[i:i + rate] ** 2).mean()) for i in range(0, len(a) - rate + 1, rate)]
    still = np.concatenate([[False], (a == 0).all(axis=1), [False]])
    at = np.flatnonzero(np.diff(still.astype(int))); runs = (at[1::2] - at[::2]); runs = runs[runs >= 64]
    step = np.abs(np.diff(a, axis=0)).max(axis=1); near = np.convolve(step, np.ones(64) / 64, "same"); jumps = int(((step > 0.02) & (step > 12 * near)).sum())
    p = np.abs(np.fft.rfft(a.mean(axis=1))) ** 2; hz = np.fft.rfftfreq(len(a), 1 / rate); all_ = p[hz > 20].sum()
    bands = [(lo, db(p[(hz >= lo) & (hz < lo * 2)].sum() / all_)) for lo in (31, 62, 125, 250, 500, 1000, 2000, 4000, 8000)]
    print(f"{f}: {len(a) / rate:.1f} s at {rate}; RMS {db((a ** 2).mean()):.1f} dB (a second: {min(sec, default=0):.1f} to {max(sec, default=0):.1f}), peak {20 * np.log10(np.abs(a).max()):.1f}, clipped {(np.abs(a) > 0.999).mean() * 100:.3f} %, "
          f"silent gaps {len(runs)} ({runs.sum() / rate * 1000:.0f} ms), jumps {jumps}\n    by octaves from 31 Hz: " + " ".join(f"{v:.0f}" for _, v in bands))
