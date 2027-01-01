# Characters: heads

```cpp
auto options = castHead(CastMember::Vocalist);              // CastHeads.h
auto head = addHead(builder, options, {}, body.neckTop);    // Head.h
applyFacePose(pose, head, singing(Expression::OpenVowel, loudness)); // FacePose.h
pose.turn(head.root, turnX(12.f));                          // a nod
```

## Attaching

- Origin: the centre of the neck's top, hidden inside the head. +Y up along the neck, face +Z,
  the head's left +X. Chin -0.045, mouth -0.004, eyes 0.067, crown 0.185; 0.155 wide without ears,
  nose tip at z = 0.115.
- The neck: 0.050 to 0.060 in radius, up to y = 0. Its front must stay behind z = 0.064: the open
  mouth ends there. A tapering plug goes down the neck to -0.07, so nods show no gap.
- `NeckFold` (only with `addFigure`) fills the crease between jaw and neck when the head turns up by
  more than 13 degrees or down by more than 11 against the neck, and is hidden otherwise: 1,440
  triangles on the neck's joint, 8 morph targets (`turns`), head and neck melted together. As built it
  has to be inside the neck: traced light sees it so. The weights must add up to 1, or it sinks
  towards that and its edge cuts the skin in teeth. `shareAt()` is where it may swell.
- `strongNeck` (Jordan, with `addFigure`) adds `Nape`: one skin from inside the collar up to the back
  of the skull, 4,320 triangles, skinned to chest, neck and head, with one morph target: rolls of skin
  when the head is thrown back. `NeckFold` then stays in front of it. Whatever varies around it must
  do so in whole waves, or it parts along the spine. `Shirt::neckline` cuts the collar wider for it.
- Give the body's `Materials::skin` the tone `options.skinTone`.
- `bust = true` adds a plain neck and shoulders; leave it off where there is a body.

## Options

- `HeadShape`: factors round 1 (`width jaw chin forehead noseLength noseWidth ears lips mouthWidth
  eyes browRidge tongueGroove`) and amounts from 0 to 1 (`cheeks underChin noseBump occiput softness
  noseSoftness heavyLids lowBrows`: the last four are 0 for all but the singer). `age` 0 to 1: folds.
- More amounts, 0 by default and used by the singer: `folds` (from the nose past the mouth, and the
  cheeks beside them, as the mouth moves), `upperTeeth` (the upper lip bares its teeth as the mouth
  opens, the lower lip covers its own), `openCorners` (the mouth's corners stay up and apart when the
  jaw drops), `crooked` (one side of nose and mouth higher).
- More factors, 1 by default. `noseWings` (how far apart), `noseTip` (width of its ball) and
  `nostrils` (size) are for a nose with `noseSoftness`. `upperLip` and `lowerLip` multiply `lips`;
  `lipBow` is the depth of the upper lip's bow.
- `lashes eyeWhite lipRed`: factors, 1 being the average.
- `HairStyle`: `Bald Shaved Buzz ShortThick ShortSide BigCurls SideFringe Shaggy`. `Bald` is shorn round
  the back and sides, and has a 2048 paint: the back of a head has few texels.
- `FacialHair`: `None Stubble HeavyStubble` (painted), `ShortBeard FullBeard LongGoatee` (modelled).
- `deepEyes` (0 to 1): sockets painted dark, more shade over the eyes. `sparseBrows` (0 to 1): less
  paint under the hairs of the brows. Both 0 for all but the singer.
- `GlassesStyle`: `ThinRectangular ThinRound BlackFrame FineMetal Wraparound`. `FineMetal` (the
  singer) finds its distance from the skin by itself (`FineLens`).
  - Its lens is a thin blended *mirror*: blending fades highlights with the rest, so a blended
    dielectric shows no reflection at all. Its normals lean up and down more than the glass, to
    catch the lamps along the upper edge.
  - Its wire has `transmission` 0.5, which on metal changes nothing but that it casts no shadow. The
    nine samples of a shadow map lie `ShadowSettings::filterStep` texels apart: whatever is thinner
    than that space throws three lines instead of one soft one. The same trick helps other wires.
  - Meshes thinner than 0.3 mm or so need "Eye" in their name, or `lightened` spoils them.
