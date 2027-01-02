# COLD NEON 1.1.0: install, recover, go back

COLD NEON is free firmware for the M-VAVE FM-1. It replaces whatever firmware is on the FM-1 now: M-VAVE's, another custom one, or an older COLD NEON.

**Back up first.** Installing may erase projects saved by your current firmware. If you haven't saved any, there is nothing to back up.

**Flashing light:** The GLO button can start lightning (two or three flashes in a row) and a flickering neon sign. Neither starts by itself. If flashing light can affect you, don't press GLO, and don't send note 5 (GLO) on MIDI channel 16.

## Install

You need a USB data cable (not a charging cable), and Chrome or Edge on a computer.

1. Connect the FM-1 directly to the computer, without a hub, and switch it on. Connect only one FM-1, and unplug anything from its MIDI jack. Close other programs that use MIDI.
2. In Chrome or Edge, open the [install page](https://standbylight.github.io/cold-neon/install.html), or the file `INSTALL-COLD-NEON.html` from the release.
3. Press **Install** and allow MIDI. Leave the cable connected for about a minute, and keep the install page in front. The FM-1 restarts on its own, and then the page says "Done".

To install without a browser, run `python3 fm1_install.py cold-neon-1.1.0.fwsc`. Both files are in the release. You need Python with `mido` and `python-rtmidi`.

After the restart you see the logo, then the city with the name COLD NEON over it. All four knobs start at 0. Turn MASTER up to hear the music.

## If something goes wrong

**The install page can't find the FM-1.** Unplug the cable, switch the FM-1 off and on, and plug the cable in again. Close other programs that use MIDI. Then tick the box under the Install button and press Install again. The page then checks every MIDI port, whatever its name.

**The screen stays dark during an install.** That is normal while the firmware is written. Wait until the page says something, which can take three minutes. If the install stopped, plug the cable in again and press Install again.

**The screen says UPDATE and LEAVE IT PLUGGED IN.** The install is running. Don't touch the cable.

**The screen says NOT DONE and a number.** The install stopped. Plug the cable in again and press Install again. If you report it, include the number.

**The FM-1 doesn't start, or the install page still can't find it.** Unplug the cable, switch the FM-1 off and on, plug the cable in again and press Install. If that doesn't help, the [Firmware Hub's rescue page](https://thefirmwarehub.com/tools/rescue/) says what to do next. It lists the programs that can repair an FM-1 that no install page can find.

**Holding OCT- and OCT+ together doesn't help.** After five seconds this starts the chip's rescue mode, and no install page can find the FM-1 in that mode. The screen says RESCUE MODE (up to version 1.0.3: UPDATE MODE). Rescue mode also starts by itself, without any text on the screen, if the firmware crashes twice in a row while starting. To leave it, unplug the cable and switch the FM-1 off and on. If a Mac says that it can't read a disk, choose Ignore.

**The USB port is set for a keyboard.** Switch the FM-1 off and on. Or press OCT- and OCT+ together, turn SELECT to USB AND MIDI and turn KNOB 1 to the left. The port then works with a computer again.

## Go back

Install any other firmware from its own install page. To return to M-VAVE's firmware, first download version V15 or V16 (the file `FM-1.fwsc`) from [m-vave.com/download](https://www.m-vave.com/download). Then open COLD NEON's install page, open "Go back to M-VAVE's official firmware" and choose that file.

**If going back stops halfway,** plug the cable in again. Choose the same file again, tick the box for an interrupted install, and press **Go back to official firmware** once more. Don't press Install: that installs COLD NEON. If it was installing COLD NEON that stopped halfway, finish that first, then go back.

## Good to know

- COLD NEON saves nothing, not even your own chords. Every time you switch it on, it starts fresh.
- **Sound over USB:** on the computer, choose COLD NEON FM-1 as the sound output to play through it, or as the input to record it. If you hear an echo while recording, switch off monitoring in the recording program.
- **A USB music keyboard** plugged into the FM-1 needs its own power: a battery, or a powered USB hub. Very old, slow devices (USB low speed) and devices that need their own driver don't work.
- The battery meter is an estimate.
- COLD NEON's ID number is `FM-1_26536366`. Install pages recognize it by this number.

## How far it is tested

Version 1.1.0 ran on a real FM-1 for more than an hour of tests. They covered every key, button, knob and effect, all eight songs, and playing without the band. They also covered your own chords, with different instruments, and sound going both ways over USB. It didn't crash or drop any notes, and the sound had no delays or gaps.

We have tested it on one FM-1, which has the newer flash chip. It should also work on the older chip, but we haven't tested that.

With many keys and effects at once it can drop quiet notes. Playing from a USB music keyboard has only been tested with a simulated keyboard. The changes to the MIDI jack, and going back from 1.1.0 to M-VAVE's firmware, have only been tested with a simulated FM-1.

Every version and what changed: `docs/CHANGELOG.md` in the source.

GPL-3.0. Not affiliated with M-VAVE.
