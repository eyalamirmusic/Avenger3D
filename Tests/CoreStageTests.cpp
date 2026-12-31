#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"

#include <EACPModels/Scene/PunctualLights.h>

#include <NanoTest/NanoTest.h>

#include <filesystem>
#include <iostream>
#include <sstream>

using namespace nano;
using namespace Avenger;

namespace
{
// Triangles that face away from their own normals: the renderer culls them, so
// each is a hole. In square millimetres.
float areaInsideOut(const EACPModels::Mesh& mesh)
{
    auto wrong = 0.f;

    for (const auto& primitive: mesh.primitives)
    {
        if (primitive.topology != EACPModels::Topology::Triangles)
            continue;

        for (int i = 0; i + 2 < primitive.indices.size(); i += 3)
        {
            auto corner = [&](int k) -> const EACPModels::Vertex&
            {
                auto index = static_cast<int>(primitive.indices[i + k]);
                return primitive.vertices[index];
            };

            auto face = cross(corner(1).position - corner(0).position,
                              corner(2).position - corner(0).position);
            auto normal = corner(0).normal + corner(1).normal + corner(2).normal;

            if (dot(face, normal) < 0.f)
                wrong += 0.5e6f * length(face);
        }
    }

    return wrong;
}

// Over the whole stage. A stage beyond the limit says so, and in which parts.
bool facesOutwards(const std::string& id, float limit)
{
    auto parts = std::ostringstream {};
    auto wrong = 0.f;

    for (const auto& mesh: findStage(id)->getModel().meshes)
        if (auto area = areaInsideOut(mesh); area > 0.f)
        {
            wrong += area;
            parts << "    " << mesh.name << ": " << area << " mm2\n";
        }

    if (wrong < limit)
        return true;

    std::cout << id << ": " << wrong << " mm2 inside out, of which\n" << parts.str();
    return false;
}

bool isNear(const Vec3& a, const Vec3& b)
{
    return length(a - b) < 1e-4f;
}
} // namespace

// The first four run over every stage there is, new ones included.
auto stagesAreUnique = test("CoreStage/idsAreUnique") = []
{
    auto ids = stageIds();

    for (int i = 1; i < ids.size(); ++i)
        check(ids[i] != ids[i - 1]);
};

auto stagesHaveMaterials = test("CoreStage/everyMeshHasAMaterial") = []
{
    for (const auto& id: stageIds())
    {
        const auto& model = findStage(id)->getModel();
        check(!model.meshes.empty());

        for (const auto& mesh: model.meshes)
            for (const auto& primitive: mesh.primitives)
            {
                check(primitive.materialIndex >= 0);
                check(primitive.materialIndex < model.materials.size());
            }
    }
};

auto stagesFaceOutwards = test("CoreStage/windsTrianglesAlongTheirNormals") = []
{
    // Room for rounding: with gcc on arm64 the mesh simplifier folds one triangle
    // of 2.2 mm² back on each palm's edge, which it does not do elsewhere.
    for (const auto& id: stageIds())
        check(facesOutwards(id, 6.f));
};

auto stagesArePure = test("CoreStage/poseDependsOnFilmTimeAlone") = []
{
    for (const auto& id: stageIds())
    {
        const auto* stage = findStage(id);
        auto first = stage->poseAt(12.25);
        stage->poseAt(151.5);
        auto again = stage->poseAt(12.25);

        for (int i = 0; i < first.getNodeCount(); ++i)
            check(first.worldMatrixOf(i) == again.worldMatrixOf(i));
    }
};

auto hidingTakesTheSubtree = test("CoreStage/hidingTakesEverythingBelowOutOfSight") = []
{
    auto builder = StageBuilder {};
    auto material = builder.material("Plain", {0.5f, 0.5f, 0.5f}, 0.5f);

    // Upside down, where "down" along the parent's axes would be up.
    auto root = builder.group("Root", at({0.f, 2.f, 0.f}, turnX(180.f)));
    auto arm = builder.group("Arm", at({1.f, 0.f, 0.f}), root);
    auto hand = builder.add("Hand", makeBox({1.f, 1.f, 1.f}), material, {}, arm);
    auto other =
        builder.add("Other", makeBox({1.f, 1.f, 1.f}), material, {}, root);

    auto pose = StagePose {builder.getModel()};
    auto before = pose.evaluate();

    auto cornerOf = [&](NodeHandle node, const Vec3& corner)
    { return transformPoint(pose.evaluate().worldMatrixOf(node.index), corner); };

    auto isOutOfSight = [&](NodeHandle node)
    {
        auto low = cornerOf(node, {-0.5f, -0.5f, -0.5f});
        auto high = cornerOf(node, {0.5f, 0.5f, 0.5f});
        return low.y < -100.f && high.y < -100.f && length(high - low) < 0.01f;
    };

    pose.hide(arm);
    check(isOutOfSight(arm));
    check(isOutOfSight(hand));
    check(pose.evaluate().worldMatrixOf(other.index)
          == before.worldMatrixOf(other.index));

    // Its matrix still has an inverse, which normals and tracing need.
    check(pose.evaluate().worldMatrixOf(hand.index).linearDeterminant() > 0.f);

    // Neither moving it nor showing a part of it brings it back.
    pose.turn(hand, turnY(30.f));
    pose.place(arm, at({3.f, 0.f, 0.f}));
    pose.show(hand);
    check(isOutOfSight(hand));

    pose.show(arm);
    check(isNear(cornerOf(hand, {}), {3.f, 2.f, 0.f}));

    pose.hide(hand);
    check(isOutOfSight(hand));
    check(!isOutOfSight(arm));
};

auto unknownStage = test("CoreStage/unknownIdFindsNothing") = []
{ check(findStage("no/such/stage") == nullptr); };

auto builtOnce = test("CoreStage/isBuiltOnce") = []
{ check(findStage("placeholder") == findStage("placeholder")); };

auto lightsAim = test("CoreStage/lightsShineAtTheirTarget") = []
{
    auto builder = StageBuilder {};
    auto stand = builder.group("Stand", at({1.f, 0.f, 0.f}));

    builder.spot({.name = "Spot"}, {0.f, 3.f, 0.f}, {0.f, 0.f, 4.f}, 10.f, 20.f);
    builder.rect(
        {.name = "Above"}, {0.f, 3.f, 0.f}, {0.f, 0.f, 0.f}, {2.f, 1.f}, stand);
    builder.sun({.name = "Sun", .castsShadows = false}, {-1.f, 0.f, 0.f});

    auto lights = EACPModels::gatherSceneLights(builder.getModel());
    check(lights.size() == 3);

    for (const auto& light: lights)
    {
        if (light.type == EACPModels::LightType::Spot)
        {
            check(isNear(light.direction, {0.f, -0.6f, 0.8f}));
            check(light.castsShadows);
        }
        else if (light.type == EACPModels::LightType::Rect)
        {
            check(isNear(light.position, {1.f, 3.f, 0.f}));
            check(isNear(light.direction, {0.f, -1.f, 0.f}));
            check(isNear(light.halfWidth, {1.f, 0.f, 0.f}));
        }
        else
        {
            check(isNear(light.direction, {-1.f, 0.f, 0.f}));
            check(!light.castsShadows);
        }
    }
};

auto hasAssetsPath = test("CoreStage/assetsFolderIsKnown") = []
{ check(std::filesystem::is_directory(AVENGER3D_ASSETS_DIR)); };
