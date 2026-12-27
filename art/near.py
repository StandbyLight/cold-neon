# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# figures 0 to 4, head and shoulders (art/gen.py runs this where it stands)
pts = []                                       # x y z, azimuth of the normal, light, group (0 face, 1 neck, 2 coat, 3 hair, 4 hair's edge)


DROP = {0: 0, 1: .014, 2: .026, 3: .026, 4: .018}[V]      # a longer neck: what is under it is lower
SHORT = V >= 2
def add(p, n, b, g):
    if V:
        p = np.array(p, float); p[1] += DROP * (1 if g == 2 else min(1, max(0, (p[1] + .415) / .08)) if g == 1 else 0)
    pts.append((p[0], p[1], p[2], n[0], n[2], b, g))


face = np.flatnonzero(REG == 2)
for i in face[::3]:                            # the face is only implied: a few dim points, more of them along the edge of the cheek and the jaw
    r = math.hypot(P[i, 0] / .074, (P[i, 1] + .505) / .10)
    add(P[i], N[i], 0.15 + 0.17 * B[i] + .26 * max(0, r - .5), 0)
for i in np.flatnonzero((REG == 0) & (P[:, 1] < -0.335) & (np.abs(P[:, 0]) < 0.075)):
    if V and abs(P[i, 0]) > .052: continue                                    # (what is wider than a neck is the coat's)
    add(P[i], N[i], (0.2 * B[i] + .20) * min(1, .35 + max(0, P[i, 1] + .40) / .05) if V else 0.25 * B[i] + .10, 1)

for k in range(420):                           # the brow, up to the hair: hardly lit, but it is there
    u, v = R.uniform(-1, 1), R.uniform(0, 1)
    n = np.array([.8 * u, -.75 * v, 1 - .5 * v * v - .3 * u * u]); n /= np.linalg.norm(n)
    add(np.array([.004, -.55, -.030]) + np.array([.092, .118, .122]) * n, n, .07, 0)

# the hair: strands from a parting, over the skull, past the face, and straight down to the collar
C, RAD = np.array([.004, -.55, -.030]), np.array([.106, .130, .134])
for s in range(330 if not SHORT else 300):
    a = R.uniform(.50, math.pi)                # how far round from the front it falls
    sg = 1 if R.random() < .5 else -1
    root = 1.02 - 2.15 * min(1, a / 2.6) + R.normal(0, .10)                    # where on the parting it starts: front strands in front
    d0 = np.array([sg * .05, -math.cos(root), math.sin(root)])
    lift = 1 + R.uniform(-.015, .05)
    lit = R.uniform(.35, 1) ** 1.5 * (1.25 if a < .8 else 1)
    end, ph = (-.408 + .016 * math.cos(a) + R.normal(0, .006) if SHORT else -.300 + R.normal(0, .008)), R.uniform(0, 6.28)
    top = [0, .02]
    n1, n2 = (9, 10) if SHORT else (9, 17)
    for k in range(n1 + n2):
        k2 = k + R.uniform(-.5, .5)
        if k < n1:
            t = max(0, k2 / n1)
            d1 = np.array([sg * math.sin(a), 0, math.cos(a)])
            w = math.acos(np.clip(d0 @ d1 / np.linalg.norm(d0), -1, 1))
            dr = (math.sin((1 - t) * w) * d0 + math.sin(t * w) * d1) / math.sin(w)
            p = C + RAD * lift * dr
        else:
            t = np.clip((k2 - n1 + .5) / n2, 0, 1)
            a2 = a + (1 - math.exp(-t * 4)) * max(0, .98 - a) * .9              # the ones in front swing aside: the face is between them
            dr = np.array([sg * math.sin(a2), 0, math.cos(a2)])
            p = C + RAD * lift * dr * (1 + .05 * t - .10 * max(0, t - .8) / .2 if not SHORT else 1 + .07 * math.sin(t * 2.4) - .20 * max(0, t - .55) ** 2 / .2)
            p[1] = C[1] + (end - C[1]) * t
            p[0] += .003 * math.sin(t * 9 + ph)
        sh = .55 + .45 * math.exp(-((k - 5.5) / 3) ** 2) + .25 * math.exp(-((k - 19) / 4) ** 2)     # it shines on the crown, and again by the jaw
        add(p, dr, lit * sh, 4 if lit > .8 else 3)

# the coat: a high collar, open at the throat, and the shoulders under it. Its own light is the city's
if V == 4:                                                                    # all of a person: the arms nearer to the body, and the coat falls from the waist to the knee
    pb, J = d["primary_bones"], d["joint_rest"]
    for sh_, bones, sg in ((7, (7, 8, 9), 1), (11, (11, 12, 13), -1)):
        k = np.isin(pb, bones) & (REG == 0); c_, s_ = math.cos(.27), math.sin(.27) * sg
        for M_, o_ in ((P, J[sh_]), (N, 0)):
            q = M_[k] - o_; M_[k] = np.stack([q[:, 0] * c_ - q[:, 1] * s_, q[:, 0] * s_ + q[:, 1] * c_, q[:, 2]], 1) + o_
    for _ in range(1500):
        t, a = R.uniform(0, 1) ** .8, R.uniform(0, 2 * math.pi); fold = 1 + .035 * math.sin(a * 7 + 1) * t
        w_, dp = (.098 + .092 * t ** .8) * fold, (.082 + .070 * t) * fold
        add((w_ * math.sin(a), -.075 + .50 * t, -.004 + dp * math.cos(a)), (math.sin(a), 0, math.cos(a)), (.50 + .12 * math.sin(a * 7 + 1)) * R.uniform(.6, 1.1), 2)
    for a in np.linspace(0, 2 * math.pi, 150): add((.190 * math.sin(a), .425, -.004 + .152 * math.cos(a)), (math.sin(a), 0, math.cos(a)), .8, 2)      # the hem
    for t in np.linspace(0, 1, 110): add((.014 + .012 * t, -.25 + .67 * t, .09 + .062 * t), (0, 0, 1), .8, 2)                                       # where it closes
    for a in np.linspace(0, 2 * math.pi, 90): add((.104 * math.sin(a), -.075, -.004 + .088 * math.cos(a)), (math.sin(a), 0, math.cos(a)), .8, 2)      # the belt
    body = (REG == 0) & (P[:, 1] > -0.335) & ((P[:, 1] < -0.06) | np.isin(pb, (7, 8, 9, 11, 12, 13)))
