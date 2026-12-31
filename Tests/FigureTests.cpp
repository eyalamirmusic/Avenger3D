#include "Film/Characters/Figure.h"
#include "Film/Characters/NeckFold.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
constexpr auto sides = std::array {Side::Left, Side::Right};

struct FigureOnStage
{
    explicit FigureOnStage(const FigureOptions& options = {})
        : parts(addFigure(builder, options))
    {
    }

    StagePose staged(const FigurePose& pose) const
    {
        auto stage = StagePose {builder.getModel()};
        applyFigurePose(stage, parts, pose);
        return stage;
    }

    TRS nodeIn(const FigurePose& pose, NodeHandle node) const
    {
        auto stage = staged(pose);
        auto evaluated =
            EACPModels::evaluatePose(builder.getModel(), stage.getPose());
        return evaluated.worldMatrixOf(node.index).decompose();
    }

    int trianglesOf(NodeHandle node) const
    {
        const auto& model = builder.getModel();
        auto mesh = model.nodes[node.index].meshIndex;
        return mesh < 0 ? 0 : Shapes::triangleCount(model.meshes[mesh].primitives[0]);
    }

    int triangles() const
    {
        auto count = 0;

        for (int i = 0; i < builder.getModel().nodes.size(); ++i)
            count += trianglesOf({i});

        return count;
    }

    mutable StageBuilder builder;
    FigureParts parts;
};

const FigureOnStage& figure()
{
    static const auto made = FigureOnStage {
        {.shape = {.height = 1.8f}, .placement = at({0.4f, 0.f, -0.3f}, turnY(20.f))}};
    return made;
}

// Someone at a table that is turned and away from the stage's middle.
FigurePose seated()
{
    return seatAt(figure().parts,
                  {.seat = {1.f, 0.47f, -0.5f}, .facing = 35.f, .lean = 10.f});
}

Vec3 ahead(const FigurePose& pose, const Vec3& point)
{
    return combined(pose.place, at(point)).translation;
}

float largestTurn(const FigurePose& a, const FigurePose& b)
{
    auto largest = 0.f;

    for (std::size_t i = 0; i < a.body.turns.size(); ++i)
    {
        auto between = a.body.turns[i].conjugate() * b.body.turns[i];
        largest = std::max(
            largest,
            2.f * std::atan2(length(between.xyz()), std::abs(between.w)) * 57.2958f);
    }

    return largest;
}
} // namespace

auto figureBudget = test("Figure/staysInTheTriangleBudget") = []
{
    for (auto member: castMembers)
    {
        auto person = FigureOnStage {{.head = castHead(member)}};
        auto count = person.triangles();
        const auto& parts = person.parts;
        auto hands = 0;

        for (auto node: {parts.left.root, parts.left.palmEdge, parts.left.thumbWeb})
            hands += person.trianglesOf(node);

        for (const auto& finger: parts.left.fingers)
            for (auto node: finger)
                hands += person.trianglesOf(node);

        std::printf("%s: %d triangles, head %d, a hand %d without nails, body %d\n",
                    castName(member),
                    count,
                    parts.head.triangles,
                    hands,
                    count - parts.head.triangles - 2 * hands);
        check(count < 220000);
        check(parts.head.triangles < 82000);
        check(hands < 26000);
    }
};

auto figureJoins = test("Figure/headAndHandsSitOnTheBody") = []
{
    const auto& parts = figure().parts;
    auto pose = standAt(parts, {.position = {0.2f, 0.f, 0.1f}});
    pose.body[Joint::Head] = turnX(20.f);
    auto neck = figure().nodeIn(pose, parts.body.neckTop);
    auto head = figure().nodeIn(pose, parts.head.root);
    check(length(neck.translation - head.translation) < 1e-4f);

    for (auto side: sides)
    {
        auto wrist = figure().nodeIn(pose, parts.body.wrists.on(side));
        auto hand = figure().nodeIn(pose, parts.hand(side).root);
        check(length(wrist.translation - hand.translation) < 1e-4f);
    }

    const auto& meshes = figure().builder.getModel().meshes;
    check(std::none_of(meshes.begin(),
                       meshes.end(),
                       [](const auto& mesh)
                       { return mesh.name.find("Placeholder") != std::string::npos; }));
};

