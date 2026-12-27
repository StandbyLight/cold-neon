#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
gcc -O1 -g -w -fsanitize=undefined,address -fno-sanitize=shift-base -fwrapv -o build/race test/race.c || exit 1
for s in 1 2 3 4 5 6 7 8; do ./build/race $s ${1:-1500} > build/race$s.txt 2>&1 & done; wait
cat build/race?.txt | grep -E "runtime error|ERROR: Addr|differs" | sort | uniq -c | sort -rn | head; echo "sound within the picture: $(grep -hc ", 0 wrong" build/race?.txt | paste -sd+ | bc) of 8 runs right; $(cat build/race?.txt | grep -E "blocks" | head -1)"
