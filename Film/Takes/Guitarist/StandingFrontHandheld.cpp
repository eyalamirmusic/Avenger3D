#include "Film/Takes/Guitarist/StandingGuitar.h"

#include <algorithm>
#include <array>

// Shots 123, 127 and 129, one handheld camera in front of him: it swings from
// his left onto him, then stays closer on the guitar.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 162.f,
                                        .rise = 22.3f,
                                        .faceUp = 17.4f,
                                        .fieldOfView = 46.f,
                                        .forward = 5.f,
                                        .lean = 4.f};

constexpr auto origin = Vec3 {1.255f, 0.991f, -2.507f};

// Where the camera was at a time, from the guitar's origin, as measured against
// the frets.
struct Key
{
    double time;
    Vec3 eye;
    float heading, down, roll;
};

constexpr auto keys = std::array {
    Key {160.2, {0.85f, 0.445f, -0.917f}, -50.f, 11.2f, -3.5f},
    Key {160.96, {0.772f, 0.405f, -0.834f}, -40.4f, 8.8f, -3.5f},
    Key {165.0, {0.789f, 0.501f, -0.921f}, -36.3f, 10.7f, -0.6f},
    Key {167.4, {0.789f, 0.501f, -0.921f}, -35.f, 10.7f, -0.1f},
    Key {168.4, {0.855f, 0.506f, -0.796f}, -42.2f, 10.f, -3.f},
    Key {169.8, {0.855f, 0.506f, -0.796f}, -41.4f, 10.2f, -3.5f}};

Key keyAt(double time)
{
    if (time <= keys.front().time)
        return keys.front();

    for (std::size_t i = 1; i < keys.size(); ++i)
    {
        const auto& from = keys[i - 1];
        const auto& to = keys[i];

        if (time >= to.time)
            continue;

        auto part = static_cast<float>((time - from.time) / (to.time - from.time));
        part = part * part * (3.f - 2.f * part);
        auto between = [&](float a, float b) { return a + (b - a) * part; };
        return {time,
                from.eye + (to.eye - from.eye) * part,
                between(from.heading, to.heading),
                between(from.down, to.down),
                between(from.roll, to.roll)};
    }

    return keys.back();
}

const SeatedGuitarist& held()
{
    static const auto player = standWithRedBrown(shot, origin);
    return player;
}

CameraPose camera(double filmTime)
{
    auto key = keyAt(filmTime);
    auto now = shot;
    now.eye = key.eye;
    now.heading = key.heading;
    now.down = key.down;
    now.roll = key.roll;
    auto pose = now.camera(origin);
    pose.handheld = 0.3f;
    return pose;
}

// A palm-muted riff, then fast picking low on the neck.
void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto riff = Performance::GuitarPart {.style = Performance::GuitarStyle::Muted,
                                         .fret = 3.f,
                                         .wander = 1.f,
                                         .energy = 0.6f,
                                         .fill = 1.f};
    auto picking = riff;
    picking.style = Performance::GuitarStyle::SingleNotes;
    picking.fret = 2.f;
    dressSofa(pose, stage, SofaDressing::SoftwareBox);
    placeDoll(pose, stage, DollPlace::Counter);
    playStanding(filmTime,
                 pose,
                 held(),
                 {.part = filmTime < 163.0 ? riff : picking, .rock = 0.6f},
                 ControlRoomLights::Warm,
                 0.03f);
}

Look look()
{
    auto result = controlRoomLook(ControlRoomLights::Warm);
    result.grain = 0.02f;
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/standing-front-handheld", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
