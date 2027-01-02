# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The trailer for 1.1, its sound: python3 docs/trailer11.py SEED | -seeds FROM TO. One piece in LAST TRAM, one take. One short tune (three steps up and a long note) goes all the way through; what is turned and what is held builds it up: under water, open, faster, a build with loop, stutter and tape stop, the top, and back under water"""
import sys
from video11 import *
Q = .796; BAR = 4 * Q; T = 62.; PRE = 2; LEAD = .5 + PRE * BAR; BARS = 30.9 + PRE
at = lambda bar, beat=0.: T + LEAD + bar * BAR + beat * Q
A = [dict(name="Cm7", notes=(58, 63, 67, 72), bass=0, sound=2, length=1), dict(name="Abmaj7", notes=(56, 63, 67, 72), bass=8, sound=3, length=1), dict(name="Ebmaj7", notes=(58, 63, 67, 74), bass=3, sound=3, length=1), dict(name="Bb", notes=(58, 62, 65, 70), bass=10, sound=2, length=1)]      # soft hum, choir, choir, soft hum
NEW = [(56, 63, 67, 72), (58, 65, 70, 74), (60, 63, 67, 70), (63, 67, 70, 75)]      # Abmaj7, Bb, Cm7, Eb: each higher than the one before; made in the film, on brass (CHORD SOUND)
SETS["T"] = {"chords": A}
def cell(bar, a, b, c, *z, to=3.75): return [(bar, 0, .46, a), (bar, .5, .46, b), (bar, 1, .46, c), (bar, 1.5, to - 1.5, *z)]      # the tune: the same rhythm every time
FAR = cell(2, 67, 72, 74, 75, to=6)
FIRST = cell(4, 67, 72, 74, 75) + cell(5, 67, 72, 74, 72) + cell(6, 67, 72, 74, 79) + cell(7, 77, 75, 74, 70, to=3.4)
SECOND = [(8, 0, 1.4, 67), (8, 1.5, 1.4, 72), (8, 3, .9, 74), (9, 0, 3.7, 79), (10, 0, 1.4, 79), (10, 1.5, 1.4, 77), (10, 3, .9, 74), (11, 0, 3.3, 70)]      # the tune half as fast, on slow brass
BUILD = [(15, 0, 1.9, 67, 72), (15, 2, 1.9, 70, 74), (16, 0, .95, 67, 72), (16, 1, .95, 70, 74), (16, 2, .95, 72, 75), (16, 3, .9, 75, 79)]
TOP = [(18, 0, 2.9, 63, 68, 72, 75, 79), (18, 3, .95, 74), (19, 0, 3.8, 65, 77), (20, 0, 1.45, 67, 79), (20, 1.5, 1.45, 77), (20, 3, .95, 75), (21, 0, 3.2, 63, 70)]      # slow brass again, in two voices (the lowest eight keys, up to 60, are the chords)
TOP2 = [(22, 0, .95, 67, 72), (22, 1, .95, 67, 74), (22, 2, 1.85, 72, 75), (23, 0, .95, 70, 74), (23, 1, .95, 70, 75), (23, 2, 1.85, 70, 77), (24, 0, .95, 72, 75), (24, 1, .95, 70, 77), (24, 2, 1.85, 75, 79), (25, 0, 3.3, 67, 75, 79)]      # an octave up: higher in every bar
LAST_ = cell(26, 67, 72, 74, 75) + cell(27, 67, 72, 74, 72) + cell(28, 67, 72, 74, 79, to=3.6) + [(29, .5, 1, 74), (29, 1.5, 5, 70)]
CH = [(-2, 0, 1), (-1, 1, 1), (0, 0, 1), (1, 1, 1), (2, 0, 1), (3, 1, 1), (4, 0, 1), (5, 1, 1), (6, 2, 1), (7, 3, 1), (8, 0, 1), (9, 1, 1), (10, 2, 1), (11, 3, 1), (12, 1, .4), (15, 4, .5), (15.5, 5, .5), (16, 6, .5), (16.5, 7, .48),
      (17.91, 4, 1.09), (19, 5, 1), (20, 6, 1), (21, 7, 1), (22, 4, .5), (22.5, 6, .5), (23, 5, .5), (23.5, 7, .5), (24, 4, .5), (24.5, 5, .5), (25, 6, 1), (26, 0, 1), (27, 1, 1), (28, 2, 1), (29, 0, 1.6)]
