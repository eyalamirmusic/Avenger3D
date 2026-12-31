#include "Film/Characters/Lighten.h"

#include <EACPModels/LevelOfDetail/MeshSimplification.h>

#include <algorithm>

namespace Avenger::Characters
{
namespace
{
using EACPModels::Primitive;

// The simplifier may leave a sliver whose corners' normals look the other way,
// which the renderer would cull: leans those normals towards it.
void faceOutwards(Primitive& mesh)
{
    for (int attempt = 0; attempt < 20; ++attempt)
    {
        auto isDone = true;

        for (int i = 0; i + 2 < mesh.indices.size(); i += 3)
        {
            auto corner = [&](int number) -> EACPModels::Vertex&
            { return mesh.vertices[static_cast<int>(mesh.indices[i + number])]; };

            auto face = cross(corner(1).position - corner(0).position,
                              corner(2).position - corner(0).position);
            auto size = length(face);

            if (size < 1e-14f)
                continue;

            face = face / size;
            auto sum = corner(0).normal + corner(1).normal + corner(2).normal;

            if (dot(face, sum) > 0.02f)
                continue;

            isDone = false;

            for (int number = 0; number < 3; ++number)
                corner(number).normal =
                    normalize(corner(number).normal + face * 0.15f);
        }

        if (isDone)
            return;
    }
}
} // namespace

Primitive lightened(Primitive mesh, float share, float farthest)
{
    if (mesh.indices.size() < 3 * 60 || share >= 1.f)
        return mesh;

    auto size = Shapes::boundsOf(mesh).maximum - Shapes::boundsOf(mesh).minimum;
    auto extent = std::max({size.x, size.y, size.z, 1e-4f});
    auto settings = EACPModels::SimplificationSettings {};
    settings.maximumError = farthest / extent;
    auto light = EACPModels::simplifyPrimitive(mesh, share, settings);
    faceOutwards(light);
    return light;
}
} // namespace Avenger::Characters