- `HeadphoneStyle`: `SilverRing AllBlack`; `HeadphoneWear`: `OnEars OneEarOff RoundNeck`;
  `HeadphoneCable`: `LeftCup RightCupBareWires`. `cableRoundHead`, `cheekMoles`, `earStud`.
- `castHead(member, variant)`: `Jordan Vocalist Keys Drummer Guitarist Bassist SecondMan`; variants
  `Usual NoHeadphones Headphones Glasses Sunglasses SunglassesAndCable`.
- `moreAccessories`: other glasses and headphones on one head; `showAccessories(pose, head, i)`
  picks, 0 being the options' own. `collar`: what headphones round the neck hang from.

## The face

`FacePose`: `jawOpen mouthWide mouthRound smile upperLipRaise lowerLipDrop teethBared strain` (0 to 1, `jawOpen` to 1.35 in a long scream), `brows[2]`
(-1 frown to 1), `lids[2]` (1 shut, -0.3 wide), `gaze` in degrees (left, up). Side 0 is the head's
left. `blend(a, b, t)`, `added(base, extra)`, `blinkAt(seconds)`.

`expression(...)`: `Neutral`; sung `OpenVowel MidVowel ClosedVowel RoundVowel PursedVowel
LipConsonant TeethConsonant`; `Scream Snarl Smile Laugh Concentration EyesClosed Stare`.
`singing(sound, loudness)` scales a sound with the voice. `Strain` is the effort of a shout without a
mouth: knit brows, narrow eyes, cheeks up. Put it on a sung mouth with `added()`. `Scream` and
`Snarl` have no `strain`: other players' takes use them as they are.

Lids at rest already cover the top of the iris (`relaxed()` in Head.cpp), and `lids` closes them from
there: over about 0.3 looks sleepy. A glare is low brows over open eyes, not narrow lids.

`addEyes` (Eye.h, called by `addHead`): each eye is a white, an iris dish and a clear cornea that turn
together (`HeadParts::eyes`). A shade under the upper lid, a wet line on the lower one and the pink
inner corner follow the lids. The cornea stands out by `corneaBulge`; lids must clear it.

## How it works

- `HeadSurface::point(spot, FaceShape)` is the skin as a function; every mesh and morph target is
  made from it. Change features in `sculpted()`, `noseDepth()`, `sectionAt()`; colours in
  `paintAt()` (Head.cpp).
- The skin is morphed; eyes, jaw with lower teeth and tongue, ears and all that is worn are rigid.
- Each row of teeth is one closed band with shaded seams, darker at the sides and behind (vertex
  colours): separate teeth look like fangs from below. The lips thin out and lie on the teeth as the
  jaw opens; that is in the `jaw` shape.
- `blush` scales the red in the paint and the skin's grazing glow; `skinShine` the highlights.
- The renderer adds at most **8 morph targets** to a mesh, and all 8 are in use, so the face is three meshes: lower, and
  upper left and right. Along their seams (`faceSplit`, and x = 0 above it) shapes of one side only
  must not move the skin; a test checks it.
- Traced light sees morphed meshes as built. So the skin is built 2.5 mm smaller with its lips
  apart, and target 0, always at weight 1, brings it to its real place: no moving part is ever
  inside its own traced copy. Do not set that weight to 0.
- Hair on the face follows the skin at its root: `Rooted`, `joinedOnFace`, `addOnFace`.
- `BigCurls` is a mop: a dark, lumpy inside (`mopPoint` is its outline: change volume and how low
  it hangs there) under some 2,500 small ribbon curls (`makeRibbon`). Their normals are the mop's,
  not their own, and the material has almost no highlight: that is what makes it look soft.
- `ShortThick` is smooth: ribbons lying on a cap (`makeNeatHair`; `neatSides` and `neatTop` are its
  thickness), with a low `spread` in `makeRibbon`. Thick `makeLock` locks look like scales from above.
