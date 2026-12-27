"""does every control do something that is noticed? the yardstick: third octaves every 0.2 s; 'heard' = more than 3 dB apart on average"""
import subprocess, os, numpy as np
from concurrent.futures import ThreadPoolExecutor
os.chdir(os.path.dirname(os.path.abspath(__file__)) + "/.."); os.makedirs("build/ct", exist_ok=True)
subprocess.run("gcc -O2 -w -fwrapv -o build/controls test/controls.c", shell=True, check=True)
B = {n: 1 << i for i, n in enumerate("FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OD OU".split())}
KEYS = ",".join(f"{t}:k:{m},{t + 3.5}:k:0" for t, m in zip(range(21, 78, 7), ["1000", "8000", "80", "11000", "400", "20000", "1000", "88000", "80"]))
b = lambda n, t=20: f"{t}:b:{B[n]:x}"
often = lambda n, d: ",".join(b(n, t) for t in range(20, 78, d))
T = [("HALL " + "32/64/96/127", "n", [f"5:n:{1000 + v}" for v in (32, 64, 96, 127)]), ("RAIN", "n", [f"5:n:{2000 + v}" for v in (32, 64, 96, 127)]),
     ("GLOW", "n", [f"5:n:{3000 + v}" for v in (32, 64, 96, 127)]), ("DRIFT", "n", [f"5:n:{4000 + v}" for v in (32, 64, 96, 127)]),
     ("SELECT least/most", "n", ["5:e:30", "5:e:70"]), ("PRESETS 2/3/4", "n", ["18:e:251", "18:e:251,18.2:e:251", "18:e:251,18.2:e:251,18.4:e:251"]),
     ("FX held", "n", [f"20:h:{B['FX']:x}"]), ("SEL now and then", "n", [often("SEL", 8)]), ("EDIT", "n", [b("EDIT")]), ("SEQ now and then", "n", [often("SEQ", 12)]),
     ("SAVE", "n", [b("SAVE")]), ("GLO now and then", "n", [often("GLO", 12)]), ("REC now and then", "n", [often("REC", 12)]), ("HOME", "n", [b("HOME", 19)]),
     ("keys, against none", "n", [KEYS]), ("ALGORITHM glass/hum", "k", ["19:e:151", "19:e:151,19.2:e:151"]), ("ENV", "k", [b("ENV", 19)]),
     ("LFO tremble/shiver", "k", [b("LFO", 19), b("LFO", 19) + "," + b("LFO", 19.3)]), ("ARP", "k", [b("ARP", 19)]), ("OCT-/OCT+", "k", [b("OD", 19), b("OU", 19)])]
# what only the player's own notes have: the same, with the band and the city turned off, and finer (a twelfth of an octave, 0.1 s)
T += [(n + ", alone", "a", s) for n, k, s in T if k == "k"] + [("ENV on glass, alone", "g", [b("ENV", 19)]), ("LFO on glass, alone", "g", [b("LFO", 19) + "," + b("LFO", 19.3)])]
PRE = {"n": "", "k": KEYS, "a": "0:v:8," + KEYS, "g": "0:v:8,18:e:151," + KEYS}
F = 2 ** (np.arange(-14, 12) / 3) * 1000
def spec(f):
    a = np.fromfile(f, "<i2").reshape(-1, 2).astype(float)[44100 * 20:] / 32768; n = 8820; W = np.hanning(n); o = 0
    for c in (a[:, 0], a[:, 1]): o = o + abs(np.fft.rfft(c[:len(c) // n * n].reshape(-1, n) * W, 16384)) ** 2 / (W ** 2).sum() / 8192
    fr = np.fft.rfftfreq(16384, 1 / 44100); return 10 * np.log10(np.stack([o[:, (fr >= x / 2 ** (1 / 6)) & (fr < x * 2 ** (1 / 6))].sum(1) for x in F], 1) + 1e-7)
def fine(f):
    a = np.fromfile(f, "<i2").reshape(-1, 2).astype(float).mean(1)[44100 * 20:] / 32768; n = 4410; W = np.hanning(n); o = abs(np.fft.rfft(a[:len(a) // n * n].reshape(-1, n) * W, 32768)) ** 2 / (W ** 2).sum() / 16384; fr = np.fft.rfftfreq(32768, 1 / 44100); e = 150 * 2 ** (np.arange(0, 49) / 12)
    return 10 * np.log10(np.stack([o[:, (fr >= p) & (fr < q)].sum(1) for p, q in zip(e, e[1:])], 1) + 1e-8)
def merge(*s): return ",".join(sorted((x for y in s for x in y.split(",") if x), key=lambda z: float(z.split(":")[0])))
level = lambda x: 10 * np.log10((10 ** (x / 10)).sum(1).mean())
R = {}; SE = (2, 6)
for se in SE:
    for k in "nkag":
        subprocess.run(["build/controls", str(se), f"build/ct/r{k}{se}.raw", f"build/ct/ref{k}{se}.fb", "=" + merge(PRE[k])], check=True); R[k, se] = (fine if k in "ag" else spec)(f"build/ct/r{k}{se}.raw")
def run(j):
    n, seed, kind, i, s = j; out = f"build/ct/{abs(hash(j))}.raw"
    r = subprocess.run(["build/controls", str(seed), out, f"build/ct/ref{kind}{seed}.fb", merge(PRE[kind], s)], capture_output=True, text=True).stdout.split()
    m = (fine if kind in "ag" else spec)(out); os.remove(out); d = abs(m - R[kind, seed])
    if kind in "ag": z = np.maximum(m, R[kind, seed]); on = z.max(1) > -62; d = np.array([a[b > b.max() - 30].mean() for a, b in zip(d[on], z[on])])      # while it sounds, and where there is anything
    else: d = d.mean(1)
    return d.mean(), (d > 3).mean() * 100, level(m) - level(R[kind, seed]), float(r[0]), float(r[1])
print(f"{'control':22s} {'apart, dB':>24s} {'heard, % of the time':>22s} {'level, dB':>26s} {'picture, % apart (most)':>40s}")
J = [(n, se, k, i, s) for n, k, ss in T for i, s in enumerate(ss) for se in SE]
with ThreadPoolExecutor(8) as ex: O = dict(zip([(j[0], j[1], j[3]) for j in J], ex.map(run, J)))
for n, k, ss in T:
    m = [np.mean([O[n, se, i] for se in SE], 0) for i in range(len(ss))]; col = lambda f, w: " / ".join(f(x) for x in m).rjust(w)
    print(f"{n:22s}", col(lambda x: "%.1f" % x[0], 24), col(lambda x: "%.0f" % x[1], 22), col(lambda x: "%+.1f" % x[2], 26), col(lambda x: "%.0f (%.0f)" % (x[3], x[4]), 40))
subprocess.run("rm -r build/ct", shell=True)
