#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# days on end (test/days.c), with the chip's own code for the USB port
set -e; cd "$(dirname "$0")/.."; U=felucca/bsp/chip/usb_host.c
sed -n '/^enum { UH_MSG_NONE/,/;/p; /^static struct {$/,/^} uh;/p' $U > build/uh_part.h
sed -n '/^static void usb_host_task(uint32_t now)$/,/^}$/p' $U > build/uh_task.h
sed -n 's/(now - /(now + i - /g; s/= now;/= now + i;/g; /^ *if (!w || uh\.run) uh\.t_ms/p' fm1/main.c > build/uh_line.h
gcc -O2 -w -fwrapv -o build/days test/days.c -lm && ./build/days