def hand(seed):
    h = Hand(seed); want = []; h.e.append((3, "O", 1, 0)); h.turn(4, "ALGORITHM", 3, .3)
    h.down(5, "REC").turn(5.4, "SELECT", 1, .05).up(6, "REC");       # the metro
    end = load(h, 12, "T") + .2
    for c in range(4): h.turn(end, "KNOB 2", 7, .3).turn(end + .5, "KNOB 3", -3, .2).turn(end + .9, "KNOB 2", -7, .3).turn(end + 1.4, "KNOB 1", 1, .05); end += 1.8
    leave(h, end + .8)
    PTS = [(-PRE, 700), (4, 700), (7.9, 720), (8, 780), (11.8, 780), (12.2, 740), (15, 740), (16.9, 560), (18, 470), (27, 470), (28.5, 640), (31, 720)]      # a hand on MASTER
    for i in range(int((31 + PRE) * BAR / .1)): z = i * .1 / BAR - PRE; h.e.append((at(z), "M", int(np.interp(z, *zip(*PTS))), 0))
    # the band, a fader for each: chords, melody, bass, bells. It starts almost empty, and every part has more in it than the one before
    MIX = {0: [(-2, 60), (4, 70), (8, 100), (12, 90), (15, 90), (17, 125), (18, 125), (22, 150), (26, 150), (28, 90)], 1: [(-2, 0), (22, 0), (23, 90), (26, 90), (27, 0)], 2: [(-2, 0), (4, 0), (5, 45), (7.9, 60), (8, 105), (11.6, 105), (12, 0), (15, 20), (17, 130), (18, 150), (26, 150), (28, 60), (29, 0)], 6: [(-2, 40), (12, 40), (18, 110), (26, 120), (28, 40)]}
    for q, L in MIX.items():
        for i in range(int((31 + PRE) * 8)): z = i / 8 - PRE; h.e.append((at(z), "G", q, int(np.interp(z, *zip(*L)))))
    h.e.append((at(-3), "G", 4, 45)); h.e.append((2.5, "M", 560, 0))      # (the rain at less than half: it lies under the music)
    def stays(t, k): h.down(t, "HOME").keys(t + .1, .5, k).up(t + .35, "HOME")      # (HOME let go first: the effect stays)
    def depth(t, n, d): h.down(t, "HOME").turn(t + .06, "KNOB 1", n, d).up(t + .2 + d, "HOME")      # HOME + KNOB 1: how strong the effects are
    e = .12
    for bar, c, d in CH: h.keys(at(bar) - e, d * BAR - .13, c); want.append((at(bar) - e, c))
    for L, early in ((FAR, 0), (FIRST, 0), (SECOND, 0), (BUILD, .03), (TOP, .04), (TOP2, .1), (LAST_, 0)):
        for bar, beat, d, *n in L: h.keys(at(bar, beat) - early, d * Q - .03, *[x - 53 for x in n])
    h.e += [(at(17.6), "G", -1, 150), (at(17.6), "G", -13, 12), (at(18.6), "G", -13, 100), (at(21.6), "G", -1, 105)]      # the hit: the brass at its fullest (its own volume), and there at once; then slow again
    stays(at(-PRE) - 4, 18)                                                                # under water, and slowly up out of it: a little in every bar
    for bar, n in ((3, 2), (4, 3), (5, 2), (6, 2)): depth(at(bar, 2), -n, 1.3 * Q)
    h.tap(at(7, 1.8), "HOME")
    h.turn(at(8, .3), "KNOB 1", 15, 1.3 * BAR)                                             # reverb
    h.turn(at(8, .3), "KNOB 2", 8, 2.6 * BAR).turn(at(8, .3), "KNOB 3", 7, 1.3 * BAR).turn(at(8, .3), "KNOB 4", 5, 1.3 * BAR).turn(at(8, .3), "SELECT", 3, 1.3 * BAR)      # rain, glow, drift, reverb, how busy
    h.turn(at(7, 3.5), "ALGORITHM", -3, .1).tap(at(7, 3.75), "ENV")                       # brass, and notes that come in slowly
    h.down(at(9, 1.7), "ENV").turn(at(9, 1.9), "KNOB 3", -4, .9 * Q).turn(at(9, 3), "KNOB 3", 5, 1.2 * Q).up(at(10, .5), "ENV")      # the brass has a volume of its own
    stays(at(11, .6), 18); depth(at(11, 1.6), 9, 1.6 * Q)                                   # slowly under again
    menu(h, at(12, .3))
    for i, v in enumerate(NEW): t = at(12.5 + i * .5); h.keys(t, .22, *K(*v)); want.append((t + .3, 4 + i))
    h.turn(at(14, 1), "ALGORITHM", 1, .1).turn(at(14, 1.6), "ALGORITHM", 3, .3)      # the last one on an organ
    leave(h, at(14, 2.6))
    for bar, beat, n in ((15, .4, 3), (15, 2.4, 2), (16, .4, 2)): depth(at(bar, beat), n * -1, 1.1 * Q)      # the build: twice as many chords, and it opens with every one of them
    h.tap(at(16, 2.3), "HOME").turn(at(16, 2.6), "KNOB 3", 8, .5 * Q)
    h.down(at(16, 3.2), "HOME").turn(at(16, 3.3), "KNOB 1", 15, .4).keys(at(17), 1.95 * Q, 14).keys(at(17, 2), .95 * Q, 15).keys(at(17, 2), .95 * Q, 17).keys(at(17, 2.7), .5 * Q, 12).up(at(17, 3.47), "HOME")      # loop, octave up with it, stutter, tape stop
    h.tap(at(18) - .02, "GLO").turn(at(18), "KNOB 3", 4, .5).turn(at(18), "SELECT", 1, 1).turn(at(18), "KNOB 1", 4, 1)      # lightning; more reverb
    h.turn(at(21, 3.45), "ALGORITHM", 4, .1).tap(at(21, 3.65), "ENV").tap(at(21, 3.85), "OCT+").tap(at(25, 3.75), "OCT-").tap(at(21, 2), "REC").turn(at(22), "KNOB 4", 5, 2 * BAR)            # choir; the metro; drift
    h.turn(at(25, 3.5), "ALGORITHM", -1, .1).turn(at(25, 2), "KNOB 3", -17, 2.5 * BAR).turn(at(25, 3), "SELECT", -7, 2 * BAR).turn(at(26), "KNOB 2", -8, 2 * BAR).turn(at(26), "KNOB 4", -7, 2 * BAR)
    depth(at(24, 2.1), -17, 1.1 * Q); h.tap(at(24, 3.55), "HOME"); stays(at(29, 2.2), 18); depth(at(29, 3.0), 9, 2.6 * Q)                                                                # and under water again
    back = lambda t: h.down(t, "OCT-", "OCT+").up(t + .06, "OCT-", "OCT+")      # the city without a word on it, and back: OCT- and OCT+ twice, then once
    h.alone(at(-PRE) - 3); back(at(1, 3.6)); h.alone(at(17, 3.7)); back(at(19, 3.75)); h.alone(at(21, 3.1)); back(at(23, 3.7)); h.alone(at(25, 3.1))
    back(at(27.80)); o = at(27.95); h.down(o, "OCT-", "OCT+").up(o + .1, "OCT-", "OCT+").turn(o + .35, "SELECT", -1, .05).turn(o + .8, "KNOB 2", 4, .6).turn(o + 2.0, "KNOB 1", 1, .05)      # the menu's list: STAY IN THIS SONG, on
    h.down(at(29.25), "HOME").up(at(29.25) + .62, "HOME")
    for a, z in ((-PRE, 2.2), (18.04, 19.9), (21.95, 23.9), (25.95, 27.7)): h.e += [(at(a) + i * .04, "L", 0, 0) for i in range(int((z - a) * BAR / .04))]
    return h, want
