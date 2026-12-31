# Build bible: rooms, performers, instruments, look

Merged from `group_1.md` ... `group_8.md` plus a check of about 140 panel crops (sheets in `.tools/crops/bible/`). Shot references are `shot.panel`.

- **Tags:** [S] seen in the footage. [G] guess, or a typical size for that kind of object. **Every size in metres is an estimate** scaled from known objects; the *order and side* of objects is what the footage supports.
- **Axes:** X right, Y up, Z away from you (left-handed). `control-room` and `live-room` share one coordinate system because they share a wall. Metres. "Facing +X" means looking towards +X.
- **Mirrored panels:** some panels are flipped in the edit. Build unflipped; flip in the panel. Real orientation is given by shirt print and guitar handedness (all players are right-handed).

---

# 1. Rooms

Three physical rooms, plus graphics.

| id | what it is | confidence |
|---|---|---|
| `control-room` | bright studio control room / lounge: sofa, piano, desk, shelf corner | high |
| `live-room` | dark foam-lined recording room next door; used for drums, vocals and the sunburst guitar | high |
| `jordan-studio` | separate dark keyboard studio | high |
| `graphic` | black canvas, logo, end card | not a set |

## 1.0 Raw room id mapping

| raw id | room | zone(s) | confidence and evidence |
|---|---|---|---|
| `lounge` | `control-room` | `sofa`, `keys-stand`, `cupboard`, `entrance` | high. 011.1 shows sofa and piano together; 011.2 shows sofa, foam and piano |
| `piano-room` | `control-room` | `piano`, `keys-stand`, `shelf` | high. Same toy and green basket on the piano (037.2, 053.3) and by the sofa (043.2, 064.2) |
| `bass-corner` | `control-room` | `shelf` | high. Hanging black straps and blue-grey panel also behind the piano-bench shots (110.1, 120.2); shelf beside the entrance door in 083.1 |
| `control-desk` | `control-room` | `desk` | high. Desk corner with white keyboard at the right of the piano view (039.1); monitor right of the piano (053.3) |
| `drum-booth` | `live-room` | `drums`, `guitar-ne` | high. Socket strip, smooth grey panel and foam behind both drummer (010.1) and guitarist (004.2, 076.2); the same combo amp under the cymbal (024.1) |
| `vocal-booth` | `live-room` | `vocal-window`, `vocal-door`, `vocal-banner`, `vocal-foam`, `guitar-window` | high for one room with the drums (medium-high for the few shots with no background). Links: cable coil and 4x4 jack box beside the window in both guitar (055.3) and vocal (120.4) shots; perforated music stand in 024.1 and 094.2; grey panel between foam walls in 010.1 and 108.1 |
| `pedal-floor` | `control-room` | `pedals` | high for the blue pedal (it lies by the sofa in 045.1, beside a red one); medium for the red pedal (009.1, 077.3) |
| `other: desk` | `control-room` | `desk` | medium. iPad on pale wood beside a white slim keyboard (001.1), as on this desk |
| `jordan-studio` | `jordan-studio` | see 1.3 | high, except 023.3, 028.1, 031.2, 053.2 (hands on iPad): see Open questions |
| `black canvas`, `graphic card` | `graphic` | none | not a set |

**How the two studio rooms connect** (high): from inside the foam room the window shows a cream wall, light grey pyramid foam, the back of a monitor, an orange toy and a second, white-framed window (116.1, 117.1, 130.2). These are the control room's sofa wall, desk, toy and outside window. From the control room the same window and an open birch door look into dark foam (079.1, 090.1).

---

## 1.1 `control-room`

**Size:** 3.6 (X) x 4.6 (Z) x 2.5 (Y) [G]. **Origin:** floor corner between the entrance wall and the sofa wall. Stand there with your back to the entrance wall: sofa wall on the left, piano wall ahead, window wall to the live room on the right.

```
 z=4.6  +--poster--PIANO-----[outside window]--rack--+
        | pillar   (keys face -Z)              desk  |=== window to live-room
        | bin                                  desk  |===
        | SOFA         keys-stand              desk  |===
        | SOFA         (faces +X)                    | speaker
        | SOFA                                       |/ door (birch)
        | counter                                    |  panels
        | cupboards    pedals / open floor           |  SHELF + straps
 z=0    +-cooler--------------------[entrance door]--+
       x=0                                          x=3.6
```

### Walls and openings

| item | position | size | notes |
|---|---|---|---|
| sofa wall | x=0, z 0 to 4.6 | | cream; foam above the sofa [S] |
| piano wall | z=4.6, x 0 to 3.6 | | white/cream [S] |
| window wall | x=3.6, z 0 to 4.6 | 0.15 thick [G] | shared with `live-room` [S] |
| entrance wall | z=0, x 0 to 3.6 | | cream; hardly seen [S] |
| outside window | piano wall, x 1.95 to 2.8, y 1.25 to 2.2 | 0.85 x 0.95 | white frame, frosted or curtained, often blown out [S] (037.2, 053.3). Grey-blue flat panel fills the wall below it [S] |
| live-room window | x=3.6, z 2.85 to 4.2, y 1.0 to 1.95 | 1.35 x 0.95 | white frame, dark glass [S] |
| live-room door | x=3.6, z 1.6 to 2.45 | 0.85 x 2.0 | birch veneer leaf, hinge at z=1.6, opens **into the control room**, chrome bow handles [S] (090.1) |
| music-lesson poster | room side of that door leaf, centre y 1.45 | 0.4 x 0.75 | black, white, blue and red lettering, round logo [S] (097 to 100) |
| entrance door | z=0, x 2.6 to 3.45 | 0.85 x 2.0 | pale blue-grey leaf, white frame, grey bar low on the leaf [S] (083.1). Exact wall [G] |

