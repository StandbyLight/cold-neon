#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""COLD NEON for the FM-1: compile, link, check, pack -> build/fm1/cold-neon-VERSION.fwsc

   python3 fm1/build.py            (after python3 web/build.py; the compiler runs in the docker image fm1-toolchain:1, see BUILDING.md)

The hardware layer (felucca-bsp, MPL-2.0), the update loader and the packer (Felucca, GPL-3.0) are in felucca/, unchanged: see its README."""
import hashlib, json, os, re, shutil, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent.parent
FEL = HERE / "felucca"
OUT = HERE / "build/fm1"
VERSION, IDENT = "1.1.0", "FM-1_26536366"                                        # (COLD NEON on a telephone's keys; the same for every version. Up to 0.29.4 it was FM-1_951, which others use too)
OTA_SHA = "d957155be01e43fd"                                                   # the loader that has installed on a real FM-1
XIP, RAM0, RAM1 = 0x02000120, 0x01C08000, 0x01C74000
C1_STACK = 4096                                                                # the second core's: it draws the picture (the lowest 256 bytes are its guard)
sys.path[:0] = [str(HERE / "fm1"), str(FEL / "tools")]


def sh(script):
    r = subprocess.run(["docker", "run", "--rm", "--user", f"{os.getuid()}:{os.getgid()}", "-e", "HOME=/tmp", "-v", f"{HERE}:/w", "-v", f"{FEL / 'bsp'}:/bsp:ro", "-w", "/w", "fm1-toolchain:1", "sh", "-ec", script], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return r.stdout + r.stderr


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    log = sh(f"""T=/opt/jieli/toolchain; CC="$T/pi32v2/bin/clang -target pi32v2"; O=build/fm1
$CC -c /bsp/chip/crt0.S -o $O/crt0.o; $CC -c /bsp/chip/fm1_vec.S -o $O/vec.o; $CC -c /bsp/chip/fm1_isr.S -o $O/isr.o; $CC -DFM1_CPU1_USTACK_BYTES={C1_STACK} -c /bsp/chip/fm1_cpu1.S -o $O/cpu1.o
$CC -Os -ffunction-sections -fno-builtin -fwrapv -Wall -Wno-unused-function -Wno-empty-body -Wno-parentheses -Wno-dangling-else -DFM1_CPU1_USTACK_BYTES={C1_STACK} -DFELUCCA_ID='"{IDENT}"' -DVERSION_='"{VERSION}"' -DFELUCCA_USB_PRODUCT='"COLD NEON FM-1"' -DFELUCCA_USB_MANUFACTURER='"Standby Light"' -Ifelucca/hal -I/bsp/chip -I/bsp/boards/fm1 -c fm1/main.c -o $O/main.o
$T/pi32v2/bin/ld -T fm1/app.ld $O/crt0.o $O/vec.o $O/isr.o $O/cpu1.o $O/main.o -o $O/app.elf
for s in text data ram_text; do $T/common/bin/objcopy -O binary -j .$s $O/app.elf $O/$s.bin; done
$T/common/bin/objdump -t $O/app.elf > $O/app.sym; $T/common/bin/objdump -d $O/app.elf > $O/app.dis; $T/common/bin/objdump -d -j .ram_text $O/app.elf > $O/rt.dis""")
    log += sh("""T=/opt/jieli/toolchain; CC="$T/pi32v2/bin/clang -target pi32v2"; O=build/fm1; L=felucca/loader
$CC -c $L/crt0_ldr.S -o $O/crt0_ldr.o; $CC -Os -ffunction-sections -fno-builtin -Wall -Wno-unused-function -Ifelucca/hal -I/bsp/chip -I/bsp/boards/fm1 -c $L/loader.c -o $O/loader.o
$T/pi32v2/bin/ld --gc-sections -e _start -T $L/loader.ld $O/crt0_ldr.o $O/loader.o -o $O/loader.elf; $T/common/bin/objcopy -O binary -j .text $O/loader.elf $O/loader.bin
python3 -B felucca/tools/loader_make.py $O/loader.bin $O/ota.bin""")
    if log.strip():
        print(log.strip())
    syms, dis, rt = ((OUT / f).read_text() for f in ("app.sym", "app.dis", "rt.dis"))
    sym = lambda n: int(re.search(r"^([0-9a-f]+) .*\s" + n + r"$", syms, re.M)[1], 16)
    img = bytearray((OUT / "text.bin").read_bytes())
    for f, at in sorted((("ram_text", sym("_rt_load")), ("data", sym("_data_load"))), key=lambda a: a[1]):
        b = (OUT / f"{f}.bin").read_bytes()
        if b:
            assert at % 4 == 0 and at - XIP >= len(img), (f, hex(at), len(img))
            img += b"\xff" * (at - XIP - len(img)) + b
    img += b"\xff" * (-len(img) % 4)
    (OUT / "app.bin").write_bytes(img)
    import fm1pkg_make as pk
    from stack import deepest, frames
    deep = deepest(frames(dis), "all_of_it")[0]
    line = re.compile(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t(.*)$")
    rom = [m[0].strip() for m in map(line.match, dis.splitlines()) if m for v in re.findall(r"= (-?\d+) <|call -?\d+ <[^:>]*: ([0-9a-f]+) >", m[3]) if 0xFFC00000 <= ((int(v[0]) & 0xFFFFFFFF) if v[0] else int(v[1], 16)) < 0xFFD00000]
    c1 = (sym("_c1_start"), sym("_c1_end"))                                    # (the second core's loop calls the job it is given; it is given none while the flash is busy: fm1_cpu1.h)
    calls = [x for x in rt.splitlines() if (m := line.match(x)) and re.search(r"\bcall\b", x) and not (c1[0] <= int(m[1], 16) < c1[1])]
    ota = (OUT / "ota.bin").read_bytes()
    room, ram = pk.APP_SLOT - len(img), RAM1 - sym("_bss_end")
    checks = {
        "it starts where the chip jumps to": sym("_start") == XIP, "it begins with the entry stub": bytes(img[:4]) == bytes.fromhex("04818000"),
        "it fits in the program's slot": room >= 0, "4 KB of memory or more is left": ram >= 4096,
        "what runs while the flash is busy calls nothing": not calls and rt.count("\n") > 50, "nothing refers to the chip's ROM": not rom,
        f"the picture ({deep} bytes deep) fits the second core's stack": 1500 < deep <= C1_STACK - 256 - 512,
        "the update loader is the one that has installed before": hashlib.sha256(ota).hexdigest().startswith(OTA_SHA),
    }
    for k, v in checks.items():
        print("  ok  " if v else "  FAIL", k)
    if not all(checks.values()):
        sys.exit(f"not packed: room {room}, memory {ram}, {calls[:2]}, {rom[:2]}")
    f = OUT / f"cold-neon-{VERSION}.fwsc"
    sh(f"python3 -B felucca/tools/fm1pkg_make.py build/fm1/app.bin build/fm1/ota.bin build/fm1/{f.name} --product {IDENT}")      # (JieLi's three files are in the image)
    pkg = f.read_bytes()
    info = {"version": VERSION, "identity": IDENT, "flash": len(img), "slot": pk.APP_SLOT, "ram": RAM1 - RAM0 - ram, "ram_all": RAM1 - RAM0, "low": sym("_low_end") - 0x01C00000, "low_all": 0x6000, "package": f.name, "bytes": len(pkg), "sha256": hashlib.sha256(pkg).hexdigest()}
    (OUT / "info.json").write_text(json.dumps(info, indent=1))
    print(json.dumps(info))


if __name__ == "__main__":
    main()
