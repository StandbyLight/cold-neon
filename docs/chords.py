# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The manual's picture of the page YOUR CHORDS: python3 docs/chords.py (makes and runs docs/chords.c)"""
import pathlib, subprocess
from PIL import Image
R = pathlib.Path(__file__).resolve().parent.parent
subprocess.run(["gcc", "-O2", "-w", "-fwrapv", "-o", "build/chords", "docs/chords.c", "-lm"], cwd=R, check=True); subprocess.run(["build/chords"], cwd=R, check=True)
Image.open(R / "build/chords.ppm").resize((720, 720), Image.NEAREST).save(R / "docs/img/box/chords.webp", lossless=True)
