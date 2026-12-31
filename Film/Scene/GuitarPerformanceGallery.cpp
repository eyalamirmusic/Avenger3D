#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Performance/Guitar.h"

// The guitarist playing: seated with the red-brown guitar and, as a second one of
// him, standing with the sunburst on a strap. A take also has him lie back, or
// lets the second man do the fretting.
namespace Avenger
{
namespace
{
using namespace Characters;
using namespace Performance;

constexpr auto seatHeight = 0.45f;
const auto seat = Vec3 {-0.75f, seatHeight, 0.f};
const auto standing = Vec3 {0.85f, 0.f, 0.f};
const auto lens = Vec3 {0.85f, 1.35f, 2.6f};

struct GalleryParts
{
    FigureParts seated, standing, second;
    GuitarParts red, sunburst;
    NodeHandle redPick, sunburstPick, redStrap;
};

GalleryParts& parts()
{
    static auto handles = GalleryParts {};
    return handles;
}

const GalleryParts& gallery()
{
    findStage("performance/guitar");
    return parts();
}

GuitarHold seatedHold()
{
    return {.rise = 14.f, .forward = 24.f, .faceUp = 12.f};
}

GuitarHold standingHold()
{
    return {.posture = GuitarPosture::Standing,
            .rise = 40.f,
            .forward = 16.f,
            .faceUp = 6.f,
            .height = 0.05f,
            .across = -0.07f};
}

FigurePose seatedBase(const FigureParts& player)
{
    auto pose = seatAt(player, {.seat = seat, .lean = 13.f, .kneesApart = 0.38f});
    dress(pose, CastMember::Guitarist, "emblem-long");
    return pose;
}

FigurePose standingBase(const FigureParts& player)
{
    auto pose = standAt(player,
                        {.position = standing,
                         .facing = -8.f,
                         .options = {.stance = 0.27f, .weightShift = 0.2f},
                         .lean = 2.f});
    dress(pose, CastMember::Guitarist, "emblem-shorts");
    return pose;
}

GuitarPlaying seatedPart()
{
    return {.part = {.fret = 3.f, .wander = 2.f, .energy = 0.8f},
            .bow = 5.f,
            .footTap = 9.f,
            .pick = parts().redPick};
}

// Calm, and a look at the lens now and then.
GuitarPlaying standingPart()
{
    auto how = GuitarPlaying {.part = {.fret = 4.f, .wander = 3.f, .energy = 0.6f, .stroke = 2},
                              .rock = 0.7f,
                              .pick = parts().sunburstPick};
    how.glances = {{.from = 100.2, .to = 101.5, .at = GuitarLook::Point, .point = lens}};
    return how;
}

void playSeated(double filmTime, const GuitarPlaying& how, StagePose& stage)
{
    const auto& scene = parts();
    auto base = seatedBase(scene.seated);
    auto place = holdGuitar(scene.seated, scene.red, base, filmTime, how, seatedHold());
    stage.place(scene.red.root, place);
    applyFigurePose(
        stage,
        scene.seated,
        playGuitar(scene.seated, scene.red, place, base, filmTime, how, stage));
}

void playStanding(double filmTime, const GuitarPlaying& how, StagePose& stage)
{
    const auto& scene = parts();
    auto base = standingBase(scene.standing);
    auto place =
        holdGuitar(scene.standing, scene.sunburst, base, filmTime, how, standingHold());
    stage.place(scene.sunburst.root, place);
    applyFigurePose(
        stage,
        scene.standing,
        playGuitar(scene.standing, scene.sunburst, place, base, filmTime, how, stage));
}

class GuitarPerformanceStage final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        builder.add("Floor", makeFloor(9.f, 9.f), grey);
        builder.add("Wall", makeBox({9.f, 5.f, 0.1f}), grey, at({0.f, 2.5f, -1.8f}));
        builder.add("Seat",
                    makeBox({1.9f, seatHeight, 0.55f}),
                    builder.material("Seat", {0.05f, 0.05f, 0.055f}, 0.6f),
                    at({-0.45f - 0.3f, 0.5f * seatHeight, -0.12f}));

