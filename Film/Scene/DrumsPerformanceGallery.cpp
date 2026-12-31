#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Performance/Drums.h"

// The drummer at the kit on a plain floor, playing the film's drumming in time
// with the track. The cameras stand about where the film's do.
namespace Avenger
{
namespace
{
using namespace Characters;

class DrumsPerformanceGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        auto floor = makeFloor(9.f, 9.f);

        for (auto& vertex: floor.vertices)
            vertex.uv0 = {vertex.position.x, -vertex.position.z};

        builder.add("Ground", std::move(floor), grey);
        kit = Props::addDrumKit(builder);
        drummer = addFigure(builder, castFigure(CastMember::Drummer));
        sticks = Props::addDrumSticks(builder);

        builder.spot({.name = "Key", .intensity = 85.f, .size = 0.25f},
                     {1.3f, 3.1f, 1.7f},
                     {-0.1f, 0.7f, 0.4f},
                     34.f,
                     54.f);
        builder.spot(
            {.name = "Fill", .intensity = 26.f, .size = 0.6f, .castsShadows = false},
            {2.4f, 1.5f, 1.2f},
            {0.f, 0.5f, 0.5f},
            40.f,
            60.f);
        builder.setEnvironment({}, 0.4f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        auto seated = Performance::seatAtDrums(drummer, kit, {});
        auto played =
            Performance::playDrums(drummer, kit, {}, seated, filmTime, {}, pose);
        applyFigurePose(pose, drummer, played);
        Performance::placeDrumSticks(pose, drummer, played, sticks);
    }

private:
    Props::DrumKitParts kit;
    Props::DrumStickPair sticks;
    FigureParts drummer;
};

// As shots 010 and 014, a little further back.
CameraPose wide(double)
{
    return {.eye = {1.75f, 1.55f, 1.95f},
            .target = {-0.08f, 0.82f, 0.38f},
            .fieldOfView = 40.f};
}

// As shot 121.
CameraPose overhead(double)
{
    return {.eye = {1.02f, 2.15f, 1.32f},
            .target = {-0.12f, 0.78f, 0.42f},
            .fieldOfView = 45.f};
}

// As shot 004, between the stands.
CameraPose pedals(double)
{
    return {.eye = {0.36f, 0.3f, 0.28f},
            .target = {-0.14f, 0.13f, 0.62f},
            .fieldOfView = 52.f};
}

// As shot 044, beside the front crash.
CameraPose snare(double)
{
    return {.eye = {-0.07f, 1.4f, 0.86f},
            .target = {0.0f, 0.68f, 0.5f},
            .fieldOfView = 62.f};
}

Look look()
{
    auto look = Look {};
    look.focus.aperture = 0.f;
    return look;
}
} // namespace

AVENGER_STAGE("performance/drums", DrumsPerformanceGallery)
AVENGER_TAKE("performance/drums-wide", "performance/drums", wide, look())
AVENGER_TAKE("performance/drums-overhead", "performance/drums", overhead, look())
AVENGER_TAKE("performance/drums-pedals", "performance/drums", pedals, look())
AVENGER_TAKE("performance/drums-snare", "performance/drums", snare, look())
} // namespace Avenger
