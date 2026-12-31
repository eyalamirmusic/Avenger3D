#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Scene/PlaceholderStage.h"

#include <EACPModels/Scene/SceneBuilding.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace Avenger;

// Nothing here refers to the placeholder's own files, so finding it shows that
// registrations survive the linking of the library.
auto isRegistered = test("PlaceholderScene/stageAndTakeAreFoundById") = []
{
    check(stageIds().contains("placeholder"));
    check(takeIds().contains("placeholder/wide"));
    check(findStage("placeholder") != nullptr);

    const auto* take = findTake("placeholder/wide");
    check(take != nullptr);
    check(take->stage == "placeholder");
};

// The first test of this file to need the stage's parts, and nothing before it
// in the test builds the stage: asking for them does.
auto handlesAreReady = test("PlaceholderScene/handlesAreThoseOfTheBuiltStage") = []
{
    const auto& parts = placeholderStage();
    const auto& model = findStage(placeholderStageId)->getModel();
    check(parts.totem.isValid() && parts.lamp.isValid());
    check(parts.totem.index == EACPModels::findNode(model, "Totem"));
    check(parts.lamp.index == EACPModels::findNode(model, "Lamp"));
};

auto takesBlockTheirOwnWay = test("PlaceholderScene/takesOfOneStageStandApart") = []
{
    const auto* left = findTake("placeholder/totem-alone");
    const auto* right = findTake("placeholder/lamp-alone");
    const auto* wide = findTake("placeholder/wide");
    check(left != nullptr && right != nullptr);
    check(left->stage == right->stage);
    check(left->blocking && right->blocking && !wide->blocking);

    const auto* stage = findStage(left->stage);
    const auto& parts = placeholderStage();

    auto placeOf = [&](const Take& take, NodeHandle node)
    {
        auto posed = stage->poseAt(0.0, take.blocking);
        return transformPoint(posed.worldMatrixOf(node.index), Vec3 {});
    };

    // Asked for in turns, as two panels of one frame are.
    for (int i = 0; i < 2; ++i)
    {
        check(length(placeOf(*left, parts.totem) - Vec3 {-0.5f, 0.f, 2.f}) < 1e-4f);
        check(placeOf(*left, parts.lamp).y < -100.f);
        check(placeOf(*right, parts.totem).y < -100.f);
        check(length(placeOf(*right, parts.lamp) - Vec3 {1.1f, 0.f, 1.8f}) < 1e-4f);
        check(length(placeOf(*wide, parts.totem) - Vec3 {2.f, 0.f, 1.f}) < 1e-4f);
        check(length(placeOf(*wide, parts.lamp) - Vec3 {-2.f, 0.f, 1.6f}) < 1e-4f);
    }

    // The blocking runs after the stage's own pose, and leaves the rest of it.
    auto ball = EACPModels::findNode(stage->getModel(), "Ball");
    check(stage->poseAt(1.0, left->blocking).worldMatrixOf(ball)
          == stage->poseAt(1.0).worldMatrixOf(ball));
};

auto takesLightTheirOwnWay = test("PlaceholderScene/takesOfOneStageAreLitApart") = []
{
    const auto* stage = findStage(placeholderStageId);
    const auto& parts = placeholderStage();

    auto lightingOf = [&](std::string_view take)
    { return stage->frameAt(0.0, findTake(take)->blocking).lighting; };

    // Asked for in turns, as the panels of one frame are.
    for (int i = 0; i < 2; ++i)
    {
        auto sun = lightingOf("placeholder/sun-lit");
        check(sun.lights.size() == 1);
        check(sun.lights[0].node == parts.sun.index);
        check(sun.glows.size() == 1);
        check(sun.glows[0].material == parts.screenGlow.index);

        auto side = lightingOf("placeholder/side-lit");
        check(side.lights.size() == 1);
        check(side.lights[0].node == parts.sideKey.index);
        check(side.glows.empty());

        auto wide = lightingOf("placeholder/wide");
        check(wide.lights.size() == 1);
        check(wide.lights[0].node == parts.sun.index);
        check(wide.glows.empty());
    }
};

auto partsMove = test("PlaceholderScene/partsMoveWithFilmTime") = []
{
    const auto* stage = findStage("placeholder");
    const auto& model = stage->getModel();
    auto ball = EACPModels::findNode(model, "Ball");
    auto knob = EACPModels::findNode(model, "BlockKnob");

    auto positionOf = [&](int node, double time)
    { return transformPoint(stage->poseAt(time).worldMatrixOf(node), Vec3 {}); };

    auto slid = positionOf(ball, 1.0) - positionOf(ball, 0.0);
    check(length(slid - Vec3 {1.f, 0.f, 0.f}) < 1e-4f);

    // Its parent turns, by 60 degrees.
    check(length(positionOf(knob, 1.0) - positionOf(knob, 0.0)) > 0.5f);
};
