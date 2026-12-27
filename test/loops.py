"""the innermost loops of the FM-1's sound code: how many instructions, how many of them touch memory, divisions, calls:  python3 loops.py app.dis app.sym name.."""
import re, sys
L = []
for l in open(sys.argv[1]):
    m = re.match(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t?(.*)$", l)
    if m: L.append((int(m[1], 16), m[3].strip()))
sy = {}
for l in open(sys.argv[2]):
    m = re.match(r"^([0-9a-f]+) .{7} \.\S*text\S*\s+([0-9a-f]+) (\S+)$", l)
    if m: sy[m[3]] = (int(m[1], 16), int(m[2], 16))
for n in sys.argv[3:]:
    if n not in sy: print(n, "is part of something else"); continue
    a, z = sy[n]; F = [x for x in L if a <= x[0] < a + z]; B = []
    for at, t in F:
        m = re.search(r"(?:goto|rep\S*).* -\d+ <[^>]*: ([0-9a-f]+) >", t)
        if m and a <= int(m[1], 16) < at: B.append((int(m[1], 16), at))
    B = [b for b in B if not any(o != b and b[0] <= o[0] and o[1] <= b[1] for o in B)]
    print(f"{n}: {z} bytes")
    for b, e in B:
        x = [t for at, t in F if b <= at <= e]; mem = sum(1 for t in x if re.search(r"\[[^\]]*\]", t)); print(f"   {b:x}: {len(x):4} instructions, {mem:3} touch memory, {sum(' / ' in t for t in x)} divide, {sum('call' in t for t in x)} calls, {sum('goto' in t or 'if' in t for t in x)} branch")
