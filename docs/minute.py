# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The minute, with sound: python3 docs/minute.py. One take of the firmware, nothing cut; the FM-1 is drawn round its screen, and the camera goes in and out. Out: build/docs/cold-neon-minute.mp4, 1920 x 1080"""
import subprocess, math, numpy as np
from concurrent.futures import ProcessPoolExecutor
from PIL import Image, ImageDraw
from loops import *
A, Z = 40., 104.      # from the box's own clock
KN = [("MASTER", 105, 100, 24), ("SELECT", 215, 100, 24), ("PRESETS", 105, 205, 24), ("ALGORITHM", 215, 205, 24), ("KNOB 1", 610, 100, 22), ("KNOB 2", 714, 100, 22), ("KNOB 3", 818, 100, 22), ("KNOB 4", 922, 100, 22)]
ROWS = ("FX SEL ENV LFO EDIT GLO".split(), "HOME SAVE ARP SEQ PLAY REC".split())
def hand():
    h = Hand(3); h.alone(20)
    h.keys(53, 1.6, 7).keys(54.8, 1.6, 11).keys(56.6, 2.4, 14).keys(59.2, 3, 4, 11)
    h.turn(63.4, "KNOB 2", 16, 2.2).turn(66.2, "KNOB 1", 14, 1.8).turn(68.4, "KNOB 3", 10, 1.4)
    h.down(71.6, "GLO").up(71.75, "GLO")
    h.down(76.2, "HOME").keys(76.8, 7.6, 13).keys(78.8, 5.6, 16).keys(80.8, 3.6, 23).up(84.8, "HOME")
    h.down(89.5, "HOME").up(105.5, "HOME"); return h
WORDS = [(42, 49.5, "It plays by itself."), (52.6, 61.6, "Play a key. The chords change to fit it."), (63.2, 70, "Turn a knob. It starts to rain."), (71, 75, "Tap GLO for lightning."), (76.2, 85, "Hold HOME and press keys for effects."), (89.6, 96, "Hold HOME alone. The instruments fade out.")]
CAM = [(40, 0), (43, 0), (49.5, 1), (70.8, 1), (72.6, .28), (75.4, 1), (88, 1), (94, 0), (104, 0)]      # 0: the screen fills it; 1: all of the FM-1
def ease(x): return x * x * x * (x * (x * 6 - 15) + 10)
def cam(t):
    for (a, p), (b, q) in zip(CAM, CAM[1:]):
        if a <= t <= b: return p + (q - p) * ease((t - a) / (b - a))
    return CAM[-1][1]
