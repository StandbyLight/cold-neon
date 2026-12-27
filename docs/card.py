# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The card to print: python3 docs/card.py OUTDIR writes card.svg and test-piece.svg (what is raised, in millimetres) and card.scad, which makes the solids of them.
Made for a 0.4 mm nozzle: letters 5 mm and taller, no stroke thinner than 0.8 mm (this measures it, and stops if one is)."""
import sys, pathlib, numpy as np
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.svgLib.path import parse_path
from fontTools.pens.recordingPen import RecordingPen
from PIL import Image, ImageDraw, ImageFilter
from facts import *
W, H = 240, 100
class Pen:
    def __init__(s, wght):
        s.f = instancer.instantiateVariableFont(TTFont(R / "assets/InterTight.ttf"), {"wght": wght}, overlap=instancer.OverlapMode.KEEP_AND_SET_FLAGS)
        s.g, s.m, s.cap = s.f.getGlyphSet(), s.f.getBestCmap(), s.f["OS/2"].sCapHeight
    def text(s, x, y, t, mm, anchor="l", track=.05):
        """t, its capitals mm tall, standing on y; back: the path, where it ends"""
        k = mm / s.cap; adv = [s.g[s.m[ord(c)]].width * k + mm * track for c in t]; w = sum(adv) - mm * track; x -= {"l": 0, "m": w / 2, "r": w}[anchor]; o = []
        for c, a in zip(t, adv):
            p = SVGPathPen(s.g, ntos=lambda v: f"{v:.3f}".rstrip("0").rstrip(".")); s.g[s.m[ord(c)]].draw(TransformPen(p, (k, 0, 0, -k, x, y))); o += own([q + "Z" for q in p.getCommands().split("Z") if q.strip()]); x += a
        return o, x
def flat(path):
    """the corners of an outline, its curves in short pieces"""
    r = RecordingPen(); parse_path(path, r); cur, all_, pts = None, [], []
    for op, a in r.value:
        if op == "moveTo": cur = a[0]; pts = [cur]
        elif op == "lineTo": cur = a[0]; pts.append(cur)
        elif op == "curveTo":
            p0 = cur; pts += [tuple((1 - t) ** 3 * p0[j] + 3 * t * (1 - t) ** 2 * a[0][j] + 3 * t * t * (1 - t) * a[1][j] + t ** 3 * a[2][j] for j in (0, 1)) for t in (i / 8 for i in range(1, 9))]; cur = a[2]
        elif op == "qCurveTo":
            q = list(a)
            for i in range(len(q) - 1): e = q[i + 1] if i == len(q) - 2 else tuple((q[i][j] + q[i + 1][j]) / 2 for j in (0, 1)); p0 = cur; pts += [tuple((1 - t) ** 2 * p0[j] + 2 * t * (1 - t) * q[i][j] + t * t * e[j] for j in (0, 1)) for t in (k / 6 for k in range(1, 7))]; cur = e
        elif pts: all_.append(pts); pts = []
    return all_
def area(p): return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1])) / 2
def inside(q, p):
    n = False
    for (x0, y0), (x1, y1) in zip(p, p[1:] + p[:1]):
        if (y0 > q[1]) != (y1 > q[1]) and q[0] < (x1 - x0) * (q[1] - y0) / (y1 - y0) + x0: n = not n
    return n
def loops_(p):
    """an outline that crosses itself (P, R, D: the bow goes through the stem), as several that don't"""
    n = len(p)
    for i in range(n):
        a, b = p[i], p[(i + 1) % n]
        for j in range(i + 2, n):
            if (j + 1) % n == i: continue
            c, d = p[j], p[(j + 1) % n]; u = (b[0] - a[0], b[1] - a[1]); v = (d[0] - c[0], d[1] - c[1]); k = u[0] * v[1] - u[1] * v[0]
            if abs(k) < 1e-12: continue
            s, t = ((c[0] - a[0]) * v[1] - (c[1] - a[1]) * v[0]) / k, ((c[0] - a[0]) * u[1] - (c[1] - a[1]) * u[0]) / k
            if 1e-6 < s < 1 - 1e-6 and 1e-6 < t < 1 - 1e-6: x = (a[0] + s * u[0], a[1] + s * u[1]); return loops_(p[:i + 1] + [x] + p[j + 1:]) + loops_([x] + p[i + 1:j + 1])
    return [p]
def line(q): return "M" + "L".join(f"{x:.3f} {y:.3f}" for x, y in q) + "Z"
def own(paths):
    """a letter's outlines lie over each other; each hole goes with the outline it is a hole in, so that no other stroke is cut by it"""
    Q = [q for p in paths for q in loops_(flat(p)[0]) if abs(area(q)) > 1e-4]; outs = [[line(q), q] for q in Q if area(q) > 0]
    for q in Q:
        if area(q) < 0: min((o for o in outs if all(inside(z, o[1]) for z in q)), key=lambda o: area(o[1]))[0] += line(q)
    return [o[0] for o in outs]
def ring(x, y, w, h, r, t=1.0):
    def rr(x, y, w, h, r, cw):
        return (f"M{x + r:g} {y:g}H{x + w - r:g}A{r:g} {r:g} 0 0 1 {x + w:g} {y + r:g}V{y + h - r:g}A{r:g} {r:g} 0 0 1 {x + w - r:g} {y + h:g}H{x + r:g}A{r:g} {r:g} 0 0 1 {x:g} {y + h - r:g}V{y + r:g}A{r:g} {r:g} 0 0 1 {x + r:g} {y:g}Z" if cw else
                f"M{x + r:g} {y:g}A{r:g} {r:g} 0 0 0 {x:g} {y + r:g}V{y + h - r:g}A{r:g} {r:g} 0 0 0 {x + r:g} {y + h:g}H{x + w - r:g}A{r:g} {r:g} 0 0 0 {x + w:g} {y + h - r:g}V{y + r:g}A{r:g} {r:g} 0 0 0 {x + w - r:g} {y:g}Z")
    return [rr(x, y, w, h, r, 1) + rr(x + t, y + t, w - 2 * t, h - 2 * t, r - t, 0)]
