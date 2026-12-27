# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""A picture of the screen in the papers' three colours: python3 docs/still.py in.ppm out.png"""
import sys, numpy as np
from PIL import Image
a = np.asarray(Image.open(sys.argv[1]).convert("RGB")).astype(float) / 255
g = a @ [.3, .59, .11]; g = np.clip((g - .075) * 2.1, 0, 1) ** .85
r = np.clip((a[..., 0] - np.maximum(a[..., 1], a[..., 2]) * 1.12 - .12) * 3.2, 0, 1)[..., None]      # what is red stays red
o = g[..., None] * np.array([.97, .98, 1]) * (1 - r) + r * np.clip(g[..., None] * 1.5 + .25, 0, 1) * np.array([224, 48, 30]) / 224
Image.fromarray((np.clip(o, 0, 1) * 255).astype("uint8")).save(sys.argv[2], optimize=True)
