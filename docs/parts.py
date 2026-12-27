# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""What all the papers share: the letters, the colours, the signs for tap, hold, together and turn, and the FM-1 as a line drawing."""
import base64, pathlib
from facts import *
D = pathlib.Path(__file__).resolve().parent
RED = "#e0301e"
def data(p, kind): return f"data:{kind};base64," + base64.b64encode((D / p).read_bytes()).decode()
FONT = '@font-face { font-family: "IT"; src: url("' + data("../assets/InterTight.ttf", "font/ttf") + '"); font-weight: 100 900; }'
S = 'fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"'
def sign(k, h=13):
    p = {"tap": (16, f'<rect x="1.5" y="1.5" width="13" height="10" rx="2.5" {S}/>'),
         "hold": (16, f'<rect x="1.5" y="1.5" width="13" height="8.5" rx="2.5" {S}/><path d="M1 14.4H15" fill="none" stroke="currentColor" stroke-width="2.8"/>'),
         "turn": (17, f'<path d="M4.2 13.2A6.2 6.2 0 1 1 12.8 13.2" {S}/><path d="M9.6 13.6l3.6 -.2l-.4 -3.5" {S}/>')}[k]
    return f'<svg class="sg" viewBox="0 0 {p[0]} 16" style="height:{h}px" role="img" aria-label="{k}">{p[1]}</svg>'
TAP, HOLD, TURN = sign("tap"), sign("hold"), sign("turn")
def cap(n, c=""): return f'<span class="cap {c}">{n}</span>'
OCTM, OCTP = "OCT&minus;", "OCT+"
WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]
BLACK = [(1, 0), (3, 1), (5, 2), (8, 4), (10, 5), (13, 7), (15, 8), (17, 9), (20, 11), (22, 12), (25, 14)]      # key, the white one it follows
NOTE = ["F", "F&#9839;", "G", "G&#9839;", "A", "A&#9839;", "B", "C", "C&#9839;", "D", "D&#9839;", "E"]
CSS = FONT + f"""
* {{ box-sizing: border-box; margin: 0; }}
html {{ -webkit-print-color-adjust: exact; print-color-adjust: exact; }}
:root {{ --ink: #121314; --dim: #3f4246; --line: #121314; --red: {RED}; --hair: #c9cbce; --paper: #fff; }}
.sg {{ width: auto; vertical-align: -2px; }} .sg[aria-label=hold] {{ color: var(--red); }} .r {{ color: var(--red); }}
.cap {{ display: inline-flex; align-items: center; justify-content: center; min-width: 34px; height: 24px; padding: 0 7px; border: 1.4px solid var(--line); border-radius: 5px; font-weight: 650; font-size: 11px; letter-spacing: .03em; background: var(--paper); }}
"""
