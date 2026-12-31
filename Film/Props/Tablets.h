#pragma once

#include "Film/Core/StageBuilder.h"
#include "Film/Kit/Canvas/Canvas.h"

// Tablets in rubber cases that show painted pictures, on the music stand (put
// one on MusicStandParts::rest) or in a hand.
namespace Avenger::Props
{
enum class TabletArt
{
    // Landscape: a red-haired warrior standing in a burning forest, a hooked
    // blade in each hand.
    Ember,

    // Portrait: a red-haired warrior crouching among violet arches, her curved
    // blade raised, a fallen stone guardian beside her.
    Crouch,

    // Landscape: a pale-haired figure in pink and blue leaping through an
    // electric sky with a very long sword.
    Sky,

    // Landscape: a dark armoured red-haired figure with one great ribbed wing
    // and a blue blade.
    Wing,

    // Landscape: a long-haired figure in white and pale blue robes in a swirl of
    // cloud.
    Mist
};

bool isPortrait(TabletArt art);

// The picture by itself, 1200x900 pixels or 900x1200.
Canvas drawTabletArt(TabletArt art);

struct TabletOptions
{
    // The origin is in the middle of the lower edge of the case, where it rests
    // on a lip or in a hand; the screen faces +Z.
    TRS placement;
    NodeHandle parent;
    TabletArt art = TabletArt::Ember;

    // Of the screen: 1 is a white wall in good light.
    float brightness = 1.3f;
};

struct TabletParts
{
    NodeHandle root;
    NodeHandle screen;

    // Where a hand holds it, on the edge of the case halfway through its
    // thickness: +X out of the edge, the screen facing +Z.
    NodeHandle gripLeft;
    NodeHandle gripRight;
    NodeHandle gripBottom;

    // Outside of the case, as it stands.
    Vec3 size;
};

// 0.262 x 0.21 x 0.017 with its case; upright for a portrait picture.
TabletParts addTablet(StageBuilder& builder, const TabletOptions& options = {});
} // namespace Avenger::Props
