#include "Film/Characters/Body.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <numbers>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
constexpr auto sides = std::array {Side::Left, Side::Right};

struct BodyOnStage
{
    explicit BodyOnStage(const BodyOptions& options = {})
        : parts(addBody(builder, options))
    {
    }

    EACPModels::EvaluatedPose posed(const Pose& pose)
    {
        auto stage = StagePose {builder.getModel()};
        applyPose(stage, parts, pose);
        return EACPModels::evaluatePose(builder.getModel(), stage.getPose());
    }

    EACPModels::Bounds boundsIn(const Pose& pose)
    {
        const auto& model = builder.getModel();
        auto evaluated = posed(pose);
        auto bounds = EACPModels::Bounds {};

        for (int node = 0; node < model.nodes.size(); ++node)
        {
            auto mesh = model.nodes[node].meshIndex;

            if (mesh < 0)
                continue;

            for (const auto& vertex: model.meshes[mesh].primitives[0].vertices)
                bounds.include(
                    transformPoint(evaluated.worldMatrixOf(node), vertex.position));
        }

        return bounds;
    }

    int triangles()
    {
        auto count = 0;

        for (const auto& mesh: builder.getModel().meshes)
            count += Shapes::triangleCount(mesh.primitives[0]);

        return count;
    }

    StageBuilder builder;
    BodyParts parts;
};

Vec3 wristOf(const BodySkeleton& skeleton, const Pose& pose, Side side)
{
    return placementsOf(skeleton, pose)[indexOf(on(side, Joint::LeftHand))]
        .translation;
}

float degreesBetween(const Quat& a, const Quat& b)
{
    auto between = a.conjugate() * b;
    return 2.f * std::atan2(length(between.xyz()), std::abs(between.w)) * 180.f
           / std::numbers::pi_v<float>;
}

// The most that any joint turns from one pose to the next, in degrees.
float largestTurn(const Pose& a, const Pose& b)
{
    auto largest = 0.f;

    for (std::size_t i = 0; i < a.turns.size(); ++i)
        largest = std::max(largest, degreesBetween(a.turns[i], b.turns[i]));

    return largest;
}

// Walks a target along a path, and gives the most degrees that any joint turned
// per millimetre of it.
float fastestTurn(const std::function<Pose(const Vec3&)>& solve,
                  const std::function<Vec3(float)>& path)
{
    constexpr auto steps = 4000;
    auto fastest = 0.f;
    auto place = path(0.f);
    auto pose = solve(place);

    for (int step = 1; step <= steps; ++step)
    {
        auto next = path(static_cast<float>(step) / steps);
        auto nextPose = solve(next);
        auto millimetres = std::max(1000.f * length(next - place), 0.05f);
        fastest = std::max(fastest, largestTurn(pose, nextPose) / millimetres);
        place = next;
        pose = nextPose;
    }

    return fastest;
}
} // namespace

auto standsAsTall = test("Body/isAsTallAsItSaysAndStandsOnTheFloor") = []
{
    for (auto height: {1.6f, 1.75f, 1.9f})
    {
        auto body = BodyOnStage {{.shape = {.height = height}}};
        auto bounds = body.boundsIn(restPose(body.parts.skeleton));
        check(std::abs(bounds.maximum.y - height) < 0.01f);
        check(std::abs(bounds.minimum.y) < 0.006f);
        check(std::abs(bounds.maximum.x + bounds.minimum.x) < 0.02f);
        check(bounds.maximum.x - bounds.minimum.x < 0.5f * height);
    }
};

