# Bassist: unified camera setups

32 bass panel uses, 16 raw take names, 11 unified setups. Panel windows are in `panel_takes_bassist.csv`.

How sure the merges are: "fitted" means that the crop was located inside the reference frame by image correlation at several times, and that independent frame pairs agreed on the same scale and position. "By eye" means a side-by-side comparison only. Distances, heights and fields of view are estimates by eye.

Conventions
- Pan is the offset of the window's centre from the native frame's centre, in fractions of the native width and height (+x right, +y down), before the quarter turns.
- quarterTurns = 1 turns the native picture 90 degrees clockwise.
- "Camera on its side": the native 16:9 frame shows the performer turned 90 degrees counter-clockwise (his head at the left). quarterTurns 1 shows him upright. This is certain for `seated-by-amp` (both orientations are used in the film) and assumed for `standing-sunglasses` and `on-piano-stool`, whose upright panels have a tall 9:16 or near 9:16 shape.
- Left and right are image left and right unless "his" is written. He plays right-handed: from the front, the body and plucking hand are at image left and the neck points to image right.

Common outfit in every setup: black crew-neck T-shirt with a large front print: a dark green dotted-halftone rectangle, a grey-white ink sketch of a woman's face with black hair strokes, and a pale speech bubble at his right chest with chunky yellow-green comic lettering. Black trousers, satin or lightly coated. Very short dark hair, faded sides, light stubble. Only the accessories change.

## bassist/low-from-bridge
- merged raw names: group_1 `bassist/lounge/bass-from-body-end`
- outfit: common; trousers black | sunglasses: not visible (face is cut at the chin) | posture: seated, bass on the thigh, facing image right
- room evidence: raw room `lounge`. Left to right: pale blue-grey pyramid foam at the top left, white-cream wall, black tufted leather seat at the lower left behind the bass body, then the open black upright piano with brown items on its lid, a gold hinge strip and white keys, filling the right half behind the neck
- native camera: at his right front, just beyond the bass's tail, at about bridge height or slightly below, looking along the strings to the headstock and slightly up; about 0.6 m from the bridge; roll 0; wide feel, about 45 degrees vertical. The frame shows his chin at the top (65% across), right forearm across the upper left, the whole bass from the tail to the headstock (bridge 27% across, 85% down; headstock 93% across, 20% down), and a thigh at the lower right
- camera motion: static
- performance: steady two-finger plucking over the neck-side pickup; left hand in low positions near the nut, opening and closing with small shifts; body still
- lighting and grade: soft white room light from the left and above, darker towards the piano; medium contrast
- best reference: shot 011 frame b, rect 9,143,695,455, 18.5 s
- uses: 011.1, 015.1, 016.2, 017.2, 018.3 (015 to 018 are one continuous crop, fitted: scale 0.725, three frame pairs agree)

## bassist/pickups-ecu-piano
- merged raw names: group_2 `bassist/piano-room/bridge-along-strings`; group_3 `bassist/piano-room/pickups-from-bridge`
- outfit: a scrap of the yellow-green lettering at the top; glossy black trousers | sunglasses: not visible | posture: seated, thigh horizontal at the lower right
- room evidence: raw room `piano-room`. Behind: black upright piano seen square on, from 53 to 95% across, with cable and papers and a black panel (monitor or music stand) on the lid, a small edge of the green basket at the lid's left end, gold strip, white keys at 63% down, key lock; white wall above; at the right edge a dark seat back or chair and a bit of blue cloth
- native camera: just behind the bridge and a few cm above the body, looking up the strings to the piano; 0.15 to 0.2 m from the pickups; roll 0 (piano level); wide lens with strong near-far size difference, about 50 degrees vertical. The full frame shows the bridge at the lower left (0 to 15% across, 48 to 100% down), two pickups at 10 to 35% across, the plucking hand at 43% across, 40% down, the fretting hand small at 55% across, 40% down, and the thigh from 40 to 95% across at the bottom
- camera motion: static relative to the bass and room
- performance: energetic two-finger plucking, blurred fingers, wrist arched high; the fretting hand slides far up the neck; the fretboard end shows when the hand lifts (030)
- lighting and grade: bright white from the upper right and above, a blown highlight on the bass's upper bout; glossy black piano; high contrast
- best reference: shot 026 frame b, rect 0,0,1280,720, 36.3 s
- uses: 026.1, 030.3, 031.3, 038.3 (90 ccw). Fitted: 030 and 038 both land at the left edge and full height of 026

