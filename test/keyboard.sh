#!/bin/bash
# a keyboard at the USB port (test/keyboard.c), under the address and undefined-behaviour checkers
cd "$(dirname "$0")/.." || exit 1
B=$PWD/felucca/bsp; O=build/keys; mkdir -p $O; L=""
for s in _data_start _data_end _data_load _bss_start _bss_end _rt_start _rt_end _rt_load _low_start _low_end; do L="$L -Wl,--defsym=$s=0"; done
T=$B/tests/usb_host_test.c; a=$(grep -n "the devices ---" $T | head -1 | cut -d: -f1); z=$(grep -n "^static void fm1_delay_ms" $T | cut -d: -f1); y=$(grep -n "^#define fm1_usb_sof_take" $T | cut -d: -f1)
{ echo '#include <assert.h>'; echo "#include \"$B/chip/fm1_usb.h\""; sed -n "${a},$((z-1))p;$((z+1)),${y}p" $T; echo "#include \"$B/chip/usb.c\""; } > $O/usb.c; cp $B/chip/ota.c $O/
gcc -O1 -g -w -fno-pie -no-pie -fwrapv -fsanitize=undefined,address -fno-sanitize=shift-base,alignment -DFELUCCA_ID='"FM-1_26536366"' -I$O -Itest/board -I$B/chip -o $O/run test/keyboard.c $L || exit 1
timeout 110 ./$O/run