auto attachments = test("Body/neckAndWristsAreWhereTheHeaderSays") = []
{
    auto body = BodyOnStage {};
    const auto& parts = body.parts;
    auto pose = Pose {};
    pose.pelvis = restPose(parts.skeleton).pelvis;
    auto evaluated = body.posed(pose);
    auto place = [&](NodeHandle node)
    { return evaluated.worldMatrixOf(node.index).decompose(); };

    auto neck = place(parts.neckTop);
    check(length(neck.translation - Vec3 {0.f, 1.52f, -0.004f}) < 0.002f);
    check(length(neck.rotation * Vec3 {0.f, 0.f, 1.f} - Vec3 {0.f, 0.f, 1.f}) < 1e-3f);

    for (auto side: sides)
    {
        auto wrist = place(parts.wrists.on(side));
        auto sign = signOf(side);
        check(std::abs(wrist.translation.y - 0.83f) < 0.002f);
        check(std::abs(wrist.translation.x - sign * 0.177f) < 0.002f);

        // Hanging: fingers down, palms to the thighs.
        check(length(wrist.rotation * Vec3 {0.f, 0.f, 1.f} - Vec3 {0.f, -1.f, 0.f})
              < 1e-3f);
        check(length(wrist.rotation * Vec3 {0.f, 1.f, 0.f} - Vec3 {sign, 0.f, 0.f})
              < 1e-3f);
    }
};

auto handles = test("Body/everyHandleIsValid") = []
{
    auto body = BodyOnStage {};
    const auto& parts = body.parts;

    for (auto node: parts.joints)
        check(node.isValid());

    for (auto node: {parts.root, parts.neckTop, parts.lap, parts.seat, parts.hem})
        check(node.isValid());

    for (const auto& pair: {parts.wrists,
                            parts.shoulderTops,
                            parts.hips,
                            parts.knees,
                            parts.ankles,
                            parts.balls})
        check(pair.left.isValid() && pair.right.isValid()
              && pair.left.index != pair.right.index);
};

auto budget = test("Body/staysInBudget") = []
{
    for (auto isShorts: {false, true})
        for (auto kind: {ShoeKind::Trainers, ShoeKind::Sandals, ShoeKind::Bare})
        {
            auto options = BodyOptions {};
            options.outfit.trousers.isShorts = isShorts;
            options.outfit.shoes.kind = kind;
            options.hasPlaceholders = false;
            auto triangles = BodyOnStage {options}.triangles();
            check(triangles > 50000 && triangles < 190000);
        }
};

auto placeholders = test("Body/placeholdersCanBeLeftOut") = []
{
    auto body = BodyOnStage {{.hasPlaceholders = false}};
    auto top = body.boundsIn(restPose(body.parts.skeleton)).maximum.y;
    check(top > 1.5f && top < 1.58f);
};

auto prints = test("Body/printsAreLaidOnTheShirt") = []
{
    auto countPrints = [](const BodyOptions& options)
    {
        auto count = 0;
        auto body = BodyOnStage {options};

        for (const auto& node: body.builder.getModel().nodes)
            if (node.name.find("Print") != std::string::npos)
                ++count;

        return count;
    };

    auto options = BodyOptions {};
    check(countPrints(options) == 0);
    options.outfit.shirt.front = ShirtPrint {Canvas {64, 64}};
    options.outfit.shirt.back = ShirtPrint {Canvas {64, 64}, {0.2f, 0.1f}};
    check(countPrints(options) >= 4);
};

// At its edges it lies on the chest and on the sleeve, which are rigid.
auto shoulders = test("Body/shirtShouldersFollowTheChestAndTheArm") = []
{
    auto body = BodyOnStage {};
    const auto& model = body.builder.getModel();
    auto pose = restPose(body.parts.skeleton);
    pose[Joint::LeftUpperArm] = turnX(-80.f);
    pose[Joint::RightUpperArm] = turnX(-80.f);
    auto evaluated = body.posed(pose);
    auto found = 0;

    for (int node = 0; node < model.nodes.size(); ++node)
    {
        if (model.nodes[node].skinIndex < 0)
            continue;

        auto side = found++ == 0 ? Side::Left : Side::Right;
        auto palette = evaluated.skinPaletteOf(node);
        auto chest = evaluated.worldMatrixOf(body.parts.joint(Joint::Chest).index);
        auto arm = evaluated.worldMatrixOf(
            body.parts.joint(on(side, Joint::LeftUpperArm)).index);
        auto shoulder = transformPoint(arm, {});
        auto onChest = 0;
        auto onSleeve = 0;

        for (const auto& vertex:
             model.meshes[model.nodes[node].meshIndex].primitives[0].vertices)
        {
            auto sum = Vec3 {};
            auto weights = std::array {
                vertex.weights.x, vertex.weights.y, vertex.weights.z, vertex.weights.w};

            for (int i = 0; i < 4; ++i)
                sum = sum
                      + transformPoint(palette[vertex.joints[i]], vertex.position)
                            * weights[static_cast<std::size_t>(i)];

            auto place = transformPoint(evaluated.worldMatrixOf(node), sum);
            check(length(place - shoulder) < 0.2f);

            if (weights[0] > 0.999f)
            {
                auto local = transformPoint(chest.inverted(), place);
                check(local.y > 0.f && local.y < 0.2f);
                ++onChest;
            }

            if (weights[2] > 0.999f)
            {
                auto local = transformPoint(arm.inverted(), place);
                check(std::hypot(local.x, local.z) < 0.08f && local.y < 0.f);
                ++onSleeve;
            }
        }

        check(onChest > 20 && onSleeve > 20);
    }

    check(found == 2);
};

