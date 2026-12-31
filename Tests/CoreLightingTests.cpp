#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"

#include <EACPModels/Shadows/ShadowMaths.h>

#include <NanoTest/NanoTest.h>

#include <cmath>

using namespace nano;
using namespace Avenger;

namespace
{
bool isNear(const Vec3& a, const Vec3& b)
{
    return length(a - b) < 1e-4f;
}

bool isNear(float a, float b)
{
    return std::abs(a - b) < 1e-4f;
}

StageLighting lightingOf(const StagePose& pose)
{
    return pose.lighting(pose.evaluate());
}

bool isOn(const StagePose& pose, NodeHandle light)
{
    for (const auto& posed: lightingOf(pose).lights)
        if (posed.node == light.index)
            return true;

    return false;
}

// The light of that node, which has to be on.
EACPModels::PunctualLight lightAt(const StagePose& pose, NodeHandle light)
{
    for (const auto& posed: lightingOf(pose).lights)
        if (posed.node == light.index)
            return posed.light;

    check(false);
    return {};
}

// A key, a fill in a set of its own, and two alternatives that start off.
struct Rig
{
    Rig()
    {
        stand = builder.group("Stand");
        key = builder.spot({.name = "Key", .intensity = 50.f},
                           {0.f, 2.f, 0.f},
                           {0.f, 0.f, 0.f},
                           10.f,
                           20.f,
                           stand);
        fill = builder.point({.name = "Fill", .intensity = 5.f, .castsShadows = false},
                             {3.f, 1.f, 0.f});
        night = builder.group("Night");
        moon = builder.sun({.name = "Moon", .intensity = 0.2f, .isOn = false},
                           {0.f, -1.f, 0.f},
                           night);
        candle = builder.point(
            {.name = "Candle", .intensity = 1.f, .isOn = false}, {}, night);

        auto glowing = EACPModels::Material {};
        glowing.emissiveFactor = {1.f, 0.5f, 0.f};
        glowing.emissiveStrength = 4.f;
        screen = builder.material(std::move(glowing));
    }

    StagePose pose() { return StagePose {builder.getModel()}; }

    StageBuilder builder;
    NodeHandle stand;
    NodeHandle key;
    NodeHandle fill;
    NodeHandle night;
    NodeHandle moon;
    NodeHandle candle;
    MaterialHandle screen;
};
} // namespace

// New stages included: without a pose, the lights are those that the renderer
// would find by itself, in the same order, but for those that start off.
auto untouchedLights = test("CoreLighting/untouchedLightsAreAsBuilt") = []
{
    for (const auto& id: stageIds())
    {
        const auto& model = findStage(id)->getModel();
        auto startsOff = 0;

        for (const auto& node: model.nodes)
            if (node.extras.getBool(startsOffProperty).value_or(false))
                ++startsOff;

        auto built = EACPModels::gatherSceneLights(model);
        auto posed = lightingOf(StagePose {model}).lights;
        check(posed.size() == built.size() - startsOff);

        if (startsOff > 0)
            continue;

        for (int i = 0; i < posed.size(); ++i)
        {
            check(posed[i].light.type == built[i].type);
            check(isNear(posed[i].light.position, built[i].position));
            check(isNear(posed[i].light.direction, built[i].direction));
            check(posed[i].light.intensity == built[i].intensity);
            check(posed[i].light.castsShadows == built[i].castsShadows);
            check(posed[i].light.size == built[i].size);
        }
    }
};

auto lightsFollow = test("CoreLighting/lightsFollowTheirNodesAndParents") = []
{
    auto rig = Rig {};
    auto pose = rig.pose();
    check(isNear(lightAt(pose, rig.key).position, {0.f, 2.f, 0.f}));
    check(isNear(lightAt(pose, rig.key).direction, {0.f, -1.f, 0.f}));

    pose.shift(rig.fill, {0.f, 0.f, 1.f});
    check(isNear(lightAt(pose, rig.fill).position, {3.f, 1.f, 1.f}));

    // A quarter turn of the stand lays the light down to its side.
    pose.place(rig.stand, at({5.f, 0.f, 0.f}, turnZ(90.f)));
    check(isNear(lightAt(pose, rig.key).position, {3.f, 0.f, 0.f}));
    check(isNear(lightAt(pose, rig.key).direction, {1.f, 0.f, 0.f}));
};

auto lightsSwitch = test("CoreLighting/lightsAreSwitchedOneByOneAndInGroups") = []
{
    auto rig = Rig {};
    auto pose = rig.pose();
    check(isOn(pose, rig.key) && isOn(pose, rig.fill));
    check(!isOn(pose, rig.moon) && !isOn(pose, rig.candle));

    pose.switchOff(rig.key);
    pose.switchOn(rig.night);
    pose.switchOff(rig.candle);
    check(!isOn(pose, rig.key) && isOn(pose, rig.fill));
    check(isOn(pose, rig.moon) && !isOn(pose, rig.candle));

    pose.switchOn(rig.key);
    check(isOn(pose, rig.key));

    // Another renderer's pose knows nothing of it.
    check(!isOn(rig.pose(), rig.moon));
};

