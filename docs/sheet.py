# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The cheat sheet, two sides: python3 docs/sheet.py letter|a4 [plain] > out.html. In color, or plain: black on white, to save ink. The front is the FM-1 itself, with a word on every control; the back is what one forgets."""
import sys
from parts import *
from look import A, NIGHT
import plain
RED = 'var(--red)'
SIZE = {"letter": ("11in 8.5in", 1056, 816), "a4": ("297mm 210mm", 1123, 794)}
def knob(x, name, what, sub="", big=False, t=-140):
    return f'<div class="kn {"big" if big else ""}"><svg viewBox="0 0 48 48"><circle cx="24" cy="24" r="{21 if big else 19}" fill="none" stroke="currentColor" stroke-width="1.6"/><path d="M24 24V7" transform="rotate({t} 24 24)" stroke="{RED}" stroke-width="3" stroke-linecap="round"/></svg><em>{name}</em><b>{what}</b><small>{sub}</small></div>'
def btn(n, tap, hold):
    return f'<div class="bt">{cap(n)}<p class="t">{TAP}<b>{tap}</b></p><p class="h">{HOLD}<span>{hold}</span></p></div>'
def lit(s): return s.replace("[", '<i class="lt">').replace("]", "</i>")
# what a tap and a hold do. The words for a hold follow the pages' own titles (test/docs.py looks them up)
B = {"FX": ("freeze the reverb", "only while you hold"), "SEL": ("next chord", "chord length, volumes"), "ENV": ("soft, slow notes", "slow start and end, volume"),
     "LFO": ("vibrato", "depth, speed, pressure"), "EDIT": ("new melody", "busier, keep it, volume"), "GLO": ("lightning", "pick snow, sunrise ..."),
     "HOME": ("effects off", "+ a key: effects, see back"), "SAVE": ("keep this melody", "same settings as EDIT"), "ARP": ("several notes per key", "how many, how fast"),
     "SEQ": ("play melody again", "same settings as EDIT"), "PLAY": ("band off, or on", "sleep timer"), "REC": ("passing car", "pick a train, a siren ...")}
ROWS = ("FX SEL ENV LFO EDIT GLO".split(), "HOME SAVE ARP SEQ PLAY REC".split())
def keybed(w, h, mark):
    p = w / 16; kw = p * .7; kh = h * .43; o = []
    def key(cx, cy, k):
        on, c = mark(k); o.append(f'<rect x="{cx - kw / 2:.1f}" y="{cy - kh / 2:.1f}" width="{kw:.1f}" height="{kh:.1f}" rx="{kw / 2:.1f}" fill="none" stroke="currentColor" stroke-width="1.4"/><path d="M{cx:.1f} {cy - kh * .22:.1f}V{cy + kh * .22:.1f}" stroke="{c}" stroke-width="3" stroke-linecap="round"/>')
    for i, k in enumerate(WHITE): key((i + .5) * p, h * .77, k)
    for k, a in BLACK: key((a + 1) * p, h * .25, k)
    return f'<svg class="kb" viewBox="0 0 {w} {h}">{"".join(o)}</svg>'
