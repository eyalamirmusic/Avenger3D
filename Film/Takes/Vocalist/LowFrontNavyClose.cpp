#include "Film/Takes/Vocalist/FittedShot.h"

// Shots 091 and 123 to 125: from below, the big silver microphone slung in front
// of the pop filter, his face over it and the glasses of his shirt under it.
namespace Avenger
{
namespace
{
// Solved from the window's upper edge at the right, whose near end he hides, and
// the edge of the foam slope under the ceiling.
constexpr auto lens = WindowShot::Lens {.eye = {5.207f, 1.157f, -2.53f},
                                        .heading = -117.1f,
                                        .pitch = 29.5f,
                                        .roll = 3.2f,
                                        .fieldOfView = 60.8f};

CameraPose camera(double)
{
    return lens.camera(0.1f);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::VocalBacklit);

    auto singer = FittedShot::placeSinger(pose,
                                          room,
                                          lens,
                                          {.mouth = lens.pixel(461.f, 156.f, 0.5f),
                                           .turn = 12.f,
                                           .lean = 28.f,
                                           .outfit = "navy"});

    // From the left, past the microphone and the filter.
    FittedShot::lightFromLow(pose, room, lens, singer.mouth, {-0.7f, 0.25f, 0.7f}, 0.25f);

    auto right = lens.right();
    auto up = lens.up();
    auto forward = lens.forward();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverSlung,
        {.capsule = lens.pixel(521.f, 238.f, 0.31f),
         .head = right * -0.72f - up * 0.47f - forward * 0.5f,
         .front = up * 0.5f - forward * 0.85f,
         .standHeading = lens.heading + 180.f + 30.f,
         .filter = lens.pixel(489.f, 257.f, 0.345f),
         .filterNormal = lens.normalAt(489.f, 257.f, 30.f, -20.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.01f};
    how.manner.look = lens.eye;
    how.manner.chinUp = 12.f;
    how.manner.tilt = 7.f;
    how.manner.frown = 0.3f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Shot 091 is a shout; in 123 he rests, his lips shut.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.wide = 0.5f},
                  {{.from = 116.15, .to = 116.45, .mouth = MouthFit::shout(1.15f)},
                   {.from = 159.95, .to = 160.25, .mouth = {}},
                   {.from = 161.55, .to = 161.85, .mouth = MouthFit::shout(0.3f)}});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/low-front-navy-close",
                     liveRoomStageId,
                     blocking,
                     camera,
                     FittedShot::lowLook(2.7f))
} // namespace Avenger
