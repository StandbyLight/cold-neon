"""what is on a recording: levels by band, ten seconds at a time; and the calmest stretches"""
import sys, numpy as np
from scipy.signal import butter, sosfiltfilt
a = np.fromfile(sys.argv[1], "<i2").reshape(-1, 2).mean(1) / 32768; FS = 44100
B = [(40, 150), (150, 400), (400, 1000), (1000, 2000), (2000, 3500), (3500, 6000), (6000, 12000)]
E = []
for lo, hi in B:
    x = sosfiltfilt(butter(4, (lo, hi), "bp", fs=FS, output="sos"), a); n = len(x) // FS; E.append(10 * np.log10((x[:n * FS].reshape(n, FS) ** 2).mean(1) + 1e-12))
E = np.array(E); print("dB by band", [f"{l}-{h}" for l, h in B])
for t in range(0, E.shape[1] - 9, 10): print(f"{t:4d} s", " ".join(f"{v:6.1f}" for v in E[:, t:t + 10].mean(1)), "| moves by", " ".join(f"{v:4.1f}" for v in np.ptp(E[:, t:t + 10], axis=1)))
m = E[1:5]; L = int(sys.argv[2]) if len(sys.argv) > 2 else 26
s = [(np.ptp(m[:, t:t + L], axis=1).mean() + 2 * m[:, t:t + L].std(1).max(), t) for t in range(5, m.shape[1] - L - 5)]
s.sort(); out = []
for v, t in s:
    if all(abs(t - q) > L for _, q in out): out.append((v, t))
    if len(out) == 5: break
print("calmest", L, "seconds from:", [(t, round(v, 1)) for v, t in out])
