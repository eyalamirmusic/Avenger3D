#include "Film/Takes/Vocalist/WindowShot.h"

// Shots 116 to 130: from in front, the window behind his head and the silver
// microphone slung in from the upper right.
namespace Avenger
{
namespace
{
// Solved from the window's casing, which the picture shows square on.
constexpr auto lens = WindowShot::Lens {.eye = {5.447f, 1.39f, -3.447f},
                                        .heading = -90.f,
                                        .fieldOfView = 45.f};

// The last shot, where the open hands have become fists.
constexpr auto fistsFrom = 168.0;

CameraPose camera(double)
{
    return lens.camera(0.1f);
}

// Brings a wrist to its place in the frame, with the fingers up and the palm half
// to the lens. The hands beat a little as he sings.
void raiseHand(const LiveRoomStage& room,
               Characters::FigurePose& singer,
               Characters::Side side,
               const Vec3& wrist,
               double filmTime)
{
    using namespace Characters;
    auto isFist = filmTime >= fistsFrom;
    auto inwards = lens.right() * (side == Side::Left ? -1.f : 1.f);
    auto phase = side == Side::Left ? 0.0 : 1.1;
    auto beat = static_cast<float>(std::sin(filmTime * 5.2 + phase));
    auto lift = 0.025f * Performance::singingPower(filmTime) + 0.008f * beat;
    auto fingers = lens.up() - inwards * (isFist ? 0.f : 0.35f);
    auto palm = inwards * 0.9f - lens.forward() * 0.35f;
    singer.hand(side) = isFist ? fistHand() : openHand(0.6f);
    holdAt(room.performers.singer,
           singer,
           side,
           at(wrist + lens.up() * lift, handTurn(fingers, palm)),
           {},
           {.elbowHint = wrist - lens.up() * 0.6f - inwards * 0.1f, .collar = 0.3f});
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = WindowShot::placeSinger(pose,
                                          room,
                                          lens,
                                          {.mouth = lens.pixel(442.f, 238.f, 0.65f),
                                           .turn = 28.f,
                                           .lean = 14.f,
                                           .light = 0.45f,
                                           .lightTurn = -20.f});

    auto right = lens.right();
    auto up = lens.up();
    auto forward = lens.forward();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverSlung,
        {.capsule = lens.pixel(528.f, 266.f, 0.6f),
         .head = right * -0.8f - up * 0.6f - forward * 0.15f,
         .front = right * -0.3f + up * 0.3f - forward * 0.7f,
         .standHeading = lens.heading + 180.f + 30.f,
         .filter = lens.pixel(536.f, 256.f, 0.67f),
         .filterNormal = lens.normalAt(536.f, 256.f, 35.f, 0.f),
         .filterScale = 1.08f});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.012f};
    how.manner.look = lens.eye;
    how.manner.frown = 0.5f;
    how.manner.turn = 14.f;

    // Shots 118 and 119: away from the lens, past the microphone.
    if (filmTime > 150.9 && filmTime < 154.0)
    {
        how.manner.look = lens.eye + right * 0.35f;
        how.manner.turn = 8.f;
    }

    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // What the score has too small: the shouts of shots 118 and 130, and teeth in
    // 127.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.least = 0.12f, .round = 0.15f, .wide = 0.6f},
                  {{.from = 151.35,
                    .to = 151.65,
                    .mouth = {.jawOpen = 1.f, .mouthRound = 0.2f, .upperLipRaise = 0.3f}},
                   {.from = 166.1, .to = 166.4, .mouth = MouthFit::shout(0.35f, 0.5f)},
                   {.from = 170.2, .to = 170.55, .mouth = MouthFit::shout(1.f)}});
    using Characters::Side;

    if (filmTime < fistsFrom)
    {
        raiseHand(room, sung, Side::Left, lens.pixel(655.f, 425.f, 0.74f), filmTime);
        raiseHand(room, sung, Side::Right, lens.pixel(170.f, 580.f, 0.61f), filmTime);
    }
    else
    {
        raiseHand(room, sung, Side::Left, lens.pixel(662.f, 412.f, 0.74f), filmTime);
        raiseHand(room, sung, Side::Right, lens.pixel(250.f, 510.f, 0.61f), filmTime);
    }

    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-window",
                     liveRoomStageId,
                     blocking,
                     camera,
                     WindowShot::look(0.68f))
} // namespace Avenger