auto figureNeckFold = test("Figure/neckFoldShowsOnlyWhenTheHeadTurnsUpOrDown") = []
{
    const auto& parts = figure().parts;
    auto pose = standAt(parts, {});
    auto fold = parts.neckFold;
    auto isHidden = [&](const Quat& head)
    {
        pose.body[Joint::Head] = head;
        auto evaluated = figure().staged(pose).evaluate();

        // Hidden nodes are a speck far below the floor.
        return evaluated.worldMatrixOf(fold.index).decompose().translation.y < -100.f;
    };
    auto weightsSum = [&](const Quat& head)
    {
        pose.body[Joint::Head] = head;
        auto stage = figure().staged(pose);
        auto sum = 0.f;

        for (auto weight: stage.getPose().weights[fold.index])
        {
            check(weight >= 0.f);
            sum += weight;
        }

        return sum;
    };

    check(isHidden({}));
    check(isHidden(turnY(40.f)));
    check(isHidden(turnX(-12.f)));
    check(isHidden(turnX(10.f)));
    check(!isHidden(turnX(-20.f)));
    check(!isHidden(turnY(30.f) * turnX(20.f)));

    // Always between modelled turns, never on its way to the mesh as built, which
    // is deep in the neck: it would cut through the skin.
    for (auto pitch: {-70.f, -40.f, -30.f, -20.f, -14.f, 12.f, 15.f, 22.f, 30.f, 50.f})
        check(std::abs(weightsSum(turnY(25.f) * turnX(pitch)) - 1.f) < 1e-3f);

    // A bridge between jaw and neck: never far from the neck, never folded over.
    const auto& model = figure().builder.getModel();
    const auto& mesh = model.meshes[model.nodes[fold.index].meshIndex].primitives[0];
    check(mesh.morphTargets.size() == 8);

    // Traced light sees it as built, however the head is turned: that has to be
    // inside the neck, or it throws shadows on the skin.
    auto neck = NeckForm {parts.body.skeleton};
    auto highest = -1.f;

    for (const auto& vertex: mesh.vertices)
        highest = std::max(highest, neck.distance(vertex.position));

    std::printf("Neck fold: %d triangles, as built %.1f mm from the neck's skin\n",
                Shapes::triangleCount(mesh),
                1000.f * highest);
    check(highest < -0.004f);

    for (const auto& target: mesh.morphTargets)
        for (int i = 0; i < mesh.vertices.size(); ++i)
        {
            auto place = mesh.vertices[i].position + target.positions[i];
            check(std::hypot(place.x, place.z) < 0.115f);
            check(place.y > -0.12f && place.y < 0.08f);
        }
};

auto figureNape = test("Figure/onlyAStrongNeckHasANape") = []
{
    check(!figure().parts.nape.isValid());

    auto person = FigureOnStage {{.head = castHead(CastMember::Jordan)}};
    auto nape = person.parts.nape;
    check(nape.isValid());

    const auto& model = person.builder.getModel();
    const auto& node = model.nodes[nape.index];
    const auto& mesh = model.meshes[node.meshIndex].primitives[0];
    std::printf("Nape: %d triangles\n", Shapes::triangleCount(mesh));
    check(Shapes::triangleCount(mesh) < 5000);
    check(model.skins[node.skinIndex].joints.size() == 3);

    // Its first and last line are the same, rolled up or not, or it would part
    // along the spine.
    const auto& folds = mesh.morphTargets[0];
    auto stride = 1;

    while (mesh.vertices[stride].uv0.x > 0.f)
        ++stride;

    for (int i = 0; i < mesh.vertices.size(); i += stride)
    {
        auto last = i + stride - 1;
        check(length(mesh.vertices[i].position - mesh.vertices[last].position) < 1e-6f);
        check(length(folds.positions[i] - folds.positions[last]) < 1e-6f);
    }

    auto foldsAt = [&](float pitch)
    {
        auto pose = standAt(person.parts, {});
        pose.body[Joint::Head] = turnX(pitch);
        return person.staged(pose).getPose().weights[nape.index][0];
    };

    check(foldsAt(25.f) == 0.f);
    check(foldsAt(0.f) == 0.f);
    check(foldsAt(-25.f) == 1.f);
};

