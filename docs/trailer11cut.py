# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The trailer from its pictures: titles, the black, light from the flash, a little grain, and the song.
python3 docs/trailer11cut.py PICTURES OUT.mp4 [WIDTH] [STEP]     (STEP 2: every second picture, the rough version)"""
import os, pathlib, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
BAR = 3.184; LEAD = .5 + 2 * BAR; N = 2791; FPS = 25
SRC, OUT = pathlib.Path(sys.argv[1]), sys.argv[2]; W = int(sys.argv[3]) if len(sys.argv) > 3 else 1280; STEP = int(sys.argv[4]) if len(sys.argv) > 4 else 1; H = W * 9 // 16; K = W / 1280
F = pathlib.Path(sys.argv[5] if len(sys.argv) > 5 else "build/fonts"); font = lambda w, px: ImageFont.truetype(str(F / f"it{w}.ttf"), max(6, round(px * K)))
SAY = [(4.0, 5.9, "New: the band plays your own chords", "The lowest keys start them"), (6.15, 7.9, "Play a melody over them", ""), (9.0, 10.9, "New: every key sound has its own volume", ""), (12.55, 13.95, "Press a chord", "to add it, up to eight"), (14.05, 14.95, "Each with its", "own instrument"), (15.15, 16.7, "Then play them", ""), (28.12, 29.28, "New: stay in one song", "For as long as you like")]
def spaced(d, xy, s, f, fill, sp):
    x, y = xy
    for c in s: d.text((x, y), c, font=f, fill=fill); x += d.textlength(c, font=f) + sp
    return x - sp
def wide(s, f, sp): d = ImageDraw.Draw(Image.new("L", (4, 4))); return sum(d.textlength(c, font=f) + sp for c in s) - sp
def layer(draw, blur=14, dark=.75):      # words, with a soft dark behind them so that they read on anything
    a = Image.new("L", (W, H)); draw(ImageDraw.Draw(a)); s = a.filter(ImageFilter.GaussianBlur(blur * K)).point(lambda v: min(255, int(v * 2.6 * dark))); return np.asarray(a, np.float32)[..., None] / 255, np.asarray(s, np.float32)[..., None] / 255
def small(a, b, mid=False):
    def go(d):
        y = .285 * H if mid else H - 118 * K if b else H - 92 * K; spaced(d, (64 * K, y), a, font(600, 36), 255, 0)
        if b: spaced(d, (64 * K, y + 44 * K), b, font(600, 36 if mid else 30), 255 if mid else 240, 0)
    t, d = layer(go, 16, .95); return t, np.maximum(d, 0 if mid else np.clip((np.arange(H) / H - .66) / .2, 0, 1)[:, None, None].astype(np.float32))      # (and the lower edge darker while they are there)
def centre(rows):
    def go(d):
        for s, w, px, sp, y in rows: f = font(w, px); spaced(d, ((W - wide(s, f, sp * K)) / 2, y * H), s, f, 255, sp * K)
    return layer(go, 26, .8)
def left(rows):
    def go(d):
        for s, w, px, sp, y in rows: spaced(d, (64 * K, y * H), s, font(w, px), 255, sp * K)
    return layer(go, 26, .8)
TITLE = [(2.4, 3.9, centre([("COLD NEON", 600, 92, 26, .36), ("1.1", 600, 66, 10, .53)]))]
TEXT = [(a, b, small(t, u, 12 < a < 15)) for a, b, t, u in SAY] + TITLE + [(31.0, 32.62, left([("COLD NEON 1.1", 600, 66, 14, .27), ("Free firmware for the M-VAVE FM-1", 600, 28, .6, .405), ("standbylight.github.io/cold-neon", 300, 26, .6, .465)]))]
DX, DY_ = .568, .580; DEV = np.exp(-(((np.mgrid[0:H, 0:W][1] / W - DX) / .13) ** 2 + ((np.mgrid[0:H, 0:W][0] / H - DY_) / .20) ** 2))[..., None].astype(np.float32)
edge = lambda z, a, b, i=.16, o=.16: float(np.clip(min((z - a) / i, (b - z) / o), 0, 1))
sys.path.insert(0, str(pathlib.Path(__file__).parent)); from looks import LOOK; NAME = os.environ.get("LOOK", "plain"); AMOUNT = float(os.environ.get("AMOUNT", 1))
def over(a, k, z):      # the tape or the pattern lies over the street and the shop only, and is gone before we are in the screen
    q = (1 - float(np.clip((k - 286) / 36, 0, 1))) if k < 330 else 1. if 23.5 <= z < 24 or z >= 29.35 else 0.
    return LOOK[NAME](a, k, q * AMOUNT) if q > 0 and NAME != "plain" else a
rng = np.random.default_rng(1); G = [rng.normal(0, 1, (H, W, 1)).astype(np.float32) for _ in range(8)]; yy, xx = np.mgrid[0:H, 0:W]; V = (1 - .30 * np.clip(((xx / W - .5) ** 2 + (yy / H - .5) ** 2) * 2 - .12, 0, 1))[..., None].astype(np.float32)
p = subprocess.Popen(["ffmpeg", "-nostdin", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS / STEP), "-i", "-", "-f", "f32le", "-ar", "44100", "-ac", "2", "-i", "build/v11/trailer.f32", "-af", "alimiter=limit=0.89:level=0", "-c:v", "libx264", "-threads", "4", "-preset", "medium", "-crf", "22", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "224k", "-map_metadata", "-1", "-movflags", "+faststart", "-shortest", OUT], stdin=subprocess.PIPE) if not OUT.endswith(".png") else None
def picture(k):
    z = (k / FPS - LEAD) / BAR; f = SRC / f"{k:04d}.jpg"; a = np.zeros((H, W, 3), np.float32)
    if f.exists() and not 17.80 <= z < 17.985:
        im = Image.open(f).convert("RGB")
        if 322 <= k < 352:      # the city on the little screen melts into the lights behind the knobs
            u = (k - 322) / 30; u = u * u * (3 - 2 * u); g = SRC / f"{min(k, 330):04d}.jpg"; A = Image.open(g).convert("RGB").resize((W, H), Image.LANCZOS); m = 1 + .10 * max(0, k - 330) / 20; A = A.resize((int(W * m), int(H * m)), Image.BICUBIC).crop((int(W * (m - 1) / 2), int(H * (m - 1) / 2), int(W * (m - 1) / 2) + W, int(H * (m - 1) / 2) + H)).filter(ImageFilter.GaussianBlur(22 * K * u)); im = A if k <= 330 else Image.blend(A, im.resize((W, H), Image.LANCZOS), min(1, (k - 330) / 20) ** 1.3)
        a = np.asarray(im if im.size == (W, H) else im.resize((W, H), Image.LANCZOS), np.float32)
    a = over(a, k, z) * V * min(1, k / 20); a = a + G[k // STEP % 8] * (2.2 if a.any() else 0)
    if 17.985 <= z < 18.4: a = a * (1 + 1.3 * (1 - (z - 17.985) / .415) ** 3) + 46 * (1 - (z - 17.985) / .415) ** 4      # the flash
    if z > 30.9: q = min(1, (z - 30.9) / .6); q = q * q * (3 - 2 * q); a *= 1 - q * .80 * (1 - DEV)      # the last thing with a light on is the FM-1
    if z > 32.3: a *= max(0, 1 - (z - 32.3) / .4)
    s_ = lambda a_, b_, v: (lambda u: u * u * (3 - 2 * u))(min(1, max(0, (v - a_) / (b_ - a_)))); bar = int(round((H - W / 2.39) / 2 * max(1 - s_(11.4, 12.9, k / FPS), s_(29.5, 30.3, z), float(23.5 <= z < 24))))      # the walk is wide; the picture opens as we go into the screen, and closes again at the end
    if bar > 0: a[:bar] = 0; a[H - bar:] = 0
    for s, e, (t, d) in TEXT:
        q = edge(z, s, e)
        if q > 0: q = q * q * (3 - 2 * q); a = a * (1 - .70 * d * q); a = a * (1 - t * q) + np.array([238, 240, 242], np.float32) * t * q
    return np.clip(a, 0, 255).astype(np.uint8)
if p:
    for k in range(0, N, STEP): p.stdin.write(picture(k).tobytes())
    p.stdin.close(); p.wait(); print("done", OUT)
else:
    B = [float(q) for q in sys.argv[6:]]; o = Image.new("RGB", (W * 3, H * ((len(B) + 2) // 3)))
    for i, z in enumerate(B): k = int((LEAD + z * BAR) * FPS) // STEP * STEP; o.paste(Image.fromarray(picture(k)), (i % 3 * W, i // 3 * H))
    o.save(OUT)
