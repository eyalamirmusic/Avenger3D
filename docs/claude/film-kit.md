# Film kit: stages and takes

A **stage** is one room with its performer, instrument, props and lights, in code. A **take** is
one camera setup on a stage, with its look. Both register themselves by string id from their own
.cpp: add files, edit nothing. Ids look like `drum-booth/drummer` (room/performer) and
`drummer/overhead` (performer/shot).

## A stage

```cpp
#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"

#include <cmath>

namespace Avenger
{
namespace
{
class DrumBooth final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto wood = builder.material("Wood", {0.35f, 0.2f, 0.1f}, 0.6f); // colour, roughness
        builder.add("Floor", makeFloor(4.f, 4.f), wood);

        arm = builder.group("Arm", at({0.3f, 1.4f, 0.f}));
        builder.add("Forearm", makeCylinder(0.04f, 0.3f), wood, {}, arm);

        builder.spot({.name = "Key", .intensity = 60.f, .size = 0.2f},
                     {1.f, 2.4f, 2.f}, {0.f, 1.f, 0.f}, 20.f, 35.f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        auto swing = static_cast<float>(std::sin(filmTime * 6.0));
        pose.turn(arm, turnX(30.f * swing));
    }

private:
    NodeHandle arm;
};
} // namespace

AVENGER_STAGE("drum-booth/drummer", DrumBooth)
} // namespace Avenger
```

- `StageBuilder.h`: `group`, `material`, `texture`, `mesh`, `add`, `sun`, `point`, `spot`, `rect`,
  `setEnvironment`; `getModel()` for anything else (skins, instances). Placements are relative to
  the parent, the last argument. Reuse a `mesh()` handle for repeated parts.
- `StagePose`: `turn` (joint), `shift`, `place` (whole local transform), `rest`, `setMorphWeight`.
  Every call starts from the built placements; the last `turn`/`shift`/`place` of a part wins.
  `hide`, `show`, lights and glow: see below.
- `pose()` depends on film time only: no state, no random, no clock.
- `Shapes.h`: `makeBox`, `makeSphere`, `makeFloor`, `makeCylinder` (a cone with `topRadius`).

## A take

In a .cpp of its own, that includes `Film/Core/Take.h`, with the same namespaces as above:

```cpp
CameraPose camera(double)
{
    return {.eye = {0.f, 2.6f, 0.4f}, .target = {0.f, 0.8f, 0.f}, .roll = 8.f,
            .fieldOfView = 45.f, .handheld = 0.5f};
}

Look makeLook()
{
    auto look = Look {};
    look.focus.aperture = 2.f;
    look.grade.contrast = 1.1f;
    return look;
}

AVENGER_TAKE("drummer/overhead", "drum-booth/drummer", camera, makeLook())
```

## Blocking: who stands where, per take

One stage holds a room and everyone who ever appears in it. Each take's blocking runs after the
stage's `pose()`, for its panel alone, and says who is there. The handles come from a header:

```cpp
// LiveRoom.h
struct LiveRoomParts
{
    NodeHandle drummer;
};
const LiveRoomParts& liveRoom();

// LiveRoom.cpp, the function outside the unnamed namespace
LiveRoomParts& parts()
{
    static auto handles = LiveRoomParts {};
    return handles;
}
// in build():  parts().drummer = builder.group("Drummer");
// in pose():   pose.hide(parts().drummer);

const LiveRoomParts& liveRoom()
{
    findStage("live-room"); // builds it the first time
    return parts();
}

// The take's .cpp
void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoom();
    pose.show(room.drummer);
    pose.place(room.drummer, at({0.f, 0.f, -1.f}, turnY(20.f)));
}

AVENGER_TAKE_BLOCKED("drummer/overhead", "live-room", blocking, camera, makeLook())
```

- Let the stage's `pose()` hide every performer and takes `show` theirs: then a performer added
  later does not turn up in older takes.
- `hide` takes a node and all below it out of picture, shadows and traced light, and switches
  lights off. Only `show` undoes it, not below a hidden parent. A skinned mesh hides with its
  own node, not its joints.
- Inside `build()` and `pose()` use `parts()`: `liveRoom()` in `build()` never returns.
- A blocking depends on film time only. Call `liveRoom()` in it, not in a static.
- Example: `Film/Scene/PlaceholderStage.*`, `PlaceholderBlockedTakes.cpp`.

## Lights and glow, per take

Build alternative lights with `.isOn = false` and let takes pick. Each panel lights the shared
stage its own way; what a take leaves alone is as built.

