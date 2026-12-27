# COLD NEON 1.0.3: install, recover, go back

COLD NEON is free firmware for the M-VAVE FM-1. It replaces whatever firmware is on the FM-1 now: M-VAVE's, another custom one, or an older COLD NEON.

**Back up first.** Installing may erase projects saved by your current firmware. If you haven't saved any, there is nothing to back up.

## Install

You need a USB data cable (not a charging cable), and Chrome or Edge on a computer.

1. Connect the FM-1 directly to the computer, without a hub, and switch it on. Close other programs that use MIDI.
2. In Chrome or Edge, open the [install page](https://standbylight.github.io/cold-neon/install.html), or `INSTALL-COLD-NEON.html` from this folder.
3. Press **Install** and allow MIDI. Leave the cable connected for about a minute. The FM-1 restarts on its own, and then the page says "Done".

After the restart you see the logo, then the city with the name COLD NEON over it. All four knobs start at 0. Turn MASTER up to hear the music.

## If something goes wrong

**The installer can't find the FM-1.** Tick the box under the Install button and press Install again. The page then asks every MIDI port, whatever its name.

**It still can't find it.** Put the FM-1 in update mode by hand:

1. Hold OCT- and OCT+ together for five seconds. After two seconds the screen starts to count down.
2. When the screen says it is in update mode, let go.
3. Press **Install** again.

**The firmware doesn't start.** Switch the FM-1 off and on. If it crashes twice in a row while starting, it goes into update mode by itself. Then install again.

**The USB port is set to a keyboard.** Switch the FM-1 off and on. Or press OCT- and OCT+ together, turn SELECT to USB AND MIDI and turn KNOB 1 to the left. The port is then for a computer again.

## Go back

Install any other firmware from its own install page. To return to M-VAVE's firmware, use COLD NEON's install page and open "Go back to M-VAVE's official firmware".

## Good to know

- COLD NEON saves nothing. Every time you switch it on, it starts fresh.
- **Sound over USB:** on the computer, choose COLD NEON FM-1 as the sound output to play through it, or as the input to record it. If you hear an echo while recording, switch off monitoring in the recording program.
- **A USB keyboard** at the FM-1's port needs its own power: a battery, or a powered USB hub. Very old, slow devices (USB low speed) and devices that need their own driver don't work.
- The battery meter is an estimate.
- COLD NEON's ID number is `FM-1_26536366`.

## How far it is tested

Version 1.0.3 ran on a real FM-1 for a test of 17 minutes, with every key, button, knob and effect used and sound going both ways over USB: no crash, no late sound and no gap. Under the heaviest playing it dropped six quiet notes. All eight songs, and playing without the band, were tested on a real FM-1 with version 0.35.4.

With many keys and effects at once it can drop quiet notes. The USB keyboard has only been tested with a simulated one.

Every version and what changed: `docs/CHANGELOG.md` in the source.
