#include "Film/Characters/Figure.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
using eacp::Maths::dot;
using EACPModels::length;
using EACPModels::Mat4;
using EACPModels::Primitive;

constexpr auto allFingers = std::array {
    Finger::Thumb, Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

struct TestHand
{
    explicit TestHand(const HandOptions& options = {})
        : parts(addHand(builder, options))
    {
    }

    EACPModels::EvaluatedPose posed(const HandPose& hand)
    {
        auto pose = StagePose {builder.getModel()};
        applyHandPose(pose, parts, hand);
        return EACPModels::evaluatePose(builder.getModel(), pose.getPose());
    }

    const Primitive& meshOf(int node)
    {
        const auto& model = builder.getModel();
        return model.meshes[model.nodes[node].meshIndex].primitives[0];
    }

    int nodeCount() { return builder.getModel().nodes.size(); }

    // Every vertex of the hand, or of one node, in wrist space.
    void visit(const EACPModels::EvaluatedPose& pose,
               int node,
               const std::function<void(const Vec3&)>& use)
    {
        auto matrix = pose.worldMatrixOf(node);

        for (const auto& vertex: meshOf(node).vertices)
            use(transformPoint(matrix, vertex.position));
    }

    EACPModels::Bounds boundsIn(const HandPose& hand)
    {
        auto pose = posed(hand);
        auto bounds = EACPModels::Bounds {};

        for (int node = 0; node < nodeCount(); ++node)
            visit(pose, node, [&](const Vec3& point) { bounds.include(point); });

        return bounds;
    }

    int triangles()
    {
        auto count = 0;

        for (int node = 0; node < nodeCount(); ++node)
            count += Shapes::triangleCount(meshOf(node));

        return count;
    }

    StageBuilder builder;
    HandParts parts;
};

TestHand& rightHand()
{
    static auto hand = TestHand {};
    return hand;
}

EACPModels::Vector<HandPose> namedPoses(const HandSkeleton& skeleton)
{
    return {relaxedHand(),
            flatHand(),
            fistHand(),
            openHand(),
            pointingHand(1.f),
            keyboardHand(skeleton),
            frettingHand(skeleton, {}),
            barreHand(skeleton, {}),
            pickHand(skeleton),
            pluckingHand(),
            stickHand(skeleton),
            tabletHand(skeleton)};
}
} // namespace

auto handBuilds = test("Hands/buildsAtItsStatedSize") = []
{
    auto& hand = rightHand();
    auto straight = HandPose {};
    straight.thumb.spread = 0.f;
    auto bounds = hand.boundsIn(straight);

    check(std::abs(bounds.maximum.z - 0.19f) < 0.003f);

    // As round behind the wrist as it is thick there.
    check(std::abs(bounds.minimum.z + 0.0193f) < 0.003f);

    // Thinning the mesh keeps slightly different points on each compiler.
    check(bounds.maximum.y < 0.0202f);
    check(hand.triangles() < 26000);

    check(hand.parts.root.isValid());
    check(hand.parts.palmEdge.isValid());
    check(hand.parts.thumbWeb.isValid());

    for (const auto& finger: hand.parts.fingers)
        for (auto node: finger)
            check(node.isValid());

    auto small = TestHand {{.size = 0.17f}};
    check(std::abs(small.boundsIn(straight).maximum.z - 0.17f) < 0.003f);
};

auto bonyHands = test("Hands/bonyHandsKeepTheirJointsAndTheirSize") = []
{
    auto straight = HandPose {};
    straight.thumb.spread = 0.f;

    for (auto boniness: {0.f, 1.f})
    {
        auto hand = TestHand {{.boniness = boniness, .veins = boniness}};
        auto bounds = hand.boundsIn(straight);
        check(std::abs(bounds.maximum.z - 0.19f) < 0.003f);
        check(bounds.maximum.y < 0.0202f);
        check(hand.triangles() < 26000);

        for (size_t finger = 0; finger < 5; ++finger)
            for (size_t part = 0; part < 3; ++part)
            {
                auto placeOf = [&](TestHand& each)
                {
                    auto node = each.parts.fingers[finger][part].index;
                    return each.builder.getModel().nodes[node].local.translation;
                };
                check(length(placeOf(hand) - placeOf(rightHand())) < 1e-6f);
            }

        // The pads stay where the strings and the keys are.
        auto pose = keyboardHand(hand.parts.skeleton);
        auto evaluated = hand.posed(pose);

        for (auto finger: allFingers)
        {
            auto tip = fingertip(hand.parts.skeleton, pose, finger);
            auto node = hand.parts.fingers[size_t(finger)][2].index;
            auto matrix = evaluated.worldMatrixOf(node);
            const auto& mesh = hand.meshOf(node);
            auto nearest = 1.f;

            // The middles of the triangles: a flat pad needs few corners.
            for (int i = 0; i < mesh.indices.size(); i += 3)
            {
                auto middle = Vec3 {};

                for (int j = 0; j < 3; ++j)
                    middle += mesh.vertices[int(mesh.indices[i + j])].position / 3.f;

                nearest = std::min(
                    nearest, length(transformPoint(matrix, middle) - tip.position));
            }

            check(nearest < 0.001f);
        }
    }
};

