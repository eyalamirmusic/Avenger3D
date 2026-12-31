#pragma once

#include "Film/Characters/Body.h"
#include "Film/Core/Look.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Props/Pedals.h"

#include <initializer_list>

// The stage "pedal-floor": a patch of laminate with one of the guitarist's two
// pedals on it, its cables, and him from the neck down, for the three close-ups
// of a foot on a switch. A stage of its own because the plugs are straight here,
// and because he is barefoot in one of them.
//
// The pedal is at the origin, its switches towards +Z, where he sits facing -Z:
// +X is his right.
namespace Avenger::PedalFloor
{
inline constexpr auto stageId = "pedal-floor";

// The bypass, which all three shots press.
inline constexpr auto pressedSwitch = 1;

struct Shot
{
    Props::PedalKind pedal = Props::PedalKind::Red;
    bool isBarefoot = false;

    // The loose loops at the pedal's left.
    bool hasSpareCable = false;

    // Degrees about +Y that the floor's grain runs off X.
    float grain = 0.f;
};

struct Step
{
    // Where the ball of the foot is, against the pressed switch.
    Vec3 off;

    // Degrees about +Y from facing +Z, and the toes down.
    float yaw = 180.f;
    float toesDown = -9.f;
};

struct Sitter
{
    // Under the hips, and the way he faces.
    Vec3 hips {0.15f, 0.62f, 0.85f};
    float yaw = 180.f;

    // The foot that presses, and where the ball of the other one is.
    Characters::Side side = Characters::Side::Left;
    Vec3 otherFoot {0.42f, 0.f, 0.3f};
};

struct OffKey
{
    double time = 0.0;
    Vec3 off;
};

// Smoothly from each to the next, still before the first and after the last.
Vec3 offAt(std::initializer_list<OffKey> keys, double filmTime);

void useFloor(StagePose& pose, const Shot& shot);
void placeStep(StagePose& pose, const Shot& shot, const Sitter& sitter, const Step& step);

// How far the switch is down, 0 to 1, and the lamp beside it.
void press(StagePose& pose, const Shot& shot, float amount, bool isLit);

// The one lamp with a shadow and the soft light from the other side, both aimed
// at the pedal.
void lightFrom(StagePose& pose,
               const Vec3& key,
               float strength,
               const Vec3& colour,
               float fill);

Look look(float exposure);
} // namespace Avenger::PedalFloor
