#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# One picture: go.sh NAME WIDTH SAMPLES [k=v ..]. The names are in main.py. Out: build/box/NAME.png
cd "$(dirname "$0")"; O=../../build/box; mkdir -p $O; export BOXOUT="$(cd $O && pwd)/"; B=${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}
for w in 300 600 900; do [ -f $O/it$w.ttf ] || python3 -c "from fontTools import ttLib; from fontTools.varLib.instancer import instantiateVariableFont as i; f=ttLib.TTFont('../../assets/InterTight.ttf'); i(f,{'wght':$w}).save('$O/it$w.ttf')"; done
[ -f $O/scr.png ] && [ -f $O/black.png ] || python3 -c "from PIL import Image; Image.open('../../docs/img/box/screen.webp').convert('RGB').resize((960, 960), 0).save('$O/scr.png'); Image.new('RGB', (960, 960)).save('$O/black.png')"
t=$(date +%s); "$B" -b --factory-startup -P ${S:-main.py} -- "$@" > $O/$1.log 2>&1; grep -E "Error|Traceback" $O/$1.log | head -8; echo "$1 $(( $(date +%s)-t )) s"