## bassist/overhead
- merged raw names: group_3 `bassist/lounge/overhead-fretboard`
- outfit: common; wide black strap, white-edged, red dashed stitching | sunglasses: no | posture: seated on the dark red cushion of the piano stool, facing the bottom of the frame
- room evidence: raw room `lounge`. From above: black tufted leather sofa along the top edge directly behind him, light orange-brown wood floor, white bright patch (sheet or mat) under the neck, blue-black pedal and a red-black pedal at the lower right, looping black cables, a black power adapter; at the far right edge the black upright piano with a sliver of its white keys. So the sofa is behind him and the piano at his left
- native camera: almost straight above and slightly in front of him, looking down; about 1 m above the neck (about 2 m above the floor); roll 0 with the neck near horizontal, rising about 3 degrees to the right; about 50 degrees vertical. Crown of the head 38% across, 33% down; neck at 62% down from 20 to 100% across, with the nut at the right edge
- camera motion: static
- performance: plucks at the left, fretting hand near the nut, then quick shifts towards the body; head bobs
- lighting and grade: bright white from above, glare on the white patch; crisp, medium-high contrast
- best reference: shot 045 frame b, rect 0,0,1280,720, 55.4 s
- uses: 045.1, 046.2 (90 cw). Fitted: 046 is the complete 045 frame

## bassist/standing-sunglasses
- merged raw names: group_3 `bassist/piano-room/ms-front-sunglasses`
- outfit: common, plus dark wraparound sunglasses, a brown-black cable coiled round the head and looped round the neck, and a light grey strap with a punched pattern. The raw file mentions a dark cap; I see only hair under the coils | sunglasses: yes | posture: standing, body to the front, face turned down and to image right
- room evidence: raw room `piano-room`. Behind, left to right: white wall or curtain, blown-out window with a pale curtain and a yellowish patch at its frame, black monitor at the right edge; on the piano lid a green wicker basket and a yellow plush toy; below, the black upright piano with gold strip and white keys at the lower right
- native camera: in front of him at chest height, about 1.5 m away, level or slightly down; the upright picture is canted, the piano slopes about 10 degrees down to the right; normal lens. Shown upright the picture is a 9:16 portrait frame, about 55 degrees tall and 33 wide. In the native 16:9 frame the camera is on its side (roll 90 degrees plus the 10-degree cant)
- camera motion: static
- performance: cool and restrained, small nods and sway; fretting hand shifts at 82% across, 62% down; plucking hand outside the left edge
- lighting and grade: strong white backlight from the window, soft frontal fill; high contrast
- best reference: shot 053 frame b, rect 8,3,399,708, 68.0 s
- uses: 053.3

## bassist/seated-front
- merged raw names: group_4 `bassist/lounge/seated-bass-front`
- outfit: common; no strap clearly visible | sunglasses: no | posture: seated on or in front of the tufted sofa, bass on the thigh, facing the camera, face turned to image right
- room evidence: raw room `lounge`. Left to right: silver-grey pyramid foam across the upper left and centre (0 to 70% across, 0 to 35% down), white wall and pale corrugated curtain or door, a framed illustrated poster at the top right, then the black upright piano seen from its end at the right edge with brown items on the lid; its polished panel mirrors the foam. Black tufted sofa behind his arm at the bottom centre
- native camera: in front, slightly to his right, chest height, about 1.1 m away; roll 0; normal to wide, about 42 degrees vertical. Head cut by the top edge at 43% across; torso centre 38% across; neck from the lower left to 95% across, 18% down, about 22 degrees; plucking hand 9% across, 65% down; whole headstock in frame
- camera motion: static
- performance: relaxed fingerstyle; the fretting hand moves between positions; he nods and bows to the neck mid-shot, smiling
- lighting and grade: bright soft white, wall blown out; medium contrast
- best reference: shot 061 frame b, rect 6,6,960,538, 77.2 s (lower right corner is covered by the singer)
- uses: 061.1

