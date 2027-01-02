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
_s.path.insert(0, "art"); import packing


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
assert q.max() < 128 and ((q >> 6) == fr).all()                            # (so the picture itself says what stands before her: src/pic.c front)
pack(n.upper(), q); arr(n.upper() + "_PAL", pal, "uint8_t")
fl = np.loadtxt("build/catwalk-flats.txt", dtype=int); arr("FLAT", fl, "uint8_t"); out.append(f"#define FLAT_N {len(fl)}\n#define FLATS {fl[-1][0] + 1}")
for n in ("catwalk",):                                                      # the light of somebody passing (art/city.py passing), and what is nearer than they are
    z = np.load(f"build/{n}-pass.npy"); z = z.reshape(11 * 120, 2, 120, 2).min((1, 3))      # half as fine, the darkest of each four: it never spills over an edge
    for m, v, t in zip(("Z", "ZO", "T", "F", "K"), packing.light(z), ("uint8_t", "uint16_t", "uint16_t", "uint16_t", "uint8_t")): arr(f"PASS_{n.upper()}_{m}", v, t)
    ne, at_ = np.asarray(Image.open(f"build/{n}-near.png")) > 127, np.zeros((240, 240), bool)      # what is nearer than they are is what is nearer than she is, but for a few pixels, wherever they can be (src/pic.c craft_at: 20 to each side, 14 up and down)
    for cx in range(-80, 321):
        cy = 54 + (cx - 120) ** 2 // 900; at_[max(0, cy - 14):cy + 15, max(0, cx - 20):max(0, cx + 21)] = True
    yy, xx = np.nonzero((ne != fr) & at_); assert 0 < len(xx) <= 12; arr("NEAR_X", yy * 240 + xx, "uint16_t"); out.append(f"#define NEAR_XN {len(xx)}\n#define NEAR_XM 0x{sum(1 << int(b) for b in set(xx & 31)):X}u")
arr("TUBE", np.loadtxt("build/catwalk-tube.txt", dtype=int), "uint8_t")
arr("PATH", np.loadtxt("build/catwalk-path.txt", dtype=int), "int16_t")
for n in ("catwalk",):
    bc = np.loadtxt(f"build/{n}-tops.txt", dtype=int).reshape(-1, 2); arr("BC_" + n.upper(), bc, "uint8_t"); out.append(f"#define BC_{n.upper()}_N {len(bc)}")

# ------------------------------------------------------------------ the lettering: Inter Tight, light, 4 bits a pixel
CH = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,.'-&abdijmsu/#:+%?"
for name, size, wght in (("FS", 11, 500), ("FL", 19, 300)):
    f = ImageFont.truetype("assets/InterTight.ttf", size * 4)
    f.set_variation_by_axes([wght])
    asc, h = int(size * .98), int(size * 1.2) + 1
    bits, off, wid, top = [], [], [], []
    for c in CH:
        w = max(2, math.ceil(f.getlength(c) / 4))
        g = Image.new("L", (w * 4, h * 4))
        ImageDraw.Draw(g).text((0, asc * 4), c, 255, f, anchor="ls")
        a = np.asarray(g, float).reshape(h, 4, w, 4).mean((1, 3))
        a = np.round(np.clip(a / 255 * 1.15, 0, 1) * 15).astype(int)
        r_ = np.flatnonzero(a.any(1)); r_ = (int(r_[0]), int(r_[-1]) + 1) if len(r_) else (0, 0); a = a[r_[0]:r_[1]]      # (only the rows that have anything; the first of them)
        off.append(len(bits)); wid.append(w); top.append(r_[0])
        bits += a.ravel().tolist()
    if len(bits) % 2:
        bits.append(0)
    b = np.array(bits)
    arr(name + "_BITS", b[::2] | b[1::2] << 4, "uint8_t"); arr(name + "_OFF", off + [off[-1] + a.size], "uint16_t"); arr(name + "_TOP", top, "uint8_t"); arr(name + "_W", wid, "uint8_t")
    out.append(f"#define {name}_H {h}")
out.append('static const char FCH[] = "' + CH + '";')

# ------------------------------------------------------------------ the rain and the city: IMA ADPCM. Where a recording is only played on and on, what the next step starts from is what the last one left; the city jumps, so it has a head every 1024 samples
STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449,
        494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
        12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]
