"""Plays a score with the instruments of instruments.py in the room of room.py: play.py SCORE [OUT.wav] [--stems DIR] [--bars A-B]

The language of the scores is in docs/sound.md. What a player adds is added here: nobody comes in quite together, a phrase
breathes, a long note swells and falls, two bows change at different times, no pitch is dead true, a pianist's hands are not one."""
import os, re, sys, math
import numpy as np, soundfile as sf
from numba import njit, prange
from scipy.signal import butter, sosfilt, lfilter
import instruments, room

RATE = 48000
DYN = {'ppp': 0.12, 'pp': 0.24, 'p': 0.37, 'mp': 0.49, 'mf': 0.61, 'f': 0.77, 'ff': 0.93}
STEP = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def db(x): return 10 ** (x / 20)
def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


# ---- Reading a sound at any speed -----------------------------------------------------------------------------------
_T = 16
_P = 512
def _kernel():
    k = np.arange(_T)[None, :] - (_T // 2 - 1) - np.arange(_P + 1)[:, None] / _P
    w = np.sinc(k * 0.96) * 0.96 * np.kaiser(2 * 4096 + 1, 7.5)[np.clip(((k / (_T / 2)) * 4096 + 4096).astype(int), 0, 8192)]
    return (w / w.sum(1, keepdims=True)).astype(np.float32)
KERNEL = _kernel()

@njit(cache=True, fastmath=True)
def read(x, at, rate, gain, out, begin, K):
    """out[begin+i] += gain[i] * x(at), at += rate[i]"""
    n = x.shape[0]
    for i in range(len(rate)):
        j = int(at)
        f = K[int((at - j) * 512 + 0.5)]
        j -= 7
        if j >= 0 and j + 16 <= n and begin + i >= 0 and begin + i < out.shape[0]:
            l = 0.0; r = 0.0
            for k in range(16):
                l += x[j + k, 0] * f[k]; r += x[j + k, 1] * f[k]
            out[begin + i, 0] += l * gain[i]; out[begin + i, 1] += r * gain[i]
        at += rate[i]
    return at


# ---- The score ------------------------------------------------------------------------------------------------------
def midi(s):
    m = re.fullmatch(r'([A-G])(#|b)?(\d)', s)
    if not m: raise SystemExit(f'no such note: {s}')
    return 12 * (int(m[3]) + 1) + STEP[m[1]] + {'#': 1, 'b': -1, None: 0}[m[2]]


class Note:
    __slots__ = ('at', 'long', 'keys', 'breath', 'slide', 'short', 'accent', 'spread')
    def __init__(s, at, long, keys): s.at, s.long, s.keys, s.breath, s.slide, s.short, s.accent, s.spread = at, long, keys, False, False, False, 0.0, None


class Part:
    def __init__(s, name): s.name, s.notes, s.dyn, s.pedal, s.held, s.set, s.end = name, [], [], [], [], {}, 0.0


class Score:
    def __init__(s, path):
        s.title, s.tempo, s.metre, s.parts, s.order, s.head = '', [], [(1, 4.0)], {}, [], {}
        s.breaths = []
        text = [l.split('#!')[0].rstrip() for l in open(path)]
        for no, line in enumerate(text, 1):
            if not line.strip() or line.lstrip().startswith(';'): continue
            word, _, rest = line.strip().partition(' ')
            if word == 'title': s.title = rest
            elif word == 'tempo': s.tempo += [(float(a), float(b.rstrip('=')), b.endswith('=')) for a, b in (t.split(':') for t in rest.split())]
            elif word == 'metre': s.metre = [(int(a), float(b)) for a, b in (t.split(':') for t in rest.split())]
            elif word == 'breath': s.breaths += [tuple(map(float, t.split(':'))) for t in rest.split()]
            elif word in ('level', 'ends', 'wet', 'room'): s.head[word] = float(rest)
            elif word == 'part':
                f = rest.split()
                p = s.parts[f[0]] = Part(f[0])
                p.set = dict(t.split('=') for t in f[1:])
                s.order.append(f[0])
            elif word in s.parts:
                try: s.read(s.parts[word], rest)
                except Exception as e: raise SystemExit(f'{path}:{no}: {e}')
            else: raise SystemExit(f'{path}:{no}: what is "{word}"?')
        s.beats = max(p.end for p in s.parts.values())
        s.clock()

    def bar(s, n):                                       # the beat at which bar n (may be 3.5) begins
        beat, i = 0.0, 0
        whole, part = int(n), n - int(n)
        for i, (b, m) in enumerate(s.metre):
            nxt = s.metre[i + 1][0] if i + 1 < len(s.metre) else 10 ** 9
            if whole < nxt: return beat + (whole - b) * m + part * m
            beat += (nxt - b) * m
    def beats_in(s, beat):
        at = 0.0
        for i, (b, m) in enumerate(s.metre):
            nxt = s.metre[i + 1][0] if i + 1 < len(s.metre) else 10 ** 9
            if beat < at + (nxt - b) * m - 1e-6: return m, b + int((beat - at + 1e-6) / m)
            at += (nxt - b) * m

    def read(s, p, rest):
        m = re.match(r'@([\d.]+)\s*', rest)
        if m:
            p.end = s.bar(float(m[1])); rest = rest[m.end():]
        while (r := re.search(r'\{([^{}]*)\}x(\d+)', rest)): rest = rest[:r.start()] + ' '.join([r[1]] * int(r[2])) + rest[r.end():]
        long, begun = 1.0, p.end
        for t in rest.replace('|', ' | ').split():
            if t == '|':
                n, b = s.beats_in(begun)
                if abs(p.end - begun - n) > 1e-4: raise ValueError(f'{p.name}, bar {b}: {p.end - begun:g} beats, not {n:g}')
                begun = p.end
            elif t in DYN: p.dyn.append((p.end, DYN[t], '='))
            elif t in '<>': p.dyn.append((p.end, None, t))
            elif t == '*': p.pedal.append(p.end)
            elif t == '=': p.held.append(p.end)
            else:
                m = re.fullmatch(r"([A-Gr_][A-G#b\d+]*)(?::([\d.]+(?:/\d+)?))?([\"'.~^!]*)", t)
                if not m: raise ValueError(f'cannot read "{t}"')
                if m[2]: long = float(m[2].split('/')[0]) / (float(m[2].split('/')[1]) if '/' in m[2] else 1)
                if m[1] == '_': p.notes[-1].long += long; n = p.notes[-1]
                elif m[1] != 'r': n = Note(p.end, long, [midi(k) for k in m[1].split('+')]); p.notes.append(n)
                if m[1] != 'r':
                    n.breath |= "'" in m[3]; n.slide |= '~' in m[3]; n.short |= '.' in m[3]; n.accent += 0.10 * m[3].count('^')
                    if '!' in m[3]: n.spread = 0.0
                    if '"' in m[3]: n.spread = 0.09
                p.end += long

    # Beats into seconds: the written tempo, the breaths, and a hand that is not a clock.
    def clock(s):
        g = 48
        n = int(s.beats * g) + 8 * g
        beat = np.arange(n) / g
        t = [(s.bar(b), v, e) for b, v, e in s.tempo]
        bpm = np.interp(beat, [a[0] for a in t], [a[1] for a in t])
        for i, a in enumerate(t):                        # "=" : from here at once
            if a[2] and i: bpm[(beat < a[0]) & (beat >= t[i - 1][0])] = t[i - 1][1]
        rng = np.random.default_rng(len(s.title) * 7919 + int(s.beats))
        wander = np.convolve(rng.standard_normal(n), np.hanning(g * 6) / np.sqrt((np.hanning(g * 6) ** 2).sum()), 'same')
        bpm = bpm * (1 + 0.016 * wander)
        step = 60 / bpm / g
        for bar, sec in s.breaths:                       # a breath: the beat before it broadens, then a moment
            b = s.bar(bar)
            w = np.exp(-0.5 * ((beat - b + 0.35) / 0.42) ** 2)
            step += w / w.sum() * sec
        s._t = np.concatenate([[0], np.cumsum(step)])[:n] + 0.3        # a moment before the first note
        s._b = beat
    def time(s, beat): return float(np.interp(beat, s._b, s._t))

    def loud(s, p):                                      # the dynamics of a part over beats, 0..1
        pts = [(0.0, 0.4)]
        ramp = False
        for at, v, k in p.dyn:
            if k in '<>': pts.append((at, pts[-1][1])); ramp = True
            else:
                if not ramp: pts.append((max(pts[-1][0], at - 0.12), pts[-1][1]))
                pts.append((at, v)); ramp = False
        b, v = np.array([q[0] for q in pts]), np.array([q[1] for q in pts])
        return lambda x: np.interp(x, b, v)


# ---- The players ----------------------------------------------------------------------------------------------------
def gain_of(d): return db(24 * (d - 1))


TRAIL = None                                             # joins.py: every stroke: when, note, desk, recording

class Bow:
    """A desk, a section or a wind player: every note is held, joined to the next, and shaped."""
    def __init__(s, kit, rng, desks, solo=False, tremolo=False, vibrato=0.0, soft=None):
        s.layers, _ = instruments.load(kit)
        s.kit, s.rng, s.desks, s.solo, s.vibrato = kit, rng, desks, solo, vibrato
        s.last, s.mine, s.before = [], {}, {}
        s.slur = False
        s.soft = soft

    def pick(s, layer, m, desk):
        have = s.layers[layer]
        # another recording than for the stroke before, as long as one lies within a third
        near = sorted(have, key=lambda k: abs(k - m) + (3.4 if (k, layer) == s.mine.get((layer, desk)) and len(have[k]) < 2 else 0) + (0.9 if (k, layer) in s.last[-2:] else 0) + (0.0 if desk == 0 else 1.3 * (abs(k - m) < 0.5)))
        k = near[0]
        s.last.append((k, layer))
        s.mine[layer, desk] = (k, layer)
        r = [q for q in have[k] if q['name'] != s.before.get((layer, desk))] or have[k]
        r = r[s.rng.integers(len(r))]
        s.before[layer, desk] = r['name']
        return r

    def note(s, out, t0, t1, m, loud, attack, release, before=None, accent=0.0, breath=False, pan=0.0):
        n = int((t1 + release - t0) * RATE)
        if n < 100: return
        t = np.arange(n) / RATE
        long = t1 - t0
        d = loud(t0 + np.minimum(t, long))
        # messa di voce: a held note is never level
        swell = 0.045 * min(1.0, long / 2.2) * (np.sin(np.pi * np.clip(t / max(long, 0.1), 0, 1)) - 0.55)
        d = np.clip(d + swell * (0.6 + 0.8 * s.rng.random()) + accent * np.exp(-t / 0.25), 0.02, 1)
        env = np.sin(np.pi / 2 * np.clip(t / attack, 0, 1)) ** 1.5 * np.cos(np.pi / 2 * np.clip((t - long) / release, 0, 1)) ** 1.5
        for desk in range(s.desks):
            late = 0 if desk == 0 else s.rng.uniform(0.006, 0.028)
            cents = s.rng.normal(0, 2.2 if s.solo else 3.0)
            drift = np.cumsum(s.rng.standard_normal(n // 4800 + 2)) * 0.55
            drift = np.interp(np.arange(n), np.arange(len(drift)) * 4800, drift - drift.mean())
            c = cents + np.clip(drift, -5, 5)
            if before is not None and abs(before - m) <= 9:      # the hand travels
                c = c + (before - m) * (30 if s.solo else 16) * np.exp(-t / (0.040 if s.solo else 0.03))
            if s.vibrato:
                f = s.rng.normal(5.3, 0.22) + 0.35 * np.interp(t, np.arange(int(t[-1]) + 3), s.rng.standard_normal(int(t[-1]) + 3))
                deep = s.vibrato * s.rng.uniform(0.62, 1.2) * smooth(s.rng.uniform(0.05, 0.4), s.rng.uniform(0.7, 1.5), t) * (0.55 + 0.6 * d)
                ph = 2 * np.pi * np.cumsum(f) / RATE + s.rng.random() * 6
                c = c + deep * np.sin(ph)
                wob = 1 + 0.06 * smooth(0.2, 0.9, t) * np.sin(ph + 0.8)
            else: wob = 1.0
            weights = [1.0] if len(s.layers) == 1 else None
            if s.solo:                                    # one player: one recording, and the bow's weight in its brightness
                mean = float(np.average(d, weights=env + 1e-3))
                pick = min(len(s.layers) - 1, int(np.interp(mean, [0.3, 0.85], [0, len(s.layers) - 0.01]) if len(s.layers) > 1 else 0))
                tone = np.zeros((n, 2), np.float32)
                s.lay(tone, 0.0, m, c, env * gain_of(d) * wob, pick, desk, attack, pan)
                dull = sosfilt(butter(1, 900 * 2 ** ((m - 60) / 24), 'low', fs=RATE, output='sos'), tone, axis=0)
                tone = dull + (tone - dull) * db(np.clip((d - mean) * 26 - (0.55 - mean) * 9, -14, 5))[:, None]
                a = int((t0 + late) * RATE)
                if a >= 0: out[a:a + n] += tone[:max(0, len(out) - a)]
                continue
            if weights is None:
                k = smooth(0.32, 0.84, d + 0.04 * desk)
                if len(s.layers) == 2: weights = [np.cos(k * np.pi / 2), np.sin(k * np.pi / 2)]
                else: a, b = smooth(0.25, 0.6, d), smooth(0.6, 0.95, d); weights = [np.cos(a * np.pi / 2), np.sin(a * np.pi / 2) * np.cos(b * np.pi / 2), np.sin(b * np.pi / 2)]
            g = env * gain_of(d) * wob * (1.0 if desk == 0 else db(-7)) / math.sqrt(1 + (s.desks - 1) * 0.2)
            for l, w in enumerate(weights):
                w = np.broadcast_to(np.asarray(w, float), (n,))
                if w.max() < 0.03: continue
                s.lay(out, t0 + late, m, c, g * w, l, desk, attack, pan)

    # One recording after another until the note is over; where they meet the bow turns.
    def lay(s, out, t0, m, cents, g, layer, desk, attack, pan):
        n, i, first = len(g), 0, True
        while i < n - 200:
            r = s.pick(layer, m, desk)
            if TRAIL is not None: TRAIL.append((t0 + i / RATE, m, desk, r['name']))
            x = instruments.sound(r)
            speed = 2 ** ((m - r['midi'] + (cents[i:] - r['cents']) / 100) / 12) * r['rate'] / RATE
            # a section slurs into the middle of a tone; one player's finger and bow are heard at each note
            fresh = first and attack < 0.2 and (s.solo or not s.slur)
            lead = min(r['full'] - r['begin'], int(0.10 * r['rate'])) if fresh else 0
            at = r['full'] - lead + (0 if fresh else int(s.rng.uniform(0.25 if s.slur and first else 0.0, 0.8) * r['rate']))
            have = int((r['end'] - at) / speed.mean()) - 2000
            turn = int(0.22 * RATE)
            m2 = n - i
            if have < m2:                                 # it will not reach: change bow somewhere before
                m2 = max(int(have * s.rng.uniform(0.80, 0.98)), turn * 3)
            gg = g[i:i + m2].copy()
            if not first: gg[:turn] *= np.sin(np.linspace(0, np.pi / 2, turn))
            if i + m2 < n: gg[-turn:] *= np.cos(np.linspace(0, np.pi / 2, turn))
            # the recording's own wandering and swelling taken out
            tenth = (at - r['full'] + np.cumsum(speed[:m2])) / (r['rate'] / 10) - 0.5
            grid = np.arange(len(r['wander']))
            speed = speed[:m2] * 2 ** ((r['cents'] - np.interp(tenth, grid, r['wander'])) / 1200)
            gg *= 0.1 / r['level'] * db(-0.9 * np.interp(tenth, grid, r['swell']))
            read(x, float(at), speed[:m2], gg, out, int(t0 * RATE) + i, KERNEL)
            i += m2 if i + m2 >= n else m2 - turn
            first = False


class Struck:
    """Piano, harp, a plucked string: it speaks and dies away; the pedal, or the hand, ends it."""
    def __init__(s, kit, rng, tame=0.0):
        s.layers, _ = instruments.load(kit)
        s.kit, s.rng, s.tame, s.last = kit, rng, tame, None

    def note(s, out, t0, t1, m, d, damp):
        k = 0
        if len(s.layers) == 3: k = 0 if d < 0.52 else 1 if d < 0.74 else 2
        have = s.layers[k]
        near = sorted(have, key=lambda q: abs(q - m) + (0.8 if q == s.last else 0) + s.rng.random() * 0.2)
        q = near[0]
        s.last = q
        rs = have[q]
        r = rs[s.rng.integers(len(rs))]
        x = instruments.sound(r)
        speed = 2 ** ((m - q + (s.rng.normal(0, 0.5) - r['cents'] * 0.8) / 100) / 12) * r['rate'] / RATE
        n = int(min(t1 - t0 + damp * 7, (len(x) - r['begin']) / speed / RATE - 0.05) * RATE)
        if n < 200: return
        t = np.arange(n) / RATE
        g = gain_of(d) * 0.1 / r['level'] * np.exp(-np.clip(t - (t1 - t0), 0, None) / damp)
        g *= np.clip(t / 0.002, 0, 1)
        tone = np.zeros((n, 2), np.float32)
        begin = r['begin']
        read(x, float(begin), np.full(n, speed), g, tone, 0, KERNEL)
        if s.kit == 'piano':                              # what the softest recording is still too bright for: felt, and less of it
            fc = 420 * 2 ** (np.clip(d, 0.1, 0.95) * 6.1) * 2 ** ((m - 60) / 30)
            if fc < 15000:
                sos = butter(1, min(fc, 20000), 'low', fs=RATE, output='sos')
                dull = sosfilt(sos, tone, axis=0)
                tone = dull + (tone - dull) * 0.22
        a = int(t0 * RATE)
        if a < 0: return
        out[a:a + n] += tone[:max(0, len(out) - a)]


KINDS = {'violins': dict(desks=3), 'violas': dict(desks=2), 'cellos': dict(desks=2), 'bass': dict(desks=2), 'bass_nv': dict(desks=2), 'violins_trem': dict(desks=2), 'violas_trem': dict(desks=2), 'cellos_trem': dict(desks=2), 'bass_trem': dict(desks=1),
         'violin': dict(desks=1, solo=True), 'cello': dict(desks=1, solo=True, vibrato=24.0), 'clarinet': dict(desks=1, solo=True), 'flute': dict(desks=1, solo=True), 'oboe': dict(desks=1, solo=True), 'bassoon': dict(desks=1, solo=True), 'horn': dict(desks=1, solo=True)}


def phrases(s, p, much):
    """What no score says: a phrase grows towards its highest or longest note and falls away from it, and high is a little louder than low."""
    groups, now = [], []
    for i, n in enumerate(p.notes):
        if now and (now[-1].breath or n.at - now[-1].at - now[-1].long > 0.2 or n.at + n.long - now[0].at > 14): groups.append(now); now = []
        now.append(n)
    if now: groups.append(now)
    b, v = [0.0], [0.0]
    for g in groups:
        a, e = g[0].at, g[-1].at + g[-1].long
        mean = sum(max(n.keys) for n in g) / len(g)
        weight = lambda n: max(n.keys) - mean + 1.2 * min(n.long, 3) - 6 * abs((n.at + n.long / 2 - a) / max(e - a, 1) - 0.55)
        top = max(g, key=weight)
        peak = min(max(top.at + top.long * 0.45, a + 0.3 * (e - a)), a + 0.75 * (e - a))
        for x in np.linspace(a, e, max(3, int((e - a) * 2))):
            arc = np.sin(np.pi / 2 * (x - a) / max(peak - a, 0.1)) if x < peak else np.cos(np.pi / 2 * (x - peak) / max(e - peak, 0.1))
            n = next((q for q in g if q.at <= x < q.at + q.long), g[-1])
            b.append(x - 1e-3 if x == e else x); v.append(much * (arc * 1.7 - 1) + np.clip((max(n.keys) - mean) * 0.010, -0.05, 0.05))
        b.append(e); v.append(0.0)
    b, v = np.array(b), np.array(v)
    v = np.convolve(np.pad(v, 1, 'edge'), [0.25, 0.5, 0.25], 'valid')
    return lambda x: np.interp(x, b, v)


def drums(out, s, p, kit, rng, loud):
    """bassdrum, timpani: notes are single files. bass drum: C2 struck, D2 rolled as long as it says. Timpani: true pitches."""
    raise SystemExit('drums: not yet')


def perform(s, p, total, seed):
    kit = p.set['by']
    rng = np.random.default_rng(seed)
    out = np.zeros((int(total * RATE), 2), np.float32)
    level = s.loud(p)
    # in seconds, for the bows
    grid = np.arange(0, s.beats + 0.25, 0.25)
    secs = np.array([s.time(b) for b in grid])
    vals = level(grid + 1e-6)
    fine = np.linspace(0, s.beats, int(s.beats * 24) + 1)
    fs, fv = np.array([s.time(b) for b in fine]), level(fine)
    loud = lambda t: np.interp(t, fs, fv)
    if instruments.KIT[kit][2] == 'bow':
        k = dict(KINDS.get(kit, {}))
        if 'desks' in p.set: k['desks'] = int(p.set['desks'])
        if 'vibrato' in p.set: k['vibrato'] = float(p.set['vibrato'])
        player = Bow(kit, rng, **k)
        ahead = float(p.set.get('ahead', 0.05 if not k.get('solo') else 0.03))
        slow = float(p.set.get('attack', 0.24))
        arch = phrases(s, p, float(p.set.get('arch', 0.15 if KINDS.get(kit, {}).get('solo') else 0.14)))
        loud = lambda t: np.interp(t, fs, np.clip(fv + arch(fine), 0.02, 1))
        for i, n in enumerate(p.notes):
            prev = p.notes[i - 1] if i else None
            nxt = p.notes[i + 1] if i + 1 < len(p.notes) else None
            joined = prev is not None and abs(prev.at + prev.long - n.at) < 1e-6 and not prev.breath and not prev.short
            follows = nxt is not None and abs(n.at + n.long - nxt.at) < 1e-6 and not n.breath and not n.short
            jitter = float(np.clip(rng.normal(0, 0.014), -0.03, 0.03))
            t0, t1 = s.time(n.at) + jitter - ahead, s.time(n.at + n.long)
            if n.breath: t1 -= min(0.22, 0.18 * (t1 - t0))
            if n.short: t1 = t0 + 0.55 * (t1 - t0)
            entry = slow * (1.5 - level(n.at)) * (0.7 if k.get('solo') else 1)
            attack = max(0.09, min(entry, (t1 - t0) * 0.5)) if not joined else min(0.15, (t1 - t0) * 0.4)
            release = 0.14 if follows else 0.42 if not n.short else 0.2
            # the same note again is a new bow, and not two of them at once: they would add up
            if follows and set(n.keys) & set(nxt.keys): t1, release = t1 - 0.045, 0.10
            if joined and set(n.keys) & set(prev.keys): attack = 0.10
            player.slur = joined
            if nxt is None and not n.short and t1 - t0 > 2:       # a part's last tone goes to nothing, it is not switched off
                release = min(5.0, 0.7 * (t1 - t0))
                t1 -= 0.75 * release
            for j, key in enumerate(n.keys):
                before = None
                if joined and len(prev.keys) > j: before = prev.keys[j]
                player.note(out, t0, t1, key, loud, attack, release, before if (before is not None and before != key) else None, n.accent, n.breath)
    else:
        player = Struck(kit, rng)
        lifts = sorted(set(p.pedal))
        if 'pedal' in p.set and p.set['pedal'] == 'bar': lifts = sorted(set(lifts) | {s.bar(b) for b in range(1, 2000) if s.bar(b) < s.beats} - set(p.held))
        for n in p.notes:
            t0 = s.time(n.at) + float(rng.normal(0, 0.006))
            end = n.at + n.long
            if lifts:                                     # held by the pedal until it is next changed
                later = [b for b in lifts if b >= end - 1e-6]
                end = later[0] + 0.04 if later else s.beats + 40
            keys = sorted(n.keys)
            wide = n.spread if n.spread is not None else 0.012
            top = keys[-1]
            for j, key in enumerate(keys):
                d = float(level(n.at)) + n.accent + rng.normal(0, 0.018)
                if len(keys) > 1 and key != top: d -= 0.045   # the melody finger leans
                damp = 0.10 + 0.16 * float(smooth(60, 30, key) if key < 60 else 0)
                t1 = s.time(end) if end < s.beats + 8 else total
                player.note(out, max(0.0, t0 + wide * j + (abs(rng.normal(0, 0.004)) if len(keys) > 1 else 0)), t1, key, min(0.98, max(0.05, d)), damp)
    return out


def finish(x, level, peak=-2.5, s_hand=0.30):
    import pyloudnorm
    # below 28 Hz there is nothing but the street outside the studio
    x = sosfilt(butter(2, 28, 'high', fs=RATE, output='sos'), x, axis=0)
    # the hall takes a little more of the top than halls do
    x = x + 0.65 * sosfilt(butter(1, 5500, 'high', fs=RATE, output='sos'), x, axis=0)
    m = pyloudnorm.Meter(RATE)
    # A hand on the fader: it is heard below a game, so what is very soft comes up and the greatest moment stands back, over seconds.
    from scipy.ndimage import uniform_filter1d
    w = instruments.weighted(x, RATE)
    e = np.sqrt(uniform_filter1d((w ** 2).sum(1), RATE * 7) + 1e-12)
    ref = np.sqrt(np.mean(e[e > e.max() * 0.03] ** 2))
    g = np.clip((ref / e) ** s_hand, db(-4), db(5))
    x = x * uniform_filter1d(g, int(RATE * 2.5))[:, None]
    x = x * db(level - m.integrated_loudness(x))
    top = np.abs(x).max()
    lim = db(peak)
    if top > lim:                                         # a slow hand on the fader, not a limiter
        e = np.abs(x).max(1)
        from scipy.ndimage import maximum_filter1d, uniform_filter1d
        g = np.minimum(1, lim / maximum_filter1d(e, RATE // 2))
        g = uniform_filter1d(g, RATE // 4)
        x = x * g[:, None]
    return x


def main():
    a = [t for t in sys.argv[1:] if not t.startswith('--')]
    opt = dict(t[2:].split('=', 1) if '=' in t else (t[2:], '') for t in sys.argv[1:] if t.startswith('--'))
    s = Score(a[0])
    ends = s.head.get('ends', 5.0)
    total = s.time(s.beats) + ends
    print(f'{s.title}: {s.beats:g} beats, {total:.0f} s')
    whole = np.zeros((int((total + room.LENGTH) * RATE) + 64, 2))
    dry = {}
    for i, name in enumerate(s.order):
        p = s.parts[name]
        if 'only' in opt and name not in opt['only'].split(','): continue
        if not p.notes: continue
        out = perform(s, p, total, 1939 * (i + 1) + sum(map(ord, name)))
        wet = room.play_in(out, p.set.get('seat', name), float(p.set.get('wide', 1)), float(p.set.get('wet', 1)) * s.head.get('wet', 1.0)) * db(float(p.set.get('gain', 0)))
        n = min(len(whole), len(wet))
        whole[:n] += wet[:n]
        if 'stems' in opt: dry[name] = wet[:n]
        if 'v' in opt: print('  ', name, len(p.notes), 'notes')
    fade = int(min(ends, 4) * RATE)
    whole = whole[:int((total + 0.5) * RATE)]
    whole[-fade:] *= np.cos(np.linspace(0, np.pi / 2, fade))[:, None] ** 1.5
    raw = whole
    whole = finish(raw, s.head.get('level', -20))
    if 'stems' in opt:
        import pyloudnorm
        k = db(0)
        ref = np.sqrt((raw ** 2).mean())
        for n, x in dry.items(): print(f'   {n:9s} {20 * np.log10(np.sqrt((x ** 2).mean()) / ref):+6.1f} dB of the whole')
    dst = a[1] if len(a) > 1 else os.path.splitext(os.path.basename(a[0]))[0] + '.wav'
    sf.write(dst, whole.astype(np.float32), RATE, subtype='PCM_24')


if __name__ == '__main__': main()
