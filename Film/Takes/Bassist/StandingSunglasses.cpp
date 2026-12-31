#include "Film/Takes/Bassist/BassistBehind.h"
#include "Film/Takes/Bassist/BassShot.h"

#include <EACPModels/Scene/SceneBuilding.h>

#include <string>

// Shot 053: on his feet in front of the piano, the bright window behind him. The
// camera lies on its side and the panel turns the picture upright, where the
// piano still slopes down to the right.
namespace Avenger
{
namespace
{
using namespace Characters;

constexpr auto shot = BassShot {.bass = {-0.1761f, 0.8902f, -0.1775f},
                                .yaw = 6.4f,
                                .lean = -23.6f,
                                .rise = 28.2f,
                                .eye = {0.1203f, 1.267f, 0.6225f},
                                .target = {0.0709f, 1.1678f, -0.3714f},
                                .roll = 79.4f,
                                .fieldOfView = 31.9f};

Vec3 spot()
{
    return Sets::controlRoomPoint(1.f, 0.f, 3.5f);
}

CameraPose camera(double)
{
    return shot.camera(spot());
}

NodeHandle nodeNamed(const std::string& name)
{
    return {EACPModels::findNode(findStage(controlRoomStageId)->getModel(), name)};
}

BassistBehind player()
{
    return {.posture = Performance::BassPosture::Standing,
            .lean = 6.f,
            .alongNeck = 0.15f,
            .floorHeight = -0.09f,
            .wearing = {.outfit = "green-comic-cable"},
            .playing = {.frets = {3.f, 8.f}, .energy = 0.5f, .nod = 0.7f, .sway = 0.7f}};
}

const auto strap = strapBehind(shot, player(), Props::BassStrapStyle::LightPunched, 67.78);

// The window is further along this wall in our room: its curtain, with the day
// behind it, hangs in front of the wall here.
void placeWindow(StagePose& pose)
{
    static const auto curtain = nodeNamed("Curtain");
    static const auto poster = nodeNamed("SepiaPoster");
    auto pane = at({0.95f, 1.8f, 0.02f});
    pane.scale = {2.25f, 1.45f, 1.f};
    pose.place(curtain, pane);
    pose.hide(poster);
}

// The cable's two loops are made for a head held straight, and are inside the
// shirt of one who looks down. They hang from the neck here, over the chest.
void hangCableOnChest(StagePose& pose, const FigurePose& played)
{
    static const auto loops = nodeNamed("CableRoundNeck");
    const auto& figure = controlRoomStage().performers.bassist;
    auto joints = placementsOf(figure.body.skeleton, played.body);
    auto head = combined(joints[indexOf(Joint::Head)], figure.headInNeck);
    const auto& chest = joints[indexOf(Joint::Chest)];

    auto hung = combined(chest, at({0.035f, 0.286f, 0.02f}, turnZ(-16.f)));
    auto toHead = head.rotation.conjugate();
    auto local = at(toHead * (hung.translation - head.translation) / head.scale, toHead * hung.rotation);
    local.scale = Vec3 {1.25f, 1.15f, 1.75f} / head.scale;
    pose.place(loops, local);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::Window);
    shot.placeInstrument(pose, spot());
    pose.hide(stage.officeChair.root);
    placeWindow(pose);

    auto how = player();
    how.strap = &strap;
    auto played = playBehindBass(pose, filmTime, how);
    hangCableOnChest(pose, played);
}

// The window fills the picture's back: more bloom would veil him.
Look look()
{
    auto result = bassShotLook(ControlRoomLights::Window, 2.1f, 0.8f);
    result.bloom = 0.03f;
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/standing-sunglasses", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