def adpcm(f):
    """a recording -> its codes, and what each of them starts from"""
    w = np.frombuffer(wave.open(f).readframes(10 ** 7), "<i2").astype(int)
    w = w[:len(w) // 1024 * 1024]
    p = i = 0
    P, I, nib = [], [], []
    for s in w.tolist():
        P.append(p); I.append(i)
        e = s - p; c = 8 if e < 0 else 0; e = abs(e); st = STEP[i]; dq = st >> 3
        if e >= st: c |= 4; e -= st; dq += st
        if e >= st >> 1: c |= 2; e -= st >> 1; dq += st >> 1
        if e >= st >> 2: c |= 1; dq += st >> 2
        p = max(-32768, min(32767, p - dq if c & 8 else p + dq)); i = max(0, min(88, i + IDX[c & 7])); nib.append(c)
    return np.array(nib), P, I
# The codes are kept packed, without loss: a code is written in 2 to 7 bits, by what is likely after the two before it. Those two (the last one * 16 + the one before it) pick one of four
# tables (TAPE_C, two bits each: 256 for the rain, 256 for the rest); a table is the length of each code's word (TAPE_L), from which the words follow: the short ones first, then in order
def lengths(h, most=7):
    """how long the words have to be, for codes seen h times (package-merge)"""
    it = sorted((max(1, int(n)), (k,)) for k, n in enumerate(h)); pk = it
    for _ in range(most - 1): pk = sorted(it + [(pk[j][0] + pk[j + 1][0], pk[j][1] + pk[j + 1][1]) for j in range(0, len(pk) - 1, 2)])
    l = [0] * len(h)
    for _, w in pk[:2 * len(h) - 2]:
        for k in w: l[k] += 1
    return np.array(l)
def before(c): return np.r_[0, c[:-1]] * 16 + np.r_[0, 0, c[:-2]]
def tables(h):
    """h: how often each code came after each of the 512 -> which table for each of them, and the tables"""
    sg, q = np.r_[np.arange(1, 17, 2), -np.arange(1, 17, 2)], np.r_[[10] * 4, 12, 15, 18, 22][np.arange(16) % 8]
    e = np.tile(np.array([sg[a] * 600 // q[a] - sg[b] * 6000 // (q[a] * q[b]) for a in range(16) for b in range(16)]), 2)      # where to begin: by the step that is likely next
    o = np.argsort(e, kind="stable"); n = np.cumsum(h.sum(1)[o]); t = np.zeros(512, int); t[o] = np.minimum(3, n * 4 // (n[-1] + 1))
    while True:
        L = np.stack([lengths(h[t == k].sum(0)) for k in range(4)]); u = (h @ L.T).argmin(1)
        if (u == t).all(): return t, L
        t = u
TAPES = {n: adpcm(f"assets/{f}.wav") for n, f in (("RAIN", "rain"), ("TOWN", "city"), ("CAR", "car"), ("TRAIN", "train"))}
def after(n, c):
    w = before(c)
    if n == "TOWN": w[::1024] = 0; w[1::1024] &= 0xF0      # (the city can go on from every 1024: nothing was before)
    return w + (0 if n == "RAIN" else 256)
many = np.zeros((512, 16), int)
for n, (c, P, I) in TAPES.items(): np.add.at(many, (after(n, c), c), 1)
WHICH, LONG = tables(many)
WORD = np.zeros((4, 16), int)
for k in range(4):
    v = 0
    for l in range(1, 8):
        for c in range(16):
            if LONG[k][c] == l: WORD[k][c] = v >> 7 - l; v += 128 >> l
    assert v == 128
def tape(n, c, P, I):
    w = after(n, c); k = WHICH[w]; L, W = LONG[k, c].tolist(), WORD[k, c].tolist(); bits, at, heads = [], [], []; z = 0
    for j in range(len(c)):
        if n == "TOWN" and j % 1024 == 0: bits.append("0" * (-z % 16)); z += -z % 16; heads += [P[j], I[j], z >> 4]
        at.append(z); bits.append(format(W[j], f"0{L[j]}b")); z += L[j]
    b = "".join(bits); b += "0" * (-len(b) % 16 + 16)      # (one more: the reader is up to 16 ahead)
    arr(n, [int(b[j:j + 16], 2) for j in range(0, len(b), 16)], "uint16_t"); out.append(f"#define {n}_N {len(c)}")
    if n == "TOWN": arr("TOWN_HEAD", heads, "int16_t"); assert z >> 4 < 32768
    if n == "TOWN": k = len(c) * 3 // 8
    if n == "RAIN":                            # the right side begins in the middle, from nothing; at the next 1024 it is put right
        k = len(c) // 2; j = k // 1024 * 1024 + 1024; out.append(f"#define RAIN_AT {j}\n#define RAIN_P ({P[j]})\n#define RAIN_IX {I[j]}")
    if n in ("RAIN", "TOWN"): out.append(f"#define {n}_IN {k}\n#define {n}_BIT {at[k]}\n#define {n}_WAS {w[k] & 255}")      # where the right side begins
for n, a in TAPES.items(): tape(n, *a)
arr("TAPE_C", (WHICH.reshape(-1, 4) << [0, 2, 4, 6]).sum(1), "uint8_t"); arr("TAPE_L", LONG[:, ::2] | LONG[:, 1::2] << 4, "uint8_t"); arr("IMA", STEP, "int16_t")

# ------------------------------------------------------------------ tables
arr("SIN", [round(32767 * math.sin(2 * math.pi * k / 1024)) for k in range(1025)], "int16_t")
arr("P2", [round(2 ** (k / 192) * 2 ** 30) for k in range(193)], "uint32_t")
arr("CUT", [round(32768 * (1 - math.exp(-2 * math.pi * min(15000, 8.1758 * 2 ** (n / 12)) / 44100))) for n in range(0, 141)], "uint16_t")
LEN = [1153, 1361, 1607, 1877, 2143, 2459, 2801, 3191]
arr("HLEN", LEN, "uint16_t")
arr("HG", [round(32768 * 10 ** (-3 * L / (22050 * (5.5 * (30 / 5.5) ** (k / 16))))) for k in range(17) for L in LEN], "uint16_t")
open("build/gen.h", "w").write("\n".join(out) + "\n")
print(f"figure {len(A)} points;", sum(sizes.values()), "bytes in all:", {k: v for k, v in sizes.items() if v > 3000})
