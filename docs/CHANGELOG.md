# COLD NEON: what changed

Each version says whether it has run on a real FM-1 or only on a computer. The versions before the first release were not public.

## 1.1.0 (2027-01-01), tested on a real FM-1

- New: your own chords. Play up to eight chords on the keys, or pick them from a list. The band then plays them round and round, with the instruments of whichever song is on. The menu has a page for them, YOUR CHORDS. On that page, a tap on HOME takes back the last change. CLEAR CHORDS in the menu's full list deletes all chords. Each chord can have its own length and its own instrument. When the menu is closed, the lowest keys start the chords. The chords are gone when you switch the FM-1 off.
- New: STAY IN THIS SONG, a line in the menu's full list. The song then no longer changes by itself.
- New: CHORD SOUND, also in the full list, picks the instrument that plays the chords.
- New: each of the eight sounds for your keys has its own volume. Hold ENV and turn KNOB 3, or send MIDI CC 45. KEYS VOLUME, which used to be there, is still on the menu's page BAND VOLUME.
- Changed: the eight sounds for your keys are now closer to each other in volume. The ones that start slowly, such as the choir and the reed, can now be heard even when you only tap a key.
- Changed: when you hold OCT- and OCT+ for five seconds, the screen now says RESCUE MODE instead of UPDATE MODE, and tells you how to leave it.
- New: on MIDI channel 16, CC 12 to 18 turn the knobs by one click.
- Fixed: COLD NEON now raises the chip's supply voltage when it starts, as M-VAVE's own firmware and others do. At the lower voltage some FM-1s read their memory wrong while both processor cores are busy, which can cause loud noises, clicks or a crash. COLD NEON's own test FM-1 never did this.
- Fixed: when a computer sends the FM-1's sound straight back to it over USB, the sound no longer stays very loud. COLD NEON turns the computer down until the loop dies away, which can take half a minute. The band and your keys stay as they are.
- Fixed: the FM-1's processor very rarely gets a number wrong. In earlier versions, a wrong number could cause a loud noise. Some of these lasted until you switched the FM-1 off, and others could stop the band on one chord. COLD NEON now constantly checks the numbers its sound depends on and replaces a wrong one. You may still hear a click or a short noise.
- Changed: the sound takes about a quarter less processor time than in 1.0.3. That leaves more of it for many keys and effects at once.
- Changed: a frozen reverb gets quieter until it is about as loud as the band. After a loud chord it used to stay much louder.
- Changed: the MIDI jack ignores electrical noise that isn't a MIDI message. This has only been tested with a simulated FM-1.
- Fixed: with MIDI out on, every note was sent twice, one and a half milliseconds apart.
- Fixed: some MIDI keyboards and programs send messages when they start that set the pitch bend range or choose a sound bank. These could turn the volume of your keys down to nothing or change ARP's time.
- Fixed: with MIDI out on, some notes from a keyboard at the MIDI jack didn't play.
- Fixed: when you pulled the cable of a keyboard out of the MIDI jack, a held note could go on.
- Fixed: a music program that sends MIDI clock could stop an update.
- Fixed: after the FM-1 had been on for more than three weeks, it no longer found a USB keyboard.
- Fixed: a tap on ENV or LFO now also changes the notes you are holding.
- Fixed: with ARP on, the lowest keys could start notes that were too low.
- Fixed: after you fade the band out, an effect or PLAY brings it back from every page.
- Fixed: a tap on HOME switches all effects off, even while you hold down an effect's key.
- Fixed: a rare click in the sound when the processor is very busy.
- Fixed: when the thin line under the chord's name jumped, a piece of it could stay on the screen. A wide letter such as W could lose its middle.
- Fixed: the guides said that holding OCT- and OCT+ helps when the install page can't find the FM-1. It doesn't. They now say what does.
- Fixed: the guides now warn about flashing light. They also say that the install page has to stay in front, and that COLD NEON has been tested on one FM-1.

## 1.0.3 (2026-12-27), tested on a real FM-1