auto figureTouches = test("Figure/fingertipsLandOnPoints") = []
{
    const auto& parts = figure().parts;

    for (auto side: sides)
        for (auto x: {0.05f, 0.2f, 0.35f})
            for (auto z: {0.3f, 0.42f})
                for (auto finger: {Finger::Thumb, Finger::Index, Finger::Little})
                {
                    auto pose = seated();
                    pose.hand(side) = keyboardHand(parts.hand(side).skeleton);
                    auto point = ahead(pose, {signOf(side) * x, 0.75f, z});
                    auto down = Vec3 {0.f, -1.f, 0.f};
                    auto miss = touchWith(parts, pose, side, finger, point, down);
                    auto tip = fingertipOf(parts, pose, side, finger);
                    auto touch = tip.centre + down * tip.radius;
                    check(miss < 0.002f);
                    check(length(touch - point) < 0.002f);

                    auto palm = heldIn(parts, pose, side).rotation * down;
                    check(dot(palm, down) > 0.99f);

                    // As drawn, not as computed.
                    const auto& last =
                        parts.hand(side).fingers[static_cast<std::size_t>(finger)][2];
                    auto stage = figure().staged(pose);
                    const auto& model = figure().builder.getModel();
                    auto evaluated = EACPModels::evaluatePose(model, stage.getPose());
                    auto lowest = 10.f;

                    for (const auto& vertex:
                         model.meshes[model.nodes[last.index].meshIndex]
                             .primitives[0]
                             .vertices)
                        lowest = std::min(
                            lowest,
                            transformPoint(evaluated.worldMatrixOf(last.index),
                                           vertex.position)
                                .y);

                    check(std::abs(lowest - point.y) < 0.002f);
                }
};

auto figureChords = test("Figure/otherFingersBendToTheirPoints") = []
{
    const auto& parts = figure().parts;
    auto pose = seated();
    pose.right = keyboardHand(parts.right.skeleton);
    auto up = Vec3 {0.f, 1.f, 0.f};
    auto key = [&](float x) { return ahead(pose, {x, 0.75f, 0.4f}); };
    touchWith(parts, pose, Side::Right, Finger::Middle, key(-0.2f), up * -1.f);
    auto place = key(-0.225f);
    check(bendFingerTo(parts, pose, Side::Right, Finger::Ring, place, up) < 0.002f);
    auto tip = fingertipOf(parts, pose, Side::Right, Finger::Ring);
    check(std::abs(length(tip.centre - place) - tip.radius) < 0.002f);
};

auto figureHolds = test("Figure/handsGripFramesAndCarryThings") = []
{
    const auto& parts = figure().parts;

    for (auto side: sides)
    {
        auto pose = seated();
        const auto& skeleton = parts.hand(side).skeleton;
        pose.hand(side) = stickHand(skeleton);

        // The hand's own bend counts as well.
        pose.hand(side).wristBend = 10.f;
        auto inHand = stickInHand(skeleton);
        auto stick =
            at(ahead(pose, {signOf(side) * 0.2f, 0.85f, 0.42f}),
               pose.place.rotation * turnY(signOf(side) * -20.f) * turnX(10.f));
        check(holdAt(parts, pose, side, stick, inHand) < 0.002f);

        auto held = heldIn(parts, pose, side, inHand);
        check(length(held.translation - stick.translation) < 0.002f);
        check(dot(held.rotation * Vec3 {0.f, 0.f, 1.f},
                  stick.rotation * Vec3 {0.f, 0.f, 1.f})
              > 0.999f);

        // The hand's node with the thing hung from it is there too.
        auto drawn = combined(figure().nodeIn(pose, parts.hand(side).root), inHand);
        check(length(drawn.translation - held.translation) < 1e-3f);
    }
};

