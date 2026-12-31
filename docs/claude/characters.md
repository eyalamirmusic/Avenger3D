# Characters: whole figures

`#include "Film/Characters/Figure.h"`, namespace `Avenger::Characters`: a clothed body with a head
and hands, posed as one. `Film/Scene/FigureGallery.cpp` has worked examples (stage
`characters/figure`). Details: `characters-body.md`, `characters-hands.md`, `characters-heads.md`.

```cpp
// build()
auto options = FigureOptions {.shape = {.height = 1.72f, .build = 0.4f},
                              .head = castHead(CastMember::Vocalist)}; // skin tone for all
options.outfits = {firstOutfit, secondOutfit};
options.head.moreAccessories = {{.glasses = GlassesStyle::ThinRectangular}}; // headphones off
singer = addFigure(builder, options);

// pose() or a blocking
auto pose = seatAt(singer, {.seat = {0.f, 0.47f, -1.f}, .facing = 20.f, .lean = 12.f});
lookAt(singer, pose, tabletMiddle);
pose.hand(Side::Right) = pointingHand(press);
touchWith(singer, pose, Side::Right, Finger::Index, button, {0.f, -1.f, 0.f});
pose.face = singing(Expression::OpenVowel, loudness);
pose.outfit = 1;
applyFigurePose(stage, singer, pose);
```

`FigurePose`: `place` (the floor under the pelvis), `body`, `face`, `left`, `right` (`hand(side)`),
`outfit`, `accessories`. `blend(from, to, amount)` goes between two. Hide a person with
`stage.hide(figure.root)`. One figure is 160,000 to 220,000 triangles: build a performer once per
room, never once per outfit.

## The cast

`Film/Characters/Cast.h`: `castFigure(member)` is a person of the film with all they wear.
```cpp
singer = addFigure(builder, castFigure(CastMember::Vocalist));
dress(pose, CastMember::Vocalist, "red");                    // in a FigurePose
dress(stage, singer, CastMember::Vocalist, "navy", "none");  // or after it, in a blocking
```
Outfits (first is index 0) and accessories (bold: what `dress` picks when none are named):
- `Jordan`: `brown-print`; **`headphones`** `none` `headphones-glasses`
- `Vocalist`: `green-check` `red` `navy`; **`headphones`** `none` `round-neck` (glasses always)
- `Keys`: `blue-print`; `SecondMan`: `charcoal-flag`; both **`none`**
- `Drummer`: `black-slogan` `blue-plain` `feet-only`; **`headphones`** `none` `round-neck`
- `Guitarist`: `emblem-shorts` (**`headphones`**), `emblem-long` `blue-tartan` (**`none`**)
- `Bassist`: `green-comic` (**`none`**), `green-comic-cable` (**`sunglasses-cable`**); `sunglasses`

Unknown names throw. Prints are in `CastPrints.cpp`: our own designs, never the footage's. Gallery:
takes `characters/cast-wide`, `-faces`, `-jordan` ... `-second-man`.

## Outfits and accessories

- `FigureOptions::outfits`: all are built, a pose shows one. Trousers and shoes equal to an earlier
  outfit's are shared, so another shirt costs a shirt. `HeadOptions` itself is accessory set 0,
  `moreAccessories` are 1 and up (`accessoriesOf(headOptions)` gives set 0 to start from).
- As built everything shows at once: `applyFigurePose` picks from the pose. A take picks others
  with `showOutfit(stage, figure, i)` and `showAccessories(stage, figure, i)` afterwards.

## Helpers

Points, directions and placements are the stage's, so a figure's parent must be a plain group with
no placement. No state, steady for steady targets. Order: place, look, then hands.

- `standAt(figure, {position, facing, options, lean, leftFoot, rightFoot})`,
  `seatAt(figure, {seat, facing, lean, floorHeight, feetForward, kneesApart, leftFoot, rightFoot})`:
  a new pose. `seat` is on the seat's surface. A `FootPlace` (`position`, `toesOut`, `heelUp`) is
  under the ball of the foot, for pedals. `poseAt(position, facing, body)` for `kneel` and others.
- `lookAt(figure, pose, point, {chest, head})`: chest, head, and the eyes for the rest.
- `touchWith(figure, pose, side, finger, point, palm, arm)`: moves the arm until that fingertip
  touches the point; `palm` is where the palm faces. Set the hand's pose first. Gives the miss in
  metres. `bendFingerTo(figure, pose, side, finger, point, normal)`: the other fingers of a chord.
- `holdAt(figure, pose, side, object, inHand, arm)`: the hand to a neck, stick, tablet;
  `inHand` from `neckInHand(figure.hand(side).skeleton)` and the like.
- `heldIn(figure, pose, side, inHand)`: where a held thing is, for `stage.place(node, ...)` of a
  node without a parent.
- `pointsOf(figure, pose)`: `mouth`, `eyes`, `shoulderTops`, `lap`, `soles`; `fingertipOf(...)`.
- `arm` is `ArmOptions`: `fingers` (where they point), `elbowRaise`, `elbowHint`, `collar`.

The arm is about 0.54 m from shoulder to wrist; the miss grows beyond that: lean, or move the seat.
Wrists turn up to 80 degrees; more gives way on the palm's direction, not on the fingertip's place.

## Triangles

`lightened(mesh, share, farthest)` (`Lighten.h`) drops what the form does not need, within
`farthest` metres. Model finely, then lighten; the face's skin and the nails are left as made.
