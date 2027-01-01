# Hands

`Film/Characters/Hand.h` builds a hand, `HandPose.h` poses it (no meshes: joints, grips,
fingertips). Namespace `Avenger::Characters`. Gallery: stage `characters/hands`. On a whole figure use
the helpers in `characters.md` instead of `addHand` and the wrist sums below.

```cpp
auto hand = addHand(builder, {.side = HandSide::Left, .tone = Materials::skinTan}, wristNode);
applyHandPose(pose, hand, keyboardHand(hand.skeleton, {.pressed = {0, 1, 0, 1, 0}}));
```

## Attachment

Origin: the middle of the wrist. +Z runs along the forearm to the fingers, +Y is the back of the
hand, the palm faces -Y. The thumb is at +X on a right hand, -X on a left one. Under a wrist node
with the figure's axes the hand reaches forward, palm down.

The wrist's section is an ellipse of 0.054 x 0.038 m, and the hand ends there in a dome that is
round about the bending axis, as the forearm's end is: so a bent wrist shows no edge. Turn the wrist
node with the body; `HandPose::wristBend` and `wristTilt` come on top.

On a figure, `WristSkin.cpp` cuts hand and forearm short and joins them with one skinned mesh, so no
edge runs across a bent wrist. It is built as a speck, as a shirt's shoulders are (`characters-body.md`);
a rigid core stands in for it in traced light. A finger's root takes the palm's colour and normals.

## Options

`side`, `size` (0.19 m, wrist to middle fingertip), `thickness` of the fingers (1), `tone`,
`nailLength` (metres past the fingertip), `boniness` (knuckles, tendons, lean fingers) and `veins`,
both 0 to 1; on a figure `handBoniness` and `handVeins`, set per person in `castFigure`. About 25,000
triangles: modelled with four times as many, then `lightened`. The same options in one stage share
meshes.

Knuckle heads, dips and lean fingers are geometry (`Hand.cpp`); tendons, veins, creases, nail folds
and pores are one 2048 px picture set per boniness and vein strength (`HandDetail.cpp`), in which
every part has a chart: a new part needs one too.

## Joints

`HandParts`: `root` (wrist; hang held things here), `palmEdge` (folds with `cup`), `thumbWeb`
(follows the thumb by itself), `fingers[finger][0..2]`, `skeleton` (the measures).

`HandPose`, in degrees: per finger `curl[3]` (positive closes) and `spread` (towards the thumb);
thumb `opposition` (0 beside the palm, 90 facing the fingers), `spread`, `curl[3]`; `cup`.

**Poses have no left or right**: the same pose on the other hand is its mirror image. Mirror a
place (a wrist, a prop) with `mirroredPlace`. `blended(a, b, amount)` goes between two poses.

## Poses

- `relaxedHand()`, `fistHand()`, `openHand(amount)`
- `flatHand()`: on a surface `flatHandHeight(skeleton)` under the wrist
- `pointingHand(press, finger)`: a tap is `press` 0 to 1; get the height from `fingertip`
- `keyboardHand(skeleton, {pressed, keySpacing, keyTravel})`: tips on keys
  `keyboardHandHeight(skeleton)` under the wrist; `pressed` 1 down, 0 resting, below 0 lifted
- `frettingHand(skeleton, {{string, along, press} x 4}, neck)`, string 1 nearest the palm;
  `barreHand(skeleton, {3 others}, neck)`. The thumb goes behind the neck
- `pickHand(skeleton)`, `pluckingHand(index, middle)`: 0 ready, 1 pulled through; alternate them
- `stickHand(skeleton)`, `tabletHand(skeleton, thickness)`

## Holding things

`neckInHand`, `pickInHand`, `stickInHand(skeleton, rock)`, `tabletInHand` give the thing's frame in
wrist space; the header says which way each frame faces. Two ways to use one:

- The hand leads: add the thing under `hand.root` at that frame. For a stick, `place` it every
  frame with a new `rock` (degrees the tip is raised).
- The thing leads: `wristHolding(thingFrame, neckInHand(skeleton, neck))` is where the wrist goes.
  Feed that to the arm.

## Fingertips

- `fingertip(skeleton, pose, finger)`: the pad's `position` and `normal`, and the tip as a ball
  (`centre`, `radius`), in wrist space.
- `reachWith(skeleton, from, finger, target, surfaceNormal)`: `from` with that finger curled and
  spread onto the target; `miss` is what it falls short by. With a normal (out of the key or
  string) the finger rests on the surface; without, the pad's middle goes to the point. Exact for
  fingers, iterated for the thumb; stateless, so call it each frame with the same `from`.
- A finger's limits: 32 degrees sideways, -35 to 95 at the knuckle. Move the wrist for more.
- `pointOnFinger(...)`: any point on a finger's part.

## Gallery

Takes `characters/hands-wide`, `-keys`, `-fret`, `-stick`, `-tap`. Front row to back, left to
right: relaxed, flat, keys, pointing; fretting (right hand: barre), pick, plucking, stick; fist,
open, tablet. They move with time.
