"""where the FM-1's code multiplies into 64 bits within a few instructions of a 16-bit load (felucca-bsp docs/CPU.md): python3 near.py app.dis app.sym [how near]"""
import re, sys, bisect, collections
L = []; near = int(sys.argv[3]) if len(sys.argv) > 3 else 6
for l in open(sys.argv[1]):
    m = re.match(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t?(.*)$", l)
    if m: L.append((int(m[1], 16), m[3].strip()))
S = sorted((int(m[1], 16), m[2]) for m in (re.match(r"^([0-9a-f]+) .* F \.\S*text\S*\s+[0-9a-f]+ (\S+)$", l) or re.match(r"^([0-9a-f]+) .{7} \.\S*text\S*\s+[0-9a-f]*[1-9a-f][0-9a-f]* (\S+)$", l) for l in open(sys.argv[2])) if m)
mul = [i for i, x in enumerate(L) if re.match(r"r\d+_r\d+ [+-]?= r\d+ \* r\d+", x[1])]; ld = [i for i, x in enumerate(L) if re.search(r"= h\[", x[1])]
C = collections.Counter()
for i in mul:
    k = bisect.bisect_left(ld, i - near)
    if k < len(ld) and ld[k] <= i + near: C[S[bisect.bisect_right(S, (L[i][0], "~")) - 1][1]] += 1
print(f"{len(mul)} multiplies into 64 bits, {sum(C.values())} of them within {near} of a 16-bit load:", ", ".join(f"{a} {b}" for a, b in C.most_common()))