The poster door is taken to be the live-room door: its hinge is on the right and the shelf is right of it, which fits 090.1 (medium-high).

### Furniture and fixed props

| item | centre (x, z) | size w x d x h | facing | tag |
|---|---|---|---|---|
| sofa, black tufted | 0.45, 2.55 | 2.0 x 0.85 x 0.8, seat 0.42 | +X | S |
| light foam above sofa | on x=0, z 1.55 to 3.6, y 1.25 to 2.15 | 2.05 x 0.9 | +X | S |
| foam continuation | on x=0, z 1.15 to 1.55 | cut at the cupboard edge | +X | S (123.3) |
| tall birch cupboards | 0.25, 0.85 | 0.7 x 0.5 x 2.1 | +X | S |
| low birch counter with drawers | 0.25, 1.35 | 0.35 x 0.5 x 0.75 | +X | S (115.1, 129.1); toy sits on it in 115.1 and 123.3 |
| water cooler | 0.2, 0.25 | 0.32 x 0.33 x 1.3 with bottle | +X | S (078.1) |
| white crate with cables and green basket | 0.3, 3.8 | 0.4 x 0.3 x 0.35, on a low base | | S (059, 064) |
| blue-grey pillar / panel | 0.1, 4.0 | 0.25 x 0.2 x 2.5 | | S |
| upright piano | 1.1, 4.3 | 1.5 x 0.6 x 1.25 | keys to -Z | S |
| framed sepia poster | on z=4.6, x 0.2 to 0.7, y 1.4 to 2.1 | 0.5 x 0.7, gold-wood frame | -Z | S (061, 088.3) |
| audio rack under a black shelf | 2.35, 4.3 | 0.9 x 0.5 x 0.75 | -Z | S (037.2, 039.1) |
| desk, pale birch | 3.25, 3.45 | 1.6 (along Z) x 0.7 x 0.74, pull-out keyboard shelf | user faces +X | S |
| monitor, black 22 inch | 3.35, 3.3 | 0.52 x 0.2 x 0.42 | -X | S |
| second monitor | 3.35, 3.9 | same | -X | foot only seen (090) |
| near-field speaker, black | 3.45, 2.7, on the desk end or a stand, y 1.0 | 0.2 x 0.25 x 0.35 | -X | S (090) |
| black office chair, padded arms | 0.9 to 2.6, 3.2 (moves) | 0.6 x 0.6 x 1.0 | varies | S |
| piano bench, burgundy pad | moves | 0.55 x 0.33 x 0.5 | | S |
| flat blue-grey fabric panels | on x=3.6, z 0.95 to 1.5, y 0.3 to 0.95 and 1.35 to 1.95; another below the shelf, z 0.25 to 0.9, y 0.3 to 1.05 | about 0.55 x 0.6 each, 0.04 deep | -X | S |
| birch wall shelf on brackets | on x=3.6, z 0.4 to 0.95, y 1.55 | 0.55 x 0.28 | -X | S |
| on the shelf | | black 19-inch box 0.43 wide, small tilted screen (blue picture) | | S |
| brass hook rail | under the shelf, y 1.25 | 6 or 7 hooks | | S |
| hanging from it | | black straps, two camera bags (one blue-fronted) at y 0.35 to 0.6 | | S |
| light switch | on x=3.6, z 0.3, y 1.45 | 0.08 square, cream | | S |
| white wall socket | on x=0, z 3.65, y 0.95 | 0.12 wide | | S (064) |

Loose dressing: silver flight case (0.45 x 0.35 x 0.2, black corners, three-ring emblem; on the sofa in 097 to 099, on the piano in 088.3); silver laptop and checked cloth on the sofa (029); white drum head with blue tape on the sofa (043, 059); blue software box with a glowing planet and a white leaflet on the sofa's piano end (123, 127, 130); brown bag and handheld mic (011, 016); phone or media player (043, 101).

**Orange toy:** orange head, black hair, round red nose, red-blue-white-yellow striped top, 0.35 tall. Moves: piano lid (037), sofa (043), counter (115.1, 123.3).

### Surfaces
- Walls: matt cream-white, slightly yellowed, with stained and filled patches in the shelf corner [S].
- Light foam: **sharp-edged square pyramids**, silver-grey to blue-grey, about 5 cm pitch, 4 cm deep, sheets about 0.5 m [G]. This differs from the live-room foam.
- Floor: orange-brown laminate, 0.19 m planks [G], semi-gloss.
- Ceiling: plain white [S] (121.4).
- Birch: pale yellow veneer, visible vertical grain, chrome bow handles.

### Light
Bright, flat, cool-white overhead [S as effect; fixtures not seen]. Use 2 ceiling panels 1.2 x 0.3 near (1.2, 2.3) and (2.5, 2.3) [G]. The outside window clips to white (053.3, 088.3). Low contrast; whites often clip. The shelf corner reads slightly warmer.

### Zones

