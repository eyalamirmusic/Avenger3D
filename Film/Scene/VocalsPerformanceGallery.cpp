#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Performance/Vocals.h"
#include "Film/Props/MicStands.h"

// The singer at a microphone, singing the film: `--take performance/vocals-front
// --time 92.5` shows what his face does then. Close to him the microphone is out
// of the way, for the mouth to be compared with the original's.
namespace Avenger
{
namespace
{
using namespace Characters;
using namespace Performance;

struct VocalsParts
{
    FigureParts singer;
    NodeHandle microphone;

    // In front of the lips, as a take would place its own.
    Vec3 mouth;
};

VocalsParts& parts()
{
    static auto made = VocalsParts {};
    return made;
}

FigurePose atMicrophone()
{
    return standAt(parts().singer,
                   {.position = {}, .options = {.stance = 0.3f, .weightShift = 0.2f}, .lean = 4.f});
}

const Vec3& mouthPlace()
{
    findStage("performance/vocals");
    return parts().mouth;
}

class VocalsStage final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto floor = builder.material("Floor", {0.2f, 0.17f, 0.14f}, 0.6f);
        auto wall = builder.material("Wall", {0.1f, 0.105f, 0.11f}, 0.9f);
        builder.add("Floor", makeFloor(6.f, 6.f), floor);
        builder.add("Wall", makeBox({6.f, 3.f, 0.1f}), wall, at({0.f, 1.5f, -1.4f}));

        parts().singer = addFigure(builder, castFigure(CastMember::Vocalist));
        parts().mouth = pointsOf(parts().singer, atMicrophone()).mouth.translation;
        parts().microphone =
            Props::addVocalMicrophone(builder,
                                      {.mouth = parts().mouth, .standAt = {0.6f, 0.f, 0.7f}})
                .root;

        builder.spot({.name = "Key", .intensity = 70.f, .size = 0.4f},
                     {-1.5f, 2.8f, 2.4f},
                     {0.f, 1.4f, 0.f},
                     34.f,
                     50.f);
        builder.spot({.name = "Fill",
                      .colour = {0.82f, 0.9f, 1.f},
                      .intensity = 18.f,
                      .size = 0.6f,
                      .castsShadows = false},
                     {2.6f, 1.5f, 2.6f},
                     {0.f, 1.3f, 0.f},
                     40.f,
                     55.f);
        builder.spot({.name = "Rim", .intensity = 30.f, .size = 0.4f, .castsShadows = false},
                     {1.8f, 2.8f, -1.2f},
                     {0.f, 1.5f, 0.f},
                     50.f,
                     65.f);
        builder.setEnvironment({}, 0.4f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        const auto& singer = parts().singer;
        applyFigurePose(pose, singer, sing(singer, atMicrophone(), filmTime));
    }
};

void singFor(double filmTime, StagePose& stage, const Singing& how, bool hasMicrophone)
{
    auto mouth = mouthPlace();
    const auto& singer = parts().singer;
    auto options = how;
    options.mouth = mouth;
    applyFigurePose(stage, singer, sing(singer, atMicrophone(), filmTime, options));

    if (!hasMicrophone)
        stage.hide(parts().microphone);
}

CameraPose front(double)
{
    auto mouth = mouthPlace();
    return {.eye = mouth + Vec3 {0.04f, 0.04f, 0.75f},
            .target = mouth + Vec3 {0.f, 0.045f, 0.f},
            .fieldOfView = 26.f};
}

CameraPose profile(double)
{
    auto mouth = mouthPlace();
    return {.eye = mouth + Vec3 {0.7f, 0.02f, 0.05f},
            .target = mouth + Vec3 {0.f, 0.035f, -0.05f},
            .fieldOfView = 26.f};
}

CameraPose mouthOnly(double)
{
    auto mouth = mouthPlace();
    return {.eye = mouth + Vec3 {0.12f, -0.03f, 0.42f},
            .target = mouth + Vec3 {0.f, 0.005f, 0.f},
            .fieldOfView = 17.f};
}

CameraPose below(double)
{
    auto mouth = mouthPlace();
    return {.eye = mouth + Vec3 {0.22f, -0.38f, 0.55f},
            .target = mouth + Vec3 {0.f, 0.02f, -0.02f},
            .fieldOfView = 34.f};
}

CameraPose wide(double)
{
    return {.eye = {0.9f, 1.55f, 3.3f}, .target = {0.f, 0.95f, 0.f}, .fieldOfView = 36.f};
}

// Into the lens, as in `front-slim-mic-left`.
void singToLens(double filmTime, StagePose& stage)
{
    singFor(filmTime, stage, {.manner = {.look = front(filmTime).eye}}, false);
}

void singPastCamera(double filmTime, StagePose& stage)
{
    singFor(filmTime, stage, {.manner = {.lean = 4.f, .frown = 0.2f}}, false);
}

void singLookingUp(double filmTime, StagePose& stage)
{
    singFor(filmTime, stage, {.manner = {.chinUp = 10.f}}, false);
}

void singWithArms(double filmTime, StagePose& stage)
{
    auto how = Singing {.mouthFreedom = 0.05f, .movement = 1.4f};
    how.moments = {
        {.from = 136.5,
         .to = 143.8,
         .manner = {.chinUp = 10.f, .lean = -7.f, .gesture = SingerGesture::ArmsWide}},
        {.from = 147.8, .to = 153.7, .manner = {.gesture = SingerGesture::OpenHands}},
        {.from = 169.7, .to = 171.4, .manner = {.gesture = SingerGesture::Fists}},
    };
    singFor(filmTime, stage, how, true);
}

Look close()
{
    auto look = Look {};
    look.focus.aperture = 11.f;
    return look;
}
} // namespace

AVENGER_STAGE("performance/vocals", VocalsStage)

AVENGER_TAKE_BLOCKED("performance/vocals-front", "performance/vocals", singToLens, front, close())
AVENGER_TAKE_BLOCKED(
    "performance/vocals-profile", "performance/vocals", singPastCamera, profile, close())
AVENGER_TAKE_BLOCKED(
    "performance/vocals-mouth", "performance/vocals", singToLens, mouthOnly, close())
AVENGER_TAKE_BLOCKED(
    "performance/vocals-below", "performance/vocals", singLookingUp, below, close())
AVENGER_TAKE_BLOCKED("performance/vocals-wide", "performance/vocals", singWithArms, wide, Look {})
} // namespace Avenger
