"""The room everybody plays in: a hall of 27 by 17 by 11 metres, worked out rather than recorded, so that it is ours.

First the direct sound and the early echoes off six walls, by mirror images, each instrument from its own chair, to two
microphones 60 cm apart that look outwards; then a tail of noise that dies away sooner the higher it is."""
import numpy as np
from scipy.signal import fftconvolve, butter, sosfilt

RATE = 48000
HALL = np.array([17.0, 27.0, 11.0])
EAR = np.array([8.5, 9.0, 3.1])                    # the microphones; the players sit beyond them, at greater y
# metres from the microphones: to the right, away; and how wide the instrument is
SEATS = {'violins1': (-4.2, 4.6, 2.6), 'violins2': (-1.6, 6.0, 2.4), 'violas': (1.7, 5.8, 2.4), 'cellos': (4.2, 4.8, 2.4), 'basses': (5.2, 7.4, 1.6),
         'piano': (-1.0, 5.2, 2.0), 'solo': (0.9, 3.4, 0.6), 'solo2': (-1.4, 3.6, 0.6), 'winds': (-0.4, 8.2, 0.8), 'winds2': (1.0, 8.4, 0.8), 'horn': (-3.4, 10.0, 0.8), 'drums': (2.8, 11.2, 1.2), 'harp': (-4.8, 8.0, 1.0),
         'near': (0.0, 2.2, 1.5), 'far': (0.0, 13.0, 5.0)}
BANDS = [(0, 250, 2.15), (250, 1000, 2.05), (1000, 3000, 1.65), (3000, 7000, 1.05), (7000, 24000, 0.55)]     # seconds to -60 dB
LENGTH = 2.6


def _tap(h, at, g):
    i = int(np.floor(at)) - 7
    n = np.arange(16)
    t = n + i - at
    w = np.sinc(t) * np.cos(np.pi * np.clip(t / 8.5, -1, 1) / 2) ** 2
    if i >= 0 and i + 16 <= len(h): h[i:i + 16] += g * w


def _early(src):
    """Per number of bounces a response for each microphone: every bounce makes it duller."""
    orders = 6
    h = np.zeros((orders + 1, 2, int(RATE * 0.35)))
    look = [np.array([-0.77, 0.64, 0]), np.array([0.77, 0.64, 0])]
    for nx in range(-3, 4):
        for ny in range(-2, 3):
            for nz in range(-3, 4):
                for px in (0, 1):
                    for py in (0, 1):
                        for pz in (0, 1):
                            k = abs(nx - px) + abs(nx) + abs(ny - py) + abs(ny) + abs(nz - pz) + abs(nz)
                            if k > orders: continue
                            p = np.array([(1 - 2 * px) * src[0] + 2 * nx * HALL[0], (1 - 2 * py) * src[1] + 2 * ny * HALL[1], (1 - 2 * pz) * src[2] + 2 * nz * HALL[2]])
                            # nothing in a hall is quite plane: the later images wander
                            if k > 1: p = p + 0.35 * np.sin(np.array([12.9, 78.2, 37.7]) * (nx + 3 * ny + 7 * nz + 11 * px + 13 * py + 17 * pz)) * k ** 0.5
                            for m in range(2):
                                d = p - (EAR + np.array([-0.3 + 0.6 * m, 0, 0]))
                                r = np.linalg.norm(d)
                                a = 0.55 + 0.45 * np.dot(d / r, look[m])            # cardioids, or nearly
                                _tap(h[k, m], r / 343 * RATE, a / r * 0.74 ** k)
    return h


_tail = None
def tail():
    global _tail
    if _tail is None:
        rng = np.random.default_rng(1939)
        n = int(LENGTH * RATE)
        t = np.arange(n) / RATE
        out = np.zeros((2, n))
        common = rng.standard_normal(n)
        for c in range(2):
            white = 0.08 * common + rng.standard_normal(n)
            for lo, hi, rt in BANDS:
                if lo == 0: b = sosfilt(butter(3, hi, 'low', fs=RATE, output='sos'), white)
                elif hi >= RATE / 2: b = sosfilt(butter(3, lo, 'high', fs=RATE, output='sos'), white)
                else: b = sosfilt(butter(3, [lo, hi], 'band', fs=RATE, output='sos'), white)
                out[c] += b * 10 ** (-3 * t / rt)
        rise = np.clip((t - 0.018) / 0.075, 0, 1) ** 1.5          # it comes up while the echoes thin out
        _tail = out * rise * 0.0085
    return _tail


def answers(seat, wide=1.0, wet=1.0):
    """[left half of the instrument, right half][microphone]: what each reaches each microphone with."""
    x, y, w = SEATS[seat]
    out = []
    for side in (-1, 1):
        src = EAR + np.array([x * 1.2 + side * w * wide / 2, y, -1.7])
        h = _early(src)
        n = int(LENGTH * RATE)
        got = np.zeros((2, n))
        for k in range(h.shape[0]):
            e = h[k]
            if k:                                               # wood and plaster take a little of the top at each touch
                e = sosfilt(butter(1, max(2200, 11000 * 0.72 ** k), 'low', fs=RATE, output='sos'), e, axis=1) * (wet if k else 1)
            got[:, :e.shape[1]] += e
        got += tail() * wet if side < 0 else tail()[::-1] * wet
        # the direct sound of whoever sits near is no louder than of whoever sits far: seats are for place and air, levels for the score
        got /= np.sqrt(np.sum(h[0] ** 2) / 2) * 1.0
        out.append(got)
    return out


def play_in(x, seat, wide=1.0, wet=1.0):
    a = answers(seat, wide, wet)
    return np.stack([fftconvolve(x[:, 0], a[0][m]) + fftconvolve(x[:, 1], a[1][m]) for m in range(2)], 1) * 0.7


if __name__ == '__main__':
    for s in SEATS:
        a = answers(s)
        e = a[0] ** 2
        d = int(0.080 * RATE)
        first = int(np.argmax(np.abs(a[0]).sum(0) > 0.1))
        c80 = 10 * np.log10(e[:, :first + d].sum() / e[:, first + d:].sum())
        print(f'{s:9s} direct at {first / 48:.0f} ms, clarity C80 {c80:+.1f} dB, left/right {10 * np.log10((a[0][0] ** 2 + a[1][0] ** 2).sum() / (a[0][1] ** 2 + a[1][1] ** 2).sum()):+.1f} dB')
