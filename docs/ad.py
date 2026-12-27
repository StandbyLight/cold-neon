# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The advertisement, fourth cut: python3 docs/ad.py [second ..] [-play]. 1080 x 1350. One performance of MORNING, MAYBE, filmed in one take: nothing in the sound or the picture is cut, only the camera moves.
The keys lead the chords: a note that the chord doesn't have calls for one that does (src/score.c key_down), so the first note of a bar is the one that brings the next chord.
Seconds: stills to build/film.d/ad-look.png. -play: only the sound and what the chords did. Out: build/docs/ad/cold-neon-ad.mp4 and .png"""
import time, random
from loops import *
W, H, FPS, SR = 1080, 1350, 25, 44100; OUT = R / "build/docs/ad"
SEED, T0, Q, IN, LEN = 38, 54.0, 60 / 66, 61.9, 59.4      # T0: the box's clock at the first picture; Q: a beat; IN: beat 0, the player's first chord
b = lambda x: IN + x * Q
s_ = lambda x: IN - T0 + x * Q                             # a beat, in seconds of the film
#      beat, how many beats, notes
PIANO = [(-1, .9, 70), (-.5, .5, 74),
  (0, 2.4, 60, 67), (0, 1.5, 79), (1.5, .5, 77), (2, 1.2, 74), (3, 1, 70), (4, 2, 63, 70), (5, .6, 72), (5.5, .5, 74), (6, 1.2, 79), (7, 1, 74),
  (8, .5, 56), (8, 2.6, 60, 63, 72), (9, .6, 75), (9.5, .5, 72), (10, 1.6, 79), (11.5, .5, 75), (12, 2, 60, 67, 70), (13, .6, 72), (13.5, .5, 75), (14, 1.2, 79), (15, .9, 75),
  (16, .5, 56), (16, 2.6, 60, 65, 72), (17, .9, 75), (18, .6, 74), (18.5, .5, 72), (19, 1, 67), (20, 5.8, 60, 63, 72)]      # (the A flat only brings the chord: for long it would rub with the G in it)
FXS = [(21.0, 25.2, 13), (22.2, 25.2, 14), (24.0, 25.2, 12)]                # HOME's keys: from, to, which (REVERSE, LOOP, TAPE STOP, full strength)
CHOIR = [(26, .6, 56), (26, 3.7, 60, 63, 72), (26, 2.9, 79), (29, .9, 75), (29.9, 3.9, 63, 65, 70), (29.9, 2, 77), (32, 1.7, 79),
  (33.9, 3.8, 60, 67, 70), (33.9, 1.9, 74), (36, 1.8, 70), (37.9, .6, 56), (37.9, 5.6, 60, 63, 67), (37.9, 2.8, 72), (41, 2.5, 79), (43.9, 3.6, 63, 65, 70), (43.9, 3.4, 77)]
LAST = [(48, 1.4, 79), (49.5, 1.4, 75), (51, 1.2, 70), (52, 1.2, 67), (53, 3, 63, 70)]
def hand():
    h = Hand(SEED).turn(1, "PRESETS", 3, .3).turn(3, "ALGORITHM", 3, .3).alone(6); r = random.Random(4)
    h.down(9, "REC").turn(9.7, "SELECT", 1, .05).up(10.3, "REC")                                          # which vehicle REC brings: the metro
    h.down(12, "HOME").turn(12.3, "KNOB 1", 8, .3).up(13, "HOME").tap(13.6, "HOME").alone(15)             # how strong the effects are; and the page away again
    h.down(T0 - 10, "GLO").turn(T0 - 9.3, "SELECT", 5, .3).up(T0 - 8.4, "GLO")                          # the sunrise: it takes a minute
    h.down(T0 - 14, "REC").turn(T0 - 13.7, "SELECT", 0, .1).up(T0 - 13.6, "REC") if 0 else None      # (REC keeps the metro)
    h.turn(b(3.6), "KNOB 1", 14, 2.2).turn(b(7), "KNOB 2", 15, 2.8).turn(b(11), "KNOB 3", 12, 3)
    def play(L, roll, early=0.):
        for t, d, *n in L:
            j = r.uniform(-.012, .018)
            for i, x in enumerate(sorted(n)): h.keys(b(t) - early + j + i * roll, d * Q - i * roll, x - 53)      # (a chord is rolled, from below)
    play(PIANO, .035); h.down(b(20.3), "HOME").turn(b(20.55), "KNOB 1", 1, .05)
    for t, u, k in FXS: h.keys(b(t), (u - t) * Q, k)
    h.up(b(25.3), "HOME").tap(b(25.45), "HOME").alone(b(25.65)).turn(b(25.5), "ALGORITHM", 1, .05).tap(b(26) - .16, "GLO").turn(b(27), "KNOB 3", 9, 2.4).tap(b(29), "REC").turn(b(35), "KNOB 4", 6, 2)
    play(CHOIR, .02, .22); h.turn(b(45), "KNOB 3", -13, 3).turn(b(47.4), "ALGORITHM", -1, .05); play(LAST, .05); return h
WORDS = [(0, 6.6, "A pocket synth that plays by itself."), (s_(.9), s_(3.6), "Play any key. The chords follow you."), (s_(4), s_(15), "Knobs set reverb, rain, glow and drift."), (s_(20.4), s_(25.4), "Hold HOME and press keys for effects."),
         (s_(26.4), s_(33), "Eight sounds for the keys."), (s_(33.9), s_(41), "Buttons bring trains, lightning and snow.")]
# the camera: second, pixels for one of the screen's, what is in the middle of the frame (x, y on the screen), how much of the panel shows
CAM = [(0, 9.6, 128, 74, 0), (6.2, 6.2, 124, 112, 0), (s_(1.6), 4, 120, 143.6, 1), (s_(20), 4, 120, 143.6, 1), (s_(25.3), 4, 120, 143.6, 1), (s_(26.2), 6.6, 126, 116, 1), (s_(33), 5.7, 122, 120, 1), (s_(37), 4, 120, 143.6, 1), (s_(42), 4, 120, 143.6, 1), (s_(47), 5.9, 126, 114, 1), (s_(54), 5.63, 128, 120, 0), (LEN, 5.63, 128, 120, 0)]
END = s_(51.2)                 # the title comes
def ease(x): return x * x * x * (x * (x * 6 - 15) + 10)
def cam(t):
    for (a, *p), (c, *q) in zip(CAM, CAM[1:]):
        if a <= t <= c: e = ease((t - a) / (c - a)); return [math.exp(math.log(p[0]) * (1 - e) + math.log(q[0]) * e)] + [x + (y - x) * e for x, y in zip(p[1:], q[1:])]
    return list(CAM[-1][1:])
def wide(d, x, y, s, px, w, gap, c):
    F = font(px, w); n = sum(d.textlength(q, F) + gap for q in s) - gap; x -= n / 2
    for q in s: d.text((x, y), q, c, F, anchor="lm"); x += d.textlength(q, F) + gap
ROW = ["KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4", "ALGORITHM", "HOME", "GLO", "REC"]
def panel(st, tn, now):        # what is under the hands, on nothing: (picture, how opaque)
    S = 2; im = Image.new("RGBA", (W * S, 260 * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im); b_, k = int(st[1]), int(st[2]); LINE = (168, 172, 178, 255); on_ = RED + (255,); wh = WHITE + (255,)
    for i, n in enumerate(ROW):
        cx = (40 + 125 * (i + .5)) * S; cy = 44 * S
        if n in ROLE:
            cl = sum(q for t, r, q in tn if r == ROLE[n] and t <= now); busy = any(r == ROLE[n] and -.05 < now - t < .45 for t, r, q in tn); a = math.radians(-225 + min(270, max(0, cl * 8)) if n[0] == "K" else -162 + (cl - 3) * 40); r = 27 * S
            d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=on_ if busy else LINE, width=S * 3); d.line([cx + math.cos(a) * r * .15, cy + math.sin(a) * r * .15, cx + math.cos(a) * r * .74, cy + math.sin(a) * r * .74], fill=on_ if busy else wh, width=S * 5); d.text((cx, cy + 45 * S), n, wh if busy else LINE, font(19 * S, 600), anchor="mm")
        else: on = b_ >> BTN[n] & 1; d.rounded_rectangle([cx - 48 * S, cy - 25 * S, cx + 48 * S, cy + 25 * S], 11 * S, fill=on_ if on else None, outline=on_ if on else LINE, width=S * 3); d.text((cx, cy), n, wh, font(23 * S, 650), anchor="mm")
    p = 1000 / 16 * S; kw = p * .7
    for x, y, q in [(40 * S + (i + .5) * p, 186 * S, q) for i, q in enumerate(WK)] + [(40 * S + (a + 1) * p, 128 * S, q) for q, a in BK]: d.rounded_rectangle([x - kw / 2, y, x + kw / 2, y + 48 * S], kw / 2, fill=on_ if k >> q & 1 else None, outline=on_ if k >> q & 1 else LINE, width=S * 3)
    return im.resize((W, 260), Image.LANCZOS)
def picture(f, st, tn, v):
    k, cx, cy, pn = cam(v); im = Image.new("RGB", (W, H), BG); e = int(round(240 * k)); x0, y0 = W / 2 - cx * k, H / 2 - cy * k; q = Image.fromarray(np.asarray(f)).resize((1920, 1920), Image.NEAREST)
    u0, v0, u1, v1 = max(0, x0), max(0, y0), min(W, x0 + e), min(H, y0 + e); im.paste(q.resize((int(round(u1 - u0)), int(round(v1 - v0))), Image.BILINEAR if k < 8 else Image.BICUBIC, box=tuple(max(0, min(1920, z * 8 / k)) for z in (u0 - x0, v0 - y0, u1 - x0, v1 - y0))), (int(round(u0)), int(round(v0))))
    full = min(1, max(0, (k - 4) / 1.4)); a = np.asarray(im).astype(np.float32)      # (dark behind the words and the panel where the picture is under them)
    a[:300] *= (1 - .8 * full * np.clip(np.linspace(1.25, 0, 300), 0, 1))[:, None, None]; a[-470:] *= (1 - .97 * full * pn * np.clip(np.linspace(0, 2.1, 470), 0, 1) ** .8)[:, None, None]
    im = Image.fromarray(a.astype(np.uint8))
    if pn > .01: o = panel(st, tn, T0 + v); o.putalpha(o.getchannel("A").point(lambda z: int(z * pn))); im.paste(o, (0, 1082), o)
    d = ImageDraw.Draw(im)
    for x, y, w in WORDS:
        g = min(1, (v - x) / .35 + (1 if x == 0 else 0), (y - v) / .35)
        if g > 0: F = font(54, 520); o = im.copy(); ImageDraw.Draw(o).text((W / 2, 60), w, WHITE, F, anchor="mm"); im = Image.blend(im, o, g)
    g = min(1, max(0, (v - END) / 1.4))
    if g: im = title(im, g)
    e = min(1, (v + .04) / .5, (LEN - v) / .9); return (np.asarray(im) * max(0, e)).astype(np.uint8) if e < 1 else np.asarray(im)
def title(im, q, y=520):
    o = Image.fromarray((np.asarray(im).astype(np.float32) * .5).astype(np.uint8)); d = ImageDraw.Draw(o); wide(d, W / 2, y, "COLD NEON", 146, 220, 15, WHITE); d.rectangle([W / 2 - 34, y + 118, W / 2 + 34, y + 125], fill=RED)
    for k, (s, px, w) in enumerate((("8 songs, 8 sounds, 12 effects", 42, 480), ("MIDI and sound over USB", 42, 480), ("Installs from your browser", 42, 480))): d.text((W / 2, y + 196 + k * 60), s, WHITE, font(px, w), anchor="mm")
    d.text((W / 2, 1210), "Free, open-source firmware for the M-VAVE FM-1", WHITE, font(43, 600), anchor="mm"); return Image.blend(im, o, q)
def take(): return np.memmap(str(TMP / "take") + ".rgb", np.uint8, "r").reshape(-1, 240, 240, 3), [[float(x) for x in l.split()] for l in open(TMP / "take.txt")], turns(hand(), 0)
def part(ab):
    F, st, tn = take(); p = TMP / f"a{ab[0]:05d}.mkv"
    e = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", "25", "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "12", "-threads", "2", str(p)], stdin=subprocess.PIPE)
    for i in range(*ab): e.stdin.write(picture(F[i], st[i], tn, i / FPS).tobytes())
    e.stdin.close(); e.wait(); return p
if __name__ == "__main__":
    t_ = time.time(); OUT.mkdir(parents=True, exist_ok=True); subprocess.run("gcc -O2 -w -fwrapv -o build/film docs/film.c -lm", shell=True, check=True, cwd=R); film("take", hand(), T0, T0 + LEN + .2); F, st, tn = take(); n = int(LEN * FPS)
    was = None
    for l in st:
        if (l[9], l[13]) != was: was = (l[9], l[13]); print(f"{l[0] - T0:5.1f} s, beat {(l[0] - IN) / Q:5.1f}: song {was[0]:.0f}, chord {was[1]:.0f}")
    x = np.fromfile(TMP / "take.pcm", np.int16).reshape(-1, 2).astype(np.float32) / 32768; m = x.mean(1); print("dB:", " ".join(f"{20 * np.log10(np.sqrt((m[i:i + SR] ** 2).mean()) + 1e-6):.0f}" for i in range(0, len(m) - SR + 1, SR)), "peak", abs(x).max())
    if "-play" in sys.argv: raise SystemExit
    look = [float(q) for q in sys.argv[1:] if q[0] != "-"]
    if look:
        w = Image.new("RGB", (360 * 5, 450 * ((len(look) + 4) // 5)))
        for i, q in enumerate(look): j = min(n - 1, int(q * FPS)); w.paste(Image.fromarray(picture(F[j], st[j], tn, q)).resize((360, 450), Image.LANCZOS), (i % 5 * 360, i // 5 * 450))
        w.save(TMP / "ad-look.png"); raise SystemExit
    step = n // 10 + 1
    with ProcessPoolExecutor(10) as x: ps = list(x.map(part, [(i, min(n, i + step)) for i in range(0, n, step)]))
    (TMP / "ad-parts.txt").write_text("".join(f"file '{p}'\n" for p in ps)); out = OUT / "cold-neon-ad.mp4"
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(TMP / "ad-parts.txt"), "-f", "s16le", "-ar", "44100", "-ac", "2", "-i", str(TMP / "take.pcm"), "-af", f"volume=-1.5dB,alimiter=limit=0.9:level=0,afade=in:d=0.4,afade=out:st={LEN - 3:.2f}:d=2.9", "-ar", "48000", "-c:v", "libx264", "-preset", "slow", "-crf", "20", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-shortest", "-movflags", "+faststart", str(out)], check=True)
    for p in ps: p.unlink()
    j = int(4.4 * FPS); im = Image.fromarray(np.asarray(F[j])).resize((1920, 1920), Image.NEAREST).resize((1350, 1350), Image.BILINEAR).crop((170, 0, 1250, 1350)); title(im, 1).save(OUT / "cold-neon-ad.png", optimize=True); print(out, out.stat().st_size // 1024, "KB", f"{time.time() - t_:.0f} s")
