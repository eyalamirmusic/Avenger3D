#include "Film/Props/DrumKit.h"

#include "Film/Kit/Shapes/MeshOps.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Props;

namespace
{
struct BuiltKit
{
    BuiltKit()
    {
        auto start = std::chrono::steady_clock::now();
        parts = addDrumKit(builder);
        sticks = addDrumSticks(builder);
        seconds = std::chrono::duration<double>(std::chrono::steady_clock::now()
                                                - start)
                      .count();
    }

    // Where a node's origin is, and where its +Y points, in a pose.
    Mat4 worldOf(const EACPModels::Pose& pose, NodeHandle node) const
    {
        return EACPModels::evaluatePose(getModel(), pose).worldMatrices[node.index];
    }

    const EACPModels::Model& getModel() const { return builder.getModel(); }

    mutable StageBuilder builder;
    DrumKitParts parts;
    DrumStickPair sticks;
    double seconds = 0.0;
};

const BuiltKit& kit()
{
    static const auto built = BuiltKit {};
    return built;
}

bool isNear(const Vec3& a, const Vec3& b, float allowed = 1e-3f)
{
    return length(a - b) < allowed;
}
} // namespace

auto kitHandles = test("DrumKit/everyHandleIsValid") = []
{
    const auto& parts = kit().parts;
    check(parts.root.isValid() && parts.strainerLever.isValid());
    check(parts.brass.index >= 0);

    for (const auto& drum: parts.drums)
        check(drum.root.isValid() && drum.head.node.isValid()
              && drum.rim.node.isValid() && drum.radius > 0.1f);

    for (const auto& cymbal: parts.cymbals)
        check(cymbal.cymbal.isValid() && cymbal.edge.node.isValid()
              && cymbal.bow.node.isValid());

    for (const auto* pedal: {&parts.rightPedal, &parts.leftPedal})
        check(pedal->footboard.isValid() && pedal->axle.isValid()
              && pedal->beater.isValid() && pedal->chain.isValid()
              && pedal->spring.isValid());

    check(parts.leftPedal.shaft.isValid() && !parts.rightPedal.shaft.isValid());
    check(parts.hiHat.lift.isValid() && parts.hiHat.top.isValid()
          && parts.hiHat.bottom.isValid() && parts.hiHat.footboard.isValid());
    check(parts.bassDrum.node.isValid() && parts.seat.node.isValid());
    check(kit().sticks.left.tip.isValid() && kit().sticks.right.root.isValid());
};

auto kitSize = test("DrumKit/isAsLargeAsStatedAndStandsOnTheFloor") = []
{
    const auto& model = kit().getModel();
    auto pose = StagePose {model};
    auto world = EACPModels::evaluatePose(model, pose.getPose()).worldMatrices;
    auto low = Vec3 {9.f, 9.f, 9.f};
    auto high = Vec3 {-9.f, -9.f, -9.f};
    auto triangles = 0;

    for (int i = 0; i < model.nodes.size(); ++i)
    {
        const auto& node = model.nodes[i];

        if (node.meshIndex < 0 || node.name.find("Stick wood") != std::string::npos)
            continue;

        for (const auto& primitive: model.meshes[node.meshIndex].primitives)
        {
            triangles += Shapes::triangleCount(primitive);

            for (const auto& vertex: primitive.vertices)
            {
                auto point = transformPoint(world[i], vertex.position);
                low = EACPModels::min(low, point);
                high = EACPModels::max(high, point);
            }
        }
    }

    std::cout << "drum kit: " << triangles << " triangles, " << kit().seconds
              << " s, from " << low.x << " " << low.y << " " << low.z << " to "
              << high.x << " " << high.y << " " << high.z << "\n";
    check(triangles > 100000 && triangles <= 400000);
    check(low.y > -0.004f && low.y < 0.004f);
    check(low.x > -1.3f && low.x < -1.1f && high.x > 0.9f && high.x < 1.1f);
    check(low.z > -0.35f && low.z < -0.2f && high.z > 1.3f && high.z < 1.65f);
    check(high.y > 1.45f && high.y < 1.6f);
};

auto kitAnchors = test("DrumKit/anchorsAreWhereTheirNodesAre") = []
{
    const auto& parts = kit().parts;
    auto pose = StagePose {kit().getModel()};

    auto agrees = [&](const StrikeAnchor& anchor)
    {
        auto world = kit().worldOf(pose.getPose(), anchor.node);
        check(isNear(world.column(3).xyz(), anchor.point));
        check(isNear(normalize(world.column(1).xyz()), anchor.normal));
    };

    for (const auto& drum: parts.drums)
    {
        agrees(drum.head);
        agrees(drum.rim);
        check(drum.rim.point.z < drum.head.point.z);
    }

    for (const auto& cymbal: parts.cymbals)
    {
        agrees(cymbal.edge);
        agrees(cymbal.bow);
    }

    agrees(parts.hiHat.edge);
    agrees(parts.hiHat.bow);
    agrees(parts.bassDrum);

    for (const auto& body: {parts.seat, parts.rightFoot, parts.leftFootOnHiHat,
                            parts.leftFootOnKick, parts.leftHand, parts.rightHand})
        check(isNear(kit().worldOf(pose.getPose(), body.node).column(3).xyz(),
                     body.point));
};

auto kitPedals = test("DrumKit/beatersReachTheHead") = []
{
    const auto& parts = kit().parts;

    for (const auto* pedal: {&parts.rightPedal, &parts.leftPedal})
    {
        auto pose = StagePose {kit().getModel()};
        auto faceOf = [&]
        {
            auto world = kit().worldOf(pose.getPose(), pedal->beater);
            return transformPoint(world, {0.f, 0.15f, 0.026f}).z;
        };
        auto head = parts.bassDrum.point.z;
        check(faceOf() < head - 0.08f);
        poseKickPedal(pose, *pedal, 1.f);
        check(std::abs(faceOf() - head) < 0.004f);
    }
};

auto kitHat = test("DrumKit/theHiHatOpensUpwards") = []
{
    const auto& hat = kit().parts.hiHat;
    auto pose = StagePose {kit().getModel()};
    auto closed = kit().worldOf(pose.getPose(), hat.top).column(3).y;
    poseHiHat(pose, hat, 1.f);
    auto open = kit().worldOf(pose.getPose(), hat.top).column(3).y;
    check(open - closed > 0.02f && open - closed < 0.05f);
};

auto stickSize = test("DrumKit/aStickReachesFromTheGripToItsTip") = []
{
    const auto& stick = kit().sticks.right;
    auto pose = StagePose {kit().getModel()};
    auto grip = kit().worldOf(pose.getPose(), stick.root).column(3).xyz();
    auto tip = kit().worldOf(pose.getPose(), stick.tip).column(3).xyz();
    check(isNear(tip - grip, {0.f, 0.f, stick.reach}));
};