def picture_(f, st, tn, t):
    S = 1.5; W, H = int(1920 * S), int(1080 * S); z = cam(t); w0, w1 = 1080 / 250, 1080 / 720; k = math.exp(math.log(w0) * (1 - z) + math.log(w1) * z) * S      # (pixels of the drawing's unit)
    g = (w0 * S / k - 1) / (w0 / w1 - 1); cx = 420 + (500 - 420) * g; cy = 172 + (338 - 172) * g; X = lambda x: W / 2 + (x - cx) * k; Y = lambda y: H / 2 + (y - cy) * k
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im); lw = max(2, int(1.5 * k)); b, ks = int(st[1]), int(st[2])
    def rr(x, y, w, h, r, on=0, c=DIM): d.rounded_rectangle([X(x), Y(y), X(x + w), Y(y + h)], r * k, fill=RED if on else None, outline=RED if on else c, width=lw)
    if z > .02:
        rr(4, 4, 992, 616, 40, c=(170, 174, 180)); fs = lambda px, w=600: font(max(6, int(px * k)), w)
        for n, x, y, r in KN:
            cl = sum(q for u, o, q in tn if o == ROLE.get(n) and u <= t); busy = any(o == ROLE.get(n) and abs(u - t) < .15 for u, o, q in tn); a = math.radians(-225 + min(270, max(0, cl * 8)) if n.startswith("KNOB") else -40 if n == "MASTER" else -90)
            d.ellipse([X(x - r), Y(y - r), X(x + r), Y(y + r)], outline=RED if busy else DIM, width=lw); d.line([X(x), Y(y), X(x) + math.cos(a) * r * .8 * k, Y(y) + math.sin(a) * r * .8 * k], fill=RED if busy else WHITE, width=lw * 2); d.text((X(x), Y(y - r - 14)), n, DIM, fs(10.5), anchor="mm")
        def bt(x, y, w, h, n): on = b >> BTN[n] & 1; rr(x, y, w, h, 8, on); d.text((X(x + w / 2), Y(y + h / 2)), n, WHITE if on else (190, 194, 200), fs(12.6), anchor="mm")
        bt(60, 258, 90, 34, "OCT-"); bt(170, 258, 90, 34, "OCT+")
        for j, row in enumerate(ROWS):
            for i, n in enumerate(row): bt(582 + i * 63, 174 + j * 62, 54, 48, n)
        p = (928 - 24) / 16; kw = p * .78; kh = 256 * .3825
        for x, y, q in [(48 + (i + .5) * p, 332 + 256 * .715, q) for i, q in enumerate(WK)] + [(48 + (a + 1) * p, 332 + 256 * .285, q) for q, a in BK]:
            on = ks >> q & 1; rr(x - kw / 2, y - kh / 2, kw, kh, kw / 2, on); d.line([X(x), Y(y - kh * .2), X(x), Y(y + kh * .2)], fill=WHITE if on else (74, 78, 84), width=lw * 2)
    e = int(round(240 * k)); q = Image.fromarray(np.asarray(f)).resize((1920, 1920), Image.NEAREST).resize((e, e), Image.BILINEAR if e < 1920 else Image.NEAREST); im.paste(q, (int(X(420) - e / 2), int(Y(172) - e / 2)))
    im = im.resize((1920, 1080), Image.LANCZOS)
    for a, o, w in WORDS:
        v = min(1, (t - a) / .5, (o - t) / .5)
        if v > 0:
            if z < .97: q = np.asarray(im).astype(np.float32); q[840:] *= (1 - np.clip(np.linspace(0, 1.5, 240), 0, .93) * v)[:, None, None]; im = Image.fromarray(q.astype(np.uint8))      # (something dark behind it)
            ImageDraw.Draw(im).text((960, 1012), w, tuple(int(BG[i] + (WHITE[i] - BG[i]) * v) for i in range(3)), font(42, 450), anchor="mm")
    v = min(1, (t - 97.5) / 1.5)
    if v > 0:
        a = np.asarray(im).astype(np.float32) * (1 - .86 * v); im = Image.fromarray(a.astype(np.uint8)); ov = ImageDraw.Draw(im); g = lambda c: tuple(int(x * v) for x in c)
        x = 960 - sum(ImageDraw.Draw(im).textlength(c, font(150, 220)) + 18 for c in "COLD NEON") / 2
        for c in "COLD NEON": ov.text((x, 500), c, g(WHITE), font(150, 220), anchor="lm"); x += ov.textlength(c, font(150, 220)) + 18
        ov.text((960, 640), "for the FM-1", g((190, 194, 200)), font(42, 420), anchor="mm"); ov.rectangle([930, 720, 990, 726], fill=g(RED))
    f_ = min(1, (t - A) / 1.2, (Z - t) / 1.2); return (np.asarray(im) * max(0, f_)).astype(np.uint8)
def part(ab):
    F = np.memmap(str(TMP / "minute") + ".rgb", np.uint8, "r").reshape(-1, 240, 240, 3); st = [[float(x) for x in l.split()] for l in open(TMP / "minute.txt")]; tn = turns(hand(), A); p = TMP / f"m{ab[0]:05d}.mkv"
    e = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "1920x1080", "-r", "25", "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "12", "-threads", "2", str(p)], stdin=subprocess.PIPE)
    for i in range(*ab): e.stdin.write(picture_(F[i], st[i], tn, st[i][0]).tobytes())
    e.stdin.close(); e.wait(); return p
if __name__ == "__main__":
    subprocess.run("gcc -O2 -w -fwrapv -o build/film docs/film.c -lm", shell=True, check=True, cwd=R); f, st = film("minute", hand(), A, Z); n = len(st); step = n // 8 + 1
    with ProcessPoolExecutor(8) as x: ps = list(x.map(part, [(i, min(n, i + step)) for i in range(0, n, step)]))
    (TMP / "parts.txt").write_text("".join(f"file '{p}'\n" for p in ps)); out = R / "build/docs/cold-neon-minute.mp4"
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(TMP / "parts.txt"), "-f", "s16le", "-ar", "44100", "-ac", "2", "-i", str(TMP / "minute.pcm"), "-af", f"loudnorm=I=-18:TP=-1.5:LRA=14,afade=in:d=1.2,afade=out:st={Z - A - 2.5}:d=2.4", "-ar", "48000", "-c:v", "libx264", "-preset", "slow", "-crf", "20", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-shortest", "-movflags", "+faststart", str(out)], check=True)
    for p in ps: p.unlink()
    print(out, out.stat().st_size // 1024, "KB", n / 25, "s")
