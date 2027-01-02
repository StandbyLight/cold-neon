# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# what the FM-1 does in the trailer, picture by picture: its screen, and when keys and knobs move (for art/box/pose.py)
import sys, json, pathlib; sys.path.insert(0, "docs"); sys.argv = ["x", "5"]
import trailer11 as t, numpy as np
from PIL import Image
h, w, st, wrong, rb, x, n = t.go(5, dry=False); print("wrong", wrong, n); O = pathlib.Path("build/v11/f"); O.mkdir(parents=True, exist_ok=True)
a = np.memmap(str(t.TMP / "tr11.rgb"), np.uint8, "r").reshape(-1, 240, 240, 3); print(a.shape)
for i in range(len(a)): Image.fromarray(a[i]).save(O / f"{i:04d}.png", compress_level=6)
e = [(round(q[0] - t.T, 3), q[1], q[2], q[3]) for q in sorted(h.e, key=lambda q: q[0]) if q[1] in "EKB"]; json.dump(e, open("build/v11/ev.json", "w")); print(len(e))
