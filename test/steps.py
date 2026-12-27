"""steps in the sound: a jump far from what the samples before it lead to. A saw's own edges are filtered; a click is not."""
import sys, numpy as np
for f in sys.argv[1:]:
    a = np.fromfile(f, "<i2").reshape(-1, 2).astype(float); d = np.diff(a, axis=0); j = np.abs(np.diff(d, axis=0)).max(1)      # the second difference
    n = len(j) // 441 * 441; b = j[:n].reshape(-1, 441).max(1); k = np.argsort(b)[::-1]; out = []
    for i in k:
        if all(abs(i - q) > 30 for q in out): out.append(i)
        if len(out) == 6: break
    print(f, "half the time under", int(np.median(b)), "| largest:", ", ".join(f"{i/100:.2f}s {int(b[i])}" for i in out))
