# Timed effects

Every effect found in the `## Timeline effects` sections of the six `takes_*.md`, the notes of the `panel_takes_*.csv`, `graphics.md`, and (where named) the group storyboards. None is implemented by the takes. Sorted by start time.

- `panel` is the number in `panels.csv`, not the drawing order. Times are film seconds; `~` means read by eye.
- "Timeline:" says what `Film/Timeline/Data` already does about it.
- Rectangles are x,y,w,h on the 1280x720 canvas.

## Fades, wipes, blends, masks, panel changes

| shot | panel | start | end | kind | description |
|---|---|---|---|---|---|
| 1 | 1 | 0.70 | ~3.30 | fade in | From black: black until 0.70, dim at 1.30, near full by about 3.30. Timeline: `fadeIn(2.5)`, which is linear from 0.00 to 2.50 (disagrees) |
| 2 | 1 | 5.80 | 11.28 | vignette | Dark, to black corners. The guitarist file puts it down to the light, not to a layer added in post |
| 3 | 1 | 11.28 | 11.72 | vignette, dimming | Soft vignette; the keyboard at the left is dimmed to flat grey |
| 8 | 2 | 15.60 | 16.40 | blend | Inset 828,370,436,343 over full-canvas panel 1, lighten or additive (mode is a guess): chrome legs of panel 1 show through, overlapping whites clip to flat pale grey, hard edges, no border. Timeline: opacity 0.6 (disagrees) |
| 30 | 1 | 38.68 | 38.68 | panel resize | Instant, at the 029 to 030 boundary: 446x720 becomes 446x461, the picture is not rescaled. Timeline: done |
| 43 | 1 | 53.28 | 53.80 | wipe out | Vertical blinds, 5 bars about 76 px apart, left bars open first, revealing panel 2. Whole at 53.20, about half gone at 53.45, thin slivers at 53.70, gone at 53.80. Rectangle 939,17,326,269 (vocalist file and group 3) or 938,0,327,287 (guitarist file). Timeline: the first rectangle, removed at 53.80 by a split |
| 49 to 52 | 1 in 049, else 2 | 61.52 | 66.00 | mask, grade | Dark oval vignette, black over the hair and corners, with a warm amber grade. A separate layer, not the camera |
| 54 | 1 | 69.56 | 70.68 | mask, grade | Feathered dark ellipse; nearly colourless, black outside |
| 56, 57 | 1 | 71.52 | 73.24 | mask, grade | The same feathered dark ellipse (panel is mirrored) |
| 58 | 1 | 73.24 | 73.96 | mask, grade | Dark cap over the top; brighter amber than 049 to 052. Opaque inset |
| 77 | 3 | 100.48 | 100.48 | pop on | Appears over black while the other two panels play on. Timeline: done |
| 86 | 1 | 107.24 | 107.72 | wipe out | Box growing from the canvas top-left, revealing panel 2: covers 0,0 to 1280t,720t with t = (time - 107.24) / 1.0 s. First visible on the inset at 107.40, inset gone at 107.72; cut off by the shot change at 107.84. The vocalist file gives the start as 107.40, the drummer and group 5 files as 107.24. Timeline: removed at 107.72 by a split |
| 87 | 2 | 107.80 | 107.84 | early panel | The panel of shot 087 at about 672,189 to 1280,531 is already on top of the drums in the last frame of 086. The drummer file calls it the keys panel; it is `jordan/profile-high-close`. Timeline: starts at 107.84 |
| 96 | 2, 3 | 127.64 | 127.64 | panel change | Panel 2 is not rescaled, only covered from x = 667 by panel 3. Timeline: done, as a narrower panel 2 |
| 101 | 1 | 131.80 | 131.80 | punch-in | 2.12x on the running footage of 100 panel 2. Timeline: done |
| 106 | 2 | 134.84 | 134.84 | hidden cut | `bassist/plucking-ecu` in 571,9,280,335 becomes `vocalist/canted-narrow-red` in 576,5,268,342. Timeline: done, by a split |
| 115 | 1 | 147.40 | 147.40 | hidden cut | `guitarist/fretboard-front-level` in 6,8,358,134 becomes `guitarist/sofa-recline-high` in 52,2,256,144 with black at both sides. Timeline: done, by a split |
| 116 | 3 | 148.80 | 149.36 | wipe out | Corner wipe: a rectangle growing from the panel's top right corner uncovers panel 1 (down to y = 610) and the black gutter below. Left edge about 26 px per frame, at the panel's left edge by about 149.14; bottom edge about 14.5 px per frame: y 504 at 148.80, 548 at 148.92, 634 at 149.16, 676 at 149.28, 706 (gone) at 149.36. The picture keeps moving at full brightness. The vocalist file and group 8 call it a fade from about 149.12 to 149.40; the jordan file says it is not a fade. Timeline: removed at 149.36 by a split |
| 130 | 1, 2 | ~170.62 | 170.92 | fade out | Both panels to black together. `graphics.md` (measured): full until 170.64, 0.85 at 170.68, 0.73 at 170.76, 0.60 at 170.84, 0.42 at 170.88, black at 170.92. The keys and vocalist files: near linear from 170.62; group 8: about 0.35 at 170.88. Timeline: `fadeOut(1.0)`, from 169.92 (disagrees) |
| 131 | 1 | 170.92 | 171.56 | logo entrance | Scale 0.58 to a peak of 1.037 at 171.32, 1.0 at 171.56; opacity 0.07 to 1 at 171.12; radial motion blur until 171.16. Keyframes: `graphics.md`, "Shot 131" |
| 131 | 1 | 171.72 | 172.16 | logo growth | Slow, 0.997 to 1.016 |
| 131 | 1 | 172.16 | 172.72 | logo exit | Shrinks to 0.391 and travels to centre 231.5,200.5, turned 7.9 degrees counter-clockwise; opacity dips to about 0.2 at 172.52; motion blur 172.28 to 172.68; yaw of about 30 to 40 degrees at 172.40 to 172.52. Keyframes: `graphics.md`, "Shot 131" |
| 131, 132 | 1 | 172.24 | 173.36 | fade in | End card foam background: 0 at 172.24, 0.30 at 172.44, 0.53 at 172.72, 0.70 at 172.84, 0.84 at 173.00, 0.96 at 173.20, 1 at 173.36. Starts inside shot 131 |
| 131, 132 | 1 | 172.52 | 173.32 | draw on | Divider, from the left: right end x 54 at 172.52, 379 at 172.76, 860 at 173.00, 1258 at 173.32, with a 60 px soft end. All keyframes: `graphics.md`, "Entrance animations" |
| 131, 132 | 1 | 172.60 | 175.20 | glow | Behind the logo, centre 200,170, radius about 200: peaks at 172.76, settles by 173.00, holds to 174.60, linear to 0 at 175.20 |
| 131, 132 | 1 | 172.60 | 173.26 | fade in | Web address, in place |
| 131, 132 | 1 | 172.74 | 173.22 | fade in | `Subscribe` button, in place |
| 132 | 1, 2 | 172.76 | 172.76 | hard cut in | `SampleWiz`, `Jordan Rudess`, the call to action and the inset, at full opacity. Timeline: done for the inset |
| 132 | 1 | 172.92 | 173.56 | fade in | `Visit our channel` button, in place |
| 132 | 1 | 174.62 | 174.84 | grow | Triangle 1, from the midpoint of its top edge |
| 132 | 1 | 174.74 | 174.94 | grow | Triangle 2, the same |
| 132 | 2 | ~175.00 | ~178.00 | exposure drop | Screen greenish at 175 to 177, dark and low in saturation from about 178 |
| 132 | 2 | 191.20 | ~191.60 | colour change | The app turns from blue to magenta. Ends at 191.4 (jordan file) or 191.6 (`graphics.md`) |
| 132 | 1, 2 | 196.76 | 196.76 | end | No fade out |

