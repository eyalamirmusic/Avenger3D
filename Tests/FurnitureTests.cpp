#include "Film/Core/Stage.h"
#include "Film/Props/Piano.h"
#include "Film/Props/Sofa.h"

#include <EACPModels/Animation/PoseEvaluation.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Props;

namespace
{
class OneProp final : public Stage
{
public:
    explicit OneProp(std::function<void(StageBuilder&)> makeToUse)
        : make(std::move(makeToUse))
    {
    }

    void build(StageBuilder& builder) override { make(builder); }

private:
    std::function<void(StageBuilder&)> make;
};

// One prop alone on a stage, with where everything ends up.
struct BuiltProp
{
    explicit BuiltProp(const std::string& name,
                       std::function<void(StageBuilder&)> make)
        : start(std::chrono::steady_clock::now())
        , stage(name, std::make_unique<OneProp>(std::move(make)))
        , pose(stage.poseAt(0.0))
    {
        auto took = std::chrono::steady_clock::now() - start;
        auto milliseconds =
            std::chrono::duration_cast<std::chrono::milliseconds>(took).count();
        const auto& model = stage.getModel();

        for (int i = 0; i < model.nodes.size(); ++i)
        {
            if (model.nodes[i].meshIndex < 0)
                continue;

            for (const auto& primitive:
                 model.meshes[model.nodes[i].meshIndex].primitives)
            {
                triangles += primitive.indices.size() / 3;

                for (const auto& vertex: primitive.vertices)
                {
                    auto point =
                        transformPoint(pose.worldMatrixOf(i), vertex.position);
                    low = {std::min(low.x, point.x),
                           std::min(low.y, point.y),
                           std::min(low.z, point.z)};
                    high = {std::max(high.x, point.x),
                            std::max(high.y, point.y),
                            std::max(high.z, point.z)};
                }
            }
        }

        std::printf(
            "%s: %d triangles, %d ms, x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f\n",
            name.c_str(),
            triangles,
            static_cast<int>(milliseconds),
            low.x,
            high.x,
            low.y,
            high.y,
            low.z,
            high.z);
    }

    Vec3 positionOf(NodeHandle node) const
    {
        return transformPoint(pose.worldMatrixOf(node.index), Vec3 {});
    }

    // Within 15 mm of the stated size, standing on the floor.
    bool measures(const Vec3& size) const
    {
        auto isNear = [](float value, float expected)
        { return std::abs(value - expected) < 0.015f; };
        return isNear(high.x - low.x, size.x) && isNear(high.y - low.y, size.y)
               && isNear(high.z - low.z, size.z) && std::abs(low.y) < 0.002f
               && std::abs(high.x + low.x) < 0.03f
               && std::abs(high.z + low.z) < 0.03f;
    }

    std::chrono::steady_clock::time_point start;
    BuiltStage stage;
    EACPModels::EvaluatedPose pose;
    int triangles = 0;
    Vec3 low {1e9f, 1e9f, 1e9f};
    Vec3 high {-1e9f, -1e9f, -1e9f};
};

constexpr auto triangleBudget = 150000;
} // namespace

auto sofaBuilds = test("Furniture/sofa") = []
{
    auto parts = SofaParts {};
    auto prop = BuiltProp {"sofa", [&](StageBuilder& b) { parts = addSofa(b); }};

    check(prop.triangles < triangleBudget);
    check(prop.measures({2.f, 0.87f, 0.85f}));
    check(parts.root.isValid() && parts.seatPad.isValid()
          && parts.backPad.isValid());

    auto lastX = std::numeric_limits<float>::max();

    for (const auto& seat: parts.seats)
    {
        auto hips = prop.positionOf(seat.hips);
        auto back = prop.positionOf(seat.back);
        check(hips.x < lastX);
        check(std::abs(hips.y - 0.41f) < 0.02f);
        check(back.y > hips.y + 0.2f && back.z < hips.z - 0.15f);
        lastX = hips.x;
    }

    auto hips = prop.positionOf(parts.lying.hips);
    auto shoulders = prop.positionOf(parts.lying.shoulders);
    auto head = prop.positionOf(parts.lying.head);
    check(hips.x > shoulders.x && shoulders.x > head.x);
    check(hips.y < shoulders.y && shoulders.y < head.y);
};