        auto& scene = parts();
        scene.seated = addFigure(builder, castFigure(CastMember::Guitarist));
        scene.standing = addFigure(builder, castFigure(CastMember::Guitarist));
        scene.second = addFigure(builder, castFigure(CastMember::SecondMan));
        scene.red = Props::addRedBrownGuitar(builder);
        scene.sunburst = Props::addSunburstGuitar(builder);
        scene.redPick = Props::addGuitarPick(builder);
        scene.sunburstPick = Props::addGuitarPick(builder, {.colour = {0.02f, 0.02f, 0.02f}});

        auto still = GuitarPlaying {.bow = 5.f};
        auto sitting = seatedBase(scene.seated);
        scene.redStrap = addWornStrap(
            builder,
            scene.seated,
            sitting,
            scene.red,
            holdGuitar(scene.seated, scene.red, sitting, -10.0, still, seatedHold()),
            {.width = 0.06f});
        auto upright = standingBase(scene.standing);
        addWornStrap(
            builder,
            scene.standing,
            upright,
            scene.sunburst,
            holdGuitar(scene.standing, scene.sunburst, upright, -10.0, {}, standingHold()));

        builder.rect({.name = "Key", .colour = {1.f, 0.97f, 0.92f}, .intensity = 60.f},
                     {-1.6f, 2.9f, 3.f},
                     {0.f, 0.8f, 0.f},
                     {1.6f, 1.6f});
        builder.rect({.name = "Fill", .colour = {0.88f, 0.94f, 1.f}, .intensity = 26.f},
                     {2.8f, 1.8f, 2.4f},
                     {0.f, 0.9f, 0.f},
                     {1.f, 1.8f});
        builder.setEnvironment(EACPModels::HdrImage::filled(16, 8, {0.5f, 0.5f, 0.52f}), 1.f);
    }

    void pose(double filmTime, StagePose& stage) const override
    {
        playSeated(filmTime, seatedPart(), stage);
        playStanding(filmTime, standingPart(), stage);
        stage.hide(parts().second.root);
    }
};

// ---------------------------------------------------------------------------
// Takes.
void asBuilt(double, StagePose&) {}

void lead(double filmTime, StagePose& stage)
{
    gallery();
    auto how = seatedPart();
    how.part = {.style = GuitarStyle::SingleNotes,
                .fret = 14.f,
                .wander = 3.5f,
                .fill = 1.f,
                .change = 8};
    playSeated(filmTime, how, stage);
}

void lying(double filmTime, StagePose& stage)
{
    const auto& scene = gallery();
    auto base = poseAt(seat + Vec3 {0.f, -seatHeight, 0.15f},
                       0.f,
                       lieBack(scene.seated.body.skeleton,
                               {.recline = 42.f, .seatHeight = seatHeight}));
    dress(base, CastMember::Guitarist, "emblem-long");
    auto how = seatedPart();
    how.bow = 0.f;
    how.look = GuitarLook::Point;
    how.lookPoint = {-0.2f, 1.9f, 1.2f};
    base.face = expression(Expression::Snarl);
    auto place = holdGuitar(scene.seated,
                            scene.red,
                            base,
                            filmTime,
                            how,
                            {.posture = GuitarPosture::LyingBack,
                             .rise = 22.f,
                             .forward = 6.f,
                             .faceUp = 0.f,
                             .height = 0.05f});
    stage.place(scene.red.root, place);
    stage.hide(scene.redStrap);
    applyFigurePose(
        stage,
        scene.seated,
        playGuitar(scene.seated, scene.red, place, base, filmTime, how, stage));
}

// The hand that has nothing to do lies on its thigh.
void restHand(const FigureParts& player, FigurePose& pose)
{
    auto lap = pointsOf(player, pose).lap;
    auto thigh = lap.translation + lap.rotation * Vec3 {0.12f, 0.004f, 0.08f};
    pose.left = flatHand();
    touchWith(player, pose, Side::Left, Finger::Middle, thigh, {0.f, -1.f, 0.f});
}

