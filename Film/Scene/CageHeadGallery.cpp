#include "Film/Characters/Cast.h"
#include "Film/Characters/Figure.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

// The singer with the sculpted head (HeadShape::sculpted), complete and on his
// neck: with all he wears, without glasses and headphones, and beside them the
// head he has now, both ways.
namespace Avenger
{
namespace
{
using namespace Characters;

enum Shown
{
    Dressed,
    Bare,
    Before,
    BareBefore
};

constexpr auto spacing = 1.4f;

// Where each one's mouth is.
Vector<Vec3>& mouths()
{
    static auto places = Vector<Vec3> {};
    return places;
}

class CageHeadGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        builder.add("Ground", makeFloor(9.f, 8.f), grey, at({spacing, 0.f, 0.f}));
        builder.add("Backdrop", makeBox({9.f, 4.f, 0.05f}), grey, at({spacing, 2.f, -1.6f}));

        for (auto shown: {Dressed, Bare, Before, BareBefore})
        {
            auto options = castFigure(CastMember::Vocalist);
            options.head.shape.sculpted = shown == Dressed || shown == Bare;

            if (shown == Bare || shown == BareBefore)
            {
                options.head.glasses = GlassesStyle::None;
                options.head.headphones = HeadphoneStyle::None;
                options.head.headphoneCable = HeadphoneCable::None;
                options.head.moreAccessories.clear();
            }

            figures.add(addFigure(builder, options));
        }

        auto stage = StagePose {builder.getModel()};
        pose(0., stage);
        auto placed = EACPModels::evaluatePose(builder.getModel(), stage.getPose());
        mouths().clear();

        for (const auto& figure: figures)
            mouths().add(
                placed.worldMatrixOf(figure.head.mouthAnchor.index).decompose().translation);

        builder.sun({.name = "Key", .colour = {1.f, 0.95f, 0.88f}, .intensity = 4.2f, .size = 0.06f},
                    {0.55f, -0.75f, -0.8f});
        builder.sun({.name = "Fill",
                     .colour = {0.82f, 0.9f, 1.f},
                     .intensity = 0.9f,
                     .castsShadows = false},
                    {-0.8f, 0.1f, -0.5f});
        builder.setEnvironment({}, 0.55f);
    }

    void pose(double time, StagePose& stage) const override
    {
        for (int i = 0; i < figures.size(); ++i)
        {
            auto figure =
                standAt(figures[i], {.position = {spacing * static_cast<float>(i), 0.f, 0.f}});
            figure.face = faceAt(time);
            applyFigurePose(stage, figures[i], figure);
        }
    }

private:
    // A second each, from rest on.
    static FacePose faceAt(double time)
    {
        static const FacePose faces[] = {{},
                                         {.lids = {0.5f, 0.5f}},
                                         {.lids = {1.f, 1.f}},
                                         {.jawOpen = 1.f, .strain = 1.f},
                                         {.jawOpen = 0.05f, .teethBared = 1.f},
                                         {.jawOpen = 0.3f, .mouthRound = 1.f}};
        constexpr auto last = static_cast<int>(std::size(faces)) - 1;
        return faces[std::clamp(static_cast<int>(time), 0, last)];
    }

    Vector<FigureParts> figures;
};

struct View
{
    Shown shown = Dressed;

    // To his left and up, in degrees.
    float turn = 0.f;
    float up = 0.f;

    // From his mouth, in millimetres.
    Vec3 target {0.f, 48.f, -10.f};
    float fieldOfView = 19.f;
};

constexpr View views[] = {{Dressed, 0.f, 2.f},
                          {Dressed, 42.f, 2.f},
                          {Dressed, 90.f, 0.f, {0.f, 48.f, -60.f}, 20.f},
                          {Bare, 25.f, -38.f, {0.f, 15.f, -30.f}, 17.f},
                          {Bare, 128.f, 0.f, {40.f, 20.f, -100.f}, 15.f},
                          {Before, 0.f, 2.f},
                          {Bare, 0.f, 0.f, {0.f, 30.f, -10.f}, 10.f},
                          {Bare, 65.f, -12.f, {20.f, 10.f, -60.f}, 13.f},
                          {BareBefore, 65.f, -12.f, {20.f, 10.f, -60.f}, 13.f}};

template <int index>
CameraPose camera(double)
{
    constexpr auto radians = std::numbers::pi_v<float> / 180.f;
    const auto& view = views[index];
    auto target = mouths()[static_cast<int>(view.shown)]+ view.target * 0.001f;
    auto turn = view.turn * radians;
    auto up = view.up * radians;
    auto away = Vec3 {std::sin(turn) * std::cos(up), std::sin(up), std::cos(turn) * std::cos(up)};
    return {.eye = target + away * 0.95f, .target = target, .fieldOfView = view.fieldOfView};
}

AVENGER_STAGE("characters/cage-head", CageHeadGallery)
AVENGER_TAKE("characters/cage-head-front", "characters/cage-head", camera<0>, Look {})
AVENGER_TAKE("characters/cage-head-three-quarter", "characters/cage-head", camera<1>, Look {})
AVENGER_TAKE("characters/cage-head-profile", "characters/cage-head", camera<2>, Look {})
AVENGER_TAKE("characters/cage-head-below", "characters/cage-head", camera<3>, Look {})
AVENGER_TAKE("characters/cage-head-ear", "characters/cage-head", camera<4>, Look {})
AVENGER_TAKE("characters/cage-head-before", "characters/cage-head", camera<5>, Look {})
AVENGER_TAKE("characters/cage-head-close", "characters/cage-head", camera<6>, Look {})
AVENGER_TAKE("characters/cage-head-jaw", "characters/cage-head", camera<7>, Look {})
AVENGER_TAKE("characters/cage-head-before-jaw", "characters/cage-head", camera<8>, Look {})
} // namespace
} // namespace Avenger
