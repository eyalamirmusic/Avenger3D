#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Boxes.h"
#include "Film/Performance/Bass.h"

// The bassist twice: seated on a box, and standing with the bass on a strap. The
// takes that end in a shot's number repeat what the film's own takes do: the
// first two hold a bass that a camera was fitted to (Film/Takes/Bassist), the
// third walks.
namespace Avenger
{
namespace
{
using namespace Characters;
using namespace Performance;

constexpr auto seatHeight = 0.5f;
constexpr auto seatedAt = Vec3 {-0.9f, 0.f, 0.f};
constexpr auto standingAt = Vec3 {0.9f, 0.f, 0.f};
constexpr auto standingHold = BassHold {.posture = BassPosture::Standing, .rise = 34.f, .forwards = 14.f};

struct GalleryParts
{
    FigureParts seated, standing;
    Props::BassParts seatedBass, standingBass;
    NodeHandle box;
    NodeHandle strap;
};

GalleryParts& parts()
{
    static auto handles = GalleryParts {};
    return handles;
}

FigurePose seatedPose()
{
    return seatAt(parts().seated,
                  {.seat = seatedAt + Vec3 {0.f, seatHeight, 0.f}, .lean = 9.f});
}

BassPlaying seatedPlaying()
{
    return {};
}

BassPlaying standingPlaying()
{
    return {.frets = {4.f, 9.f}, .energy = 0.6f, .isOnStrap = true};
}

void playStanding(double filmTime, StagePose& stage, const FigurePose& base, const BassPlaying& how)
{
    const auto& p = parts();
    auto pose = playBass(p.standing,
                         p.standingBass,
                         holdBass(p.standing, base, standingHold),
                         base,
                         filmTime,
                         how,
                         stage);
    applyFigurePose(stage, p.standing, pose);
}

class BassPerformanceGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto& p = parts();
        auto grey = builder.material(Materials::studioGrey(builder));
        auto box = builder.material(Materials::softTouch(builder, {0.05f, 0.052f, 0.06f}));
        builder.add("Ground", makeFloor(12.f, 9.f), grey);
        p.box = builder.add("SeatBox",
                            Shapes::roundedBox({0.5f, seatHeight, 0.34f}, 0.01f),
                            box,
                            at(seatedAt + Vec3 {0.f, 0.5f * seatHeight, -0.02f}));

        p.seated = addFigure(builder, castFigure(CastMember::Bassist));
        p.standing = addFigure(builder, castFigure(CastMember::Bassist));
        p.seatedBass = Props::addBass(builder);
        p.standingBass = Props::addBass(builder);

        auto standing = standAt(p.standing, {});
        p.strap = Props::addBassStrap(builder,
                                      p.standingBass,
                                      bassStrapFor(p.standing,
                                                   standing,
                                                   holdBass(p.standing, standing, standingHold),
                                                   Props::BassStrapStyle::PlainDark));

        builder.spot({.name = "Key", .intensity = 75.f, .size = 0.35f},
                     {-1.6f, 3.2f, 3.6f},
                     {0.f, 0.9f, 0.f},
                     40.f,
                     56.f);
        builder.rect({.name = "Fill", .intensity = 14.f},
                     {2.6f, 2.2f, 2.4f},
                     {0.f, 0.8f, 0.f},
                     {1.6f, 1.2f});
        builder.spot({.name = "Rim", .intensity = 45.f, .size = 0.5f, .castsShadows = false},
                     {2.4f, 2.9f, -2.8f},
                     {0.f, 0.9f, 0.f},
                     46.f,
                     62.f);
        builder.setEnvironment({}, 0.5f);
    }

    void pose(double filmTime, StagePose& stage) const override
    {
        const auto& p = parts();
        auto base = seatedPose();
        auto place = holdBass(p.seated, base);
        stage.place(p.seatedBass.root, place);
        applyFigurePose(stage,
                        p.seated,
                        playBass(p.seated, p.seatedBass, place, base, filmTime, seatedPlaying(), stage));

        auto standing = standAt(p.standing,
                                {.position = standingAt, .facing = 12.f, .options = {.weightShift = 0.4f}});
        playStanding(filmTime, stage, standing, standingPlaying());
    }
};

