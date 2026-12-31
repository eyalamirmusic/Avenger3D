#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Sets/ControlRoom.h"

#include <algorithm>

namespace Avenger
{
namespace
{
// The control room with grey boxes where the sofa and the piano will stand.
class ControlRoomGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto room = Sets::addControlRoom(builder);
        auto grey = builder.material(Materials::studioGrey(builder));

        for (const auto* anchor: {&room.anchors.sofa, &room.anchors.piano})
        {
            const auto& size = anchor->size;
            builder.add("StandIn",
                        Shapes::roundedBox(size, 0.02f),
                        grey,
                        at({0.f, size.y * 0.5f, 0.f}),
                        anchor->node);
        }

        door = room.liveRoomDoor;
    }

    // The birch door swings open before 112 s, and stands so in shot 090.
    void pose(double filmTime, StagePose& pose) const override
    {
        auto share = std::clamp((filmTime - 110.5) / 1.5, 0.0, 1.0);
        pose.turn(door, turnY(static_cast<float>(share * share * (3.0 - 2.0 * share)) * 45.f));
    }

private:
    NodeHandle door;
};

// Eyes and targets are in the bible's coordinates.
CameraPose looking(const Vec3& eye, const Vec3& target, float fieldOfView, float roll = 0.f)
{
    return {.eye = Sets::controlRoomPoint(eye.x, eye.y, eye.z),
            .target = Sets::controlRoomPoint(target.x, target.y, target.z),
            .roll = roll,
            .fieldOfView = fieldOfView};
}

// From the corner by the entrance door, to the sofa and the piano.
CameraPose wideA(double)
{
    return looking({3.05f, 1.95f, 0.12f}, {1.35f, 0.9f, 3.4f}, 62.f);
}

// From the corner by the piano, to the desk, the birch door and the shelf.
CameraPose wideB(double)
{
    return looking({0.35f, 2.05f, 4.3f}, {2.95f, 0.95f, 1.5f}, 62.f);
}

// As shots 097 to 099 see the shelf.
CameraPose shelf(double)
{
    return looking({1.5f, 1.32f, 1.2f}, {3.6f, 1.28f, 0.98f}, 34.f);
}

// As shot 090 sees the desk, over the player's shoulder.
CameraPose desk(double)
{
    return looking({2.15f, 1.6f, 3.75f}, {3.4f, 0.98f, 2.5f}, 50.f, 12.f);
}

Look bright()
{
    auto look = Look {};
    look.grade.contrast = 1.05f;
    look.bloom = 0.08f;
    return look;
}
} // namespace

AVENGER_STAGE("sets/control-room", ControlRoomGallery)
AVENGER_TAKE("sets/control-room-wide-a", "sets/control-room", wideA, bright())
AVENGER_TAKE("sets/control-room-wide-b", "sets/control-room", wideB, bright())
AVENGER_TAKE("sets/control-room-shelf", "sets/control-room", shelf, bright())
AVENGER_TAKE("sets/control-room-desk", "sets/control-room", desk, bright())
} // namespace Avenger
