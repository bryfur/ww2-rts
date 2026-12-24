"""What one can see of a piece: hear.py FILE.wav [MORE...] [--png DIR] [--from S --to S]. Loudness, range, peaks, octaves, width, and a picture."""
import sys, os
import numpy as np, soundfile as sf, pyloudnorm
from scipy.signal import butter, sosfilt, resample_poly, stft
np.seterr(all='ignore')
a = [t for t in sys.argv[1:] if not t.startswith('--')]
o = dict(t[2:].split('=', 1) if '=' in t else (t[2:], '') for t in sys.argv[1:] if t.startswith('--'))
for f in a:
    x, r = sf.read(f, always_2d=True)
    if x.shape[1] == 1: x = np.repeat(x, 2, 1)
    if 'from' in o: x = x[int(float(o['from']) * r):]
    if 'to' in o: x = x[:int((float(o['to']) - float(o.get('from', 0))) * r)]
    m = pyloudnorm.Meter(r)
    whole = m.integrated_loudness(x)
    hop = r
    short = np.array([m.integrated_loudness(x[i:i + 3 * r]) if len(x) - i > 3 * r else np.nan for i in range(0, len(x) - 3 * r, hop)])
    s = short[np.isfinite(short) & (short > whole - 25)]
    over = np.abs(resample_poly(x, 4, 1, axis=0)).max()
    mid, side = x.mean(1), (x[:, 0] - x[:, 1]) / 2
    corr = np.corrcoef(x[:, 0], x[:, 1])[0, 1]
    w = f'{os.path.basename(f)}: {len(x) / r:.0f} s, {whole:.1f} LUFS, range {np.percentile(s, 95) - np.percentile(s, 10):.1f} LU ({s.min():.0f} to {s.max():.0f}), true peak {20 * np.log10(over):.1f} dB, left-right {corr:.2f}'
    print(w)
    p = []
    for c in (31, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000):
        if c * 1.42 > r / 2: hi = r / 2 * 0.98
        else: hi = c * 1.414
        b = sosfilt(butter(4, [c / 1.414, hi], 'band', fs=r, output='sos'), mid)
        p.append(20 * np.log10(np.sqrt((b ** 2).mean())))
    print('   octaves 31..16k: ' + ' '.join(f'{q - max(p):.0f}' for q in p))
    # the ends are silent, nothing is cut, nothing clicks: a click is a jump far beyond its surroundings above 6 kHz
    ends = [20 * np.log10(np.sqrt((q ** 2).mean()) + 1e-9) for q in (x[:r // 20], x[-r // 20:])]
    top = np.abs(sosfilt(butter(4, 6000, 'high', fs=r, output='sos'), mid))
    n = len(top) // 480
    e = top[:n * 480].reshape(n, 480).max(1)
    near = np.array([np.median(e[max(0, i - 20):i + 21]) for i in range(n)])
    c = np.nonzero((e > 12 * near) & (e > 10 ** (-45 / 20)))[0]
    print(f'   first and last 50 ms {ends[0]:.0f} and {ends[1]:.0f} dB, samples at full scale {(np.abs(x) > 0.999).sum()}, clicks {len(c)}' + (' at ' + ' '.join(f'{q / 100:.1f}' for q in c[:8]) + ' s' if len(c) else ''))
    if 'png' in o:
        import matplotlib; matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        y = resample_poly(mid, 24000, r) if r != 24000 else mid
        n = 4096
        ff, tt, z = stft(y, 24000, nperseg=n, noverlap=n - 1024)
        d = 20 * np.log10(np.abs(z) + 1e-9)
        g = np.geomspace(30, 11000, 460)
        img = np.array([np.interp(g, ff, d[:, k]) for k in range(d.shape[1])]).T
        fig, ax = plt.subplots(2, 1, figsize=(19, 9.5), height_ratios=[5, 1], sharex=True)
        ax[0].imshow(img, origin='lower', aspect='auto', extent=[0, tt[-1], 0, 1], vmin=img.max() - 80, vmax=img.max(), cmap='magma')
        t = [55, 110, 220, 440, 880, 1760, 3520, 7040]
        ax[0].set_yticks([np.log(q / 30) / np.log(11000 / 30) for q in t], [str(q) for q in t])
        ax[0].set_title(w)
        ax[1].plot(np.arange(len(short)) + 1.5, short); ax[1].set_ylim(whole - 22, whole + 10); ax[1].grid()
        plt.tight_layout(); os.makedirs(o['png'], exist_ok=True)
        plt.savefig(os.path.join(o['png'], os.path.splitext(os.path.basename(f))[0] + o.get('name', '') + '.png'), dpi=75); plt.close()
