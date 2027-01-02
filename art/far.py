# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""Figure 5: all of her, further away, in eleven parts that move (src/far.c). A suit with seams of light, an open coat one can see through, a blunt bob with a fringe; the face is the head's own points (art/gen.py has where they come from)."""
import math
import numpy as np
R = np.random.default_rng(77)
U = 0.0045
HEAD, CHEST, SKIRT, TL, SL, TR, SR, UL, FL, UR, FR = range(11)
WAIST, NECKP, SHO = np.array([0, -.075, 0]), np.array([0, -.345, -.008]), .148
ELB, HANDL = .200, .195
# where each part's joint is, as the part it hangs on has it (units)
JOINT = {HEAD: NECKP - WAIST, CHEST: (0, 0, 0), SKIRT: (0, 0, 0), UL: np.array([SHO, -.288, -.018]) - WAIST, FL: (0, ELB, 0), UR: np.array([-SHO, -.288, -.018]) - WAIST, FR: (0, ELB, 0)}
pts = {k: [] for k in range(11)}


def add(part, p, n, b, g):
    pts[part].append((p[0], p[1], p[2], n[0], n[2], b, g))


def ip(y, T):                                       # a smooth line through (y, value)
    ys, vs = zip(*T); y = np.clip(y, ys[0], ys[-1]); i = min(len(ys) - 2, max(0, int(np.searchsorted(ys, y) - 1))); t = (y - ys[i]) / (ys[i + 1] - ys[i]); t = t * t * (3 - 2 * t)
    return vs[i] + (vs[i + 1] - vs[i]) * t


# the suit, from above: half as wide, as deep in front, as deep behind
W_ = [(-.325, .046), (-.300, .104), (-.265, .128), (-.200, .130), (-.140, .096), (-.085, .067), (-.020, .104), (.045, .138), (.100, .138)]
F_ = [(-.325, .044), (-.300, .058), (-.265, .080), (-.200, .120), (-.140, .092), (-.085, .062), (-.020, .074), (.045, .082), (.100, .080)]
B_ = [(-.325, .050), (-.300, .066), (-.265, .080), (-.200, .080), (-.140, .064), (-.085, .056), (-.020, .088), (.045, .118), (.100, .112)]
# the coat over it: it hangs from the shoulders and is open; how far round to each side it begins
CW = [(-.325, .070), (-.300, .132), (-.262, .150), (-.200, .138), (-.085, .100), (.050, .160), (.200, .200), (.400, .236)]
CD = [(-.325, .070), (-.300, .090), (-.262, .108), (-.200, .124), (-.085, .092), (.050, .146), (.200, .160), (.400, .182)]
HIPJ, KNEE, LEG = .02, .42, [(.075, .069), (.200, .066), (.330, .052), (.420, .045), (.520, .050), (.620, .043), (.740, .030), (.800, .028)]
OPEN = [(-.325, .50), (-.265, .66), (-.200, .86), (-.085, 1.05), (.050, 1.12), (.200, 1.16), (.400, 1.22)]


def shell(y, a, out=0.0, wd=None):                  # a: 0 in front, round to her left
    w, d = (ip(y, W_) + out, (ip(y, F_) if math.cos(a) > 0 else ip(y, B_)) + out) if wd is None else wd
    p = np.array([w * math.sin(a), y, d * math.cos(a)]); n = np.array([math.sin(a) / w, 0, math.cos(a) / d]); return p, n / np.linalg.norm(n)


def suit(y, a, b, g=2, out=0.0): p, n = shell(y, a, out); add(CHEST if y < WAIST[1] else SKIRT, p - WAIST, n, b, g)


def coat(y, a, b, g=6):
    f = 1 + .055 * math.sin(a * 8 + 1) * min(1, max(0, y + .05) / .25); p, n = shell(y, a, 0, (ip(y, CW) * f, ip(y, CD) * f)); add(CHEST if y < WAIST[1] else SKIRT, p - WAIST, n, b, g)


for _ in range(1050): suit(R.uniform(-.318, -.075), R.uniform(0, 2 * math.pi), R.uniform(.3, .62))
for _ in range(620): suit(R.uniform(-.075, .095), R.uniform(0, 2 * math.pi), R.uniform(.3, .62))
for t in np.linspace(0, 1, 16): suit(-.318 + .058 * t, 0, R.uniform(.55, .9), 5, .002)                      # its seams are light: down the front, under the bust and round the waist
for sg in (-1, 1):
    for t in np.linspace(0, 1, 40): suit(-.150 + .245 * t, sg * (.62 + .75 * t), R.uniform(.45, .8), 5, .002)
    for t in np.linspace(0, 1, 26): suit(-.290 + .140 * t, sg * (.95 - .33 * t), R.uniform(.4, .7), 5, .002)
