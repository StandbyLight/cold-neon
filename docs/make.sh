#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# All the papers but the PDFs and the solids, which want a browser and OpenSCAD (docs/on-the-mac.sh): bash docs/make.sh [films]. Out: build/docs
set -e; cd "$(dirname "$0")/.."; O=build/docs; mkdir -p $O/card
[ -f docs/img/still.png ] || { echo "docs/img/still.png is missing: docs/still.py"; exit 1; }
if [ "$1" = films ] || [ ! -f $O/cold-neon-minute.mp4 ]; then python3 docs/loops.py; python3 docs/minute.py; [ ! -f build/box/play/where.json ] || python3 docs/trailer.py; ffmpeg -y -loglevel error -ss 2 -i $O/cold-neon-minute.mp4 -frames:v 1 -q:v 3 $O/minute.jpg; fi
python3 docs/card.py $O/card; mkdir -p $O/art; cp docs/img/box/* $O/art/; for s in letter a4; do python3 docs/sheet.py $s > $O/sheet-$s.html; python3 docs/sheet.py $s plain > $O/sheet-plain-$s.html; done; python3 docs/pages.py $O; python3 docs/hub.py $O/hub; [ -f $O/cold-neon-trailer.mp4 ] || echo 'no trailer: it needs art/box/go.sh play 1920 64, then docs/trailer.py'; [ -f $O/ad/cold-neon-ad.mp4 ] || python3 docs/ad.py; [ ! -f docs/adpage.py ] || python3 docs/adpage.py >/dev/null; cp docs/CHANGELOG.md $O/; cp docs/inter-tight.woff2 $O/