auto handPicture = test("Hands/everyPieceOfSkinHasItsPlaceInThePicture") = []
{
    auto& hand = rightHand();
    const auto& model = hand.builder.getModel();

    for (int node = 0; node < hand.nodeCount(); ++node)
    {
        if (model.nodes[node].meshIndex < 0)
            continue;

        const auto& mesh = hand.meshOf(node);

        if (model.materials[mesh.materialIndex].name != "HandSkin")
            continue;

        auto stretched = 0;

        for (const auto& vertex: mesh.vertices)
        {
            check(vertex.uv0.x > 0.f && vertex.uv0.x < 0.36f);
            check(vertex.uv0.y > 0.f && vertex.uv0.y < 0.36f);
        }

        // The palm's pieces have hidden faces where they are cut apart.
        if (node == hand.parts.root.index || node == hand.parts.palmEdge.index)
            continue;

        // No triangle runs right across a chart.
        for (int i = 0; i < mesh.indices.size(); i += 3)
            for (int j = 0; j < 3; ++j)
            {
                const auto& a = mesh.vertices[int(mesh.indices[i + j])];
                const auto& b = mesh.vertices[int(mesh.indices[i + (j + 1) % 3])];
                stretched += std::abs(a.uv0.x - b.uv0.x) > 0.045f ? 1 : 0;
            }

        // But for those round the points where a chart is pinched together.
        check(stretched < 8);
    }
};

auto handsShareMeshes = test("Hands/equalHandsShareTheirMeshes") = []
{
    auto builder = StageBuilder {};
    addHand(builder);
    auto count = builder.getModel().meshes.size();
    addHand(builder);
    check(builder.getModel().meshes.size() == count);
};

auto handMirror = test("Hands/leftIsTheMirrorImage") = []
{
    auto& right = rightHand();
    auto left = TestHand {{.side = HandSide::Left}};
    auto pose = stickHand(right.parts.skeleton);
    pose.wristBend = 12.f;
    pose.wristTilt = -9.f;
    auto rightPose = right.posed(pose);
    auto leftPose = left.posed(pose);
    auto worst = 0.f;
    check(left.nodeCount() == right.nodeCount());

    for (int node = 0; node < right.nodeCount(); ++node)
    {
        const auto& a = right.meshOf(node);
        const auto& b = left.meshOf(node);
        check(a.vertices.size() == b.vertices.size());
        check(Shapes::volumeOf(a) > 0.f);
        check(Shapes::volumeOf(b) > 0.f);

        auto toA = rightPose.worldMatrixOf(node);
        auto toB = leftPose.worldMatrixOf(node);

        for (int i = 0; i < a.vertices.size(); ++i)
        {
            auto mirror = mirroredPlace(transformPoint(toA, a.vertices[i].position));
            auto point = transformPoint(toB, b.vertices[i].position);
            worst = std::max(worst, length(mirror - point));
        }

        // Each face turned the way its normals point.
        auto inward = 0;

        for (int i = 0; i < b.indices.size(); i += 3)
        {
            const auto& p = b.vertices[int(b.indices[i])];
            const auto& q = b.vertices[int(b.indices[i + 1])];
            const auto& r = b.vertices[int(b.indices[i + 2])];
            auto face = cross(q.position - p.position, r.position - p.position);
            inward += dot(face, p.normal + q.normal + r.normal) < 0.f ? 1 : 0;
        }

        check(inward == 0);
    }

    check(worst < 1e-5f);

    for (auto finger: allFingers)
    {
        auto a = fingertip(right.parts.skeleton, pose, finger);
        auto b = fingertip(left.parts.skeleton, pose, finger);
        check(length(mirroredPlace(a.position) - b.position) < 1e-5f);
        check(length(mirroredPlace(a.normal) - b.normal) < 1e-5f);
    }
};

