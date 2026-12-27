#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# All the pictures, on a Mac with Blender 5: about half an hour. Then shoot.sh
cd "$(dirname "$0")"
./go.sh title 2000 128; ./go.sh title1 2400 128; for n in 1 2 3 4 5 8 12; do ./go.sh n_$n 640 96; done; ./go.sh cut 1800 128; ./go.sh cutr 1800 128; ./go.sh figure 900 64; ./go.sh top 2600 160; ./go.sh street 1650 96; ./go.sh wide 2400 96; ./go.sh hero 2400 110; ./go.sh card 1920 90 stl=$PWD/../../build/docs/card/cold-neon-card.stl; ./go.sh play 1920 64