auto seats = test("Body/restsOnWhatItSitsOn") = []
{
    auto body = BodyOnStage {};
    const auto& skeleton = body.parts.skeleton;

    for (auto height: {0.4f, 0.5f})
    {
        auto placed = body.posed(sit(skeleton, {.seatHeight = height, .lean = 0.f}));
        auto seat = placed.worldMatrixOf(body.parts.seat.index).decompose();
        check(std::abs(seat.translation.y - height) < 0.005f);

        // The lap faces up, in front of the hips.
        auto lap = placed.worldMatrixOf(body.parts.lap.index).decompose();
        check(lap.translation.y > height + 0.1f && lap.translation.z > 0.15f);
        check((lap.rotation * Vec3 {0.f, 1.f, 0.f}).y > 0.9f);
    }

    for (const auto& pose: {stand(skeleton),
                            stand(skeleton, {.stance = 0.3f, .weightShift = 1.f}),
                            sit(skeleton),
                            kneel(skeleton),
                            kneel(skeleton, {.sitBack = 1.f}),
                            sitCrossLegged(skeleton),
                            lieBack(skeleton)})
    {
        auto lowest = body.boundsIn(pose).minimum.y;
        check(lowest > -0.03f && lowest < 0.03f);
    }
};

auto wristReaches = test("Body/wristReachesTargetsInRange") = []
{
    auto skeleton = makeSkeleton();

    for (const auto& base: {stand(skeleton), sit(skeleton, {.lean = 20.f})})
        for (auto side: sides)
            for (auto x: {-0.1f, 0.1f, 0.35f})
                for (auto up: {-0.3f, -0.1f, 0.15f, 0.3f})
                    for (auto z: {0.18f, 0.3f, 0.4f})
                    {
                        auto shoulder = placementsOf(skeleton, base)[indexOf(
                            on(side, Joint::LeftUpperArm))];
                        auto target =
                            shoulder.translation + Vec3 {signOf(side) * x, up, z};

                        // The arm is 0.54 m long.
                        if (length(target - shoulder.translation) > 0.53f)
                            continue;

                        auto turn = handTurn({-0.2f * signOf(side), -0.1f, 1.f},
                                             {0.f, -1.f, 0.f});
                        auto pose = base;
                        reachWrist(skeleton,
                                   pose,
                                   side,
                                   {.position = target, .rotation = turn});
                        check(length(wristOf(skeleton, pose, side) - target) < 0.001f);

                        auto held = placementsOf(skeleton, pose)[indexOf(
                            on(side, Joint::LeftHand))];
                        auto bend = degreesBetween({}, pose[on(side, Joint::LeftHand)]);

                        if (bend < 79.f)
                            check(degreesBetween(held.rotation, turn) < 0.2f);
                    }
};

auto grips = test("Body/gripLandsOnTheTarget") = []
{
    auto skeleton = makeSkeleton();
    auto pose = sit(skeleton);
    auto target = Vec3 {0.15f, 0.8f, 0.45f};
    auto grip = Vec3 {0.f, -0.02f, 0.17f};
    reachWrist(skeleton,
               pose,
               Side::Left,
               {.position = target,
                .rotation = handTurn({0.f, -0.3f, 1.f}, {0.f, -1.f, 0.f}),
                .grip = grip});
    auto hand = placementsOf(skeleton, pose)[indexOf(Joint::LeftHand)];
    check(length(hand.translation + hand.rotation * grip - target) < 0.001f);
};

