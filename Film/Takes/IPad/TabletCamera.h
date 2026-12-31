#pragma once

#include "Film/Core/Take.h"
#include "Film/Stages/JordanStudioStage.h"

#include <vector>

// Cameras that were measured on the tablet's picture. They are kept in the
// tablet's own space, so they stay on its keys and buttons wherever the stage
// puts it.
namespace Avenger
{
struct TabletView
{
    Vec3 eye;

    // The point in the middle of the native frame, on the glass: across the
    // picture (x) and down it (z).
    Vec2 aim;

    // As CameraPose::roll, for a tablet that lies level.
    float roll = 0.f;
};

struct TabletViewKey
{
    double time = 0.0;
    TabletView view;
};

// The operator's move through the keys, still before the first and after the last.
TabletView tabletViewAt(const std::vector<TabletViewKey>& keys, double filmTime);

// How a take's tablet differs from one of the stage's places: metres in the
// stage's space, and degrees about each of the tablet's own axes (as one turn,
// the axis times its angle).
struct TabletOffset
{
    Vec3 shift;
    Vec3 turn;
};

TRS offsetTablet(const JordanStudioStage& stage,
                 JordanTabletPlace place,
                 const TabletOffset& offset);

// The view of a tablet that stands at `tablet`, in the stage's space.
CameraPose tabletCamera(const TRS& tablet, const TabletView& view, float fieldOfView);

// Hangs one of the stage's lamps somewhere else for this take. Both are in the
// stage's space.
void moveLamp(StagePose& pose, NodeHandle lamp, const Vec3& from, const Vec3& target);

// A value that goes in straight lines through its keys.
struct LevelKey
{
    double time = 0.0;
    float level = 0.f;
};

float levelAt(const std::vector<LevelKey>& keys, double filmTime);

// One finger on the screen: how far across and how far down it is, in the
// screen's units, and when it is down.
struct TabletTouch
{
    double start = 0.0;
    double end = 0.0;
    Vec2 at;
};

// Lights the keys under the touches of this moment. They are found by where they
// are, as the footage shows them, and not by their number.
void touchScreen(StagePose& pose,
                 const JordanStudioStage& stage,
                 Props::IPadScreen screen,
                 const std::vector<TabletTouch>& touches,
                 double filmTime);
} // namespace Avenger
