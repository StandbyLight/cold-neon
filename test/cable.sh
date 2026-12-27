#!/bin/bash
# sound over the USB cable: felucca-bsp's own test of its driver (a model of the USB chip, of a computer and of the two clocks), as COLD NEON sets it, and with fm1/cable.c in place of the driver's player
cd "$(dirname "$0")/.." || exit 1
B=$PWD/felucca/bsp; O=build/cable; mkdir -p $O
sed -e 's/#define HALF_FRAMES 256u/#define HALF_FRAMES 128u/' -e "s#\"../chip/#\"$B/chip/#" -e "s#^\#include \"$B/chip/usb.c\"#&\n\#include \"cable_in_test.h\"#" $B/tests/uac_test.c > $O/t.c
cat > $O/cable_in_test.h <<'H'
#ifdef OURS
#include "../../fm1/cable.c"
static int our_take(int32_t *lr, uint32_t n) { memset(lr, 0, n * 8u); return cable_take(lr, n); }
static void our_play(int32_t *o, uint32_t n, uint32_t g) { static int32_t t[2u * HALF_FRAMES]; uint32_t i; if (our_take(t, n)) for (i = 0; i < 2u * n; i++) o[i] += (int32_t)((int64_t)t[i] * g >> 12); }
#define uac_play_take our_take
#define uac_play our_play
#endif
H
F="-DTEST_CDC=1 -DFELUCCA_UAC_48K=0 -DFELUCCA_UAC_MIDI_LAST=1 -DTEST_GOLDEN=0"
for w in OURS THEIRS; do (gcc -std=c11 -O1 -w -g -fsanitize=address,undefined -I$B/chip $F -D$w $O/t.c -o $O/$w -lm && $O/$w > $O/$w.txt 2>&1; echo "exit $?" >> $O/$w.txt) & done; wait
echo "the driver's own player:"; grep "sine" $O/THEIRS.txt; echo "COLD NEON's:"; cat $O/OURS.txt | tail -14
grep -q "^exit 0" $O/OURS.txt && grep -q "all OK" $O/OURS.txt && echo "sound over the cable: all right" || echo "sound over the cable: WRONG"
