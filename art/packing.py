# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""How the pictures are packed (src/pic.c unpacks them). Each packer here unpacks what it made, the way the FM-1 does, and stops if it isn't the same."""
import numpy as np


# ------------------------------------------------------------------ the light of somebody passing: 120 x 8 at a time, cells of 8 x 8, 0..5; only the cells that have any. It is unpacked anew for every picture, so this one has to be quick
def light(z):
    """z: rows of 120, a multiple of 8 of them -> bytes (and four more: it reads ahead), where each eight rows begin, which cells have any, the fours of pixels there are, and how their numbers are written: (the first, bits) after so many zeros"""
    from collections import Counter
    from functools import lru_cache
    z = np.asarray(z).astype(int); B = z.reshape(-1, 8, 15, 8).transpose(0, 2, 1, 3); has = (B > 0).any((2, 3)); four = lambda r: int(r[0] | r[1] << 4 | r[2] << 8 | r[3] << 12)

    def rows(c):                                                             # for each row of a cell: are its two fours as above; those that aren't
        up = np.zeros(8, int)
        for r in c: yield [(r[i:i + 4] == up[i:i + 4]).all() for i in (0, 4)], [four(r[i:i + 4]) for i in (0, 4)]; up = r
    n = Counter(f for b, x in zip(*np.nonzero(has)) for s, q in rows(B[b, x]) for a, f in zip(s, q) if not a); F = [f for f, _ in sorted(n.items(), key=lambda a: (-a[1], a[0]))]; at = {f: i for i, f in enumerate(F)}; cs = np.r_[0, np.cumsum([n[f] for f in F])]

    @lru_cache(None)
    def best(i, k):                                                          # k zeros, a one, then so many bits: how many for each k makes it shortest
        if i >= len(F): return 0, ()
        if k > 11: return 10 ** 9, ()
        return min((int(cs[min(len(F), i + (1 << b))] - cs[i]) * (k + 1 + b) + r[0], (b,) + r[1]) for b in range(9) for r in [best(min(len(F), i + (1 << b)), k + 1)])
    bits = best(0, 0)[1]; first = np.r_[0, np.cumsum([1 << b for b in bits])[:-1]].tolist(); assert len(F) <= 256 and max(first) < 256 and max(k + 1 + b for k, b in enumerate(bits)) <= 24, (len(F), bits)
    out, o = b"", []
    for b in range(len(B)):
        o.append(len(out)); s = ""
        for x in np.flatnonzero(has[b]):
            for a, q in rows(B[b, x]):
                s += "1" if all(a) else "01" if not any(a) else "001" if a[0] else "000"      # (both as above; neither; only the first; only the second)
                for same, f in zip(a, q):
                    if not same: i = at[f]; k = max(k for k in range(len(bits)) if first[k] <= i); s += "0" * k + "1" + (format(i - first[k], f"0{bits[k]}b") if bits[k] else "")
        s += "0" * (-len(s) % 8); out += bytes(int(s[i:i + 8], 2) for i in range(0, len(s), 8))
    o.append(len(out)); assert len(out) < 65536
    for b in range(len(B)):                                                  # and back
        s = "".join(format(v, "08b") for v in out[o[b]:o[b + 1]]); p = 0; w = np.zeros((15, 8, 8), int)
        for x in np.flatnonzero(has[b]):
            up = np.zeros(8, int)
            for y in range(8):
                r = up.copy()
                if s[p] == "1": p += 1; m = 0
                elif s[p + 1] == "1": p += 2; m = 3
                else: m = 2 if s[p + 2] == "1" else 1; p += 3
                for i in (0, 1):
                    if m >> i & 1:
                        k = s.index("1", p) - p; p += k + 1; f = F[first[k] + (int(s[p:p + bits[k]], 2) if bits[k] else 0)]; p += bits[k]; r[i * 4:i * 4 + 4] = [f >> j & 15 for j in (0, 4, 8, 12)]
                w[x, y] = up = r
        assert (w == B[b]).all() and len(s) - p < 8, b
    return np.frombuffer(out + bytes(4), "uint8"), o, [sum(int(v) << x for x, v in enumerate(h)) for h in has], F, [v for a in zip(first, bits) for v in a]
