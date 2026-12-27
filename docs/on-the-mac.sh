#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The PDFs (Chrome) and the card's solids (OpenSCAD), from a Mac: bash on-the-mac.sh user@server scratch-folder [the project's folder on the server] [the pages' public address: the PDFs' links go there]. The rest is made on the server by docs/make.sh.
set -e; H=$1; X=$2; B=${3:-git/cold-neon}/build/docs; mkdir -p "$X"; rsync -a --delete --exclude '*.mp4' --exclude hub "$H:$B/" "$X/"; cd "$X"
C="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
L=${4:-https://example.invalid/}      # (a printed link to a neighboring page would otherwise name a folder on this Mac)
for f in sheet-letter sheet-a4 sheet-plain-letter sheet-plain-a4 manual; do rm -f $f.pdf; sed -E "s@href=\"([a-zA-Z0-9./_?=-]+)\"@href=\"${L}\1\"@g" $f.html > $f.print.html; "$C" --headless=new --disable-gpu --allow-file-access-from-files --user-data-dir="$X/../chrome" --virtual-time-budget=4000 --no-pdf-header-footer --print-to-pdf="$X/$f.pdf" "file://$X/$f.print.html" >/dev/null 2>&1; rm $f.print.html; [ -s $f.pdf ]; done
cd card; for x in card:cold-neon-card test:test-piece; do openscad -q --export-format binstl -D "part=\"${x%%:*}\"" -o ${x##*:}.stl card.scad; openscad -q -D "part=\"${x%%:*}\"" -o ${x##*:}.3mf card.scad; done
openscad -q --imgsize=2000,1000 --camera=120,47,0,36,0,14,400 -o card.png card.scad; cd ..
scp -q *.pdf "$H:$B/"; scp -q card/*.stl card/*.3mf card/card.png "$H:$B/card/"
ssh "$H" "cd $B/card && python3 -c \"
from PIL import Image, ImageDraw
a = Image.open('card.png').convert('RGB'); b = a.getpixel((2, 2)); w = a.width; m = Image.new('L', a.size, 255); p = a.load(); q = m.load()
for y in range(a.height):
    for x in range(w):
        if p[x, y] == b: q[x, y] = 0
a.putalpha(m); a.crop(m.getbbox()).save('card.png', optimize=True)\""
