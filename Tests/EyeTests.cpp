#include "Film/Characters/CastHeads.h"
#include "Film/Characters/Eye.h"
#include "Film/Characters/FacePose.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
struct MadeHead
{
    explicit MadeHead(CastMember member)
        : options(castHead(member))
        , parts(addHead(builder, options))
    {
    }

    const EACPModels::Primitive& meshOf(int node)
    {
        const auto& model = builder.getModel();
        return model.meshes[model.nodes[node].meshIndex].primitives[0];
    }

    const EACPModels::Primitive& turning(const std::string& name)
    {
        const auto& model = builder.getModel();

        for (auto child: model.nodes[parts.eyes[0].index].children)
            if (model.nodes[child].name == name)
                return meshOf(child);

        return meshOf(parts.eyes[0].index);
    }

    const EACPModels::Primitive& onFace(int side, const std::string& name)
    {
        for (auto node: parts.upperFace[side])
            if (builder.getModel().nodes[node.index].name == name)
                return meshOf(node.index);

        return meshOf(parts.upperFace[side][0].index);
    }

    StageBuilder builder;
    HeadOptions options;
    HeadParts parts;
};

float farthest(const EACPModels::Primitive& mesh)
{
    auto result = 0.f;

    for (const auto& vertex: mesh.vertices)
        result = std::max(result, length(vertex.position));

    return result;
}
} // namespace

// The iris is a dish behind the cornea, and the cornea clears the lids however
// the eye turns, for it is round.
auto eyeHasDepth = test("Eyes/irisLiesBehindAClearCornea") = []
{
    for (auto member: castMembers)
    {
        auto head = MadeHead {member};
        const auto& cornea = head.turning("EyeCornea");
        const auto& iris = head.turning("EyeIris");
        auto radius = HeadSurface {head.options.shape}.eyeRadius();
        auto front = Shapes::boundsOf(cornea).maximum.z;
        check(front - Shapes::boundsOf(iris).maximum.z > 0.0012f);
        check(front > radius && farthest(cornea) < radius + 0.0009f);
        check(farthest(iris) < radius);

        const auto& model = head.builder.getModel();
        auto clear = false;

        for (const auto& material: model.materials)
            clear = clear || (material.name == "EyeCornea" && material.transmission);

        check(clear);
    }
};

// The shade and the tears lie outside the eye, cornea and all, while it blinks.
auto shadeClearsTheEye = test("Eyes/shadeStaysOutsideTheCorneaInABlink") = []
{
    for (auto member: castMembers)
    {
        auto head = MadeHead {member};
        auto surface = HeadSurface {head.options.shape};

        for (auto side: {0, 1})
        {
            const auto& shade = head.onFace(side, "EyeLidShade");
            check(shade.morphTargets.size() == 8);

            // Open, half way to half shut, half shut, three quarters, shut.
            for (auto [half, shut]: {std::pair {0.f, 0.f},
                                     std::pair {0.5f, 0.f},
                                     std::pair {1.f, 0.f},
                                     std::pair {0.5f, 0.5f},
                                     std::pair {0.f, 1.f}})
                for (int i = 0; i < shade.vertices.size(); ++i)
                {
                    auto place = shade.vertices[i].position
                                 + shade.morphTargets[1].positions[i] * half
                                 + shade.morphTargets[2].positions[i] * shut
                                 - surface.eyeCentre(side);

                    // Where the iris can be; the corners are sunk.
                    if (std::abs(place.x) < 0.007f)
                        check(length(place) > surface.eyeRadius() + 0.0005f);
                }
        }
    }
};

auto lidsRest = test("Eyes/upperLidRestsOnTheIrisUnlessWide") = []
{
    for (auto member: castMembers)
    {
        auto head = MadeHead {member};
        auto surface = HeadSurface {head.options.shape};
        const auto& shade = head.onFace(0, "EyeLidShade");
        auto irisTop = surface.eyeRadius() * std::sin(26.5f * 0.0174533f);
        auto top = 0.f;
        auto wide = 0.f;

        for (int i = 0; i < shade.vertices.size(); ++i)
        {
            auto place = shade.vertices[i].position - surface.eyeCentre(0);

            if (std::abs(place.x) > 0.002f)
                continue;

            top = std::max(top, place.y);
            wide = std::max(wide, place.y - 0.6f * shade.morphTargets[1].positions[i].y);
        }

        std::printf("%s: iris to %f, lid at %f, wide %f\n",
                    castName(member),
                    static_cast<double>(irisTop),
                    static_cast<double>(top),
                    static_cast<double>(wide));
        check(top < irisTop - 0.0005f);
        check(top > 0.25f * irisTop);
        check(wide > top + 0.001f);
    }
};
