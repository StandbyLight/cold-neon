# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""how much stack a function can need, with all that it calls, from the compiled code (build/fm1/app.dis): python3 fm1/stack.py [function]"""
import re, sys
from pathlib import Path


def frames(dis):
    F, f = {}, None
    for x in dis.splitlines():
        if m := re.match(r"^(\S+):$", x):
            if not (f and m[1][0] == "."): f = m[1]; F[f] = [0, set(), 0]      # (a name with a point is a place within the function)
            continue
        if not f or "\t" not in x and "  " not in x:
            continue
        if m := re.search(r"\[--sp\] = \{([^}]*)\}", x):
            n = 0
            for r in m[1].split(","):
                r = r.strip(); g = re.match(r"r(\d+)-r(\d+)$", r); n += abs(int(g[1]) - int(g[2])) + 1 if g else 1
            F[f][0] += n * 4
        elif m := re.search(r"\[--sp\] = (r\d+_r\d+|\w+)", x):
            F[f][0] += 8 if "_" in m[1] else 4
        elif m := re.search(r"\bsp \+= -(\d+)", x):
            F[f][0] += int(m[1])
        if m := re.search(r"(?:call|goto) -?\d+ <([^+>: ]+)[^>]*>", x):
            if m[1] != f and m[1][0] != ".": F[f][1].add(m[1])
        if m := re.search(r"r\d+ = -?\d+ <([\w$]+) :", x):      # (whose address it takes, it may call)
            if m[1] != f: F[f][1].add(m[1])
        if re.search(r"\bcall r\d+", x):
            F[f][2] = 1
    return F


def deepest(F, f, by=(), on=()):
    """bytes, and the way there. by: what it may call by an address"""
    if f in on or f not in F: return 0, []
    best, way = 0, []
    for g in F[f][1] | (set(by) if F[f][2] else set()):
        n, w = deepest(F, g, by, on + (f,))
        if n > best: best, way = n, w
    return F[f][0] + best, [(f, F[f][0])] + way


if __name__ == "__main__":
    F = frames((Path(__file__).resolve().parent.parent / "build/fm1/app.dis").read_text())
    for f in sys.argv[1:] or ["drawn"]: print(f, *deepest(F, f)); print("  calls by address:", [g for g in F if F[g][2]][:20])
