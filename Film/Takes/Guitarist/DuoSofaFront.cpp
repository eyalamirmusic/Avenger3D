#include "Film/Takes/Guitarist/SeatedGuitar.h"

#include <array>

// Shots 113 and 118: two men on the sofa with one guitar. The guitarist picks,
// the second man reaches over to the neck and laughs.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 118.f,
                                        .rise = 39.2f,
                                        .faceUp = 33.1f,
                                        .eye = {0.403f, 0.264f, -0.77f},
                                        .heading = -51.f,
                                        .down = -5.f,
                                        .fieldOfView = 40.f,
                                        .forward = 2.f,
                                        .lean = 12.f,
                                        .aside = 0.16f,
                                        .sunk = 0.08f};

// Further from the cupboards than in the other shots, and the second man on his
// left. Both slouch: they are sunk into the seat, their feet out of the picture.
constexpr auto seat = Vec3 {0.57f, 0.4f, -2.41f};
constexpr auto secondHips = Vec3 {0.45f, -0.1f, -2.93f};
constexpr auto secondFacing = 100.f;

const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot, seat);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

Performance::GuitarPlaying playing()
{
    return {.part = {.style = Performance::GuitarStyle::Chords,
                     .fret = 2.f,
                     .wander = 1.f,
                     .energy = 0.7f,
                     .change = 8},
            .rock = 0.6f};
}

// He lets go of the neck, so that arm hangs down behind the guitar.
void placeGuitarist(double filmTime, StagePose& pose)
{
    auto how = playing();
    how.isFretting = false;
    how.bow = 6.f;

    // Down past his picking hand, and for a moment at what the other hand does
    // on his neck.
    const auto& guitar = seated().guitar;
    const auto& board = controlRoomStage().redBrownGuitar.fretboard;
    auto atFret = [&](float fret)
    { return guitar.translation + guitar.rotation * board.openPoint(3, fret); };
    how.look = Performance::GuitarLook::Point;
    how.lookPoint = atFret(24.f);
    how.glances = {{.from = 143.55, .to = 144.4, .point = atFret(10.f)}};

    // Eyes cast down.
    auto player = seated();
    player.base.face.lids[0] = player.base.face.lids[1] = 0.4f;
    playOnSofa(filmTime, pose, player, how);
}

// How he throws his head about in shot 118, in degrees beyond his look at the
// camera: down, to his left, and tilted to his right; and how far he laughs.
struct Toss
{
    double time = 0.0;
    float down = 0.f;
    float left = 0.f;
    float tilt = 0.f;
    float mouth = 0.f;
};

constexpr auto tosses = std::array {Toss {150.38, 18.f, -8.f, 0.f, 0.35f},
                                    Toss {150.75, -4.f, -8.f, -8.f, 0.5f},
                                    Toss {151.12, -18.f, -16.f, -14.f, 0.8f},
                                    Toss {151.54, 2.f, -10.f, -8.f, 0.7f},
                                    Toss {152.f, -6.f, 20.f, 5.f, 0.65f},
                                    Toss {152.38, 8.f, -22.f, -8.f, 0.4f}};

Toss tossAt(double time)
{
    if (time <= tosses.front().time)
        return tosses.front();

    for (std::size_t i = 0; i + 1 < tosses.size(); ++i)
    {
        const auto& a = tosses[i];
        const auto& b = tosses[i + 1];

        if (time > b.time)
            continue;

        auto linear = static_cast<float>((time - a.time) / (b.time - a.time));
        auto t = linear * linear * (3.f - 2.f * linear);
        auto between = [&](float from, float to) { return from + (to - from) * t; };
        return {time,
                between(a.down, b.down),
                between(a.left, b.left),
                between(a.tilt, b.tilt),
                between(a.mouth, b.mouth)};
    }

    return tosses.back();
}

Quat headToss(double time)
{
    auto toss = tossAt(time);
    return turnY(toss.left) * turnX(toss.down) * turnZ(toss.tilt);
}

Characters::FacePose laughing(double time)
{
    auto face = Characters::expression(Characters::Expression::Laugh);
    face.jawOpen = tossAt(time).mouth;
    face.mouthWide = 0.65f;
    face.upperLipRaise = 0.6f;
    face.strain = 0.35f;
    face.lids[0] = face.lids[1] = 0.95f;
    return face;
}

void placeSecondMan(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    const auto& man = stage.performers.secondMan;
    auto base = seated(pose,
                       stage,
                       Characters::CastMember::SecondMan,
                       ControlRoomSeat::SofaMiddle,
                       {.facing = secondFacing, .lean = 4.f});
    base.place.translation = secondHips;

    auto how = playing();
    how.isPicking = false;
    how.frettingSide = Characters::Side::Right;
    how.look = Performance::GuitarLook::Point;
    how.lookPoint = camera(filmTime).eye + Vec3 {-0.2f, -0.1f, 0.35f};
    auto player = Performance::playGuitar(
        man, stage.redBrownGuitar, seated().guitar, base, filmTime, how, pose);
    player.face = laughing(filmTime);
    auto& head = player.body[Characters::Joint::Head];
    head = head * headToss(filmTime);
    applyFigurePose(pose, man, player);
}

void blocking(double filmTime, StagePose& pose)
{
    // The stage's seated() hides everyone else: him first.
    placeSecondMan(filmTime, pose);
    placeGuitarist(filmTime, pose);
}

// Flatter and colder than the other views.
Look look()
{
    auto result = sofaGuitarLook(1.02f, 0.6f);
    result.grade.tint = {0.97f, 1.f, 1.04f};
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/duo-sofa-front", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
