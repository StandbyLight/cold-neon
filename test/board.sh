#!/bin/bash
# the FM-1's own side of it (fm1/main.c, fm1/lcd.c, ota.c), from power-on, on a make-believe FM-1, under the address and undefined-behaviour checkers
cd "$(dirname "$0")/.." || exit 1
P=$(ls build/release/cold-neon-*/cold-neon-*.fwsc | sort -V | tail -1); L=""
for s in _data_start _data_end _data_load _bss_start _bss_end _rt_start _rt_end _rt_load _low_start _low_end; do L="$L -Wl,--defsym=$s=0"; done
mkdir -p build/board && cp felucca/bsp/chip/ota.c build/board/
gcc -O1 -g -w -fno-pie -no-pie -fwrapv -fsanitize=undefined,address -fno-sanitize=shift-base,alignment -DFELUCCA_ID='"FM-1_26536366"' -Itest/board -Ibuild/board -o build/board/run test/board.c $L || exit 1
i=0; for w in start supply hands out "let go" loop update cable knock chip "too much" over "no sound" jack fall night computer stuck half press peaks early; do i=$((i+1)); (timeout 100 ./build/board/run "$w" "$P" > build/board/$(printf %02d $i).txt 2>&1; echo "exit $?" >> build/board/$(printf %02d $i).txt) & done; wait
cat build/board/??.txt; echo "the FM-1's side: $(grep -l "^exit 0" build/board/??.txt | wc -l) of $i runs right"
