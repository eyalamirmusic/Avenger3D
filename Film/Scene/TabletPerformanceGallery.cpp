#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioStage.h"
#include "Film/Takes/IPad/TabletCamera.h"

// The tablet being played, in dim light: on a lap, and on a dark table with only
// hands reaching in. Which passage it is follows from the film time, so any
// moment of the film's tablet shots can be looked at here.
namespace Avenger
{
namespace
{
using namespace Performance;
using namespace Characters;
using namespace Props;

constexpr auto stageId = "performance/tablet";
constexpr auto seatHeight = 0.44f;

TRS lapPlace()
{
    return at({0.f, seatHeight + 0.18f, 0.35f}, turnY(180.f) * turnX(14.f));
}

TRS tablePlace()
{
    return at({3.f, 0.72f, 0.f}, turnY(180.f));
}

struct GalleryParts
{
    FigureParts player;
    IPadParts tablet;
};

GalleryParts& parts()
{
    static auto made = GalleryParts {};
    return made;
}

const GalleryParts& gallery()
{
    findStage(stageId);
    return parts();
}

TabletPassage passageAt(double time)
{
    if (time < 11.24)
        return TabletPassage::StartScreen;

    if (time < 17.0)
        return TabletPassage::LapFront;

    if (time < 75.0)
        return TabletPassage::TouchKeys;

    if (time < 98.0)
        return TabletPassage::Synth;

    if (time < 110.0)
        return TabletPassage::Desk;

    if (time < 140.12)
        return TabletPassage::LapSide;

    if (time < 149.5)
        return TabletPassage::CloseUp;

    if (time < 153.6)
        return TabletPassage::DeskLap;

    return time < 165.0 ? TabletPassage::Floor : TabletPassage::EndCard;
}

IPadScreen screenAt(double time, const TabletPlaying& how)
{
    if (passageAt(time) == TabletPassage::EndCard)
        return endCardScreen(time);

    auto isRecording = time >= 5.24 && time < 8.26;
    return how.screen == IPadScreen::Start && isRecording ? IPadScreen::Recording : how.screen;
}

void play(double time, StagePose& pose, const GalleryParts& scene, const TRS& tabletPlace, const FigurePose& base)
{
    auto how = tabletPassage(passageAt(time));
    how.screen = screenAt(time, how);
    pose.place(scene.tablet.root, tabletPlace);
    showIPadScreen(pose, scene.tablet, how.screen);

    if (how.screen == IPadScreen::Recording)
        showLiveWaveform(pose, scene.tablet, time);

    applyFigurePose(pose, scene.player, playTablet(scene.player, scene.tablet, tabletPlace, base, time, how, pose));
}

class TabletPerformanceGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto floor = builder.material("Floor", {0.09f, 0.09f, 0.1f}, 0.8f);
        auto box = builder.material("Box", {0.16f, 0.15f, 0.14f}, 0.7f);
        builder.add("Floor", makeFloor(9.f, 6.f), floor, at({1.5f, 0.f, 0.f}));
        builder.add("Seat", Shapes::roundedBox({0.5f, seatHeight, 0.42f}, 0.01f, 2), box, at({0.f, 0.5f * seatHeight, 0.f}));

        auto wood = Materials::wood(builder, {.tone = Materials::WoodTone::Walnut});
        wood.baseColourFactor = {0.12f, 0.12f, 0.13f, 1.f};
        builder.add("Table",
                    Shapes::roundedBox({1.2f, 0.03f, 0.8f}, 0.004f, 2),
                    builder.material(std::move(wood)),
                    at(tablePlace().translation - Vec3 {0.f, 0.015f, 0.f}));

        parts().player = addFigure(builder, castFigure(CastMember::Jordan));
        parts().tablet = addIPad(builder, {}, lapPlace());

        for (auto x: {0.f, 3.f})
            builder.spot({.name = "Key", .colour = {1.f, 0.93f, 0.84f}, .intensity = 9.f, .size = 0.3f},
                         {x - 1.1f, 2.1f, 1.3f},
                         {x, 0.7f, 0.2f},
                         22.f,
                         38.f);

        builder.setEnvironment({}, 0.16f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        const auto& scene = parts();
        auto base = seatAt(scene.player, {.seat = {0.f, seatHeight, 0.f}, .lean = 18.f});
        dress(base, CastMember::Jordan, "brown-print", "none");
        play(filmTime, pose, scene, lapPlace(), base);
    }
};

void onTable(double filmTime, StagePose& pose)
{
    const auto& scene = gallery();
    play(filmTime, pose, scene, tablePlace(), behindTablet(scene.player, tablePlace(), 0.f));
}

CameraPose lapFront(double)
{
    return {.eye = {0.75f, 1.75f, 1.55f}, .target = {0.f, 0.82f, 0.2f}, .fieldOfView = 38.f};
}

CameraPose lapAbove(double)
{
    return tabletCamera(lapPlace(), {.eye = {-0.55f, 0.72f, -0.05f}, .aim = {0.02f, 0.05f}}, 36.f);
}

CameraPose lapClose(double)
{
    return tabletCamera(lapPlace(), {.eye = {-0.17f, 0.34f, -0.24f}, .aim = {0.f, 0.02f}, .roll = -175.f}, 40.f);
}

// The film's own views of the screen: see Takes/IPad.
CameraPose startScreen(double)
{
    return tabletCamera(tablePlace(),
                        {.eye = {0.0349f, 0.2933f, -0.0876f}, .aim = {0.0019f, -0.0109f}, .roll = 156.59f},
                        29.f);
}

CameraPose touchKeys(double)
{
    return tabletCamera(tablePlace(),
                        {.eye = {-0.0628f, 0.3318f, -0.2891f}, .aim = {0.0055f, 0.0077f}, .roll = -174.06f},
                        24.f);
}

CameraPose closeUp(double)
{
    return tabletCamera(lapPlace(),
                        {.eye = {-0.14f, 0.21f, -0.155f}, .aim = {-0.015f, 0.025f}, .roll = -177.f},
                        36.f);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.2f;
    look.bloom = 0.06f;
    return look;
}
} // namespace

AVENGER_STAGE(stageId, TabletPerformanceGallery)
AVENGER_TAKE("performance/tablet-lap-wide", stageId, lapFront, look())
AVENGER_TAKE("performance/tablet-lap-above", stageId, lapAbove, look())
AVENGER_TAKE("performance/tablet-lap-close", stageId, lapClose, look())
AVENGER_TAKE("performance/tablet-close-up", stageId, closeUp, look())
AVENGER_TAKE_BLOCKED("performance/tablet-start-screen", stageId, onTable, startScreen, look())
AVENGER_TAKE_BLOCKED("performance/tablet-touch-keys", stageId, onTable, touchKeys, look())
} // namespace Avenger
