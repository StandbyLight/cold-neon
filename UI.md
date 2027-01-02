# How the buttons, knobs and pages work

The rules behind COLD NEON's controls (`src/box.c`, `src/over.c`, `src/pages.c`, `src/menu.c`). A number in brackets is the version that brought the rule.

## The main screen

- **Everything has a fixed place.** Top left: whether it plays, and the time. Top right: the song, its key, then what the player's keys are set to, one line each, only what is on. Bottom: the chord, large, and the next one; then the four knobs, name over value, OFF at 0.
- **Touch a control** and the bottom line shows its name and value for two seconds.
- **All four knobs start at 0.** Every button has a function. PLAY switches the band off, and on again (0.32).
- **The battery** (0.20) is part of the picture: the red sign goes dark from the top. Fully lit is 100 %. At 8 % the hologram disappears, at 3 % the sign goes out (0.25); each says so once on the bottom line. Connected to a computer, both come back.
- **The clock** (0.25) is not the real time. It starts at 2:11. Sunrise is from 3:11 to 4:21, and it is night again by 5:01.
- **Text stays readable** (0.26). Glitches in the picture never go through a line of text, and no two texts touch.

## A button

- **Tap:** it does its thing.
- **Hold** (0.4 s): it shows its page and does nothing else (0.19). The page has its name, what a tap does, a drawing of what is going on now, and up to three values on KNOB 1 to 3. A short line marks where each value starts. Turn a knob before the page is there, and it appears at once.
- **Let go:** the page closes. If you changed something it stays six seconds longer, so that you have a hand free for the keys. HOME closes any page.
- **GLO and REC** (0.8) show a list instead of values: SELECT or KNOB 1 picks what they start. It comes when you let go. Snow and the sunrise (0.25) are on GLO's list; pick them again to stop them.
- **FX** works at once. Tapped, it stays on. **PLAY** has the sleep timer on its page (0.20), so the band goes when you let go. Without the band every key is its own note, and the sounds, the knobs and the effects work as before.
- **HOME while a button is held** (0.20): that page goes back to its starting values. Again: undo. With OCT- or OCT+ held it does the same for everything except the song, the sound, the four knobs, the GLO and REC picks, the USB port, MIDI out, the band being off, and what was left on (effects, frozen reverb). In the menu, hold HOME instead, because a tap closes it. On the menu's first page that resets everything (1.0.3); on YOUR CHORDS it leaves the menu, and a tap takes one step back (1.1). A button and HOME work however quickly they follow each other.

## Pages and the menu

