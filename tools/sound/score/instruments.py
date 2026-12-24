"""The instruments: recordings under CC0 (docs/sound.md says which and where from), measured once and kept in a cache.

Of every recording: its true pitch, where the tone begins, how long it holds, how loud it is. Nothing is trusted that a file's
name says except the name of the note: octaves are counted differently by everybody."""
import glob, os, pickle, re
import numpy as np, soundfile as sf
from scipy.signal import butter, hilbert, sosfilt, sosfiltfilt

SAMPLES = os.environ.get('WW2_SAMPLES', '/home/bryan/ww2-scratch/sound/samples')
S = 'VSCO-2-CE/Strings/'
W = 'VSCO-2-CE/Woodwinds/'
# name: (files, layer names from soft to loud, how: 'bow' held, 'struck' rings by itself)
KIT = {
    'violins':   (S + 'Violin Section/susVib/*.wav', ['v1', 'v2'], 'bow'),
    'violas':    (S + 'Viola Section/susvib/*.wav', ['v1', 'v2'], 'bow'),
    'cellos':    (S + 'Cello Section/susvib/*.wav', ['v1', 'v3'], 'bow'),
    'bass':      (S + 'Solo Contrabass/SusVib/*.wav', ['v1', 'v3'], 'bow'),
    'bass_nv':   (S + 'Solo Contrabass/SusNV/*.wav', ['v1', 'v3'], 'bow'),
    'violin':    (S + 'Solo Violin/Arco Vib/*.wav', ['p', 'f'], 'bow'),
    'violins_trem': (S + 'Violin Section/Trem/*.wav', None, 'bow'),
    'violas_trem':  (S + 'Viola Section/trem/*.wav', None, 'bow'),
    'cellos_trem':  (S + 'Cello Section/trem/*.wav', None, 'bow'),
    'bass_trem':    (S + 'Solo Contrabass/Trem/*.wav', None, 'bow'),
    'violins_pizz': (S + 'Violin Section/Pizz/*.wav', None, 'struck'),
    'violas_pizz':  (S + 'Viola Section/pizz/*.wav', None, 'struck'),
    'cellos_pizz':  (S + 'Cello Section/pizzT/*.wav', None, 'struck'),
    'bass_pizz':    (S + 'Solo Contrabass/Pizz/*.wav', None, 'struck'),
    'harp':      (S + 'Harp/*.wav', None, 'struck'),
    'cello':     ('karoryfer-bigcat.cello/Samples/sus/*.wav', ['p', 'mp', 'mf', 'f'], 'bow'),
    'clarinet':  (W + 'Clarinet/susLong/*.wav', ['v1', 'v2', 'v3'], 'bow'),
    'flute':     (W + 'Flute/susvib/*.wav', None, 'bow'),
    'oboe':      (W + 'Oboe/Vib/*.wav', ['v1', 'v3'], 'bow'),
    'bassoon':   (W + 'Bassoon/vib/*.wav', None, 'bow'),
    'horn':      ('VSCO-2-CE/Brass/F Horn/sus/*.wav', ['v1', 'v2', 'v3'], 'bow'),
    'piano':     ('VCSL/Chordophones/Zithers/Grand Piano, Steinway B/Sus/*.wav', ['vl2', 'vl3', 'vl4'], 'struck'),
    'piano_off': ('VCSL/Chordophones/Zithers/Grand Piano, Steinway B/Rel/*.wav', None, 'struck'),
}
NOTE = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def weighted(x, rate):
    """As the ear weighs it, near enough to BS.1770: less below 100 Hz, a little more above 1.5 kHz."""
    y = sosfilt(butter(2, 60, 'high', fs=rate, output='sos'), x, axis=0)
    hi = sosfilt(butter(1, 1500, 'high', fs=rate, output='sos'), y, axis=0)
    return y + 0.58 * hi


def chroma(name):
    m = [m for m in re.finditer(r'(?:^|_)([A-Ga-g])(#|b)?(-?\d)(?=_|\.|$)', name)]
    if not m: return None
    m = m[0] if len(m) == 1 else m[-1] if name.lower().startswith(('susvib',)) else m[0]
    c = NOTE[m[1].upper()] + {'#': 1, 'b': -1, None: 0}[m[2]]
    return c % 12, int(m[3])