## Camera moves inside a panel

The take's camera makes these. For the uses marked *, the performer's table gave a mid-shot zoom and pan; the timeline shows them at zoom 1, pan 0, so that the camera can follow the keyframes without the move being applied twice.

| shot | panel | start | end | take | move |
|---|---|---|---|---|---|
| 74 | 1 | 94.00 | 97.16 | jordan/over-right-shoulder-synth | Drifts a little near the end: the badge from 61% to 59% across and about 5% down |
| 9 | 1 | 16.40 | 16.76 | pedal/red-topdown-shoe | Small shake or reframing; the pedal drops about 4% of the frame height |
| 107 to 110* | 1 in 107, else 2 | 136.04 | 140.12 | jordan/ipad-lap-side-pushin | One continuous handheld move: pan right in the first 0.3 s of 108, then a push-in. Keyframes: `takes_jordan.md`. Table values: 108 zoom 1 pan 0.16,0; 109 zoom 1.03 pan 0.145,0.02; 110 zoom 1.12 pan 0.1,0.03 |
| 111 to 116* | 1, 2, 1, 1, 2, 3 | 140.12 | 149.36 | jordan/ipad-closeup-handheld | One continuous handheld clip, picture scale 1.0 to 5.13. Keyframes: `takes_jordan.md`. Table values: 111 zoom 1.57 pan -0.001,-0.227; 112 zoom 2.69 pan 0.019,-0.226; 113 zoom 3.3 pan 0.047,-0.193; 114 zoom 3.68 pan 0.048,-0.188; 115 zoom 3.15 pan 0.043,-0.189; 116 zoom 3.23 pan 0.062,-0.219. No cut at 145.04: the double images are frame-rate conversion |
| 117 to 119* | 2 | 149.60 | 153.60 | jordan/over-left-shoulder-low | One continuous handheld push-in: zoom 1.0 at 149.60, 1.1 by 151.50, tilts up until about 152.60, 1.25 by 153.20. Table values: 118 zoom 1.1 pan -0.013,0.04; 119 zoom 1.25 pan -0.03,0.07 |
| 120 | 1 | 153.60 | 156.10 | jordan/keys-high-side | Starts at pan +0.13,-0.12; swings left and slightly down from 154.10 to 154.80, then steady. The native frame is the settled one |
| 123 | 3 | 160.20 | 160.96 | guitarist/standing-front-handheld | Pans left and moves in by about 10%. The native frame is the end of the shot; the start is at pan +0.11,+0.05 |
| 127, 129 | 2, 1 | 165.04 | 169.80 | guitarist/standing-front-handheld | Slight handheld drift |
| 129 | 2 | 168.40 | 169.80 | vocalist/face-from-right-window | Small shakes |
| 132* | 2 | 172.76 | 196.76 | jordan/over-left-shoulder-high | Zoom 1.0 at 172.80, pushes in and moves left to scale 1.2, pan -0.17,0 at about 177, then drifts by a few percent. No cut. Table value: zoom 1.2 pan -0.17,0 |

