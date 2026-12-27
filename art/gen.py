#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""COLD NEON's data: the figure's points, the city, the lettering, the rain and the tables -> build/gen.h
   python3 art/gen.py          (from the project's folder; numpy, Pillow, scipy)"""
import math, wave
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.signal import fftconvolve
from scipy.ndimage import gaussian_filter
R = np.random.default_rng(2611)
out, sizes = ["/* made by art/gen.py */", "#include <stdint.h>"], {}


def arr(name, a, t):
    a = np.asarray(a).ravel()
    sizes[name] = a.size * {"int8_t": 1, "uint8_t": 1, "int16_t": 2, "uint16_t": 2, "int32_t": 4, "uint32_t": 4}[t]
    s = ",".join(map(str, a.tolist()))
    out.append(f"static const {t} {name}[{a.size}] = {{{s}}};")


# ------------------------------------------------------------------ the figure: head and shoulders, in points of light
import os
V = int(os.environ.get("FIGURE", "5"))         # which of the figures: 0 as in 0.7; 1 shoulders; 2 short hair; 3 short hair, lit from one side; 4 further off, down to the knee
U = 0.0045 if V == 4 else 0.00225              # a unit of an int8, in the model's own measure
CY = -0.115 if V == 4 else -0.40                                     # its middle, up and down
d = np.load("assets/figure_src.npz", allow_pickle=True)
P, N, B, REG = d["positions"].astype(float), d["surface_normals"].astype(float), d["brightness"].astype(float), d["regions"]
HAIR = d["hair_mask"] | np.isin(REG, (5, 6))
if V == 5:                                     # all of her, and she moves
    import sys as _s; _s.path.insert(0, "art"); import far
    far.head(P, N, B, REG); A = far.done(arr, out, d["positions"][REG == 3].mean(0)); out.append(f"#define FIGV 5\n#define EYES {int(os.environ.get('EYES', '3'))}\n#define HUE {int(os.environ.get('HUE', '1'))}")
else: exec(compile(open("art/near.py").read(), "art/near.py", "exec"))

# ------------------------------------------------------------------ the city she is projected into (art/city.py)
import os, sys as _s
_s.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../tools"))
import lz4blk


def pack(name, q, h=16):                                                     # bands of 16 rows, each by itself (15 to a picture)
    q = np.asarray(q).astype("uint8"); z, o = b"", []
    for y in range(0, len(q), h):
        b = q[y:y + h].tobytes(); c = lz4blk.compress(b); assert lz4blk.decompress(c) == b; o.append(len(z)); z += c
    assert len(z) < 65536, (name, len(z)); arr(name + "_Z", np.frombuffer(z, "uint8"), "uint8_t"); arr(name + "_ZO", o + [len(z)], "uint16_t")


# ------------------------------------------------------------------ the logo at the start: one picture with two sets of colours, the red light off and on; and for each colour what it is on (parts.png, art/box/logo.py), so that the parts can come one after the other
a, b, pt = (np.asarray(Image.open(f"assets/logo/{f}.png").convert("RGB").resize((240, 240), Image.LANCZOS)).reshape(-1, 3).astype(np.float32) for f in ("off", "on", "parts"))
z = np.concatenate([a, b, pt[:, 1:2] * .5], 1); cl = np.where(pt.max(1) < 24, 3, pt.argmax(1)); ix = np.zeros(len(z), int); mid, prt = [], []      # 0 the letters, 1 what trails behind them, 2 the light, 3 the floor and the sky
for c, n_ in ((0, 78), (1, 70), (2, 34), (3, 74)):
    q_ = z[cl == c].copy(); q_[:, 6] *= c == 1; r_ = np.random.default_rng(5); m_ = q_[r_.choice(len(q_), n_, replace=False)]
    for _ in range(24):
        k = np.concatenate([((v[:, None] - m_[None]) ** 2).sum(2).argmin(1) for v in np.array_split(q_, 8)])
        for i in range(n_):
            if (k == i).any(): m_[i] = q_[k == i].mean(0)
    o_ = np.argsort(m_[:, 3:6].sum(1)); ix[cl == c] = np.argsort(o_)[k] + len(mid); mid += list(m_[o_]); prt += [0 if c == 0 else 254 if c == 2 else 255 if c == 3 else int(np.clip((v * 2 - 51) * 200 / 204, 0, 200)) + 1 for v in m_[o_, 6]]
mid = np.array(mid); pack("LOGO", ix.reshape(240, 240)); arr("LOGO_PAL", np.round(np.concatenate([mid[:, :3], mid[:, 3:6]])).astype(int).ravel(), "uint8_t"); arr("LOGO_PRT", prt, "uint8_t")

n = "catwalk"
im = Image.open(f"build/{n}.png").convert("RGB"); fr = np.asarray(Image.open(f"build/{n}-front.png")) > 127; px_ = np.asarray(im); q = np.zeros((240, 240), int); pal = []
for side, off in ((~fr, 0), (fr, 64)):                                 # its colours from 64 on are of what stands in front of her (the few pixels that are lamps and signs count for more, so that they keep their own)
    z = px_[side]; f = z.astype(int); z = np.concatenate([z] + [z[(f.max(1) > 120) & (f.max(1) - f.min(1) > 70)]] * 8); z = z[:len(z) // 40 * 40]; p = Image.fromarray(z.reshape(-1, 40, 3)).quantize(colors=64, method=Image.Quantize.MEDIANCUT, kmeans=3, dither=Image.Dither.NONE); c = (p.getpalette() + [0] * 192)[:192]; pal += c
    C_ = np.array(c).reshape(64, 3); d2 = ((px_[side][:, None].astype(int) - C_[None]) ** 2).sum(2); q[side] = d2.argmin(1) + off
pack(n.upper(), q); arr(n.upper() + "_PAL", pal, "uint8_t")
fl = np.loadtxt("build/catwalk-flats.txt", dtype=int); arr("FLAT", fl, "uint8_t"); out.append(f"#define FLAT_N {len(fl)}\n#define FLATS {fl[-1][0] + 1}")
for n in ("catwalk",):                                                      # the light of somebody passing (art/city.py passing), and what is nearer than they are
    z = np.load(f"build/{n}-pass.npy"); z = z.reshape(11 * 120, 2, 120, 2).min((1, 3)); pack("PASS_" + n.upper(), z, 8);      # half as fine, the darkest of each four: it never spills over an edge
    arr("PASS_" + n.upper() + "_T", np.array([sum(int(z[q * 120 + b * 8:q * 120 + b * 8 + 8, x * 8:x * 8 + 8].any()) << x for x in range(15)) for q in range(11) for b in range(15)]), "uint16_t")
    arr("NEAR_" + n.upper(), np.packbits((np.asarray(Image.open(f"build/{n}-near.png")) > 127).ravel(), bitorder="little"), "uint8_t")
arr("TUBE", np.loadtxt("build/catwalk-tube.txt", dtype=int), "uint8_t")
arr("PATH", np.loadtxt("build/catwalk-path.txt", dtype=int), "int16_t")
arr("CATWALK_FRONT", np.packbits(fr.ravel(), bitorder="little"), "uint8_t")                    # a bit each: does something stand there, nearer than she is?
for n in ("catwalk",):
    bc = np.loadtxt(f"build/{n}-tops.txt", dtype=int).reshape(-1, 2); arr("BC_" + n.upper(), bc, "uint8_t"); out.append(f"#define BC_{n.upper()}_N {len(bc)}")

# ------------------------------------------------------------------ the lettering: Inter Tight, light, 4 bits a pixel
CH = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,.'-&abdijmsu/#:+%"
for name, size, wght in (("FS", 11, 500), ("FL", 19, 300)):
    f = ImageFont.truetype("assets/InterTight.ttf", size * 4)
    f.set_variation_by_axes([wght])
    asc, h = int(size * .98), int(size * 1.2) + 1
    bits, off, wid = [], [], []
    for c in CH:
        w = max(2, math.ceil(f.getlength(c) / 4))
        g = Image.new("L", (w * 4, h * 4))
        ImageDraw.Draw(g).text((0, asc * 4), c, 255, f, anchor="ls")
        a = np.asarray(g, float).reshape(h, 4, w, 4).mean((1, 3))
        a = np.round(np.clip(a / 255 * 1.15, 0, 1) * 15).astype(int)
        off.append(len(bits)); wid.append(w)
        bits += a.ravel().tolist()
    if len(bits) % 2:
        bits.append(0)
    b = np.array(bits)
    arr(name + "_BITS", b[::2] | b[1::2] << 4, "uint8_t"); arr(name + "_OFF", off, "uint16_t"); arr(name + "_W", wid, "uint8_t")
    out.append(f"#define {name}_H {h}")
out.append('static const char FCH[] = "' + CH + '";')

# ------------------------------------------------------------------ the rain and the city: IMA ADPCM, a head every 1024 samples
STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449,
        494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
        12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]
def tape(name, f):
    w = np.frombuffer(wave.open(f).readframes(10 ** 7), "<i2").astype(int)
    w = w[:len(w) // 1024 * 1024]
    p = i = 0
    heads, nib = [], []
    for k, s in enumerate(w):
        if k % 1024 == 0:
            heads += [p, i]
        e = s - p; c = 8 if e < 0 else 0; e = abs(e); st = STEP[i]; dq = st >> 3
        if e >= st: c |= 4; e -= st; dq += st
        if e >= st >> 1: c |= 2; e -= st >> 1; dq += st >> 1
        if e >= st >> 2: c |= 1; dq += st >> 2
        p = max(-32768, min(32767, p - dq if c & 8 else p + dq)); i = max(0, min(88, i + IDX[c & 7])); nib.append(c)
    nib = np.array(nib)
    arr(name, nib[::2] | nib[1::2] << 4, "uint8_t"); arr(name + "_HEAD", heads, "int16_t"); out.append(f"#define {name}_N {len(w)}")
tape("RAIN", "assets/rain.wav"); tape("TOWN", "assets/city.wav"); tape("CAR", "assets/car.wav"); tape("TRAIN", "assets/train.wav"); arr("IMA", STEP, "int16_t")

# ------------------------------------------------------------------ tables
arr("SIN", [round(32767 * math.sin(2 * math.pi * k / 1024)) for k in range(1025)], "int16_t")
arr("P2", [round(2 ** (k / 192) * 2 ** 30) for k in range(193)], "uint32_t")
arr("CUT", [round(32768 * (1 - math.exp(-2 * math.pi * min(15000, 8.1758 * 2 ** (n / 12)) / 44100))) for n in range(0, 141)], "uint16_t")
LEN = [1153, 1361, 1607, 1877, 2143, 2459, 2801, 3191]
arr("HLEN", LEN, "uint16_t")
arr("HG", [round(32768 * 10 ** (-3 * L / (22050 * (5.5 * (30 / 5.5) ** (k / 16))))) for k in range(17) for L in LEN], "uint16_t")
open("build/gen.h", "w").write("\n".join(out) + "\n")
print(f"figure {len(A)} points;", sum(sizes.values()), "bytes in all:", {k: v for k, v in sizes.items() if v > 3000})