def front():
    left = knob(0, "MASTER", "volume", t=30) + knob(0, "SELECT", "busier or calmer", t=-20) + knob(0, "PRESETS", "song", "one of eight", t=-60) + knob(0, "ALGORITHM", "your sound", "one of eight", t=-60)
    say4 = ("echo of a large room", "you hear and see it", "a brighter sound", "wavers like old tape")
    top = "".join(knob(0, f"KNOB {i + 1}", KNOBS[i].lower(), say4[i], True) for i in range(4))
    grid = "".join(btn(n, *B[n]) for r in ROWS for n in r)
    names = lambda a: "".join(f"<li>{say(x)}</li>" for x in a)
    return f'''<section class="page"><header>{TITLE}<p>Plays slow night music by itself.<br>Listen, or play along.</p>
<div class="key"><span>{TAP} tap</span><span>{HOLD} hold: opens its settings</span><span>{TURN} turn</span><span><b>+</b> hold the first, press the second</span></div></header>
<div class="box"><div class="l">{left}<div class="oct"><div>{cap(OCTM)}{cap(OCTP)}</div><p>{TAP}<b>move your keys an octave</b></p><p class="r1">{HOLD}<span>OCT&minus;: the settings</span></p><p><u>both</u><span>the menu</span></p></div></div>
<figure><img src="{PIC}" alt="The screen: a city at night, a figure of light between the houses, a red sign, a man on the walkway"><figcaption>Touch a control and the bottom line says its name.</figcaption></figure>
<div class="rr"><div class="k4">{top}</div><div class="k12">{grid}</div></div>
<div class="keys">{keybed(960, 138, lambda k: (0, "var(--slit)"))}<p><b>Play any key.</b> The chords change to fit your notes. Stop, and an instrument answers.</p></div></div>
<div class="lists"><div><h2>PRESETS: songs</h2><ol>{names(SONGS)}</ol></div><div><h2>ALGORITHM: sounds for your keys</h2><ol>{names(SOUNDS)}</ol></div><div class="one"><h2>GLO: weather and light</h2><ul>{names(SKY)}</ul></div><div class="one s"><h2>REC: traffic</h2><ul>{names(PASS)}</ul></div></div></section>'''
def effects():
    w, H = 1000, 262; p = w / 7; o = []
    def one(k, cx, top):
        y = 14 if top else 142; f = "none"
        o.append(f'<g transform="translate({cx:.1f} {y})"><rect x="-64" y="0" width="128" height="106" rx="16" fill="{f}" class="fk" stroke="currentColor" stroke-width="1.6"/><path d="M-10 13H10" stroke="{RED}" stroke-width="3.4" stroke-linecap="round"/>'
                 f'<text y="41" class="en">{say(PUNCH[k])}</text>' + "".join(f'<text y="{61 + j * 15}" class="ed">{l}</text>' for j, l in enumerate(wrap(plain.SHORTFX[PUNCH[k]], 21))) + f'<text y="{100}" class="ek">{NOTE[k]}</text></g>')
    for i in range(7): one(WHITE[i], (i + .5) * p, False)
    for k, a in BLACK[:5]: one(k, (a + 1) * p, True)
    return f'<svg class="fxs" viewBox="0 0 {w} {H}">{"".join(o)}</svg>'
def wrap(s, n):
    out = [""]
    for w in s.split():
        if len(out[-1]) + len(w) + 1 > n and out[-1]: out.append("")
        out[-1] = (out[-1] + " " + w).strip()
    return out
def lamp(level):
    n = 5; on = round(level * n / 100); r = "".join(f'<rect x="4" y="{4 + i * 15}" width="20" height="12" rx="2" fill="{RED if i >= n - on else "none"}" stroke="{RED if i >= n - on else "var(--hair)"}" stroke-width="1.4"/>' for i in range(n))
    return f'<div><svg viewBox="0 0 28 80">{r}</svg><b>{level}&nbsp;%</b></div>'