- Changed: one tap on HOME switches everything off that you left on, whichever keys you used: all effects, and now also a frozen reverb. This also works on the menu's EFFECTS page, and while a button's page is still open. The menu's list has a line for it, ALL EFFECTS.
- Changed: two buttons now work together however quickly you press them. OCT- + FX, OCT- + SEL, and a button + HOME used to need a short wait after the first button.
- Changed: OCT- and OCT+ together always open the menu, also while a page is still open.
- Changed: hold HOME for half a second on the first page of the menu to reset all settings.
- Changed: if you fade the band out from the menu's list, it stays out until you turn it back or tap HOME on the main screen.
- New: the list has a line PICTURE WITHOUT TEXT.
- Fixed: on the EFFECTS page, an effect could stay on when you moved from one held key to the next.
- Fixed: texts that ran into each other on several pages, a sound's name and octave that ran into the next line, and a wrong character when more than nine effects were on.
- Fixed: clearer names on the screen. The first page of the menu is called SETTINGS, SLOW TREMOLO is now TREMOLO, STEPS is now BAND (its full name is BAND FADE TIME), and USB AND MIDI says when a device that isn't supported is plugged in.
- Fixed: the install page and `fm1_install.py` reported another version (FM-1_265) after a successful install, and the page's way back to M-VAVE's firmware stopped with a timeout. They now ask the FM-1 for its whole ID, and ask again when an answer gets lost.
- Fixed: the guides, checked line by line against the firmware. The manual now also explains the lights under the keys and the messages on the screen.

## 1.0.2 (2026-12-26), tested on a real FM-1

- Changed: in the menu you no longer have to hold one button and press another. On the EFFECTS page the keys work without HOME: hold a key for its effect, or tap it and the effect stays on. The same key again switches it off. Outside the menu, HOME and a key still work as before.
- New: a menu page USB AND MIDI. KNOB 1 sets the USB port for a computer or a keyboard, KNOB 2 switches MIDI out, KNOB 3 is the volume of a computer that plays through the FM-1. The menu now has 14 pages.
- Fixed: a computer listed Hügelton Instruments, who make Felucca, as the maker of COLD NEON's USB device. It now says Standby Light. Felucca's makers are still named in the credits.

## 1.0.1 (2026-12-26), tested on a real FM-1

- Changed: OCT- and OCT+ together now open the menu at once, and SELECT turns through all its pages: those of the buttons, the effects, both volume pages and the full list. Before, each press was the next of six pages. Press both again for the picture without text, and once more for the normal view.
- Changed: SELECT also turns the page while you hold a button and see its page. On GLO and REC it still picks from their list.
- Fixed: three texts on the screen. The bad phone line sounds rough and dull, it doesn't cut in and out. The sleep timer says ENDS IN. The overview says OCT- + FX and OCT- + SEL.

## 1.0.0 (2026-12-26), tested on a real FM-1

- Fixed: the main page came up on top of the title when you switched on. The title now fades out first, then the page fades in. Play or turn something and you don't have to wait for it.
- Fixed: when there was too much to do at once, a short piece of old sound could play again, which you heard as a click. The sound now has time to catch up.
- Changed: with many keys and effects at once, it now drops fewer quiet notes.
- Changed: the logo at the start stands by itself, without words.
- Fixed: with HOME held, the lights of the top three keys stayed dark, although the keys worked.
- Fixed: on the page with all settings, a long vibrato setting ran into the name of its button.

## 0.35.4 (2026-12-26), tested on a real FM-1

- A new street sound, made from three recordings: a quiet rooftop in Brooklyn, a city at night from a window, and an intersection in Tokyo. Every few minutes a car or the Brooklyn train passes far below, at random times.

## 0.34.4 (2026-12-26), tested only on a computer

- Once in every song, past its middle, the band slowly goes dull over one chord, until almost only the street is left. On the next chord it opens again, brighter than before, and the melody comes in with it. Play a key and it opens at once.
- Nothing in the street sound stands out anymore. Before, somebody called out in the recording, and you heard it every 9 to 15 seconds. The sound now also jumps to another place in the recording every few seconds, so it doesn't repeat.
- The lead instrument of each song is easier to hear: the chords step back while the melody plays, and the street is quieter in the quiet songs. After Curfew and Nobody Home are the most changed.

## 0.33.4 (2026-12-26), tested only on a computer
- Changed: five songs sounded too much alike. They now have different instruments in front, and differ in how high, how busy and how far away they are.
  - Wet Neon: a worn electric piano close by, a low reed, a choir far behind.
  - Nobody Home: mostly empty. Two held notes that end early, single piano notes, a slow flute.
  - Morning, Maybe: high strings over a deep bass, and one voice.
  - Night Market: plucked strings, busier than the others.
  - Lost Signal: no bass. Thin reeds, a soft pulse, and a signal tone that repeats and waits.
- Last Tram, Top Floor and After Curfew play exactly as before.

