"""What an ear would catch first, measured on one part alone and without the hall: joins.py SCORE PART [PART...]
At every join of a slur the level before, in and after it (no hole, no attack louder than its note), the pitch of long notes against the
written one, the vibrato of the notes against each other, and whether two neighbours of the same pitch come from the same recording."""
import sys
import numpy as np
from scipy.signal import butter, sosfiltfilt, hilbert
import play, instruments
from play import Score, RATE

def level(x, a, b):
    s = x[max(0, int(a * RATE)):int(b * RATE)]
    return 10 * np.log10((s ** 2).mean() + 1e-12) if len(s) else -120

def pitch(x, a, b, m):
    """Cents against the written note over the time from a to b, a value every 10 ms: the phase of the strongest of the first harmonics."""
    f0 = 440 * 2 ** ((m - 69) / 12)
    lo, hi = int(a * RATE), int(b * RATE)
    s = x[lo:hi]
    best, got = -1, None
    for h in (1, 2, 3):
        f = f0 * h
        y = sosfiltfilt(butter(3, [f * 0.955, f * 1.047], 'band', fs=RATE, output='sos'), s)
        p = (y ** 2).mean() / h
        if p > best: best, got = p, (y, f)
    y, f = got
    z = hilbert(y)
    d = np.diff(np.unwrap(np.angle(z))) * RATE / 2 / np.pi
    w = np.abs(z[1:]) ** 2
    n = RATE // 100
    k = len(d) // n
    d, w = d[:k * n].reshape(k, n), w[:k * n].reshape(k, n)
    return 1200 * np.log2(np.maximum((d * w).sum(1) / (w.sum(1) + 1e-20), 1) / f), w.sum(1)

def look(score, name, say=6):
    s = Score(score); p = s.parts[name]
    total = s.time(s.beats) + 3
    trail = play.TRAIL = []
    i = s.order.index(name)
    out = play.perform(s, p, total, 1939 * (i + 1) + sum(map(ord, name))).mean(1)
    # what is heard, as the ear weighs it: not the bow's rumble
    w = instruments.weighted(out, RATE)
    holes, bumps, tune, vib, rate, bad = [], [], [], [], [], []
    one = [n for n in p.notes if len(n.keys) == 1]
    for a, b in zip(p.notes, p.notes[1:]):
        t = s.time(b.at)
        if abs(a.at + a.long - b.at) > 1e-6 or a.breath or a.short: continue
        end = s.time(b.at + b.long)
        env = np.array([level(w, t + q, t + q + 0.03) for q in np.arange(-0.20, 0.32, 0.015)])
        before, after = level(w, t - 0.45, t - 0.15), level(w, t + 0.22, min(t + 0.6, end - 0.1))
        hole = env.min() - min(before, after); bump = env.max() - max(before, after)
        holes.append(hole); bumps.append(bump)
        if hole < -6 or bump > 3: bad.append((t, f'bar {s.beats_in(b.at)[1]} at {t:.1f} s: {hole:+.1f} dB in the join, {bump:+.1f} above both notes'))
    # the same in the middle of long notes, where nothing is joined: that much a section wavers anyway
    still = []
    for n in p.notes:
        a, b = s.time(n.at), s.time(n.at + n.long)
        if b - a < 1.9: continue
        t = (a + b) / 2
        env = np.array([level(w, t + q, t + q + 0.03) for q in np.arange(-0.20, 0.32, 0.015)])
        x, y = level(w, t - 0.45, t - 0.15), level(w, t + 0.22, t + 0.6)
        still.append((env.min() - min(x, y), env.max() - max(x, y)))
    for n in one:
        a, b = s.time(n.at) + 0.35, s.time(n.at + n.long) - 0.15
        if b - a < 0.6: continue
        c, q = pitch(out, a, b, n.keys[0])
        ok = q > q.max() * 0.02
        if ok.sum() < 40: continue
        c = c[ok]
        mean = float(np.average(np.clip(c, -80, 80)))
        tune.append(mean)
        if abs(mean) > 10: bad.append((a, f'bar {s.beats_in(n.at)[1]}: {mean:+.0f} cents'))
        v = c - np.convolve(np.pad(c, 12, 'edge'), np.ones(25) / 25, 'valid')
        f = np.abs(np.fft.rfft(v * np.hanning(len(v)), 2048)); r = np.arange(len(f)) / 2048 * 100
        band = (r > 3.5) & (r < 8)
        vib.append(float(np.sqrt(2) * v.std())); rate.append(float(r[band][np.argmax(f[band])]))
    same = 0; pairs = 0
    order = sorted([q for q in trail if q[2] == 0], key=lambda q: q[0])
    for a, b in zip(order, order[1:]):
        if a[1] == b[1]: pairs += 1; same += a[3] == b[3]
    neigh = sum(a[3] == b[3] for a, b in zip(order, order[1:]))
    h, u = np.array(holes), np.array(bumps)
    print(f'{s.title}, {name}: {len(p.notes)} notes, {len(h)} joins: deepest hole {h.min():.1f} dB (median {np.median(h):.1f}), {(h < -6).sum()} over 6; highest attack {u.max():+.1f} dB, {(u > 3).sum()} over 3')
    if still: print(f'   (in the middle of its notes: holes median {np.median([q[0] for q in still]):.1f}, deepest {min(q[0] for q in still):.1f}; bumps to {max(q[1] for q in still):+.1f})')
    print(f'   {len(tune)} long notes: mean {np.mean(tune):+.1f} cents, spread {np.std(tune):.1f}, furthest {max(tune, key=abs):+.1f}; {sum(abs(t) > 10 for t in tune)} over 10')
    print(f'   vibrato {np.percentile(vib, 10):.0f} to {np.percentile(vib, 90):.0f} cents wide (median {np.median(vib):.0f}), {np.percentile(rate, 10):.1f} to {np.percentile(rate, 90):.1f} a second')
    print(f'   recordings: {len({q[3] for q in order})} for {len(order)} strokes; the same twice running {neigh}, of it for the same note {same} of {pairs}')
    for _, t in sorted(bad)[:say]: print('     ', t)

if __name__ == '__main__':
    for n in sys.argv[2:]: look(sys.argv[1], n)