for a in np.linspace(-1.5, 1.5, 44): suit(-.085 + .012 * math.cos(a), a, R.uniform(.55, .9), 5, .003)
for _ in range(190):                                                                                      # a high collar, close about the throat
    a, y = R.uniform(0, 2 * math.pi), R.uniform(-.392, -.312); r = .040 + .012 * max(0, (y + .34) / .03); add(CHEST, np.array([r * math.sin(a), y, .002 + r * math.cos(a)]) - WAIST, (math.sin(a), 0, math.cos(a)), R.uniform(.3, .6), 2)
for a in np.linspace(-1.7, 1.7, 26): add(CHEST, np.array([.042 * math.sin(a), -.392, .002 + .042 * math.cos(a)]) - WAIST, (math.sin(a), 0, math.cos(a)), .8, 5)

for _ in range(640):                                                                                      # the coat's cloth: next to nothing
    y = R.uniform(-.300, .400); o = ip(y, OPEN); coat(y, R.uniform(o, 2 * math.pi - o), R.uniform(.25, .6) * min(1, (.46 - y) / .3))
for k in range(9):                                                                                        # its folds, down the back and the sides
    for t in np.linspace(0, 1, 36): y = -.05 + .44 * t; o = ip(y, OPEN); a = o + (2 * math.pi - 2 * o) * (k + 1) / 10; coat(y, a, R.uniform(.35, .75) * (1 - .55 * t))
for sg in (-1, 1):
    for t in np.linspace(0, 1, 96): y = -.318 + .716 * t; coat(y, sg * ip(y, OPEN), R.uniform(.5, .75) * (1 - .35 * t), 7)      # its two edges, all the way down
    for t in np.linspace(0, 1, 40): coat(-.318 + .15 * t, sg * (ip(-.318 + .15 * t, OPEN) + .42 * math.sin(math.pi * min(1, t * 1.1)) + .04), R.uniform(.5, .85), 7)      # the lapels
o = ip(.4, OPEN)
for a in np.linspace(o, 2 * math.pi - o, 110): coat(.4, a, R.uniform(.25, .55), 7)                          # the hem
for a in np.linspace(.62, 2 * math.pi - .62, 78):                                                        # its collar, up
    for h in (0, R.uniform(.2, .8)): add(CHEST, np.array([.082 * math.sin(a), -.312 - .062 * (1 - h) * (1 - .35 * math.cos(a)), -.016 + .074 * math.cos(a)]) - WAIST, (math.sin(a), 0, math.cos(a)), .95 if h == 0 else .45, 7 if h == 0 else 6)
for sg in (-1, 1):                                                                                        # the legs, in the same suit
    def leg(y, a, b, g, out=0.0):
        r = ip(y, LEG) + out; x = sg * (.067 + .016 * (y - .075)); p = np.array([x + r * math.sin(a), y, -.012 + .010 * max(0, 1 - (y - .075) / .35) + r * 1.08 * math.cos(a)]); add(*(((TL if sg > 0 else TR), p - (sg * .067, HIPJ, 0)) if y < KNEE else ((SL if sg > 0 else SR), p - (sg * .0725, KNEE, 0))), (math.sin(a), 0, math.cos(a)), b, g)
    for _ in range(620): y, a = R.uniform(.075, .80), R.uniform(0, 2 * math.pi); leg(y, a if y > .30 or math.sin(a) * sg > -.45 else -a, R.uniform(.3, .6), 2)
    for t in np.linspace(0, 1, 104): leg(.095 + .705 * t, sg * 1.2, R.uniform(.4, .75), 5, .002)
    for a in np.linspace(-1.5, 1.5, 15): leg(KNEE + .012 * math.cos(a), a, R.uniform(.4, .7), 5, .002)
for sg in (-1, 1):                                                                                        # her shoulders: from the collar out, and round into the sleeve
    for t in np.linspace(0, 1, 34): x = .058 + .134 * t; y = -.322 + .010 * t + .052 * max(0, t - .55) ** 2 / .2; add(CHEST, np.array([sg * x, y, -.016]) - WAIST, (sg * .85, 0, .53), R.uniform(.55, .85), 7)
    for _ in range(46): t = R.uniform(0, 1); x = .058 + .120 * t; add(CHEST, np.array([sg * x, -.318 + .010 * t + R.uniform(0, .05), .030]) - WAIST, (sg * .6, 0, .8), R.uniform(.3, .6), 6)
