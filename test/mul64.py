#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The FM-1's processor now and then gets a bit wrong where a multiply into 64 bits stands among loads of 16 (felucca-bsp, docs/CPU.md). Lists, from a disassembly, each function that has both, and how near they come.
   python3 test/mul64.py build/fm1/app.dis [OTHER.dis]"""
import re, sys
def read(f):
    out, name, at = {}, None, 0
    for l in open(f, errors="replace"):
        m = re.match(r"^([\w.$]+):$", l)
        if m: name, at = m[1], 0; out[name] = ([], []); continue
        if name is None or "\t" not in l: continue
        t = l.split("\t")[-1]; at += 1
        if re.search(r"\br\d+_r\d+ = r\d+ \* r?\w+", t): out[name][0].append(at)
        if re.search(r"= h\[", t): out[name][1].append(at)
    return {n: (len(a), len(b), min(abs(x - y) for x in a for y in b)) for n, (a, b) in out.items() if a and b}
R = [read(f) for f in sys.argv[1:]]
for n in sorted(set().union(*R), key=lambda n: min(r[n][2] for r in R if n in r)): print(f"{n:28}", "   ".join("%3d multiplies %3d loads, %4d apart" % r[n] if n in r else " " * 38 for r in R))
