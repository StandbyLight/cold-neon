#!/usr/bin/env python3
"""Are the instruments that can be chosen for a chord as loud as the song's own, in all eight songs? (K-weighted, three chords each. src/score.c PADQ has the shares; --set works them out anew)"""
import os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from scipy.signal import lfilter
P = Path("src/score.c"); OWN = [1, 3, 2, 1, 4, 5, 4, 1]      # the songs' own, by their number in PK
def one(a):
    m, s, r = a; p = f"build/i{m}{s}{r}.raw"; subprocess.run(["build/padlev", str(m), str(s), p, str(r)], check=True); x = np.fromfile(p, dtype="<i2").reshape(-1, 2).mean(1) / 32768; os.remove(p)
    x = lfilter([1, -2, 1], [1, -1.9891696736297957, .9891990357870394], lfilter([1.5308412300498355, -2.6509799951536985, 1.1690790799210682], [1, -1.6636551132560204, .7125954280732254], x)); return a, 10 * np.log10((x ** 2).mean() + 1e-12)
def off():
    subprocess.run("gcc -O2 -w -fwrapv -o build/padlev test/padlev.c -lm", shell=True, check=True)
    with ThreadPoolExecutor(5) as ex: L = dict(ex.map(one, [(m, s, r) for m in range(8) for s in range(6) for r in range(3)]))
    return [[float(np.mean([L[m, s, r] - L[m, 0, r] for r in range(3)])) for s in range(1, 6)] for m in range(8)]
d = off()
if "--set" in sys.argv:
    for _ in range(3):
        t = P.read_text(); q = re.search(r"PADQ\[MOVES\]\[PADS - 1\] = (\{.*?\});", t); v = list(map(int, re.findall(r"\d+", q[1])))
        T = [[64 if s + 1 == OWN[m] else max(4, min(255, round(v[m * 5 + s] * 10 ** (-d[m][s] / 20)))) for s in range(5)] for m in range(8)]
        P.write_text(t[:q.start(1)] + "{" + ", ".join("{" + ", ".join(map(str, x)) + "}" for x in T) + "}" + t[q.end(1):]); d = off()
w = [(m, s) for m in range(8) for s in range(5) if abs(d[m][s]) > 1.5]
for m, s in w: print(f"  WRONG: song {m}, instrument {s + 1}: {d[m][s]:+.1f} dB")
print(f"the chords' instruments: at most {max(abs(x) for r in d for x in r):.1f} dB from the song's own: {len(w)} wrong")
