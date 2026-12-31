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
- `lashes eyeWhite lipRed`: factors, 1 being the average.
- `HairStyle`: `Bald Shaved Buzz ShortThick ShortSide BigCurls SideFringe Shaggy`. `Bald` is shorn round
  the back and sides, and has a 2048 paint: the back of a head has few texels.
- `FacialHair`: `None Stubble HeavyStubble` (painted), `ShortBeard FullBeard LongGoatee` (modelled).
- `GlassesStyle`: `ThinRectangular ThinRound BlackFrame Wraparound`.
- `HeadphoneStyle`: `SilverRing AllBlack`; `HeadphoneWear`: `OnEars OneEarOff RoundNeck`;
  `HeadphoneCable`: `LeftCup RightCupBareWires`. `cableRoundHead`, `cheekMoles`, `earStud`.
- `castHead(member, variant)`: `Jordan Vocalist Keys Drummer Guitarist Bassist SecondMan`; variants
  `Usual NoHeadphones Headphones Glasses Sunglasses SunglassesAndCable`.
- `moreAccessories`: other glasses and headphones on one head; `showAccessories(pose, head, i)`
  picks, 0 being the options' own. `collar`: what headphones round the neck hang from.

## The face

`FacePose`: `jawOpen mouthWide mouthRound smile upperLipRaise lowerLipDrop strain` (0 to 1, `jawOpen` to 1.35 in a long scream), `brows[2]`
(-1 frown to 1), `lids[2]` (1 shut, -0.3 wide), `gaze` in degrees (left, up). Side 0 is the head's
left. `blend(a, b, t)`, `added(base, extra)`, `blinkAt(seconds)`.

`expression(...)`: `Neutral`; sung `OpenVowel MidVowel ClosedVowel RoundVowel PursedVowel
LipConsonant TeethConsonant`; `Scream Snarl Smile Laugh Concentration EyesClosed Stare`.
`singing(sound, loudness)` scales a sound with the voice. `Strain` is the effort of a shout without a
mouth: knit brows, narrow eyes, cheeks up. Put it on a sung mouth with `added()`. `Scream` and
`Snarl` have no `strain`: other players' takes use them as they are.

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
- `SideFringe` is fine, pointed ribbons from a parting (`partingX`), as one sheet on a dark cap, with
  single stray hairs (`HairStrays`). `straightEnds` is how low it hangs all round, `straightDepth` its
  volume (less under a headphone band), `straightFlow` its direction. `makeFringe` lays locks over the
  forehead, swept to his right. A test keeps it off his eyes.
- `Shaggy` (the second man) is wavy ribbons tossed back off the forehead (`makeTossedHair`; `tossedFlow`
  is its direction, `tossedDepth` its volume). `FullBeard` is thousands of flat hairs, three triangles
  each. A test keeps the hair above his brows.
- `LongGoatee` is ribbons on a dark inside, outlined by `goateePoint`. It is stiff and hangs forward
  on purpose: straight down, it would sink into the chest when the head bends.
- `normalize()` gives zero for vectors under 1e-6: scale cross products of millimetres first.

Cost: 52,000 (drummer) to 81,000 triangles (keyboard player, 39,000 of them hair;
`Figure/staysInTheTriangleBudget` allows 82,000), of which the skin is 29,000; all but the
skin is `lightened`. A 1024 x 1024 paint texture per head.

Gallery `characters/heads`: takes `characters/heads-wide`, `-cast`, `-singer-front`,
`-singer-profile`, `-singer-mouth`. Expressions stand above the cast, variants below.
