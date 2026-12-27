# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The trailer: python3 docs/trailer.py [second ..] [-play] [-same]. 1920 x 1080, just under two minutes. Sound and screen are the firmware's own (docs/film.c); the FM-1 round the screen is rendered (art/box, scene "play": build/box/play). One performance; over it, all the screens on one wall; the sign as the battery meter; four songs by themselves with the city's ten effects; then the name.
Seconds: stills to build/film.d/trailer-look.png. -play: only the sound. -same: the takes are there already. Out: build/docs/cold-neon-trailer.mp4 and trailer.jpg"""
import json, time, functools
import ad
from ad import *
from PIL import ImageFilter
W, H = 1920, 1080; P = R / "build/box/play"; ART = R / "docs/img/box"; OUTV = R / "build/docs/cold-neon-trailer.mp4"
ICE, HOT, SUN = (142, 203, 240), (237, 81, 65), (209, 196, 173); A0, IN = 79.5, 84.5; WIDE = .765; XF = 1.4      # the box's clock at the first picture and at the player's first chord (a full moment in the music); all of the FM-1; how long two takes overlap
b = lambda x: IN + x * Q
B = lambda x: IN - A0 + x * Q            # a beat of the performance, in the film
TAKES = [("t_a", 0.), ("t_5", 65.4), ("t_7", 73.4), ("t_8", 81.4), ("t_4", 89.4)]; T_L, T_E = 97.4, 103.; LEN = 112.6      # when each take comes in; the list, the name, the end
T_W, T_X = 42.3, 55.6; T_B, T_C = 59.8, 65.8      # the wall of screens, the battery: from, to
def performance():      # docs/ad.py's, with one knob after another, more time for the effects and a page
    h = Hand(SEED).turn(1, "PRESETS", 3, .3).turn(3, "ALGORITHM", 3, .3).turn(4, "KNOB 1", 5, .5).alone(6); r = random.Random(4)
    h.down(9, "REC").turn(9.7, "SELECT", 1, .05).up(10.3, "REC").down(12, "HOME").turn(12.3, "KNOB 1", 8, .3).up(13, "HOME").tap(13.6, "HOME").alone(15)
    h.turn(b(8), "KNOB 1", 12, 2.2).turn(b(11.5), "KNOB 2", 16, 2.4).turn(b(14.9), "KNOB 3", 12, 2.4).turn(b(18.1), "KNOB 4", 8, 1.4)
    def play(L, roll, early=0., m=0):
        for t, d, *n in L:
            j = r.uniform(-.012, .018)
            for i, x in enumerate(sorted(n)): h.keys(b(t + m) - early + j + i * roll, d * Q - i * roll, x - 53)
    play(PIANO[:-1], .035); play([(20, 9.4, 60, 63, 72)], .035); h.down(b(20.3), "HOME").turn(b(20.55), "KNOB 1", 1, .05)
    for t, k in ((21, 13), (24, 14), (28.1, 12)): h.keys(b(t), (29.2 - t) * Q, k)
    h.up(b(29.3), "HOME").tap(b(29.45), "HOME").alone(b(29.65)).turn(b(29.5), "ALGORITHM", 1, .05).turn(b(30), "KNOB 4", -8, 1)
    h.down(b(35.4), "LFO").turn(b(36.6), "KNOB 1", 7, 1.4).turn(b(39.6), "KNOB 1", -7, 1).up(b(41.6), "LFO").tap(b(41.9), "HOME")
    play(CHOIR, .02, .22, 4); h.turn(b(50.4), "KNOB 3", -13, 2).turn(b(51.4), "ALGORITHM", -1, .05); play(LAST, .05, 0, 4)
    return h
def song(i): return Hand(11 + i).turn(2, "PRESETS", i, .6).turn(4, "KNOB 1", 9, .5)
def city(i, a, clock, *ev):      # a song by itself, and what is started in the city: (second of the film, which: 0-5 GLO's, 6-9 REC's)
    h = song(i).alone(12)
    if i == 4: h.turn(5, "KNOB 2", 18, 1)
    for t, n in ev: t += clock - a; h.e.append((t - .05, "P", n, 0)); h.down(t, "GLO" if n < 6 else "REC").up(t + .012, "GLO" if n < 6 else "REC"); h.e += [(t + j * .02, "L", 0, 0) for j in range(1, 12)]      # (without its name on the screen: it stands beside it)
    return h, clock, clock + (LEN - a if a == TAKES[-1][1] else 8 + XF) + .4
def takes():      # name: the hand, from, to
    return {"t_a": (performance(), A0, A0 + TAKES[1][1] + XF + .4), "t_5": city(4, 65.4, 50, (66.4, 1), (69.1, 0), (67.4, 6)), "t_7": city(6, 73.4, 98, (69.6, 7), (75.4, 2)), "t_8": city(7, 81.4, 120, (12, 4), (77, 9)), "t_4": city(3, 89.4, 130, (14, 5), (88.2, 8), (85.2, 3))}
WALL = ["play", "chords", "shape", "vibrato", "arp", "melody", "fx", "band", "mix", "sleep", "events", "traffic", "all", "menu", "city"]
def meter():      # the sign as the battery runs down, while she stands on the left
    h = song(4).alone(12)
    for i in range(43): h.e.append((90.5 + T_B + 1.4 - T_X + i * .08, "V", 100 - i * 2, 0))
    return {"t_b": (h, 90.5, 90.5 + T_C - T_X + 1.5)}
def screens():      # every screen there is, and somebody at its knobs
    d = {}
    def H(i): return Hand(20 + i).turn(1, "PRESETS", i % 8, .3)
    def sway(h, *q):      # one knob after another, there and back
        for j, (k, c) in enumerate(q): h.turn(20.8 + j * 3.4, k, c, 2); h.turn(20.8 + j * 3.4 + 7, k, -c, 2)
        return h
    for i, (n, b_, q) in enumerate([("chords", "SEL", [("KNOB 1", 10), ("KNOB 2", -9)]), ("shape", "ENV", [("KNOB 1", 14), ("KNOB 2", 14)]), ("vibrato", "LFO", [("KNOB 1", 14), ("KNOB 2", 9)]), ("arp", "ARP", [("KNOB 1", 3), ("KNOB 2", -8)]),
                                   ("melody", "EDIT", [("KNOB 1", 14), ("KNOB 3", -7)]), ("sleep", "PLAY", [("KNOB 1", 5)]), ("events", "GLO", [("SELECT", 4)]), ("traffic", "REC", [("SELECT", 3), ("KNOB 2", -6)])]): d[n] = sway(H(i).down(18.5, b_), *q)
    h = H(3).down(18.5, "HOME").turn(21, "KNOB 1", 6, 1)
    for j, k in enumerate((13, 14, 12, 16)): h.keys(19 + j * 3.5, 3.8, k)
    d["fx"] = h; d["play"] = H(0).turn(20.5, "KNOB 1", 12, 2).turn(24, "KNOB 2", 14, 2).turn(27.5, "KNOB 3", 10, 2).keys(21, 2, 7, 11).keys(25, 2, 9, 14); d["city"] = H(6).alone(12)
    for n, m in (("band", 2), ("mix", 3)):
        h = H(4 + m)
        h.down(10, "OCT-", "OCT+").up(10.06, "OCT-", "OCT+").turn(11, "SELECT", 8 + m, 1)      # (the menu, pages 11 and 12)
        d[n] = sway(h, ("KNOB 1", -8), ("KNOB 2", 6), ("KNOB 3", -8))
    d["all"] = H(5).down(18.5, "OCT-"); d["menu"] = H(2).down(16, "OCT-").turn(17, "SELECT", -1, .1).up(18, "OCT-").turn(20.5, "KNOB 2", 9, 4).turn(27, "KNOB 2", 9, 4); return {"w_" + n: (d[n], 19.5, 19.5 + T_X - T_W + 1) for n in WALL}
# ---- words
@functools.lru_cache(400)
def words(lines, px, w=900, lead=1.08, slant=.19, glow=1):      # lines: ((text, color), ..): slanted, with a shadow, as a picture
    F = font(px, w); ws = [F.getlength(t) for t, c in lines]; n = int(max(ws)) + px; h = int(px * lead * len(lines) + px * .7); im = Image.new("RGBA", (n + int(h * slant), h), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for i, ((t, c), v) in enumerate(zip(lines, ws)): d.text(((n - v) / 2 + h * slant / 2, px * (.75 + i * lead)), t, tuple(c) + (255,), F, anchor="lm")
    im = im.transform(im.size, Image.AFFINE, (1, slant, -h * slant / 2, 0, 1, 0), Image.BICUBIC); a = im.getchannel("A"); o = Image.new("RGBA", (im.width + 60, im.height + 60), (0, 0, 0, 0)); s = Image.new("L", o.size); s.paste(a, (30, 38)); s = s.filter(ImageFilter.GaussianBlur(11)).point(lambda z: min(255, int(z * 1.25)))
    o.putalpha(s); sh = Image.new("RGBA", o.size, (11, 42, 60, 0)); q = Image.new("L", o.size); q.paste(a, (30, 33)); sh.putalpha(q); o = Image.alpha_composite(o, sh); t = Image.new("RGBA", o.size, (0, 0, 0, 0)); t.paste(im, (30, 30)); return Image.alpha_composite(o, t)
@functools.lru_cache(60)
def art(n, w): im = Image.open(ART / f"{n}.webp").convert("RGBA"); return im.resize((w, round(w * im.height / im.width)), Image.LANCZOS)
def put(im, p, x, y, a=1., from_="mm"):
    if a <= 0: return
    if a < 1: p = p.copy(); p.putalpha(p.getchannel("A").point(lambda z: int(z * a)))
    im.paste(p, (int(x - (p.width / 2 if from_[0] == "m" else 0)), int(y - p.height / 2)), p)
def vis(t, a, b, i=.35, o=.35): return max(0, min(1, (t - a) / i, (b - t) / o))
# ---- the FM-1
J = json.loads((P / "where.json").read_text()) if (P / "where.json").exists() else None
@functools.lru_cache(40)
def ren(n): return Image.open(P / f"{n}.png").convert("RGBA")
@functools.lru_cache(60)
def patch(kind, n):      # a key or button that is down: the piece of the picture and its soft edge
    q = J[kind][n]; x = [p[0] for p in q]; y = [p[1] for p in q]; b = [int(min(x)) - 8, int(min(y)) - 8, int(max(x)) + 9, int(max(y)) + 9]; m = Image.new("L", (b[2] - b[0], b[3] - b[1])); ImageDraw.Draw(m).polygon([(u - b[0], v - b[1]) for u, v in q], fill=255); return ren("down").crop(b), m.filter(ImageFilter.GaussianBlur(3)), b[:2]
def angle(n, tn, now):
    if n == "MASTER": return 9
    name = n if n[0] != "K" else "KNOB " + n[4]; cl = sum(q for t, r, q in tn if r == ROLE[name] and t <= now); return max(0, min(23, round(cl * 8 / 280 * 23))) if n[0] == "K" else 12 + max(-11, min(11, cl * 2))
@functools.lru_cache(200)
def knob(i, n, busy):      # a knob at one of its angles; its line is red only while it turns
    x, y = J["knobs"][n]; q = (int(x - 78), int(y - 68), int(x + 78), int(y + 84)); p = ren(f"k{i:02d}").crop(q)
    if not busy: a = np.asarray(p).copy(); yy, xx = np.mgrid[:a.shape[0], :a.shape[1]]; m = (np.hypot(xx - 78, yy - 68) < 46) & (a[..., 0].astype(int) - a[..., 2] > 45) & (a[..., 0] > 120); a[m, 1] = a[m, 0]; a[m, 2] = a[m, 0]; p = Image.fromarray(a)
    return p, q[:2]
@functools.lru_cache(2)
def base():
    im = ren("up").copy(); q = J["screen"]; cx, cy = sum(p[0] for p in q) / 4, sum(p[1] for p in q) / 4; m = Image.new("L", im.size); ImageDraw.Draw(m).rounded_rectangle([cx - 192, cy - 192, cx + 192, cy + 192], 44, fill=215); im.paste(Image.new("RGBA", im.size, (5, 7, 10, 255)), (0, 0), m.filter(ImageFilter.GaussianBlur(3))); return im
@functools.lru_cache(64)
def panel_(b, k, an, busy):
    im = base().copy()
    for n, i in zip(J["knobs"], an):
        im.paste(*knob(i, n, n in busy))
    for q in range(27):
        if k >> q & 1: p, m, o = patch("keys", q); im.paste(p, o, m)
    for n, i in BTN.items():
        if b >> i & 1: p, m, o = patch("buttons", n); im.paste(p, o, m)
    return im
def solve(dst, src):      # the eight numbers that take a point of the frame to one of the film
    A = []; B = []
    for (x, y), (u, v) in zip(dst, src): A += [[x, y, 1, 0, 0, 0, -u * x, -u * y], [0, 0, 0, x, y, 1, -v * x, -v * y]]; B += [u, v]
    return np.linalg.solve(np.array(A, float), np.array(B, float))
@functools.lru_cache(2)
def street(): im = Image.open(ART / "street.webp").convert("RGB"); a = np.asarray(im.filter(ImageFilter.GaussianBlur(5)).resize((2300, round(2300 * im.height / im.width)))).astype(np.float32) * .42; return Image.fromarray(a.astype(np.uint8))
def back(z, y=250): im = street(); s = 1 + .10 * z; w, h = W / s, H / s; x0, y0 = (im.width - w) / 2, y - 40 * z; return im.resize((W, H), Image.BILINEAR, box=(x0, y0, x0 + w, y0 + h))
def device(f, st, tn, k, dy=0, sg=0.):      # k: pixels of the frame for one of the render's; the more, the more the screen is in the middle
    q = J["screen"]; cx, cy = sum(p[0] for p in q) / 4, sum(p[1] for p in q) / 4; kf = 1080 / (q[3][1] - q[0][1]); g = max(0, min(1, (math.log(k) - math.log(.8)) / (math.log(kf) - math.log(.8)))); vx = 960 + (cx - 960) * g ** .55; vy = (590 + dy) * (1 - g ** .55) + cy * g ** .55; vx += sg * (.2375 * (q[1][0] - q[0][0]) - 400 / k); vy -= sg * .168 * (q[3][1] - q[0][1]); X = lambda x: W / 2 + (x - vx) * k; Y = lambda y: H / 2 + (y - vy) * k
    im = back(g); names = list(J["knobs"]); p = panel_(int(st[1]), int(st[2]), tuple(angle(n, tn, st[0]) for n in names), tuple(n for n in names if any(r == ROLE.get(n if n[0] != 'K' else 'KNOB ' + n[4]) and -.05 < st[0] - t < .4 for t, r, q in tn))); p = p.transform((W, H), Image.AFFINE, (1 / k, 0, vx - W / 2 / k, 0, 1 / k, vy - H / 2 / k), Image.BICUBIC); im.paste(p, (0, 0), p)
    d4 = [(X(a), Y(b)) for a, b in q]; n = 960; F = Image.fromarray(np.asarray(f)).resize((n, n), Image.NEAREST); c = solve(d4, [(0, 0), (n, 0), (n, n), (0, n)]); w = F.transform((W, H), Image.PERSPECTIVE, tuple(c), Image.BICUBIC)
    m = Image.new("L", (W, H)); ImageDraw.Draw(m).polygon(d4, fill=255); m = m.filter(ImageFilter.GaussianBlur(.8)); im.paste(w, (0, 0), m); return im
def dark(im, a, y0, y1, up=False):
    if a <= 0: return im
    q = np.asarray(im).astype(np.float32); r = np.linspace(1, 0, y1 - y0) if up else np.linspace(0, 1, y1 - y0); q[y0:y1] *= (1 - a * np.clip(r * 1.5, 0, 1))[:, None, None]; return Image.fromarray(q.astype(np.uint8))
# the camera: second, the render's scale. FULL: the screen is as high as the frame
FULL = 1080 / (J["screen"][3][1] - J["screen"][0][1]) * 1.0 if J else 4
CAM = [(0, FULL), (3.3, FULL), (5.6, WIDE), (B(7), WIDE), (B(8.2), 1.6), (B(13.6), 1.6), (B(15), WIDE), (B(24), WIDE), (B(25.4), 1.7), (B(29.4), 1.7), (B(31), WIDE), (B(34.2), WIDE), (B(35.8), 1.3), (T_W + 1, 1.3), (T_W + 1.1, WIDE), (T_X + 1.6, WIDE), (T_B + 1.2, FULL * 1.9), (T_C, FULL * 1.9), (T_C + 1.5, FULL), (LEN, FULL)]
def zoom(t):
    for (a, p), (b_, q) in zip(CAM, CAM[1:]):
        if a <= t <= b_: e = ease((t - a) / (b_ - a)); return math.exp(math.log(p) * (1 - e) + math.log(q) * e)
    return CAM[-1][1]
# what is said: from, to, lines. Below when the screen fills the frame, above the FM-1 when it doesn't
SAY = [(.3, 4.3, (("COLD NEON, free firmware for the M-VAVE FM-1", WHITE),)), (B(.8), B(7), (("The chords follow what you play", WHITE),)),
       (B(8), B(11.2), (("Knob 1: reverb", WHITE),)), (B(11.5), B(14.4), (("Knob 2: rain", WHITE),)), (B(14.9), B(17.8), (("Knob 3: glow, a brighter sound", WHITE),)), (B(18.1), B(20.3), (("Knob 4: drift, like old tape", WHITE),)),
       (B(20.6), B(25.2), (("Hold HOME and press keys for effects", WHITE),)), (B(30.6), B(34.2), (("Eight sounds for the keys", WHITE),)), (B(36), T_W - .1, (("Hold a button to see its settings", WHITE),))]
SAYW = [(T_W + .5, T_W + 7.6, "Fifteen screens show what each control does"), (T_W + 8.6, T_X - .1, "Every setting is also in one menu")]
from facts import SKY, PASS, SONGS, say
CITY = [(67, 68.9, 1), (68.9, 70.9, 0), (70.9, 74, 6), (74, 77.6, 7), (77.6, 82, 2), (82, 84.8, 4), (84.8, 90, 9), (90, 92.2, 5), (92.2, 94.4, 8), (94.4, 97.6, 3)]      # what is on when
LIST = ["Keys that feel how hard you press", "MIDI in and out", "Sound over USB, both ways", "Sleep timer, up to two hours"]
OX = 820
@functools.lru_cache(1)
def wall_():      # the wall: stone, and fifteen frames let into it
    n, g = 720, 84; w, h = 5 * (n + g) + g + 2 * OX, 3 * (n + g) + g + 640; z = Image.open(ART / "stone.webp").convert("RGB"); im = Image.new("RGB", (w, h))
    for x in range(0, w, z.width):
        for y in range(0, h, z.height): im.paste(z, (x, y))
    d = ImageDraw.Draw(im)
    for i in range(15):
        x, y = OX + g + i % 5 * (n + g), g + i // 5 * (n + g)
        for j in range(16): d.line([(x - j, y + n + j), (x - j, y - j), (x + n + j, y - j)], (10, 19, 24)); d.line([(x - j, y + n + j), (x + n + j, y + n + j), (x + n + j, y - j)], (91, 124, 139))
    return im
WV = [(0, 1.5, .52, 2.62), (3.4, 2.1, .52, 2.62), (4.6, 1.6, 1.5, 2.62), (7.8, 2.3, 1.5, 2.62), (9.4, 2.5, 1.76, 6.4), (99, 2.5, 1.76, 6.4)]      # where the camera is on it: second, column, row, how many columns wide
def wall(T, t):
    c = t - T_W; g, n = 84, 720; im = wall_().copy()
    for a, z in zip(WV, WV[1:]):
        if a[0] <= c <= z[0]: e = ease((c - a[0]) / (z[0] - a[0])); cx, cy = (a[i] * (1 - e) + z[i] * e for i in (1, 2)); wd = math.exp(math.log(a[3]) * (1 - e) + math.log(z[3]) * e); break
    p = n + g; bw = wd * p; bh = bw * H / W; x0 = min(max(OX + cx * p + g / 2 - bw / 2, 0), im.width - bw); y0 = min(max(cy * p + g / 2 - bh / 2, 0), im.height - bh)
    for i, m in enumerate(WALL):
        x, y = OX + g + i % 5 * p, g + i // 5 * p
        if x > x0 + bw or x + n < x0 or y > y0 + bh or y + n < y0: continue
        F, st, tn = T["w_" + m]; im.paste(Image.fromarray(np.asarray(F[min(len(F) - 1, int(c * FPS))])).resize((n, n), Image.NEAREST), (x, y))
    return im.resize((W, H), Image.LANCZOS, box=(x0, y0, x0 + bw, y0 + bh))
def side(im, a, w=470, right=False):      # darker toward the edge, for what is written there
    if a <= 0: return im
    q = np.asarray(im).astype(np.float32); r = 1 - .93 * a * np.clip((w - np.arange(w)) / 90, 0, 1); q[:, W - w:] *= r[::-1][None, :, None] if right else 1; q[:, :w] *= 1 if right else r[None, :, None]; return Image.fromarray(q.astype(np.uint8))
GRAY = (150, 164, 174)
def city_words(im, t):
    v = vis(t, T_C + 1.2, T_L + .2)
    if not v: return im
    im = side(side(im, v), v, right=True); put(im, words((("Ten visual effects", WHITE),), 40, 800, slant=0), 10, 96, v, "lm"); put(im, words((("add texture", WHITE),), 40, 800, slant=0), 10, 146, v, "lm"); put(im, words((("to the music", WHITE),), 40, 800, slant=0), 10, 196, v, "lm")
    for i, n in enumerate(SKY + PASS):
        on = max([vis(t, a, z, .2, .2) for a, z, k in CITY if k == i] + [0]); y = 320 + i * 66; col = tuple(int(g + (255 - g) * on) for g in GRAY); put(im, words(((say(n), col),), 32, 700, slant=0), 34, y, v, "lm")
        if on: ImageDraw.Draw(im).rectangle([42, y - 17, 48, y + 17], fill=tuple(int(z * on * v) for z in HOT))
    for (_, a), (_, z), k in zip(TAKES[1:], TAKES[2:] + [("", T_L + .4)], (4, 6, 7, 3)):
        u = vis(t, max(a + .5, T_C + 1.2), z + .3)
        if u: put(im, words((("Playing by itself", GRAY),), 28, 600, slant=0), 1500, 880, u, "lm"); put(im, words(((say(SONGS[k]), WHITE),), 40, 800, slant=0), 1494, 928, u, "lm"); put(im, words((("One of eight songs", GRAY),), 28, 600, slant=0), 1500, 974, u, "lm")
    return im
def picture(T, t):
    def take_(t, n): F, st, tn = T[TAKES[n][0]]; i = max(0, min(len(st) - 1, int((t - TAKES[n][1]) * FPS))); return F[i], st[i], tn
    n = max(i for i, (_, a) in enumerate(TAKES) if a <= t); im = None
    if t < T_L + .4:
        f, st, tn = take_(t, n); a = TAKES[n][1]
        if n and t < a + XF: w = ease((t - a) / XF); f = (np.asarray(take_(t, n - 1)[0]) * (1 - w) + np.asarray(f) * w).astype(np.uint8)
        if T_X + 1 < t < T_C + XF:
            F, st_, _ = T["t_b"]; w = ease(min(1, (t - T_X - 1) / 1.6)); q = np.asarray(F[min(len(F) - 1, int((t - T_X) * FPS))]).astype(np.float32); f = (np.asarray(f) * (1 - w) + q * w).astype(np.uint8) if t < TAKES[1][1] else (q * (1 - ease((t - TAKES[1][1]) / XF)) + np.asarray(take_(t, 1)[0]) * ease((t - TAKES[1][1]) / XF)).astype(np.uint8)
        k = zoom(t); sg = ease(max(0, min(1, (t - T_X - 2) / (T_B + 1.2 - T_X - 2)))) * (1 - ease(max(0, min(1, (t - T_C) / 1.5)))); hid = T_W + .5 < t < T_X - .5; im = None if hid else device(f, st, tn, k, -22 * max(0, min(1, (1 - k) / .2)), sg)
        if T_W < t < T_X: q = wall(T, t); o = min(1, (t - T_W) / .5, (T_X - t) / .5); im = q if im is None else Image.blend(im, q, max(0, o))
        for a, z, l in SAYW:
            v = vis(t, a, z)
            if v: im = dark(im, .9 * v, 760, H); put(im, words(((l, WHITE),), 66), 960, 975, v)
        v = vis(t, T_B + .5, T_C + .2)
        if v:
            im = side(im, .92 * v, 1010); lvl = 100 - 2 * max(0, min(42, int((t - T_B - 1.4) / .08))); y = 430
            for i, (l, px, c_) in enumerate((("The neon sign", 66, WHITE), ("is the battery meter", 66, WHITE), ("Fully red is full.", 38, (200, 212, 220)), ("It goes dark from the top as the battery drains.", 32, (200, 212, 220)))): put(im, words(((l, c_),), px, 900 if i < 2 else 650, slant=.19 if i < 2 else 0), 110 - px / 2 - 30 - (px * .17 if i < 2 else 0), y + (0, 78, 170, 220)[i], v, "lm")
            put(im, words(((f"{lvl} %", WHITE),), 74, 800, slant=0), 110 - 37 - 30, y + 330, v, "lm")
        im = city_words(im, t)
        for a, z, l in SAY:
            v = vis(t, a, z)
            if v: near = zoom((a + z) / 2) > 1.2; im = dark(im, .85 * v, 620, H) if near else im; put(im, words(l, 76 if near else 66), 960, 925 if near else 96, v)
        v = vis(t, .3, 3.9)
        if v: put(im, words((("Picture and sound: the real firmware, running in a simulator", (190, 204, 214)),), 24, 600, slant=0), 960, 1046, v)
    if T_L < t < T_E + .4:
        c = t - T_L; q = Image.blend(Image.new("RGB", (W, H)), back(.5, 300), .9); put(q, art("cutr", 980), 505 + 26 * (1 - ease(min(1, c / 1.6))), 560); pass
        for i, s in enumerate(LIST): v = vis(c, .5 + i * .45, 99); v > .5 and ImageDraw.Draw(q).ellipse([1026, 386 + i * 96, 1046, 406 + i * 96], fill=tuple(int(z * v) for z in HOT)); put(q, words(((s, WHITE),), 46, 800), 1042, 396 + i * 96, v, "lm")
        im = Image.blend(im, q, min(1, c / .4)) if c < .4 else q
    if t >= T_E: c = t - T_E; q = end(c); im = Image.blend(im, q, min(1, c / .4)) if c < .4 else q
    e = min(1, (t + .04) / .5, (LEN - t) / 1.2); return (np.asarray(im) * max(0, e)).astype(np.uint8) if e < 1 else np.asarray(im)
def end(c):
    im = Image.open(ART / "end.webp").convert("RGB"); s = 1.0 + .035 * min(1, c / 9); im = im.resize((W, H), Image.BICUBIC, box=(W / 2 - W / 2 / s, H / 2 - H / 2 / s, W / 2 + W / 2 / s, H / 2 + H / 2 / s)); q = np.asarray(im).astype(np.float32); q *= (1 - .55 * np.clip(np.linspace(1.5, -.4, H), 0, 1)[:, None, None] * np.clip(np.linspace(1.5, -.2, W), 0, 1)[None, :, None]); im = Image.fromarray(q.astype(np.uint8))
    put(im, art("title", 758), 480, 270, vis(c, .3, 99, .8)); a = vis(c, 1.4, 99, .6); q = np.asarray(im).astype(np.float32); q *= 1 - .8 * a * (np.clip(np.linspace(-6.4, 1.6, H), 0, 1)[:, None] * np.clip(np.linspace(3.4, -1.2, W), 0, 1)[None])[..., None]; im = Image.fromarray(q.astype(np.uint8)); put(im, words((("Free and open source. You install it from your browser.", WHITE),), 42, 800), 690, 962, a)
    put(im, words((("Picture and sound: the real firmware, running in a simulator. Not affiliated with M-VAVE.", (190, 204, 214)),), 22, 600, slant=0), 690, 1034, a); return im
def load(): return {n: (np.memmap(str(TMP / n) + ".rgb", np.uint8, "r").reshape(-1, 240, 240, 3), [[float(x) for x in l.split()] for l in open(str(TMP / n) + ".txt")], turns(h, 0)) for n, (h, _, _) in {**takes(), **meter(), **screens()}.items()}
def part(ab):
    T = load(); p = TMP / f"t{ab[0]:05d}.mkv"; e = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", "25", "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "12", "-threads", "1", str(p)], stdin=subprocess.PIPE)
    for i in range(*ab): e.stdin.write(picture(T, i / FPS).tobytes())
    e.stdin.close(); e.wait(); return p
def sound():      # the takes one after another, each over the end of the one before; a song that is much quieter or louder than the performance is brought closer to it
    s = np.zeros((int(LEN * SR), 2), np.float32); ref = None
    for i, (n, a) in enumerate(TAKES):
        z = np.fromfile(TMP / f"{n}.pcm", np.int16).reshape(-1, 2).astype(np.float32); e = (TAKES[i + 1][1] + XF) if i + 1 < len(TAKES) else LEN; z = z[:int((e - a) * SR)]; r = 20 * np.log10(np.sqrt((z ** 2).mean()) + 1); ref = ref or r; g = max(-3, min(6, ref - r - 1)) if i else 0; z = z * 10 ** (g / 20); f = int(XF * SR); w = np.linspace(0, np.pi / 2, f)[:, None]
        if i: z[:f] *= np.sin(w)
        if i + 1 < len(TAKES): z[-f:] *= np.cos(w)
        k = int(a * SR); m = min(len(z), len(s) - k); s[k:k + m] += z[:m]; print(f"{n}: {r - 90.3:.1f} dB, {g:+.1f}")
    s /= 32768; s.tofile(TMP / "trailer.pcm"); z = s.mean(1)      # (not cut off at the top: ffmpeg's limiter takes care of that)
    print("dB:", " ".join(f"{20 * np.log10(np.sqrt((z[i:i + 2 * SR] ** 2).mean()) + 1e-6):.0f}" for i in range(0, len(z) - SR, 2 * SR)), "peak", round(float(abs(s).max()), 2), f"{LEN:.1f} s")
def shoot(j): n, h, a, b_ = j; film(n, h, a, b_); return n
if __name__ == "__main__":
    t_ = time.time(); subprocess.run("gcc -O2 -w -fwrapv -o build/film docs/film.c -lm", shell=True, check=True, cwd=R); TMP.mkdir(parents=True, exist_ok=True); n = int(LEN * FPS)
    if "-same" not in sys.argv:
        with ProcessPoolExecutor(4) as x: list(x.map(shoot, [(n, *v) for n, v in {**takes(), **meter(), **screens()}.items()]))
    sound()
    if "-play" in sys.argv: raise SystemExit
    look = [float(q) for q in sys.argv[1:] if q[0] != "-"]
    if look:
        T = load(); w = Image.new("RGB", (640 * 4, 360 * ((len(look) + 3) // 4)))
        for i, q in enumerate(look): w.paste(Image.fromarray(picture(T, q)).resize((640, 360), Image.LANCZOS), (i % 4 * 640, i // 4 * 360))
        w.save(TMP / "trailer-look.png"); print(f"{time.time() - t_:.0f} s"); raise SystemExit
    step = n // 30 + 1
    with ProcessPoolExecutor(8) as x: ps = list(x.map(part, [(i, min(n, i + step)) for i in range(0, n, step)]))
    (TMP / "trailer-parts.txt").write_text("".join(f"file '{p}'\n" for p in ps))
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(TMP / "trailer-parts.txt"), "-f", "f32le", "-ar", "44100", "-ac", "2", "-i", str(TMP / "trailer.pcm"), "-af", f"volume=-1dB,alimiter=limit=0.9:level=0,afade=in:d=0.3,afade=out:st={LEN - 3.5:.2f}:d=3.4", "-ar", "48000", "-c:v", "libx264", "-preset", "slow", "-crf", "28", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-shortest", "-movflags", "+faststart", str(OUTV)], check=True)
    for p in ps: p.unlink()
    T = load(); Image.fromarray(picture(T, 27.0)).save(OUTV.with_name("trailer.jpg"), quality=88); print(OUTV, OUTV.stat().st_size // 1024, "KB", f"{LEN:.1f} s, made in {time.time() - t_:.0f} s")
