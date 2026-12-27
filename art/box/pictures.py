#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The renders as the pages use them, in the colors of the FM-1's screen: python3 art/box/pictures.py [FOLDER WITH THE PNGs]   -> docs/img/box/*.webp (needs Pillow and NumPy)

Taken from the firmware's own picture: the figure's blue #4594d3 with pink edges #eb699f, windows #d1c4ad, the red of the pages #ed5141. The logo (sl, icon) keeps its colors."""
import os, sys, pathlib
import numpy as np
from PIL import Image, ImageFilter
HERE = pathlib.Path(__file__).resolve().parent.parent.parent; S = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else HERE / "build/box/masters"; O = HERE / "docs/img/box"; O.mkdir(parents=True, exist_ok=True)
def ramp(x, a, b): return np.clip((x - a) / (b - a), 0, 1)
def grade(im, letters=False):
    al = im.getchannel("A") if im.mode == "RGBA" else None; a = np.asarray(im.convert("RGB")).astype(np.float32) / 255; mx, mn = a.max(-1), a.min(-1); d = mx - mn; e = np.where(d == 0, 1, d); r, g, b = a[..., 0], a[..., 1], a[..., 2]
    h = np.where(mx == r, (g - b) / e % 6, np.where(mx == g, (b - r) / e + 2, (r - g) / e + 4)) * 60; s = d / np.where(mx == 0, 1, mx); v = mx
    vio = ramp(h, 214, 226) * (1 - ramp(h, 268, 284)); pink = ramp(h, 268, 284) * (1 - ramp(h, 340, 348)); red = np.clip(ramp(h, 340, 348) + (1 - ramp(h, 38 if letters else 13, 46 if letters else 20)) * (h < 60), 0, 1); win = 0 if letters else ramp(h, 13, 20) * (1 - ramp(h, 48, 58))
    H, Q = h.copy(), s.copy()
    H = H * (1 - vio) + 207 * vio; Q = Q * (1 - vio) + np.minimum(1, s * 1.05) * vio                       # violet to the figure's blue
    H = np.where(pink > .5, 335, H); Q = Q * (1 - pink) + np.minimum(1, s * np.where(v > .35, 1.15, .5)) * pink                                    # its edges stay pink
    H = np.where(red > .5, (2 + np.where(h > 180, h - 360, h).clip(-15, 40) * .62).clip(0, 20) if letters else 5.5, H); Q = Q * (1 - red) + np.minimum(s, .8) * red                           # the red of the firmware's pages
    H = np.where(win > .5, 37, H) if not letters else H; Q = Q * (1 - win) + s * .55 * win                 # lamps and windows: warm white
    if not letters: dark = (1 - ramp(v, .30, .46)) * (1 - ramp(s, .55, .75)) * ((h > 268) | (h < 20)); H = np.where(dark > .5, 222, H); Q = Q * (1 - dark) + s * .5 * dark      # the ground in the dark: the screen's cool gray, not violet or brown
    c = v * Q; x = H / 60; k = c * (1 - np.abs(x % 2 - 1)); z = np.zeros_like(c); i = np.floor(x).astype(int) % 6; m = v - c
    o = np.stack([np.choose(i, [c, k, z, z, k, c]), np.choose(i, [k, c, c, k, z, z]), np.choose(i, [z, z, k, c, c, k])], -1) + m[..., None]
    o = Image.fromarray((o.clip(0, 1) * 255 + .5).astype("uint8"))
    if al: o.putalpha(al)
    return o
def crop(im, p=6): b = im.getchannel("A").point(lambda v: 255 if v > 6 else 0).getbbox(); return im.crop((max(0, b[0] - p), max(0, b[1] - p), min(im.width, b[2] + p), min(im.height, b[3] + p)))
def closer(im):                          # the two words of the one-line title closer together
    al = im.getchannel("A").point(lambda v: 255 if v > 6 else 0); e = [al.crop((x, 0, x + 1, im.height)).getbbox() is None for x in range(im.width)]; best, i = (0, 0), 0
    while i < len(e):
        j = i
        while j < len(e) and e[j]: j += 1
        best = max(best, (j - i, i)); i = max(j, i + 1)
    w, x = best; keep = int(im.height * .16)
    if w <= keep: return im
    o = Image.new("RGBA", (im.width - w + keep, im.height)); o.paste(im.crop((0, 0, x, im.height)), (0, 0)); o.paste(im.crop((x + w, 0, im.width, im.height)), (x + keep, 0)); return o
