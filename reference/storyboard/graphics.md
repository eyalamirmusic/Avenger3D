# Graphics: shots 131 (logo) and 132 (end card)

Canvas 1280x720, 25 fps (one frame = 0.04 s). Coordinates are canvas pixels, x right, y down. Boxes are x1-x2, y1-y2. Values marked (m) were measured per frame by script; (e) are estimates by eye. Opacity 1 = full brightness.

## Before the logo: end of shot 130
All panels fade to black together (m): full until 170.64 s; 0.85 at 170.68; 0.73 at 170.76; 0.60 at 170.84; 0.42 at 170.88; black at 170.92. No logo is visible during the fade.

## The logo artwork
Pure white (#FFFFFF) on black (#000000), no glow in shot 131. "Reference size" is the size at 171.72 to 171.80 s: overall box 254-1067, 153-530, centre C = (660.5, 341.5). Scale 1.0 below means this size. All parts move as one group about C.

### 1. Text `project` (lower case)
- Box 254-506, 320-395. Light-to-regular grotesque sans-serif (Helvetica/Arial type), upright, normal spacing.
- Baseline y 379, x-height about 47 px, the t and j dot rise to y 320, descenders of p and j to y 395. Stroke about 7 px.

### 2. Microphone
Stencil-style (two-level black and white) drawing of a large-diaphragm studio microphone, upright, in an elastic shock mount. Box 536-696, 153-420; axis at x 617.
- Dome: rough speckled white arc from (573,166) over (615,154) to (657,166).
- Cap ring: white outline band 573-658, y 163-179, with a solid black slot 578-646, y 164-174 inside.
- Mesh grille: 575-656, y 175-247, slightly convex sides, 1 px white outline at left and right. Filled with a fine woven grid of white dots, pitch about 2 px: mostly solid light grey at the right, breaking into irregular black speckles at the left third.
- Black band: 574-650, y 248-265, with white side strips (the right one about 8 px wide).
- Upper body: solid white 573-658, y 266-322, with a black upward-curved arc line about 5 px thick at y 272-278, and a black dot of radius 6 at (618,288).
- V strut: two black lines 2-3 px thick from (557,264) and (670,261) down to a point at (621,316); outside the body the same struts are white.
- Ring bar: horizontal white ellipse seen edge-on, 536-697 at y 322, about 4 px thick, with a thin black line above it and rounded white ends (536-550 and 683-697).
- Lower body: solid white 577-652, y 326-372, with a thin black vertical centre line from y 326 to 353.
- Inverted V: black lines 2-3 px thick from (621,353) to (585,376) and to (651,375).
- Rounded base: white 590-650, y 372-396, bottom corners rounded, a black dash at y 392.
- Connector: small stepped white plug with dark lines, 600-631, narrowing to 610-624, y 397-420.
- Shock-mount frame: thin broken white vertical lines at both sides, left x 551-572 and right x 660-690, y 258-392; small ring-shaped knobs of radius 4 at (688,258) and (690,389), and a thin line from the base to the lower one.
- Gap of 18 px between the plug and the cable.

### 3. Text `RnL`
- Box 729-1035, 212-317. Bold wide old-style or transitional serif (stretched Garamond-like), flat slab-like serifs about 6 px thick, strong stems. Capitals R and L, small n.
- Cap height 104 px (y 213-317), x-height 75 px (n from y 242).
- R: 729-850+, stem 746-765, bowl right edge 827 (counter 765-804, y 220-263), diagonal leg from (795,270) sweeping into the n's first foot. n: 839-923+, stems 852-869 and 906-923. L: top serif 935-987, stem 951-970, foot to 1035, its end rising to (1035,285). The three letters touch: the R's leg joins the n's left foot, and the n's right foot runs into the L's base.

### 4. Cable
One smooth white stroke, butt start, tapering to a hairline. Centre line (m), as a Catmull-Rom or Bezier path:
(615,438) (618,472) (630,506) (650,523) (670,527) (690,523) (710,516) (730,505) (750,492) (770,478) (790,462) (810,445) (830,426) (850,409) (870,394) (890,381) (910,371) (930,364) (950,358) (970,355) (990,354) (1010,357) (1030,363) (1050,375) (1062,391) (1067,409) (1062,430) (1050,447) (1030,466) (1010,480) (990,490) (970,499) (950,506) (930,512) (920,516)
Stroke width: 8 px from the start to x 690; 6 at x 770; 5 at x 850-930; 4 at x 990; 3 at x 1050; 2 at (1050,447); 1 at the end, where it is also slightly transparent.

## Shot 131: logo animation
Entrance and hold (m): centre fixed at C, rotation 0.

| time | scale | opacity |
|---|---|---|
| 170.92 | 0.58 (e) | 0.07 |
| 170.96 | 0.65 | 0.24 |
| 171.00 | 0.71 | 0.47 |
| 171.04 | 0.79 | 0.69 |
| 171.08 | 0.85 | 0.87 |
| 171.12 | 0.915 | 1 |
| 171.16 | 0.963 | 1 |
| 171.20 | 1.00 | 1 |
| 171.24 | 1.016 | 1 |
| 171.28 | 1.027 | 1 |
| 171.32 | 1.037 (peak) | 1 |
| 171.40 | 1.027 | 1 |
| 171.48 | 1.011 | 1 |
| 171.56 | 1.000 | 1 |
| 171.64-171.72 | 0.997 (rest) | 1 |
| 171.88 | 1.003 | 1 |
| 172.04 | 1.013 | 1 |
| 172.12-172.16 | 1.016 | 1 |

Motion blur of about half a frame (radial, strongest at the outer edges) until 171.16 s. The slow growth from 171.72 is an ease-in anticipation of the exit.

Exit to the end card's upper left. The size drops first, then the group travels left along a shallow arc that is highest at about 172.52 s. Strong motion blur from 172.28 to 172.68 s, along the direction of travel. In the middle it is also turned in depth: the left side recedes (a yaw of roughly 30 to 40 degrees at 172.40-172.52, back to 0 on landing).

| time | centre x,y | scale | rotation (ccw) | opacity | source |
|---|---|---|---|---|---|
| 172.16 | 660,341 | 1.016 | 0 | 1 | m |
| 172.20 | 658,341 | 0.98 | 0 | 1 | m |
| 172.24 | 657,342 | 0.90 | 0 | 1 | m |
| 172.28 | 656,342 | 0.78 | 0 | 1 | m |
| 172.32 | 656,328 | 0.64 | 1 | 0.95 | m/e |
| 172.36 | 655,300 | 0.54 | 3 | 0.75 | e |
| 172.40 | 635,258 | 0.44 | 5 | 0.6 | e |
| 172.44 | 588,220 | 0.36 | 7 | 0.4 | e |
| 172.48 | 520,205 | 0.33 | 8 | 0.25 | e |
| 172.52 | 443,195 | 0.35 | 8 | 0.2 (minimum) | e |
| 172.56 | 377,192 | 0.37 | 8 | 0.55 | e |
| 172.60 | 318,193 | 0.38 | 8 | 0.95 | e |
| 172.64 | 278,196 | 0.39 | 8 | 1 | e |
| 172.68 | 246,199 | 0.39 | 8 | 1 | e |
| 172.72 on | 231.5,200.5 | 0.391 | 7.9 | 1 | m |

It lands without overshoot. Shot 132's measured boundary is 172.76 s, but the end card's background and divider start inside shot 131.

## Shot 132: the end card, final state (175.2 s to the end)

### Background
- Near-black still picture of acoustic foam (rounded egg-crate bumps) in diagonal rows running from upper left to lower right at about 40 degrees; each bump about 40-50 px wide and 30 px high, lit from the upper right, with black gaps between rows.
- Blue-grey. Typical bump colour about #161F27, brightest near (620,320) at #161F27 to #1E2A34; gaps #000000 to #050508.
- Vignette: a large soft ellipse centred at about (640,320), radii about 420x300; it falls to #000000 at the left edge, bottom edge and corners. Samples (r,g,b, 12 px averages): (250,20) 2,2,3; (600,20) 7,9,11; (400,180) 9,12,15; (400,320) 12,15,19; (600,320) 15,19,24; (400,440) 9,13,17; (600,560) 9,11,13; (600,700) 2,2,2.

### Elements
| element | box | description |
|---|---|---|
| logo | 73-394, 129-274 | same artwork as shot 131, white, scale 0.391, turned 7.9 degrees counter-clockwise, C at (231.5,200.5) |
| `SampleWiz` | 525-1102, 55-164 | see below |
| `Jordan Rudess` | 410-1256, 199-302 | off-white #E6E6E6 humanist old-style serif (Minion/Garamond type), regular, upright, widened horizontally by about 20%; cap height 76 px (y 207-283), baseline y 283; the J descends to y 302 |
| divider | 4-1258, 348-349 | 2 px line, grey #484848 at the left rising to about #585858 in the middle and #4B4B4B at the right, a softer third row below; the last few pixels fade at both ends |
| triangle 1 | 705-726, 352-365 | solid grey #808080, pointing down, flat top just under the divider, apex at (715,365) |
| triangle 2 | 1022-1042, 352-365 | same, apex at (1032,365) |
| `www.youtube.com / ProjectRNL` | 36-570, 396-420 | white (about #F0F0F0), regular Arial-like sans-serif, cap height 19 px, baseline y 415, letter spacing about +6 px, spaces round the slash |
| button `Subscribe` | 58-245, 467-518 | see below |
| button `Visit our channel` | 326-549, 467-518 | see below |
| `Click the wiz for another` | 76-571, 591-626 | off-white #E6E6E6, same serif at normal width, cap height 32 px, baseline y 625, left aligned at x 76 |
| `video by RnL & Rudess!` | 74-549, 658-704 | second line of the same text block, baseline y 692 (line pitch 67 px), descender to y 704 |
| video inset | 640-1237, 366-702 (598x337) | plain rectangle, square corners, no border or shadow; its contents are described in the keyboard player's take files |

`SampleWiz` in detail
- Bold rounded grotesque letter shapes built from horizontal rows of tiny binary digits. Digits are white, each row sits on a light-grey glowing strip (about #A0A0A0 with 1-2 px of blur), with dark gaps of 1-2 px between rows. From a distance: light grey letters with fine horizontal stripes.
- Capital height 12 rows, row pitch 7.4 px (y 55 to 145); small letters 9 rows (from y 77); the p descends 3 more rows, to y 164. Digit advance 4.2 px, digit height about 5 px. A vertical stem is 4 digits (17 px) wide.
- Approximate letter spans: S 526-593, a 600-655, m 663-752, p 762-821, l 831-847, e 856-914, W 914-1010, i 1020-1036, z 1046-1102 (e).
- The digits are a static, random-looking mix. The top rows of the S read `0000110101`, `01110100101101`, `10100 11111`; any random pattern looks the same at full size.

Buttons
- Rounded rectangles, corner radius 5 px, label centred, label colour black, regular Arial-like sans-serif, about 26 px font size (cap height 19 px, baseline y 502). Label box of Subscribe: x 90-212.
- Bevel: a 2-3 px lighter rim at the top and right inside edge, a 2 px darker rim at the bottom and left; a 1 px near-black outline, then an outer glow of the button's colour, about 12 px wide, opacity about 0.25.
- Yellow vertical gradient: top rim #FFFACA, y 474 #FFF4B3, y 482 #FFED94, y 490 #FFE679, y 498 #FFDF58, y 506 #FFD839, y 510 #FFD52E, bottom rim #E4B51C.
- Blue vertical gradient: top rim #BFE6FF, y 474 #A3D5F0, y 482 #8ACBF1, y 490 #71C0F2, y 498 #4AB2EF, y 506 #2DA8F0, y 510 #23A1F0, bottom rim #178AD7.

### Entrance animations (m unless marked)
| element | keyframes |
|---|---|
| background foam | opacity 0 at 172.24, 0.30 at 172.44, 0.53 at 172.72, 0.70 at 172.84, 0.84 at 173.00, 0.96 at 173.20, 1 at 173.36. No movement |
| glow behind the logo | soft neutral-grey radial glow, centre about (200,170), radius about 200, adds about 14 levels (of 255). Fades in as the logo lands (172.60 to 172.76, peak about 18), settles to 14 by 173.0, holds to 174.60, fades out linearly to about 0 at 175.20 |
| divider | drawn from the left; its right end is at x: 54 at 172.52, 127 at 172.60, 244 at 172.68, 379 at 172.76, 532 at 172.84, 694 at 172.92, 860 at 173.00, 1010 at 173.08, 1135 at 173.16, 1232 at 173.24, 1258 at 173.32. The leading end is a soft fade of about 60 px |
| `SampleWiz`, `Jordan Rudess`, call to action, inset | hard cut in, all at 172.76, at full opacity and final position; the inset is already playing |
| web address | fade in place: 0 at 172.60, 0.14 at 172.68, 0.24 at 172.76, 0.38 at 172.84, 0.52 at 172.92, 0.60 at 173.00, 0.73 at 173.08, 0.87 at 173.16, 1 at 173.26 |
| Subscribe | fade in place: 0 at 172.74, 0.07 at 172.80, 0.24 at 172.88, 0.45 at 172.96, 0.68 at 173.04, 0.88 at 173.12, 1 at 173.22 |
| Visit our channel | fade in place: 0 at 172.92, 0.10 at 173.04, 0.23 at 173.12, 0.41 at 173.20, 0.60 at 173.28, 0.78 at 173.36, 0.91 at 173.44, 1 at 173.56 |
| triangle 1 | grows from the midpoint of its top edge (715,352), top edge fixed, by equal scaling: 0 at 174.62, 0.38 at 174.68, 0.65 at 174.72, 0.85 at 174.76, 0.95 at 174.80, 1 at 174.84 |
| triangle 2 | the same, 0.12 s later: 0 at 174.74, 0.35 at 174.80, 0.60 at 174.84, 0.78 at 174.88, 1 at 174.94 |

No element slides, bounces or rotates. Nothing on the card reacts or blinks.

### Later changes in shot 132
- 175.20 s to the end: everything outside the inset is static (measured; what remains is compression noise, for example a tiny step at about 178 s).
- The inset keeps playing. The app inside it goes from blue to magenta between about 191.2 and 191.6 s.
- No fade-out: the card is at full brightness in the last frame (196.7 s) and the video ends at about 196.77 s.
