#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/Amp.h"
#include "Film/Props/Bass.h"
#include "Film/Props/Cables.h"
#include "Film/Props/Pedals.h"

#include <EACPModels/Animation/PoseEvaluation.h>

#include <NanoTest/NanoTest.h>

#include <chrono>
#include <cmath>
#include <functional>
#include <iostream>
#include <memory>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Props;

namespace
{
using EACPModels::Bounds;

// A stage of whatever a test puts on it.
class PropStage final : public Stage
{
public:
    using Build = std::function<void(StageBuilder&)>;
    using Pose = std::function<void(StagePose&)>;

    PropStage(Build buildToUse, Pose poseToUse)
        : onBuild(std::move(buildToUse))
        , onPose(std::move(poseToUse))
    {
    }

    void build(StageBuilder& builder) override { onBuild(builder); }

    void pose(double filmTime, StagePose& pose) const override
    {
        if (onPose && filmTime > 0.0)
            onPose(pose);
    }

private:
    Build onBuild;
    Pose onPose;
};

BuiltStage stageOf(PropStage::Build build, PropStage::Pose pose = {})
{
    return {"test", std::make_unique<PropStage>(std::move(build), std::move(pose))};
}

Bounds boundsOf(const BuiltStage& stage)
{
    const auto& model = stage.getModel();
    auto posed = stage.poseAt(0.0);
    auto bounds = Bounds {};

    for (int i = 0; i < model.nodes.size(); ++i)
        if (model.nodes[i].meshIndex >= 0)
            for (const auto& primitive: model.meshes[model.nodes[i].meshIndex].primitives)
                for (const auto& vertex: primitive.vertices)
                    bounds.include(transformPoint(posed.worldMatrixOf(i), vertex.position));

    return bounds;
}

int trianglesOf(const BuiltStage& stage)
{
    const auto& model = stage.getModel();
    auto sum = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                sum += primitive.indices.size() / 3;

    return sum;
}

Vec3 worldPoint(const BuiltStage& stage, double time, NodeHandle node, const Vec3& point)
{
    return transformPoint(stage.poseAt(time).worldMatrixOf(node.index), point);
}

bool isNear(float a, float b, float tolerance)
{
    return std::abs(a - b) <= tolerance;
}

bool isNear(const Vec3& a, const Vec3& b, float tolerance = 1e-4f)
{
    return length(a - b) <= tolerance;
}

void report(const std::string& name, const BuiltStage& stage, std::chrono::steady_clock::time_point start)
{
    auto took = std::chrono::steady_clock::now() - start;
    auto size = boundsOf(stage).maximum - boundsOf(stage).minimum;
    std::cout << name << ": " << trianglesOf(stage) << " triangles, "
              << std::chrono::duration_cast<std::chrono::milliseconds>(took).count() << " ms, " << size.x << " x "
              << size.y << " x " << size.z << "\n";
}

template <typename Handles>
bool allValid(const Handles& handles)
{
    for (const auto& handle: handles)
        if (!handle.isValid())
            return false;

    return true;
}
} // namespace

auto bassIsBuilt = test("BassRig/bassHasItsSizeAndParts") = []
{
    auto parts = BassParts {};
    auto start = std::chrono::steady_clock::now();
    auto stage = stageOf([&](StageBuilder& builder) { parts = addBass(builder); });
    report("Bass", stage, start);

    auto bounds = boundsOf(stage);
    auto size = bounds.maximum - bounds.minimum;
    check(isNear(size.x, 1.17f, 0.02f));
    check(isNear(size.y, 0.34f, 0.01f));
    check(bounds.minimum.z > -0.02f && bounds.maximum.z < 0.066f);
    check(trianglesOf(stage) < 150000);
    check(parts.root.isValid());
    check(allValid(parts.stringsAtSaddle) && allValid(parts.stringsAtNut));
    check(allValid(parts.knobs) && allValid(parts.tuners));
    check(parts.hornButton.x > 0.25f && parts.hornButtonOutwards.x > 0.5f);
    check(parts.tailButton.x < -0.23f && parts.tailButtonOutwards.x < -0.9f);
    check(isNear(length(parts.jackOutwards), 1.f, 1e-4f));
};