def out(n, w, q=84, cut=False, letters=False, f=None, last=None):
    if not (S / f"{n}.png").exists(): return print("not there:", n)
    im = Image.open(S / f"{n}.png"); im = im.convert("RGBA" if im.mode in ("RGBA", "LA", "PA") else "RGB")
    if im.mode == "RGBA" and im.getextrema()[3][0] == 255: im = im.convert("RGB")
    if cut: im = crop(im)
    if f: im = f(im)
    if w < 1: w = round(Image.open(S / f"{n}.png").width * w)
    im = grade(im.resize((w, round(w * im.height / im.width)), Image.LANCZOS), letters); im = last(im) if last else im; im.save(O / f"{n}.webp", quality=q, method=6); print(n, im.size, (O / f"{n}.webp").stat().st_size // 1024, "KB")
def lit(im):                             # the title: COLD has the fine lines of the hologram, NEON shines like the sign
    p = im.width // 24; q = Image.new("RGBA", (im.width + 2 * p, im.height + 2 * p)); q.paste(im, (p, p)); a = np.asarray(q).astype(np.float32); u = im.width / 1400; A = a[..., 3] / 255; y = np.arange(a.shape[0])[:, None]
    cold = np.clip((a[..., 2] - a[..., 0]) / 40, 0, 1) * A; hot = np.clip((a[..., 0] - a[..., 2]) / 90, 0, 1) * A; a[..., :3] *= (1 - np.where(y % (5 * u) < 1.6 * u, .20, 0) * cold)[..., None]; g = np.zeros(a.shape, np.float32)
    for m, c, ks in ((hot, (236, 64, 48), ((8, .5), (26, .5), (56, .4))), (cold, (60, 170, 226), ((6, .22), (22, .16)))):
        z = sum(np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r * u))).astype(np.float32) * k for r, k in ks) / 255; g[..., :3] += z[..., None] * np.array(c, np.float32); g[..., 3] += z
    e = np.minimum(np.minimum(np.arange(a.shape[1])[None], np.arange(a.shape[1])[::-1][None]), np.minimum(y, a.shape[0] - 1 - y)) / p; w = np.clip(g[..., 3], 0, .85) * np.clip(e * 1.4, 0, 1); c = g[..., :3] / np.maximum(g[..., 3], 1e-3)[..., None]; o = A + w * (1 - A)
    return Image.fromarray(np.dstack([(a[..., :3] * A[..., None] + c * (w * (1 - A))[..., None]) / np.maximum(o, 1e-3)[..., None], o * 255]).clip(0, 255).astype(np.uint8))
def sgi():                               # chrome headings, all at one scale (their pictures are 1.75 letters high); objects; the granite of the panels, which repeats without a seam
    for f in sorted(S.glob("h_*.png")):
        im = Image.open(f).convert("RGBA"); b = im.getchannel("A").point(lambda v: 255 if v > 6 else 0).getbbox(); im = im.crop((max(0, b[0] - 6), 0, min(im.width, b[2] + 6), im.height)); im = grade(im.resize((round(im.width * 144 / im.height), 144), Image.LANCZOS), True); im.save(O / f"{f.stem}.webp", quality=88, method=6); print(f.stem, im.size, (O / f"{f.stem}.webp").stat().st_size // 1024, "KB")
    for f in sorted(S.glob("o_*.png")):
        im = crop(Image.open(f).convert("RGBA"), 4); n = max(im.size); q = Image.new("RGBA", (n, n)); q.paste(im, ((n - im.width) // 2, (n - im.height) // 2)); q = grade(q.resize((360, 360), Image.LANCZOS), True); q.save(O / f"{f.stem}.webp", quality=86, method=6); print(f.stem, (O / f"{f.stem}.webp").stat().st_size // 1024, "KB")
    n = 384; r = np.random.default_rng(4); k = np.hypot(*np.meshgrid(np.fft.fftfreq(n) * n, np.fft.fftfreq(n) * n)); g = lambda lo, hi: (lambda z: (z - z.mean()) / z.std())(np.fft.ifft2(np.fft.fft2(r.normal(size=(n, n))) * np.exp(-((k - lo) / hi) ** 2)).real)
    a, b, c = g(60, 30), g(75, 35), g(12, 9); v = np.array([22., 34, 41])[None, None] * (1 + .05 * c + .05 * a)[..., None]; v += ramp(a, 1.3, 2.3)[..., None] * np.array([13., 19, 23]); v -= ramp(b, 1.2, 2.2)[..., None] * np.array([6., 9, 11])
    Image.fromarray(v.clip(0, 255).astype("uint8")).save(O / "stone.webp", quality=82, method=6); print("stone", (O / "stone.webp").stat().st_size // 1024, "KB")
if __name__ == "__main__":
    sgi()
    out("title", 1400, 88, True, True, None, lit); out("title1", 1600, 88, True, True, closer, lit)
    for n in (1, 2, 3, 4, 5, 8, 12): out(f"n_{n}", .6, 88, True, True)
    im = crop(Image.open(S / "slwet.png").convert("RGBA")); im.resize((420, round(420 * im.height / im.width)), Image.LANCZOS).save(O / "sl.webp", quality=90, method=6)      # the logo, cut out: no frame, no background
    out("end", 1920); q = Image.new("RGBA", (max(im.size),) * 2); q.paste(im, ((q.width - im.width) // 2, (q.height - im.height) // 2)); q.resize((128, 128), Image.LANCZOS).save(O / "icon.png", optimize=True); out("hero", 1920); out("cut", 1400, 86); out("cutr", 1400, 86); out("top", 1600, 88, True); out("figure", 460, 80, True); out("street", 1650, 78); out("wide", 1920, 80); out("card", 1920)
    w = Image.open(O / "hero.webp").convert("RGB").crop((0, 0, 1920, 1008)).resize((1200, 630), Image.LANCZOS); t = Image.open(O / "title.webp"); t = t.resize((500, round(500 * t.height / t.width)), Image.LANCZOS); w.paste(t, (26, 14), t); w.save(O / "share.jpg", quality=86); print("share", (O / "share.jpg").stat().st_size // 1024, "KB")      # the picture of a shared link
