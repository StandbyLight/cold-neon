#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The two cities she is projected into, as pictures of 240 x 240 -> build/over.png (from high up), build/street.png (down in it)
   python3 art/city.py [over|street]     Boxes, windows, haze and wet ground, a ray for each of nine points in a pixel; numpy only."""
import math, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
import os; os.makedirs("build", exist_ok=True)      # (nothing is there yet in a fresh copy)
W, SS = 240, 3
f32 = np.float32
AMB, WHT, TEA, RED, VIO = [np.array(c, f32) for c in ((1, .50, .16), (1, .82, .60), (.16, .72, .80), (1, .10, .05), (.50, .30, 1))]


def hsh(*a):
    h = np.zeros(np.broadcast(*a).shape, np.uint32) + np.uint32(2166136261)
    for v in a:
        h = (h ^ np.asarray(v).astype(np.int64).astype(np.uint32)) * np.uint32(16777619)
        h ^= h >> np.uint32(13); h *= np.uint32(0x5bd1e995); h ^= h >> np.uint32(15)
    return (h & np.uint32(0xFFFFFF)).astype(f32) / f32(0x1000000)


def noise(a, b, k):
    """smooth, 0..1, a lump for each whole step of a and b"""
    i, j = np.floor(a), np.floor(b); u, v = a - i, b - j; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    return (hsh(i, j, k) * (1 - u) + hsh(i + 1, j, k) * u) * (1 - v) + (hsh(i, j + 1, k) * (1 - u) + hsh(i + 1, j + 1, k) * u) * v


def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


class City:
    def __init__(s, seed):
        s.r = np.random.default_rng(seed); s.b = []      # x0 y0 z0 x1 y1 z1, lit share, colour, kind (0 windows, 1 a sign: all light, 2 dark metal), strength

    def box(s, x0, z0, x1, z1, y0, y1, lit, col, kind=0, st=1.0):
        s.b.append((min(x0, x1), y0, min(z0, z1), max(x0, x1), y1, max(z0, z1), lit, col, kind, st))

    def tower(s, x, z, w, d, h, lit=None, col=None, steps=None):
        r = s.r; lit = r.uniform(.10, .42) if lit is None else lit
        col = [AMB, WHT, WHT, TEA][r.integers(4)] if col is None else col
        n = r.integers(1, 4) if steps is None else steps; y = 0; ww, dd = w, d
        for k in range(n):
            y1 = h * (1 - (n - 1 - k) * r.uniform(.16, .30)) if k < n - 1 else h
            s.box(x - ww / 2, z - dd / 2, x + ww / 2, z + dd / 2, y, y1, lit, col); y = y1
            ww *= r.uniform(.62, .85); dd *= r.uniform(.62, .85)
        if r.random() < .55:
            s.box(x - .7, z - .7, x + .7, z + .7, h, h * r.uniform(1.06, 1.22), 0, WHT, 2)
        if r.random() < .22:                              # a line of light up one corner
            c = [TEA, AMB, RED, VIO][r.integers(4)]; e = 1.1
            s.box(x - w / 2 - .4, z - d / 2 - .4, x - w / 2 + e, z - d / 2 + e, h * .25, h * .97, 1, c, 1, 1.3)

    near = 0; deck = -1; lamps = ()                        # (catwalk: nearer than this things are looked at closely; which box is walked on; lamps with a place of their own)
    view = None                                            # (the camera's: where a point is in the picture, for the first rays)

    def trace(s, o, d, far=6000):
        """nearest hit: t, which box, normal axis"""
        n = len(d); t = np.full(n, far, f32); which = np.full(n, -1, np.int32); ax = np.zeros(n, np.int8); inv = 1 / np.where(np.abs(d) < 1e-6, 1e-6, d)
        N = W * SS; first = s.view is not None and n == N * N; idx = np.arange(n).reshape(N, N) if first else None
        for i, b in enumerate(s.b):
            j = slice(None)
            if first:
                q = [s.view((b[x], b[y], b[z])) for x in (0, 3) for y in (1, 4) for z in (2, 5)]
                if max(v[2] for v in q) < .1: continue
                if min(v[2] for v in q) > .1:
                    u0, u1, v0, v1 = [int(np.clip(v, 0, N)) for v in (min(v[0] for v in q) * SS - 2, max(v[0] for v in q) * SS + 3, min(v[1] for v in q) * SS - 2, max(v[1] for v in q) * SS + 3)]
                    if u0 >= u1 or v0 >= v1: continue
                    j = idx[v0:v1, u0:u1].ravel()
            a = (np.array(b[:3], f32) - o[j]) * inv[j]; c = (np.array(b[3:6], f32) - o[j]) * inv[j]
            lo, hi = np.minimum(a, c), np.maximum(a, c); k = lo.argmax(1); t0 = lo.max(1); t1 = hi.min(1)
            m = (t0 < t1) & (t0 > .01) & (t0 < t[j]); jj = np.flatnonzero(m) if isinstance(j, slice) else j[m]; t[jj] = t0[m]; which[jj] = i; ax[jj] = k[m]
        return t, which, ax

    def shade(s, o, d, sky, haze, dens, ground=True, deep=0):
        t, wh, ax = s.trace(o, d); col = sky(d)
        g = np.where((d[:, 1] < -1e-5), -o[:, 1] / np.minimum(d[:, 1], -1e-5), 1e9)
        gm = (g < t) & (g < 5000); t = np.where(gm, g, t); wh = np.where(gm, -2, wh); p = o + d * t[:, None]
        m = wh >= 0
        if m.any():
            B = np.array([b[:6] + (b[6], b[8], b[9]) for b in s.b], f32); C = np.array([b[7] for b in s.b], f32)
            w = wh[m]; q = p[m]; a = ax[m]; b = B[w]
            u = np.where(a == 0, q[:, 2] - b[:, 2], q[:, 0] - b[:, 0]); v = q[:, 1]
            cw, ch = s.cell; iu, iv = np.floor(u / cw), np.floor(v / ch); fu, fv = u / cw - iu, v / ch - iv
            floor_ = hsh(w, iv, 7); on = hsh(w, iu, iv, a) < b[:, 6] * np.where(floor_ < .16, 2.6, np.where(floor_ > .8, .25, 1))
            inside = (fu > .16) & (fu < .84) & (fv > .22) & (fv < .80)
            L = np.where(on & inside, .25 + 1.5 * hsh(w, iu, iv, 5) ** 3, 0)
            base = np.where(a == 0, .030, .018)[:, None] * np.array([.62, .92, 1.15], f32)
            base = base * (1 + .5 * (hsh(w, 3) - .5))[:, None] + np.where(a == 1, .012, 0)[:, None]
            c = base + (L * (a != 1))[:, None] * (C[w] * .85 + hsh(w, iu, iv, 9)[:, None] * .15) * s.win
            c += np.exp(-np.maximum(v, 0) / s.streetglow)[:, None] * np.array([.16, .070, .022], f32) * s.sg          # the street's light climbs the walls
            sg = b[:, 7] == 1
            if sg.any():                                    # signs: bars and blocks, no writing anybody could read
                bx = np.floor(u / s.scell); by = np.floor(v / s.scell); k = hsh(w, bx, by)
                c[sg] = (C[w] * b[:, 8:9] * (.45 + .75 * (k > .42))[:, None])[sg]
            dk = b[:, 7] == 2; c[dk] = np.array([.010, .014, .018], f32)
            if s.near and deep == 0:
                j = np.flatnonzero((t[m] < s.near) & ~sg); mul, add = s.close(w[j], a[j], q[j], u[j], v[j], t[m][j], dk[j], inside[j], fu[j], fv[j]); lum = np.ones((len(c), 3), f32); fade = step(s.near, s.near - 12, t[m][j])[:, None]
                c[j] = c[j] * (1 + (mul - 1) * fade) + add * fade; lum[j] = 1 + (mul * 1.35 - 1) * fade; s.alb = np.ones((len(t), 3), f32); s.alb[m] = lum
                i = np.flatnonzero((w == s.deck) & (a == 1))
                if len(i): c[i], s.alb[np.flatnonzero(m)[i]] = s.walked(q[i], d[m][i], t[m][i], sky, haze, dens)
            col[m] = c
        if gm.any():
            q = p[gm]; dd = d[gm]
            if ground and deep == 0:
                rs = np.random.default_rng(3); sc = s.rough
                nx = (np.sin(q[:, 0] * 1.9 + np.sin(q[:, 2] * .7) * 2) * .35 + rs.normal(0, 1, len(q))) * sc * .30; nz = rs.normal(0, 1, len(q)) * sc
                rd = dd * np.array([1, -1, 1], f32); rd = rd + np.stack([nx, np.abs(nz) * .4, nz], 1).astype(f32) * np.abs(rd[:, 1:2]).clip(.02, 1)
                rd[:, 1] = np.maximum(rd[:, 1], .003); rd /= np.linalg.norm(rd, axis=1, keepdims=True)
                rf = s.shade(q + np.array([0, .02, 0], f32), rd.astype(f32), sky, haze, dens, False, 1)
                pud = .5 + .5 * np.sin(q[:, 0] * .33 + 2 * np.sin(q[:, 2] * .11)) * np.sin(q[:, 2] * .21 + 1)
                c = rf * (s.wet * (.55 + .6 * pud))[:, None] + np.array([.008, .009, .012], f32)
            else:
                c = np.tile(np.array([.010, .010, .012], f32), (len(q), 1))
            if s.lanes is not None:
                c = c + s.lanes(q)
            col[gm] = c
        if s.view is not None and len(d) == (W * SS) ** 2: s.depth = t; s.which = wh; s.at = p; s.face = ax; s.dir = d
        hit = wh != -1; ht = p[:, 1]; fo = 1 - np.exp(-t * dens * (.30 + .70 * step(14, 58, t) if s.near else 1))
        hz = haze(d, np.where(hit, ht, 0)); return np.where(hit[:, None], col * (1 - fo[:, None]) + hz * fo[:, None], col)


def close(s, w, a, q, u, v, t, metal, inside, fu, fv):
    """what is near is not clean: plates and their seams, soot that has run down, rust, a lighter edge where hands and feet have been. -> how much of its light is left, and what is added"""
    side = np.where(a == 0, q[:, 2], q[:, 0]); cw, ch = s.cell; one = np.array([1, 1, 1], f32); k = w % 977
    lump = noise(side * .55 + k, v * .45, 31) * .6 + noise(side * 1.7 + k, v * 1.5, 32) * .4; run = noise(side * 1.5 + k, v * .10, 33); soot = 1 - .72 * step(.46, .80, run) * step(.2, .6, lump + .15)
    row = np.floor(v / ch); wide = np.where(hsh(row, w, 36) < .5, 2.0, 1.0); pl = np.floor(u / cw / wide) + 64 * row; pu, pv = (u / cw / wide) % 1, (v / ch) % 1; seam = 1 - .55 * ((pu < .035 / wide) | (pv < .045)); lit_edge = 1 + .30 * ((pv > .955) & (pv < .99))
    wall = (.30 + .95 * lump) * soot * seam * lit_edge * (.72 + .40 * hsh(w, pl, 34)) * np.where(inside, .42, 1) * np.where(~inside & (fu > .10) & (fu < .90) & (fv > .14) & (fv < .22), 1.35, 1)      # (the glass is dark; under it a sill)
    iron = (.45 + .9 * lump) * (1 - .5 * step(.5, .8, run)) * np.where(a == 1, 1.9, 1)
    m = np.where(metal, iron, wall * .92)[:, None] * one; rust = step(.68, .90, noise(side * .9 + k, v * .7, 35)) * step(.40, .7, run)
    return m.astype(f32), (rust[:, None] * np.array([.017, .0062, .0028], f32) * np.where(metal, 1.2, .7)[:, None]).astype(f32)


def walked(s, q, d, t, sky, haze, dens):
    """the walkway: plates of tread metal and of grating by turns, worn where one walks, wet: the lights stand in the puddles"""
    x, z = q[:, 0], q[:, 2]; fine = np.clip(1.25 - t / 15, .12, 1); part = np.floor(z / 2.4); pz = z / 2.4 - part; grate = hsh(part, 41) < .58
    bx, bz = (x / .125) % 1, (z / .42) % 1; hole = ((bx > .34) & (bz > .16)).astype(f32); rod = np.where(grate, (1.0 - .72 * hole * fine - .42 * (1 - fine)) * .82, 1)
    tx, tz = np.floor(x / .16), np.floor(z / .30); dia = (np.abs((x / .16) % 1 - .5) * 2 + np.abs((z / .30) % 1 - .5) * 2 < .62) & ((tx + tz) % 2 == 0); tread = np.where(~grate, 1 + .75 * dia * fine, 1)
    seam = 1 - .7 * ((pz < .03) | (np.abs(np.abs(x) - 1.38) < .025)); bolt = 1 + 1.2 * ((np.abs(pz - .07) < .018) & (np.abs((x / .46) % 1 - .5) < .09)); lump = noise(x * 1.4, z * .8, 42) * .55 + noise(x * 5, z * 3, 43) * .45
    worn = 1 + .55 * np.exp(-((x - .55) / .42) ** 2); m = rod * tread * seam * bolt * (.40 + 1.0 * lump) * worn; c = m[:, None] * np.array([.0125, .0185, .0235], f32) + (step(.62, .8, noise(x * 1.1, z * .6, 44)) * .8)[:, None] * np.array([.012, .0045, .002], f32)
    c += (np.where(grate, hole * fine, 0) * .5)[:, None] * np.array([.014, .004, .010], f32)                              # through the grating: the red haze of the levels under it
    edge = (np.abs(x) > 1.41) & (np.abs(x) < 1.56); hz_ = ((x + z) / .5) % 1 < .5; c = np.where((edge & hz_ & (lump > .50))[:, None], np.array([.024, .0155, .0045], f32) * (.3 + lump)[:, None], c)      # what is left of the paint along its edge
    pud = step(.50, .60, noise(x * .95 + 3, z * .42, 45) * .72 + noise(x * 3, z * 1.6, 46) * .28) * np.where(grate, .35, 1); film = .20 + .80 * pud; rs = np.random.default_rng(4); ro = (.012 + .05 * (1 - pud)).astype(f32)
    r = d * np.array([1, -1, 1], f32); r = r + np.stack([rs.normal(0, 1, len(x)) * ro * .7, np.abs(rs.normal(0, 1, len(x))) * ro, rs.normal(0, 1, len(x)) * ro], 1); r[:, 1] = np.maximum(r[:, 1], .004); r = (r / np.linalg.norm(r, axis=1, keepdims=True)).astype(f32)
    rf = s.shade(q + np.array([0, .02, 0], f32), r, sky, haze, dens, False, 1); fr = .10 + .75 * (1 - np.clip(-d[:, 1], 0, 1)) ** 2.2
    return (c * (1 - .45 * pud[:, None]) + rf * (film * fr * np.where(grate, 1 - .7 * hole * fine, 1))[:, None]).astype(f32), (np.clip(m * .8 + pud * .9, 0, 2.2)[:, None] * np.ones(3, f32)).astype(f32)


City.close, City.walked = close, walked


def by_lamps(c):
    """the lamps on the near walls: what each falls on, with shadows"""
    N = W * SS; pick = np.arange(N * N).reshape(N, N)[1::SS, 1::SS].ravel(); p, d, wh, ax = c.at[pick], c.dir[pick], c.which[pick], c.face[pick].astype(int); n = np.zeros_like(p); i = np.arange(len(p)); n[i, ax] = -np.sign(d[i, ax]); ok = (wh >= 0) & (c.depth[pick] < 75); out = np.zeros((len(p), 3), f32); view, c.view = c.view, None
    for L, col, pw in c.lamps:
        v = np.array(L, f32) - p; r = np.linalg.norm(v, axis=1); v /= np.maximum(r, .01)[:, None]; lam = ((v * n).sum(1).clip(0) * .85 + .15) * ok * pw / (r * r + .5); j = np.flatnonzero(lam > .004)
        if len(j): t, _, _ = c.trace((p[j] + n[j] * .03).astype(f32), np.where(np.abs(v[j]) < 1e-5, 1e-5, v[j]).astype(f32)); lam[j] *= np.where(t > r[j] - .45, 1, .10)
        out += lam[:, None] * np.array(col, f32)
    c.view = view; return out.reshape(W, W, 3)


def render(c, eye, look, fov, sky, haze, dens, name, post, near=0):
    N = W * SS; y, x = np.mgrid[0:N, 0:N].astype(f32); r = np.random.default_rng(1)
    x += r.random(x.shape, f32); y += r.random(y.shape, f32); k = math.tan(math.radians(fov) / 2)
    f = np.array(look, f32) - np.array(eye, f32); f /= np.linalg.norm(f); rt = np.cross(np.array([0, 1, 0], f32), f); rt /= np.linalg.norm(rt); up = np.cross(f, rt)
    d = f + ((x / N * 2 - 1) * k)[..., None] * rt + ((1 - y / N * 2) * k)[..., None] * up
    d = (d / np.linalg.norm(d, axis=2, keepdims=True)).reshape(-1, 3).astype(f32)
    def at(p):                                             # where a point of the world is in the picture
        v = np.array(p, f32) - np.array(eye, f32); z = v @ f; return (120 * (1 + v @ rt / z / k), 120 * (1 - v @ up / z / k), z)
    c.view = at
    im = c.shade(np.tile(np.array(eye, f32), (len(d), 1)), d, sky, haze, dens).reshape(N, N, 3)
    if name != "over": passing(c, eye, f, rt, up, k, name)
    if near: im = im + lit_by_her(c, eye).repeat(SS, 0).repeat(SS, 1)[..., None] * np.array([.05, .42, 1.0], f32) * c.alb.reshape(N, N, 3) + by_lamps(c).repeat(SS, 0).repeat(SS, 1) * c.alb.reshape(N, N, 3)
    im = post(im, at); b = np.minimum(im, 6)
    for sg, a in ((2.2, .22), (8, .16), (30, .14)):
        im = im + np.stack([gaussian_filter(b[..., q], sg * SS / 3 * 1.3) for q in range(3)], 2) * a
    im = im.reshape(W, SS, W, SS, 3).mean((1, 3)); im = 1 - np.exp(-c.expo * im); im = np.clip(im, 0, 1) ** (1 / 2.2)
    if near: g = im.mean(2, keepdims=True); im = np.clip(g + (im - g) * 1.32, 0, 1)
    im = np.clip((im - .05) * 1.05, 0, 1); Image.fromarray((im * 255).round().astype("uint8")).save(f"build/{name}.png")
    if near:                                               # what stands between us and her: she is right behind the viaduct
        fr = (c.at[:, 2].reshape(W, SS, W, SS) < near).mean((1, 3)) + c.fig; Image.fromarray(((fr > .5) * 255).astype("uint8")).save(f"build/{name}-front.png")


def lit_by_her(c, eye):
    """what her own light falls on, from five places in her: the walls that face her, and only as far as she can be seen from them"""
    N = W * SS; pick = np.arange(N * N).reshape(N, N)[1::SS, 1::SS].ravel(); p, d, wh, ax = c.at[pick], c.dir[pick], c.which[pick], c.face[pick].astype(int); n = np.zeros_like(p); i = np.arange(len(p)); n[i, ax] = -np.sign(d[i, ax])
    sg = np.array([b[8] == 1 for b in c.b]); ok = (wh >= 0) & (c.depth[pick] < 240) & ~sg[np.maximum(wh, 0)]; all_ = np.zeros(len(p), f32); view, c.view = c.view, None
    for L in c.her:
        v = L - p; r = np.linalg.norm(v, axis=1); v /= r[:, None]; lam = (v * n).sum(1).clip(0) * ok * HERL / (r * r + 90); j = np.flatnonzero(lam > .002)
        t, _, _ = c.trace((p[j] + n[j] * .03).astype(f32), np.where(np.abs(v[j]) < 1e-5, 1e-5, v[j]).astype(f32)); lam[j] *= t > r[j] - 3; all_ += lam
    c.view = view; print("her light: most", all_.max().round(2), "on", round(float((all_ > .02).mean() * 100), 1), "%"); all_ = all_ / (1 + all_ / .22) * np.where(c.at[pick, 2] > 90, .45, 1); return (all_ * np.exp(-c.depth[pick] * .0044)).reshape(W, W)


HERL = 120
def passing(c, eye, f, rt, up, k, name):
    """somebody flies past, 54 m off (in the street 40): what their light falls on, at eleven places on their way (src/pic.c craft_at has the same way). With shadows: only what they can see."""
    N = W * SS; Z, y0 = (54, 54) if name == "catwalk" else (40, 44); pick = np.arange(N * N).reshape(N, N)[1::SS, 1::SS].ravel(); p, d, wh, ax = c.at[pick], c.dir[pick], c.which[pick], c.face[pick].astype(int)
    n = np.zeros_like(p); i = np.arange(len(p)); n[i, ax] = -np.sign(d[i, ax]); n[wh == -2] = (0, 1, 0); ok = (wh != -1) & (c.depth[pick] < 400); out = []
    near = (c.depth[pick] * (d @ np.array(f, f32)) < Z).reshape(W, W); Image.fromarray((near * 255).astype("uint8")).save(f"build/{name}-near.png"); view, c.view = c.view, None
    for q in range(11):
        sx = -70 + 38 * q; sy = y0 + (sx - 120) ** 2 / 900; L = (np.array(eye, f32) + Z * (f + (sx / 120 - 1) * k * rt + (1 - sy / 120) * k * up)).astype(f32); v = L - p; r = np.linalg.norm(v, axis=1); v /= r[:, None]; lam = (v * n).sum(1).clip(0) * ok * (9000 if name == "catwalk" else 5200) / (r * r + 300); j = np.flatnonzero(lam > .25)
        if len(j): t, _, _ = c.trace((p[j] + n[j] * .03).astype(f32), np.where(np.abs(v[j]) < 1e-5, 1e-5, v[j]).astype(f32)); lam[j] *= t > r[j] - .6
        out.append((lam / (1 + lam / 14)).round().clip(0, 15).reshape(W, W).astype("uint8"))
    c.view = view; np.save(f"build/{name}-pass.npy", np.concatenate(out)); print(name, "passing: most", [int(o.max()) for o in out], "lit %", [round(float((o > 0).mean() * 100), 1) for o in out])


def over():
    c = City(21); r = c.r; c.cell = (5.5, 6.5); c.scell = 5; c.win = 1.5; c.streetglow = 26; c.sg = 1.2; c.wet = .5; c.rough = .1; c.expo = 1.45
    grid = 74
    for iz in range(1, 46):
        for ix in range(-22, 23):
            x, z = ix * grid + (iz % 2) * 11, iz * grid
            if abs(x) > z * .72 + 120: continue
            mid = math.exp(-((x - 60) / 330) ** 2 - ((z - 1500) / 700) ** 2)
            h = r.gamma(3.2, 21) + 30 + 235 * mid * r.random() ** 1.3
            if z < 520: h = min(h, 40 + z * .15)                          # it opens in front of her
            if abs(x) < 95 and 260 < z < 760: h = min(h, r.uniform(26, 52))
            if r.random() < .05: continue
            c.tower(x, z, r.uniform(34, 58), r.uniform(34, 58), h, col=[AMB, WHT, WHT, TEA, AMB][r.integers(5)], lit=r.uniform(.08, .34))
    c.tower(-205, 560, 62, 62, 330, .24, WHT, 3); c.tower(215, 700, 70, 60, 392, .20, AMB, 3); c.tower(-330, 860, 80, 70, 430, .16, TEA, 2); c.tower(395, 1050, 90, 70, 470, .2, WHT, 3)
    c.box(-236.5, 528, -226, 530, 150, 262, 1, RED, 1, .95); c.box(181, 669, 193, 671, 190, 330, 1, TEA, 1, .8); c.box(-22, 405, 22, 449, 0, 58, .12, WHT); c.box(-14, 413, 14, 441, 58, 62, 0, WHT, 2)

    def lanes(q):                                           # the streets between them are rivers of light
        a = np.abs((q[:, 0] / grid) % 1 - .5) * grid; b = np.abs((q[:, 2] / grid) % 1 - .5) * grid; k = np.minimum(a, b); s = hsh(np.floor(q[:, 0] / 7), np.floor(q[:, 2] / 7))
        return (np.exp(-(k / 5) ** 2) * (.25 + 1.6 * (s > .7)))[:, None] * np.array([1, .48, .15], f32) * .8
    c.lanes = lanes
    hc = lambda d: (np.exp(-np.maximum(d[:, 1] + .03, 0) / .11)[:, None] * np.array([.066, .030, .020], f32) + np.exp(-np.maximum(d[:, 1] + .03, 0) / .34)[:, None] * np.array([.004, .014, .024], f32) + np.array([.001, .003, .006], f32))
    haze = lambda d, h: hc(d) * (.40 + .60 * np.exp(-np.maximum(h, 0) / 120))[:, None]

    def post(im, at):
        N = im.shape[0]; yy, xx = np.mgrid[0:N, 0:N].astype(f32) / SS
        tops = []
        for b in c.b:                                       # the lights on the tops
            if b[8] == 0 and b[4] > 190 and r.random() < .8:
                x, y, z = at(((b[0] + b[3]) / 2, b[4] + 2, (b[2] + b[5]) / 2))
                if z > 0 and 2 < x < 238 and 2 < y < 238: im += (np.exp(-((xx - x) ** 2 + (yy - y) ** 2) / .5) * min(3, 1800 / z) * .6)[..., None] * RED; tops.append((int(x), int(y)))
        open("build/over-tops.txt", "w").write("\n".join(f"{a} {b}" for a, b in tops[:26]) + "\n")
        x, y, _ = at((0, 62, 427)); print("over: the roof she stands over:", round(x, 1), round(y, 1)); return im
    render(c, (0, 205, -40), (0, 150, 600), 52, hc, haze, .00066, "over", post)


def street():
    c = City(5); r = c.r; c.cell = (1.25, 2.9); c.scell = .42; c.win = .55; c.streetglow = 7; c.sg = .55; c.wet = .85; c.rough = .13; c.expo = 1.35; c.lanes = None
    for sgn in (-1, 1):
        z = -6
        while z < 420:
            w = r.uniform(13, 30); h = r.uniform(34, 95) + z * .22; dx = r.uniform(0, 3.5); x0 = sgn * (13.5 + dx); lit = r.uniform(.05, .20); cl = [AMB, WHT, WHT, TEA][r.integers(4)]
            c.box(x0, z, sgn * 48, z + w - .6, 0, h, lit, cl)
            c.box(sgn * (13.5 + dx - 1.3), z + .8, x0, z + w - 1.4, 4.4, 5.0, 0, WHT, 2)                  # an awning, with light under it
            c.box(x0 - sgn * .08, z + 1.2, x0, z + w - 1.8, .8, 4.1, 1, [AMB, WHT, TEA, AMB][r.integers(4)], 1, r.uniform(.06, .30))
            for _ in range(r.integers(1, 4)):                # signs that stand out into the street
                y = r.uniform(7, 24); hh = r.uniform(3, 11); zz = z + r.uniform(1, w - 2); o = r.uniform(1.2, 2.6)
                c.box(x0 - sgn * o, zz, x0 - sgn * .2, zz + .5, y, y + hh, 1, [RED, AMB, TEA, TEA, VIO, WHT][r.integers(6)], 1, r.uniform(.5, 1.25))
            for _ in range(r.integers(0, 3)):
                y = r.uniform(8, h * .8); c.box(x0 - sgn * r.uniform(.8, 2), z + 2, x0, z + w - 3, y, y + r.uniform(.4, 1.6), 0, WHT, 2)
            z += w
    for z, y in ((46, 21), (118, 30), (205, 44)):              # walkways across
        c.box(-14, z, 14, z + 3, y, y + 2.6, .75, AMB); c.box(-14, z - .3, 14, z + 3.3, y - .5, y, 0, WHT, 2)
    c.tower(-9, 560, 70, 50, 330, .22, WHT, 3); c.tower(60, 700, 60, 50, 420, .2, TEA, 3); c.tower(-90, 760, 80, 50, 380, .2, AMB, 2)
    c.box(-1.5, 24.5, 1.5, 27.5, 0, .35, 0, WHT, 2)
    hc = lambda d: (np.exp(-np.maximum(d[:, 1], 0) / .22)[:, None] * np.array([.040, .036, .036], f32) + np.exp(-np.maximum(d[:, 1], 0) / .6)[:, None] * np.array([.004, .018, .026], f32) + np.array([.001, .003, .005], f32))
    haze = lambda d, h: hc(d) * (.55 + .75 * np.exp(-np.maximum(h, 0) / 22))[:, None]

    def post(im, at):
        N = im.shape[0]; yy, xx = np.mgrid[0:N, 0:N].astype(f32) / SS
        for z in range(34, 330, 13):                          # lamps along both kerbs, and what drives, far down
            for x in (-11.6, 11.6):
                a, b, q = at((x, 6.4, z)); s = max(.35, 14 / q); im += (np.exp(-((xx - a) ** 2 + (yy - b) ** 2) / s ** 2) * 1.6)[..., None] * WHT
        x, y, _ = at((0, .4, 26)); print("street: where she stands:", round(x, 1), round(y, 1)); return im
    render(c, (0, 6.2, -8), (0, 9.5, 40), 62, hc, haze, .0062, "street", post)


def catwalk():
    """one level of many: a walkway high up between towers, more of them above, below and across; everything goes into the same haze"""
    c = City(11); r = c.r; c.cell = (2.1, 3.3); c.scell = 1.1; c.win = .55; c.streetglow = 30; c.sg = 0; c.wet = 0; c.rough = .1; c.expo = 1.5; c.lanes = None
    PAL = [TEA * .5 + WHT * .5, TEA, WHT, np.array((.55, .85, 1), f32), AMB]

    def slabs(x, z, w, d, y0, y1, every, out):                 # floors that stick out: a tower in layers
        y = y0
        while y < y1:
            o = out * r.uniform(.3, 1); c.box(x - w / 2 - o, z - d / 2 - o, x + w / 2 + o, z + d / 2 + o, y, y + r.uniform(.6, 1.6), 0, WHT, 2); y += every * r.uniform(.6, 1.6)

    def walk(x0, x1, z, y, lamps=9, wd=2.4):                   # a walkway across: deck, rail, a row of small lamps under it
        c.box(x0, z, x1, z + wd, y - .7, y, 0, WHT, 2); c.box(x0, z, x1, z + .12, y + 1.0, y + 1.14, 0, WHT, 2)
        for x in np.arange(x0, x1, 2.6): c.box(x, z, x + .1, z + .1, y, y + 1.1, 0, WHT, 2)
        for x in np.arange(x0 + 2, x1, lamps): c.box(x, z - .1, x + .7, z, y - .62, y - .3, 1, WHT, 1, 1.5)
    # the metro's viaduct: it crosses before her, and what throws her up there stands behind it, where nobody can see it
    def viaduct(x0, x1, z, y):
        c.box(x0, z, x1, z + 7, y - 1.3, y, 0, WHT, 2); c.box(x0, z - .3, x1, z, y - 1.7, y + .9, 0, WHT, 2)
        for x in np.arange(x0 + 7, x1, 23): c.box(x, z + 2, x + 2.2, z + 5, 0, y - 1.3, 0, WHT, 2); c.box(x - 2, z + .5, x + 4.2, z + 6.5, y - 3, y - 1.3, 0, WHT, 2)
        for x in np.arange(x0 + 18.4, x1, 30.8): c.box(x, z - .1, x + .28, z + .1, y, y + 6.2, 0, WHT, 2); c.box(x - .1, z - .1, x + .38, z + 3.4, y + 5.7, y + 5.95, 0, WHT, 2)
        for x in np.arange(x0 + 2, x1, 11): c.box(x, z - .42, x + .8, z - .3, y - 1.35, y - 1.0, 1, TEA * .5 + WHT * .5, 1, 1.1)
    # ours: it goes away from us, to the right of her
    c.box(-1.7, -3, 1.7, 47, 119.5, 120, 0, WHT, 2)
    for sg in (-1, 1):
        for h in (.45, 1.08): c.box(sg * 1.62 - .04, -3, sg * 1.62 + .04, 47, 120 + h - .05, 120 + h + .03, 0, WHT, 2)
        for z in np.arange(1.2, 47, 2.4): c.box(sg * 1.62 - .05, z, sg * 1.62 + .05, z + .1, 120, 121.1, 0, WHT, 2)
    for z in (13, 25, 37): c.box(1.45, z, 1.62, z + .35, 120.05, 120.25, 1, AMB, 1, 2.2)
    # near: dark, and only the edges of them
    wall = len(c.b); c.box(-58, 12, -26.5, 33, 0, 300, 0, PAL[0]); slabs(-42, 22.5, 31, 21, 92, 165, 8, 2.4)
    for y in (101, 108, 117, 131): c.box(-26.6, 27 + y % 3, -25.0, 30 + y % 3, y, y + 2.2, 0, WHT, 2)
    c.box(-26.2, 32, -25.7, 32.6, 60, 210, 0, WHT, 2); c.box(-25.4, 33, -25.0, 33.5, 60, 210, 0, WHT, 2)
    c.box(3.0, 24, 30, 47, 0, 320, .05, PAL[2]); slabs(16, 35, 27, 22, 88, 175, 7, 1.0); c.box(-1.7, 47, 6, 52, 116, 119.6, 0, WHT, 2)
    # the levels between: she needs the gap in the middle, so what is tall stands to the sides of it, and what is in it stays low
    for x0, x1, z, y in ((-70, 6, 58, 101), (-110, 20, 118, 90), (-130, 20, 146, 112), (-160, 40, 196, 209), (-170, 40, 214, 122), (-190, 60, 250, 97)): walk(x0, x1, z, y, 6 + z / 20)
    viaduct(-90, 16, 66, 109.7)
    for x, z, w, d, h, col in ((-86, 98, 24, 26, 252, 0), (3, 108, 24, 24, 262, 2), (-137, 168, 40, 34, 340, 3), (-14, 206, 26, 26, 372, 1), (-166, 224, 26, 26, 210, 0),
                               (-52, 93, 21, 17, 94, 1), (-22, 92, 16, 16, 90, 4), (-66, 124, 24, 20, 108, 3), (-37, 118, 19, 17, 99, 0), (-13, 128, 15, 15, 113, 1), (-91, 160, 22, 20, 120, 4), (-58, 188, 26, 22, 118, 1), (-88, 232, 28, 24, 131, 3), (-46, 240, 24, 22, 126, 0)):
        c.box(x - w / 2, z - d / 2, x + w / 2, z + d / 2, 0, h, .20, PAL[col]); slabs(x, z, w, d, 50, h + 1, 10, 3.6)
        if h < 150:
            c.box(x - w * .3, z - d * .3, x + w * .3, z + d * .3, h, h + r.uniform(3, 6), .35, PAL[col]); c.box(x + 2, z, x + 2.4, z + .4, h, h + 15, 0, WHT, 2); c.box(x - 4, z, x - 3.7, z + .3, h, h + 10, 0, WHT, 2)
    HOT = np.array((1, .20, .14), f32)
    c.box(-8.8, 95.0, -4.6, 95.6, 118, 152, 1, HOT, 1, 1.35); c.box(-9.3, 95.6, -4.1, 96, 117, 153, 0, WHT, 2)      # one hot sign
    c.box(-57, 83.6, -48, 84, 82, 86.5, 1, HOT, 1, 1.0); c.box(-68.5, 82.6, -66.7, 83, 104, 120, 1, TEA, 1, .9); c.box(-99, 149.6, -84, 149.9, 104, 107, 1, np.array((1, .28, .30), f32), 1, .9); c.box(-46, 84.3, -41.5, 84.6, 70, 76, 1, AMB, 1, .8)
    # behind her: what the haze has left of it, right up out of sight
    for iz in range(9):
        for ix in range(-9, 10):
            z = 330 + iz * 95; x = -(.36 * z) + ix * (44 + iz * 7) + r.uniform(-14, 14); w = r.uniform(24, 44)
            c.tower(x, z, w, w * r.uniform(.7, 1.1), r.uniform(60, 170) if r.random() < .55 else r.uniform(230, 560), lit=r.uniform(.12, .4), col=PAL[r.integers(4)])
    c.box(-246, 420, -242, 424, 40, 460, 1, np.array((.55, .85, 1), f32), 1, 1.5)
    for k in range(90):                                       # the roofs of the levels under us
        z = r.uniform(70, 330); x = r.uniform(-1, .25) * z; h = r.uniform(18, 80); w = r.uniform(12, 30); c.box(x - w / 2, z, x + w / 2, z + w, 0, h, .3, PAL[r.integers(5)])
    # she stands among them, 82 m off: some are nearer and cover a part of her, some are close behind her. By where they are in the picture: from, to, their top; then how far, how deep
    E, k = np.array((-.95, 122.3, 0)), math.tan(math.radians(30)); f = np.array((-34, 116.5, 100)) - E; f /= np.linalg.norm(f); rt = np.cross((0, 1, 0), f); rt /= np.linalg.norm(rt); up = np.cross(f, rt)
    def where(sx, sy, z): d = f + (sx / 120 - 1) * k * rt + (1 - sy / 120) * k * up; return E + d * (z / d[2])
    def stand(x0, x1, top, z, d, lit, col, masts=()):
        a, b = where(x0, top, z), where(x1, top, z); c.box(a[0], z, b[0], z + d, 0, a[1], lit, col); c.box(a[0] - .5, z - .5, b[0] + .5, z + d + .5, a[1] - .2, a[1] + .5, 0, WHT, 2); w = b[0] - a[0]
        for y in np.arange(a[1] - 11, 60, -11): c.box(a[0] - .4, z - .4, b[0] + .4, z + d + .4, y, y + .7, 0, WHT, 2)
        for q, h, s in masts: c.box(a[0] + q * w, z + 1, a[0] + q * w + s, z + 1 + s, a[1], a[1] + h, 0, WHT, 2)
    stand(56, 88, 108, 70, 6.5, .10, PAL[1], ((.30, 9, .3), (.42, 3.2, 3.4), (.80, 5, .25)))
    stand(70, 101, 208, 69.5, 7, .14, PAL[4], ((.2, 2.4, 3), (.75, 6, .25)))
    stand(130, 170, 212, 70, 7, .14, PAL[0], ((.12, 3, 2.6), (.34, 8, .3)))
    stand(76, 104, 84, 108, 14, .13, PAL[2], ((.5, 14, .5),)); stand(134, 157, 60, 116, 16, .13, PAL[1], ((.3, 10, .5), (.6, 16, .5)))
    # ---- the near walls are lived on: pipes, boxes that hum, a sign, cables. (Dice of their own: what is further away stays as it was)
    g = np.random.default_rng(77); X = -26.5; MAG = np.array((1, .16, .34), f32); c.near = 62; c.deck = 0; lamps = []
    for z, w, y0, y1 in ((13.2, .34, 60, 210), (13.8, .22, 60, 210), (20.9, .50, 60, 210), (21.7, .20, 88, 141), (29.4, .30, 60, 210)):          # pipes up the wall, with their collars
        c.box(X, z, X + w + .15, z + w, y0, y1, 0, WHT, 2)
        for y in np.arange(82 + z % 3, 160, 4.7): c.box(X, z - .10, X + w + .25, z + w + .10, y, y + .28, 0, WHT, 2)
    for y, z0, z1 in ((96.6, 13, 24), (112.9, 12.5, 32), (113.5, 18, 32), (125.2, 21, 33), (137.6, 12, 29)): c.box(X, z0, X + .42, z1, y, y + .26, 0, WHT, 2)          # and along it
    for z, y, d, h in ((15.4, 118.4, 1.9, 1.5), (17.8, 118.4, 1.9, 1.5), (24.6, 121.6, 2.1, 1.6), (15.6, 107.1, 1.9, 1.5), (26.6, 110.4, 2.2, 1.7), (23.2, 128.2, 1.9, 1.5), (17.2, 131.0, 2.2, 1.7), (25.4, 101.4, 2.0, 1.6), (18.8, 100.2, 2.0, 1.6)):
        c.box(X, z, X + 1.1, z + d, y, y + h, 0, WHT, 2); c.box(X, z - .1, X + 1.25, z + d + .1, y - .16, y, 0, WHT, 2); c.box(X + 1.1, z + .25, X + 1.16, z + d - .25, y + .22, y + h - .22, 0, WHT, 2)          # an air conditioner on its bracket
        if g.random() < .6: c.box(X, z + d * .5, X + .12, z + d * .5 + .12, y - g.uniform(2, 5), y, 0, WHT, 2)
    c.box(X, 32.2, X + 2.0, 32.5, 113.6, 124.6, 0, WHT, 2)                                                                       # a sign that stands out from the corner: blocks of it are dead
    for i in range(6):
        if i == 1: c.bad = len(c.b)
        if i != 3: c.box(X + .35, 32.08, X + 1.7, 32.2, 114.1 + i * 1.72, 115.4 + i * 1.72, 1, MAG if i != 1 else MAG * .3, 1, .62)
    lamps = [((X + 1.6, y, 31.2), MAG, .11) for y in (115.5, 119, 122.5)]
    c.box(X, 22.6, X + .5, 24.4, 116.55, 116.75, 1, WHT * .6 + TEA * .4, 1, 1.6); lamps.append(((X + .8, 116.3, 23.5), WHT * .5 + TEA * .5, .20))          # a tube over somebody's door
    c.box(X, 16.4, X + .45, 16.9, 104.2, 104.6, 1, AMB, 1, 2.2); lamps.append(((X + .8, 104.0, 16.6), AMB, .22))
    # the house beside the walkway
    for z, w, y1 in ((26.0, .16, 175), (27.1, .30, 175), (33.5, .22, 150), (40.0, .34, 175)):
        c.box(3.0 - w - .06, z, 3.0, z + w, 116, y1, 0, WHT, 2)
        for y in np.arange(121 + z % 2, 160, 3.9): c.box(3.0 - w - .14, z - .08, 3.0, z + w + .08, y, y + .22, 0, WHT, 2)
    for z, y in ((29.0, 125.2), (36.0, 129.0), (30.5, 133.4)): c.box(2.1, z, 3.0, z + 1.8, y, y + 1.4, 0, WHT, 2); c.box(2.0, z - .1, 3.0, z + 1.9, y - .15, y, 0, WHT, 2)
    c.box(2.2, 31.2, 3.0, 31.4, 123.6, 127.2, 0, WHT, 2); c.box(2.28, 31.08, 2.92, 31.2, 123.8, 127.0, 1, TEA * .6 + WHT * .2, 1, .5); lamps.append(((2.3, 125, 30.6), TEA, .10))
    for z, x0 in ((23.9, 3.4), (23.9, 4.6), (23.9, 6.6)): c.box(x0, z - .3, x0 + .3, z, 60, 200, 0, WHT, 2)
    c.box(2.6, 24.4, 3.0, 24.8, 123.0, 123.3, 1, AMB, 1, 2.0); lamps.append(((2.3, 122.9, 24.6), AMB, .16)); lamps += [((1.3, 120.35, z + .15), AMB, .035) for z in (13, 25, 37)]
    for z in (6.0, 18.0, 30.0): c.box(-1.78, z, -1.50, z + .5, 120.35, 120.95, 0, WHT, 2)                                          # boxes on the railing
    c.lamps = lamps
    c.her = [where(118, y, 82).astype(f32) for y in (45, 85, 125, 170, 215)]
    base = np.array([.024, .100, .128], f32)
    hc = lambda d: base * (.26 + 1.0 * np.exp(-((d[:, 1] + .02) / .26) ** 2))[:, None] * (.55 + .60 * np.exp(-((d[:, 0] + .34) / .34) ** 2))[:, None] + np.array([.120, .026, .062], f32) * np.exp(-((d[:, 1] + .40) / .20) ** 2)[:, None]
    haze = lambda d, h: hc(d)

    def post(im, at):
        N = im.shape[0]; yy, xx = np.mgrid[0:N, 0:N].astype(f32) / SS; tops = []
        for b in c.b:
            if b[8] == 0 and b[4] > 120 and b[2] > 300 and r.random() < .5:
                x, y, z = at(((b[0] + b[3]) / 2, b[4] + 2, (b[2] + b[5]) / 2))
                if z > 0 and 2 < x < 238 and 2 < y < 170: tops.append((int(x), int(y)))
        open("build/catwalk-tops.txt", "w").write("\n".join(f"{a} {b}" for a, b in tops[:22]) + "\n")
        u, v = c.at[:, 2] - 12, c.at[:, 1]; cw, ch = c.cell; iu, iv = np.floor(u / cw), np.floor(v / ch); fu, fv = u / cw - iu, v / ch - iv      # the flats in the wall on the left: they are lit by the firmware (src/pic.c flats)
        ok = (c.which == wall) & (c.face == 0) & (fu > .16) & (fu < .84) & (fv > .22) & (fv < .80); ids = np.where(ok, iu + iv * 64, -1).reshape(N, N); n = 0
        with open("build/catwalk-flats.txt", "w") as f:
            for i in np.unique(ids[ids >= 0]):
                cov = (ids == i).reshape(W, SS, W, SS).mean((1, 3)) > .45; ys = np.flatnonzero(cov.any(1))
                if cov.sum() < 9: continue
                for y in ys: xs = np.flatnonzero(cov[y]); f.write(f"{n} {y} {xs[0]} {xs[-1] - xs[0] + 1}\n")
                n += 1
        print("catwalk: flats", n)
        with open("build/catwalk-path.txt", "w") as f:          # somebody walks there (src/pic.c somebody): feet and height in 1/16 pixel, for every half metre away from us
            for q in range(26, 73):
                x, y, z = at((.95, 120, q / 2)); f.write(f"{round(x * 16)} {round(y * 16)} {round(1.78 / z * 120 / math.tan(math.radians(60) / 2) * 16)}\n")
        cov = np.zeros((N, N), f32)                             # cables: from wall to wall high over the walkway, and slack along the railing
        def cable(a, b, sag, w, n=60):
            nonlocal cov; a, b = np.array(a, f32), np.array(b, f32); P = [at(a + (b - a) * q - np.array((0, 4 * sag * q * (1 - q), 0), f32)) for q in np.linspace(0, 1, n)]
            for (x0, y0, z0), (x1, y1, z1) in zip(P, P[1:]):
                if min(z0, z1) < .5: continue
                if max(x0, x1) < -4 or min(x0, x1) > 244 or max(y0, y1) < -4 or min(y0, y1) > 244: continue
                r_ = max(.42, w * 104 / z0); i0, i1, j0, j1 = [int(np.clip(v * SS, 0, N)) for v in (min(y0, y1) - r_ - 1, max(y0, y1) + r_ + 2, min(x0, x1) - r_ - 1, max(x0, x1) + r_ + 2)]
                if i0 >= i1 or j0 >= j1: continue
                X_, Y_ = xx[i0:i1, j0:j1], yy[i0:i1, j0:j1]; dx, dy = x1 - x0, y1 - y0; q = np.clip(((X_ - x0) * dx + (Y_ - y0) * dy) / (dx * dx + dy * dy + 1e-6), 0, 1); D = np.hypot(X_ - x0 - q * dx, Y_ - y0 - q * dy); cov[i0:i1, j0:j1] = np.maximum(cov[i0:i1, j0:j1], np.clip(r_ + .3 - D, 0, .6) / .6)
        cable((-26.5, 144.5, 30), (3, 141.5, 27), 3.4, .09); cable((-26.5, 146.5, 31), (3, 142.2, 27.4), 2.2, .06); cable((-26.5, 133, 17), (-14, 152, 26), 2.6, .08); cable((-26.5, 139, 24), (3, 147, 40), 4.6, .07)
        for q in range(9): cable((-1.66, 120.98, 1.25 + 2.4 * q), (-1.66, 120.98, 3.65 + 2.4 * q), .10 + .16 * float(hsh(np.array([q]), 5)[0]), .022, 24)
        im = im * (1 - .93 * cov[..., None]) + cov[..., None] * np.array([.0022, .0035, .0045], f32)
        ys, xs = np.nonzero((c.which == c.bad).reshape(W, SS, W, SS).mean((1, 3)) > .5); open("build/catwalk-tube.txt", "w").write(f"{xs.min()} {ys.min()} {xs.max()} {ys.max()}\n"); print("catwalk: the tube that is going", xs.min(), ys.min(), xs.max(), ys.max())
        c.fig = cov.reshape(W, SS, W, SS).mean((1, 3)); return im
    render(c, (-.95, 122.3, 0), (-34, 116.5, 100), 60, hc, haze, .0044, "catwalk", post, 79)


for n in sys.argv[1:] or ("over", "street", "catwalk"):
    {"over": over, "street": street, "catwalk": catwalk}[n]()