auto figureIsSteady = test("Figure/slowTargetsMoveTheFigureSlowly") = []
{
    const auto& parts = figure().parts;
    auto start = seated();
    start.left = pointingHand(1.f);

    auto solve = [&](float share)
    {
        auto pose = start;
        auto turn = 6.28318f * share;
        lookAt(parts, pose, ahead(pose, {2.f * std::sin(turn), 0.9f, 1.f + 0.6f * std::cos(turn)}));
        auto palm = Vec3 {0.6f * std::sin(turn), -1.f, 1.5f * std::cos(2.f * turn)};
        touchWith(parts,
                  pose,
                  Side::Left,
                  Finger::Index,
                  ahead(pose, {0.2f + 0.15f * std::sin(turn), 0.9f + 0.1f * std::cos(3.f * turn), 0.35f}),
                  palm);
        return pose;
    };

    auto before = solve(0.f);

    for (int step = 1; step <= 3000; ++step)
    {
        auto pose = solve(static_cast<float>(step) / 3000.f);
        check(largestTurn(before, pose) < 3.f);
        check(length(pose.face.gaze - before.face.gaze) < 2.f);
        before = pose;
    }
};

auto figureOutfits = test("Figure/oneOutfitAndOneSetOfAccessoriesShow") = []
{
    auto options = FigureOptions {.head = castHead(CastMember::Vocalist)};
    auto second = Outfit {};
    second.shirt.colour = {0.5f, 0.5f, 0.5f};
    auto third = second;
    third.trousers.isShorts = true;
    third.shoes.kind = ShoeKind::Bare;
    options.outfits.add(second);
    options.outfits.add(third);
    options.head.moreAccessories = {{.glasses = options.head.glasses},
                                    {.glasses = GlassesStyle::Wraparound}};
    auto person = FigureOnStage {options};
    const auto& parts = person.parts;
    const auto& outfits = parts.body.outfits;
    check(outfits.size() == 3);

    // The same trousers and shoes are there once.
    auto shared = 0;
    auto extra = 0;

    for (auto node: outfits[1])
    {
        auto isShared = false;

        for (auto other: outfits[0])
            isShared = isShared || node.index == other.index;

        shared += isShared;
        extra += isShared ? 0 : person.trianglesOf(node);
    }

    check(shared > 4);
    std::printf("Another shirt: %d triangles\n", extra);
    check(extra < 45000);

    auto isShown = [](const EACPModels::EvaluatedPose& pose, NodeHandle node)
    {
        auto world = pose.worldMatrixOf(node.index);
        auto across = transformPoint(world, {1.f, 0.f, 0.f})
                      - transformPoint(world, {0.f, 0.f, 0.f});
        return length(across) > 0.1f;
    };

    for (int chosen = 0; chosen < 3; ++chosen)
    {
        auto pose = standAt(parts, {});
        pose.outfit = chosen;
        pose.accessories = chosen;
        auto evaluated = person.staged(pose).evaluate();
        auto wanted = std::set<int> {};

        for (auto node: outfits[chosen])
            wanted.insert(node.index);

        for (const auto& outfit: outfits)
            for (auto node: outfit)
                check(isShown(evaluated, node) == wanted.contains(node.index));

        const auto& worn = parts.head.accessories;
        check(isShown(evaluated, worn[0].headphones) == (chosen == 0));
        check(isShown(evaluated, worn[0].glasses) == (chosen < 2));
        check(isShown(evaluated, worn[2].glasses) == (chosen == 2));
    }
};

