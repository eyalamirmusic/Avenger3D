#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shot 105, ten frames: the sunburst guitar's middle and his picking hand, on
// the sofa in a blue top and tartan shorts.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 58.9f,
                                        .rise = 23.7f,
                                        .faceUp = 37.9f,
                                        .eye = {0.272f, 0.197f, -0.05f},
                                        .heading = -90.f,
                                        .down = 15.f,
                                        .fieldOfView = 38.f,
                                        .forward = 14.f,
                                        .lean = 12.f,
                                        .aside = 0.1f};

// Off the cupboards, so that the sofa's back is behind his right arm.
constexpr auto alongSofa = Vec3 {0.f, 0.f, -0.35f};

const SeatedGuitarist& seated()
{
    static const auto player = []
    {
        const auto& stage = controlRoomStage();
        return sitWithGuitar(stage.performers.guitarist,
                             stage.sunburstGuitar,
                             shot,
                             sofaSeatOfGuitarist() + alongSofa);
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
    const auto& guitar = stage.sunburstGuitar;
    const auto& player = stage.performers.guitarist;
    useLights(pose, stage, ControlRoomLights::General);
    pose.hide(stage.keyboard.root);
    pose.shift(stage.sofa.root, {0.f, sofaRise, 0.f});
    pose.show(guitar.root);
    pose.place(guitar.root, seated().guitar);
    pose.show(stage.pick);

    auto playing = Performance::playGuitar(
        player,
        pickedTowardsNeck(guitar, 0.025f),
        seated().guitar,
        seated().base,
        filmTime,
        {.part = {.style = Performance::GuitarStyle::SingleNotes,
                  .fret = 7.f,
                  .energy = 0.5f,
                  .fill = 1.f},
         .rock = 0.3f,
         .pick = stage.pick},
        pose);
    Characters::dress(playing, Characters::CastMember::Guitarist, "blue-tartan", "none");
    pose.show(player.root);
    applyFigurePose(pose, player, playing);
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/sunburst-body-sofa-blue-top", controlRoomStageId, blocking, camera, sofaGuitarLook(0.75f, 0.8f))
} // namespace Avenger
