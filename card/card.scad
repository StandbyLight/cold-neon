// SPDX-License-Identifier: GPL-3.0-only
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
