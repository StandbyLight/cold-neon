#!/bin/bash
# the second core draws all of the picture while the first one plays: does what arrives on the screen stay right, and what do the two both touch? (test/whole.c)   test/whole.sh [pictures]
cd "$(dirname "$0")/.." || exit 1
N=${1:-1500}; gcc -O2 -w -fwrapv -o build/whole test/whole.c -lpthread & gcc -O1 -g -w -fwrapv -fsanitize=thread -o build/wholet test/whole.c -lpthread & wait
for s in 1 2 3 4; do ./build/whole $s $N > build/whole$s.txt 2>&1 & done; for s in 5 6 7; do TSAN_OPTIONS="halt_on_error=0 exitcode=0 history_size=4" setarch -R ./build/wholet $s $((N / 5)) > build/whole$s.txt 2>&1 & done; wait
echo "both cores at once: $(grep -hc ", 0 wrong" build/whole[1-7].txt | paste -sd+ | bc) of 7 runs right"; grep -h "blocks of sound" build/whole1.txt
echo "both touch, one of them writing:"; cat build/whole[567].txt | grep -oE "Location is global '[^']+'|heap block" | sort | uniq -c | sort -rn
