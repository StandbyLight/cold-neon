#!/bin/bash
# a sheet of six pictures: opening, at rest, a key down, volume page 1, over the city, the street
cd "$(dirname "$0")/.." || exit 1
gcc -O2 -w -o build/host test/host.c || exit 1
./build/host 32 ${1:-5} - "0.1:s:build/s0.ppm,14:s:build/s0.ppm,16:k:1000,19:s:build/s1.ppm,20:k:0,20.1:b:3000,20.2:b:0,21.2:s:build/s2.ppm,21.4:e:001,21.6:e:001,22.5:s:build/s3.ppm,22.6:b:3000,22.7:b:0,22.8:b:3000,22.9:b:0,23:b:40,23.2:b:0,25.5:s:build/s4.ppm,26.1:b:40,26.2:b:0,29:s:build/s5.ppm"
python3 -c "
from PIL import Image
s=Image.new('RGB',(1460,970))
for i in range(6): s.paste(Image.open(f'build/s{i}.ppm').resize((480,480),0),((i%3)*490,(i//3)*490))
s.save('build/cities.png')"
