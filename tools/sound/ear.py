#!/usr/bin/env python3
"""What an ear would notice first, measured, since whoever changes the sounds may not be able to listen.

    tools/sound/ear.py FILE.wav...

For each: level and peak (dBFS); the loudest second against the median one; clicks (single samples that stick out of the 10 ms
around them by 12 dB more than anything else in the second, high notes only); left against right (dB); the strongest
repeat between half a second and ten (1 would be the same half second again); how much stands at the limit.
"""
import sys, wave
import numpy as np

def read(name):
    with wave.open(name) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32) / 32768
        return x.reshape(-1, w.getnchannels()), w.getframerate()
def db(v): return 20 * np.log10(np.maximum(v, 1e-6))

print(f"{'':28s} level  peak  loudest s  clicks  right-left  repeat (after s)  at the limit")
for name in sys.argv[1:]:
    x, r = read(name)
    mono = x.mean(1)
    second = np.sqrt(np.square(mono[:len(mono) // r * r]).reshape(-1, r).mean(1))
    # Clicks: third difference, its peak in each millisecond against the rest of the second.
    e = np.abs(np.diff(mono, 3)); m = r // 1000; e = e[:len(e) // m * m].reshape(-1, m).max(1)
    clicks = 0
    for i in range(500, len(e) - 500, 500):
        part = np.sort(e[i - 500:i + 500]); at = int(np.argmax(e[i - 250:i + 250])) + i - 250
        near = np.r_[e[at - 12:at - 2], e[at + 3:at + 13]]
        clicks += e[at] > 4 * part[-6] and e[at] > 12 * near.max()       # alone in its second, with nothing dying away after it
    # Repeats: normalised correlation of half seconds with what came up to ten seconds before, above 200 Hz.
    k = max(1, r // 12000); q = mono - np.convolve(mono, np.ones(r // 400) / (r // 400), "same")
    q = q[:len(q) // k * k].reshape(-1, k).mean(1); s = r // k; best, lag = 0, 0
    for a in range(10 * s, len(q) - s // 2, s // 2):
        w = q[a:a + s // 2]; past = q[a - 10 * s:a]
        n = len(past) + len(w); c = np.fft.irfft(np.fft.rfft(past, n) * np.conj(np.fft.rfft(w, n)), n)[:len(past) - s // 2]
        p = np.sqrt(np.convolve(past ** 2, np.ones(s // 2), "valid")[:len(c)] * (w ** 2).sum()) + 1e-9
        c = np.abs(c / p); i = int(np.argmax(c))
        if c[i] > best: best, lag = float(c[i]), (10 * s - i) / s
    lr = db(np.sqrt((x[:, -1] ** 2).mean())) - db(np.sqrt((x[:, 0] ** 2).mean()))
    print(f"{name[-28:]:28s} {db(np.sqrt((mono ** 2).mean())):5.1f} {db(np.abs(x).max()):5.1f} {db(second.max()) - db(np.median(second)):8.1f} {clicks:8d} {lr:10.1f} {best:12.2f} ({lag:4.1f}) {np.mean(np.abs(x) > 0.9699) * 100:10.3f} %")
