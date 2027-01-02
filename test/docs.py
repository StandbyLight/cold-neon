# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The papers say what the firmware does: python3 test/docs.py. Every name, page and number is looked up in the source (docs/facts.py stops if a table changed); the words on the sheet's buttons are pinned to what the code calls them; what has been made is no older than what it says"""
import sys, re, pathlib, html as H
R = pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0, str(R / "docs"))
import facts as F, sheet, pages, card, plain
bad = []
def ck(ok, s):
    if not ok: bad.append(s); print("  FAIL", s)
txt = lambda h: H.unescape(re.sub(r"\s+", " ", re.sub(r"<[^>]+>", " ", re.sub(r"<style.*?</style>|<script.*?</script>", "", h, flags=re.S))))
S, M, Q, I = (txt(x) for x in (sheet.html("letter"), pages.manual(), pages.quick(), pages.index()))
for l in (F.SONGS, F.SOUNDS, F.PUNCH, F.SKY, F.PASS):
    for w in l:
        for n, p in (("sheet", S), ("manual", M)): ck(w.lower().replace(",", "") in p.lower().replace(",", ""), f"{n}: {w}")
for b, (t, tap, rows) in F.PAGES.items():
    for r in rows: ck(r.lower() in M.lower(), f"manual: {b}: {r}")
for d, l in ((plain.KNOBS, F.KNOBS), (plain.SOUNDS, F.SOUNDS), (plain.EFFECTS, F.PUNCH), (plain.SHORTFX, F.PUNCH), (plain.SKY, F.SKY), (plain.PASS, F.PASS), (plain.ROWS, [r for _, _, x in F.PAGES.values() for r in x])): ck(set(d) == set(l), f"plain.py: {set(d) ^ set(l)}")
for x in ["YOUR CHORDS", "CLEAR CHORDS", "STAY IN THIS SONG", "CHORD SOUND", "SOUND VOLUME", "its own instrument", "CHORD", "PICK", "MOVE", "KIND", *plain.PICK]: ck(x in M, f"manual: {x}")
for x in F.PADS[1:] + [k for k in F.KINDS if k not in ("", "m")]: ck(x.lower() in M.lower(), f"manual: {x}")
ck(set(plain.PADS) == set(F.PADS), "plain.py: PADS"); ck(f"through its {F.NAV_N} pages" in M, "manual: how many pages the menu has"); ck("RESCUE MODE" in M, "manual: RESCUE MODE")
# words that say nothing to somebody who has never seen the box
for n, p in (("sheet", S), ("manual", M), ("quick", Q), ("index", I)):
    for w in ("goes home", "go home", "somebody answers", "all the way.", "the sky lifts", "leave it alone and", "the last ones, for a moment", "how much happens to"): ck(w not in re.sub(r"\b[A-Z]{2,}\b", "", p).lower(), f"{n}: unclear: {w}")
# what a tap does, as the code says it
box = F.box; TAP = {"SEL": ("next chord", "NEXT CHORD"), "EDIT": ("new melody", "NEW MELODY"), "SEQ": ("play melody again", "MELODY AGAIN"), "PLAY": ("band off, or on", "BAND OFF"), "HOME": ("effects off", "ALL OFF"), "SAVE": ("keep this melody", "MELODY KEPT"), "ENV": ("soft, slow notes", "QUICK NOTES"), "LFO": ("vibrato", "VIBRATO LOW"), "ARP": ("several notes per key", "M.spread2"), "GLO": ("lightning", "sky_now()"), "REC": ("passing car", "passes(S.pas"), "FX": ("freeze the reverb", "REVERB STAYS FROZEN")}
for b, (say, code) in TAP.items():
    ck(sheet.B[b][0] == say, f"sheet: {b} says {sheet.B[b][0]}"); ck(re.search(rf"B_{b}\b[^\n]*{re.escape(code)}|{re.escape(code)}", box), f"box.c: {b}: no {code}")
ck(set(sheet.B) == set(TAP), "every button is on the sheet"); ck(F.SKY[0] == "LIGHTNING" and F.PASS[0] == "PASSING CAR", "what GLO and REC bring first")
ck("b <= (S.bye > 1 ? 5 : 3) ? 2 : b <= (S.bye ? 12 : 8) ? 1 : 0" in box, "8 % and 3 %"); ck(all(w in card.PSHORT for w in ("TREMOLO", "REVERB")), "card")
ck(F.VERSION in M and F.SHORT in S and F.SHORT in I, "the version"); ck(f"## {F.VERSION} " in (R / "docs/CHANGELOG.md").read_text(), "CHANGELOG: this version"); RM = (R / "README.md").read_text(); ck(f"Version {F.VERSION} " in RM, "README: this version"); [ck((R / x).exists(), f"README: a link to nothing: {x}") for x in re.findall(r'(?:src="|\]\()(?!@|https?:)([^")#]+)', RM)]
for n, p in (("sheet", S), ("manual", M), ("quick", Q), ("index", I)): ck("—" not in p and "undefined" not in p and "None" not in p, f"{n}: stray signs")
o = R / "build/docs"
if (o / "manual.html").exists():
    for n, f in (("quick", pages.quick), ("manual", pages.manual), ("index", pages.index), ("printing", pages.printing)): ck((o / f"{n}.html").read_text() == f(), f"build/docs/{n}.html is old: bash docs/make.sh")
    for s in ("letter", "a4"): ck((o / f"sheet-{s}.html").read_text() == sheet.html(s), f"sheet-{s} is old"); ck((o / f"sheet-plain-{s}.html").read_text() == sheet.html(s, True), f"sheet-plain-{s} is old")
    for a in re.findall(r'(?:href|src|poster)="([^"#]+)"', "".join((o / f"{n}.html").read_text() for n in ("quick", "manual", "index", "printing"))):
        if not re.match(r"\.\./|https?:|data:", a) and not a.startswith(tuple(filter(None, pages.W.values()))): ck((o / a.split("#")[0]).exists(), f"a link to nothing: {a}")
    ids = set(re.findall(r'id="?([\w-]+)', pages.manual()))
    for a in re.findall(r'href="?#([\w-]+)', pages.manual()): ck(a in ids, f"manual: no #{a}")
    for p, src in [(f, f.with_suffix(".html")) for f in o.glob("*.pdf")]: ck(p.stat().st_mtime >= src.stat().st_mtime - 1, f"{p.name} is older than its page: docs/on-the-mac.sh")
print(f"docs: {len(bad)} wrong"); sys.exit(bool(bad))