auto tipsMatch = test("Hands/fingertipsAreWhereTheMeshIs") = []
{
    auto& hand = rightHand();

    for (auto pose: namedPoses(hand.parts.skeleton))
    {
        pose.wristBend = -8.f;
        auto evaluated = hand.posed(pose);

        for (auto finger: allFingers)
        {
            auto tip = fingertip(hand.parts.skeleton, pose, finger);
            auto nearest = 1.f;
            hand.visit(evaluated,
                       hand.parts.fingers[size_t(finger)][2].index,
                       [&](const Vec3& point)
                       { nearest = std::min(nearest, length(point - tip.position)); });
            // To the nearest vertex, not the surface: each compiler's simplified
            // mesh keeps other ones (up to 0.96 mm with clang and gcc, 1.13 with MSVC).
            check(nearest < 0.0015f);
            check(std::abs(length(tip.normal) - 1.f) < 1e-4f);
        }
    }
};

auto reaches = test("Hands/fingertipsReachTheirTargets") = []
{
    for (auto side: {HandSide::Left, HandSide::Right})
    {
        auto skeleton = makeHandSkeleton(side);
        auto from = keyboardHand(skeleton);
        auto worst = 0.f;

        for (auto finger: allFingers)
        {
            auto start = fingertip(skeleton, from, finger).position;

            for (auto x: {-0.006f, 0.f, 0.006f})
                for (auto y: {-0.01f, 0.f, 0.007f})
                    for (auto z: {-0.007f, 0.f, 0.005f})
                    {
                        auto target = start + Vec3 {x, y, z};
                        auto reach = reachWith(skeleton, from, finger, target);
                        auto tip = fingertip(skeleton, reach.pose, finger);
                        worst = std::max(worst, length(tip.position - target));
                        check(std::abs(reach.miss - length(tip.position - target))
                              < 1e-4f);
                    }
        }

        check(worst < 0.001f);
    }
};

auto reachIsSteady = test("Hands/reachingIsSteady") = []
{
    auto skeleton = makeHandSkeleton();
    auto from = keyboardHand(skeleton);

    for (auto finger: allFingers)
    {
        auto start = fingertip(skeleton, from, finger).centre;
        auto before = HandPose {};
        auto worst = 0.f;

        // A slow circle, 0.1 mm at a time.
        for (int i = 0; i < 400; ++i)
        {
            auto angle = static_cast<float>(i) * 0.0157f;
            auto target = start
                          + Vec3 {std::sin(angle),
                                  0.5f * std::sin(2.f * angle),
                                  std::cos(angle) - 1.f}
                                * 0.0065f;
            auto now = reachWith(skeleton, from, finger, target).pose;

            for (int joint = 0; joint < 3 && i > 0; ++joint)
            {
                auto curl = [&](const HandPose& pose)
                {
                    return finger == Finger::Thumb
                               ? pose.thumb.curl[size_t(joint)]
                               : pose.finger(finger).curl[size_t(joint)];
                };
                worst = std::max(worst, std::abs(curl(now) - curl(before)));
            }

            before = now;
        }

        check(worst < 1.5f);
    }
};

auto farTargets = test("Hands/unreachableTargetsAreMissedCleanly") = []
{
    auto skeleton = makeHandSkeleton();

    for (auto finger: allFingers)
        for (auto target: {Vec3 {0.f, 0.f, 0.6f}, Vec3 {}, Vec3 {0.2f, 0.3f, -0.1f}})
        {
            auto reach = reachWith(skeleton, relaxedHand(), finger, target);
            check(std::isfinite(reach.miss));
            check(reach.miss > 0.f);
        }
};

auto gripsHold = test("Hands/gripsTouchWhatTheyHold") = []
{
    for (auto side: {HandSide::Left, HandSide::Right})
    {
        auto skeleton = makeHandSkeleton(side);

        auto keys = KeyboardGrip {.pressed = {0.f, 1.f, 0.f, 1.f, 0.f}};
        auto playing = keyboardHand(skeleton, keys);

        for (auto finger: allFingers)
        {
            auto tip = fingertip(skeleton, playing, finger);
            auto height = tip.centre.y - tip.radius;
            auto wanted = -keyboardHandHeight(skeleton)
                          - 0.01f * keys.pressed[size_t(finger)];
            check(std::abs(height - wanted) < 0.001f);
        }

        auto neck = neckInHand(skeleton);
        auto fretting = frettingHand(skeleton,
                                     {{{.string = 1.f},
                                       {.string = 3.f},
                                       {.string = 4.f},
                                       {.string = 2.f}}});

        auto inNeck = [&](const HandPose& pose, Finger finger)
        {
            auto centre = fingertip(skeleton, pose, finger).centre;
            return neck.rotation.conjugate() * (centre - neck.translation);
        };

        for (auto finger: {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little})
        {
            auto radius = skeleton.digits[size_t(finger)].radii[3];
            auto place = inNeck(fretting, finger);
            check(std::abs(place.y - radius - 0.001f) < 0.001f);
            check(std::abs(place.x - frettingReach(skeleton, finger)) < 0.001f);
        }

        auto thumb = inNeck(fretting, Finger::Thumb);
        auto thumbRadius = skeleton.digits[0].radii[3];
        check(std::abs(thumb.y + 0.022f + thumbRadius) < 0.001f);

        auto stick = stickInHand(skeleton);
        auto tip = fingertip(skeleton, stickHand(skeleton), Finger::Thumb);
        auto axis = stick.rotation * Vec3 {0.f, 0.f, 1.f};
        auto away = tip.centre - stick.translation;
        away -= axis * dot(away, axis);
        check(std::abs(length(away) - tip.radius - stickRadius) < 0.001f);
        check(axis.z > 0.5f);

        auto tablet = tabletInHand(skeleton);
        auto holding = fingertip(skeleton, tabletHand(skeleton, 0.01f), Finger::Thumb);
        auto height =
            (tablet.rotation.conjugate() * (holding.centre - tablet.translation)).y;
        check(std::abs(height - holding.radius - 0.01f) < 0.001f);
    }
};

