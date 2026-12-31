#pragma once

#include "Film/Stages/JordanStudioStage.h"

#include <optional>

// The performer of the stage "jordan-studio", in each place he plays at. A take
// asks for one of these poses, refines it, and shows him:
//
//   const auto& stage = jordanStudioStage();
//   auto jordan = jordanOnLowSeat(stage, {.lean = 24.f});
//   auto tablet = lapTablet(stage, jordan);       // also for the take's camera
//   handsOverTablet(stage, jordan, tablet);
//   placeTabletAt(pose, stage, tablet);
//   showJordan(pose, stage, jordan);
//
// A take whose camera was fitted to a tablet that has its own place keeps that
// picture by moving him instead of the tablet:
//
//   auto jordan = underTablet(stage, jordanOnLowSeat(stage), tablet);
//   moveSeatUnder(pose, stage, jordan);
//
// All poses are ready to play, his hands just over the instrument. After a
// change of the body call lookAt() and the hands' helper again. The left hand is
// his own left throughout.
namespace Avenger
{
enum class JordanHead
{
    Headphones,

    // Neither headphones nor glasses: whenever he plays the tablet.
    Bare,

    // Only in jordan/keys-high-side.
    HeadphonesAndGlasses
};

struct JordanOptions
{
    // From where he usually is: metres in the stage's space, and degrees to his
    // left.
    Vec3 shift;
    float turn = 0.f;

    // Degrees to the front, instead of the situation's own.
    std::optional<float> lean;

    // Instead of headphones at the workstation, and nothing elsewhere.
    std::optional<JordanHead> head;
};

// At the workstation, as far from it as its playerPosition says, and 0.14 m above
// the floor, which the footage's framing asks for: for views that end at his
// hips, as all of them do. A shift of {0, -0.14, 0} puts his feet on the floor.
Characters::FigurePose jordanStanding(const JordanStudioStage& stage,
                                      const JordanOptions& options = {});

// At the bass half of the same keys, which are then as high as his chin.
Characters::FigurePose jordanKneeling(const JordanStudioStage& stage,
                                      const JordanOptions& options = {});

// At set.floorZone and at set.carpetZone, the tablet at lapTablet().
Characters::FigurePose jordanOnLowSeat(const JordanStudioStage& stage,
                                       const JordanOptions& options = {});
Characters::FigurePose jordanOnCarpet(const JordanStudioStage& stage,
                                      const JordanOptions& options = {});

// On the low seat pushed towards the desk (moveSeatUnder()), the tablet at
// DeskKeys; and at the synth, the tablet at SynthKeys. There he sits 0.3 m above
// the stool, which shot 074 does not show, because its framing has him that high.
Characters::FigurePose jordanAtDesk(const JordanStudioStage& stage,
                                    const JordanOptions& options = {});
Characters::FigurePose jordanAtSynth(const JordanStudioStage& stage,
                                     const JordanOptions& options = {});

// Behind the dark table, so that a camera on the tablet sees hands and forearms
// alone. There is no seat under him: for close views only.
Characters::FigurePose jordanHandsOnly(const JordanStudioStage& stage,
                                       const JordanOptions& options = {});

// Shows him in this pose, with what it has on his head.
void showJordan(StagePose& pose,
                const JordanStudioStage& stage,
                const Characters::FigurePose& jordan);

// Sets what is on his head in the pose.
void putOnJordan(Characters::FigurePose& jordan, JordanHead head);

// Where the tablet lies on the lap of this pose: its near edge on his thighs, its
// far edge raised by `tilt` degrees from level, or by more where the thighs
// themselves rise to the knees. It follows hips and legs, not hands or back.
TRS lapTablet(const JordanStudioStage& stage,
              const Characters::FigurePose& jordan,
              float tilt = 14.f);

// Moves and turns him over the floor until his lap is under this tablet. The
// height stays: the tablet's own may differ from the lap's.
Characters::FigurePose underTablet(const JordanStudioStage& stage,
                                   Characters::FigurePose jordan,
                                   const TRS& tablet);

// Puts the low seat where he sits.
void moveSeatUnder(StagePose& pose,
                   const JordanStudioStage& stage,
                   const Characters::FigurePose& jordan);

// Shows the tablet at a place of the take's own, without the dark table.
void placeTabletAt(StagePose& pose, const JordanStudioStage& stage, const TRS& tablet);

// Both hands over the glass, the middle fingers `hover` metres above it. Gives
// how far the worse one stays away from there, in metres.
float handsOverTablet(const JordanStudioStage& stage,
                      Characters::FigurePose& jordan,
                      const TRS& tablet,
                      float hover = 0.01f);

// Where the roots of these are: the points in their structs go through
// Characters::combined(place, at(point)).
TRS workstationPlace(const JordanStudioStage& stage);
TRS synthStationPlace(const JordanStudioStage& stage);

struct JordanKeys
{
    // The white keys under the middle fingers; the others go to their
    // neighbours.
    int left = 60;
    int right = 77;
    float hover = 0.004f;

    // Degrees the wrists hang below level hands, for keys as high as his
    // shoulders: jordanKneeling() plays 31 and 50 with 25.
    float tilt = 0.f;
};

// Both hands over the keys of a keyboard whose root is at `place`. Gives how far
// the worse middle finger stays away, in metres.
float handsOverKeys(const JordanStudioStage& stage,
                    Characters::FigurePose& jordan,
                    const Props::KeyboardParts& keyboard,
                    const TRS& place,
                    const JordanKeys& keys = {});
} // namespace Avenger