auto pianoBuilds = test("Furniture/piano") = []
{
    auto parts = PianoParts {};
    auto options = PianoOptions {.hasClutter = false, .hasDoll = false};
    auto prop = BuiltProp {
        "piano", [&](StageBuilder& b) { parts = addUprightPiano(b, options); }};

    check(prop.triangles < triangleBudget);
    check(prop.measures({1.5f, 1.25f, 0.6f}));
    check(parts.root.isValid() && parts.lid.isValid() && parts.fallboard.isValid());
    check(parts.clutter.isValid() && parts.keys.isValid());
    check(std::abs(prop.positionOf(parts.lidTop).y - 1.25f) < 1e-3f);
    check(prop.positionOf(parts.pedals[0]).x < prop.positionOf(parts.pedals[2]).x);
};

auto clutterFits = test("Furniture/pianoWithClutter") = []
{
    auto prop = BuiltProp {"piano with clutter",
                           [](StageBuilder& b) { addUprightPiano(b); }};

    check(prop.triangles < triangleBudget);
    check(prop.high.y > 1.3f && prop.high.y < 1.5f);
    check(prop.high.x < 0.78f && prop.low.x > -0.78f);
};

auto seatsBuild = test("Furniture/seats") = []
{
    auto bench = PianoBenchParts {};
    auto benchProp =
        BuiltProp {"bench", [&](StageBuilder& b) { bench = addPianoBench(b); }};
    check(benchProp.triangles < triangleBudget);
    check(benchProp.measures({0.61f, 0.5f, 0.33f}));
    check(bench.leftKnob.isValid() && bench.rightKnob.isValid());
    check(std::abs(benchProp.positionOf(bench.seat.hips).y - 0.49f) < 0.02f);

    auto stool = StoolParts {};
    auto stoolProp =
        BuiltProp {"stool", [&](StageBuilder& b) { stool = addStool(b); }};
    check(stoolProp.triangles < triangleBudget);
    check(std::abs(stoolProp.high.y - 0.5f) < 0.01f
          && std::abs(stoolProp.low.y) < 0.002f);
    check(std::abs(stoolProp.positionOf(stool.seat.hips).y - 0.49f) < 0.02f);

    auto chair = OfficeChairParts {};
    auto chairProp = BuiltProp {"office chair",
                                [&](StageBuilder& b) { chair = addOfficeChair(b); }};
    check(chairProp.triangles < triangleBudget);
    check(std::abs(chairProp.high.y - 1.f) < 0.02f
          && std::abs(chairProp.low.y) < 0.002f);
    check(chair.seat.back.isValid() && chair.leftArm.isValid());
    check(chairProp.positionOf(chair.leftArm).x
          > chairProp.positionOf(chair.rightArm).x);
};

auto dollAndBasketBuild = test("Furniture/dollAndBasket") = []
{
    auto doll = DollParts {};
    auto dollProp =
        BuiltProp {"doll", [&](StageBuilder& b) { doll = addStripedDoll(b); }};
    check(dollProp.triangles < triangleBudget);
    check(doll.head.isValid() && doll.leftArm.isValid() && doll.rightArm.isValid());
    check(std::abs(dollProp.high.y - 0.29f) < 0.02f && dollProp.low.y > -0.005f);

    auto basket = BuiltProp {"basket", [](StageBuilder& b) { addWickerBasket(b); }};
    check(basket.measures({0.25f, 0.11f, 0.17f}));
};

auto placementsHold = test("Furniture/rootsGoWhereTheyAreTold") = []
{
    auto parts = PianoBenchParts {};
    auto place = at({1.f, 0.f, 2.f}, turnY(180.f));
    auto prop = BuiltProp {"placed bench",
                           [&](StageBuilder& b)
                           { parts = addPianoBench(b, {.placement = place}); }};
    check(length(prop.positionOf(parts.root) - Vec3 {1.f, 0.f, 2.f}) < 1e-4f);
};
