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
| `walk.py` | The trailer's street and store. It reads `street.py`, `shop.py`, `walkcam.py` (camera, rain, light over time) and `pose.py` (what the FM-1 does in each picture) |
| `cine.py` | The trailer's close-ups of the FM-1 |
| `cast.py` | The people on the street: a figure, a recorded movement and a simulated coat |

The trailer for 1.1 is made in this order: `docs/trailer11.py` (the music, played by the firmware), `docs/trailer11frames.py` (the FM-1's screen and keys, picture by picture), `walk.py` and `cine.py` in Blender, then `docs/trailer11cut.py` (titles, filter, sound).

## Objects and people in the trailer

They are not in this repository. `walk.py` looks for them in the folders named by `BOXMODELS`, `BOXPROPS`, `BOXCAST` and `BOXSKIN`.

- 3D objects, CC0 1.0, from Poly Haven (polyhaven.com) and from mint.gg, which has them from Poly Haven. Made by Alexander Otterbeck, Arrangemonk, Benny Weimer, elli moeller, Ethan Simon-Law, Gabriel Radic, Galo Benivegna, GurJas Studios, James Ray Cock, Jenelle van Heerden, John Hutcheson, Jorge Camacho, Joseph Burgan, Jule Bielitz, Juniix, Kuutti Siitonen, Luca B, Lukas Walzer, Mateusz Sadek, Michal Wisniewski, Monsta3D, MP, Pacific Penguin, ParzivalCG, PeterM, PierreB3D, Rahul Chaudhary, Raunox, Rico Cilliers, Riley Queen, Sean Buckley, Thomas Paul Mouilleron, Ulan Cabanilla, UM JOORIN and Yann Kervran.
- "Low poly electronic components", CC0 1.0, from OpenGameArt (opengameart.org)
- People and their movements: Microsoft Rocketbox, MIT (LICENSES/MIT-Microsoft-Rocketbox.txt)
- Japanese lettering: Noto Sans CJK, as it comes with Blender, SIL OFL 1.1

The finished pictures are in `docs/img/box/`. `docs/box.py` lays out the README's banner and the back of the box. The screens in the pictures are real ones, filmed with `docs/film.c`.