auto outOfReach = test("Body/armStretchesTowardsTargetsOutOfReach") = []
{
    auto skeleton = makeSkeleton();
    auto base = stand(skeleton);
    auto farthest = 0.f;

    for (int i = 0; i < 100; ++i)
    {
        auto pose = base;
        auto distance = 0.4f + 0.02f * static_cast<float>(i);
        auto target = Vec3 {0.18f, 1.37f, distance};
        reachWrist(skeleton, pose, Side::Left, {.position = target});
        auto wrist = wristOf(skeleton, pose, Side::Left);

        // Ever farther, never shaking back, and on the way to the target.
        check(wrist.z > farthest - 1e-4f);
        check(std::abs(wrist.y - 1.37f) < 0.03f);
        farthest = wrist.z;
    }

    check(farthest > 0.52f && farthest < 0.65f);
};

auto steadyArms = test("Body/slowTargetsTurnArmsSlowly") = []
{
    auto skeleton = makeSkeleton();
    auto base = sit(skeleton);
    auto shoulder =
        placementsOf(skeleton, base)[indexOf(Joint::LeftUpperArm)].translation;

    auto solve = [&](const Vec3& target)
    {
        auto pose = base;
        reachWrist(skeleton, pose, Side::Left, {.position = target});
        return pose;
    };

    // All over the front of the body, from the lap to over the head, and out of
    // reach and back.
    auto wander = [&](float share)
    {
        auto turn = share * 2.f * std::numbers::pi_v<float>;
        auto away = 0.42f + 0.25f * std::sin(5.f * turn);
        auto yaw = -0.4f + 1.1f * std::sin(3.f * turn);
        auto pitch = 1.35f * std::sin(2.f * turn);
        return shoulder
               + Vec3 {std::sin(yaw) * std::cos(pitch),
                       std::sin(pitch),
                       std::cos(yaw) * std::cos(pitch)}
                     * away;
    };
    check(fastestTurn(solve, wander) < 1.5f);

    // With a hint, and a hand that keeps its turn.
    auto held = [&](const Vec3& target)
    {
        auto pose = base;
        reachWrist(skeleton,
                   pose,
                   Side::Left,
                   {.position = target,
                    .rotation = handTurn({0.f, 0.f, 1.f}, {0.f, -1.f, 0.f}),
                    .elbowHint = Vec3 {0.9f, 0.5f, -0.2f}});
        return pose;
    };
    auto sweepKeys = [](float share)
    {
        auto turn = share * 2.f * std::numbers::pi_v<float>;
        return Vec3 {0.1f + 0.35f * std::sin(turn), 0.8f + 0.03f * std::sin(9.f * turn), 0.38f};
    };
    check(fastestTurn(held, sweepKeys) < 1.f);
};

auto feetLand = test("Body/feetLandWhereTheyArePut") = []
{
    auto skeleton = makeSkeleton();
    auto base = sit(skeleton);

    for (auto side: sides)
        for (auto z: {0.2f, 0.4f, 0.55f})
        {
            auto pose = base;
            auto target = Vec3 {signOf(side) * 0.2f, 0.05f, z};
            placeFoot(skeleton,
                      pose,
                      side,
                      {.position = target, .rotation = turnX(12.f)});
            auto foot = placementsOf(skeleton, pose)[indexOf(on(side, Joint::LeftFoot))];
            auto sole = foot.translation
                        + foot.rotation * Vec3 {0.f, -skeleton.ankleHeight, 0.f};
            check(length(sole - target) < 0.002f);

            // Knees bend forwards only.
            check(pose[on(side, Joint::LeftShin)].x >= 0.f);
        }

    auto solve = [&](const Vec3& target)
    {
        auto pose = base;
        placeFoot(skeleton, pose, Side::Right, {.position = target});
        return pose;
    };
    auto circle = [](float share)
    {
        auto turn = share * 2.f * std::numbers::pi_v<float>;
        return Vec3 {-0.15f + 0.2f * std::sin(turn), 0.1f + 0.1f * std::cos(3.f * turn), 0.4f + 0.3f * std::cos(turn)};
    };
    check(fastestTurn(solve, circle) < 1.5f);
};

