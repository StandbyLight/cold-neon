#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""COLD NEON in the browser (first: python3 art/city.py, once) -> build/site/ {index.html, worklet.js, cold-neon.wasm, fonts/}
   python3 web/build.py        The panel page and its worklet are Felucca's (felucca/web; GPL-3.0)."""
import json, os, re, shutil, subprocess
from pathlib import Path
HERE = Path(__file__).resolve().parent.parent
EMU, OUT = HERE / "felucca/web", HERE / "build/site"
VERSION = "1.1.0"
os.chdir(HERE)
subprocess.run(["python3", "art/gen.py"], check=True)
shutil.rmtree(OUT, ignore_errors=True)
(OUT / "fonts").mkdir(parents=True)
subprocess.run(["docker", "run", "--rm", "--user", f"{os.getuid()}:{os.getgid()}", "-e", "HOME=/tmp", "-v", f"{HERE}:/work", "-w", "/work", "fm1-toolchain:1", "emcc", "-O2", "-std=gnu99", "-w", "-fwrapv", f'-DVERSION_="{VERSION}"',
                "--no-entry", "-sSTANDALONE_WASM", "-sSTACK_SIZE=262144", "-sINITIAL_MEMORY=8388608", "-sFILESYSTEM=0", "-o", "build/site/cold-neon.wasm", "web/aft_web.c"], check=True)


def once(s, a, b):
    assert s.count(a) == 1, (s.count(a), a)
    return s.replace(a, b)


p, w = (EMU / "index.html").read_text(), (EMU / "worklet.js").read_text()
w = once(w, "/*@BEDCALL@*/", " if (ex.web_dm_seed) ex.web_dm_seed((m.seed ?? 1) >>> 0);")
p = once(p, "/*@BEDARG@*//*@ABARG@*/", ", seed: Math.floor(Math.random() * 4294967295) + 1")
w = once(w, '      else if (m.type === "visible")', '      else if (m.type === "batt") ex.web_batt(m.value | 0);\n      else if (m.type === "visible")')
p = p.replace("felucca.wasm", "cold-neon.wasm").replace('"felucca-emu-', '"cold-neon-').replace("Felucca: ", "Cold Neon: ")
p = once(p, "<title>Felucca</title>", "<title>COLD NEON</title>")
p = p.replace("@NAME@", "COLD NEON").replace("@VERSION@", VERSION).replace("@PREVIEW@", "")
p = once(p, "A demo of the Felucca firmware for the FM-1, running in your browser. No FM-1 needed.",
         "Self-playing night music for the FM-1. This is the same code as the firmware, running in your browser at about the FM-1's speed.")
