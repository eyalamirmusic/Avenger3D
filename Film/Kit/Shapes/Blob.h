#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

#include <functional>

// Organic shapes: heads, torsos, hands, shoes, stuffed things.
namespace Avenger::Shapes
{
struct BlobSettings
{
    // 0 is an ellipsoid, 1 nearly a box: seen from the side, and from above.
    float boxiness = 0.f;
    float boxinessAbove = 0.f;

    // Width and depth at the very top and bottom as a factor of the middle's:
    // a chin is a small bottom, a pear a small top.
    Vec2 top {1.f, 1.f};
    Vec2 bottom {1.f, 1.f};

    // Pushes the top this far, more and more with height: a slouch, a nod.
    Vec3 lean {};

    // Quads along each edge of the cube it is made from; 6 x detail squared
    // x 2 triangles.
    int detail = 20;

    // Any other change, after all of these.
    std::function<Vec3(const Vec3&)> deform {};
};

// One smooth solid centred on the origin. Texture in metres, as on a box.
Primitive blob(const Vec3& size, const BlobSettings& settings = {});

// Several solids that melt into one skin: a head with its nose, ears and jaw, a
// palm with fingers, a shoulder with an arm. Make parts with ball, limb, block.
struct BlendPart
{
    enum class Kind
    {
        Ball,
        Limb,
        Block
    };

    // How widely this part melts into those before it, in metres.
    BlendPart soft(float metres) const;

    // Cut out of those before it, not added: eye sockets, mouths, nostrils.
    BlendPart carved() const;

    Kind kind = Kind::Ball;
    Vec3 a, b;
    Vec3 size;
    float radiusA = 0.f;
    float radiusB = 0.f;
    Quat rotation;
    float softness = -1.f;
    bool carves = false;
};

// `radii` is half the size.
BlendPart ball(const Vec3& centre, const Vec3& radii, const Quat& rotation = {});

// From a to b, round at both ends. radiusB below 0 is the same as radiusA.
BlendPart limb(const Vec3& a, const Vec3& b, float radiusA, float radiusB = -1.f);
BlendPart block(const Vec3& centre,
                const Vec3& size,
                float edge,
                const Quat& rotation = {});

struct BlendSettings
{
    // For parts that do not say their own.
    float softness = 0.02f;

    // The mesh's fineness: triangles grow with its square and build time with
    // its cube. Nothing thinner than two cells survives. Between 1/40 and 1/80
    // of the size is good.
    float cell = 0.006f;
};

// Parts are blended in order. Texture in metres, as on a box; mapPlanar or
// mapCylinder for a painted face.
Primitive blend(const Vector<BlendPart>& parts, const BlendSettings& settings = {});
} // namespace Avenger::Shapes
