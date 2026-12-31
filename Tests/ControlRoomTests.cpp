#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Sets/ControlRoom.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Sets;

namespace
{
int trianglesOf(const EACPModels::Model& model)
{
    auto count = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                count += Shapes::triangleCount(primitive);

    return count;
}

struct Extent
{
    Vec3 low {1e6f, 1e6f, 1e6f};
    Vec3 high {-1e6f, -1e6f, -1e6f};
};

// Of everything built, in the stage's space.
Extent extentOf(const EACPModels::Model& model)
{
    auto world = EACPModels::evaluatePose(model, EACPModels::restPose(model));
    auto extent = Extent {};

    for (int i = 0; i < model.nodes.size(); ++i)
    {
        if (model.nodes[i].meshIndex < 0)
            continue;

        for (const auto& primitive: model.meshes[model.nodes[i].meshIndex].primitives)
            for (const auto& vertex: primitive.vertices)
            {
                auto p = transformPoint(world.worldMatrixOf(i), vertex.position);
                extent.low = {std::min(extent.low.x, p.x), std::min(extent.low.y, p.y), std::min(extent.low.z, p.z)};
                extent.high = {std::max(extent.high.x, p.x), std::max(extent.high.y, p.y), std::max(extent.high.z, p.z)};
            }
    }

    return extent;
}

bool isNear(float a, float b)
{
    return std::abs(a - b) < 0.16f;
}

bool isUsable(const ControlRoomAnchor& anchor)
{
    return anchor.node.isValid() && std::abs(length(anchor.facing) - 1.f) < 1e-3f
           && anchor.position.x > 0.f && anchor.position.x < controlRoomSize.x
           && anchor.position.z < 0.f && anchor.position.z > -controlRoomSize.z;
}
} // namespace

auto fillsItsSize = test("ControlRoom/fillsTheStatedSize") = []
{
    auto builder = StageBuilder {};
    addControlRoom(builder, {.backdrop = false});
    auto extent = extentOf(builder.getModel());

    // The linings of doors and windows reach into the walls.
    check(isNear(extent.low.x, 0.f));
    check(isNear(extent.high.x, controlRoomSize.x));
    check(isNear(extent.low.y, 0.f));
    check(isNear(extent.high.y, controlRoomSize.y));
    check(isNear(extent.low.z, -controlRoomSize.z));
    check(isNear(extent.high.z, 0.f));
};

auto staysInBudget = test("ControlRoom/staysUnderItsTriangleBudget") = []
{
    auto builder = StageBuilder {};
    addControlRoom(builder);
    auto count = trianglesOf(builder.getModel());
    std::printf("control room: %d triangles, %d nodes\n", count, static_cast<int>(builder.getModel().nodes.size()));
    check(count > 50000);
    check(count < 400000);
};

auto facesOutwards = test("ControlRoom/everyMeshFacesOutwards") = []
{
    auto builder = StageBuilder {};
    addControlRoom(builder);

    for (const auto& mesh: builder.getModel().meshes)
        for (const auto& primitive: mesh.primitives)
        {
            auto wrong = 0;

            for (int i = 0; i + 2 < primitive.indices.size(); i += 3)
            {
                const auto& a = primitive.vertices[static_cast<int>(primitive.indices[i])];
                const auto& b = primitive.vertices[static_cast<int>(primitive.indices[i + 1])];
                const auto& c = primitive.vertices[static_cast<int>(primitive.indices[i + 2])];
                auto face = cross(b.position - a.position, c.position - a.position);
                wrong += dot(face, a.normal + b.normal + c.normal) < 0.f ? 1 : 0;
            }

            if (wrong > 0)
                std::printf("%s: %d triangles inside out\n", mesh.name.c_str(), wrong);

            check(wrong == 0);
        }
};

auto handsOutParts = test("ControlRoom/handlesAreValid") = []
{
    auto builder = StageBuilder {};
    auto room = addControlRoom(builder);

    for (auto node: {room.root, room.floor, room.ceiling, room.sofaWall, room.pianoWall, room.windowWall,
                     room.entranceWall, room.backdrop, room.liveRoomDoor, room.entranceDoor, room.keyboardTray,
                     room.toy, room.greenBasket})
        check(node.isValid());

    const auto& a = room.anchors;
    for (const auto* anchor: {&a.sofa, &a.piano, &a.officeChair, &a.pianoBench, &a.amplifier, &a.redPedal,
                              &a.bluePedal, &a.keyboardAtKeysStand, &a.keyboardAtPiano, &a.keyboardAtDesk,
                              &a.sofaZone, &a.sofaZonePianoEnd, &a.sofaFront, &a.sofaFrontSeated, &a.keysStand,
                              &a.pianoFront, &a.pianoFrontStanding, &a.desk, &a.deskTop, &a.shelf, &a.shelfSeated,
                              &a.entrance, &a.cupboard, &a.pedals, &a.pianoLid, &a.sofaSeat})
        check(isUsable(*anchor));
};

auto facesAsInTheBible = test("ControlRoom/sofaFacesTheWindowWallAndThePianoTheEntrance") = []
{
    auto builder = StageBuilder {};
    auto anchors = addControlRoom(builder).anchors;
    check(length(anchors.sofa.facing - Vec3 {1.f, 0.f, 0.f}) < 1e-3f);
    check(length(anchors.piano.facing - Vec3 {0.f, 0.f, 1.f}) < 1e-3f);
    check(length(anchors.piano.position - Vec3 {1.1f, 0.f, -4.3f}) < 1e-4f);
};

auto doorOpensInwards = test("ControlRoom/birchDoorOpensIntoTheRoom") = []
{
    auto builder = StageBuilder {};
    auto room = addControlRoom(builder, {.liveRoomDoorAngle = 90.f});
    const auto& model = builder.getModel();
    auto world = EACPModels::evaluatePose(model, EACPModels::restPose(model));

    // The leaf runs along -X from its hinge, at the bible's z = 1.6.
    auto hinge = transformPoint(world.worldMatrixOf(room.liveRoomDoor.index), Vec3 {});
    auto edge = transformPoint(world.worldMatrixOf(room.liveRoomDoor.index), Vec3 {-0.8f, 0.f, 0.f});
    check(std::abs(hinge.z + 1.6f) < 0.03f);
    check(std::abs(edge.x - (controlRoomSize.x - 0.8f)) < 0.03f);
};

auto galleryIsRegistered = test("ControlRoom/galleryIsRegistered") = []
{
    check(findStage("sets/control-room") != nullptr);

    for (const auto* id: {"sets/control-room-wide-a", "sets/control-room-wide-b", "sets/control-room-shelf",
                          "sets/control-room-desk"})
        check(findTake(id) != nullptr);
};
