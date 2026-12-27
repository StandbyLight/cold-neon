import sys, numpy as np
from scipy.signal import welch
FS = 44100
db = lambda x: 20 * np.log10(max(1e-9, x))
B = [(0, 80), (80, 160), (160, 320), (320, 640), (640, 1280), (1280, 2560), (2560, 5120), (5120, 12000)]
for f in sys.argv[1:]:
    a = np.fromfile(f, "<i2").reshape(-1, 2) / 32768; m = a.mean(1); n = FS
    r = np.array([np.sqrt((a[i:i + n] ** 2).mean()) for i in range(0, len(a) - n, n)])
    fr, p = welch(m, FS, nperseg=16384); tot = p.sum()
    print(f"{f}: peak {np.abs(a).max():.3f} rms {db(np.sqrt((a**2).mean())):.1f} dB; a second's level, 5/50/95 %: {db(np.percentile(r,5)):.1f}/{db(np.percentile(r,50)):.1f}/{db(np.percentile(r,95)):.1f}; "
          f"left/right alike {np.corrcoef(a[:,0],a[:,1])[0,1]:.2f}; largest step {np.abs(np.diff(m)).max():.3f}")
    print("   dB by band:", " ".join(f"{lo}-{hi}:{10*np.log10(p[(fr>=lo)&(fr<hi)].sum()/tot):.0f}" for lo, hi in B), "| each 10 s:", " ".join(f"{db(np.sqrt((r[i:i+10]**2).mean())):.0f}" for i in range(0, len(r), 10)))
