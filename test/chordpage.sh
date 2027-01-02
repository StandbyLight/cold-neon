#!/bin/bash
# the page YOUR CHORDS: every control at every place, then somebody at it for half an hour; and is a picture that is drawn in part the same as one drawn whole?
cd "$(dirname "$0")/.." || exit 1
gcc -O2 -w -fwrapv -o build/chordpage test/chordpage.c -lm && gcc -O2 -w -fwrapv -DEVERYTHING -o build/chordpage1 test/chordpage.c -lm || exit 1
./build/chordpage || r=1
for s in 1 2 3 4 5 6 7 8 9 10; do ./build/chordpage $s > build/cp0_$s.txt & ./build/chordpage1 $s > build/cp1_$s.txt & done; wait
odd=$(cat build/cp0_*.txt | grep -c '[A-Z]'); d=$(diff <(cat build/cp0_*.txt) <(cat build/cp1_*.txt) | grep -c '^<')
cat build/cp0_*.txt | grep '[A-Z]' | sort | uniq -c | head -5; diff <(cat build/cp0_*.txt) <(cat build/cp1_*.txt) | grep '^<' | head -3
echo "somebody at it, ten times three minutes, $(cat build/cp0_*.txt | wc -l) pictures: $d differ, $odd odd"
[ -z "$r" ] && [ "$d" = 0 ] && [ "$odd" = 0 ] && echo "YOUR CHORDS: 0 wrong"
