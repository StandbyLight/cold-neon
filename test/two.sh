#!/bin/bash
# sound and picture at the same time, with somebody at YOUR CHORDS: four seeds, SECONDS each (test/two.c)
cd "$(dirname "$0")/.." || exit 1
gcc -O1 -g -w -fsanitize=undefined,address -fno-sanitize=shift-base -fwrapv -o build/two test/two.c -lm -lpthread || exit 1
for s in 1 2 3 4; do ./build/two $s ${1:-45} > build/two$s.txt 2>&1 & done; wait
cat build/two?.txt | grep -E "runtime error|ERROR: Addr|^    #[0-3]" | cut -c1-150 | sort | uniq -c | sort -rn | head -12; head -qn 1 build/two?.txt | grep pictures
echo "sound and picture at once: $(grep -h "pictures" build/two?.txt | grep -c ": 0 wrong") of 4 runs right"
