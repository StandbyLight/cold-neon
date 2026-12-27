#!/bin/bash
# old against new: the same hands, the same sound, and the same pictures?   test/twin.sh <the old tree> [seconds] [evenings]   (where words on the screen have changed only the sound can be the same)
cd "$(dirname "$0")/.." || exit 1
O=$1; S=${2:-60}; N=${3:-12}; cp test/twin.c "$O/test/twin.c"; rm -f build/twin "$O/build/twin"
gcc -O2 -w -fwrapv -o build/twin test/twin.c & (cd "$O" && gcc -O2 -w -fwrapv -o build/twin test/twin.c) & wait
[ -x build/twin ] && [ -x "$O/build/twin" ] || { echo "it does not compile"; exit 1; }
for i in $(seq 0 $((N - 1))); do nice ./build/twin $i $S > build/tw$i.new & nice "$O/build/twin" $i $S > build/tw$i.old & (( i % 5 == 4 )) && wait; done; wait
snd=0; pic=0; for i in $(seq 0 $((N - 1))); do a=build/tw$i.new; b=build/tw$i.old; [ -s $a ] || continue
  cmp -s <(sed "s/picture [0-9a-f]*//" $a) <(sed "s/picture [0-9a-f]*//" $b) && snd=$((snd + 1)) || diff $a $b | head -4; cmp -s $a $b && pic=$((pic + 1)); done
echo "evenings with the same sound: $snd of $N; and the same pictures: $pic of $N ($S s each)"; rm -f build/tw?.old build/tw??.old build/tw?.new build/tw??.new; [ $snd = $N ]