const GalleryParts& gallery()
{
    findStage("performance/bass");
    return parts();
}

// A point of the seated player's bass, in the stage.
Vec3 onSeatedBass(const Vec3& point)
{
    static const auto place = holdBass(gallery().seated, seatedPose());
    return place.translation + place.rotation * point;
}

CameraPose wide(double)
{
    return {.eye = {0.f, 1.25f, 4.3f}, .target = {0.f, 0.85f, 0.f}, .fieldOfView = 32.f};
}

CameraPose standing(double)
{
    return {.eye = {0.75f, 1.35f, 2.2f}, .target = {0.95f, 1.08f, 0.f}, .fieldOfView = 40.f};
}

CameraPose fromBridge(double)
{
    return {.eye = onSeatedBass({-0.42f, -0.12f, 0.24f}),
            .target = onSeatedBass({0.1f, 0.03f, 0.05f}),
            .fieldOfView = 44.f};
}

CameraPose plucking(double)
{
    return {.eye = onSeatedBass({0.12f, -0.22f, 0.42f}),
            .target = onSeatedBass({-0.02f, 0.02f, 0.06f}),
            .fieldOfView = 32.f};
}

CameraPose fretting(double)
{
    return {.eye = onSeatedBass({0.6f, 0.02f, 0.45f}),
            .target = onSeatedBass({0.6f, 0.f, 0.05f}),
            .fieldOfView = 32.f};
}

CameraPose fromHeadstock(double)
{
    return {.eye = onSeatedBass({1.f, 0.12f, 0.3f}),
            .target = onSeatedBass({0.3f, 0.05f, 0.04f}),
            .fieldOfView = 46.f};
}

Look close(float exposure = 1.f)
{
    auto look = Look {};
    look.exposure = exposure;
    look.focus.aperture = 11.f;
    return look;
}

// As fitted in LowFromBridge.cpp and PluckingEcu.cpp, at the seated player's.
constexpr auto spot = seatedAt;

TRS fittedPlace(const Vec3& bass, float yaw, float lean, float rise)
{
    return at(spot + bass, turnY(yaw) * turnX(lean) * turnZ(rise));
}

void playFitted(double filmTime, StagePose& stage, const TRS& place, const BassPlaying& how)
{
    const auto& p = gallery();
    auto fit = playerBehind(p.seated, place, {.seatHeight = seatHeight, .lean = 20.f, .alongNeck = 0.05f});
    stage.hide(p.standing.root);
    stage.hide(p.standingBass.root);
    stage.place(p.seatedBass.root, place);
    stage.place(p.box, at(fit.seat - Vec3 {0.f, 0.5f * seatHeight, 0.f}, fit.pose.place.rotation));
    applyFigurePose(stage,
                    p.seated,
                    playBass(p.seated, p.seatedBass, place, fit.pose, filmTime, how, stage));
}

void lowFromBridge(double filmTime, StagePose& stage)
{
    playFitted(filmTime,
               stage,
               fittedPlace({-0.0935f, 0.7267f, 0.0701f}, 73.9f, -15.7f, 19.6f),
               {.frets = {1.f, 4.f}, .elbowRaise = 44.f, .slant = 1.f, .energy = 1.f});
}

CameraPose lowFromBridgeCamera(double)
{
    return {.eye = spot + Vec3 {0.2989f, 0.8285f, 0.5628f},
            .target = spot + Vec3 {-0.0301f, 0.8211f, 0.0611f},
            .roll = 2.4f,
            .fieldOfView = 35.2f};
}

void pluckingEcu(double filmTime, StagePose& stage)
{
    playFitted(filmTime,
               stage,
               fittedPlace({0.3f, 0.72f, 0.2f}, 90.f, -15.f, 12.f),
               {.lowestString = 1, .highestString = 2, .pluckAt = 1.45f, .busy = 2.f, .energy = 1.f});
}