HIPJ_ = np.array([.067, HIPJ, 0]) - WAIST; JOINT[TL], JOINT[TR] = HIPJ_, HIPJ_ * (-1, 1, 1); JOINT[SL], JOINT[SR] = np.array([.0055, KNEE - HIPJ, 0]), np.array([-.0055, KNEE - HIPJ, 0])

for u, f, sg in ((UL, FL, 1), (UR, FR, -1)):
    for _ in range(330):                                                                                 # the sleeve; at the top it is the shoulder
        t, a = R.uniform(-.13, 1), R.uniform(0, 2 * math.pi); r = (.046 * math.sqrt(max(0, 1 - (t / .13) ** 2)) if t < 0 else .046 - .010 * t); add(u, (r * math.sin(a), t * ELB, r * math.cos(a)), (math.sin(a), 0, math.cos(a)), R.uniform(.22, .55), 6)
    for _ in range(280):
        t, a = R.uniform(-.06, 1), R.uniform(0, 2 * math.pi); r = .036 + .006 * max(0, t - .5) * 2; add(f, (r * math.sin(a), t * HANDL, r * math.cos(a)), (math.sin(a), 0, math.cos(a)), R.uniform(.22, .55), 6)
    for a in np.linspace(0, 2 * math.pi, 44): add(f, (.043 * math.sin(a), HANDL, .043 * math.cos(a)), (math.sin(a), 0, math.cos(a)), R.uniform(.6, 1), 7)      # the cuff
    for _ in range(120):                                                                                 # the hand
        t, a = R.uniform(0, 1), R.uniform(0, 2 * math.pi); r = .016 + .014 * math.sin(math.pi * min(1, t * 1.25)); add(f, (r * .62 * math.sin(a), HANDL + .008 + .075 * t, r * math.cos(a)), (math.sin(a), 0, math.cos(a)), R.uniform(.3, .55), 1)
    for k, (dz, L) in enumerate(((.018, .078), (.007, .058), (-.004, .054), (-.014, .044))):               # the first finger longest: it is what points
        for t in np.linspace(0, 1, 13): add(f, (R.normal(0, .002), HANDL + .078 + L * t, dz * (1 - .25 * t) + R.normal(0, .0015)), (0 if k & 1 else .5 * sg, 0, 1), .5, 1); add(f, (R.normal(0, .002), HANDL + .078 + L * t, dz * (1 - .25 * t)), (0, 0, -1), .45, 1)


def head(P, N, B, REG):                              # the face: only implied, as ever
    face = np.flatnonzero(REG == 2)
    for i in face[::5]:
        if abs(abs(P[i, 0]) - .031) < .021 and abs(P[i, 1] + .515) < .017: continue                          # (room for the eyes)
        r = math.hypot(P[i, 0] / .074, (P[i, 1] + .505) / .10); add(HEAD, P[i] - NECKP, N[i], .20 + .20 * B[i] + .22 * max(0, r - .5), 0)
    C, RAD = np.array([.004, -.55, -.030]), np.array([.106, .130, .134])
    for _ in range(150):
        u, v = R.uniform(-1, 1), R.uniform(0, 1); n = np.array([.8 * u, -.75 * v, 1 - .5 * v * v - .3 * u * u]); n /= np.linalg.norm(n); add(HEAD, C + np.array([.092, .118, .122]) * n - NECKP, n, .10, 0)
    TIP, CUT = -.418, -.546                          # a blunt bob, to the jaw, and a fringe to just over the eyes
    for s in range(150):
        fr = s % 5 == 0; sg = 1 if s & 1 else -1; a = R.uniform(0, .60) if fr else R.uniform(.62, math.pi); lift = 1 + R.uniform(0, .05); lit = R.uniform(.45, 1); d0 = np.array([.05 * sg, -1, .05]); d1 = np.array([sg * math.sin(a), 0, math.cos(a)])
        end = CUT + .012 * (a / .6) ** 2 if fr else TIP + .010 * math.cos(a)
        for t in np.linspace(.04, 1, 12 if fr else 24):
            q = t * (1.35 if fr else 1.75)
            if q < 1: w = q * math.pi / 2; dr = math.cos(w) * d0 / np.linalg.norm(d0) + math.sin(w) * d1; p = C + RAD * lift * dr; low = p[1] > end
            else: dr = d1; u = q - 1; p = C + RAD * lift * d1 * (1 + .10 * math.sin(min(1, u / .75) * math.pi * .8) - .07 * max(0, u - .45)); p[1] = C[1] + (end - C[1]) * u / .75; low = fr
            if low: break
            sh = .35 + .75 * math.exp(-((t - .30) / .09) ** 2) + .25 * t; add(HEAD, p - NECKP, dr / max(.25, math.hypot(dr[0], dr[2])), min(1, lit * sh), 4 if abs(t - .30) < .08 or lit > .93 else 3)      # (a ring of light round the crown)
    for sg in (-1, 1):
        for a in np.linspace(.62, math.pi, 46): add(HEAD, C + RAD * 1.03 * np.array([sg * math.sin(a), 0, math.cos(a)]) + (0, TIP + .010 * math.cos(a) - C[1], 0) - NECKP, (sg * math.sin(a), 0, math.cos(a)), R.uniform(.6, 1), 4)      # where it is cut
        for t in np.linspace(0, 1, 24): add(HEAD, C + RAD * 1.05 * np.array([sg * math.sin(.62), 0, math.cos(.62)]) + (0, (TIP - C[1]) * t, 0) - NECKP, (sg * .58, 0, .81), R.uniform(.5, .9), 4)
        for a in np.linspace(0, .60, 13): add(HEAD, C + RAD * 1.05 * np.array([sg * math.sin(a), 0, math.cos(a)]) + (0, CUT + .012 * (a / .6) ** 2 - C[1], 0) - NECKP, (sg * math.sin(a), 0, math.cos(a)), R.uniform(.5, .85), 4)