## bassist/from-headstock
- merged raw names: group_4 `bassist/lounge/fretboard-from-headstock`; group_5 `bassist/lounge/fretboard-close-front`
- outfit: common; wide black leather strap with red stitching and white edge | sunglasses: yes (068; the face is outside the crop in 075) | posture: seated on the dark red stool cushion, leaning back slightly
- room evidence: raw room `lounge`, but the background fits the `bass-corner`: left, a pale birch door with the corner of a dark poster at the edge; a narrow bright gap with a cream wall and yellow stains; right, plain white wall; the dark red cushion at the lower right
- native camera: at his left front by the headstock, about 0.3 m from the nut, at chest height, looking down the neck to the body; wide lens, about 55 degrees vertical; canted, the door edge leans about 27 degrees to the left at its top. Nut at 85% across, 4% down; neck runs to 32% across, 85% down; fretting hand is the largest object at 68% across, 52% down; mouth and sunglasses at the top left
- camera motion: static
- performance: the fretting hand stretches and slides over the first frets, faster and more blurred in 075; steady plucking; small sway
- lighting and grade: bright soft white, right wall blown out; low to medium contrast
- best reference: shot 068 frame b, rect 0,0,1280,720, 87.5 s
- uses: 068.1, 075.3 (crop at zoom 1.35; fitted, and by eye the strap button, horn, shirt folds and arm match)

## bassist/profile-sofa
- merged raw names: group_5 `bassist/lounge/side-profile-sofa`
- outfit: common; black strap | sunglasses: no | posture: seated, bent over the bass, in profile facing image right
- room evidence: raw room `lounge`. Light grey pyramid foam along the top quarter, blown-out white wall, a black tufted seat with metal frame behind the neck at the right; a small patch of grey amp grille cloth beside the seat at the bottom centre; white cable or curtain at the right edge
- native camera: at his right side, slightly in front, head height or a little lower, about 0.8 m away; roll 0; normal lens, about 40 degrees vertical. The panel shows the full height; the native frame continues about 38% more on the two sides together (more back at the left, more seat and white wall at the right)
- camera motion: static
- performance: steady driving plucking at 18% across, 88% down; eyes on the fretting hand at 84% across, 60% down
- lighting and grade: bright soft white, background nearly overexposed; face in soft shade
- best reference: shot 081 frame b, rect 256,7,373,361, 104.1 s
- uses: 081.1

## bassist/seated-by-amp
- merged raw names: group_6 `bassist/bass-corner/floor-seated-canted`; group_8 `bassist/piano-room/neck-hands-cu`
- outfit: common; wide black strap, red stitching, white edge; one white-edged shoe | sunglasses: no | posture: seated low (floor or a low seat, not visible), one leg bent across, torso to the camera
- room evidence: raw rooms `bass-corner` and `piano-room`. With the picture upright (native turned 90 cw): top left, cream wall with yellow stains; behind him a grey-blue fabric panel and black hanging straps that end in black camera bags beside the plucking hand; below his thigh a black combo amp with silver-grey grille and a row of white-topped knobs; lower right, a pale wood cabinet; orange-brown wood floor. The straps, bags, panel and stained wall match `standing-walk`
- native camera: in front and to his fretting side, above head height, looking down about 35 degrees, about 1.2 m away; normal to wide lens, about 45 degrees across the short side of the frame. On its side: in the native 16:9 frame his head is at the left edge (5% across, 25% down), the neck rises to the top edge at 45% across, and the amp fills the right 35%. World up points to image left and about 20 degrees up from horizontal, so the roll is about 90 degrees less a 20-degree cant. (Group 6 called this a cant of 35 ccw.)
- camera motion: static
- performance: relaxed; steady finger-plucks, fretting hand high on the neck then shifting; nods and smiles, the head leaves the frame at the left at times
- lighting and grade: bright soft white from above, low contrast; flat and cool in 125 and 129
- best reference: shot 088 frame b, rect 671,2,607,342, 111.3 s (full native frame)
- uses: 088.1, 092.4, 093.5, 125.3 (90 cw), 129.3 (unturned). Fitted: 129 and 125 both land at 21 to 51% across and full height of 088. So the raw note that 129 is a "90 ccw" picture is true only relative to 125; relative to the native frame it is 125 that is turned

