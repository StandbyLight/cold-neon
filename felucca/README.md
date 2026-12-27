# Parts of other projects

COLD NEON is its own program, but it uses work by others. This folder holds that work.

| Folder | What | From | License |
|---|---|---|---|
| `bsp/` | felucca-bsp, the FM-1's hardware layer | https://github.com/hugelton/felucca-bsp, commit 34a15b91507691be3cec026fb39f41b902e8379a | MPL-2.0 (`bsp/LICENSE`, `bsp/NOTICE`) |
| `loader/`, `hal/` | The update loader, and one header that it uses | [Felucca](https://github.com/hugelton/Felucca) 1.8.5, `firmware/` | GPL-3.0-only |
| `tools/fm1pkg_make.py`, `tools/fm1_install.py` | The packer, and an installer for the command line, changed: it asks for the whole identity | Felucca 1.8.5, `tools/` | GPL-3.0-only |
| `tools/loader_make.py` | Wraps the loader. The functions are from `tools/build.py` | Felucca 1.8.5 | GPL-3.0-only |
| `web/index.html`, `web/worklet.js`, `web/fonts/` | The FM-1's panel in the browser, changed (see below) | Felucca 1.8.5, `web/emu/` | GPL-3.0-only; the font SIL OFL 1.1 |
| `web/installer.html` | The installer page as one file, changed (see below) | Felucca 1.8.5, `web/` | GPL-3.0-only |

Felucca and felucca-bsp are by Leo Kuroshita (@kurogedelic), Hügelton Instruments, and contributors.

## What is left out or changed

- `bsp/` is unchanged. Left out, because COLD NEON doesn't use them: the examples, tools, docs, loader, other devices' boards, all tests but two, and the radio drivers (`fm1_ble.h`, `fm1_ble_rf.h`, `fm1_bredr.h`, `ble_rf_tables_v15.h`, `fm1_rf_cal.h`, `fm1_wifi.h`).
- `web/index.html` and `web/worklet.js`: places for a name, a version and a few additions. `web/build.py` fills them in, and lists every change it makes.
- `web/installer.html`: the package is inside the page instead of beside it. It lists the ports it sees, and can ask every MIDI port when the FM-1 has an unknown name. When COLD NEON itself is on the FM-1, going back to the official firmware doesn't first offer a backup, because there is nothing to back up. The words name COLD NEON. The code that talks to the FM-1 is Felucca's, with these changes: after an answer of a name and three digits it asks for the whole ID (`handshake`, `askIdentity`), it reads an ID up to its first zero byte (`parseIdentity`), and firmware that doesn't answer the question about a backup gets the message that it can't be backed up. `tools/fm1_install.py` has the first two changes as well.
