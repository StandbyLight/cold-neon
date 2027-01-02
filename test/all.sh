#!/bin/bash
# every check, on the PC
cd "$(dirname "$0")/.." || exit 1
gcc -O2 -w -o build/host test/host.c && gcc -O2 -w -o build/clash test/clash.c && gcc -O1 -w -fsanitize=undefined,address -o build/hostsan test/host.c || exit 1
./build/clash &
for s in 1 3 5; do ./build/host 240 $s build/n$s.raw 2>/dev/null & done
./build/host 60 4 build/play.raw "10:k:1000,12:k:0,13:k:8000,15:k:0,24:k:11080,30:k:0,31:e:151,40:k:4000,43:k:0,50:e:151,51:k:100,54:k:0" 2>/dev/null &
./build/host 90 5 build/max.raw "1:e:399,1:e:499,1:e:599,1:e:699,1:e:099,20:k:49249,30:b:20,31:b:0,40:b:800,41:b:0,50:b:1,60:b:0" 2>/dev/null &
./build/hostsan 40 5 - "1:e:399,1:e:499,1:e:599,1:e:699,20:k:49249,25:b:20,26:b:0,27:b:800,28:b:0,30:b:1,33:b:0,34:e:250,36:b:40,37:b:0" > build/san.txt 2>&1 &
wait
python3 test/steps.py build/n?.raw build/play.raw build/max.raw
python3 test/listen.py build/n1.raw build/n3.raw build/n5.raw build/play.raw build/max.raw
grep -oE "[a-z_]+\.c:[0-9]+:[0-9]+: runtime error.*|ERROR: Addr.*" build/san.txt | sort | uniq -c | sort -rn | head -12; tail -1 build/san.txt
for t in level frozen give gear hands wrongbit; do gcc -O2 -w -fwrapv -o build/$t test/$t.c -lm && ./build/$t | grep -E "FAIL|wrong" & done; gcc -O2 -w -fwrapv -pthread -o build/usbpage test/usbpage.c -lm && ./build/usbpage | grep -E "FAIL|wrong"; gcc -O1 -w -fsanitize=undefined,address -Ifelucca/hal -Ifelucca/bsp/chip -o build/jack test/jack.c && ./build/jack | grep -E "FAIL|wrong"; wait
gcc -O1 -w -fwrapv -fsanitize=undefined,address -o build/tapes test/tapes.c -lm && ASAN_OPTIONS=detect_leaks=0 ./build/tapes | grep -E "FAIL|NOT"
gcc -O2 -w -fwrapv -o build/stands test/stands.c -lm && ./build/stands | grep -E "FAIL|wrong"; sh test/heals.sh | grep -E "LOUD|QUIET|STOP|wrong"; sh test/days.sh | grep -E "FAIL|wrong"
[ -d build/docs ] && python3 test/docs.py; true