auto looks = test("Body/looksAtPointsAndLetsGoBehind") = []
{
    auto skeleton = makeSkeleton();
    auto base = stand(skeleton);

    for (const auto& point: {Vec3 {0.8f, 1.2f, 1.5f}, Vec3 {-0.5f, 2.f, 1.5f}, Vec3 {0.f, 1.15f, 0.9f}})
    {
        auto pose = base;
        aimAtPoint(skeleton, pose, point);
        auto head = placementsOf(skeleton, pose)[indexOf(Joint::Head)];
        auto eyes = head.translation + head.rotation * Vec3 {0.f, 0.1f, 0.f};
        auto facing = head.rotation * Vec3 {0.f, 0.f, 1.f};
        check(dot(facing, normalize(point - eyes)) > 0.99f);
    }

    auto solve = [&](const Vec3& point)
    {
        auto pose = base;
        aimAtPoint(skeleton, pose, point);
        return pose;
    };
    auto aroundHead = [](float share)
    {
        auto turn = share * 2.f * std::numbers::pi_v<float>;
        return Vec3 {2.f * std::sin(turn), 1.5f, 2.f * std::cos(turn)};
    };
    check(fastestTurn(solve, aroundHead) < 0.2f);

    // Something on the floor: the chin stays off the collar.
    auto bowed = solve({0.f, 0.f, 0.5f});
    check(degreesBetween({}, bowed[Joint::Neck] * bowed[Joint::Head]) < 38.f);
};

auto mirrors = test("Body/mirrorsAndBlendsPoses") = []
{
    auto skeleton = makeSkeleton();
    auto pose = sit(skeleton);
    leanTorso(pose, 5.f, 10.f, 15.f);
    reachWrist(skeleton,
               pose,
               Side::Left,
               {.position = {0.3f, 1.f, 0.35f},
                .rotation = handTurn({0.f, 0.f, 1.f}, {0.f, -1.f, 0.f})});

    auto other = mirrored(pose);
    auto left = placementsOf(skeleton, pose);
    auto right = placementsOf(skeleton, other);

    for (int i = 0; i < jointCount; ++i)
    {
        auto joint = static_cast<Joint>(i);
        auto isLeft = joint >= Joint::LeftCollar && joint < Joint::RightCollar;
        auto twin = isLeft ? on(Side::Right, joint) : joint;

        if (joint >= Joint::RightCollar)
            continue;

        auto place = left[indexOf(joint)].translation;
        place.x = -place.x;
        check(length(right[indexOf(twin)].translation - place) < 1e-3f);
    }

    check(largestTurn(mirrored(other), pose) < 0.1f);
    check(largestTurn(blend(pose, other, 0.f), pose) < 0.1f);
    check(largestTurn(blend(pose, other, 1.f), other) < 0.1f);
    check(largestTurn(blend(pose, other, 0.5f), mirrored(blend(pose, other, 0.5f)))
          < 0.5f);
};

auto isFast = test("Body/posingIsFast") = []
{
    auto skeleton = makeSkeleton();
    auto start = std::chrono::steady_clock::now();
    auto sum = 0.f;

    for (int i = 0; i < 1000; ++i)
    {
        auto pose = sit(skeleton);

        for (auto side: sides)
            reachWrist(skeleton,
                       pose,
                       side,
                       {.position = {signOf(side) * 0.2f, 0.8f, 0.4f},
                        .rotation = handTurn({0.f, 0.f, 1.f}, {0.f, -1.f, 0.f})});

        aimAtPoint(skeleton, pose, {0.f, 0.7f, 0.7f});
        sum += pose[Joint::Head].x;
    }

    auto seconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start);
    check(std::isfinite(sum));
    check(seconds.count() < 0.5);
};