## bassist/standing-walk
- merged raw names: group_6 `bassist/bass-corner/standing-front`; group_7 `bassist/piano-room/standing-ms-right-side`
- outfit: common; plain dark grey-brown strap | sunglasses: no | posture: standing, three-quarter view, facing and walking to image right
- room evidence: raw rooms `bass-corner` and `piano-room`. Left to right: pale birch door with a tall dark music-lesson poster (black and white with blue and red lines), door edge with hinges at 27% across, upper and lower grey-blue fabric panels on a cream wall with yellow stains between them, a birch wall shelf at 50 to 92% across with a black rack unit and a small blue-screened device on it, brass hooks below it with black straps and two camera bags (one blue-fronted), and a light switch at 95% across, 28% down
- native camera: in front at chest height, about 1.6 m from him and 2.2 m from the wall; roll 0; normal lens, about 40 degrees vertical. The panel shows the full height, head to hip, and about 52% of the 16:9 width
- camera motion: static; the wall does not move from 097 to 100
- performance: one continuous walk to image right while plucking steadily: head at 20% across (128.2 s), 25 to 50% (128.8 to 129.8), 50 to 78% (129.8 to 131.12), then he turns to profile and leaves at the right by 131.8 s
- lighting and grade: warm white, even, from above; low contrast
- best reference: shot 098 frame b, rect 11,5,424,459, 129.3 s (097 for the shelf and headstock, 100 for the door and poster)
- uses: 097.1, 098.1, 099.1, 100.1 (the poster, hinges and shelf are at the same pixels in all four)

## bassist/plucking-ecu
- merged raw names: group_7 `bassist/piano-room/strings-pickups-ecu`
- outfit: only a scrap of grey-white printed cloth at the top | sunglasses: not visible | posture: not visible
- room evidence: none (the room in the raw name is assumed)
- native camera: close in front of the bass body, slightly above, about 0.3 m; normal lens, about 35 degrees vertical; strings drop to the right about 15 degrees. Thumb tip 40% across, 48% down; fretboard end at 52% across; two knobs at 10% across, 90% down; a lit pale edge of the neck above the board at the right
- camera motion: static
- performance: very fast two-finger plucking, fingers blurred, thumb anchored
- lighting and grade: soft warm light from the upper right, small hot spot at the neck joint; dark red-brown, medium contrast
- best reference: shot 104 frame b, rect 571,9,280,335, 133.5 s
- uses: 103.1, 104.1, 105.2, 106.2 (until 134.84 s)

## bassist/on-piano-stool
- merged raw names: group_7 `bassist/piano-room/seated-high-front-left`; group_8 `bassist/piano-room/seated-ms-canted`
- outfit: common; wide black strap, red stitching, white edge | sunglasses: no | posture: seated on an adjustable black piano stool with a dark red cushion and a side knob, torso to the camera, looking down at the neck
- room evidence: raw room `piano-room`. Upright, left to right: birch door or cabinet at the upper left, pale blue panel and white wall, black straps hanging behind his head at the upper right, white skirting or board edge running diagonally at the lower right, orange-brown wood floor. The door, panel and straps match `standing-walk`; no piano is visible
- native camera: in front and to his fretting side, above head height, looking down about 35 degrees, about 1.2 m away; slightly wide lens. Upright picture: head 50% across, 17% down; plucking hand at the left edge, 35% down; neck falls about 35 degrees to the right edge at 80% down; cushion 50% across, 82% down; vertical edges lean about 15 to 20 degrees to the right at the top. Portrait frame about 60 degrees tall and 37 wide. In the native 16:9 frame the camera is on its side (assumed); the panel shows about 94% of its long side
- camera motion: static
- performance: concentrated frown; fast runs, fretting hand jumping between low and middle positions; calmer in 120
- lighting and grade: bright white from above, wall clipped, soft shadows
- best reference: shot 110 frame b, rect 13,5,425,711, 139.6 s
- uses: 110.1, 115.3, 120.2 (fitted at scale 1.00, zero offset)

