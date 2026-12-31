# Bodies: clothes, poses, IK

A clothed figure from the neck down without hands, of rigid parts on joints: use `addFigure`
(`characters.md`) for a whole person. `#include "Film/Characters/Body.h"`, namespace
`Avenger::Characters`. `BodyGallery.cpp` (take `characters/bodies-wide`) has five examples.

```cpp
// build()
auto options = BodyOptions {.shape = {.height = 1.78f, .build = -0.5f}, .skin = Materials::skinOlive};
options.outfit.shirt.front = ShirtPrint {canvas, {0.28f, 0.34f}}; // metres
options.placement = at({0.f, 0.f, -0.6f});
body = addBody(builder, options);

// pose()
auto pose = sit(body.skeleton, {.seatHeight = 0.46f, .lean = 15.f});
reachWrist(body.skeleton, pose, Side::Left,
           {.position = {0.2f, 0.83f, 0.4f}, .rotation = handTurn({0, 0, 1}, {0, -1, 0})});
aimAtPoint(body.skeleton, pose, {0.f, 0.8f, 0.6f});
applyPose(stage, body, pose);
```

**Root space** (all targets): the floor under the pelvis at the origin, facing +Z, the figure's
left at +X. It moves with `placement`; the figure's helpers convert.

## Options

- `BodyShape`: `height`, `build` (-1 thin to 1 heavy), factors `shoulderWidth`, `hipWidth`,
  `armLength`, `legLength`.
- `Shirt`: `colour`, `fit`, `sleeve`, `length`, `front` and `back` `ShirtPrint` (`size`, `drop`,
  `shift`; `PrintFinish::Cloth` hard-edged ink, `Decal` may fade out). Folds flatten under a print.
- `Trousers`: `cloth` `Denim Camouflage Plain Tartan`, `isShorts`, `hasCargoPockets`, `wash`, `fit`.
- `Shoes`: `Trainers`, `Sandals`, `Bare`; `socks`, `hasBands`. `wristThing`: `Band`, `Watch`.
- `moreOutfits`: `showOutfit` picks one; `BodyParts::outfits` has each one's nodes, with the legs
  and feet it leaves bare.

## Attaching

At 1.75 m, standing. Both nodes are joints: the pose turns them.
- `neckTop`: (0, 1.52, -0.004), +Y up the neck, +Z where the face looks.
- `wrists.left/right`: +Z to the fingers, -Y out of the palm, the thumb at -X on the left hand
  and +X on the right. On a hanging arm the palm faces the thigh.
- Anchors: `shoulderTops` (straps), `hips`, `lap` (follows the thighs), `seat`, `knees`, `ankles`,
  `balls` (the sole on a pedal).

## Poses (`BodyPose.h`)

- `Pose`: `pelvis` and a `Quat` per `Joint` (`pose[Joint::Chest]`), none turned is standing to
  attention. Limbs run along -Y: `turnX(-90)` lifts one to the front. Elbows bend with
  `turnX(-d)`, knees `turnX(d)`. `on(side, Joint::LeftHand)` picks the side.
- `stand sit kneel sitCrossLegged lieBack`, each with options; `leanTorso(pose, forward, left, twist)`
  adds; `blend`, `mirrored`. `placementsOf(skeleton, pose)` gives every joint in root space.
- Heights are of the surface sat on; the pelvis is over the origin, so put the seat there.

## IK (`BodyIK.h`)

Call after the torso is posed, once per limb and pose (the shoulder's help adds up otherwise).
No state, well under 0.1 ms a call.
- `reachWrist`: `grip` puts a point of the hand on the target instead of the wrist
  (`{0, -0.02, 0.17}` fingertips); `elbowHint` is a point, `elbowRaise` degrees outwards (prefer
  it: it cannot flip); `collar` 0 to 1.
  Exact to 98.5% of the arm (0.54 m), then eases to a stop. Wrists bend up to 80 degrees exactly.
- `placeFoot`: the sole's point under the ankle; `rotation` flat by default, none keeps the pose's
  ankle and places the ankle itself; `kneeHint`, `kneeOut`.
- `aimAtPoint`: chest a little, then neck and head, replacing their turns. They bow at most about 35
  degrees, where the chin meets the collar: keep to that in poses of your own, or lean the torso.

## Clothes are stacks (`BodySurface.h`)

`Stack` is rounded sections along +Y with `Fold`s; `cutFrom` makes a part of a range, with a dome
at each joint and a hollow `Hem`. Cut neighbours from one stack at the joint and they meet without
a seam. Where a limb twists about its bone the stack must be round. `pictureOn` lays a print 1.2 mm
over the cloth; both are `lightened` by at most 0.3 mm.

A shirt's shoulders (`ShoulderCloth.cpp`) are the one skinned mesh: from the rigid sleeve up and over
onto the rigid chest, which has an opening there (`StackRange::hole`). At both edges it lies on the
surface below (`pointOn`) with that part's full weight, so no edge shows in any pose. The knit
changes direction where a real armhole is sewn. Traced light sees skins as built, not posed, so it is
built as a speck inside the chest that the inverse bind matrices enlarge: it casts shadow maps, but
does not show in traced reflections or occlusion.

Limits: a shirt's hem goes into the thighs of a lap; bent sleeves and trousers make no new folds;
shorts let a sharply bent knee through.
