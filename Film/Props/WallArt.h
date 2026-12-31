#pragma once

#include "Film/Core/StageBuilder.h"
#include "Film/Kit/Canvas/Canvas.h"

// What hangs behind the singer. Both have their origin in the middle of their
// back, on the wall, and face +Z.
namespace Avenger::Props
{
// Three lines of lettering on dark cloth: yellow broken letters, red broken
// letters, yellow capitals. 2000 pixels wide.
Canvas drawBanner(float aspect = 1.f / 0.9f);

// A city at night across a river. 1500 pixels wide.
Canvas drawSkyline(float aspect = 1.5f);

struct BannerOptions
{
    TRS placement;
    NodeHandle parent;
    Vec2 size {1.f, 0.9f};

    // How deep the folds are, as a factor.
    float creases = 1.f;
};

struct BannerParts
{
    NodeHandle root;
    NodeHandle cloth;
};

// Up to 0.05 deep: it hangs off the wall by its eyelets.
BannerParts addBanner(StageBuilder& builder, const BannerOptions& options = {});

struct FramedPictureOptions
{
    TRS placement;
    NodeHandle parent;

    // The frame's outside.
    Vec2 size {0.62f, 0.44f};
    float border = 0.024f;
};

struct FramedPictureParts
{
    NodeHandle root;
};

// The skyline in a dark wooden frame with a pale mount, 0.022 deep.
FramedPictureParts addFramedSkyline(StageBuilder& builder,
                                    const FramedPictureOptions& options = {});
} // namespace Avenger::Props
