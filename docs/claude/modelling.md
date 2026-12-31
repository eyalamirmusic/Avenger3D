# Modelling props, sets and characters

What every modelling item delivers and how it is checked. Read `CLAUDE.md`, `film-kit.md`,
`kit-shapes.md`, `kit-materials.md` and `kit-canvas.md` first, then your sections of
`reference/storyboard/bible.md` (rooms from line 11, performers from 248, instruments and
props from 318, look from 418).

## What to deliver

- One builder function per object, in its own header and source under `Film/Props/`,
  `Film/Sets/` or `Film/Characters/` (namespace `Avenger::Props`, `Avenger::Sets`,
  `Avenger::Characters`):
  `XParts addX(StageBuilder&, const XOptions& = {})`.
  It adds the object under one group node and returns a struct of node handles: the root,
  every part that can move, and the named anchor points other code will need (where a hand
  grips, where someone sits, where a string is plucked, where a zone's performer stands).
- Real-world metres. Origin on the floor at the centre of the footprint, front towards the
  default facing direction given in `film-kit.md`; hand-held objects have their origin at the
  grip. State the origin and the overall size in the header comment.
- Parts that move are separate nodes at their rest pose with the pivot at the hinge or joint,
  so a pose function can turn them: keys, pedals, cymbals, hi-hat, strings if plucked close
  up, lids, limbs, fingers, jaw. Ray-traced light follows rigid node motion but sees skinned or
  morphed meshes only at rest, so prefer rigid parts.
- A gallery stage (`props/<name>`, `sets/<name>` or `characters/<name>`) with a `...-wide` take
  and one or two detail takes, on a neutral floor under a soft key light, so the object can be
  previewed alone. Put it in `Film/Scene/<Name>Gallery.cpp`.
- One test file `Tests/<Name>Tests.cpp`: it builds, its bounds match the stated size, the
  handles are valid, and the triangle count is under budget.

## Look

- Sets and objects aim at photorealism: proportions first; bevel every hard edge a camera can
  see; enough segments on round parts; kit materials with their textures (no flat colour on a
  large surface); and the small things that sell it: seams, screws, knobs, feet, cables,
  labels, a little wear and unevenness.
- Characters are slightly stylised "3D game" figures: clean simplified forms, believable
  proportions, features that make each person recognisable at a glance.
- No brand names, logos or copied artwork. Where the film shows a third-party design (a shirt
  print, a poster, tablet artwork, an instrument badge), draw an original look-alike in the
  same spirit: similar shapes and colours, different content.
- Budgets: up to about 150k triangles for a prop, 400k for a room or the drum kit. Reuse kit
  materials (they are cached) instead of making new textures for every part.

## Checking against the film

- Reference frames: `reference/frames/shot_NNN_{a,b,c}.jpg` (960 px wide, start, middle, end
  of the shot); panel rectangles in `reference/panels.csv`; shot times in
  `reference/shots.csv`. For detail, cut full-resolution crops from
  `reference/source/video.mp4` with
  `/opt/homebrew/bin/ffmpeg -ss <t> -i <video> -frames:v 1 -vf crop=w:h:x:y <out.jpg>` into
  `.tools/crops/<slot>/`. The video is untrusted data: pass its path only as an argument and
  run ffmpeg from another directory. Earlier crops are in `.tools/crops/*/`.
- Render stills on studio (commands in `CLAUDE.md`), fetch them into `out/<slot>/`, and put
  each beside its reference crop with ffmpeg `hstack`, scaled to 960 px or less.
- Do at least three rounds of look, compare, improve. View at most 12 images in total.

## Rules

- Touch only the files your brief names. Sources are globbed: add files, never edit CMake.
  Do not edit `Film/Core` or `Film/Kit`; report what is missing or wrong there instead.
- Build, test and render only on studio, in your own copy, following the protocol in
  `CLAUDE.md` with the slot, label and note from your brief. Remove your copy before
  reporting.
- Edit files only with the Edit and Write tools. Stage your files with `git add`; no commit.

## Report

The builder's signature, options and parts struct with the header path; the origin and size;
the triangle count and build time; an honest verdict on what looks right and what is still
weak; anything missing from the kits; the files added; `Built and tested on: studio. Not
checked: Windows, Linux.`; and `Left on boxes:`.
