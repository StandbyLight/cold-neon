# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""How the pages look: the back of an old video game box. Rendered pictures (docs/img/box, made with Blender: art/box), slanted headlines, screenshots in frames, numbers in chrome. The colors are the FM-1's screen: art/box/pictures.py brings the renders to them. Headings are white; red is for buttons and warnings."""
A = "art/"                                             # where the rendered pictures are, next to the pages
ICE, HOT, SUN, NIGHT = "#8ecbf0", "#ed5141", "#d1c4ad", "#0b1015"      # the figure's blue made light enough to read, the red of the pages, a window, the night
def chrome(n, t): return f'<h2 class="ch"><img src="{A}h_{n}.webp" alt="{t}" height="120"></h2>'      # a heading rendered in chrome
def thing(n): return f'<img class="obj" src="{A}o_{n}.webp" alt="" width="360" height="360" loading="lazy">'      # a rendered object beside it
def num(n, h=74): return f'<img class="num" src="{A}n_{n}.webp" alt="{n}" style="height:{h}px">'
BOX = f"""
:root {{ --ink: #eef4f8; --dim: #a9b9c2; --hair: #24404d; --line: #eef4f8; --red: {HOT}; --paper: #0d161c; --ice: {ICE}; --sun: {SUN}; }}
html {{ background: {NIGHT}; }}
body {{ background: linear-gradient(rgba(11,16,21,.30), rgba(11,16,21,.88) 420px, {NIGHT} 900px), url({A}street.webp) 50% 0 / max(1500px, 100%) auto no-repeat, {NIGHT}; color: var(--ink); }}
/* the material: dark granite with edges that catch the light from the top left, as on a workstation of 1993; pressed in, the light changes sides */
.panel, nav, .bezel, .film, .tile {{ background: #18252d url({A}stone.webp); border: 3px solid; border-color: #5b7c8b #1c2f39 #0a1318 #41606e; border-radius: 5px; box-shadow: 0 0 0 1px #04080b, 0 16px 34px rgba(0,0,0,.55); }}
nav {{ margin-bottom: 26px; padding: 5px 8px 5px 14px; gap: 4px !important; }} nav a:not(.name) {{ padding: 0 14px; border: 2px solid transparent; border-radius: 4px; }} nav a:not(.name):hover {{ border-color: #5b7c8b #1c2f39 #0a1318 #41606e; color: inherit; }} nav a[aria-current] {{ background: rgba(4,9,12,.55); border-color: #0a1318 #41606e #5b7c8b #1c2f39 !important; box-shadow: none !important; }}
.ch {{ line-height: 0; margin: 0; }} .ch img {{ height: 76px; width: auto; max-width: 100%; margin: -14px 0 -10px -8px; object-fit: contain; object-position: left; }} .obj {{ width: 132px; height: 132px; display: block; filter: drop-shadow(0 12px 12px rgba(0,0,0,.55)); }}
.bezel {{ padding: 16px; }} .bezel > .shot, .film video, .film img {{ border: 3px solid; border-color: #060c10 #35505d #4b6b79 #0c161c; border-radius: 3px; box-shadow: none; }}
nav {{ margin-bottom: 26px; }} nav .name {{ font-weight: 900; font-style: italic; letter-spacing: 0; font-size: 21px; gap: 12px; }} nav .name img {{ width: 52px; height: auto; }} nav a {{ font-weight: 600; text-shadow: 0 1px 6px #000; }}
h1, h2.b, .b {{ font-weight: 900; font-style: italic; letter-spacing: -.015em; line-height: 1.02; text-wrap: balance; }}
h1 {{ font-size: clamp(38px, 7vw, 68px); text-shadow: 0 3px 0 #0b2a3c, 0 8px 26px #000; }} h2.b {{ font-size: clamp(28px, 4vw, 40px); }} .ice {{ color: var(--ice); }} .hot {{ color: var(--red); }} .sun {{ color: var(--sun); }}
.panel {{ padding: 26px 28px; }} .panel.warn {{ border-color: #f08a7c #8c2218 #5e130b #d9503f; }} .panel h3:first-child {{ margin-top: 0; }}
.badge {{ display: inline-block; transform: rotate(-3deg); background: var(--red); color: #fff; font-weight: 900; font-style: italic; padding: 9px 18px 10px; border-radius: 4px; font-size: 19px; line-height: 1.1; box-shadow: 0 5px 18px rgba(0,0,0,.5); }} .badge.y {{ background: var(--sun); color: #1a1206; transform: rotate(2.5deg); }}
.num {{ width: auto; display: block; filter: drop-shadow(0 5px 10px rgba(0,0,0,.6)); }}
.shot {{ border: 3px solid #dfe9ef; border-radius: 6px; box-shadow: 0 12px 30px rgba(0,0,0,.6); background: #000; display: block; }}
.film {{ padding: 16px; }} .film button {{ color: var(--ink); }}
.act, .big button {{ background: linear-gradient(#d9483a, #b52d20); color: #fff !important; padding: 0 28px; border: 4px solid; border-color: #f7a194 #8c2218 #6b160d #e8796b; border-radius: 5px; font-weight: 800; text-decoration: none; font-size: 19px; box-shadow: 0 0 0 1px #04080b, 0 8px 20px rgba(0,0,0,.5); }} .act.two {{ background: linear-gradient(#2f6177, #1a3a49); border-color: #83b4c9 #1b3d4c #0f2630 #558599; }} .act:hover, .big button:hover {{ filter: brightness(1.1); }} .act:active, .big button:active {{ border-color: #6b160d #e8796b #f7a194 #8c2218; }} .act.two:active {{ border-color: #0f2630 #558599 #83b4c9 #1b3d4c; }}
footer {{ margin-top: 64px; padding: 20px 0 26px; border-top: 2px solid #2b5668; font-size: 15px; color: var(--dim); display: flex; gap: 22px; align-items: center; }} footer img {{ width: 112px; height: auto; flex: none; -webkit-box-reflect: below -4px linear-gradient(transparent 62%, rgba(0,0,0,.34)); }}
"""
FOOT = lambda t: f'<footer><img src="{A}sl.webp" alt="Standby Light" width="420" height="287"><p>{t}</p></footer>'