auto figurePointsMatch = test("Figure/pointsAreWhereTheNodesAre") = []
{
    const auto& parts = figure().parts;
    auto pose = seated();
    lookAt(parts, pose, ahead(pose, {0.4f, 0.9f, 1.f}));
    auto points = pointsOf(parts, pose);
    auto isAt = [&](const Vec3& point, NodeHandle node)
    { return length(figure().nodeIn(pose, node).translation - point) < 1e-3f; };

    check(isAt(points.mouth.translation, parts.head.mouthAnchor));
    check(isAt(points.eyes[0], parts.head.eyes[0]));
    check(isAt(points.eyes[1], parts.head.eyes[1]));
    check(isAt(points.shoulderTops[0], parts.body.shoulderTops.left));
    check(isAt(points.shoulderTops[1], parts.body.shoulderTops.right));
    check(isAt(points.lap.translation, parts.body.lap));
    check(isAt(points.soles[0].translation, parts.body.balls.left));
    check(isAt(points.soles[1].translation, parts.body.balls.right));
};

auto figureFeet = test("Figure/sitsAndStandsWhereItIsPut") = []
{
    const auto& parts = figure().parts;
    auto left = FootPlace {.position = {1.35f, 0.04f, 0.f}, .heelUp = -12.f};
    auto right = FootPlace {.position = {0.95f, 0.f, 0.05f}};
    auto pose = seatAt(parts,
                       {.seat = {1.f, 0.47f, -0.5f},
                        .facing = 15.f,
                        .leftFoot = left,
                        .rightFoot = right});
    auto points = pointsOf(parts, pose);
    check(length(points.soles[0].translation - left.position) < 0.002f);
    check(length(points.soles[1].translation - right.position) < 0.002f);
    auto seat = figure().nodeIn(pose, parts.body.seat).translation;
    check(std::abs(seat.y - 0.47f) < 0.012f);

    // A long step: the hips come down for it.
    left.position = {0.3f, 0.f, 0.5f};
    left.heelUp = 0.f;
    right.position = {-0.25f, 0.f, -0.2f};
    pose = standAt(parts, {.position = {0.f, 0.f, 0.1f}, .leftFoot = left, .rightFoot = right});
    points = pointsOf(parts, pose);
    check(length(points.soles[0].translation - left.position) < 0.002f);
    check(length(points.soles[1].translation - right.position) < 0.002f);
};

auto figureLooks = test("Figure/eyesMeetThePoint") = []
{
    const auto& parts = figure().parts;

    for (auto x: {-0.6f, 0.f, 0.5f})
        for (auto y: {0.8f, 1.2f, 1.7f})
        {
            auto pose = seated();
            auto point = ahead(pose, {x, y, 1.1f});
            lookAt(parts, pose, point);
            auto points = pointsOf(parts, pose);
            auto eyes = (points.eyes[0] + points.eyes[1]) * 0.5f;
            auto gaze = points.mouth.rotation * turnY(pose.face.gaze.x)
                        * turnX(-pose.face.gaze.y) * Vec3 {0.f, 0.f, 1.f};
            check(dot(gaze, normalize(point - eyes)) > 0.9995f);
        }
};

auto figureBlends = test("Figure/blendsBetweenPoses") = []
{
    const auto& parts = figure().parts;
    auto from = standAt(parts, {});
    auto to = seated();
    to.outfit = 1;
    to.face.jawOpen = 1.f;
    check(length(blend(from, to, 0.f).place.translation - from.place.translation) < 1e-5f);
    check(length(blend(from, to, 1.f).place.translation - to.place.translation) < 1e-5f);
    check(blend(from, to, 0.4f).outfit == 0 && blend(from, to, 0.6f).outfit == 1);
    check(std::abs(blend(from, to, 0.5f).face.jawOpen - 0.5f) < 1e-5f);
};
