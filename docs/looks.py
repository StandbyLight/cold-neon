# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""Two looks that go over a finished picture: an old video tape, or a few colors in a fine pattern. look(a, name, k, amount): a is H x W x 3, 0..255"""
import numpy as np
from PIL import Image
B = np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]], np.float32) / 16 - .47
def sm(a, n):      # a soft average of 2n+1 along a row
    if n < 1: return a
    p = np.pad(a, ((0, 0), (n + 1, n), (0, 0)), mode="edge"); c = np.cumsum(p, 1, dtype=np.float64); return ((c[:, 2 * n + 1:] - c[:, :-2 * n - 1]) / (2 * n + 1)).astype(np.float32)
def vhs(a, k, q=1.):
    H, W = a.shape[:2]; u = W / 640; r = np.random.default_rng(k); y = a @ np.array([.299, .587, .114], np.float32); c = a - y[..., None]
    y = sm(y[..., None], round(1 * u))[..., 0]; y = y + .55 * (y - sm(y[..., None], round(3 * u))[..., 0])                         # a tape is soft, and the recorder sharpens it again: pale edges
    c = np.roll(sm(sm(c, round(5 * u)), round(4 * u)), round(3 * u), 1) * 1.12                                                       # color is much softer than light, and late
    o = y[..., None] + c; ln = max(1, H // 240); rows = H // ln + 1; j = (r.normal(0, .30, rows) + .9 * np.sin(np.arange(rows) * .021 + k * .11)) * u * .5; j[-7:] += np.linspace(0, 11, 7) * u * (1 + .3 * np.sin(k))      # lines that don't start at the same place; the foot of the picture tears
    idx = (np.arange(W)[None] - np.round(np.repeat(j, ln)[:H])[:, None].astype(int)) % W; o = o[np.arange(H)[:, None], idx]
    o *= np.where((np.arange(H) // ln) % 2 == 0, 1.06, .95)[:, None, None].astype(np.float32); n = np.repeat(np.repeat(r.normal(0, 3.2, (rows, W // (2 * ln) + 1)), ln, 0)[:H], 2 * ln, 1)[:, :W]; o = o + n[..., None].astype(np.float32)
    if r.random() < .05: y0 = int(r.uniform(.05, .95) * H); x0 = int(r.uniform(0, .7) * W); o[y0:y0 + ln, x0:x0 + int(r.uniform(.03, .2) * W)] += 70      # a speck of missing tape
    o = (o - 9) * 1.06; return a * (1 - q) + o * q
def dither(a, k, q=1., px=None, lev=10):
    H, W = a.shape[:2]; px = px or max(1, W // 426); h, w = H // px, W // px; s = np.asarray(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).resize((w, h), Image.BOX), np.float32); g = (np.clip(s, 0, 255) / 255) ** .60; t = np.tile(B, (h // 4 + 1, w // 4 + 1))[:h, :w, None]; g = np.clip(np.round(g * lev + t), 0, lev) / lev; o = (g ** (1 / .60) * 255).repeat(px, 0).repeat(px, 1); e = np.zeros_like(a); e[:o.shape[0], :o.shape[1]] = o[:H, :W]
    if o.shape[0] < H: e[o.shape[0]:] = e[o.shape[0] - 1]
    if o.shape[1] < W: e[:, o.shape[1]:] = e[:, o.shape[1] - 1:o.shape[1]]
    return a * (1 - q) + e * q
def tape(a, k, q=1.):      # on top of everything: lines, a slow band of noise that climbs, blacks that aren't quite black, edges of color
    H, W = a.shape[:2]; u = W / 640; r = np.random.default_rng(k + 9000); d = max(1, round(1.6 * u)); o = a.copy(); o[..., 0] = np.roll(a[..., 0], d, 1); o[..., 2] = np.roll(a[..., 2], -d, 1); o = .55 * o + .45 * a; ln = max(1, H // 240); rows = H // ln + 1; y = np.arange(H) / H
    c_ = k * .0065 % 4; band = np.exp(-((y - 1.15 + c_) / .035) ** 2)[:, None] * (c_ < 1.3)      # one torn line climbs through, then none for a good while
    n = np.repeat(np.repeat(r.normal(0, 1, (rows, W // (3 * ln) + 1)), ln, 0)[:H], 3 * ln, 1)[:, :W]; o = o + (n * (2.5 + 15 * band))[..., None] + 5 * band[..., None]; s = np.round(band[:, 0] * 5 * u * np.repeat(r.normal(0, 1, rows), ln)[:H]).astype(int); o = o[np.arange(H)[:, None], (np.arange(W)[None] - s[:, None]) % W]; o *= np.where((np.arange(H) // ln) % 2 == 0, 1.05, .90)[:, None, None]; return a * (1 - q) + np.clip(o - 2, 0, 255).astype(np.float32) * q
LOOK = {"plain": lambda a, k, q: a, "vhs": vhs, "dither": dither, "both": lambda a, k, q: tape(vhs(dither(a, k, q, max(2, round(a.shape[1] / 420)), 7), k, q), k, q * .6),
        "strong": lambda a, k, q: tape(dither(vhs(a, k, q), k, q, max(2, round(a.shape[1] / 340)), 6), k, q)}
if __name__ == "__main__":
    import sys
    fs = sys.argv[2:]; W, H = 960, 540; o = Image.new("RGB", (W * 3, H * len(fs)))
    for j, f in enumerate(fs):
        a = np.asarray(Image.open(f).convert("RGB").resize((W, H), Image.LANCZOS), np.float32)
        for i, n in enumerate(("plain", "vhs", "dither")): o.paste(Image.fromarray(np.clip(LOOK[n](a, 7 + j, 1.), 0, 255).astype(np.uint8)), (i * W, j * H))
    o.save(sys.argv[1])