def co(a, b, what, sep="+"): return f'<div class="co"><span>{a}{"<u>" + sep + "</u>" + b if b else ""}</span><p>{what}</p></div>'
def back():
    T = f'{TURN}'
    combos = [co(cap("GLO"), T + "SELECT", "pick an event, let go (the first two flash): " + ", ".join(x.lower() for x in SKY[:3]) + ", " + ", ".join(x.lower() for x in SKY[3:])), co(cap("REC"), T + "SELECT", "pick what passes: " + ", ".join(x.lower() for x in PASS)),
              co(cap("PLAY"), T + "KNOB 1", f"sleep timer, {SLEEP[1]} minutes to {SLEEP[-1] // 60} hours"),
              co(cap(OCTM), cap(OCTP), "<b>the menu:</b> SELECT turns the pages, KNOB 1 to 4 set them. Again: picture only. Again: back"),
              co(cap(OCTM), cap("SEL"), "MIDI out over USB, on or off"), co(cap(OCTM), cap("FX"), "USB port: for a computer or a keyboard"),
              co("any button", cap("HOME"), "reset its settings, if it has any. Again: undo"), co("any page", T + "SELECT", "the next page (GLO, REC: next event)")]
    knobs = "".join(f"<li><b>KNOB {i + 1}</b> {t}</li>" for i, t in enumerate(("how strong", "how fast", "how gradually effects start and end", "how slowly the band fades out when you hold HOME alone")))
    cc = "".join(f"<tr><th>{a}</th><td>{b}</td></tr>" for a, b in CC)
    return f'''<section class="page"><header class="bk"><h1>{cap("HOME", "xl")}<u>+</u>a key</h1><p>An effect on everything you hear. <b>12 keys on the left: light. The rest: full strength.</b><br>Hold several keys to combine them. Let go of the key first, then of HOME: the music slowly returns to normal.<br><b>One hand:</b> on the menu's EFFECTS page the keys work without HOME. Tap one and it stays on.</p></header>
{effects()}
<div class="stay"><p><b class="r">Leave one on:</b> let go of HOME first, then the key.</p><p><b class="r">Switch it off:</b> HOME and the same key again.</p><p><b class="r">All off:</b> tap HOME. With none on, a tap brings the last ones back for a moment.</p><p><b class="r">Hold HOME alone:</b> the instruments fade out one after another, until only the city (and the rain) is left.</p></div>
<div class="cols"><div><h2>Hold the first, then use the second</h2>{"".join(combos)}<h2 class="gap">What happens by itself</h2><p class="n">The clock on the screen isn't the real time: it starts at 2:11 at night. After an hour it gets light for a while. On some nights it snows. The song changes too, unless STAY IN THIS SONG is on.</p></div>
<div><h2>HOME + a knob sets the effects</h2><ul class="hk">{knobs}</ul><h2 class="gap">The red sign shows the battery</h2><div class="lamps">{lamp(100)}{lamp(60)}{lamp(20)}<p>At 8 % the hologram disappears, at 3 % the sign goes out.</p></div>
<h2 class="gap">Your own chords: page 3 of the menu</h2><p class="n">Press 2 to 4 keys and let go: a chord. Up to eight. <b>KNOB 1</b> which chord, <b>2</b> what to change, <b>3</b> changes it, <b>4</b> major, minor ... To delete one: KNOB 4 left past major, wait, left once more. <b>ALGORITHM</b> its instrument. <b>HOME:</b> undo. Hold: leave. With the menu closed, the lowest keys start them.</p></div>
<div><h2>MIDI in, USB or the jack</h2><table>{cc}</table><p class="n"><b>Notes</b> play the keys. On <b>channel 16</b>, notes 0 to 11 are the buttons, FX first.</p><p class="n"><b>Out, over USB:</b> channel 1 chords, 2 melody, 3 bass, 4 bells and plucked notes (also when they play the melody) and ARP's extra notes, 5 your keys.</p><p class="n"><b>Sound over USB:</b> choose COLD NEON FM-1 as the computer's input to record it, or as its output to play through it.</p></div></div>
<footer><span>COLD NEON {VERSION} for the M-VAVE FM-1</span><span><b>Lost?</b> Hold a button: the screen says what it does.</span><span>GPL-3.0. Not affiliated with M-VAVE.</span></footer></section>'''
COLOR = f"""
:root {{ --ink: #eef4f8; --dim: #b4c5d2; --line: #7fc3d8; --red: #ed5141; --hair: #37586c; --paper: #0c1d2b; --slit: #eef4f8; --ice: #8ecbf0; }}
body, .page {{ background: {NIGHT}; }} .page {{ background: linear-gradient(rgba(6,11,20,.62), rgba(6,11,20,.80)), url({A}street.webp) 50% 30% / cover; }} .page + .page {{ background: linear-gradient(rgba(6,11,20,.86), rgba(6,11,20,.94)), url({A}street.webp) 50% 80% / cover; }}
.box {{ background: linear-gradient(160deg, rgba(38,44,52,.94), rgba(14,18,24,.96) 60%); border-color: #5c7f92; box-shadow: inset 0 1px 0 rgba(255,255,255,.25); }} figure img {{ border: 3px solid #05080c; box-shadow: 0 0 0 1px #5c7f92; }}
.cap {{ background: linear-gradient(#2a3540, #131a22); border-color: #6f8fa1; }} .kn svg circle {{ fill: #11161d; }} h2 {{ color: var(--ice); font-weight: 900; font-style: italic; font-size: 13.5px; border-color: #37667e; }}
.ttl {{ height: 76px; margin: -14px 0 -12px -14px; display: block; filter: drop-shadow(0 4px 8px #000); }} .bk h1 {{ font-weight: 900 !important; font-style: italic; }} .bk .cap.xl {{ background: linear-gradient(#ef6050, #c93526); border-color: #f7aea2; font-style: normal; }} .fk {{ fill: rgba(16,30,44,.92); }} .kb rect {{ fill: #171c24; }} .kn.big b {{ color: var(--ice); }}
"""
PLAIN = ":root { --slit: #c9cbce; }"
def html(size, plain_=False):
    global TITLE, PIC
    PIC = data("img/still.png", "image/png") if plain_ else A + "screen.webp"
    pg, W, H = SIZE[size]; TITLE = "<h1>COLD NEON</h1>" if plain_ else f'<h1><img class="ttl" src="{A}title1.webp" alt="COLD NEON"></h1>'
    return f'''<!DOCTYPE html>
<!-- made by docs/sheet.py from the firmware's own tables. SPDX-License-Identifier: GPL-3.0-only, Copyright (C) 2026 Standby Light -->
<html lang="en"><meta charset="utf-8"><title>COLD NEON {SHORT}: cheat sheet</title><style>{CSS}
@page {{ size: {pg}; margin: 0; }}
body {{ width: {W}px; font: 450 11px/1.25 "IT", sans-serif; color: var(--ink); background: #fff; }}
.lamps b {{ white-space: nowrap; }}
.page {{ width: {W}px; height: {H - 1}px; padding: 28px {(W - 1000) // 2}px 20px; display: flex; flex-direction: column; justify-content: space-between; overflow: hidden; break-after: page; }} .page:last-child {{ break-after: auto; }}
header {{ display: flex; align-items: center; gap: 24px; }} h1 {{ font-size: 40px; font-weight: 250; letter-spacing: .1em; line-height: 1; white-space: nowrap; }} header p {{ font-size: 13px; line-height: 1.3; white-space: nowrap; }} .bk p {{ white-space: normal; }}
.key {{ margin-left: auto; display: flex; gap: 14px; font-size: 12px; white-space: nowrap; }} .key b {{ color: var(--red); }}
b {{ font-weight: 700; }} em {{ font-style: normal; }} small {{ font-size: 11.5px; color: var(--dim); display: block; }}
.box {{ border: 1.6px solid var(--line); border-radius: 26px; padding: 18px 20px 14px; display: grid; grid-template-columns: 168px 222px 1fr; gap: 14px 18px; }}
.l {{ display: grid; grid-template-columns: 1fr 1fr; gap: 10px 6px; align-content: space-between; }}
.kn {{ text-align: center; }} .kn svg {{ width: 42px; height: 42px; }} .kn em {{ display: block; font-size: 10.5px; letter-spacing: .03em; color: var(--dim); margin: 1px 0; }} .kn b {{ display: block; font-size: 12.5px; line-height: 1.1; }} .kn.big b {{ font-size: 17px; }} .kn.big svg {{ width: 48px; height: 48px; }}
.oct {{ grid-column: 1 / 3; }} .oct div {{ display: flex; gap: 8px; margin-bottom: 6px; }} .oct .cap {{ flex: 1; }} .oct p {{ display: flex; gap: 6px; padding: 1px 0; font-size: 11.5px; }} .oct u {{ text-decoration: none; color: var(--red); font-weight: 700; }}
figure img {{ width: 222px; height: 222px; display: block; border-radius: 6px; image-rendering: pixelated; }} figcaption {{ font-size: 11.5px; padding-top: 8px; line-height: 1.3; }}
.k4 {{ display: grid; grid-template-columns: repeat(4, 1fr); margin-bottom: 16px; }} .k12 {{ display: grid; grid-template-columns: repeat(6, 1fr); gap: 12px 8px; }}
.bt .cap {{ width: 100%; height: 30px; font-size: 13px; }} .bt p {{ display: grid; grid-template-columns: 16px 1fr; gap: 4px; padding-top: 5px; line-height: 1.15; }} .bt b {{ font-size: 12px; }} .bt span {{ font-size: 11px; }} .bt .h .sg {{ color: var(--red); }}
.keys {{ grid-column: 1 / 4; }} .kb {{ width: 100%; display: block; }} .keys p {{ font-size: 14px; padding-top: 8px; text-align: center; }}
.lists {{ display: grid; grid-template-columns: 1fr 1fr 170px 150px; gap: 26px; }} h2 {{ font-size: 12px; font-weight: 700; border-bottom: 1.6px solid var(--line); padding-bottom: 4px; margin-bottom: 6px; word-spacing: .08em; }}
ol, ul {{ list-style: none; padding: 0; font-size: 12px; line-height: 1.42; }} ol {{ columns: 2; column-gap: 14px; counter-reset: a; }} ol li::before {{ counter-increment: a; content: counter(a); color: var(--red); font-weight: 700; display: inline-block; width: 13px; }} .one ul {{ columns: 1; }} .one:not(.s) ul {{ columns: 1; line-height: 1.18; }} .one.s ul {{ line-height: 1.42; }}
.bk h1 {{ display: flex; align-items: center; gap: 12px; letter-spacing: 0; font-weight: 300; }} .bk u {{ text-decoration: none; color: var(--red); font-weight: 600; font-size: 30px; }} .cap.xl {{ height: 44px; font-size: 22px; padding: 0 16px; border-width: 2px; border-radius: 8px; }}
.fxs {{ width: 100%; }} .fxs text {{ text-anchor: middle; font-family: "IT"; fill: var(--ink); }} .en {{ font-size: 14.5px; font-weight: 700; }} .ed {{ font-size: 11.5px; }} .ek {{ font-size: 12px; fill: var(--dim) !important; }}
.stay {{ display: grid; grid-template-columns: 1fr 1fr 1.15fr 1.25fr; gap: 20px; font-size: 12.5px; line-height: 1.3; }} .stay b {{ display: block; }}
.cols {{ display: grid; grid-template-columns: 1.12fr .82fr 1.06fr; gap: 30px; }} .co {{ display: grid; grid-template-columns: 124px 1fr; gap: 10px; align-items: center; padding: 3.5px 0; font-size: 12px; }} .co span:first-child {{ white-space: nowrap; font-weight: 600; font-size: 11px; }} .co u {{ text-decoration: none; color: var(--red); font-weight: 700; padding: 0 4px; }} .co .sg {{ margin-right: 3px; }}
.gap {{ margin-top: 12px; }} .hk {{ line-height: 1.4; }} .hk b {{ font-size: 11px; }} .n {{ font-size: 12px; line-height: 1.35; padding-top: 4px; }} .lamps {{ display: flex; gap: 12px; align-items: flex-end; text-align: center; }} .lamps svg {{ height: 56px; display: block; margin: 0 auto 2px; }} .lamps p {{ text-align: left; font-size: 12px; align-self: center; }}
table {{ border-collapse: collapse; font-size: 11.5px; line-height: 1.32; }} th {{ text-align: left; font-weight: 700; padding-right: 10px; white-space: nowrap; vertical-align: top; }}
footer {{ display: flex; justify-content: space-between; border-top: 1px solid var(--hair); padding-top: 6px; }}
{PLAIN if plain_ else COLOR}</style>{front()}{back()}</html>'''
if __name__ == "__main__": sys.stdout.write(html(sys.argv[1] if len(sys.argv) > 1 else "letter", "plain" in sys.argv))
