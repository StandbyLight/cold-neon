#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# every number the sound remembers, every bit of it made wrong once, in eight situations (test/heals.c). About eight minutes
# heals.sh late: those the guard looks at in every eighth block, got wrong right after it has looked. About three minutes
cd "$(dirname "$0")/.." && D=build/heals.${1:-d} && gcc -O2 -w -fwrapv -no-pie -static -o $D.run test/heals.c -lm || exit 1
rm -rf $D; mkdir $D; all() { s=$1; shift; n=$1; shift; for p in 0 1 2 3 4 5 6 7; do ./$D.run $p 8 $s "$@" > $D/$n$s.$p 2>/dev/null & done; wait; }
if [ "$1" = late ]; then want=64; for s in 0 1 2 3 4 5 6 7; do all $s late 2; done; else want=80
    for s in 0 1 2 3 4 5 6 7; do all $s ''; done
    # those that hardly ever change by themselves (1.1.0 had them wrong for hours: the thunder, the lengths of the hall's lines)
    for s in 5 6; do all $s still 1 ' S bx HL vg vgt sg sgt hp app '; done
fi
cat $D/* | grep -vE "^tried"; echo "tried $(cat $D/* | awk '/^tried/ { sub(":", "", $2); n += $2 } END { print n + 0 }')"; [ "$(cat $D/* | grep -c '^tried')" = $want ] || { echo "heals: not all of it ran"; exit 1; }
echo "heals: $(cat $D/* | grep -cE '^(LOUD|QUIET|STOP)') wrong"
