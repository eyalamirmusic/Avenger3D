#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Canvas/CanvasSamples.h"
#include "Film/Kit/Canvas/CanvasSurface.h"

namespace Avenger
{
namespace
{
// Three boards in a row under even light: a test card, a type specimen and a
// glowing app screen.
class KitCanvasStage final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto wall = builder.material("Wall", {0.2f, 0.2f, 0.21f}, 0.95f);
        builder.add("Wall", makeBox({5.f, 2.4f, 0.1f}), wall, at({0.f, 1.2f, -0.1f}));

        auto card = printMaterial(builder, "TestCard", drawTestCard());
        builder.add("TestCard", makePanel(1.2f, 1.2f), card, at({-1.4f, 1.2f, 0.f}));

        auto specimen = printMaterial(builder, "TypeSpecimen", drawTypeSpecimen());
        builder.add("TypeSpecimen", makePanel(1.2f, 1.2f), specimen, at({0.f, 1.2f, 0.f}));

        auto app = screenMaterial(builder, toScreenImage(drawMockApp(), "MockApp"));
        builder.add("MockApp", makePanel(1.28f, 0.72f), app, at({1.42f, 1.2f, 0.f}));

        builder.sun({.name = "Sun", .intensity = 2.f, .castsShadows = false},
                    {0.f, -0.5f, -1.f});
        builder.setEnvironment({}, 0.6f);
    }

    void pose(double, StagePose&) const override {}
};

CameraPose camera(double)
{
    return {.eye = {0.f, 1.2f, 4.6f}, .target = {0.f, 1.2f, 0.f}, .fieldOfView = 30.f};
}
} // namespace

AVENGER_STAGE("kit/canvas", KitCanvasStage)
AVENGER_TAKE("kit/canvas-wide", "kit/canvas", camera, Look {})
} // namespace Avenger