else: body = (REG == 0) & (P[:, 1] > -0.335) & (P[:, 1] < -0.10) | (REG == 0) & (V > 0) & (P[:, 1] < -.30) & (P[:, 1] > -.36) & (abs(P[:, 0]) > .052)
for i in np.concatenate([np.flatnonzero(body)] * (1 if V == 4 else 2)):
    if abs(P[i, 0]) < 0.05 and P[i, 2] > 0 and P[i, 1] < -0.27:
        continue
    q = P[i] + N[i] * np.array([.020, .008, .014]) + R.normal(0, .004, 3)
    q[2] = min(q[2], .085 + .2 * (q[1] + .30))                                  # (it is a coat: it hangs straight)
    fade = 1 if V == 4 else np.clip((-0.095 - q[1]) / (0.12 if not V else .05), .12, 1)
    add(q, N[i], (.52 + .1 * B[i]) * fade * R.uniform(.5, 1.1), 2)
for a in np.linspace(math.pi / 2 + .42, 2.5 * math.pi - .42, 250 if V < 4 else 90):             # the collar, from one side of the throat round the back to the other
    back = (1 - math.sin(a)) / 2
    top, bot = -0.345 - 0.065 * back - .012, -0.285 + 0.01 * back
    if V: top = -.338 - .022 * back                                           # (a low one: the neck is to be seen)
    for k in range(6):
        t = k / 5 if k in (0, 5) else R.uniform(0, 1)
        y = top + (bot - top) * t
        rr = 0.083 + 0.018 * (1 - t) + .012 * t
        n = np.array([math.cos(a), 0, math.sin(a)])
        add((rr * 1.12 * math.cos(a), y, -0.032 + rr * math.sin(a)), n, (.95 if k == 0 else .28) * R.uniform(.55, 1), 2)
for sgn in (-1, 1):                                                           # the lapels' two edges
    for t in np.linspace(0, 1, 90):
        add((sgn * (0.040 - 0.026 * t), -0.335 + 0.16 * t, 0.066 + 0.062 * t), (sgn * .3, 0, 1), (1 - .8 * t) * R.uniform(.5, .9), 2)
A = np.array(pts)
A = A[R.permutation(len(A))]
x, y, z = [np.clip(np.round(v / U), -127, 127) for v in (A[:, 0], A[:, 1] - CY, A[:, 2] + .02)]
az = np.round(np.arctan2(A[:, 3], A[:, 4]) / (2 * math.pi) * 256).astype(int) & 255
A = A[:6500]; x, y, z, az = [v[:6500] for v in (x, y, z, az)]              # (as many as there is time for)
arr("FIG", np.stack([x, y, z, az.astype(np.uint8).astype(np.int8), np.clip(np.round(A[:, 5] * 15), 1, 15) * 8 + A[:, 6]], 1).astype(np.int8), "int8_t")
out.append(f"#define FIG_N {len(A)}\n#define FIGV {V}\n#define EYES {int(os.environ.get("EYES", "3"))}\n#define NECK {round((-.445 - CY) / U)}\n#define LOWA {60 if not V else 88 if V != 4 else 92}\n#define LOWN {90 if not V else 42}\n#define LOWC {40 if not V else 78}")
hd = d["positions"][REG == 3]
out.append(f"#define EYE_Y {round((hd[:, 1].mean() - CY) / U)}\n#define EYE_Z {round((hd[:, 2].mean() + .02) / U)}\n#define EYE_X {round(0.031 / U)}")

# what hints at a face: soft shade, nothing drawn. x and y as the points have them, 4 units a step; the light comes from her left (x > 0)
ey, hy = round((hd[:, 1].mean() - CY) / U), round((hd[:, 1].mean() - CY) / U) - 40
gx, gy = np.meshgrid(np.arange(20) * 4 - 38, np.arange(26) * 4 + hy + 2)
G_ = lambda x, y, sx, sy, a: a * np.exp(-((gx - x) / sx) ** 2 - ((gy - y) / sy) ** 2)
K_ = float(os.environ.get("HINTS", "1"))
sh = sum(G_(s * 14, ey - 1, 9, 6, .30) for s in (-1, 1)) + G_(-5, ey + 11, 4.5, 11, .26) + G_(0, ey + 25, 7, 4, .22) - G_(3, ey + 12, 3, 12, .16) + G_(0, ey + 34, 10, 3, .20) + G_(0, ey + 43, 8, 3.5, .17) + sum(G_(s * 25, ey + 27, 7, 12, .22) for s in (-1, 1)) - sum(G_(s * 20, ey + 13, 7, 6, .10) for s in (-1, 1))
arr("HINT", np.clip(np.round(32 * (1 - K_ * sh)), 12, 38).astype(int), "uint8_t"); out.append(f"#define HINT_Y {hy}")

