#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The two pictures of the README, photographed from the pages docs/box.py makes. Needs Google Chrome and Python with Pillow.
#   bash art/box/shoot.sh          -> docs/img/box/banner.webp, back.webp
set -e; cd "$(dirname "$0")/../.."; T=$(mktemp -d); mkdir -p build/docs/art
C="${CHROME:-/Applications/Google Chrome.app/Contents/MacOS/Google Chrome}"; [ -x "$C" ] || C=$(command -v google-chrome || command -v chromium)
cp docs/img/box/* build/docs/art/; python3 docs/box.py build/docs
for x in banner:1920,600 back:1640,1800; do n=${x%%:*}
  "$C" --headless=new --disable-gpu --allow-file-access-from-files --user-data-dir="$T/chrome" --virtual-time-budget=4000 --hide-scrollbars --window-size="${x#*:}" --screenshot="$T/$n.png" "file://$PWD/build/docs/box-$n.html" > /dev/null 2>&1
  python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).convert('RGB').save(sys.argv[2], quality=84, method=6)" "$T/$n.png" "docs/img/box/$n.webp"; done
echo "pictures in docs/img/box; the browser's own files are in $T"