// The stage test over every gallery only counts these; this names the mesh.
auto rigFacesOutwards = test("BassRig/everyTriangleFacesOutwards") = []
{
    for (const auto& mesh: findStage("props/bass-rig")->getModel().meshes)
        for (const auto& primitive: mesh.primitives)
        {
            auto wrong = 0;

            for (const auto& vertex: primitive.vertices)
                check(std::isfinite(length(vertex.position)) && std::isfinite(length(vertex.normal)));

            for (int i = 0; i + 2 < primitive.indices.size(); i += 3)
            {
                auto corner = [&](int k) -> const EACPModels::Vertex&
                { return primitive.vertices[static_cast<int>(primitive.indices[i + k])]; };
                auto face = cross(corner(1).position - corner(0).position,
                                  corner(2).position - corner(0).position);

                if (dot(face, corner(0).normal + corner(1).normal + corner(2).normal) < 0.f)
                    ++wrong;
            }

            if (wrong > 0)
                std::cout << "Bass rig mesh inside out: " << mesh.name << ", " << wrong << " triangles\n";

            check(wrong == 0);
        }
};

auto bassIsTempered =test("BassRig/fretsAreInEqualTemperament") = []
{
    using namespace BassGeometry;
    check(isNear(fretDistance(0.f), 0.f, 1e-6f));
    check(isNear(fretDistance(12.f), 0.5f * bassScale, 1e-5f));
    check(isNear(fretDistance(24.f), 0.75f * bassScale, 1e-5f));

    for (int string = 0; string < bassStrings; ++string)
    {
        check(isNear(saddle(string), stringAt(string, saddleX), 1e-5f));
        check(isNear(length(nut(string) - saddle(string)), bassScale, 1e-3f));

        // Every string clears the frets, and no more than a bass's should.
        for (int fret = 1; fret <= bassFrets; ++fret)
        {
            auto place = fretPosition(string, static_cast<float>(fret));
            auto gap = place.string.z - place.board.z - stringRadius(string) - 0.0011f;
            check(gap > 0.f && gap < 0.0055f);
            check(place.normal.z > 0.99f);
        }

        for (int pickup = 0; pickup < pickupCount; ++pickup)
        {
            auto pluck = pluckPoint(string, pickup);
            check(pluck.z > pickupTop(pickup).z + 0.002f);
            check(isNear(pluck.x, pickupTop(pickup).x, 1e-6f));
        }
    }

    // The low B is nearest the player's face.
    check(saddle(0).y > saddle(4).y);
    check(stringRadius(0) > stringRadius(4));
    check(neckBack(1.f).halfWidth < neckBack(12.f).halfWidth);
    check(neckBack(5.f).middle.z < fretPosition(2, 5.f).board.z - 0.018f);
};

auto stringSwings = test("BassRig/bothPartsOfAPluckedStringMeet") = []
{
    auto parts = BassParts {};
    auto offset = Vec3 {0.f, 0.002f, 0.f};
    auto stage = stageOf([&](StageBuilder& builder) { parts = addBass(builder); },
                         [&](StagePose& pose) { pluckString(pose, parts, 1, offset); });

    auto start = BassGeometry::saddle(1);
    auto meeting = BassGeometry::stringAt(1, BassGeometry::pickupTop(1).x);
    auto end = BassGeometry::nut(1);
    auto left = worldPoint(stage, 1.0, parts.stringsAtSaddle[1], {length(meeting - start), 0.f, 0.f});
    auto right = worldPoint(stage, 1.0, parts.stringsAtNut[1], {-length(end - meeting), 0.f, 0.f});
    check(isNear(left, meeting + offset, 5e-5f));
    check(isNear(right, meeting + offset, 5e-5f));
};

auto strapsAreBuilt = test("BassRig/strapsReachBothButtons") = []
{
    for (auto style: {BassStrapStyle::RedStitched, BassStrapStyle::LightPunched, BassStrapStyle::PlainDark})
    {
        auto strap = NodeHandle {};
        auto start = std::chrono::steady_clock::now();
        auto shoulder = BassStrapOptions {}.shoulder;
        auto stage = stageOf([&](StageBuilder& builder)
                             { strap = addBassStrap(builder, addBass(builder), {.style = style}); });
        report("Bass with strap", stage, start);
        check(strap.isValid());
        check(trianglesOf(stage) < 150000);
        check(isNear(boundsOf(stage).maximum.y, shoulder.y, 0.05f));
    }
};

auto ampIsBuilt = test("BassRig/ampHasItsSizeAndParts") = []
{
    auto parts = AmpParts {};
    auto start = std::chrono::steady_clock::now();
    auto stage = stageOf([&](StageBuilder& builder) { parts = addAmp(builder); });
    report("Amp", stage, start);

    auto bounds = boundsOf(stage);
    auto size = bounds.maximum - bounds.minimum;
    check(isNear(size.x, 0.66f, 0.02f));
    check(isNear(size.z, 0.27f, 0.02f));
    check(isNear(size.y, 0.53f, 0.01f));
    check(isNear(bounds.minimum.y, 0.f, 1e-4f));
    check(trianglesOf(stage) < 150000);
    check(parts.handle.isValid() && parts.pilotLamp.isValid());
    check(allValid(parts.knobs) && allValid(parts.legs));
    check(parts.inputOutwards.z > 0.8f && parts.inputOutwards.y > 0.2f);
};