auto fistIsClean = test("Hands/fullCurlStaysOutsideThePalm") = []
{
    auto& hand = rightHand();
    auto pose = hand.posed(fistHand());
    auto backOfPalm = -1.f;
    auto knuckles = 0.f;

    for (auto node: {hand.parts.root, hand.parts.palmEdge})
        hand.visit(pose,
                   node.index,
                   [&](const Vec3& point)
                   { backOfPalm = std::max(backOfPalm, point.y); });

    for (size_t finger = 1; finger < 5; ++finger)
    {
        // The two outer parts are on the palm's side, all of them under the
        // palm's middle, and behind the knuckles.
        for (size_t part: {size_t(1), size_t(2)})
            hand.visit(pose,
                       hand.parts.fingers[finger][part].index,
                       [&](const Vec3& point)
                       {
                           check(point.y < -0.004f);
                           check(point.z > 0.f);
                       });

        hand.visit(pose,
                   hand.parts.fingers[finger][0].index,
                   [&](const Vec3& point)
                   { knuckles = std::max(knuckles, point.y); });
    }

    check(knuckles < backOfPalm + 0.003f);

    // The thumb lies outside the curled fingers, under them.
    auto thumb = fingertip(hand.parts.skeleton, fistHand(), Finger::Thumb);
    auto index =
        pointOnFinger(hand.parts.skeleton, fistHand(), Finger::Index, 1, {});
    check(thumb.centre.y < index.y - 0.012f);

    // The tips meet the palm but are not swallowed by it.
    for (auto finger: {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little})
    {
        auto tip = fingertip(hand.parts.skeleton, fistHand(), finger);
        check(tip.centre.y < -0.016f);
        check(tip.centre.y > -0.045f);
    }
};

auto wristSkins = test("Hands/oneSkinJoinsHandAndForearm") = []
{
    auto builder = StageBuilder {};
    auto figure = addFigure(builder, {});
    const auto& model = builder.getModel();

    for (std::string side: {"Left", "Right"})
    {
        auto skins = 0;
        const auto& hand = side == "Left" ? figure.left : figure.right;

        for (const auto& node: model.nodes)
        {
            if (node.name != side + "WristSkin")
                continue;

            ++skins;
            const auto& skin = model.skins[node.skinIndex];
            const auto& mesh = model.meshes[node.meshIndex].primitives[0];
            check(skin.joints.size() == 2);
            check(skin.joints[1] == hand.root.index);
            check(mesh.indices.size() / 3 < 2500);

            // Its normals point away from the arm's axis, and it lies round the
            // wrist, as thick as that is.
            for (const auto& vertex: mesh.vertices)
            {
                auto point = transformPoint(skin.inverseBindMatrices[1], vertex.position);
                auto radius = std::hypot(point.x, point.y);
                check(radius > 0.014f && radius < 0.036f);
                check(point.x * vertex.normal.x + point.y * vertex.normal.y > 0.f);
            }
        }

        check(skins == 1);
    }
};

auto blending = test("Hands/posesBlend") = []
{
    auto from = relaxedHand();
    auto to = fistHand();
    auto half = blended(from, to, 0.5f);
    check(blended(from, to, 0.f).fingers[2].curl == from.fingers[2].curl);
    check(std::abs(half.fingers[1].curl[1]
                   - 0.5f * (from.fingers[1].curl[1] + to.fingers[1].curl[1]))
          < 1e-4f);
    check(std::abs(half.thumb.opposition
                   - 0.5f * (from.thumb.opposition + to.thumb.opposition))
          < 1e-4f);
};
