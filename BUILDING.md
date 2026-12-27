# Build it

You need Linux on a PC (x86-64), Docker, Python 3 with numpy, scipy, Pillow and fontTools, gcc, and Node 18 or newer for some of the checks.

## Once: the compilers

Everything is in one Docker image, `fm1-toolchain:1`: JieLi's compiler for the FM-1's chip, three files from JieLi's AC79 SDK that every FM-1 package contains, and Emscripten for the browser version.

JieLi's compiler has to be fetched by hand first. The Dockerfile wants `jieli-linux-toolchains-20260730.1.tar.xz` in `toolchain/cache/` and checks its SHA-256. It is what https://pkgman.jieliapp.com/s/linux-toolchain gave in fall 2026.

    docker build -t fm1-toolchain:1 toolchain

## The firmware and the browser version

    python3 art/city.py        once: renders the city
    python3 web/build.py       the browser version -> build/site/
    python3 fm1/build.py       the firmware -> build/fm1/cold-neon-VERSION.fwsc
    python3 fm1/release.py     the firmware with its installer page, source and licenses -> build/release/ (commit first)

`web/build.py` also makes `build/gen.h` with the picture's data, so run it before `fm1/build.py`. Serve `build/site/` with any web server, for example `python3 -m http.server -d build/site`.

`fm1/build.py` checks what it made before it packs it: that it fits, that nothing calls into flash while the flash is being written, that the second core's stack is large enough, and that the update loader is byte for byte the one that is known to install.

## The checks

    bash test/all.sh           sound and memory, about a minute
    bash test/board.sh         the FM-1's own code on a simulated FM-1, from power-on (after fm1/release.py)
    bash test/whole.sh         random playing across the whole firmware, on both cores
    bash test/dirty.sh         does redrawing only what changed give the same picture?
    bash test/keyboard.sh      a USB keyboard at the port
    bash test/cable.sh         sound over USB
    node test/rehearse.mjs build/release/cold-neon-VERSION/INSTALL-COLD-NEON.html build/release/cold-neon-VERSION/cold-neon-VERSION.fwsc
                               installing over other firmware, with the cable pulled, and back again

## The guides

    bash docs/make.sh          manual, quick start, cheat sheet, card, films (needs ffmpeg; the films take a while)
    bash docs/on-the-mac.sh user@server scratch-folder project-folder https://the-pages.address/    the PDFs and the solids for the 3D printer (needs Chrome and OpenSCAD, runs on a Mac)
    python3 test/docs.py       do the guides still say what the firmware does?

`docs/where.json` says where the guides' links to the browser version, the installer and the files go.

The rendered pictures in `docs/img/box/` are made with Blender from the scripts in `art/box/`; its README says how.
