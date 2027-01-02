<p align="center"><img src="docs/img/box/banner.webp" alt="COLD NEON: the FM-1 synthesizer in front of a city at night, with a hologram of a woman between the buildings" width="100%"></p>

# COLD NEON

Free firmware for the M-VAVE FM-1 pocket synthesizer. With it, the FM-1 composes slow night music and plays it by itself, and the screen shows an animated city. Leave it on in the background, or play along on the keys. The chords change to fit your notes.

**[Play it in your browser](https://standbylight.github.io/cold-neon/play/)** (no FM-1 needed) · **[Install it](https://standbylight.github.io/cold-neon/install.html)** · [Quick start](https://standbylight.github.io/cold-neon/quick.html) · [Manual](https://standbylight.github.io/cold-neon/manual.html) · [Cheat sheet](https://standbylight.github.io/cold-neon/sheet-letter.pdf)

**You need** an M-VAVE FM-1, a USB data cable, and Chrome or Edge on a computer. Installing takes about a minute, and you can go back to M-VAVE's official firmware whenever you like. **Before you install,** back up any projects saved by the firmware you have now.

> **Flashing light:** The GLO button can start lightning (two or three flashes in a row) and a flickering neon sign. Neither starts by itself. If flashing light can affect you, don't press GLO, and don't send note 5 (GLO) on MIDI channel 16.

<p align="center"><img src="docs/img/box/demo.webp" alt="The screen of the FM-1: keys are played, the chords change, then an effect is held" width="480"></p>

## What it does

- **Songs.** There are eight, each with its own chords and instruments. If you don't pick one, the song changes by itself from time to time.
- **Play along.** Play something, and the chords change to fit it. When you stop, one of the instruments answers with a few notes. There are eight sounds for the keys, and twenty of the keys feel how hard you press. The instruments that play by themselves are called the band. Tap PLAY to switch the band off and use the FM-1 as a small synth.
- **Your own chords.** Play up to eight chords on the keys, or pick them from a list. The band then plays them round and round, with the instruments of whichever song is on. Each chord can have its own instrument and length. When the menu is closed, the lowest keys start your chords. To begin, press OCT- and OCT+ together and turn SELECT two clicks to the right, to YOUR CHORDS. The [manual](https://standbylight.github.io/cold-neon/manual.html#chords) explains the page.
- **Effects.** There are twelve: tape stop, reverse, loop, stutter, octave down, octave up, underwater, distant radio, bad phone line, warped tape, tremolo and reverb only. Hold HOME and press one key or several. On the menu's EFFECTS page, the keys work without HOME. The screen draws what the effects do.
- **The city.** Ten visual effects add texture to the music: a flickering neon sign, a metro train, an airship, a flying car, a siren, lightning, a searchlight, snow, a sunrise, and the hologram leaning in. The tall red neon sign is also the battery meter. When it is completely red, the battery is full. It goes dark from the top as the battery empties.
- **USB and MIDI.** MIDI in over USB or the MIDI jack, and MIDI out over USB. Sound over USB in both directions. You can also plug a USB music keyboard into the FM-1, if the keyboard has its own power.
- **Buttons and knobs.** Hold a button to see what it does, and turn a knob to change it. Every setting is also in one menu: press OCT- and OCT+ together and turn SELECT.

<p align="center"><img src="docs/img/box/back.webp" alt="COLD NEON's features, laid out like the back of a video game box" width="820"></p>

## Try this first

1. Turn MASTER up and leave it alone for a minute.
2. Play three or four slow notes, and listen to the chords change.
3. Turn KNOB 1 for reverb and KNOB 2 for rain. Then hold HOME and press the lowest key: the music slows to a stop, like a tape machine switched off. Let go of the key first, then of HOME.

## How far it is tested

Version 1.1.0 ran on a real FM-1 for more than an hour of tests. They covered every key, button, knob and effect, all eight songs, and playing without the band. They also covered your own chords, with different instruments, and sound going both ways over USB. It didn't crash or drop any notes, and the sound had no delays or gaps.

We have tested it on one FM-1, which has the newer flash chip. It should also work on the older chip, but we haven't tested that.

- With many keys and effects at once it can drop quiet notes.
- Playing from a USB music keyboard has only been tested with a simulated keyboard.
- The changes to the MIDI jack, and going back from 1.1.0 to M-VAVE's firmware, have only been tested with a simulated FM-1.
- COLD NEON saves nothing, not even your own chords. Every time you switch it on, it starts fresh.

[Version history](docs/CHANGELOG.md) · [Installing, recovery and going back](fm1/INSTALL.md)

## For developers

The same code runs in the browser and on the FM-1. [BUILDING.md](BUILDING.md) says how to build and test it, and [UI.md](UI.md) how the controls are meant to work.

| | |
|---|---|
| `src/` | The firmware itself. `snd.c`: sound. `score.c`: the music and how it follows the player. `pic.c`, `far.c`, `lights.c`: the picture. `over.c`, `pages.c`, `menu.c`: text and settings. `box.c`: buttons, knobs, keys and MIDI. `power.c`: the twelve effects. `state.c`: all settings |
| `fm1/` | What only the FM-1 needs: start-up, screen, MIDI jack, USB sound, key pressure. `build.py` makes the firmware |
| `web/` | What only the browser needs. `build.py` makes the page |
| `art/`, `assets/` | The figure, the city, the logo, the font and the recordings, and the scripts that prepare them |
| `docs/` | The manual, cheat sheet, printed card and videos, made from the names and numbers in the source |
| `test/` | The tests |
| `felucca/` | Parts of other projects: felucca-bsp (the hardware layer) and pieces of Felucca (update loader, packer, installer, browser panel). See its [README](felucca/README.md) |
| `toolchain/` | A Dockerfile with the compilers |

## Thanks

To everyone who tried COLD NEON and wrote back. These ideas and reports changed it:

- **bretasjr** (GitHub) asked for chords you can set yourself, with the low keys to play them and a list to pick them from. That is now YOUR CHORDS, new in 1.1.0.
- **radxwatson** (Reddit) reported loud notes. That led to the fixes for loud noises in 1.1.0.

Have an idea, or found a problem? [Open an issue](https://github.com/StandbyLight/cold-neon/issues).

## License

GPL-3.0-only. `felucca/bsp/` and the two `fm1/keytouch` files are MPL-2.0. The recordings and the figure are CC0. COLD NEON builds on other people's work: see the [credits](fm1/CREDITS.md) and `LICENSES/`.

Not affiliated with or endorsed by M-VAVE.
