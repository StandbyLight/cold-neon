# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""What the papers say about the box, read out of the firmware's own source. If a table there changes its shape, this stops with an error: better than a sheet that is wrong."""
import re, pathlib
R = pathlib.Path(__file__).resolve().parent.parent
def src(n): return (R / "src" / n).read_text(encoding="utf-8")
def strs(s): return re.findall(r'"([^"]*)"', s)
def table(text, name, n):
    m = re.search(re.escape(name) + r"\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S) or re.search(re.escape(name) + r"\[[^\]]*\]\s*=\s*\{(.*?)\}", text, re.S)
    if not m: raise SystemExit(f"facts: no table {name}")
    got = strs(m[1].split("}, *const")[0] if name == "SKY_" else m[1])
    if len(got) != n: raise SystemExit(f"facts: {name} has {len(got)}, expected {n}")
    return got
box, pages, power, score, over = (src(f + ".c") for f in ("box", "pages", "power", "score", "over"))
KNOBS = table(box, "KNOB_", 4)
SKY = table(pages, "SKY_", 6)
PASS = table(pages, "PAS_", 4)
PUNCH = table(power, "PNAME", 12)
PSHORT = table(power, "PSHORT", 12)
PDOES = table(power, "PDOES", 12)
SOUNDS = table(score, "INST", 8)
SONGS = re.findall(r'^\s*\{"([A-Z, ]+)", SC\(', score, re.M)
if len(SONGS) != 8: raise SystemExit("facts: eight songs expected")
tune = re.search(r"#define TUNE_\(tap\) (.*)", pages)[1]
PAGES = {}
for b, body in re.findall(r"\[B_(\w+)\] = (TUNE_\(\"[^\"]*\"\)|\{.*?\}\}\})", pages):
    s = strs(body)
    if body.startswith("TUNE_"): t = strs(tune); PAGES[b] = (t[0], s[0], t[1:])
    else: PAGES[b] = (s[0], s[1], s[2:])
PAGES["SEL"] = PAGES.pop("SCL")      # (B_SCL in the source; on the FM-1 it says SEL)
if set(PAGES) != {"SEL", "ENV", "LFO", "ARP", "EDIT", "SEQ", "SAVE", "PLAY", "GLO", "REC"}: raise SystemExit(f"facts: pages {sorted(PAGES)}")
SLEEP = [int(x) for x in re.search(r"SLP_\[10\] = \{([^}]*)\}", pages)[1].split(",")]
VERSION = re.search(r'VERSION\s*=\s*"([0-9.]+[a-z]?)"', (R / "web/build.py").read_text())[1]
SHORT = VERSION.rsplit(".", 1)[0]
# the MIDI numbers, checked against the code that takes them
for want in ("a == 43u", "a == 44u", "a == 45u", "a >= 20u && a <= 26u", "a >= 27u && a <= 34u", "a >= 35u && a <= 42u", "a >= 102u && a < 102u + P_N", "{Q_COME, Q_STAY, Q_DEEP, Q_FAST, Q_NOTES, Q_APART, Q_PACE, Q_SLEEP}"):
    if want not in box: raise SystemExit(f"facts: MIDI has changed: {want}")
CC = [("20-23", "KNOB 1 to 4: " + ", ".join(k.lower() for k in KNOBS)), ("24", "SELECT: how busy the music is"), ("25", "ALGORITHM: sound of your keys"), ("26", "PRESETS: song"),
      ("27, 28", "ENV: fade-in, ring-out"), ("29, 30", "LFO: vibrato depth, speed"), ("31, 32", "ARP: number of notes, time between"), ("33", "SEL: chord length"), ("34", "PLAY: sleep timer"),
      ("35-38", "volume: chords, melody, bass, your keys"), ("39-42", "volume: rain, city, bells and plucked notes, traffic"), ("43", "volume: a computer that plays over USB"), ("44", "LFO: key pressure"), ("45", "ENV: volume of the sound your keys have now"), ("102-113", "the twelve effects, from the lowest key")]
# and the ranges the manual gives in figures
for t, want in ((score, "v < 50 ? 60 + v * 40 / 50 : 100 + (v - 50) * 3"), (score, "v < 50 ? 20 + v * 80 / 50 : 100 + (v - 50) * 4"), (src("state.c"), "v < 50 ? 50 + (i32)v : 100 + ((i32)v - 50) * 2"), (pages, "q == Q_MORE ? 48"), (box, "S.snow > 0 ? 0 : CTL * 60 * 4"), (box, "S.early > 0 ? 0 : CTL * 60 * 5")):
    if want not in t: raise SystemExit(f"facts: a range has changed: {want}")
# the menu, and the player's own chords
menu = src("menu.c")
NAV_N = len(re.search(r"NAV_\[\] = \{([^}]*)\}", pages)[1].split(","))
MENU = [m for m in re.findall(r'\{"([^"]+)", (?:"[^"]*"|0), \w+', re.search(r"MN\[\] = \{(.*?)\n\};", menu, re.S)[1])]
PADS = table(score, "PK", 6)
KINDS = [x for x in table(score, "KD", 8)]
if KINDS != ["", "m", "7", "maj7", "m7", "sus2", "sus4", "dim"]: raise SystemExit(f"facts: the kinds of chords have changed: {KINDS}")
if "LQ[8] = {1, 2, 3, 4, 6, 8, 12, 16}" not in score or "own.o[8]" in score or "oc_t o[8]; u16 sc[8]" not in score: raise SystemExit("facts: eight chords, a quarter to four times as long")
if NAV_N != int(re.search(r"TO CHANGE THEM: PAGE 3 OF (\d+)", menu)[1]) or [x.strip() for x in re.search(r"NAV_\[\] = \{([^}]*)\}", pages)[1].split(",")][2] != "UI_OWN": raise SystemExit("facts: YOUR CHORDS is not page 3 any more, or the menu's own words are wrong")
def say(s): return s[0] + s[1:].lower()