| zone | position (x, z) | who and posture | raw takes filmed there |
|---|---|---|---|
| `sofa` | 0.5, 1.9 to 3.1 | guitarist seated, facing +X, head bowed; reclining in 115.1 (after 147.40 s), head towards +Z, counter on his right. Duo in 118.3: guitarist at the cupboard end, second man at the piano end | guitarist: fretboard-from-headstock (012, 013, 019), overhead-three-quarter, guitar-body-front, fretboard-front-from-neck-side, seated-high-front, body-hands-high-front, fretboard-front-high, seated-ms-front (113.3), fretboard-front-level, sofa-recline-high-front, strat-body-hand-front (105.1); duo-one-guitar-front |
| `sofa-front` | 1.1, 2.4 | guitarist standing, side-on to the sofa, facing +Z or +X | guitarist: full-body-right-side (059, 060, 064), ms-standing-front (123.3), torso-guitar-cu, hands-guitar-cu |
| `sofa-front` | 1.1, 3.1 | bassist seated on a chair or bench with a dark red pad, facing +X, piano behind his left hand | bassist: bass-from-body-end, seated-bass-front (061), overhead-fretboard (045, 046), side-profile-sofa (081.1), fretboard-from-headstock (068, birch at left; side of room uncertain), fretboard-close-front (075.3), bridge-along-strings, pickups-from-bridge, strings-pickups-ecu (no background) |
| `keys-stand` | player 1.0, 3.0; keyboard along Z at x 1.45 | keys seated or standing, **facing +X**, sofa behind him, piano on his left | keys: stage-keyboard-rolled-cw / -ccw, crossed-hands-front, high-front-left (029 to 031), side-ms-face-to-camera (025, 035), ms-front-standing (123.2), hands-keys-front (127), ms-front-canted (130), hands-top-down-facing-player |
| `piano-front` | player 1.7, 3.6; keyboard along X at z 3.15 | keys seated, **facing -Z**, back to the piano, desk at image right | keys: front-high (037 to 039), hands-high-front (021 to 023), hands-keys-overhead (053.7), hands-keys-high-front (085, dark) |
| `piano-front` | 1.0, 3.5 | bassist standing, facing -Z turned slightly to +X, cable and sunglasses; guitarist standing in 088.3, window glare behind his face | bassist ms-front-sunglasses (053.3); guitarist standing-from-body-end (088.3) |
| `desk` | 2.6, 3.0 | keys standing bent over the keyboard, desk behind (079, 063) or at his left (090) | keys: hands-canted-from-right (063.2), torso-and-keyboard-front-right (079), back-right-high (090), hands-and-face-from-right-end (092, 093), playing-canted-right (109, 115.4), arms-from-below (121, 122; the black slab is the keyboard's underside, medium) |
| `desk` | desk top 3.2, 3.2 | iPad flat beside a white slim keyboard, one hand | ipad-screen-ecu (001, 002) |
| `shelf` | 2.8, 0.9 | bassist standing side-on, facing -Z, walks to -Z out of frame; camera looks +X | bassist: standing-front (097 to 099), standing-ms-right-side (100) |
| `shelf` | 2.9, 1.1 | bassist seated on the bench (110, 120), or on the floor against the shelf wall with the amp in front of him (088) | bassist: seated-high-front-left, seated-ms-canted, neck-hands-cu (125, 129), floor-seated-canted |
| `entrance` | 2.6, 0.6 | guitarist standing, seen from his right side, facing about -X / -Z; camera looks at the shelf and door corner (+X / -Z) | guitarist side-profile-canted-door (083) |
| `cupboard` | 0.9, 0.9 | guitarist standing, cooler behind him, camera looks -X | guitarist fretboard-from-headstock (078) |
| `pedals` | 1.5, 2.3, floor | foot only | distortion-pedal-stomp-topdown, foot-on-pedal-high (red); pedal-stomp-overhead (blue) |

Notes:
- The red keyboard has at least three positions. Make it a movable prop.
- 063.2 seems to show light foam above the desk, which no other desk shot has. Probably the sofa wall reflected in the live-room window; otherwise a small foam strip there [G].
- The combo amp stands near (2.5, 1.6) in 088 only.

---

## 1.2 `live-room`

**Size:** 3.2 (X) x 3.8 (Z) x 2.5 (Y) [G]. Occupies x 3.75 to 6.95, z 1.4 to 5.2 in the shared coordinates. Local origin, if wanted: subtract (3.75, 0, 1.4).

```
 z=5.2  +--foam--[jack box]---SOCKET STRIP--amp----+--+
        | ribbed panel + cable coil         carpet |NE| smooth grey panel
 WINDOW |                                     roll +--+
 WINDOW |  vocal-window            guitar-ne          |
        |                          DRUMS (face -X)    | foam
  DOOR  |  vocal-door                                 |
        +--overhead cupboards, banner, cables---------+
 z=1.4 x=3.75                                     x=6.95
```

| item | position | size | tag |
|---|---|---|---|
| window to control room | x=3.75, z 2.85 to 4.2, y 1.0 to 1.95 | white frame and white ledge 0.12 deep; foam cut around it with a white toothed edge | S (050, 087, 117) |
| birch door | x=3.75, z 1.6 to 2.45 | birch, pale wood trim, white strip above | S (059, 061, 089) |
| cable coil | x=3.75, z 4.4, y 1.6 | bundle 0.35 across, black | S (055, 117, 120) |
| ribbed dark grey panel | x=3.75, z 4.3 to 5.0 | vertical ribs about 4 cm | S (040, 055, 095) |
| 4x4 jack box | z=5.2 wall or the corner, x 4.0, y 0.9 | 0.22 x 0.22, silver-rimmed jacks, black face | S; wall G (055, 120.4) |
| socket strip | z=5.2, x 5.2 to 5.7, y 1.15 | 0.5 x 0.09, white, 3 or 4 round European sockets, black plugs | S (004, 058, 076) |
| smooth dark grey panel or door | NE corner, across x 6.3 to 6.95 | 0.65 x 2.1, plain charcoal | S (010, 067, 108) |
| overhead birch cupboards | z=1.4 wall, x 4.0 to 5.8, y 1.8 to 2.4 | 0.35 deep, bow handles | S (075, 091); wall G, supported by 061 |
| cloth banner | hangs from the cupboard fronts, x 4.6 to 5.6, y 1.1 to 2.0 | 1.0 x 0.9 | S |
| more cable coils | z=1.4 wall, x 3.9 to 4.2, y 1.5 | on hooks over foam | S (061, 075) |
| cream ledge, small cream wall box, dark framed picture above | top of a foam wall, y about 2.0 | | S (027.2); wall G |
| combo amp | 5.3, 4.85, facing -Z | see 3.6 | S (004, 024, 076) |
| dark red gig bag, upright | 6.4, 4.7 | 0.4 x 0.25 x 1.1 | S (004, 070, 076); guitar sessions |
| blue-grey carpet roll, upright | 6.2, 4.8 | 0.3 diameter x 1.7 | S (024); blue-shirt drum take only |
| perforated music stand | behind the drummer in 024; in front of the singer in 094 | 0.5 x 0.35 desk | S |
| black folding chair, black bag | 6.0, 4.7 | | S (108) |
| stick bag, open | right of the floor tom, on the floor | 0.45 x 0.25 | S (018, 086, 106) |
| yellow paper tag on foam or stand | NE side, y 1.5 | 0.1 | S (067, 072, 086) |
| grey carpet mat | under the kit | 2.0 x 1.6 | S |

**Drum kit:** snare centre about (5.75, 3.0); drummer's stool (6.35, 3.1). He **faces -X** (towards the window). His right is +Z (socket wall), his left is -Z (cupboards). Check: birch behind the hi-hat side in 052 and 089, sockets on his right in 058 and 062.

### Surfaces
- Foam on all walls and the sloping ceiling edge: **rounded convoluted (egg-crate) bumps in diagonal rows**, about 5 cm pitch, 4 cm deep, sheets 1 x 2 m or 1 x 1 m with visible seams [G]. Charcoal; olive-grey under the vocal light. Colour about RGB 45,46,42; lit peaks to 110.
- Foam slopes above the window (050, 128); light grey ceiling panels elsewhere (027). Slope: from y 2.0 at the wall to 2.5 over 0.6 m [G].
- Floor: same orange-brown laminate, plus the grey mat.

### Light
- One soft white source high in the centre [S as effect]: about (5.3, 2.4, 3.3), 0.4 m wide [G]. A bright strip shows at the top of 041.2.
- **Drums:** very low key. White heads and cymbal tops glow, walls almost black, slightly warm.
- **Vocals:** face lit from front/above, foam mid-grey, olive cast. The window behind is brighter than the room.
- **Guitar:** hard falloff into black.

### Zones

| zone | position | who and posture | raw takes |
|---|---|---|---|
| `drums` | above | drummer seated, facing -X, torso turning to +Z for the toms | all `drummer/drum-booth/*` takes |
| `guitar-ne` | 5.9, 4.4 | guitarist standing in front of the socket wall, facing -Z, amp on his right (076); same corner seated or bent (002, 004, 070) | strat-front-high, strat-from-right-rolled-cw, strat-torso-front, full-body-front |
| `guitar-window` | 4.4, 3.8 | guitarist, window or its jamb behind him | low-angle-strat (050), strat-body-close (053.1), strat-body-front (055 to 057) |
| `vocal-window` | 4.5, 3.4 | vocalist standing, **facing +X**, window behind | ms-front-window, low-front-dark-shirt(-wide), face-cu-front-right (120), face-front-right-tablet, face-cu-three-quarter-right, bust-front-music-stand, mouth-ecu-front, bust-from-right-canted (087), face-ecu-front (103.3), face-ecu-front-right(-tight), face-ecu-three-quarter-left-vignette, face-cu-left-side-spotlit |
| `vocal-door` | 4.5, 2.1 | vocalist standing, birch door behind (reads brown when dim) | face-tablet-warrior-low, canted-tablet-sky, face-tilted-mic-left-red, face-mic-cu-front-right (104), face-mcu-front-mic-right (105) |
| `vocal-banner` | 4.9, 2.1 | vocalist standing, cupboards and banner behind | face-front-mic-right (075), face-front-banner-mic-low-right, profile-mic-banner, face-ecu-from-right-banner |
| `vocal-foam` | 5.2, 3.3 | vocalist standing, foam behind; which wall is free to choose | profile-left-low, profile-right-ecu, mouth-ecu-profile-left, face-ecu-profile-right, profile-mcu-left-side-red, face-cu-right-side-red, face-profile-right-canted, face-ecu-red-front, face-front-mic-left, face-cu-from-left-low, face-low-behind-mic, face-cu-from-right-canted, face-cu-front-right (097), mouth-ecu-profile-from-right, mouth-ecu-front-low, face-cu-canted-close, face-mcu-canted-narrow, face-profile-left-ecu, profile-cu-left-dark-shirt; also face-ecu-mouth, face-ecu-front-bleached (no room visible) |
| `vocal-corner` | 5.6, 3.9 | vocalist full figure, arms open, grey panel and folding chair behind | full-body-high-front-left (108) |

Build **one shell with three dressings**: `drums` (kit, mat, stick bag), `guitar` (amp, gig bag), `vocal` (mic, stands; no kit in 108).

**The still hand in 032 to 043:** a person in the control room presses the tablet and an open hand against the far side of the window glass (medium-high; hand, tablet, monitor back and papers all sit behind the same reflective plane). Build it as a static hand plus tablet at x 3.6, y 1.55, dim and slightly green.

---

## 1.3 `jordan-studio`

**Size:** 5.0 (X) x 4.0 (Z) x 2.5 (Y) [G]. **Origin:** a front floor corner; the panelled wall is the far wall z=4.0. Jordan at the workstation **faces -X**; the usual camera is at his left, looking +Z.

| item | position (x, z) | size | tag |
|---|---|---|---|
| far wall, left part: dark blue-grey full-height cupboard doors, vertical gaps | z 4.0, x 0.7 to 2.4 | doors 0.45 wide | S (013, 020, 063) |
| lanyards with black tags and stick-like objects on the door gaps | x 1.2, 1.7, y 1.0 to 1.5 | | S |
| open black shelf unit | x 2.4 to 3.1, d 0.4, h 2.0 | folders, patterned box, blue cloth, bottles | S (047) |
| stacked light-grey storage drawers, white labels, black label holders | x 3.1 to 3.7, h 1.5 | each 0.6 x 0.35 | S (047, 124, 129) |
| dark composer bust, wild hair | on top of the drawers | 0.3 tall | S (047, 063) |
| wall grille; picture edge | x 3.3, y 1.9 to 2.4 | 0.4 x 0.5 | S (020) |
| small high window with greenery | x 4.1, y 1.8 to 2.2 | 0.6 x 0.4 | S (020) |
| dark shelves full of record or book spines | right wall, z 3.0 to 4.0 | h 2.0 | S (020) |
| tiered keyboard rack: white/silver keyboards, one red keyboard, lamp, bottle | x 0.4, z 3.0 to 3.8 | two or three tiers | S (063) |
| workstation on black column stand | centre 1.9, 2.4; long side along Z; key edge at +X | 1.45 long, keys at y 0.95 | S |
| upright touch monitor on chrome ball-joint stand | 1.45, 2.8 | 0.38 x 0.32 | S (063) |
| second station: analogue synth above a black keyboard | 3.5, 0.8 [G] | upper keys y 1.05, lower y 0.75 | S (074) |
| tiered keyboards behind the floor position | 4.4, 1.6 [G] | three keyboards, headphones on one | S (003, 006, 107) |
| dark wood desk, white split keyboard, grey flat device, black keyboard next to it | 0.6, 1.0 [G] | 1.6 x 0.8 | S (076, 132.2) |
| large frame with dark glass, small lit lamp behind | near the floor position [G] | 0.9 x 0.7 | S (006) |
| black curtain, stands, red cloth, teal bag, cable bundles, foot pedals | around the stand | | S (124) |

- **Surfaces:** walls dark blue-grey satin (about RGB 60,65,72 when lit), dark grey carpet, black elsewhere. Ceiling unseen.
- **Light:** one soft key from front/above on him and the keys; the rest falls to black. The iPad lights his hands, chin and beard. The window adds a tiny cool accent in 020.

| zone | posture and facing | raw takes |
|---|---|---|
| `workstation` (2.5, 2.4) | standing or on a high stool, bent over, facing -X, headphones | keys-profile-from-left, profile-left-keyboard, workstation-ms-left-side, workstation-high-side (120.1), profile-ms-left (129.4) |
| `workstation-kneel` (2.6, 2.4) | kneeling upright at the **raised** keyboard (keys y 1.15 to 1.2) | kneeling-ws-left (124.2) |
| `floor` (3.0, 1.4) | cross-legged on carpet or low seat, iPad on lap, no headphones | ipad-lap-high-rolled-cw / -ccw, ipad-lap-front-level, ipad-lap-front-high, floor-ipad-lap-high, ipad-closeup-player-side, ipad-screen-cu (116.3) |
| `synth` (3.5, 1.2) | seated, bent low, iPad on the lower keyboard | over-right-shoulder-ipad (074), ipad-over-keys-from-left (117 to 119) |
| `desk` (1.0, 1.0) | seated, iPad on the black keyboard beside the computer keyboard | over-left-shoulder-ipad (076, 077), ipad-over-keys-high (132.2) |
| none (black surround) | hands only, room and person unproven (Open question 3) | ipad-hands-high (023.3, 028.1, 031.2), ipad-overhead (053.2) |

---

# 2. Performers

Heights are guesses for rigging. Stylise by exaggerating the **bold** features.

## `jordan`
- 1.75 m, medium build, rounded shoulders, sinewy forearms. Pinkish fair skin. About 55 to 60.
- **Bald shiny head; long pointed grey-white goatee (about 15 cm)**, no moustache bulk, faint stubble at the back of the head.
- Glasses: none, except black-framed ones in 120.1.
- Headphones: black over-ear, twin thin wire headband, cable from the left cup. Worn at the workstation only, never with the iPad.
- Outfit `brown-print` (all takes): faded brown-grey T-shirt with blackish organic print over one shoulder and chest, small red mark at the chest, dark script on the back, worn seams; camo cargo shorts in tan/olive/brown (below the knee when seated); sandals. It looks tan in 074 and dark brown in 076: same shirt under different light.
- Manner: head very low over the hands, compact fast curved fingers, rocks and bows on accents, small smile.
- Contradiction: build is "slim" to "solid" across the files. Use medium.

## `vocalist`
- 1.78 m, **medium-heavy, full round face**. Light olive skin, small dark moles on both cheeks, light stubble.
- Hair: **straight black, ear length, heavy side-swept fringe**; looks grey only from light sheen.
- Glasses: **thin black rectangular metal frames**, always.
- Headphones: large black over-ear, **wide brushed silver ring on the cup**, twin wire headband, black strap; cable from his right cup with **15 cm of bare white/yellow/orange wires**. In nearly every take.
- Outfits:

| id | description | used in |
|---|---|---|
| `green-check` | light green T-shirt; large front print: black panel, black-white checker strip on top, magenta bat-like shape, big yellow block title, caped figures in blue, grey, orange and yellow, small white panels at the bottom. Dark jeans, dark sandals | most takes, incl. 027 to 046, 059 to 079, 087 to 097, 103.3, 108, 116 to 130; also 049 to 058 under the dark mask |
| `red` | plain red T-shirt, tiny white mark on the chest | 047, 048, 055, 057, 081 to 085, 098.4, 100.3, 104 to 107 |
| `navy` | dark navy T-shirt; yellow headline, white typewriter line, row of four different filled beer glasses | 091.2, 123 to 125, 127.3, 128.2 |

- Manner: mouth close to the pop filter. **Very elastic face**: deadpan stare, snarl, full scream with chin up. Open hands and fists in the loud parts.

## `keys`
- 1.78 m, slim. Light olive skin, light stubble, thick dark eyebrows.
- Hair: **huge round mass of dark brown curls to the jaw**, usually hiding the face. Give it strong secondary motion.
- No glasses, no headphones.
- Outfit `blue-print` (all takes): royal blue T-shirt, dark arched lettering above a **2 x 2 grid of high-contrast fringed faces on red, white, yellow and dark red squares**; plain back. Faded grey jeans, ripped knee.
- Manner: shouts, laughs, clowns for the lens, headbangs, crosses hands, bends far over the keys. Seated or standing.

## `drummer`
- 1.75 m, lean and muscular. Tanned skin. About 45 to 50.
- **Shaved head**, light stubble at most.
- Headphones: black over-ear, silver-ringed cups, broad black headband strap; in all takes where the head shows.
- Outfits:
  - `black-slogan`: black T-shirt, white stencil slogan "TURN ME ON" in one curved line, row of rewind/play/forward/pause symbols below; black trousers with a tiny white label on the thigh; worn grey trainers.
  - `blue-plain`: plain royal blue T-shirt (024, 025 only).
  - Feet-only variant (022, 023): charcoal jeans, off-white trainers.
- Manner: upright back, head turned to the toms, large full-arm strokes, matched grip, mouth open on accents.

## `guitarist`
- 1.80 m, slim to medium. Light skin, dark arm hair. About 20 to 25.
- Hair: **short thick straight dark hair, slightly longer on top**; short dark beard or heavy stubble; **small black ear stud**.
- Headphones: black over-ear, in `live-room` only.
- Outfits:
  - `emblem-shorts`: black T-shirt with a white-grey **wide lens/oval emblem of fine lines with distorted letter shapes**; knee-length blue-grey denim cargo shorts; dark socks with blue and red bands; grey trainers.
  - `emblem-long`: same shirt, blue-grey jeans or cargo trousers (012, 043, 088, 103 to 107, 113, 123).
  - `blue-tartan`: blue top, grey tartan shorts, face not seen (105.1; may be another person).
- Manner: still and economical, **head hanging right over the guitar**, red-orange pick; comic glare in 115.1.

## `bassist`
- 1.76 m, slim to medium, strong forearms. **Tanned skin.**
- Hair: **near-black buzz cut with a sharp hairline**, light stubble, strong eyebrows.
- No headphones. Dark wraparound sunglasses only in 053.3 and 068.
- Outfit `green-comic` (all takes): black T-shirt with a large **green rectangle, black-and-white inked woman's face and a yellow-green speech burst**; black slightly shiny trousers; dark shoes.
- Variant `green-comic-cable` (053.3): sunglasses plus **brown-black cable wound several times round the head** like a headband and looped round the neck. (One file reports a cap; it is the cable.)
- Manner: calm, looks at the left hand, two-finger plucking, light nod.

## `second-man` (118.3 only)
- Larger build. **Shaggy black hair over the eyes, full short dark beard.** No glasses.
- Outfit `charcoal-flag`: charcoal T-shirt with a thin white outlined flag/sail rectangle and wide outlined letters below.
- Sits at the piano end of the sofa, frets the shared guitar while the guitarist picks; laughs, shakes his head.

---

# 3. Instruments and props

## 3.1 Drum kit (`live-room`)
Gloss amber/honey lacquer shells; the snare is a darker brown-amber. Chrome hoops, **round disc lugs with concentric rings**, white coated heads with a small black oval mark near the edge and blue marker words ("Please", "Change", "The", "Setup" on snare, tom 1, tom 2, floor tom). Sizes [G]. Positions are from the drummer's seat: (right, forward) from the snare centre.

| part | size (diameter x depth) | position (m) | details |
|---|---|---|---|
| bass drum | 22 x 18 in | (+0.25, +0.60) | amber, grey-silver hoop; mostly hidden |
| snare | 14 x 6 in, top y 0.65 | (0, 0) | **yellow tape tag with black doodle** at the far edge, black damper/clip beside it |
| rack tom 1 | 10 x 8 in, top y 0.85 | (+0.08, +0.40) | yellow dot on a lug; bit of blue tape |
| rack tom 2 | 12 x 9 in, top y 0.85 | (+0.42, +0.42) | |
| floor tom | 14 x 14 in, top y 0.65 | (+0.58, +0.05) | black clip mic |
| hi-hat | 14 in, y 0.90 | (-0.42, +0.12) | tall chrome rod, wing-nut clutch |
| splash | 10 in, y 0.95 | (-0.20, +0.45) | black wing nut, on a short clamped arm |
| crash 1 | 18 in, y 1.25 | (-0.05, +0.75) | black target-like rings and lettering near the edge; swings strongly |
| crash 2 | 16 in, y 1.20 | (+0.35, +0.80) | small black lettering |
| holed effects cymbal | 16 in, y 1.40 | (+0.45, +0.75) | stacked above, round holes (010, 014) |
| ride | 21 in, y 1.05, steep tilt | (+0.85, +0.40) | big black two-letter mark "HH" |
| crash 3 | 18 in, y 1.30 | (+0.85, -0.10) | far right |
| stool | seat y 0.50, black | (+0.10, -0.60) | |

- Three toms, not four: earlier counts of four white heads include the snare. The splash and crash order is approximate.
- Cymbals: dull aged brass, fine lathe grooves, some hammered.
- **Double bass-drum pedal:** silver frame and footboard, exposed spring, chain, beater half white and half black, black drive shaft with a **red anodised universal joint**, chrome post with a black numbered scale (004, 008, 099). Hi-hat pedal: black footboard with an oval badge.
- Stands: chrome double-braced tripods, matt black booms with large round toothed joints.
- Mics: black tubular mic on the snare from the hi-hat side, a slim silver pencil mic, small black clip mics on toms, one pencil mic in a cat's-cradle mount near the ride (024).
- Sticks: plain light wood, 0.41 long. Black stick bag with two pairs and brushes.

## 3.2 Keyboards

| object | size | description | where |
|---|---|---|---|
| **red stage keyboard** (`keys`) | about 1.08 x 0.35 x 0.12, **73 keys** [G; 73 or 88] | gloss crimson metal body, red end cheeks; black rear panel with sockets and large pale lettering; stands on a black X stand, keys y 0.85 to 0.95 | `control-room`, movable |
| its panel, bass to treble | | half-round silver pitch stick and amber/cream knob; plain red; dark blue section with **9 drawbar sliders with red/pink LEDs**; red area with small display and large black knob; blue-grey synth section with about 10 black knobs; effects section with cream blocks and light buttons; white logo area at the treble end | |
| **black workstation** (`jordan`) | 1.45 x 0.42 x 0.14, 88 keys | matt/gloss black deep top, rounded thick front ends; faders, joystick and small blue-lit buttons at the bass end; tilted blue-grey display left of centre; round data wheel; white-legend buttons; iPad with a **blank white screen** lying on the left part | `jordan-studio` |
| **analogue synth** | 1.0 x 0.45 x 0.25, about 44 to 49 keys | black panel full of knobs in white-outlined sections, two square buttons in a pale block, **thick silver-grey curved end cheeks** with a round emblem | above the iPad at `synth` |
| lower black keyboard | 1.2 long | two grey button blocks, black slider | under the synth |
| keyboards by the floor position | 3 or 4, 1.0 to 1.3 long | generic black/white; one red, one white/silver | backdrop only |

**Upright piano** (`control-room`): 1.5 x 0.6 x 1.25; gloss black, tall flat front, long narrow music ledge, fold-back fallboard with gold lettering, **brass strip above the keys**, small keyhole below. Keybed y 0.70. Lid clutter: green wicker basket, orange toy, yellow plush, papers, blue and white bits, black cable.

## 3.3 Guitars and bass

| id | description | dimensions | used in |
|---|---|---|---|
| `strat-sunburst` | double-cut S-style; gloss 3-colour burst (black edge, red-brown, amber); **mint-cream pickguard**, dark screws; three cream single-coil pickups; cream knobs, black selector tip; chrome tremolo bridge and arm; curved chrome jack plate; **maple neck and board, small dark dots**; pale headstock, six in line; black nylon strap with leather ends | 0.99 long, body 0.32 wide, scale 0.648 | `live-room`; 105.1 in `control-room` |
| `red-brown-carved` | double-cut with pointed horns, arched top; **satin dark red-brown fading darker at the edge; thick cream multi-line binding on body, neck and headstock**; two black humbuckers; metal hardtail bridge, strings through the body in a diagonal row; three domed dark metal knobs in a line plus a mini toggle; dark board, 24 frets, **one ornate silver inlay at fret 12**, no dots; wide flared bound headstock 3+3, chrome tuners, black truss-rod cover with white outline, pale script at the tip; wide black strap | 1.0 long, body 0.33 wide, scale 0.648 | all other `control-room` guitar takes |
| `bass-5` | **5 strings**; natural walnut-brown satin body, very long curved upper horn; two black bar pickups; heavy black bridge with round saddle cut-outs; about 5 black knobs; dark board, no face dots, light side dots; pale neck edge; small headstock with black tuners 3+2 | 1.17 long, body 0.34 wide, scale 0.864 | all bass takes |

- The "near-black" guitar in 118.3 and 113.3 is `red-brown-carved` in cooler light (high: same inlay, binding, headstock and strap end). **Two guitars in total.**
- One file calls it single-cut (012); others and the crops show double-cut.
- Bass straps: **wide black leather, red dashed stitching, white backing** (045, 068, 088, 110, 120, 125); plain grey (097 to 100); light grey punched (053.3).

## 3.4 iPad and its app
- iPad: 0.24 x 0.19 x 0.013, black glass bezel, round home button on a short side, silver edge, white dock cable.
- App look: near-black navy background, controls in **broken, glowing royal-blue rounded frames**, white icons, one **red-orange round "start"/"stop" button** at top centre.
- **Edit screen** (001, 002). Row 1: note tools, padlock, down arrow, start, "classic" slider, piano/waveform switch, double keyboard. Row 2: "grain size 14ms", "speed 0.66x" (dim), mic, "The Avenger" between arrows, "?". Row 3: "+0" arrows, white mini keyboard of several octaves with one blue-outlined section, "1 1.5 2". Lower half: blue waveform on thin white lines labelled C, A, F#, Eb repeating; icon column at the right.
- **Play screen:** top 40% controls and a mini white-key strip; lower 60% large piano keys as **thin white outlines over a blue waveform glow**, 8 to 16 white keys wide; reddish tips above the black keys in 111 to 114. Touched keys bloom pale blue to white. Preset text differs: "EP.wav" in 023, a short preset name in 114.
- **Colour change near the end** (132.2, about 191.2 to 191.4 s): from a cyan-white wash with blue frames to **red-magenta frames with white-hot keys**. Animate the material, not a cut; his face and hands change light with it.
- Violet star-field background in 074 and 077.

## 3.5 Vocal microphones and accessories

| id | description | size | used with |
|---|---|---|---|
| `mic-silver` | large side-address condenser, champagne/satin silver cylinder, woven mesh with a rounded end and curved frame; black spider mount | 0.21 x 0.06 | 027, 059 to 065, 079 to 093, 116 to 130 |
| `mic-dark` | rectangular dark grey body, bevelled square shoulders, two mesh sides split by a central band; **round cage shock mount with toothed clips** | 0.16 x 0.055 x 0.04 | 032 to 058, 094 to 108 |
| `mic-pencil` | slim satin nickel condenser, two small switches with a red mark, black clip, enters from the side | 0.16 x 0.02 | 073, 075 |

- The "hanging mic" of 061 is `mic-silver` on a boom, upside down. **Three vocal mics.**
- Pop filter: black double ring, 0.16 across, fine black mesh, black gooseneck with a knurled clamp.
- Boom stand: black, T-handle joints, tripod base. Black XLR cable.
- Music stand: black sheet desk with a **grid of round holes** (about 8 x 5), badge at the top centre, lower lip.

**Tablets with artwork** (dark rubber case with camera hole). Make original art with these shapes and colours:

| id | picture | shots |
|---|---|---|
| `art-ember` | landscape; standing woman warrior, long red hair blown right, chained curved blade in each hand; burning orange-brown field, dark tree left | 032, 034, 039 |
| `art-crouch` | portrait; red-haired warrior crouching, raised ornate curved blade, fallen figure lower right; blue-violet ruined arches, wet stones | 059, 060, 062, 064 |
| `art-sky` | pale-haired figure in pink and blue with a very long sword; violet clouds, white glow, electric blue sky, dark sparkling foliage | 061, 063, 065 |
| `art-wing` | landscape; dark armoured red-haired figure with large ribbed wing and blue blade, cyan and blue background | 040 |
| `art-mist` | pale blue and white robed long-haired figure in a swirl of cloud | 094 |

**Banner:** dark navy-black creased cloth, brass eyelets at the corners; large **yellow gothic letters** on top, **red gothic letters** in the middle, yellow capitals line at the bottom.

## 3.6 Amplifier and pedals
- **Combo amp:** 0.66 x 0.27 x 0.50; black textured covering, silver-grey woven grille, black sloping control strip with 10 to 12 pale-capped knobs, **red pilot lamp**, white script, metal corners, top handle. Same model in both rooms, treated as one movable amp (medium-high). Small black boxes, a green circuit-like unit or basket on or beside it in 024.
- Amp mic: black, short boom, three-leg cast foot, 0.25 in front of the grille (076).
- **Two pedals** of one family, 0.20 x 0.12 x 0.06, black metal wedge, 7 black knobs with white pointers, two chrome footswitches, white wheel-like line emblem, large white block letters on the edge, amber and yellow-green LEDs, silver jacks:
  - `pedal-red`: red-orange control band (009, 077).
  - `pedal-blue`: blue control area, extra mini toggles (042, 045).

## 3.7 Furniture detail
- Sofa: black leather, square grid of button tufts (about 0.18 m), slim chrome frame and legs, separate back and seat cushions.
- Piano bench: dark brown wood, burgundy padded seat, round black height knob on the side.
- Desk items: mostly white audio-editor window with pale blue strips on the monitor, white slim keyboard, white plastic basket, pot with scissors and pens, phone, clear cup, blue snack bag.

---

# 4. Look

- **Source character:** compact camera video, 25 fps, handheld or roughly placed, normal to slightly wide lens, deep focus, mild noise, sharpened edges, clipped highlights, motion blur on fast hands.
- **Grade:** neutral to cool whites, medium-high contrast, moderate saturation. Accents: red keyboard, blue shirt, green shirt, amber shells, yellow tag, blue iPad.
- **Canvas:** panels on pure black.

| room | exposure | colour | notes |
|---|---|---|---|
| `control-room` | bright; walls 80 to 100%, window clipped | cool-white; warm-white in 097 to 100 and 123 to 130; cold blue high contrast in 103 to 107 | low contrast, soft shadows, sheen on leather and piano |
| `live-room`, drums | low key; walls under 10%, heads near white | neutral to slightly warm; 010 and 014 warmer | strong specular on chrome and brass |
| `live-room`, vocals | medium; face 60 to 75%, foam 15 to 30% | olive-grey foam, neutral skin | bright window behind in `vocal-window` |
| `live-room`, guitar | low to medium, fast falloff | neutral; 002 vignetted | |
| `jordan-studio` | very low key; background 2 to 8% | cool grey, natural warm skin; iPad blue spill | |

**Post effects, not sets:** dark oval mask with **amber** grade on the vocalist in 049 to 052 and 054 to 058; bleached overexposure in 053.4; vignette in 002; inset, wipe and blend effects are in the group files. End card: black with a very dim blue-grey foam texture.

---

# 5. Open questions for the user

1. **Second man in 118.3:** a separate character model, or the vocalist without glasses? (Built as separate by default.)
2. **105.1, sunburst guitar on the sofa, blue top and tartan shorts:** the guitarist on another day, or someone else? (Default: guitarist with outfit `blue-tartan`.)
3. **Hands on the iPad in 001, 002, 023.3, 028.1, 031.2 (and 053.2):** Jordan, or a band member at the studio? The hands look young and slim. This changes skin, arms and room. (Default: anonymous hands; 001 and 002 on the control-room desk, the rest on a black background.)
4. **Shirt prints, tablet artwork, banner and instrument logos:** reproduce, or use original look-alike designs? The band owns the video, but these images and marks belong to others. (Default: look-alikes with the same shapes and colours, no logos.)
5. **Room layout:** a photo or rough measurements of the control room and the foam room would replace all [G] sizes.