def pitch(x, rate, c, lo=24, hi=108):
    """Fundamental in MIDI numbers, with cents: the pitch of that name whose harmonics explain the sound best."""
    n = min(len(x), int(rate * 3))
    a = max(0, len(x) // 3 - n // 2)
    seg = x[a:a + n] * np.hanning(len(x[a:a + n]))
    N = 1 << 19
    spec = np.abs(np.fft.rfft(seg, N))
    f = np.arange(len(spec)) * rate / N
    best = []
    for m in range(lo, hi + 1):
        if m % 12 != c: continue
        f0 = 440 * 2 ** ((m - 69) / 12)
        dev = np.arange(-70, 71, 2)
        score = np.zeros(len(dev))
        for h in range(1, 9):
            g = f0 * 2 ** (dev / 1200) * h
            if g[-1] > rate / 2.2: break
            score += np.interp(g, f, spec) * 0.84 ** (h - 1)
        # what lies halfway between the harmonics speaks for the octave below
        half = sum(np.interp(f0 * (h - 0.5), f, spec) for h in range(1, 6))
        k = int(np.argmax(score))
        best.append((score[k] - 0.8 * half, m, dev[k]))
    return best


def measure(files, how):
    out = []
    for fn in sorted(files):
        name = os.path.basename(fn)
        c = chroma(name)
        if not c: continue
        x, rate = sf.read(fn, dtype='float32', always_2d=True)
        if x.shape[1] == 1: x = np.repeat(x, 2, 1)
        mono = x.mean(1)
        # rumble below the instrument is of the room and the street
        hop = rate // 100
        w = weighted(mono, rate)
        env = np.sqrt(np.convolve(w * w, np.ones(hop * 3) / (hop * 3), 'same')[::hop] + 1e-12)
        top = env.max()
        first = int(np.argmax(env > top * (0.03 if how == 'bow' else 0.05)))
        if how == 'bow':
            mid = np.median(env[env > top * 0.2])
            full = int(np.argmax(env > mid * 0.7))
            held = np.nonzero(env > mid * 0.5)[0][-1]
            level = float(np.sqrt(np.mean(env[full:held] ** 2)))
        else:
            full, held = int(np.argmax(env)), len(env) - 1
            level = float(np.sqrt(np.mean(env[full:full + 40] ** 2)))
        out.append(dict(file=fn, name=name, rate=rate, begin=max(0, first * hop - hop), full=full * hop, end=int(held * hop), level=level,
                        chroma=c, guess=pitch(mono[full * hop:held * hop], rate, c[0]), floor=float(np.percentile(env, 2))))
    # one counting of octaves for the whole set
    votes = {}
    for s in out:
        for score, m, dev in s['guess']:
            o = m // 12 - s['chroma'][1]
            votes[o] = votes.get(o, 0) + score / max(g[0] for g in s['guess'])
    o = max(votes, key=votes.get)
    for s in out:
        m, dev = next(((m, d) for _, m, d in s['guess'] if m // 12 - s['chroma'][1] == o), (None, 0))
        s['midi'], s['cents'] = m, float(dev)
        del s['guess']
    return [s for s in out if s['midi'] is not None]


def refine(s):
    """The slow part of what a player does by himself in a recording: how its pitch wanders and its level swells, ten times a second from
    `full` to `end`. Both are taken out again, vibrato and bow stay in: what swells and when is the score's affair."""
    x, rate = sf.read(s['file'], dtype='float32', always_2d=True)
    x = x.mean(1)[s['full']:s['end']].astype(float)
    n = rate // 10
    k = len(x) // n
    if k < 6: return dict(wander=np.full(max(k, 1), s['cents']), swell=np.zeros(max(k, 1)))
    f0 = 440 * 2 ** ((s['midi'] - 69 + s['cents'] / 100) / 12)
    top, c, w = -1, None, None
    for h in (1, 2, 3):
        f = f0 * h
        y = sosfiltfilt(butter(3, [f * 0.955, f * 1.047], 'band', fs=rate, output='sos'), x)
        if (y ** 2).mean() / h <= top: continue
        top = (y ** 2).mean() / h
        z = hilbert(y)
        d, q = np.diff(np.unwrap(np.angle(z)), append=0) * rate / 2 / np.pi, np.abs(z) ** 2
        d, q = d[:k * n].reshape(k, n), q[:k * n].reshape(k, n)
        c, w = s['cents'] + 1200 * np.log2(np.clip((d * q).sum(1) / (q.sum(1) + 1e-20), f * 0.96, f * 1.04) / f), q.sum(1)
    slow = np.hanning(9); slow /= slow.sum()
    fold = lambda v: np.convolve(np.pad(v, 4, 'reflect'), slow, 'valid')
    c = fold(c * w) / (fold(w) + 1e-20)
    e = 10 * np.log10(np.maximum(fold((weighted(x, rate)[:k * n].reshape(k, n) ** 2).mean(1)), 1e-12)) - 20 * np.log10(s['level'])
    return dict(wander=np.clip(c, s['cents'] - 30, s['cents'] + 30), swell=np.clip(e, -9, 9))


def load(name):
    """Measured recordings of an instrument: a list of layers, each {midi: [recording, ...]}, without the sound itself."""
    where, layers, how = KIT[name]
    cache = os.path.join(SAMPLES, '.' + name + '.measured')
    if os.path.exists(cache): got = pickle.load(open(cache, 'rb'))
    else:
        got = measure(glob.glob(os.path.join(glob.escape(SAMPLES), where)), how)
        pickle.dump(got, open(cache, 'wb'))
    if how == 'bow' and got and 'wander' not in got[0]:
        for s in got: s.update(refine(s))
        pickle.dump(got, open(cache, 'wb'))
    out = [{} for _ in layers or [0]]
    for s in got:
        k = 0
        if layers:
            parts = re.split(r'[_.]', s['name'])
            hit = [i for i, l in enumerate(layers) if l in parts]
            if not hit: continue
            k = hit[0]
        out[k].setdefault(s['midi'], []).append(s)
    return [l for l in out if l], how


def quiet(x, s, floor=0.22):
    """The air of the studio, taken down by 13 dB: a dozen soft notes at once would else add up to a waterfall. What the air is
    is learnt before the tone begins and after it ends."""
    n, hop = 2048, 512
    before, after = x[:max(0, s['begin'] - 1000)], x[s['end'] + s['rate'] // 2:]
    parts = [p for p in (before, after) if len(p) > n * 3]
    if not parts: return x
    win = np.hanning(n + 1)[:-1]
    def frames(y): return np.lib.stride_tricks.sliding_window_view(y, n)[::hop] * win
    out = np.empty_like(x)
    for c in range(2):
        air = np.min([np.sqrt(np.mean(np.abs(np.fft.rfft(frames(p[:, c]))) ** 2, 0)) for p in parts], 0)
        air = np.convolve(np.pad(air, 4, 'edge'), np.ones(9) / 9, 'valid')
        y = np.pad(x[:, c], (n, n + hop))
        f = np.fft.rfft(frames(y))
        mag = np.abs(f)
        power = mag ** 2
        for k in range(1, len(power)): power[k] = 0.55 * power[k - 1] + 0.45 * power[k]         # no twittering
        power = np.maximum(power, 0.5 * mag ** 2)
        g = np.clip(1 - 2.2 * air ** 2 / (power + 1e-20), floor ** 2, 1) ** 0.5
        z = np.fft.irfft(f * g, n) * win
        y2 = np.zeros(len(y))
        for k in range(len(z)): y2[k * hop:k * hop + n] += z[k]
        out[:, c] = y2[n:n + len(x)] / 1.5
    return out


_sound = {}
def sound(s):
    if s['file'] not in _sound:
        x, _ = sf.read(s['file'], dtype='float32', always_2d=True)
        if x.shape[1] == 1: x = np.repeat(x, 2, 1)
        x = quiet(x, s)
        lowest = 440 * 2 ** ((s['midi'] - 69) / 12)
        x = sosfiltfilt(butter(4, max(18, lowest * 0.78), 'high', fs=s['rate'], output='sos'), x, axis=0).astype('float32')
        _sound[s['file']] = x
    return _sound[s['file']]


if __name__ == '__main__':
    import sys
    for n in sys.argv[1:] or KIT:
        layers, how = load(n)
        print(f'{n}: {how}, {len(layers)} layers')
        for l in layers:
            print('   ', ' '.join(f"{m}{'' if len(v) == 1 else 'x%d' % len(v)}({v[0]['cents']:+.0f}c {20 * np.log10(v[0]['level']):.0f}dB {(v[0]['end'] - v[0]['full']) / v[0]['rate']:.1f}s a{(v[0]['full'] - v[0]['begin']) / v[0]['rate'] * 1000:.0f} n{20 * np.log10(v[0]['floor'] / v[0]['level']):.0f})" for m, v in sorted(l.items())))