## Covered regions

The timeline draws the covered panel first. All insets are opaque except 8.

| shot | covered panel | by panel | start | end | region |
|---|---|---|---|---|---|
| 8 | 1 | 2 | 15.60 | 16.40 | 828,370,436,343 (blended) |
| 43 | 2 | 1 | 52.52 | 53.80 | 939,17,326,269 |
| 58 | 2 | 1 | 73.24 | 73.96 | 0,0,280,449 |
| 61 | 1 | 2 | 76.32 | 79.00 | from x = 593, y = 331 to the corner of panel 1 |
| 66 | 1 | 2 | 84.44 | 85.48 | 572,322,240,396 |
| 86 | 2 | 1 | 106.48 | 107.72 | 180,7,257,333 |
| 93 | 1, 2, 4, 5 | 3 | 118.40 | 119.12 | 444,135,419,445 (a 65 px strip of panel 5) |
| 116 | 1 | 3 | 148.04 | 149.36 | 164,490,385,217, down to the bottom of panel 1 at y = 610 |
| 132 | 1 | 2 | 172.76 | 196.76 | 640,366,598,337 |

## Footage that runs on across shot changes

The take must not restart at these cuts. Those whose framing does not change also keep their continuity key.

- drummer: 004 to 005, 022 to 023, 052 to 053 (at 0.48 scale), 071 to 072 (panel to full canvas), 099 to 100, 102 to 107, 106 to 107 (panel 4), 121 to 122, 125 to 126
- keys: 016 to 018, 021 to 023, 029 to 031, 037 to 038, 092 to 093, 121 to 122. 039 panel 1 is the camera of 038 panel 2 at another moment
- bassist: 015 to 018, 030 to 031, 092 to 093, 097 to 100, 103 to 106
- jordan: 107 to 110, 111 to 116, 117 to 119