- **In the menu one hand is enough** (1.0.2): nothing there needs one button held while another is pressed. Button combinations are shortcuts from outside the menu, and each one has a page or a line in the list that does the same with one key, button or knob. A new feature has to keep to that.
- **OCT- and OCT+ together** (1.0.1): the menu. Again: picture only. Again: the normal screen. (Before, each press was the next of six pages, and only the last one led to the menu.)
- **OCT- or OCT+ held:** every setting, and which button changes it. With SEL (0.25): MIDI out over USB on or off, on channels 1 to 5 for chords, melody, bass, bells (with the plucked patterns and ARP's extra notes) and the player's keys. With FX (0.23): the USB port is for a computer or for a keyboard; the main screen then says KEYBOARD or NO KEYBOARD YET.
- **SELECT turns the page wherever a page is open** (1.0.1): in the menu, on a button's page while it is held or for as long as it stays, and on the page of HOME and a knob. Only GLO and REC, while they are held, use SELECT for their list. With no page open SELECT is how busy the music is.
- **The menu** (0.26): its first page is the overview of all settings, where the four knobs still do what they always do. Then what each button shows when it is held, the effects, both volume pages (0.28). KNOB 1 to 4 change what is on them. It closes after 30 seconds or with HOME. Then what goes through the USB port (1.0.2). The last page lists everything, one value per line, with its shortcut underneath: KNOB 2 moves, KNOB 1 changes, KNOB 3 goes to the next section. Everything with a button combination is in this list. A new one needs a line in `src/menu.c`; `test/pages.c` fails if it is missing.
- **Volumes** go from OFF to 150. 100 is the original mix, and marked.

## The page YOUR CHORDS (1.1)

The densest page there is, so it has stricter rules. In the code: `own_...` in `src/score.c`, `page_own` in `src/over.c`.

**What is where**

- One row for each chord, up to eight, and `+` for the next. Each note stands above the key that plays it on the FM-1, and the keyboard below shows the chord at the cursor. Its bass note is to the left of the keyboard.
- Amber is the chord's root, the note it is named after (of a chord with a question mark: the bass), blue its other notes, white the note KNOB 2 has picked. A thin line is a note the band adds, when a chord has fewer than four. Red, at the left edge, is the chord that sounds now.
- The line under a name is how long the chord stays, beside the others. It is only there once one of them has a length of its own.
- A chord that is none of the kinds on KNOB 4 is called by its bass with a question mark, F?, and its KIND is OTHER (it was OWN, which on this page says nothing: they are all one's own). Its bass note is on the main screen too.

**What the controls do**

| Control | On this page |
|---|---|
| 2 to 4 keys together | A chord, at the cursor. It counts when all keys are up. On an empty place the cursor goes on to the next one, on a chord that was there it stays |
| 1 key | Puts that note in, or takes it out. A fifth note replaces the nearest |
| KNOB 1, CHORD | Which chord |
| KNOB 2, PICK | What KNOB 3 moves: ALL, INVERT, BASS, NOTE 1 to 4, LENGTH |
| KNOB 3, MOVE | ALL and BASS: by semitones. A note: past the others. INVERT: the next inversion, round and round; the bass stays. LENGTH: 1/4 to 4 times, the short line is 1 |
| KNOB 4, KIND | Major to diminished. To the left of the first: the page says WAIT, THEN LEFT AGAIN: DELETE, and only one more click, after a pause, does. However fast it is turned, no chord goes by accident, and never two. A chord that was played in comes back exactly when the knob comes back |
| ALGORITHM | What this chord is played on. The first click only says it, those that follow within four seconds change it. A chord with its own has a dot before its name; the others have what CHORD SOUND says |
| HOME tapped | One step back, up to eight. Turning one knob on and on is one step |
| HOME held | Out of the menu, after half a second. What it does elsewhere when it is held on does not begin until it has been let go |

- **HOME tapped is undo here, and held it leaves.** This is the only page where that is so (whoever tried it tapped to undo and was out of the menu, several times). Deleting all of them is CLEAR CHORDS in the full list, and that can be undone too.
- **The two lowest lines** always say what can be done next. After a knob: what KNOB 3 or 4 does now, for four seconds. Otherwise: that the band is off or the chords are switched off, if that is why they can't be heard, or what the keys do. While HOME is down: that it has to be held.
- A new text goes into `OWN_TIP`, `OWN_IDLE` or `OWN_FOOT` in `src/over.c`. `test/pages.c` measures them, the four columns and the longest chord names, and fails if two texts touch or one is too wide.

**Away from the page**

- The lowest keys, as many as there are chords, each bring one at once, and it stays while the key is held.
- Changing a chord is always heard: it switches them on again if they were off. Looking at one does not. KNOB 4 keeps the root, also of a chord over another bass.
- Each instrument is as loud as the song's own, in every song: `PADQ` in `src/score.c`, measured by `test/padlev.py`.
- CHORD SOUND and ALGORITHM are heard right away. When the instrument changes, there or from one chord to the next, the notes change hands one after the other (`pads` in `src/score.c`): four full voices cut off at once are heard as a click, and all of them faded first would leave a hole. `test/change.c` listens for both.
- Without lengths the band takes its time, as with its own chords, and waits for a tune to end. With a length on any of them all keep to theirs: a tune then goes on over the next chord, on its notes, and playing does not make a chord longer.
- CHORD LENGTH (hold SEL) still makes all of them longer or shorter together.
- Nothing is saved: they are gone when the FM-1 is switched off.

## Effects

HOME and a key: an effect on everything you hear (0.8). The lower 12 keys are the light version, the rest full strength. Several keys combine, always in the same order: first reverb only, then the tape (reverse, loop, stutter), its speed (tape stop, octave down, octave up), warped tape, then the sound (underwater, distant radio, bad phone line, tremolo). So octave down and loop together are a loop, one octave down.

Effects fade in over about half a second and out over one and a half (HOME + KNOB 3). Let go of HOME before the key and the effect stays on. HOME and the same key: off. Tap HOME: all off, the frozen reverb too (1.0.3), also on the EFFECTS page and on any page that stays after its button was let go; on the menu's other pages HOME only goes back; with none on, the last ones come back for a moment. Hold HOME alone: the band fades out, one instrument after another.

On the menu's page of effects the keys are the effects, without HOME (1.0.2): held, for as long as they are down; tapped (under a quarter of a second), the effect stays; the same key again takes it back. The keys light up as they do with HOME. A note that was already held goes on, and a MIDI keyboard still plays notes.

## Sound over USB (0.26)

The FM-1 is a speaker and a microphone for a computer. KNOB 1 (reverb), the effects and the sleep timer work on the computer's sound too; PLAY switches off only the band. The main screen says COMPUTER PLAYS. Its volume is in the menu and on CC 43. CC 35 to 42 are the eight other volumes.

## Words and drawings

- Call a thing what any other synth would call it: REVERB, VIBRATO DEPTH, LOOP, PASSING CAR (0.26). No jokes and no half sentences. Only song names may be poetic.
- A drawing shows what happens to the sound, never a picture of a knob: the dots are the notes that sound, the line is this chord, the bars are this melody.
- Red on a page means "now", nothing else.
- Ideas taken from: Teenage Engineering's OP-1 (drawings that react to what you do), Korg's minilogue xd (shows the starting value), AMB-1 and Penumbra (hold a button for a card, with the knobs under it).
- Avoid: hidden button layers with nothing on the screen.