// One picks, the other frets: both are brought to a guitar that stays put.
void duo(double filmTime, StagePose& stage)
{
    const auto& scene = gallery();
    auto hold = seatedHold();
    hold.rise = 42.f;
    hold.forward = 4.f;
    auto base = seatedBase(scene.seated);
    auto place = holdGuitar(scene.seated, scene.red, base, -10.0, seatedPart(), hold);
    stage.place(scene.red.root, place);
    stage.hide(scene.redStrap);
    restHand(scene.seated, base);

    auto picking = seatedPart();
    picking.isFretting = false;
    picking.look = GuitarLook::PickingHand;
    applyFigurePose(
        stage,
        scene.seated,
        playGuitar(scene.seated, scene.red, place, base, filmTime, picking, stage));

    auto fretting = GuitarPlaying {.part = {.fret = 3.f, .wander = 2.f}, .isPicking = false};
    fretting.frettingSide = Side::Right;
    auto friendPose = seatAt(
        scene.second, {.seat = seat + Vec3 {0.7f, 0.f, 0.f}, .facing = -6.f, .lean = -4.f});
    friendPose.face = expression(Expression::Laugh);
    restHand(scene.second, friendPose);
    stage.show(scene.second.root);
    stage.hide(scene.standing.root);
    stage.hide(scene.sunburst.root);
    stage.hide(scene.sunburstPick);
    applyFigurePose(
        stage,
        scene.second,
        playGuitar(scene.second, scene.red, place, friendPose, filmTime, fretting, stage));
}

// A camera in the space of the seated guitar as it is held when nothing plays.
CameraPose beside(const Vec3& eye, const Vec3& target, float roll, float view)
{
    const auto& scene = gallery();
    auto place = holdGuitar(scene.seated,
                            scene.red,
                            seatedBase(scene.seated),
                            -10.0,
                            seatedPart(),
                            seatedHold());
    return {.eye = place.translation + place.rotation * eye,
            .target = place.translation + place.rotation * target,
            .roll = roll,
            .fieldOfView = view};
}

CameraPose wide(double)
{
    return {.eye = {0.f, 1.25f, 4.2f}, .target = {0.f, 0.86f, 0.f}, .fieldOfView = 31.f};
}

CameraPose pastHeadstock(double)
{
    return beside({0.95f, 0.2f, 0.56f}, {0.31f, 0.13f, 0.f}, 0.f, 50.f);
}

CameraPose neckSide(double)
{
    return beside({0.42f, 0.15f, 0.52f}, {0.21f, 0.12f, 0.f}, 0.f, 52.f);
}

CameraPose bodyAndPick(double)
{
    return beside({0.06f, 0.3f, 0.62f}, {0.08f, 0.13f, 0.f}, 0.f, 42.f);
}

CameraPose overhead(double)
{
    return {.eye = {-0.55f, 2.15f, 1.15f}, .target = {-0.62f, 0.72f, 0.2f}, .fieldOfView = 45.f};
}

CameraPose standingFull(double)
{
    return {.eye = lens, .target = {0.85f, 0.9f, 0.f}, .fieldOfView = 45.f};
}

CameraPose standingBack(double)
{
    return {.eye = {2.f, 1.5f, -1.5f}, .target = {0.85f, 1.1f, 0.f}, .fieldOfView = 40.f};
}

CameraPose lyingHigh(double)
{
    return {.eye = {-0.2f, 1.9f, 1.2f}, .target = {-0.72f, 0.72f, 0.05f}, .fieldOfView = 55.f};
}

CameraPose duoFront(double)
{
    return {.eye = {-0.4f, 1.2f, 1.95f}, .target = {-0.4f, 0.95f, 0.f}, .fieldOfView = 40.f};
}
} // namespace

AVENGER_STAGE("performance/guitar", GuitarPerformanceStage)
AVENGER_TAKE_BLOCKED("performance/guitar-wide", "performance/guitar", asBuilt, wide, Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-headstock",
                     "performance/guitar",
                     asBuilt,
                     pastHeadstock,
                     Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-lead", "performance/guitar", lead, neckSide, Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-body",
                     "performance/guitar",
                     asBuilt,
                     bodyAndPick,
                     Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-overhead",
                     "performance/guitar",
                     asBuilt,
                     overhead,
                     Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-standing",
                     "performance/guitar",
                     asBuilt,
                     standingFull,
                     Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-standing-back",
                     "performance/guitar",
                     asBuilt,
                     standingBack,
                     Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-lying",
                     "performance/guitar",
                     lying,
                     lyingHigh,
                     Look {})
AVENGER_TAKE_BLOCKED("performance/guitar-duo", "performance/guitar", duo, duoFront, Look {})
} // namespace Avenger
