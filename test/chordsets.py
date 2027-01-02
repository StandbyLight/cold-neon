#!/usr/bin/env python3
"""Chords for the page YOUR CHORDS that sound good, fit the song they are played in, and show what the page can do.
   chordsets.py make [SEED]              -> build/chordsets.json: for each song, every progression of its list in a few settings; test/chordhear.py records them and picks
   chordsets.py events NAME [quick] [clean]   -> what a hand would do on the box, as MIDI on channel 16: "wait_ms status a b" a line (test/chordsets.c plays it into the box on the PC; over USB the same goes into a real one)
Not by chance: which chords (they are written down here, in the song's own key and its scale, at most one from outside), the root in the bass, what the song leaves out (some hold only two of the four notes: those two have to say which chord it is), how long (long enough for the slow ones to open). By dice: how each chord lies on the keys, among the ways that lead on well from the one before; which instruments, among pairs that differ and in an order one can follow; which chord stays longer."""
import json, random, sys, itertools
from pathlib import Path
R = Path(__file__).resolve().parent.parent; OUT = R / "build/chordsets.json"; KEPT = R / "test/chordsets.json"      # the ones that were picked, A to H
N = ["C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]; K = {"": (0, 4, 7), "m": (0, 3, 7), "7": (0, 4, 7, 10), "maj7": (0, 4, 7, 11), "m7": (0, 3, 7, 10), "sus2": (0, 2, 7), "sus4": (0, 5, 7), "dim": (0, 3, 6)}
S = ["SONG", "BRASS", "SOFT HUM", "CHOIR", "ORGAN", "REED"]; BRASS, HUM, CHOIR, ORGAN, REED = 1, 2, 3, 4, 5; LQ = [.25, .5, .75, 1, 1.5, 2, 3, 4]
SONGS = ["Last tram", "Wet neon", "Nobody home", "Morning, maybe", "Night market", "Lost signal", "Top floor", "After curfew"]
SCALE = [(0, 2, 3, 5, 7, 8, 10), (0, 1, 3, 5, 7, 8, 10), (0, 2, 4, 5, 7, 9, 10), (0, 2, 3, 5, 7, 8, 10), (0, 2, 3, 5, 7, 9, 10), (0, 2, 4, 5, 7, 9, 11), (1, 3, 4, 6, 8, 10, 11), (1, 2, 4, 6, 8, 9, 11)]      # as in src/score.c
PROG = [
 ["Cm7 Abmaj7 Ebmaj7 Bb", "Cm7 Fm7 Abmaj7 Gm7", "Abmaj7 Gm7 Cm7 Bb", "Cm7 Ebmaj7 Fm7 Dbmaj7", "Cm7 Bb Abmaj7 Gsus4", "Fm7 Cm7 Abmaj7 Bb"],
 ["Dbmaj7 Eb Fm7 Abmaj7", "Fm7 Dbmaj7 Abmaj7 Eb", "Dbmaj7 Cm7 Fm7 Bbm7", "Fm7 Abmaj7 Dbmaj7 F#maj7", "Bbm7 Dbmaj7 Fm7 Eb", "Dbmaj7 Fm7 Bbm7 Cm7"],
 ["Dm7 Bbmaj7 Fmaj7 C", "Bbmaj7 Am7 Dm7 Gm7", "Fmaj7 Am7 Bbmaj7 Bbm", "Dm7 Fmaj7 Gm7 Ebmaj7", "Gm7 Bbmaj7 Dm7 C", "Dm7 Am7 Bbmaj7 Gm7"],
 ["Ebmaj7 Gm7 Abmaj7 Abm", "Abmaj7 Bb Cm7 Gm7", "Ebmaj7 Cm7 Abmaj7 Bbsus4", "Ebmaj7 Dbmaj7 Abmaj7 Bb", "Cm7 Abmaj7 Ebmaj7 Gm7", "Abmaj7 Ebmaj7 Fm7 Bbsus4"],
 ["Gm7 Ebmaj7 Bbmaj7 F", "Gm7 C7 Ebmaj7 Dm7", "Ebmaj7 Dm7 Gm7 F", "Cm7 F7 Bbmaj7 Ebmaj7", "Gm7 Dm7 Ebmaj7 F", "Gm7 Bbmaj7 Cm7 D7"],
 ["Am7 Fmaj7 C G", "Fmaj7 Em7 Am7 G", "Am7 Em7 Fmaj7 Fm", "Dm7 Am7 Fmaj7 Esus4", "Am7 C G Dm7", "Fmaj7 G Am7 Em7"],
 ["Emaj7 F# Abm7 Dbm7", "Emaj7 B Abm7 F#", "Dbm7 Abm7 Emaj7 B", "Emaj7 Ebm7 Dbm7 F#sus4", "Abm7 Emaj7 B F#", "Bmaj7 Ebm7 Emaj7 Em"],
 ["F#m7 Dmaj7 A E", "Dmaj7 E F#m7 Dbm7", "Bm7 Dmaj7 F#m7 E", "F#m7 Dbm7 Dmaj7 Gmaj7", "F#m7 A Dmaj7 Bm7", "Dmaj7 Amaj7 Bm7 F#m7"]]
HELD = [(0, 1, 2, 3), (0, 1, 2, 3), (0, 3), (1, 2, 3), (0, 2), (1, 2), (0, 1, 2, 3), (0, 1, 2, 3)]      # which of the four notes the song's chords really hold
MID = [64, 63, 65, 62, 64, 62, 69, 63]; PACE = [100, 95, 150, 135, 80, 110, 100, 160]      # where they lie, how long a chord stays
TWO = {0: [(BRASS, CHOIR), (CHOIR, BRASS), (HUM, BRASS)], 1: [(CHOIR, BRASS), (HUM, REED), (CHOIR, REED)], 2: [(HUM, REED), (HUM, CHOIR), (CHOIR, REED)], 3: [(BRASS, CHOIR), (HUM, BRASS), (CHOIR, ORGAN)], 4: [(ORGAN, REED), (ORGAN, BRASS), (HUM, ORGAN)], 5: [(REED, CHOIR), (REED, HUM), (CHOIR, BRASS)], 6: [(ORGAN, CHOIR), (HUM, ORGAN), (ORGAN, BRASS)], 7: [(BRASS, HUM), (BRASS, CHOIR), (CHOIR, REED)]}
def parse(x): r = x[:2] if x[1:2] in ("b", "#") else x[0]; return N.index(r), x[len(r):]
def ways(song, root, kind):
    want = [(root + i) % 12 for i in K[kind]]; third = want[1]; held = HELD[song]; out = []; lo, hi = max(53, MID[song] - 11), min(79, MID[song] + 12)
    for v in itertools.combinations([n for n in range(lo, hi + 1) if n % 12 in want], 4):
        pc = [n % 12 for n in v]; g = [b - a for a, b in zip(v, v[1:])]; cost = 0.
        if set(pc) != set(want) or min(g) < 2 or max(g) > 9 or not 9 <= v[3] - v[0] <= 21 or pc.count(third) > 1: continue
        h = [pc[k] for k in held]
        if third not in h: continue
        if len(held) == 2: cost += 0 if (want[3] if len(want) > 3 and song != 5 else root) in h else 3
        if kind == "maj7" and any(b % 12 == root and a % 12 == want[3] for a, b in itertools.combinations(v, 2)): cost += 4      # the root a semitone, or an octave and one, above the seventh: that rubs
        if v[0] < 58 and g[0] < 5: cost += 2 if g[0] > 2 else 5
        cost += (12 - (v[3] - v[0])) * .8 if v[3] - v[0] < 12 else 0      # (open sounds better)
        cost += sum(1.2 for x in g if x < 3) + abs(sum(v) / 4 - MID[song]) * .5; out.append((cost, v))
    out.sort(); return out[:14]
def step(p, v): d = [abs(x - y) for x, y in zip(p, v)]; t = d[3]; return sum(d) * .55 + (1.8 if t == 0 else 0 if t <= 4 else (t - 4) * 1.5) + sum(1.5 for x in d if x > 5)
def lay(song, chs, rnd):            # round and round: the last one leads back to the first. A little dice in what each way costs, so that there are several
    V = [[(c + rnd.random() * 2.5, v) for c, v in ways(song, *x)] for x in chs]; best = None
    for c0, a in V[0][:8]:
        cost = {a: (c0, [a])}
        for w in V[1:]: cost = {v: min(((c + step(p, v) + cv, path + [v]) for p, (c, path) in cost.items()), key=lambda x: x[0]) for cv, v in w}
        c = min(((c + step(p, a), path) for p, (c, path) in cost.items()), key=lambda x: x[0])
        if best is None or c[0] < best[0]: best = c
    return best
def make(seed):
    rnd = random.Random(seed); out = []
    for song in range(8):
        for i, prog in enumerate(PROG[song]):
            chs = [parse(x) for x in prog.split()]; off = sum(any((r + j) % 12 not in SCALE[song] for j in K[k]) for r, k in chs); assert off <= 1, (SONGS[song], prog)
            for take in range(3):
                got = lay(song, chs, rnd); assert got, (SONGS[song], prog); cost, vs = got; a, b = TWO[song][take]; third = rnd.choice([s for s in (HUM, CHOIR, REED, BRASS) if s not in (a, b)])
                how = rnd.choice(["turns", "turns", "pairs", "lifts", "climbs"]); snd = {"turns": [a, b, a, b], "pairs": [a, a, b, b], "lifts": [a, a, a, b], "climbs": [a, third, a, b]}[how]
                ln = rnd.choice([[1, 1, 1, 1], [1, 1, 1, 2], [1, 1, 1, 1], [1.5, .5, 1, 1] if PACE[song] < 105 else [1, 1, 1, 2]])
                out.append({"id": f"{song}{i}{take}", "song": song, "cost": round(cost / 4, 2), "how": how, "chords": [{"name": x, "notes": list(v), "bass": r, "sound": s, "length": l} for x, (r, _), v, s, l in zip(prog.split(), chs, vs, snd, ln)]})
    OUT.write_text(json.dumps(out, indent=1)); return out
def quick_(p):      # for a video: each chord some six seconds, with CHORD LENGTH at its shortest. The slow songs' too, so that they have time to open
    f = 6. / (7.9 * PACE[p["song"]] / 100); near = lambda x: min(LQ, key=lambda q: abs(q - x) / x); return dict(p, chords=[dict(c, length=near(c["length"] * f)) for c in p["chords"]])
def events(p, quick=False, clean=False):
    if quick: p = quick_(p)
    e = []; cc = lambda c, v, w=90: e.append((w, 0xBF, c, v)); note = lambda n, d, w: e.append((w, 0x9F, n, 100 if d else 0)); tap = lambda b: (note(b, 1, 120), note(b, 0, 90))
    e.append((300, 0xB0, 26, p["song"] * 16 + 8)); tap(14); tap(15); tap(15)      # the song; the menu, and on to its third page
    if clean:                      # whatever is there goes first: the last one, KNOB 4 left until it asks, a moment, once more
        for _ in range(10): cc(15, 63); [cc(18, 63, 40) for _ in range(10)]; cc(18, 63, 750); e.append((750, 0xB0, 3, 0))
    for c in p["chords"]:
        for i, n in enumerate(c["notes"]): note(36 + n - 53, 1, 60 if not i else 12)
        for i, n in enumerate(c["notes"]): note(36 + n - 53, 0, 160 if not i else 8)
    cc(15, 65, 300)      # KNOB 1: from the last place on to the first chord
    for c in p["chords"]:
        l = LQ.index(c["length"]) - 3; b = (c["bass"] - c["notes"][0] + 6) % 12 - 6
        if b: cc(16, 65); cc(16, 65); [cc(17, 65 if b > 0 else 63) for _ in range(abs(b))]; cc(16, 63); cc(16, 63)      # KNOB 2 to BASS, KNOB 3: the root (played in, a chord has its lowest note there)
        if l: cc(16, 63); [cc(17, 65 if l > 0 else 63) for _ in range(abs(l))]
        if c["sound"]: [cc(13, 65) for _ in range(c["sound"] + 1)]
        cc(15, 65)
    note(6, 1, 120); note(6, 0, 700)      # HOME held: the city
    if quick: e.append((50, 0xB0, 33, 0))
    return e, p
def load(name): return next(x for f in (KEPT, OUT) if f.exists() for x in json.loads(f.read_text()) if x["id"] == name)
def text(p): return f'{SONGS[p["song"]]:15} ' + "  ".join(f'{c["name"]}[{S[c["sound"]].lower()},{c["length"]}]' for c in p["chords"])
if __name__ == "__main__":
    if sys.argv[1] == "make":
        for p in make(int(sys.argv[2]) if len(sys.argv) > 2 else 1): print(p["id"], p["cost"], text(p))
    else:
        ev, p = events(load(sys.argv[2]), "quick" in sys.argv, "clean" in sys.argv)
        for x in ev: print(*x)
        print("#", len(p["chords"]), *(" ".join(map(str, c["notes"] + [c["sound"], LQ.index(c["length"]) - 3, 36 + c["bass"]])) for c in p["chords"]))
