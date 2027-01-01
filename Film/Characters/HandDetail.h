#pragma once

#include "Film/Characters/HandPose.h"
#include "Film/Kit/Materials/Body.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <functional>

// The fine relief of a hand's skin: tendons, veins, the creases over and under
// the joints, the folds round the nails and the lines of the palm, on top of the
// pores. All parts of a hand share one set of pictures, in which each part has a
// chart of its own; hands of every size, side and thickness share it too.
namespace Avenger::Characters
{
struct HandDetailSettings
{
    // 0 is a child's hand, 1 a thin man's.
    float boniness = 0.5f;

    // 0 shows no veins, 1 those of a warm, lean hand.
    float veins = 0.4f;
};

// The pieces of skin with a chart each: the three parts of every finger, thumb
// first, then the palm with its folding edge, and the web of the thumb.
constexpr int handChart(size_t finger, size_t part)
{
    return static_cast<int>(3 * finger + part);
}

inline constexpr auto palmChart = 15;
inline constexpr auto webChart = 16;

// Gives a part its texture coordinates in the hand's pictures. `toChart` brings
// its points to a right hand of 0.19 m with fingers of thickness 1, in the
// part's own space, or in wrist space for the palm.
EACPModels::Primitive withHandUvs(EACPModels::Primitive mesh,
                                  int chart,
                                  const std::function<Vec3(const Vec3&)>& toChart);

// Skin that needs withHandUvs().
EACPModels::Material handSkin(StageBuilder& builder,
                              const Materials::SkinSettings& skin,
                              const HandDetailSettings& detail);

// Where the nail lies on a finger's last part.
struct NailOutline
{
    float root = 0.f;
    float edge = 0.f;
    float halfWidth = 0.f;
};

NailOutline nailOutline(const HandSkeleton::Digit& digit, bool isThumb);
} // namespace Avenger::Characters