auto lightsChange = test("CoreLighting/lightsAreScaledAndColoured") = []
{
    auto rig = Rig {};
    auto pose = rig.pose();
    pose.scaleLight(rig.stand, 0.5f);
    pose.setLightColour(rig.key, {1.f, 0.f, 0.f});
    check(isNear(lightAt(pose, rig.key).intensity, 25.f));
    check(isNear(lightAt(pose, rig.key).colour, {1.f, 0.f, 0.f}));
    check(isNear(lightAt(pose, rig.fill).intensity, 5.f));

    // It neither switches on what is off, nor leaves on what gives no light.
    pose.scaleLight(rig.moon, 2.f);
    check(!isOn(pose, rig.moon));
    pose.scaleLight(rig.key, 0.f);
    check(!isOn(pose, rig.key));
    pose.scaleLight(rig.key, 2.f);
    check(isNear(lightAt(pose, rig.key).intensity, 100.f));
    check(isNear(lightAt(rig.pose(), rig.key).intensity, 50.f));
};

auto hiddenLights = test("CoreLighting/hiddenLightsAreOff") = []
{
    auto rig = Rig {};
    auto pose = rig.pose();
    pose.hide(rig.stand);
    pose.switchOn(rig.key);
    check(!isOn(pose, rig.key));
    check(isOn(pose, rig.fill));

    pose.show(rig.stand);
    check(isOn(pose, rig.key));
};

auto shadowSlots = test("CoreLighting/lightsThatAreOffTakeNoShadow") = []
{
    auto builder = StageBuilder {};
    auto spots = EACPModels::Vector<NodeHandle> {};

    for (int i = 0; i < 6; ++i)
        spots.add(builder.spot({}, {0.f, 2.f, 0.f}, {}, 10.f, 20.f));

    auto pose = StagePose {builder.getModel()};

    auto hasShadow = [&](NodeHandle spot)
    {
        auto lighting = lightingOf(pose);
        auto slots = EACPModels::assignShadowSlots(punctualLights(lighting));

        for (int i = 0; i < lighting.lights.size(); ++i)
            if (lighting.lights[i].node == spot.index)
                return slots[i].kind == EACPModels::ShadowKind::Spot;

        return false;
    };

    // Four fit, the last built first.
    check(!hasShadow(spots[0]) && !hasShadow(spots[1]) && hasShadow(spots[2]));

    pose.switchOff(spots[4]);
    pose.hide(spots[5]);
    check(hasShadow(spots[0]) && hasShadow(spots[1]));
};

auto glows = test("CoreLighting/glowIsOfThePoseThatSetsIt") = []
{
    auto rig = Rig {};
    auto pose = rig.pose();
    check(lightingOf(pose).glows.empty());

    pose.scaleGlow(rig.screen, 0.5f);
    check(lightingOf(pose).glows.size() == 1);
    check(lightingOf(pose).glows[0].material == rig.screen.index);
    check(isNear(lightingOf(pose).glows[0].emission, {2.f, 1.f, 0.f}));

    pose.setGlow(rig.screen, {0.f, 0.f, 1.f}, 3.f);
    check(lightingOf(pose).glows.size() == 1);
    check(isNear(lightingOf(pose).glows[0].emission, {0.f, 0.f, 3.f}));
    check(lightingOf(rig.pose()).glows.empty());
};

auto lightingCuts = test("CoreLighting/onlySuddenChangesAreCuts") = []
{
    auto rig = Rig {};
    auto before = lightingOf(rig.pose());

    auto isCut = [&](auto&& change, bool tracedShadows = false)
    {
        auto pose = rig.pose();
        change(pose);
        return isLightingCut(before, lightingOf(pose), tracedShadows);
    };

    check(!isCut([](StagePose&) {}));
    check(isCut([&](StagePose& pose) { pose.switchOff(rig.key); }));
    check(isCut([&](StagePose& pose) { pose.scaleLight(rig.key, 2.f); }));
    check(isCut([&](StagePose& pose)
                { pose.setLightColour(rig.key, {1.f, 0.f, 0.f}); }));
    check(isCut([&](StagePose& pose) { pose.shift(rig.stand, {1.f, 0.f, 0.f}); }));
    check(isCut([](StagePose& pose) { pose.lightingCue(1); }));

    // A fade, a carried light and a faint one are not.
    check(!isCut([&](StagePose& pose) { pose.scaleLight(rig.key, 0.9f); }));
    check(!isCut([&](StagePose& pose) { pose.shift(rig.stand, {0.1f, 0.f, 0.f}); }));

    auto candle = [&](StagePose& pose) { pose.switchOn(rig.candle); };
    check(!isCut(candle));
    check(isCut(candle, true));
};
