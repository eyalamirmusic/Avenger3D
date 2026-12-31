#include "Film/Kit/Shapes/MeshOps.h"
#include "Film/Sets/LiveRoom.h"

#include <EACPModels/Scene/SceneBuilding.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <limits>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Sets;

namespace
{
struct BuiltRoom
{
    explicit BuiltRoom(const LiveRoomOptions& options = {})
        : parts(addLiveRoom(builder, options))
        , pose(builder.getModel())
    {
    }

    StageBuilder builder;
    LiveRoomParts parts;
    StagePose pose;
};

BuiltRoom& sharedRoom()
{
    static auto room = BuiltRoom {{.backdrop = false}};
    return room;
}

bool isNear(float value, float expected, float slack = 0.03f)
{
    return std::abs(value - expected) <= slack;
}

bool isWithin(const EACPModels::Model& model, int node, int ancestor)
{
    while (node >= 0 && node != ancestor)
        node = model.nodes[node].parent;

    return node == ancestor;
}
} // namespace

auto roomFillsItsPlace = test("LiveRoom/fillsTheBiblesPlace") = []
{
    const auto* stage = findStage("sets/live-room");
    check(stage != nullptr);

    const auto& model = stage->getModel();
    auto pose = stage->poseAt(0.0);
    auto backdrop = EACPModels::findNode(model, "WindowBackdrop");
    constexpr auto far = std::numeric_limits<float>::max();
    auto low = Vec3 {far, far, far};
    auto high = Vec3 {-far, -far, -far};

    for (int node = 0; node < model.nodes.size(); ++node)
    {
        auto mesh = model.nodes[node].meshIndex;

        if (mesh < 0 || isWithin(model, node, backdrop))
            continue;

        auto world = pose.worldMatrixOf(node);

        // Hidden things are far below the floor.
        if (transformPoint(world, Vec3 {}).y < -100.f)
            continue;

        for (const auto& primitive: model.meshes[mesh].primitives)
            for (const auto& vertex: primitive.vertices)
            {
                auto point = transformPoint(world, vertex.position);
                low = {std::min(low.x, point.x),
                       std::min(low.y, point.y),
                       std::min(low.z, point.z)};
                high = {std::max(high.x, point.x),
                        std::max(high.y, point.y),
                        std::max(high.z, point.z)};
            }
    }

    // The west wall is 0.15 thick, the door's far handle a little beyond it.
    check(low.x < 3.605f && low.x > 3.5f);
    check(isNear(high.x, 6.95f));
    check(isNear(low.y, 0.f));
    check(isNear(high.y, 2.5f));
    check(isNear(low.z, -5.2f, 0.07f));
    check(isNear(high.z, -1.4f, 0.07f));
};

auto roomIsWithinBudget = test("LiveRoom/staysWithinItsTriangleBudget") = []
{
    const auto& model = findStage("sets/live-room")->getModel();
    auto triangles = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                triangles += Shapes::triangleCount(primitive);

    check(triangles > 100'000);
    check(triangles < 400'000);
};

auto handlesAreValid = test("LiveRoom/allHandlesAreValid") = []
{
    const auto& parts = sharedRoom().parts;
    const auto& dressing = parts.dressing;

    for (auto node:
         {parts.root,           parts.west,          parts.north,
          parts.east,           parts.south,         parts.birchDoor,
          parts.greyDoor,       parts.window,        parts.glass,
          parts.ceiling,        parts.lamp,          parts.cupboards,
          parts.banner,         parts.picture,       parts.socketStrip,
          parts.jackBox,        parts.windowCable,   parts.cupboardCables,
          parts.hangingCord,    dressing.mat,        dressing.stickBag,
          dressing.carpetRoll,  dressing.yellowTag,  dressing.gigBag,
          dressing.foldingChair, dressing.blackBag})
        check(node.isValid());

    check(!parts.backdrop.isValid());

    auto withBackdrop = BuiltRoom {};
    check(withBackdrop.parts.backdrop.isValid());
};

auto anchorsStandInTheRoom = test("LiveRoom/anchorsStandInTheRoom") = []
{
    const auto& anchors = sharedRoom().parts.anchors;

    for (const auto& anchor: {anchors.drums,
                              anchors.drumKit,
                              anchors.guitarNe,
                              anchors.guitarWindow,
                              anchors.vocalWindow,
                              anchors.vocalDoor,
                              anchors.vocalBanner,
                              anchors.vocalFoam,
                              anchors.vocalCorner,
                              anchors.amplifier})
    {
        check(anchor.node.isValid());
        check(anchor.position.y == 0.f);
        check(anchor.position.x > 3.85f && anchor.position.x < 6.85f);
        check(anchor.position.z > -5.1f && anchor.position.z < -1.5f);
    }
};

auto drummerFacesTheWindow = test("LiveRoom/drummerFacesTheWindow") = []
{
    const auto* stage = findStage("sets/live-room");
    auto anchor = EACPModels::findNode(stage->getModel(), "Anchor drums");
    auto world = stage->poseAt(0.0).worldMatrixOf(anchor);
    auto ahead = transformPoint(world, Vec3 {0.f, 0.f, 1.f});
    check(length(ahead - fromBible(5.35f, 0.f, 3.1f)) < 1e-4f);
};

auto dressingFollowsTheUse = test("LiveRoom/dressingFollowsTheUse") = []
{
    auto& room = sharedRoom();
    const auto& dressing = room.parts.dressing;
    // Hidden things are far below the floor.
    auto isShown = [&](NodeHandle node)
    {
        auto place = transformPoint(room.pose.evaluate().worldMatrixOf(node.index), Vec3 {});
        return place.y > -1.f;
    };

    dressLiveRoom(room.pose, room.parts, LiveRoomUse::Drums);
    check(isShown(dressing.mat) && isShown(dressing.stickBag));
    check(!isShown(dressing.gigBag) && !isShown(dressing.foldingChair));

    dressLiveRoom(room.pose, room.parts, LiveRoomUse::Guitar);
    check(isShown(dressing.gigBag));
    check(!isShown(dressing.mat) && !isShown(dressing.blackBag));

    dressLiveRoom(room.pose, room.parts, LiveRoomUse::Vocal);
    check(isShown(dressing.foldingChair) && isShown(dressing.blackBag));
    check(!isShown(dressing.gigBag) && !isShown(dressing.carpetRoll));
};