def four_bytes(F, at):
    """x, y, z, the direction it looks in and light | group -> a word for each point. Which quarter of the round it looks in (the direction's top two bits) says on which side of its part it is, so x and z need 6 bits and y 7, from the least that part has in
    that quarter (lo: x, y, z for each of the four); and a part has no more than 32 kinds of light and group (kind, from ka on)"""
    w, lo, kind, ka = [], [], [], []
    for a, b in zip(at, at[1:]):
        p = F[a:b]; az, c = p[:, 3] & 255, p[:, 4] & 255; L = np.array([p[az >> 6 == k][:, :3].min(0) if (az >> 6 == k).any() else [0] * 3 for k in range(4)]); d = p[:, :3] - L[az >> 6]; K = sorted(set(c.tolist())); k = np.searchsorted(K, c)
        assert d.min() >= 0 and (d.max(0) < (64, 128, 64)).all() and len(K) <= 32, (a, d.max(0), len(K)); v = az | k << 8 | d[:, 1] << 13 | d[:, 0] << 20 | d[:, 2] << 26
        q = np.stack([L[v >> 6 & 3, 0] + (v >> 20 & 63), L[v >> 6 & 3, 1] + (v >> 13 & 127), L[v >> 6 & 3, 2] + (v >> 26), v & 255, np.array(K)[v >> 8 & 31]], 1); assert (q == np.column_stack([p[:, :3], az, c])).all()      # (and back)
        w.append(v); lo.append(L.ravel()); ka.append(len(kind)); kind += K
    return np.concatenate(w), np.concatenate(lo), kind, ka


def done(arr, out, eyes):
    rows, at = [], [0]
    for k in range(11):
        A = np.array(pts[k]).reshape(-1, 7); A = A[R.random(len(A)) < np.array([.8, .7, .50, .52, .64, .85, .62, .93])[A[:, 5 + 1].astype(int)]]; A = A[R.permutation(len(A))];      # (as many as there is time for)
        q = np.round(A[:, :3] / U); assert not len(q) or abs(q).max() < 128, k; az = np.round(np.arctan2(A[:, 3], A[:, 4]) / (2 * math.pi) * 256).astype(int) & 255
        rows.append(np.stack([q[:, 0], q[:, 1], q[:, 2], az.astype(np.uint8).astype(np.int8), (np.clip(np.round(A[:, 5] * 15), 1, 15) * 8 + A[:, 6]).astype(int).astype(np.uint8).astype(np.int8)], 1)); at.append(at[-1] + len(A))
    F = np.concatenate(rows).astype(int); w, lo, kind, ka = four_bytes(F, at); arr("FIG", w, "uint32_t"); arr("FAR_LO", lo, "int8_t"); arr("FAR_KIND", kind, "uint8_t"); arr("FAR_KA", ka, "uint8_t"); arr("FAR_AT", at, "uint16_t"); assert max(abs(np.array(v)).max() for v in JOINT.values()) / U < 127; arr("FAR_JOINT", np.round(np.array([JOINT[k] for k in range(11)]) / U).astype(int), "int8_t")
    e = (eyes - NECKP) / U; out.append(f"#define FIG_N {len(F)}\n#define FAR_PARTS 11\n#define EYE_Y {round(e[1])}\n#define EYE_Z {round(e[2])}\n#define EYE_X {round(.030 / U)}"); return F
