#include "Film/Sets/JordanStudio.h"

#include "Film/Core/Take.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <EACPModels/Animation/Hierarchy.h>
#include <EACPModels/Scene/SceneBuilding.h>

#include <NanoTest/NanoTest.h>

#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;

namespace
{
struct BuiltStudio
{
    StageBuilder builder;
    Sets::JordanStudioParts parts;
    EACPModels::Vector<EACPModels::Mat4> worlds;
    double seconds = 0.0;
};

BuiltStudio& builtStudio()
{
    static auto studio = []
    {
        auto built = BuiltStudio {};
        auto start = std::chrono::steady_clock::now();
        built.parts = Sets::addJordanStudio(built.builder);
        auto taken = std::chrono::steady_clock::now() - start;
        built.seconds = std::chrono::duration<double>(taken).count();
        built.worlds = EACPModels::worldMatrices(built.builder.getModel());
        return built;
    }();
    return studio;
}

EACPModels::Vector<Sets::StudioAnchor> anchorsOf(const Sets::JordanStudioParts& parts)
{
    return {parts.workstationZone,
            parts.workstationKneelZone,
            parts.floorZone,
            parts.synthZone,
            parts.deskZone,
            parts.carpetZone,
            parts.workstation,
            parts.synth,
            parts.tabletOnWorkstation,
            parts.tabletOnLap,
            parts.tabletOnSynthKeys,
            parts.tabletOnDeskKeys};
}

bool isNear(const Vec3& a, const Vec3& b, float distance)
{
    return length(a - b) < distance;
}
} // namespace

auto studioHandles = test("JordanStudio/partsAreValid") = []
{
    const auto& parts = builtStudio().parts;

    for (auto node: {parts.root,
                     parts.cupboardDoor,
                     parts.seat,
                     parts.synthStool,
                     parts.monitor})
        check(node.isValid());

    for (const auto& anchor: anchorsOf(parts))
        check(anchor.node.isValid());
};

// The greenery hangs a little behind the back wall; nothing else is outside.
auto studioSize = test("JordanStudio/fillsTheStatedSize") = []
{
    auto bounds = EACPModels::sceneBounds(builtStudio().builder.getModel());
    auto half = Sets::jordanStudioSize * 0.5f;
    check(isNear(bounds.minimum, {-half.x, 0.f, -half.z}, 0.2f));
    check(isNear(bounds.maximum, {half.x, Sets::jordanStudioSize.y, half.z}, 0.2f));
};

auto studioAnchors = test("JordanStudio/anchorsStandWhereTheySay") = []
{
    auto& studio = builtStudio();
    auto half = Sets::jordanStudioSize * 0.5f;

    for (const auto& anchor: anchorsOf(studio.parts))
    {
        const auto& world = studio.worlds[anchor.node.index];
        auto origin = transformPoint(world, Vec3 {});
        auto ahead = transformPoint(world, Vec3 {0.f, 0.f, 1.f}) - origin;
        auto turn = anchor.facing * 3.14159265f / 180.f;
        check(isNear(origin, anchor.position, 1e-4f));
        check(isNear(ahead, {std::sin(turn), 0.f, std::cos(turn)}, 1e-4f));
        check(std::abs(origin.x) < half.x && std::abs(origin.z) < half.z);
    }
};

// Each performer looks at his instrument, and it at him.
auto studioFacing = test("JordanStudio/performersFaceTheirInstruments") = []
{
    const auto& parts = builtStudio().parts;

    auto faces = [](const Sets::StudioAnchor& from, const Sets::StudioAnchor& to)
    {
        auto turn = from.facing * 3.14159265f / 180.f;
        auto way = to.position - from.position;
        return way.x * std::sin(turn) + way.z * std::cos(turn) > 0.f;
    };

    check(faces(parts.workstationZone, parts.workstation));
    check(faces(parts.workstation, parts.workstationZone));
    check(faces(parts.workstationKneelZone, parts.workstation));
    check(faces(parts.synthZone, parts.synth));
    check(faces(parts.synth, parts.synthZone));
    check(faces(parts.deskZone, parts.tabletOnDeskKeys));
    check(faces(parts.floorZone, parts.tabletOnLap));
};

auto studioBudget = test("JordanStudio/staysUnderTheTriangleBudget") = []
{
    auto& studio = builtStudio();
    const auto& model = studio.builder.getModel();
    auto triangles = 0;
    auto meshes = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
        {
            ++meshes;

            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                triangles += Shapes::triangleCount(primitive);
        }

    std::printf("Jordan's studio: %d triangles, %d mesh nodes, built in %.2f s\n",
                triangles,
                meshes,
                studio.seconds);
    check(triangles > 50000);
    check(triangles < 400000);
};

auto studioTakes = test("JordanStudio/takesAreRegistered") = []
{
    for (const auto* id: {"sets/jordan-studio-wide-a",
                          "sets/jordan-studio-wide-b",
                          "sets/jordan-studio-shelves",
                          "sets/jordan-studio-profile"})
        check(findTake(id) != nullptr);
};
