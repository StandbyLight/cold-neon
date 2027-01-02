# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The video for 1.1, its sound: python3 docs/video11.py [SEED offset]. Three takes, one for each song: chords of one's own, made on their page, then played. The lowest keys start them; nothing in the sound is cut.
python3 docs/video11.py SEED SEED SEED [-film | -look second ..]. 1080 x 1350. With nothing else: only the sound, what sounded when, and what rubs. -look: stills to build/v11/look.png. -film: build/v11/cold-neon-1.1.mp4 and .png. Picture and sound are one run of the firmware."""
import sys, json
from loops import *
from PIL import ImageFilter
from ad import wide, ease
SR = 44100; OUTV = R / "build/v11"; SETS = {x["id"]: x for x in json.loads((R / "test/chordsets.json").read_text())}; LQ = [.25, .5, .75, 1, 1.5, 2, 3, 4]
K = lambda *n: [x - 53 for x in n]
def menu(h, t): h.down(t, "OCT-", "OCT+").up(t + .15, "OCT-", "OCT+").turn(t + .45, "SELECT", 2, .5); return t + 1.2      # YOUR CHORDS
def leave(h, t): h.down(t, "HOME").up(t + .62, "HOME"); return t + .62
def load(h, t, name):          # a whole set, before the camera runs: notes, bass, length, instrument
    t = menu(h, t); P = SETS[name]["chords"]
    for c in P: h.keys(t, .25, *K(*c["notes"])); t += .5
    h.turn(t, "KNOB 1", 1, .1); t += .3      # from the free place on to the first
    for c in P:
        b = (c["bass"] - c["notes"][0] + 6) % 12 - 6; l = LQ.index(c["length"]) - 3
        if b: h.turn(t, "KNOB 2", 2, .1); h.turn(t + .3, "KNOB 3", b, .3); h.turn(t + .8, "KNOB 2", -2, .1); t += 1.1
        if l: h.turn(t, "KNOB 2", -1, .1); h.turn(t + .2, "KNOB 3", l, .2); h.turn(t + .5, "KNOB 2", 1, .1); t += .8
        if c["sound"]: h.turn(t, "ALGORITHM", c["sound"] + 1, .5); t += .8
        h.turn(t, "KNOB 1", 1, .1); t += .3
    h.turn(t, "KNOB 1", 1, .1); return t + .4      # (past the free place: the first chord again)
def song(h, k):
    if k: h.turn(1, "PRESETS", k, .3)
# ---- each take: (hand, the first second, how long, what is to sound when: second, chord)
def take1(seed):
    """Last tram: four chords made on their page, the last one on brass; then played, and the reverb opens"""
    h = Hand(seed); T = 40.; Q = .86; h.e.append((3, "O", 3, 0)); h.turn(5, "ALGORITHM", 4, .3)      # O: CHORD SOUND is on CHOIR, in the menu's list
    menu(h, T + 3.); want = []; t = T + 4.9; V = [(60, 63, 67, 70), (56, 63, 67, 72), (63, 67, 70, 74), (58, 62, 65, 70)]      # (the first and third with their root lowest: that is then the bass, without a knob)
    for i, v in enumerate(V): h.keys(t, .32, *K(*v)); want.append((t + .4, i)); t += 2. if i < 3 else 1.6
    h.turn(t, "KNOB 1", -1, .1); h.turn(t + .5, "ALGORITHM", 1, .1).turn(t + .95, "ALGORITHM", 1, .1); want.append((t + 1.2, 3)); t = leave(h, t + 3.); t0 = t + .35
    for i, (b, d) in enumerate(((0, 4), (4, 4), (8, 4), (12, 5.5))): h.keys(t0 + b * Q, d * Q - .25, i); want.append((t0 + b * Q, i))
    h.turn(t0 + 2.5 * Q, "KNOB 1", 15, 6 * Q); return h, T, t0 + 18.6 * Q - T, want, [(t0 + 11.7 * Q, 0), (t0 + 13.2 * Q, -1.5), (t0 + 30, -1.5)]
def take2(seed):
    """Wet neon: rain, LOOP, TAPE STOP, and the band back on the first chord"""
    h = Hand(seed); song(h, 1); load(h, 6, "B"); T = 40.; Q = .84; b = lambda x: T + 3.6 + x * Q; want = []
    h.down(3, "HOME").turn(3.3, "KNOB 1", 8, .3).up(4, "HOME").tap(4.6, "HOME")
    leave(h, T + 2.4)
    for i, (x, d) in enumerate(((0, 4), (4, 4), (8, 4), (12, 3.2))): h.keys(b(x), d * Q - .2, i); want.append((b(x), i))
    h.turn(b(2.5), "KNOB 2", 18, 5 * Q); h.down(b(15.3), "HOME").keys(b(15.8), 4 * Q, 14).keys(b(19.4), 2.2 * Q, 12).up(b(21.8), "HOME")
    h.keys(b(22.4), 3.6 * Q, 0); want.append((b(22.4), 0)); return h, T, b(28.2) - T, want, [(b(16), 0), (b(16.6), 3), (b(20.6), 3), (b(21.8), 0)]
def take3(seed):
    """Night market: a melody on the electric piano over three instruments; drift, and the metro"""
    h = Hand(seed); song(h, 4); h.turn(3, "ALGORITHM", 3, .3).down(4, "REC").turn(4.4, "SELECT", 1, .05).up(5, "REC"); load(h, 7, "E"); T = 40.; Q = .84; b = lambda x: T + 3.6 + x * Q; want = []
    leave(h, T + 2.2); E = .2
    for x, d, i in ((0, 4, 0), (4, 4, 1), (8, 4, 2), (12, 4, 3), (16, 5.5, 0)): h.keys(b(x) - E, d * Q - .15, i); want.append((b(x) - E, i))
    MEL = [(1, 1.6, 74), (3, .9, 77), (4, .9, 72), (5, 1.8, 76), (7, .9, 70), (8, 2.4, 67), (10.5, .5, 67), (11, .9, 70), (12, 1.9, 72), (14, .9, 69), (15, .9, 65), (16, 3, 74), (16.06, 3, 70), (19.5, 3, 67)]
    for x, d, n in MEL: z = b(4 * int(x / 4 + 1)) - E - .05; h.keys(b(x), (min(d * Q, z - b(x)) if x < 16 else d * Q), n - 53)      # (a key is let go before the next chord comes: held, its note would slide)
    h.turn(b(9.2), "KNOB 4", 9, 3.5 * Q).tap(b(REC3), "REC"); return h, T, b(24.6) - T, want, []
REC3 = 5.5
TAKES = [take1, take2, take3]
# ---- the picture
W, H, FPS = 1080, 1350, 25
#        take, from, to, the words
WORDS = [(0, 0, 3., "New in 1.1: your own chords."), (0, 4.5, 11.9, "Press a chord. The band plays it."), (0, 12.5, 15.6, "Give a chord its own instrument."), (0, 16.6, 24.5, "The lowest keys start your chords."),
         (1, 15.6, 21.9, "Hold HOME and press keys for effects."), (2, 3.6, 11., "Play a melody on top.")]
# (it is back before the page goes: the lines under the city need the room)
#      each take: second, pixels for one of the screen's, where the screen's top is, how much of the panel shows
CAM = [[(0, 4.5, 150, 0), (2., 4.5, 150, 0), (3.2, 4.5, 96, 1), (14.8, 4.5, 96, 1), (15.95, 4, 112, 1), (99, 4, 112, 1)], [(0, 4.5, 96, 1), (1.75, 4.5, 96, 1), (2.85, 4, 112, 1), (99, 4, 112, 1)], [(0, 4.5, 96, 1), (1.5, 4.5, 96, 1), (2.6, 4, 112, 1), (99, 4, 112, 1)]]
END = 18.9                 # the title, in the last take
ROW = [("KNOB 1", 102), ("KNOB 2", 102), ("KNOB 3", 102), ("KNOB 4", 102), ("ALGORITHM", 132), ("SELECT", 104), ("HOME", 92), ("REC", 88), ("OCT-", 88), ("OCT+", 88)]
def cam(i, t):
    for (a, *p), (c, *q) in zip(CAM[i], CAM[i][1:]):
        if a <= t <= c: e = ease((t - a) / (c - a)); return [x + (y - x) * e for x, y in zip(p, q)]
def panel(b_, k, tn, now, S=2):      # what is under the hands: a button stays lit for a moment, so that a tap is seen
    im = Image.new("RGBA", (W * S, 220 * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im); LINE = (168, 172, 178, 255); on_ = RED + (255,); wh = WHITE + (255,); x = 40
    for n, w in ROW:
        cx = (x + w / 2) * S; cy = 34 * S; x += w
        if n in ROLE:
            cl = sum(q for t, r, q in tn if r == ROLE[n] and t <= now); busy = any(r == ROLE[n] and -.03 < now - t < .4 for t, r, q in tn); a = math.radians(-225 + min(270, max(0, cl * 9)) if n[0] == "K" else -90 + cl * 24); r = 25 * S; c = on_ if busy else wh
            d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=on_ if busy else LINE, width=S * 3); d.line([cx + math.cos(a) * r * .15, cy + math.sin(a) * r * .15, cx + math.cos(a) * r * .74, cy + math.sin(a) * r * .74], fill=c, width=S * 5); d.text((cx, cy + 43 * S), n, wh if busy else LINE, font(19 * S, 600), anchor="mm")
        else: on = b_ >> BTN[n] & 1; d.rounded_rectangle([cx - 39 * S, cy - 24 * S, cx + 39 * S, cy + 24 * S], 11 * S, fill=on_ if on else None, outline=on_ if on else LINE, width=S * 3); d.text((cx, cy), n, wh, font(21 * S, 650), anchor="mm")
    p = 1000 / 16 * S; kw = p * .7
    for x, y, q in [(40 * S + (i + .5) * p, 160 * S, q) for i, q in enumerate(WK)] + [(40 * S + (a + 1) * p, 106 * S, q) for q, a in BK]: d.rounded_rectangle([x - kw / 2, y, x + kw / 2, y + 45 * S], kw / 2, fill=on_ if k >> q & 1 else None, outline=on_ if k >> q & 1 else LINE, width=S * 3)
    return im.resize((W, 220), Image.LANCZOS)
def title(im, v):         # the city goes out of focus, then the words come
    g = min(1, v / .7); o = Image.fromarray((np.asarray(im.filter(ImageFilter.GaussianBlur(16))).astype(np.float32) * .42).astype(np.uint8)); im = Image.blend(im, o, g); o = im.copy(); d = ImageDraw.Draw(o); wide(d, W / 2, 610, "COLD NEON 1.1", 116, 220, 9, WHITE); d.rectangle([W / 2 - 34, 706, W / 2 + 34, 713], fill=RED); d.text((W / 2, 792), "Free firmware for the FM-1.", WHITE, font(52, 520), anchor="mm"); return Image.blend(im, o, min(1, max(0, (v - .6) / .7)))
def picture(i, F, st, tn, T, n, v):
    j = min(len(F) - 1, int(round(v * FPS))); k, y0, pn = cam(i, v); e = int(round(240 * k)); im = Image.new("RGB", (W, H), BG); q = Image.fromarray(np.asarray(F[j])).resize((1920, 1920), Image.NEAREST).resize((e, e), Image.BILINEAR)
    if pn and k > 4: a = np.asarray(q).astype(np.float32); s = pn * min(1, (k - 4) / .3); a *= (1 - s * np.clip((np.arange(e) / k - 218.6) / 2, 0, 1))[:, None, None]; a += (np.array(BG) * s * np.clip((np.arange(e) / k - 218.6) / 2, 0, 1)[:, None])[:, None]; q = Image.fromarray(a.astype(np.uint8))      # (close: the page's last line would be under the panel)
    im.paste(q, (int(round((W - e) / 2)), int(round(y0))))
    if pn > .01: b_ = 0; [b_ := b_ | int(st[z][1]) for z in range(max(0, j - 5), j + 1)]; o = panel(b_, int(st[j][2]), tn, T + v); o.putalpha(o.getchannel("A").point(lambda z: int(z * pn))); im.paste(o, (0, 1100), o)
    for w, x, y, s in WORDS:
        g = min(1, (v - x) / .3 + (1 if x == 0 else 0), (y - v) / .3) if w == i else 0
        if g > 0: o = im.copy(); ImageDraw.Draw(o).text((W / 2, 52 if x else 70), s, WHITE, font(54, 520), anchor="mm"); im = Image.blend(im, o, g)
    if i == 2 and v > END: im = title(im, v - END)
    e = min(1, (v + .04) / (.4 if i == 0 else .2), (n - v) / (.9 if i == 2 else .25)); return (np.asarray(im) * max(0, e)).astype(np.uint8) if e < 1 else np.asarray(im)
def reel(i, seed):
    h, T, *_ = TAKES[i](seed); p = TMP / f"v11-{i + 1}"; st = [[float(x) for x in l.split()[:14]] for l in open(f"{p}.txt")]; return np.memmap(f"{p}.rgb", np.uint8, "r").reshape(-1, 240, 240, 3), st, [q for q in turns(h, 0) if q[0] >= T], T
def part(a):
    i, seed, n, x, y = a; F, st, tn, T = reel(i, seed); p = TMP / f"v{i}{x:05d}.mkv"
    e = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", "25", "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "11", "-threads", "2", str(p)], stdin=subprocess.PIPE)
    for j in range(x, y): e.stdin.write(picture(i, F, st, tn, T, n / FPS, j / FPS).tobytes())
    e.stdin.close(); e.wait(); return p
def poster(seed):          # the city by itself, with the metro in it
    h = Hand(seed); song(h, 4); h.down(4, "REC").turn(4.4, "SELECT", 1, .05).up(5, "REC").alone(20).tap(40, "REC"); f, _ = film("v11-p", h, 40, 60); im = Image.fromarray(np.asarray(f[int(POST * FPS)])).resize((1920, 1920), Image.NEAREST).resize((1350, 1350), Image.BILINEAR).crop((150, 0, 1230, 1350))
    a = np.asarray(im).astype(np.float32); a *= np.interp(np.arange(H), [0, 760, 900, H], [1, 1, .3, .2])[:, None, None]; im = Image.fromarray(a.astype(np.uint8)); d = ImageDraw.Draw(im); wide(d, W / 2, 1040, "COLD NEON 1.1", 116, 220, 9, WHITE); d.rectangle([W / 2 - 34, 1128, W / 2 + 34, 1135], fill=RED); d.text((W / 2, 1212), "Free firmware for the FM-1.", WHITE, font(52, 520), anchor="mm"); im.save(OUTV / "cold-neon-1.1.png", optimize=True)
POST = 8.2
def voices(f):          # second, chord, [(voice, note, how loud)]
    for l in open(f):
        a = l.split(); yield float(a[0]), int(a[13]), [tuple(map(int, x.split(":"))) for x in a[14:]]
def rubs(st):           # two notes a semitone apart, or that and an octave, both loud enough to hear
    run, out = {}, {}
    for t, c, v in st:
        L = [(n, k) for k, n, e in v if e > 2600]; now = {tuple(sorted((x[0], y[0]))) for x in L for y in L if y[0] - x[0] in (1, 13)}
        for p in now: run[p] = run.get(p, 0) + .04
        for p in list(run):
            if p not in now: out[p] = max(out.get(p, 0), run.pop(p))
    for p in run: out[p] = max(out.get(p, 0), run[p])
    return {p: round(d, 2) for p, d in out.items() if d > .3}
def who(st, T, a, b):      # who sings the two that rub, and when
    was = -9
    for t, c, v in st:
        x = [(k, e) for k, n, e in v if n == a and e > 2600]; y = [(k, e) for k, n, e in v if n == b and e > 2600]
        if x and y and t - was > .3: print(f"    {a}/{b} at {t - T:.1f}: chord {c + 1}, voices {x} {y}")
        if x and y: was = t
def make(i, seed, dry=True):
    h, T, n, want, ride = TAKES[i](seed); p = TMP / f"v11-{i + 1}"; TMP.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(R / "build/film11"), str(p), str(T)] + (["snd"] if dry else []), input=h.script(T + n + .05), text=True, check=True); st = list(voices(f"{p}.txt"))
    wrong = []
    for t, c in want:
        got = [x[1] for x in st if t + .1 < x[0] < t + .9]
        if not got or set(got) != {c}: wrong.append((round(t - T, 1), c, sorted(set(got))))
    x = np.fromfile(f"{p}.pcm", np.int16).reshape(-1, 2).astype(np.float32) / 32768; return h, T, n, want, st, wrong, rubs(st), x * (10 ** (np.interp(np.arange(len(x)) / SR + T, [0] + [a for a, _ in ride], [0] + [g for _, g in ride]) / 20))[:, None].astype(np.float32)      # ride: a hand on the fader: second, dB
def loud(x):            # LUFS, gated, as ffmpeg's ebur128 says it
    p = subprocess.run(["ffmpeg", "-nostats", "-f", "f32le", "-ar", str(SR), "-ac", "2", "-i", "-", "-af", "ebur128=peak=true", "-f", "null", "-"], input=x.astype(np.float32).tobytes(), capture_output=True); s = p.stderr.decode().split("Summary:")[1]; f = lambda k: float(s.split(k)[1].split()[0]); return f("I:"), f("LRA:"), f("Peak:")
def finish(i, x, to=-16.):
    x = x[:len(x) // 1764 * 1764]; n = len(x); a, z = int(.35 * SR), int(((2.2, 2.4, 3.6)[i]) * SR); g = np.ones(n); g[:a] = .5 - .5 * np.cos(np.linspace(0, np.pi, a)); g[-z:] *= .5 + .5 * np.cos(np.linspace(0, np.pi, z)); y = x * g[:, None]
    y = y * 10 ** ((to - loud(y)[0]) / 20); return y
def clicks(x):          # a click: a millisecond with far more above 8 kHz than the 60 ms around it
    from scipy.signal import butter, sosfilt
    h = sosfilt(butter(4, 8000, "hp", fs=SR, output="sos"), x.mean(1)); n = len(h) // 44; e = np.sqrt((h[:n * 44].reshape(-1, 44) ** 2).mean(1)); m = np.array([np.median(e[max(0, i - 30):i + 31]) for i in range(n)]); return [(round(i * 44 / SR, 2), round(float(e[i] / (m[i] + 1e-5)), 1)) for i in range(n) if e[i] > .003 and e[i] > 12 * (m[i] + 1e-5)]
def tune(st, h, T):     # each note played by hand: the key, and what sounded
    out, was = [], 0
    for t, c, v in st:
        if t < T: continue
        k = [n for vi, n, e in v if vi >= 11]
        if k != was and k: out.append(f"{t - T:.1f}:{'+'.join(map(str, k))}/{c + 1}")
        was = k
    return " ".join(out)
def chroma(x, t, d=1.6):      # what is really in the sound then: the four strongest notes of the twelve
    s = x[int(t * SR):int((t + d) * SR)].mean(1); X = np.abs(np.fft.rfft(s * np.hanning(len(s)), 1 << 18)) ** 2; f = np.fft.rfftfreq(1 << 18, 1 / SR); ok = (f > 60) & (f < 1400); n = np.round(69 + 12 * np.log2(f[ok] / 440)).astype(int) % 12; c = np.bincount(n, X[ok], 12); return " ".join("C Db D Eb E F F# G Ab A Bb B".split()[k] for k in np.argsort(-c)[:4])
if __name__ == "__main__":
    subprocess.run("gcc -O2 -w -fwrapv -o build/film11 docs/film11.c -lm", shell=True, check=True, cwd=R)
    SEEDS = [int(q) for q in sys.argv[1:4]] if "-seeds" not in sys.argv else []; PIC = "-film" in sys.argv or "-look" in sys.argv; NF = []
    for i in range(3):
        if "-seeds" in sys.argv:
            for s in range(1, 25): r = make(i, s); x = r[7]; m = x.mean(1); q = [20 * np.log10(np.sqrt((m[j:j + SR] ** 2).mean()) + 1e-6) for j in range(0, len(m) - 3 * SR, SR)]; print(i + 1, s, "wrong", r[5], "rubs", r[6], "peak %.2f" % abs(x).max(), "start %.0f" % np.mean(q[:3]), "uneven %.1f" % np.std([v for v in q if v > -33]), " ".join("%.0f" % v for v in q), flush=True)
        else:
            s = SEEDS[i]; h, T, n, want, st, wrong, rb, x = make(i, s, not PIC); m = x.mean(1); print(f"take {i + 1}: {len(x) / SR:.1f} s, wrong {wrong}, rubs {rb}, peak {abs(x).max():.2f}"); print("  dB", " ".join(f"{20 * np.log10(np.sqrt((m[j:j + SR] ** 2).mean()) + 1e-6):.0f}" for j in range(0, len(m) - SR + 1, SR)))
            for q in rb: who(st, T, *q)
            was = None
            for t, c, v in st:
                if c != was: was = c; print(f"  {t - T:5.1f} s chord {c + 1}")
            print("  heard:", "; ".join(f"{t - T:.1f} chord {c + 1}: {chroma(x, t - T + 1.2)}" for t, c in want if t - T + 2.8 < n))
            print("  hands:", tune(st, h, T)); y = finish(i, x); NF.append(len(y) // 1764); print("  clicks:", clicks(y)); OUTV.mkdir(parents=True, exist_ok=True); (OUTV / f"take-{i + 1}.f32").write_bytes(y.astype(np.float32).tobytes()); print("  loudness %.1f LUFS, range %.1f, peak %.1f dB" % loud(y), "first and last sample", y[0], y[-1], "largest step", abs(np.diff(y, axis=0)).max().round(3))
    if "-seeds" not in sys.argv:
        Y = [np.frombuffer((OUTV / f"take-{i}.f32").read_bytes(), np.float32).reshape(-1, 2) for i in (1, 2, 3)]; J = np.concatenate(Y); at = 0; print("joined: %.1f s, %.1f LUFS, range %.1f, peak %.1f dB" % (len(J) / SR, *loud(J)), "clicks", clicks(J), "each begins at", [round(sum(len(y) for y in Y[:i]) / SR, 1) for i in range(3)])
        for n, y in zip(("1-last-tram", "2-wet-neon", "3-night-market", "all-three"), Y + [J]): subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "f32le", "-ar", str(SR), "-ac", "2", "-i", "-", "-map_metadata", "-1", "-c:a", "libmp3lame", "-b:a", "256k", str(OUTV / f"{n}.mp3")], input=y.tobytes(), check=True)
        (OUTV / "all.f32").write_bytes(J.astype(np.float32).tobytes())
    if "-look" in sys.argv:
        look = [float(q) for q in sys.argv[sys.argv.index("-look") + 1:]]; w = Image.new("RGB", (540 * 4, 675 * ((len(look) + 3) // 4))); RL = [reel(i, SEEDS[i]) for i in range(3)]
        for m, q in enumerate(look):
            i, v = 0, q
            while v >= NF[i] / FPS: v -= NF[i] / FPS; i += 1
            im = Image.fromarray(picture(i, *RL[i], NF[i] / FPS, v)); im.save(OUTV / f"still-{q:05.1f}.png"); w.paste(im.resize((540, 675), Image.LANCZOS), (m % 4 * 540, m // 4 * 675))
        w.save(OUTV / "look.png")
    if "-film" in sys.argv:
        jobs = [(i, SEEDS[i], NF[i], x, min(NF[i], x + 180)) for i in range(3) for x in range(0, NF[i], 180)]
        with ProcessPoolExecutor(6) as x: ps = list(x.map(part, jobs))
        (TMP / "v11-parts.txt").write_text("".join(f"file '{p}'\n" for p in ps)); out = OUTV / "cold-neon-1.1.mp4"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(TMP / "v11-parts.txt"), "-f", "f32le", "-ar", str(SR), "-ac", "2", "-i", str(OUTV / "all.f32"), "-map_metadata", "-1", "-ar", "48000", "-c:v", "libx264", "-preset", "slow", "-crf", "19", "-pix_fmt", "yuv420p", "-vf", "scale=out_color_matrix=bt709:out_range=tv", "-color_primaries", "bt709", "-color_trc", "bt709", "-colorspace", "bt709", "-c:a", "aac", "-b:a", "224k", "-movflags", "+faststart", str(out)], check=True)
        for p in ps: p.unlink()
        poster(7); print(out, out.stat().st_size // 1024, "KB", sum(NF) / FPS, "s")
