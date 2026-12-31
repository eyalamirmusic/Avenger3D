#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shot 115, half a second and small: lying back in the sofa's corner by the
// counter, the guitar on his stomach, glaring up into the lens.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 73.f,
                                        .rise = 40.f,
                                        .faceUp = 47.f,
                                        .eye = {0.366f, 0.76f, -0.22f},
                                        .heading = -92.f,
                                        .down = 42.f,
                                        .roll = -31.f,
                                        .fieldOfView = 52.f};

constexpr auto pelvis = Vec3 {0.55f, 0.56f, -1.95f};

const SeatedGuitarist& seated()
{
    static const auto player = []
    {
        const auto& stage = controlRoomStage();
        const auto& figure = stage.performers.guitarist;
        auto hold = Performance::GuitarHold {.posture = Performance::GuitarPosture::LyingBack,
                                             .facing = 65.f,
                                             .recline = 30.f};
        auto result = SeatedGuitarist {.guitar = at(pelvis, shot.guitarTurn())};

        for (int i = 0; i < 4; ++i)
        {
            result.base = Performance::guitaristAt(
                figure, stage.redBrownGuitar, result.guitar, hold);
            auto joints = Characters::placementsOf(figure.body.skeleton, result.base.body);
            auto hips = Characters::combined(
                result.base.place, joints[static_cast<std::size_t>(Characters::Joint::Pelvis)]);
            result.guitar.translation += pelvis - hips.translation;
        }

        result.base = Performance::guitaristAt(
            figure, stage.redBrownGuitar, result.guitar, hold);
        result.base.place.translation += Vec3 {0.f, 0.f, -0.12f};
        return result;
    }();
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto eye = camera(filmTime).eye;
    auto glare = Characters::blend(
        {}, Characters::expression(Characters::Expression::Snarl), 0.5f);
    glare.brows[0] = glare.brows[1] = -1.f;
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.fret = 2.f, .wander = 1.f, .energy = 0.7f},
                .look = Performance::GuitarLook::Point,
                .lookPoint = eye,
                .glances = {{.from = 146.0, .to = 149.0, .point = eye, .face = glare}}});
    hideStrap(pose);

    // The counter itself is in the picture.
    openCupboardSide(pose);
    placeDoll(pose, stage, DollPlace::Counter);
}

Look look()
{
    auto result = sofaGuitarLook(0.9f, 0.55f);
    result.grade.tint = {0.95f, 1.02f, 1.02f};
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/sofa-recline-high", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