CameraPose pluckingEcuCamera(double)
{
    return {.eye = spot + Vec3 {0.5253f, 1.0488f, -0.2592f},
            .target = spot + Vec3 {0.3035f, 0.7375f, 0.2032f},
            .roll = 19.7f,
            .fieldOfView = 16.4f};
}

// As by the amplifier: on the floor.
void onFloor(double filmTime, StagePose& stage)
{
    const auto& p = gallery();
    stage.hide(p.standing.root);
    stage.hide(p.standingBass.root);
    stage.hide(p.box);
    auto base = poseAt(spot, 0.f, sitCrossLegged(p.seated.body.skeleton, {.lean = 10.f}));
    auto place = holdBass(p.seated, base, {.posture = BassPosture::CrossLegged, .rise = 28.f});
    stage.place(p.seatedBass.root, place);
    applyFigurePose(stage,
                    p.seated,
                    playBass(p.seated, p.seatedBass, place, base, filmTime, {.frets = {7.f, 12.f}}, stage));
}

CameraPose onFloorCamera(double)
{
    return {.eye = spot + Vec3 {0.55f, 1.25f, 1.5f}, .target = spot + Vec3 {0.05f, 0.45f, 0.1f}, .fieldOfView = 45.f};
}

// Shots 097 to 100, in front of a camera that stands still.
void walk(double filmTime, StagePose& stage)
{
    const auto& p = gallery();
    stage.hide(p.seated.root);
    stage.hide(p.seatedBass.root);
    stage.hide(p.box);

    auto path = BassWalk {.path = {{127.6, {-0.42f, 0.f, 0.f}, 34.f},
                                   {128.6, {-0.3f, 0.f, 0.f}, 34.f},
                                   {129.8, {0.02f, 0.f, 0.02f}, 38.f},
                                   {131.1, {0.38f, 0.f, 0.05f}, 56.f},
                                   {132.2, {1.3f, 0.f, 0.05f}, 90.f}}};
    playStanding(filmTime,
                 stage,
                 walkWithBass(p.standing, path, filmTime),
                 {.frets = {4.f, 9.f}, .energy = 0.6f, .isOnStrap = true});
}

CameraPose walkCamera(double)
{
    return {.eye = {0.f, 1.3f, 1.75f}, .target = {0.f, 1.22f, 0.f}, .fieldOfView = 40.f};
}

CameraPose walkFeetCamera(double)
{
    return {.eye = {0.3f, 0.9f, 4.2f}, .target = {0.3f, 0.85f, 0.f}, .fieldOfView = 30.f};
}
} // namespace

AVENGER_STAGE("performance/bass", BassPerformanceGallery)

AVENGER_TAKE("performance/bass-wide", "performance/bass", wide, Look {})
AVENGER_TAKE("performance/bass-standing", "performance/bass", standing, Look {})
AVENGER_TAKE("performance/bass-from-bridge", "performance/bass", fromBridge, close())
AVENGER_TAKE("performance/bass-plucking", "performance/bass", plucking, close())
AVENGER_TAKE("performance/bass-fretting", "performance/bass", fretting, close())
AVENGER_TAKE("performance/bass-from-headstock", "performance/bass", fromHeadstock, close())
AVENGER_TAKE_BLOCKED("performance/bass-011", "performance/bass", lowFromBridge, lowFromBridgeCamera, close())
AVENGER_TAKE_BLOCKED("performance/bass-103", "performance/bass", pluckingEcu, pluckingEcuCamera, close())
AVENGER_TAKE_BLOCKED("performance/bass-on-floor", "performance/bass", onFloor, onFloorCamera, Look {})
AVENGER_TAKE_BLOCKED("performance/bass-097", "performance/bass", walk, walkCamera, Look {})
AVENGER_TAKE_BLOCKED("performance/bass-walk-feet", "performance/bass", walk, walkFeetCamera, Look {})
} // namespace Avenger