def low(y, span, db=4., f=95.):      # the lowest notes fuller where it is biggest: a shelf, faded in and out
    w = np.fft.rfftfreq(len(y), 1 / SR); g = 1 / (1 + (w / f) ** 4); b = np.stack([np.fft.irfft(np.fft.rfft(y[:, c]) * g, len(y)) for c in (0, 1)], 1); t = np.arange(len(y)) / SR; return y + b * (np.interp(t, [span[0], span[0] + .03, span[1], span[1] + 2 * BAR], [0, 1, 1, 0]) * (10 ** (db / 20) - 1))[:, None]
def go(seed, dry=True):
    h, want = hand(seed); p = TMP / "tr11"; TMP.mkdir(parents=True, exist_ok=True); n = BARS * BAR + LEAD
    subprocess.run([str(R / "build/film11"), str(p), str(T)] + (["snd"] if dry else []), input=h.script(T + n + .05), text=True, check=True); st = list(voices(f"{p}.txt")); wrong = []
    for t, c in want:
        got = [x[1] for x in st if t + .15 < x[0] < t + .9]
        if not got or set(got) != {c}: wrong.append((round((t - T - LEAD) / BAR, 2), c + 1, sorted(z + 1 for z in set(got))))
    return h, want, st, wrong, rubs([x for x in st if x[0] > T]), np.fromfile(f"{p}.pcm", np.int16).reshape(-1, 2).astype(np.float32) / 32768, n
