#pragma once

#include "Film/Characters/BodyPose.h"
#include "Film/Characters/BodySurface.h"
#include "Film/Kit/Canvas/Canvas.h"

#include <optional>

// What a body wears. Clothes are solids of their own on the body's joints, not
// a layer over skin: only the skin that shows is there.
namespace Avenger::Characters
{
enum class PrintFinish
{
    // Ink in the knit, with hard edges.
    Cloth,

    // The canvas kit's decal: flat, and may fade out.
    Decal
};

struct ShirtPrint
{
    // Clear it to the print's main colour with alpha 0 first.
    Canvas picture;

    // In metres, laid around the body without stretching.
    Vec2 size {0.28f, 0.34f};

    // From the collar down to its upper edge, and from the front's middle
    // towards the wearer's left.
    float drop = 0.09f;
    float shift = 0.f;
    PrintFinish finish = PrintFinish::Cloth;
};

struct Shirt
{
    // Linear.
    Vec3 colour {0.02f, 0.021f, 0.024f};

    // 0 is tight, 1 baggy.
    float fit = 0.45f;

    // Of the upper arm that is covered, 0.3 to 0.95.
    float sleeve = 0.62f;

    // From the hip joints down to the hem, for 1.75 m.
    float length = 0.055f;

    // How much lower, and so wider, the collar is cut; up to 0.02.
    float neckline = 0.f;
    std::optional<ShirtPrint> front;
    std::optional<ShirtPrint> back;
};

enum class TrouserCloth
{
    Denim,
    Camouflage,
    Plain,
    Tartan
};

struct Trousers
{
    TrouserCloth cloth = TrouserCloth::Denim;

    // Knee-length and wide; otherwise long.
    bool isShorts = false;
    bool hasCargoPockets = false;

    // For Plain; Tartan has its own greys, times this.
    Vec3 colour {0.018f, 0.018f, 0.02f};

    // For Denim: 0 dark, 1 pale.
    float wash = 0.35f;
    float fit = 0.4f;
};

enum class ShoeKind
{
    Trainers,
    Sandals,
    Bare
};

struct Shoes
{
    ShoeKind kind = ShoeKind::Trainers;
    Vec3 colour {0.075f, 0.078f, 0.085f};
    Vec3 soleColour {0.42f, 0.42f, 0.4f};

    // Seen under shorts, with two bands, blue and red, when `hasBands`.
    std::optional<Vec3> socks = Vec3 {0.025f, 0.027f, 0.035f};
    bool hasBands = false;
};

enum class WristThing
{
    None,
    Band,
    Watch
};

struct Outfit
{
    Shirt shirt;
    Trousers trousers;
    Shoes shoes;

    // No performer in the film wears one for sure.
    WristThing wristThing = WristThing::None;
    Side wristSide = Side::Left;
    Vec3 wristColour {0.02f, 0.02f, 0.022f};
};

// Where Body.cpp hangs the clothes.
struct OutfitNodes
{
    PerJoint<NodeHandle> joints;

    // At the waist: the part of the shirt over the hips, which applyPose() tips
    // up when the thighs are raised.
    NodeHandle hem;
};

// The nodes that were added, to show and hide them.
struct OutfitParts
{
    Vector<NodeHandle> shirt;
    Vector<NodeHandle> trousers;
    Vector<NodeHandle> shoes;
    Vector<NodeHandle> wristThing;
};

// Whether these would come out the same, so that one can serve for both.
bool haveSameTrousers(const Outfit& a, const Outfit& b);
bool haveSameShoes(const Outfit& a, const Outfit& b);

// The collar's upper edge as a height of the shirt's stack, and a point of the
// shirt at a height near it, from the chest's joint: for the skin that comes out.
float collarEdge(const Shirt& shirt);
Vec3 pointOnShirt(const BodySkeleton& skeleton, const Outfit& outfit, float angle, float y);

// What `ready` has already is taken from there.
OutfitParts addOutfit(StageBuilder& builder,
                      const BodySkeleton& skeleton,
                      const Outfit& outfit,
                      const OutfitNodes& nodes,
                      const OutfitParts& ready = {});

// The hem's node above the pelvis's origin.
Vec3 hemOffset(const BodySkeleton& skeleton);
} // namespace Avenger::Characters