auto pedalsAreBuilt = test("BassRig/pedalsHaveTheirSizeAndSwitches") = []
{
    for (auto kind: {PedalKind::Red, PedalKind::Blue})
    {
        auto parts = PedalParts {};
        auto start = std::chrono::steady_clock::now();
        auto stage = stageOf([&](StageBuilder& builder) { parts = addPedal(builder, {.kind = kind}); },
                             [&](StagePose& pose)
                             {
                                 pressFootswitch(pose, parts, 0, 1.f);
                                 setPedalLamp(pose, parts, 1, false);
                             });
        report("Pedal", stage, start);

        auto bounds = boundsOf(stage);
        auto size = bounds.maximum - bounds.minimum;
        check(isNear(size.x, 0.21f, 0.01f));
        check(isNear(size.z, 0.12f, 0.003f));
        check(isNear(bounds.minimum.y, 0.f, 1e-4f));
        check(size.y > 0.055f && size.y < 0.072f);
        check(trianglesOf(stage) < 150000);
        check(allValid(parts.footswitches) && allValid(parts.knobs));

        for (int i = 0; i < pedalSwitchCount; ++i)
        {
            auto index = static_cast<std::size_t>(i);
            auto top = worldPoint(stage, 0.0, parts.footswitches[index], {0.f, 0.0076f, 0.f});
            check(isNear(top, parts.ballOfFoot[index]));
        }

        auto up = worldPoint(stage, 0.0, parts.footswitches[0], {});
        auto pressed = worldPoint(stage, 1.0, parts.footswitches[0], {});
        check(isNear(pressed - up, parts.topNormal * -footswitchTravel, 1e-5f));

        auto lampWidth = worldPoint(stage, 1.0, parts.litLamps[1], {0.01f, 0.f, 0.f})
                         - worldPoint(stage, 1.0, parts.litLamps[1], {});
        check(length(lampWidth) < 1e-6f);
    }
};

auto cablesLieOnTheFloor = test("BassRig/cablesLieOnTheFloorBetweenTheirEnds") = []
{
    auto from = CableEnd {.position = {0.f, 0.8f, 0.f}, .outwards = {-1.f, 0.f, 0.f}};
    auto to = CableEnd {.position = {2.f, 0.02f, 1.f}, .outwards = {0.f, 0.f, 1.f}};
    auto cable = CableParts {};
    auto stage = stageOf([&](StageBuilder& builder) { cable = addCable(builder, from, to, {.slack = 0.1f}); });

    check(cable.fromPlug.isValid() && cable.toPlug.isValid());
    check(isNear(cable.path[0], from.position + from.outwards * 0.06f, 1e-4f));
    check(isNear(cable.path[cable.path.size() - 1], to.position + to.outwards * 0.06f, 1e-4f));
    check(cable.length > length(to.position - from.position) && cable.length < 5.f);

    auto onFloor = 0;

    for (const auto& point: cable.path)
    {
        check(point.y >= 0.00319f);
        onFloor += point.y < 0.004f ? 1 : 0;
    }

    check(onFloor * 2 > cable.path.size());
    check(boundsOf(stage).minimum.y > -1e-3f);
};

auto cablesTakeOtherForms = test("BassRig/cablesMayBeAngledLoopedAndCoiled") = []
{
    auto stage = stageOf(
        [](StageBuilder& builder)
        {
            auto loops = cableLoops({1.f, 0.f, 0.f}, 0.2f, 3.f);
            auto looped = addCable(builder,
                                   {.position = {0.f, 0.5f, 0.f}, .plug = PlugKind::Angled},
                                   {.position = {2.f, 0.01f, 0.f}, .plug = PlugKind::None},
                                   {.through = loops});
            check(looped.fromPlug.isValid() && !looped.toPlug.isValid());
            check(looped.length > 3.f * 2.f * 3.f * 0.2f * 0.8f);

            auto coiled = addCoiledCable(builder,
                                         {.position = {0.f, 0.6f, 1.f}, .outwards = {1.f, 0.f, 0.f}},
                                         {.position = {1.f, 0.6f, 1.f}, .outwards = {-1.f, 0.f, 0.f}});
            check(coiled.length > 3.f);

            for (const auto& point: coiled.path)
                check(point.y > 0.002f);
        });

    check(trianglesOf(stage) < 60000);
};
