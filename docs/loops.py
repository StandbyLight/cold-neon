# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The short films: python3 docs/loops.py [name ..]. The firmware plays (docs/film.c), somebody presses its buttons by the scripts below, and what is pressed is drawn under the picture.
Out: build/docs/loops/NAME.mp4 (no sound, goes round without a seam) and NAME.png (for whoever has motion switched off)."""
import subprocess, sys, pathlib, math, numpy as np
from concurrent.futures import ProcessPoolExecutor
from PIL import Image, ImageDraw, ImageFont
R = pathlib.Path(__file__).resolve().parent.parent; OUT = R / "build/docs/loops"; TMP = R / "build/film.d"
BTN = {n: i for i, n in enumerate("FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+".split())}
ROLE = {"SELECT": 0, "ALGORITHM": 1, "PRESETS": 2, "KNOB 1": 3, "KNOB 2": 4, "KNOB 3": 5, "KNOB 4": 6}
RED, WHITE, DIM, BG = (226, 52, 34), (236, 238, 240), (120, 124, 130), (11, 12, 14)
WK = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]; BK = [(1, 0), (3, 1), (5, 2), (8, 4), (10, 5), (13, 7), (15, 8), (17, 9), (20, 11), (22, 12), (25, 14)]
def font(px, w=500):
    f = ImageFont.truetype(str(R / "assets/InterTight.ttf"), px); f.set_variation_by_axes([w]); return f
class Hand:
    """what the hand does, second by second"""
    def __init__(s, seed): s.e = [(0, "S", seed, 0)]; s.b = s.k = 0
    def down(s, t, *n): s.b |= sum(1 << BTN[x] for x in n); s.e.append((t, "B", s.b, 0)); return s
    def up(s, t, *n): s.b &= ~sum(1 << BTN[x] for x in n); s.e.append((t, "B", s.b, 0)); return s
    def tap(s, t, n): return s.down(t, n).up(t + .14, n)
    def keys(s, t, d, *k): s.e.append((t, "K+", sum(1 << x for x in k), 0)); s.e.append((t + d, "K-", sum(1 << x for x in k), 0)); return s
    def turn(s, t, n, clicks, d):
        for i in range(abs(clicks)): s.e.append((t + d * i / max(1, abs(clicks)), "E", ROLE[n], 1 if clicks > 0 else -1))
        return s
    def alone(s, t): return s.down(t, "OCT-", "OCT+").up(t + .06, "OCT-", "OCT+").down(t + .12, "OCT-", "OCT+").up(t + .18, "OCT-", "OCT+")      # the picture by itself: twice
    def script(s, end):
        out, k = [], 0
        for t, c, a, b in sorted(s.e, key=lambda x: (x[0], x[1] != "S")):
            if c == "K+": k |= a; c, a = "K", k
            elif c == "K-": k &= ~a; c, a = "K", k
            out.append(f"{t:.3f} {c} {a} {b}")
        return "\n".join(out + [f"{end:.3f} Q 0 0"]) + "\n"
def film(name, hand, a, b):
    TMP.mkdir(parents=True, exist_ok=True); p = TMP / name; exe = R / "build/film"
    subprocess.run([str(exe), str(p), str(a)], input=hand.script(b + .05), text=True, check=True)
    n = (p.parent / (name + ".rgb")).stat().st_size // 172800
    return np.memmap(str(p) + ".rgb", np.uint8, "r", shape=(n, 240, 240, 3)), [[float(x) for x in l.split()] for l in open(str(p) + ".txt")]
def turns(hand, a):
    """how far each knob has been turned by then, in clicks"""
    return sorted((t, r, d) for t, c, r, d in hand.e if c == "E")
def pill(d, x, y, w, h, r, on, S): d.rounded_rectangle([x, y, x + w, y + h], r, fill=RED if on else None, outline=RED if on else DIM, width=S * 2)
def strip(st, tn, now, show, words, S=2, W=720, H=150):
    """what is under the hands: the buttons and knobs of this film, the keys if they are in it, and what is done in words"""
    im = Image.new("RGB", (W * S, H * S), BG); d = ImageDraw.Draw(im); x = 28 * S; y = 22 * S; b, k = int(st[1]), int(st[2])
    for n in show:
        if n == "keys": continue
        if n in ROLE:
            c = [x + 28 * S, y + 28 * S]; cl = sum(q for t, r, q in tn if r == ROLE[n] and t <= now); busy = any(r == ROLE[n] and abs(t - now) < .15 for t, r, q in tn); a = math.radians(-225 + min(270, max(0, cl * 8)) if n.startswith("KNOB") else -90 + cl * 24)
            d.ellipse([c[0] - 25 * S, c[1] - 25 * S, c[0] + 25 * S, c[1] + 25 * S], outline=RED if busy else DIM, width=S * 2); d.line([c[0], c[1], c[0] + math.cos(a) * 19 * S, c[1] + math.sin(a) * 19 * S], fill=RED if busy else WHITE, width=S * 4)
            d.text((x + 64 * S, c[1]), n, WHITE, font(17 * S, 600), anchor="lm"); x += 64 * S + int(d.textlength(n, font(17 * S, 600))) + 24 * S
        else:
            f = font(20 * S, 650); on = b >> BTN[n] & 1; w = max(78 * S, int(d.textlength(n, f)) + 32 * S); pill(d, x, y + 4 * S, w, 46 * S, 10 * S, on, S); d.text((x + w / 2, y + 27 * S), n, WHITE, f, anchor="mm"); x += w + 20 * S
    if "keys" in show:
        w = W * S - 28 * S - x; p = w / 16; kw = p * .68
        for i, q in enumerate(WK): cx = x + (i + .5) * p; pill(d, cx - kw / 2, y + 30 * S, kw, 25 * S, kw / 2, k >> q & 1, S)
        for q, a in BK: cx = x + (a + 1) * p; pill(d, cx - kw / 2, y, kw, 25 * S, kw / 2, k >> q & 1, S)
    say = [w for t, w in words if t <= now]
    if say: d.text((28 * S, (112 if show else 75) * S), say[-1], WHITE, font(25 * S, 450), anchor="lm")
    return np.asarray(im.resize((W, H), Image.LANCZOS))
def loops():
    L = {}
    h = Hand(7).alone(16); L["she-walks"] = (h, 114, 126, [], [(0, "It plays by itself. The hologram walks around the city.")], 60, 1)
    h = Hand(3); h.keys(24.6, 1.5, 7).keys(26, 1.5, 11).keys(27.4, 2.2, 14).keys(29.4, 2.6, 4, 11); L["play"] = (h, 24, 33, ["keys"], [(0, "Play a key. The chords change to fit it.")], 130, 1)
    h = Hand(3).alone(16); h.turn(20.8, "KNOB 2", 18, 2.6); L["knobs"] = (h, 20, 31, ["KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4"], [(0, "Turn KNOB 2."), (23.4, "The rain gets heavier.")], 210, 1)
    h = Hand(3); h.down(21, "SEL").turn(22.3, "KNOB 1", 8, 1.5).turn(24.6, "KNOB 2", -9, 1.4).up(27.3, "SEL"); L["hold-a-button"] = (h, 20.4, 29.4, ["SEL", "KNOB 1", "KNOB 2"], [(0, "Hold a button."), (21.6, "Its settings appear. Turn a knob to change them."), (27.3, "Let go. The page closes after a few seconds.")], 100, 1)
    h = Hand(9); h.down(20.6, "HOME").keys(21.1, 6.4, 13).keys(22.9, 4.6, 16).keys(24.7, 2.8, 23).up(27.7, "HOME"); L["effects"] = (h, 20, 30, ["HOME", "keys"], [(0, "Hold HOME and press a key:"), (21.1, "Reverse."), (22.9, "Plus octave down."), (24.7, "Plus reverb only."), (27.2, "Let go of the keys, then of HOME.")], 150, 1)
    h = Hand(9); h.down(20.6, "HOME").turn(21.2, "KNOB 1", 8, 1.2).keys(23, 4.4, 22).keys(24.6, 2.8, 18).up(27.8, "HOME"); L["the-tape"] = (h, 20.2, 30, ["HOME", "KNOB 1", "keys"], [(0, "Hold HOME and turn KNOB 1: how strong."), (23, "Press keys. The tape shows what the effects do."), (27.5, "Let go.")], 105, 1)
    h = Hand(5).alone(16); h.down(20.8, "GLO").turn(21.6, "SELECT", 4, 1.2).up(23.6, "GLO"); L["snow"] = (h, 20, 146, ["GLO", "SELECT"], [(0, "Hold GLO and turn SELECT."), (23.6, "Let go. It snows for four minutes."), (26, "It snows for four minutes. (Sixteen times as fast)"), (139, "It snows for four minutes.")], 270, [(20, 1), (26, 16), (139, 1)])
    h = Hand(5).alone(16); h.down(20.8, "GLO").turn(21.6, "SELECT", 5, 1.4).up(23.8, "GLO"); L["dawn"] = (h, 20, 82, ["GLO", "SELECT"], [(0, "Hold GLO and turn SELECT."), (23.8, "Let go. The sun starts to rise."), (26, "The sun rises. (Twelve times as fast)")], 230, [(20, 1), (25, 12), (78, 1)])
    h = Hand(7).alone(16); h.down(20.8, "REC").turn(21.6, "SELECT", 1, .4).up(23, "REC"); L["metro"] = (h, 20, 38, ["REC", "SELECT"], [(0, "Hold REC and turn SELECT: METRO TRAIN."), (23, "Let go. The train crosses the city.")], 225, 1)
    return L
def one(name):
    hand, a, b, show, words, poster, speed = loops()[name]; f, st = film(name, hand, a, b); tn = turns(hand, a)
    idx = list(range(len(st))) if speed == 1 else []
    if not idx:
        i = 0.
        while i < len(st) - 1: idx.append(int(i)); i += [v for t, v in speed if t <= st[int(i)][0]][-1]
    last, frames, was = None, [], None
    for i in idx:
        key = (st[i][1], st[i][2], sum(1 for t, *_ in tn if t <= st[i][0]), any(abs(t - st[i][0]) < .15 for t, *_ in tn), len([1 for t, _ in words if t <= st[i][0]]))
        if key != was: last, was = strip(st[i], tn, st[i][0], show, words), key
        frames.append(np.vstack([np.repeat(np.repeat(f[i], 3, 0), 3, 1), last]))
    n, m = len(frames), 12      # the end goes over into the beginning
    for j in range(m): w = (j + 1) / (m + 1); frames[n - m + j] = (frames[n - m + j] * (1 - w) + frames[j] * w).astype(np.uint8)
    frames = frames[m:] if n > 60 else frames; OUT.mkdir(parents=True, exist_ok=True); Image.fromarray(frames[min(poster, len(frames) - 1)]).save(OUT / f"{name}.png", optimize=True)
    p = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "720x870", "-r", "25", "-i", "-", "-an", "-c:v", "libx264", "-preset", "slow", "-tune", "animation", "-crf", "24", "-pix_fmt", "yuv420p", "-color_primaries", "bt709", "-colorspace", "bt709", "-vf", "scale=out_color_matrix=bt709", "-movflags", "+faststart", str(OUT / f"{name}.mp4")], stdin=subprocess.PIPE)
    for x in frames: p.stdin.write(x.tobytes())
    p.stdin.close(); p.wait(); (TMP / f"{name}.rgb").unlink(); (TMP / f"{name}.pcm").unlink()
    return f"{name}: {len(frames) / 25:.1f} s, {(OUT / (name + '.mp4')).stat().st_size // 1024} KB"
if __name__ == "__main__":
    subprocess.run("gcc -O2 -w -fwrapv -o build/film docs/film.c -lm", shell=True, check=True, cwd=R)
    with ProcessPoolExecutor(4) as x:
        for s in x.map(one, sys.argv[1:] or list(loops())): print(s)