if __name__ == "__main__":
    subprocess.run("gcc -O2 -w -fwrapv -o build/film11 docs/film11.c -lm", shell=True, check=True, cwd=R)
    db = lambda m: 20 * np.log10(np.sqrt((m ** 2).mean()) + 1e-6)
    if sys.argv[1] == "-seeds":
        for s in range(int(sys.argv[2]), int(sys.argv[3])):
            h, w, st, wrong, rb, x, n = go(s); m = x.mean(1); print(s, "wrong", wrong, "rubs", rb, "peak %.2f" % abs(x).max(), " ".join("%.0f" % db(m[int((LEAD + i * BAR) * SR):int((LEAD + (i + 1) * BAR) * SR)]) for i in range(-PRE, 30)), flush=True)
        raise SystemExit
    s = int(sys.argv[1]); h, w, st, wrong, rb, x, n = go(s); m = x.mean(1); print("wrong", wrong, "rubs", rb, "peak %.2f" % abs(x).max(), "%.1f s" % n)
    for i in range(-PRE, 31): print(i, "%.0f dB" % db(m[int((LEAD + i * BAR) * SR):int((LEAD + (i + 1) * BAR) * SR)]), chroma(x, LEAD + i * BAR + .3, 2.6))
    was = None
    for t, c, v in st:
        if t > T and c != was: was = c; print(f"{(t - T - LEAD) / BAR:.2f}:{c + 1}", end=" ")
    x = x[:len(x) // 1764 * 1764]; g = np.ones(len(x)); a = int(1.2 * SR); z = int(3.2 * SR); g[:a] = .5 - .5 * np.cos(np.linspace(0, np.pi, a)); g[-z:] *= .5 + .5 * np.cos(np.linspace(0, np.pi, z)); y = x * g[:, None]; ride = [(-PRE, 13), (3.5, 12), (4.5, 8), (8, 4), (13, 6), (15, 5), (16.9, 6), (17.78, 6), (17.82, -45), (17.985, -45), (17.995, 16), (18.9, 16), (19.5, 13.5), (21.9, 14), (22.1, 16), (25.9, 17.5), (27, 12), (28.5, 5), (31, 4)]; y *= 10 ** (np.interp((np.arange(len(y)) / SR - LEAD) / BAR, *zip(*ride)) / 20)[:, None]; y = low(y, (at(18) - T - .05, at(26) - T)); y *= 10 ** ((-16 - loud(y)[0]) / 20)
    print("\nclicks", clicks(y), "LUFS %.1f range %.1f peak %.1f" % loud(y)); OUTV.mkdir(parents=True, exist_ok=True); (OUTV / "trailer.f32").write_bytes(y.astype(np.float32).tobytes())
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "f32le", "-ar", str(SR), "-ac", "2", "-i", "-", "-af", "alimiter=limit=0.89:level=0", "-map_metadata", "-1", "-c:a", "libmp3lame", "-b:a", "256k", str(OUTV / "trailer-song.mp3")], input=y.astype(np.float32).tobytes(), check=True)
