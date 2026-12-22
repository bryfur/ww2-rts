#!/usr/bin/env python3
"""Look at sounds, since whoever changes them here may not be able to listen.

    out/test_sound --bank shots/bank
    tools/sound/look.py OUT.png FILE.wav...        # waveform and spectrogram of each, and a table of measures

Measures: seconds; attack (ms from a tenth of the peak to the peak); fall (ms until the level, over 5 ms, stays 20 dB
under its highest); crest (peak over mean level, dB); centre (centre of gravity of the spectrum, Hz); the share of
each octave band in dB against the strongest; beat (strongest repetition of the envelope between 1 and 60 Hz).
"""
import sys, wave
import numpy as np
from PIL import Image, ImageDraw

RATE = 48000
BANDS = [31, 63, 125, 250, 500, 1000, 2000, 4000, 8000]


def load(path):
    with wave.open(path) as w:
        assert w.getframerate() == RATE and w.getsampwidth() == 2, path
        x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(float) / 32768
        return x.reshape(-1, w.getnchannels()).mean(1)


def measures(x):
    x = x - x.mean()
    peak = np.abs(x).max() + 1e-12
    top = int(np.abs(x).argmax())
    first = int(np.argmax(np.abs(x[: top + 1]) > peak * 0.1))
    n = RATE // 200
    env = np.sqrt((x[: len(x) // n * n].reshape(-1, n) ** 2).mean(1)) + 1e-12
    loud = np.flatnonzero(env > env.max() * 0.1)
    f = np.fft.rfftfreq(len(x), 1 / RATE)
    p = np.abs(np.fft.rfft(x)) ** 2
    share = np.array([p[(f > b / 1.414) & (f <= b * 1.414)].sum() for b in BANDS]) + 1e-20
    e = np.log(env)
    e = (e - e.mean()) * np.hanning(len(e))
    s, g = np.abs(np.fft.rfft(e, 8192)), np.fft.rfftfreq(8192, 1 / 200)
    ok = (g > 1) & (g < 60)
    return dict(seconds=len(x) / RATE, attack=(top - first) / RATE * 1000, fall=(loud[-1] - env.argmax()) * 5, crest=20 * np.log10(peak / np.sqrt((x**2).mean())),
                centre=(f * p).sum() / p.sum(), bands=10 * np.log10(share / share.max()), beat=g[ok][s[ok].argmax()])


def picture(x, w=420, h=150):
    """Spectrogram on a log scale from 30 Hz to 16 kHz, 70 dB of range, under the waveform."""
    n = 1024 if len(x) < RATE * 3 else 2048
    x = np.pad(x, (n // 2, n))
    at = np.linspace(0, len(x) - n - 1, w).astype(int)
    s = np.abs(np.fft.rfft(np.stack([x[a : a + n] for a in at]) * np.hanning(n), 8192)) + 1e-9
    f = 30 * (16000 / 30) ** (1 - np.arange(h) / h)
    s = 20 * np.log10(s[:, np.clip((f / RATE * 8192).astype(int), 0, 4096)]).T
    v = np.clip((s - s.max() + 70) / 70, 0, 1)
    im = np.stack([np.clip(v * 2 - 0.5, 0, 1), v**1.5, np.clip(v * 1.6, 0, 1) * (1 - v * 0.5)], -1)
    wv = np.ones((40, w, 3)) * 0.1
    for i, a in enumerate(at):
        b = x[a : a + max(1, (len(x) - n) // w)] / (np.abs(x).max() + 1e-9)
        lo, hi = int(19 - 18 * b.max()), int(20 - 18 * b.min())
        wv[lo : hi + 1, i] = 0.8
    return (np.concatenate([wv, im]) * 255).astype(np.uint8)


def main():
    out, files = sys.argv[1], sys.argv[2:]
    cols = 4
    rows = (len(files) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * 430, rows * 212), (20, 20, 24))
    d = ImageDraw.Draw(sheet)
    print(f"{'':24}{'secs':>6}{'attack':>7}{'fall':>6}{'crest':>6}{'centre':>7}{'beat':>6}   " + "".join(f"{b:>6}" for b in BANDS))
    for i, path in enumerate(files):
        x = load(path)
        m = measures(x)
        name = path.split("/")[-1][:-4]
        print(f"{name:24}{m['seconds']:6.2f}{m['attack']:7.1f}{m['fall']:6.0f}{m['crest']:6.1f}{m['centre']:7.0f}{m['beat']:6.1f}   " + "".join(f"{b:6.0f}" for b in m["bands"]))
        px, py = i % cols * 430, i // cols * 212
        sheet.paste(Image.fromarray(picture(x)), (px, py + 16))
        d.text((px + 2, py + 2), f"{name}  {m['seconds']:.1f} s", fill=(230, 230, 230))
        for f in (100, 1000, 10000):
            y = py + 16 + 40 + int(150 * (1 - np.log(f / 30) / np.log(16000 / 30)))
            d.line([(px, y), (px + 5, y)], fill=(255, 255, 255))
    sheet.save(out)


main()