## 0.32.4 (2026-12-26), tested only on a computer
- New: the logo at the start is animated. A light passes over the letters, the red light switches on, and it turns into the neon sign of the city.
- Changed: PLAY switches the band off instead of pausing everything. The FM-1 is then a small synthesizer: every key gives its own note, and the sounds, ARP, the knobs and the effects work as before.
- Changed: the menu's line PAUSE is now THE BAND, on or off.
- Fixed: playing a key while paused brought the band's last chord back in.
- Fixed: while paused, ARP played only one of its extra notes.

## 0.31.4 (2026-12-26), tested only on a computer
- New: the Standby Light logo shows for three seconds when you switch on. The music starts right away, and any key or button skips the logo.
- Changed: when the logo is gone, the lights of the city come on one after another.
- Changed: on PLAY's page, the sleep timer's value is now called MUSIC ENDS IN. It was TURNS OFF IN, but the FM-1 itself stays on.
- Fixed: the screens called the second button SCL. It is SEL, as printed on the FM-1.

## 0.30.4 (2026-12-26), tested only on a computer
- Changed: COLD NEON has an ID number of its own, FM-1_26536366. Before, it shared one with other firmware. It installs over older versions as usual.

## 0.29.4 (2026-12-26), tested on a real FM-1
- Known: with many keys and effects at once it can still drop quiet notes or leave a very short gap. In two hard tests of about 15 minutes: one gap by itself, five with sound over USB in both directions.
- Changed: when the sound is short of time, the picture waits for a moment.
- Changed: a quiet note is only dropped when there is too much to do for a while, not at one short peak.

## 0.28.4 (2026-12-26), tested on a real FM-1
- Known: with a lot of keys and effects at once it drops more quiet notes than 0.27.4. With sound over USB in both directions, five short gaps in 24 minutes of hard playing.
- New: the menu has pages. Hold OCT- and turn SELECT to go through everything the buttons show when you hold them. The last page is the list of all settings.
- New: keys that feel pressure. Press a held key harder and the note slowly gets louder and brighter, with a little vibrato. LFO + KNOB 3 sets how much, or off.
- New: pressure from a MIDI keyboard works too (channel and key pressure). CC 44 sets how much it does.
- Changed: in the list of all settings KNOB 2 now moves from line to line, KNOB 3 from section to section.
- Faster: the second processor now draws the whole picture, so the first one is free for the sound.
- Faster: less work for the same sound. The picture stays at 24 to 25 a second with everything on (0.27.4: 11 to 18).
- Fixed: a small click on ELECTRIC PIANO and PLUCKED STRING when a note was played again while it was still ringing.

## 0.27.4 (2026-12-25), tested on a real FM-1
- Fixed: a click when WARPED TAPE or DISTANT RADIO went from light to full strength while it was on.
- Fixed: a click when the same bell or glass note was started twice at the same moment.

## 0.26.4 (2026-12-25), tested only on a computer
- New: sound over USB, both ways. Play a computer's sound through the FM-1 and its effects, or record COLD NEON on a computer.
- New: a menu with everything in it. Hold OCT-, turn SELECT. Each line also shows its button shortcut.
- Changed: plain names on the screen. For example, HALL is now REVERB, AGAIN AND AGAIN is LOOP, HOW THEY TREMBLE is VIBRATO.
- Fixed: at sunrise, windows behind the hologram turned into dark blue spots.
- Fixed: the level bars on the effects page were always at the top. Each effect now shows in the drawing.
- Fixed: the picture's glitches no longer cut through text, and no two lines of text overlap.
- Better: more snow, and you can see the light of the siren.
- Uses 8 KB less memory for the same sound.

## 0.25.4 (2026-12-25), tested only on a computer
- New: it gets light after an hour, then dark again. Sometimes it snows. You can also start both yourself with GLO.
- New: MIDI out over USB (hold OCT-, tap SEL). The eight volumes can be set by MIDI, CC 35 to 42.
- New: at 8 % battery the hologram disappears, at 3 % the red sign goes out.
- New: the airship has a loudspeaker voice. The version number shows when you switch on.
- Fixed: the drawing of the tape moved too fast.

## 0.24.4 (2026-12-24), tested only on a computer
- The settings pages move more smoothly.

## 0.23.4 (2026-12-24), tested only on a computer
- New drawings on the settings pages. A USB keyboard can be plugged in.
- Fixed: the battery meter stayed full after the USB cable was pulled.

## 0.20.4 (2026-12-24), tested on a real FM-1
- New: hold any button for its settings. The red sign shows the battery. A sleep timer.

## 0.18.4 (2026-12-24), tested on a real FM-1
- Smoother picture: 25 pictures a second instead of 21.

## 0.16.4 (2026-12-24), tested on a real FM-1
- Fixed: short dropouts in the sound when many keys were played at once.
