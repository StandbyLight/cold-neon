# The rendered pictures

The FM-1, the city and the 3D lettering on the web pages, the README, the cheat sheet and in the trailer. Made with Blender 5 on a Mac; nothing here is needed to build the firmware.

    bash art/box/all.sh        every picture -> build/box/ (about half an hour)
    bash art/box/go.sh hero 1280 40        one picture, small and quick

| File | What |
|---|---|
| `kit.py` | Materials, lights, solids |
| `scenes.py` | The FM-1 (measured on a photo taken from above), the city, the hologram, the signs, the 3D words |
| `main.py` | One scene per picture: `hero`, `wide`, `street`, `title`, `title1`, `n_8`, `cut`, `cutr`, `figure`, `card`, `play` (the FM-1 with every key up, down and its knobs at 24 angles, for the trailer) |
| `sgi.py` | The headings in chrome (`h_play` ..) and the objects beside them (`o_keys` ..) on the front page: `S=sgi.py bash art/box/go.sh o_keys 800 96` |
| `figure.py` | Takes the hologram's points out of `art/far.py` -> `figure.npy` |
| `logo.py` | The Standby Light logo |

The finished pictures are in `docs/img/box/`. `docs/box.py` lays out the README's banner and the back of the box. The screens in the pictures are real ones, filmed with `docs/film.c`.
