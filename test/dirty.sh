#!/bin/bash
# does drawing only what changed give the same pictures as drawing all of it?
cd "$(dirname "$0")/.." || exit 1
gcc -O2 -w -fwrapv -o build/dirty0 test/dirty.c && gcc -O2 -w -fwrapv -DEVERYTHING -o build/dirty1 test/dirty.c || exit 1
for s in 1 2 3 4 5 6 7 8 9 10 11 12; do ./build/dirty0 $s > build/di0_$s.txt & ./build/dirty1 $s > build/di1_$s.txt & done; wait
echo "drawn in part and drawn whole, twelve evenings, $(cat build/di0_*.txt | wc -l) pictures: $(diff <(cat build/di0_*.txt) <(cat build/di1_*.txt) | grep -c '^<') differ"
diff <(cat build/di0_*.txt) <(cat build/di1_*.txt) | grep '^<' | head -4
