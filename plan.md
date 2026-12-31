# Avenger3D: where it stands and what is left

Updated 2026-12-31 at about 06:35.

## What this is

A coded 3D remake of the video "RnL & Jordan Rudess - The Avenger" (196.76 s, 25 fps, a split
screen of 132 shots and 323 panel uses), in C++ on EACPModels and MakeASound. Each panel shows a
"take": one camera setup on one of the room stages, with the musician playing in time with
the track. `CLAUDE.md` and `docs/claude/*.md` describe the code; this file is only the state.

## Where everything is

- **Code:** `github.com/eyalamirmusic/Avenger3D` (public), branch `main`. No CI yet.
- **Reference (pictures, sound and video in Git LFS):** `reference/`: the video (`source/video.mp4`), frames, `shots.csv`,
  `panels.csv` and `storyboard/`. Helper scripts are in `.tools/` (ignored by git).
- **Builds:** `studio:Code/Avenger3D` (Mac), `win:C:/Code/Avenger3D` with
  `win:C:/Build/Avenger3D`, and the sources only on `linux:Code/Avenger3D`.
- **Renders (ignored by git):** `out/film3/avenger3d-film3.mp4`, the whole film with sound, and
  `out/film3/side-by-side.mp4`, the original beside it. `out/review2/` has every shot in pairs
  and the brightness and colour of every panel (`panels.csv`).
- **Work in progress:** `out/briefs/`: the agents' shared briefs and the running fix list,
  `shared-fixes.md`.
- **Leftover local folders:** `~/Code/Avenger3D-winport*` and `~/Code/Avenger3D-linuxport*` are
  no longer needed; delete them only when the user agrees.

## Done

1. The two lifetime bugs from the Linux bring-up.
2. People in all 122 takes, performing in time with the track.
3. Two reviews of every shot against the original; cuts match to the frame.
4. A pass over light and colour, driven by measurements of 318 panels.
5. Faces, hair, skin, headphones, shirts, neck, guitars, bass, cymbals and microphones redone.
6. The whole film rendered three times at 1280x720 with sound: 4,919 frames, none missing.
7. Tests: 419 of 419 on studio and on win, with the code of the third film. Not run on linux.
8. Live playback made faster (numbers in `docs/claude/player.md`).

## Left, in order

1. The user watches the third film for motion and timing; fix what they find.
2. Play the film live in a real window and watch 66 s and 168 s: so far it was only simulated.
3. The singer's face, if the user wants it closer: nose still a wedge, fringe ends too even,
   glasses too tall, mouth hidden by the cheek in profile (38.5 s).
4. The smaller items in `out/briefs/shared-fixes.md`, as far as they show in motion.

## Known and left alone

- Quickly repeated chords may lift the keyboard player's hand within one or two frames:
  `stateOf()` in `Film/Performance/Keys.cpp` ends its hold too suddenly.
- `vocalist/face-low-tablet-warrior`: shots 64 and 66 need opposite backgrounds; ours suits neither.
- The second man's hair does not move when he laughs (151.5 s).

## Questions only the user can answer (defaults in brackets)

- Motion blur in the rendered film? [none; the original blurs fast hands and sticks]
- May the Linux machine be used again, one render at a time? [no: on 2026-12-30 parallel renders
  ran it out of memory and ended the user's desktop session]
- Who is the second man sharing a guitar on the sofa at about 152 s? [a seventh character]
- Who plays the sunburst guitar in a blue top and tartan shorts at about 133 s? [the guitarist]
- Whose hands play the iPad in the close-ups? [Jordan's figure, hands only]
- Shirt prints, tablet art, banner and logos look like third-party designs. [original
  look-alikes]
- In the kick-pedal close-up (11.7 to 13.7 s) the foot in the footage strikes at about
  12.18 s, between the track's kicks at 11.81 and 12.38 s. [the 3D drummer follows the music]
- Is there a master above 720p, or photos or measurements of the rooms? [working without]
