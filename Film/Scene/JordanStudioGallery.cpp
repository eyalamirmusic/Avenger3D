#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Sets/JordanStudio.h"

namespace Avenger
{
namespace
{
Sets::JordanStudioParts& builtParts()
{
    static auto parts = Sets::JordanStudioParts {};
    return parts;
}

class JordanStudioGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto& parts = builtParts();
        parts = Sets::addJordanStudio(builder);

        // Stands in for the workstation, which is a prop of its own.
        auto black = builder.material(Materials::glossyPlastic(builder));
        builder.add("WorkstationBox",
                    Shapes::roundedBox({1.45f, 0.13f, 0.4f}, 0.015f),
                    black,
                    at({0.f, 0.9f, 0.f}),
                    parts.workstation.node);

        for (auto side: {-1.f, 1.f})
            builder.add("WorkstationLeg",
                        Shapes::roundedBox({0.07f, 0.84f, 0.16f}, 0.008f),
                        black,
                        at({side * 0.42f, 0.42f, 0.f}),
                        parts.workstation.node);
    }
};

// From the front left corner, the usual cameras' side.
CameraPose wideA(double)
{
    return {.eye = {-1.75f, 2.f, 2.3f}, .target = {0.2f, 0.95f, -0.95f}, .fieldOfView = 58.f};
}

// The opposite corner: the front wall, the synth zone and the desk.
CameraPose wideB(double)
{
    return {.eye = {1.4f, 2.1f, -1.9f}, .target = {0.05f, 0.75f, 0.9f}, .fieldOfView = 64.f};
}

CameraPose shelfUnit(double)
{
    return {.eye = {0.75f, 1.45f, 0.1f}, .target = {0.1f, 1.2f, -2.f}, .fieldOfView = 48.f};
}

// As in shot 020, from his left, where the cupboard is shut.
CameraPose profile(double)
{
    return {.eye = {-0.5f, 1.38f, 1.4f}, .target = {0.09f, 1.27f, -0.8f}, .fieldOfView = 35.f};
}

void shutCupboard(double, StagePose& pose)
{
    findStage("sets/jordan-studio"); // builds it the first time
    pose.turn(builtParts().cupboardDoor,
              turnY(Sets::JordanStudioOptions {}.cupboardDoorAngle));
}

Look makeLook(float exposure)
{
    auto look = Look {};
    look.exposure = exposure;
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.92f;
    return look;
}
} // namespace

AVENGER_STAGE("sets/jordan-studio", JordanStudioGallery)
AVENGER_TAKE("sets/jordan-studio-wide-a", "sets/jordan-studio", wideA, makeLook(1.6f))
AVENGER_TAKE("sets/jordan-studio-wide-b", "sets/jordan-studio", wideB, makeLook(1.6f))
AVENGER_TAKE("sets/jordan-studio-shelves", "sets/jordan-studio", shelfUnit, makeLook(1.2f))
AVENGER_TAKE_BLOCKED("sets/jordan-studio-profile",
                     "sets/jordan-studio",
                     shutCupboard,
                     profile,
                     makeLook(1.2f))
} // namespace Avenger