- `SideFringe` (the singer) is longish, wavy hair from a parting (`partingX`) on a dark cap. It goes
  by locks (`Lock`, `followLock`): ribbons round one middle line that gather at the tip and are shaded
  as round; what varies from ribbon to ribbon only looks like noise. `straightEnds` is how low it hangs
  all round, `straightDepth` its volume (pressed under a headphone's band and cups), `straightFlow`
  its direction. `makeFringe` lays locks over the forehead, first across, then down: straight down
  they look like spikes. A test keeps them off his eyes. `HairStrays` are single hairs and the thin
  locks that fall over brow and glasses.
- `Shaggy` (the second man) is wavy ribbons tossed back off the forehead (`makeTossedHair`; `tossedFlow`
  is its direction, `tossedDepth` its volume). `FullBeard` is thousands of flat hairs, three triangles
  each. A test keeps the hair above his brows.
- `LongGoatee` is ribbons on a dark inside, outlined by `goateePoint`. It is stiff and hangs forward
  on purpose: straight down, it would sink into the chest when the head bends.
- `normalize()` gives zero for vectors under 1e-6: scale cross products of millimetres first.

Cost: 52,000 (drummer) to 81,000 triangles (keyboard player, 39,000 of them hair;
`Figure/staysInTheTriangleBudget` allows 82,000), of which the skin is 29,000; all but the
skin is `lightened`. A 1024 x 1024 paint texture per head; the sculpted one has more.

## The sculpted head

- Its skin, moles, shine and resting lids: `characters-skin.md`.
- `HeadShape::sculpted` (on for the singer only) takes his hand-placed cage (`CageFace.h`) for the
  skin. `HeadSurface` then answers `point`, `normal`, `lipHeight`, `mouthHalfWidth` and `pushedOut`
  from `CageSurface`; hair, brows, eyes, paint, `NeckFold` and `Nape` ask the same questions as ever.
- Every point of the subdivided cage gets the `SkinSpot` it stands for (`giveSpots`): the lids' edges
  are at `eyeLine`, the lips meet at `mouthLine`, the jaw's edge is `jawLine`. Paint goes by spots.
- Insides of nostrils and lids are dark by vertex colours (`colourOf`), not by paint. The mouth's are
  a mesh of their own, `FaceMouthLining`, from halfway behind the lips (`Corner::depth`), coloured by
  `liningAt()`: the skin's relief and coat are stretched there and shone as pale stripes.
- The mouth's `Throat` ring is at z = 69: at 58 the top of `NeckSkin` came through it as a brown,
  grainy block once he turned his head up or down. Keep it in front of the neck.
- `settle()` evens out the jaw's underside and draws the nape into the neck; `neckShare()` fades paint
  and normals into the neck's. The cage itself is not changed.
- His proportions are in `refine()`, not in the cage: `proportioned()` (long chin, narrow cheeks and
  nose) and `smallerEye()`. The mouth and its teeth are `CageSurface::mouthDrop` below `mouthLine`.
  The moves of the lids are scaled with the eyes. Beyond the lids a move must stay linear, or the
  face's three meshes part (`CageFace/partsStayTogetherInEveryPose`).
- `CageSurface::shaped()` adds the moves of `CageShapes` to it and keeps every shape asked for. Change
  an expression in the tables there. `part` (what traced light sees) is a mix of three of them.
- Its lower mesh has a target for `FacePose::teethBared` (both rows, jaw all but shut; other heads
  ignore it) in the place of `strain`, which `applyFacePose` makes of wide and smile there.
- The jaw turns by `cageJawDegrees` (15), not 23: the same `jawOpen` opens less, and shouts want 1 or
  more. The lids are pushed off the cornea in every shape (`offTheEye`).
- Gallery `characters/cage-head`: takes `-front -three-quarter -profile -below -ear -jaw -close
  -before`. Its `--time` picks a face: 1 half a blink, 2 shut, 3 a shout, 4 teeth, 5 "oo".

Gallery `characters/heads`: takes `characters/heads-wide`, `-cast`, `-singer-front`,
`-singer-profile`, `-singer-mouth`. Expressions stand above the cast, variants below.
