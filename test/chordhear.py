#!/usr/bin/env python3
"""Records every set in build/chordsets.json from the box itself, measures it, and lists the best of each song.
What counts: no chord much louder or softer than the others; not rough (Sethares' curve over the loudest partials); two instruments that one can tell apart; every chord has opened before it goes; how well one leads to the next (cost, from chordsets.py)."""
import json, re, subprocess, sys
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy.signal import lfilter
sys.path.insert(0, "test"); import chordsets as C
W = Path("build/hear"); W.mkdir(exist_ok=True); SR = 44100
kw = lambda x: lfilter([1, -2, 1], [1, -1.9891696736297957, .9891990357870394], lfilter([1.5308412300498355, -2.6509799951536985, 1.1690790799210682], [1, -1.6636551132560204, .7125954280732254], x)); db = lambda x: 10 * np.log10((x ** 2).mean() + 1e-12)
def rough(x):
    X = np.abs(np.fft.rfft(x * np.hanning(len(x)), 1 << 17)); f = np.fft.rfftfreq(1 << 17, 1 / SR); ok = (f > 60) & (f < 3500); X, f = X[ok], f[ok]; p = [i for i in range(3, len(X) - 3) if X[i] == X[i - 3:i + 4].max()]; p = sorted(p, key=lambda i: -X[i])[:28]; a = X[p] / X[p].max(); g = f[p]; r = 0.
    for i in range(len(p)):
        for j in range(i): d = abs(g[i] - g[j]) * .24 / (.0207 * min(g[i], g[j]) + 18.96); r += min(a[i], a[j]) * (np.exp(-3.51 * d) - np.exp(-5.75 * d))
    return r / (a ** 2).sum()
EDGE = np.geomspace(90, 6000, 13)
def colour(x): X = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / SR); v = np.array([10 * np.log10(X[(f >= a) & (f < b)].sum() + 1e-9) for a, b in zip(EDGE, EDGE[1:])]); return v - v.max()
def one(p):
    k = p["id"]; ev = subprocess.run(["python3", "test/chordsets.py", "events", k, "quick"], capture_output=True, text=True).stdout; (W / f"{k}.txt").write_text(ev); raw = W / f"{k}.raw"
    r = subprocess.run(["build/chordsets", str(W / f"{k}.txt"), str(raw), "56", "B0", "20", "40", "B0", "21", "0"], capture_output=True, text=True); assert " 0 wrong" in " " + r.stdout.splitlines()[-1], (k, r.stdout[-200:])
    x = np.fromfile(raw, dtype="<i2").reshape(-1, 2).mean(1) / 32768; raw.unlink(); at = [float(a) * len(x) / SR / 56 for a, _ in re.findall(r"([\d.]+):(\S+)", r.stdout)] + [len(x) / SR];      # (its steps are not quite a twentieth of a second)
    n = len(p["chords"]); L, O, R_, col = [[] for _ in range(n)], [], [], [[] for _ in range(n)]
    for i, (a, b) in enumerate(zip(at, at[1:])):
        if i == 0 or b - a < 1.4: continue
        s = x[int((a + (b - a) * .4) * SR):int(b * SR)]; e = x[int((b - (b - a) * .25) * SR):int(b * SR)]; m = x[int((a + (b - a) * .4) * SR):int((a + (b - a) * .65) * SR)]; q = kw(s); L[i % n].append(db(q)); O.append(db(kw(e)) - db(kw(m))); R_.append(rough(s)); col[i % n].append(colour(s))
    l = [np.mean(v) for v in L if v]; cc = [np.mean(v, 0) if v else None for v in col]; con = [np.abs(np.clip(cc[i], -45, 0) - np.clip(cc[(i + 1) % n], -45, 0)).mean() for i in range(n) if cc[i] is not None and cc[(i + 1) % n] is not None and p["chords"][i]["sound"] != p["chords"][(i + 1) % n]["sound"]]
    return k, float(max(l) - min(l)), float(np.mean(R_)), float(np.mean(con)) if con else 0., float(np.mean(O)), float(np.mean(l))
if __name__ == "__main__":
    P = {p["id"]: p for p in json.loads(C.OUT.read_text())}
    with ProcessPoolExecutor(5) as ex: M = {r[0]: r[1:] for r in ex.map(one, P.values())}
    for s in range(8):
        ks = [k for k in P if P[k]["song"] == s]; A = np.array([[M[k][0], M[k][1], M[k][2], abs(M[k][3]), P[k]["cost"]] for k in ks]); z = (A - A.mean(0)) / (A.std(0) + 1e-9)
        for k, q in zip(ks, z): P[k]["score"] = round(float(-1.2 * q[0] - 1. * q[1] + .8 * q[2] - .4 * q[3] - .7 * q[4]), 2); P[k]["measured"] = [round(x, 2) for x in M[k]]
        for k in sorted(ks, key=lambda k: -P[k]["score"])[:4]: print(k, P[k]["score"], "spread %.1f rough %.3f contrast %.1f opens %+.1f level %.1f" % M[k], C.text(P[k]), P[k]["how"])
    C.OUT.write_text(json.dumps(list(P.values()), indent=1))
