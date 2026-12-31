#include "Film/Core/Take.h"
#include "Film/Sets/LiveRoom.h"

namespace Avenger
{
namespace
{
using Sets::fromBible;
using Sets::LiveRoomUse;

Sets::LiveRoomParts& parts()
{
    static auto handles = Sets::LiveRoomParts {};
    return handles;
}

// The empty room, dressed and lit for the singer unless a take changes it.
class LiveRoomGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        parts() = Sets::addLiveRoom(builder);
    }

    void pose(double, StagePose& pose) const override
    {
        Sets::dressLiveRoom(pose, parts(), LiveRoomUse::Vocal);
    }
};

template <LiveRoomUse use>
void usedFor(double, StagePose& pose)
{
    Sets::dressLiveRoom(pose, parts(), use);
    Sets::lightLiveRoom(pose, parts(), use);
}

Look lookFor(LiveRoomUse use)
{
    auto look = Look {};
    look.environmentIntensity = Sets::liveRoomSurroundings(use);
    return look;
}

// By the cupboards, towards the grey door.
CameraPose wideA(double)
{
    return {.eye = fromBible(4.15f, 1.7f, 1.95f),
            .target = fromBible(6.1f, 1.05f, 4.6f),
            .fieldOfView = 62.f};
}

// By the grey door, towards the birch one.
CameraPose wideB(double)
{
    return {.eye = fromBible(6.7f, 1.75f, 4.75f),
            .target = fromBible(4.35f, 1.15f, 2.2f),
            .fieldOfView = 62.f};
}

// As close as the foam gets behind a singer's head.
CameraPose foam(double)
{
    return {.eye = fromBible(6.05f, 1.45f, 3.1f),
            .target = fromBible(6.95f, 1.55f, 2.75f),
            .fieldOfView = 40.f};
}

// Shot 116, without the singer.
CameraPose windowWall(double)
{
    return {.eye = fromBible(5.75f, 1.4f, 3.3f),
            .target = fromBible(3.75f, 1.5f, 3.6f),
            .fieldOfView = 42.f};
}

// Shots 055 and 120: the cable, the ribbed panel and the jack box.
CameraPose jackBox(double)
{
    return {.eye = fromBible(5.25f, 1.45f, 3.7f),
            .target = fromBible(3.85f, 1.25f, 4.8f),
            .fieldOfView = 36.f};
}

// Shot 075.
CameraPose cupboards(double)
{
    return {.eye = fromBible(4.95f, 1.35f, 3.5f),
            .target = fromBible(4.8f, 1.65f, 1.4f),
            .fieldOfView = 50.f};
}

// Shot 076, without the guitarist.
CameraPose sockets(double)
{
    return {.eye = fromBible(5.5f, 1.3f, 1.95f),
            .target = fromBible(5.7f, 1.05f, 5.2f),
            .fieldOfView = 44.f};
}

// Shot 010, without the drummer.
CameraPose drums(double)
{
    return {.eye = fromBible(4.5f, 1.45f, 2.35f),
            .target = fromBible(6.75f, 1.35f, 4.35f),
            .fieldOfView = 40.f};
}
} // namespace

AVENGER_STAGE("sets/live-room", LiveRoomGallery)

AVENGER_TAKE("sets/live-room-wide-a", "sets/live-room", wideA, Look {})
AVENGER_TAKE("sets/live-room-wide-b", "sets/live-room", wideB, Look {})
AVENGER_TAKE("sets/live-room-foam", "sets/live-room", foam, Look {})
AVENGER_TAKE("sets/live-room-window", "sets/live-room", windowWall, Look {})
AVENGER_TAKE("sets/live-room-jack-box", "sets/live-room", jackBox, Look {})
AVENGER_TAKE("sets/live-room-cupboards", "sets/live-room", cupboards, Look {})
AVENGER_TAKE_BLOCKED("sets/live-room-drums-view",
                     "sets/live-room",
                     usedFor<LiveRoomUse::Drums>,
                     drums,
                     lookFor(LiveRoomUse::Drums))
AVENGER_TAKE_BLOCKED("sets/live-room-guitar-view",
                     "sets/live-room",
                     usedFor<LiveRoomUse::Guitar>,
                     sockets,
                     lookFor(LiveRoomUse::Guitar))
} // namespace Avenger