def dot(x, y, r): return f"M{x - r:g} {y:g}A{r:g} {r:g} 0 0 1 {x + r:g} {y:g}A{r:g} {r:g} 0 0 1 {x - r:g} {y:g}Z"
def svg(w, h, ps): return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}">' + "".join(f'<path d="{p}"/>' for p in ps) + "</svg>\n"
def card():
    B, o = Pen(740), []
    o += B.text(8, 13, "HOME + KEY", 7)[0] + B.text(W - 8, 12.4, "LEFT LIGHT, RIGHT FULL", 5, "r")[0]
    p = (W - 12) / 7
    for i, k in enumerate((0, 2, 4, 6, 7, 9, 11)): cx = 6 + (i + .5) * p; q, e = B.text(cx, 47.5, PSHORT[k], 5, "m", .02); o += ring(cx - 15.5, 37, 31, 16, 4) + q; assert 2 * (e - cx) < 27.6, PSHORT[k]
    for k, cx, w in ((1, 35.5, 36), (3, 73.4, 36.8), (5, 105.6, 24.5), (8, 166.0, 31), (10, 203.0, 39.5)):      # as wide as their words need, and near enough to where the keys are
        q, e = B.text(cx, 28.5, PSHORT[k], 5, "m", .01); o += ring(cx - w / 2, 18, w, 16, 4) + q
        if 2 * (e - cx) > w - 4.4: raise SystemExit(f"card: {PSHORT[k]} sticks out of its key")
    o += B.text(122.4, 32.0, "SL", 11.5, "l", .02)[0] + [dot(143.6, 21.8, 2.5)]      # (where the keyboard has no black key: who made it)
    L = [("TAP HOME", "ALL OFF"), ("GLO + SELECT", "WEATHER"), ("REC + SELECT", "TRAFFIC"), ("PLAY + KNOB 1", "SLEEP")]; Q = [("OCT- + OCT+", "MENU"), ("OCT- + SEL", "MIDI OUT"), ("OCT- + FX", "USB KEYS"), ("ANY + HOME", "RESET PAGE")]
    for x0, x1, c in ((8, 64, L), (126, 178, Q)):
        for i, (a, b) in enumerate(c): y = 65.4 + i * 9.4; o += B.text(x0, y, a, 5)[0] + B.text(x1, y, b, 5)[0]
    return o
def test():
    B, o, y = Pen(740), [], 9.0
    for mm in (4, 5, 6, 7): o += B.text(5, y, f"LOOP {mm}", mm)[0]; y += mm + 4
    return o + ring(42, 5, 32, 16, 4) + B.text(58, 15.5, "WATER", 5, "m")[0] + ring(42, 25, 32, 11, 3, .8)
SCAD = '''// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Standby Light. COLD NEON's card. What is raised comes from card.svg beside this file (docs/card.py)
part = "card";      // "card" or "test"
base = 2.0;         // the card, black. The color changes above this
raise = 0.6;        // the letters, white
only = "both";      // "base" and "letters" by themselves, for a printer that changes colors by itself
size = part == "test" ? [79, 42] : [240, 100];
module plate() { linear_extrude(base) offset(5, $fn = 64) offset(-5) square(size); }
name = part == "test" ? "test-piece" : "card";
module letters() { translate([0, 0, base - .01]) linear_extrude(raise + .01) offset(delta = .05) import(str(name, ".svg"), dpi = 25.4, $fn = 10); }      // (a little fatter than they are drawn: the thin strokes)
if (only != "letters") color("#17181b") plate();
if (only != "base") color("#f4f5f6") letters();
'''
def raised(ps, w, h):
    """a picture of it, 40 dots a millimetre, with the .05 mm that card.scad puts round it"""
    S = 40; full = np.zeros((h * S, w * S), bool)
    for p in ps:
        im = Image.new("1", (w * S, h * S)); d = ImageDraw.Draw(im)
        for q in flat(p): d.polygon([(x * S, y * S) for x, y in q], fill=int(area(q) > 0))
        full |= np.asarray(im)
    return np.asarray(Image.fromarray((full * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(5))) > 0, S
if __name__ == "__main__":
    out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    for n, f, w, h in (("card", card, W, H), ("test-piece", test, 79, 42)):
        ps = f(); m, S = raised(ps, w, h); (out / f"{n}.svg").write_text(svg(w, h, ps)); Image.fromarray((m * 255).astype(np.uint8)).resize((w * 8, h * 8)).save(out / f"{n}-flat.png")
        # runs across and down: a stroke's width where it stands upright or lies flat
        runs = []
        for a in (m, m.T):
            d = np.diff(np.pad(a.astype(np.int8), ((0, 0), (1, 1))), axis=1); s, e = np.where(d == 1), np.where(d == -1); q = (e[1] - s[1]) / S; runs.append(q)
        print(f"{n}: upright strokes from {np.percentile(runs[0], 2):.2f} mm, flat ones from {np.percentile(runs[1], 2):.2f} mm; {m.mean() * 100:.0f} % raised")
    (out / "card.scad").write_text(SCAD)