## The bass
- Body: solid, slim double-cutaway 5-string, figured walnut-like natural wood, satin to semi-gloss; honey-brown in bright shots (026), red-brown in dim ones (103). Long curved upper horn that ends in a rounded tip with a black strap button; short lower horn; bevelled, contoured edges.
- Pickups: two black rectangular bars side by side, each about 2.5 times as long as wide, close to the bridge. A third narrow black block sits at the end of the fretboard (030, 038, 103): a finger ramp or neck-end piece.
- Bridge: heavy black plate with five separate saddles and large round cut-outs; bright round-wound steel strings with brassy ball ends.
- Knobs: about five small black knobs on the lower body behind the pickups (125 and 088), shown as two in 103.
- Neck: pale yellowish wood seen from the side (045); dark fretboard, silver frets, no face inlays, light dots on the upper side edge; white nut.
- Headstock: small, pale wood, with a small emblem (omit). Tuners 3 on the upper side and 2 on the lower, black buttons with red or magenta metal parts (011, 061).
- Straps: (a) wide black leather, red dashed stitches along both edges, white backing that shows as an edge: `overhead`, `from-headstock`, `seated-by-amp`, `on-piano-stool`; (b) light grey, punched pattern: `standing-sunglasses`; (c) plain dark grey-brown: `standing-walk`. None clearly visible in the other setups.
- Cable: thin black cables on the floor in `overhead`; the cable worn in `standing-sunglasses` is brown-black.
- Amp: `seated-by-amp` only (and a scrap of grille in `profile-sofa`): black-covered combo, silver-grey woven grille, black control strip along the top front edge with a row of silver-topped knobs and white script, metal corner pieces, a metal side bracket. Width about twice its depth.

## Unresolved
- `standing-sunglasses` and `on-piano-stool`: the native frame could be a normal landscape frame cropped to a tall window, not a camera on its side. Nothing outside the panels is ever shown, so building only the portrait area is safe.
- `low-from-bridge` 011, `profile-sofa`, `standing-walk`, `plucking-ecu`: horizontal pan inside the native frame is unknown and set to 0. It has no visible effect if the camera is fitted to the panel itself. The 015 to 018 pan is relative to 011 at pan 0.
- `plucking-ecu` against `seated-by-amp`: strings, knobs and thumb look alike, but fret spacing and the view of the neck edge differ and the image fit failed (correlation below 0.31). Kept separate.
- `seated-by-amp` and `on-piano-stool`: almost the same camera position, strap and posture, probably filmed minutes apart in the same corner, but the seat, the amp and the background differ. Kept separate; one room corner can serve both.
- `seated-front` and `low-from-bridge` probably share the seat and room side, but the cameras differ.
- Room: the evidence points to one room with two sides. Side A (foam, tufted sofa, upright piano, window): `low-from-bridge`, `pickups-ecu-piano`, `overhead`, `standing-sunglasses`, `seated-front`, `profile-sofa`. Side B (birch door with poster, grey-blue panels, stained cream wall, shelf with hooks and bags, light switch): `standing-walk`, `seated-by-amp`, `on-piano-stool`, `from-headstock`. Links between the sides: the red-cushioned stool (`overhead` and `on-piano-stool`, `from-headstock`), the wood floor, and the grille cloth beside the sofa in `profile-sofa`.

## Timeline effects
- 106.2 is a hidden cut: bass until 134.84 s, then the vocalist in a slightly different rectangle (576,5,268,342).
- 061.1 lies underneath panel 2 (the singer), which covers it from x=593, y=331.
- 093.5: panel 3 covers a 65 px strip at its top.
- 097 to 100 is one continuous take across four shots; the walk must not restart at the cuts. 103 to 106, 015 to 018, 030 to 031 and 092 to 093 are continuous too.
- Quarter turns relative to the native frame: 038 (3), 046 (1), 125 (1), and 053, 110, 115, 120 (1, by the assumed native orientation). No bass panel is mirrored. No panel moves, zooms or fades within its shot.