```cpp
// in build():
parts().dayKey = builder.spot({.name = "DayKey", .intensity = 60.f}, eye, target, 20.f, 35.f);
parts().night = builder.group("NightLights"); // a set of lights
builder.point({.name = "Moon", .intensity = 9.f, .isOn = false}, position, parts().night);
parts().tablet = builder.material(std::move(glass)); // a MaterialHandle

// in a blocking (or pose()):
pose.switchOff(room.dayKey);
pose.switchOn(room.night);                      // a light, or all lights below a group
pose.scaleLight(room.night, 1.5f);              // times the built intensity; 0 is off
pose.setLightColour(room.night, {0.6f, 0.7f, 1.f});
pose.setGlow(room.tablet, {1.f, 0.1f, 0.8f}, 3.f); // colour, strength
pose.scaleGlow(room.lampShade, 0.2f);           // times what was built
```

- A light's handle is its node: move it or its parent, and light and shadows follow.
- **Shadow slots** go to lights that are on, shown, and have `castsShadows`. Shadow maps: 1 sun, 4
  spots, 1 point light, never rects. Traced: 3, rects first (even with `castsShadows` off). Too
  many of a kind: **the last built wins** (among siblings). Off or hidden lights take no slot.
- Glow belongs to the material: everything made of it changes. Give a screen its own.
- When over a third of the room's light changes at once within a shot, the traced average restarts
  by itself: a slightly grainy frame, no trail. Fades and glow do not do that: where a screen
  changes at once, call `pose.lightingCue(filmTime < 63.2 ? 0 : 1)`, or its reflections trail.
- Example: `PlaceholderLitTakes.cpp`.

## Preview (through `box run`, see CLAUDE.md)

    Avenger3D --list
    Avenger3D --still out/a.png --take drummer/overhead --time 12.5
    Avenger3D --still out/b.png --stage drum-booth/drummer --eye 1,1.6,3 --target 0,1,0 --fov 40
    Avenger3D --still out/c.png --take drummer/overhead --crop 0.7,0.4,0.3,0.8

- Size: 1920x1080; a crop's longer side is 1080. One of `--width`, `--height` sets the other.
- Without `--eye`, a stage is seen from the front, just inside its bounds.
- `--moving` plays the 0.8 s before `--time`, to show the trails that a standing still hides.

The tests check every stage and take by themselves: unique ids, a material on every mesh,
winding, a pure `pose()`, a take's stage exists.

## Conventions

- Metres, seconds, Y up, right-handed. **Performers face +Z**, their left hand at +X, the floor at
  y = 0. Cameras in front of them have a larger z.
- Front faces are counter-clockwise from outside; back faces are culled. So a one-sided wall
  facing in can be looked through from outside.
- Angles are degrees; `Light` fields inside EACPModels are radians. Colours are linear.
- Lights shine along their node's -Z; `sun`, `spot` and `rect` aim themselves from a target.
  Intensity: lux for a sun, candela for the rest.
- `roll` turns the camera clockwise seen from behind, so the picture leans left. Straight up or
  down, the top of the picture is the stage's back (-Z).

## Field of view and crops (`Crop.h`)

Every take has a **native 16:9 frame**; `fieldOfView` is that frame's vertical angle. A panel
shows a `CropWindow` of it (`Film/Timeline/CropWindow.h`): `centreX`, `centreY`, `width` and
`height`, 0 to 1 from the top left. `Film::activePanels(t)` gives each panel's as `crop`, ready
for `TakeRenderer::render`. Mirroring and quarter turns belong to the compositor.

`CropMethod::Exact` (default) keeps the native camera and draws the smallest centred frame that
holds the window: a target `cropTargetFor(crop).scale` times the panel's size, of which the panel
shows `.window`. `Reaimed` turns the camera instead: no waste, but the perspective leans.

## Look

| Field | What it does |
| --- | --- |
| `exposure` | light before the tone curve; 2 is a stop up |
| `focus.aperture`, `.distance` | f-number (0 all sharp); metres (0 the camera's target) |
| `grade.contrast/saturation/tint/lift` | on the finished picture; lift milks the blacks |
| `environmentIntensity` | times the stage's own |
| `filmicTone` | ACES curve instead of the neutral one |
| `bloom`, `vignette`, `grain` | 0 is none; vignette and grain are the target's, not the crop's |
| `lighting` | `RayTraced` or `ShadowMaps` |
| `tracedShadows` | soft traced shadows, for still shots (see below) |
| `reflections`, `bouncedLight` | parts of `RayTraced` |
| `occlusionRadius` | metres that surfaces darken each other over |

## Limits

- **Build characters from rigid parts on nodes.** Tracing follows nodes, but sees skinned and
  morphed meshes only in their rest pose; those need `Lighting::ShadowMaps`, or the trick of
  `Film/Characters/ShoulderCloth.cpp`, which keeps a small skin out of traced light.
- Traced light averages 32 frames, so traced shadows trail behind movement. The default takes
  shadows from shadow maps and traces the rest. Set `tracedShadows` only where nothing moves.
- A spot's `size` softens only traced shadows. With shadow maps the library's search for blockers
  leaves whole texels lit, so `TakeRenderer` sets it to 0 there and filters the map more widely.
- Few lights get a shadow: a spot as the key, `castsShadows = false` on fills.
- Asset file names must be unique across `Assets/`: they are bundled without folders.
