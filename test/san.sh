#!/bin/bash
# with HOME tapped 0 to 6 times, every punch, on every page, with everything on, and once with the power out, under the address and undefined-behaviour checkers
cd "$(dirname "$0")/.." || exit 1
gcc -O1 -g -w -fsanitize=undefined,address -fno-sanitize=shift-base -o build/hostsan test/host.c || exit 1
A="1:e:399,1:e:499,1:e:599,1:e:699,20:k:49249,25:b:20,25.1:b:0,27:b:800,27.1:b:0,30:b:1,33:b:0,34:e:250,36:b:3000,36.1:b:0,37:b:3000,37.1:b:0,37.5:e:320,38:e:480,39:b:3000,39.1:b:0,39.5:e:320,42:b:40,47:b:0,48:k:9,52:k:0,53:b:40,53.2:e:399,53.4:e:351,53.6:e:599,53.8:b:0,54:b:40,54.1:b:0,54.5:b:40,54.6:k:1,54.9:k:2,55.2:k:4,55.5:k:8,55.8:k:10,56.1:k:20,56.4:k:40,56.7:k:80,57:k:100,57.3:k:200,57.6:k:C00,57.9:k:FFF000,58.2:k:7FFFFFF,58.5:k:0,58.6:b:0,58.7:b:40"
for h in 0 1 2 3 4 5 6; do for s in 1 2; do B="$A"; for ((i=0;i<h;i++)); do B="0.$((i+1)):b:40,0.$((i+1))5:b:0,$B"; done; B=$(echo "$B" | tr "," "\n" | sort -t: -k1,1n -s | paste -sd,); ./build/hostsan 60 $((h+5*s)) - "$B" > build/san$h$s.txt 2>&1 & done; done; wait
cat build/san??.txt | grep -E "runtime error|ERROR: Addr" | sort | uniq -c; echo "bad accesses: $(cat build/san??.txt | grep -cE "runtime error|ERROR: Addr"); runs finished: $(cat build/san??.txt | grep -c pictures) of 14"