p = once(p, "Felucca by Leo Kuroshita, Hügelton Instruments", "Sound, score and picture © 2026 Standby Light. The panel page is Felucca's, by Leo Kuroshita, Hügelton Instruments")
p = once(p, "@THEMENOTE@", '<br>Rain: "Rain as heard from inside a greenhouse" by richwise, <a href="https://freesound.org/s/724263/">freesound.org</a>, CC0 · City: by <a href="https://freesound.org/s/369891/">SpliceSound</a>, <a href="https://freesound.org/s/590763/">LeoGuimaray99</a> and <a href="https://freesound.org/s/44616/">markystar</a>, CC0 · Inter Tight, SIL OFL 1.1')
p = re.sub(r"<nav>.*?</nav>", '<nav><a href="{back}">{backsays}</a></nav>'.format(**json.loads((HERE / "docs/where.json").read_text())), p, flags=re.S)
p = once(p, "Felucca is not affiliated with or endorsed by them.", "This is not affiliated with or endorsed by them.")
HELP = '''<section class="how" aria-label="Controls">
  <p><b>It plays by itself.</b> Press any key to play along: the chords change to fit your notes. The brighter keys are the notes of the chord you hear now. <b>Hold a button</b> to see its page: what it does, and what knobs 1&ndash;4 change. On the FM-1 you can press a held key harder. Here, <b>slide down on the key</b> instead.</p>
  <p><b>Menu:</b> press OCT&minus; and OCT+ together, then turn SELECT. SELECT turns the pages. Among them are the pages of the buttons. On the EFFECTS page each key is an effect, and you don't need HOME: hold a key, or tap it and the effect stays on. A tap on HOME closes the menu, except on two pages. On the EFFECTS page, if an effect is on, it switches all effects off. On YOUR CHORDS it takes back the last change. Hold HOME there to leave. The last page is a list of every setting.</p>
  <p><b>Your own chords:</b> open the menu and turn SELECT to YOUR CHORDS. Press two to four keys together and let go: that is a chord. You can have up to eight, and the band plays them round and round. With the menu closed, the lowest keys start them.</p>
  <p><b>Flashing light:</b> The GLO button can start lightning (two or three flashes in a row) and a flickering neon sign. Neither starts by itself. If flashing light can affect you, don't press GLO.</p>
  <p><b>Battery:</b> the tall red neon sign is the battery meter. It is fully lit at 100 % and goes dark from the top. Try it: <label>battery <input type="range" id="batt" min="0" max="100" value="100"> <output id="battsay">100 %</output></label></p>
  <dl>
    <div><dt>KNOB 1&ndash;4</dt><dd>reverb, rain, glow, drift</dd></div>
    <div><dt>SELECT</dt><dd>how busy the music is</dd></div>
    <div><dt>PRESETS</dt><dd>eight songs, each with its own instruments</dd></div>
    <div><dt>ALGORITHM</dt><dd>the sound of your keys: brass, glass, soft hum, electric piano, choir, bamboo, plucked string, reed</dd></div>
    <div><dt>FX</dt><dd>tap: freeze the reverb until the next tap. Hold: freeze it while you hold</dd></div>
    <div><dt>SEL</dt><dd>tap: next chord. Hold: chord length, volume of chords and bass</dd></div>
    <div><dt>ENV</dt><dd>tap: quick or slow notes. Hold: fade in, fade out, volume of the sound you play</dd></div>
    <div><dt>LFO</dt><dd>tap: vibrato low, high, off. Hold: vibrato depth and speed, and how much pressing a key harder does</dd></div>
    <div><dt>ARP</dt><dd>tap: arpeggio on or off. Hold: notes per key, time between them</dd></div>
    <div><dt>EDIT</dt><dd>tap: a new melody. Hold: how busy, keep this melody, melody volume</dd></div>
    <div><dt>SEQ, SAVE</dt><dd>SEQ plays the melody again, SAVE keeps it. Hold either one: the same page as EDIT</dd></div>
    <div><dt>GLO</dt><dd>starts a city event. Hold it and turn SELECT to choose: lightning, a flickering sign, a searchlight, the hologram leaning in, snow, sunrise</dd></div>
    <div><dt>REC</dt><dd>starts traffic. Hold it and turn SELECT to choose: a passing car, a metro train, a distant siren, an airship</dd></div>
    <div><dt>PLAY</dt><dd>tap: the band (the instruments that play by themselves) off, and on again. Hold: sleep timer, 5 minutes to 2 hours</dd></div>
    <div><dt>HOME + a key</dt><dd>an effect on everything you hear, while you hold the key. Keys 1&ndash;12: light. Keys 13&ndash;27: full strength. Let go of HOME first and the effect stays on. HOME + the same key switches it off. A tap on HOME switches off all effects and a frozen reverb</dd></div>
    <div><dt>HOME + a knob</dt><dd>effect depth, effect speed, effect fade, band fade time</dd></div>
    <div><dt>HOME, held</dt><dd>the band fades out part by part, until only the rain and the city are left. Let go and it comes back</dd></div>
    <div><dt>OCT&minus;, OCT+</dt><dd>tap: octave down, up. Hold: all settings, and the menu. Both together: the menu. Again: picture only. Again: back</dd></div>
    <div><dt>MIDI</dt><dd>a MIDI keyboard plays the keys, with its pressure if it has any. CC 20&ndash;26 are the knobs, 27&ndash;34, 44 and 45 the note settings, 35&ndash;43 the volumes, 102&ndash;113 the effects. Here it works in Chrome; on the FM-1 over USB and at the MIDI jack</dd></div>
  </dl>
</section>
'''
p = once(p, '<button class="info"', HELP + '<button class="info"')
p = once(p, 't.style.fill = anim ? animFill("btn", anim[b.bit]) : "";', 't.style.fill = "";')      # (PLAY is green, REC red: the buttons as they were)
p = once(p, 'document.getElementById("midiknobs").hidden = !navigator.requestMIDIAccess;\n', 'document.getElementById("midiknobs").hidden = true; knobsOn = false;      // (the firmware takes CC 20..26 itself: src/box.c box_midi)\n')
p = once(p, 'document.getElementById("midiknobs").hidden = true;', 'document.getElementById("batt").addEventListener("input", (e) => { const v = +e.target.value; document.getElementById("battsay").textContent = v + " %"; send({ type: "batt", value: v }); });\ndocument.getElementById("midiknobs").hidden = true;')
p = once(p, "</style>", """.how { max-width: 60rem; margin: 1.25rem auto 2rem; padding: 0 1rem; font: 15px/1.5 -apple-system, "Helvetica Neue", Arial, sans-serif; color: #1c1c1e; }
.how p { margin: 0 0 .75rem; max-width: 46rem; }
.how dl { display: grid; grid-template-columns: repeat(auto-fill, minmax(15rem, 1fr)); gap: .3rem 1.5rem; margin: 0; }
.how dl div { display: flex; gap: .6rem; }
.how dt { font-weight: 600; flex: 0 0 6.6rem; }
.how dd { margin: 0; }
</style>""")
p = once(p, '    keyBy.set("p" + e.pointerId, i);\n    syncKeys();\n', '    keyBy.set("p" + e.pointerId, i); downAt.set("p" + e.pointerId, e.clientY);\n    syncKeys();\n')
p = once(p, "function release(e) {", """const downAt = new Map();      // where a finger or the mouse went down on a key: further down is harder
device.addEventListener("pointermove", (e) => {
  const id = "p" + e.pointerId, i = keyBy.get(id); if (i === undefined || !downAt.has(id)) return;
  send({ type: "press", key: i, value: Math.max(0, Math.min(127, Math.round((e.clientY - downAt.get(id) - 8) * 1.6))) });
});
function release(e) {""")
w = once(w, '      else if (m.type === "batt")', '      else if (m.type === "press") ex.web_press(m.key | 0, m.value | 0);\n      else if (m.type === "batt")')
assert "/*@" not in p + w
(OUT / "index.html").write_text(p)
(OUT / "worklet.js").write_text(w)
for f in ("DotGothic16-subset.woff", "OFL.txt"):
    shutil.copy(EMU / "fonts" / f, OUT / "fonts" / f)
print("build/site", {f.name: f.stat().st_size for f in OUT.iterdir() if f.is_file()})
