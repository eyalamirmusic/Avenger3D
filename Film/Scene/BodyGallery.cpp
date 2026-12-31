#include "Film/Characters/Body.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Boxes.h"

#include <array>
#include <cmath>

// Five bodies without heads and hands, in different builds, clothes and poses.
namespace Avenger
{
namespace
{
using namespace Characters;

enum Exhibit
{
    Standing,
    Seated,
    Kneeling,
    CrossLegged,
    LyingBack
};

constexpr auto exhibitCount = 5;

Vec3 placeOf(int exhibit)
{
    auto x = std::array {-2.45f, -1.25f, 0.f, 1.3f, 2.6f};
    return {x[static_cast<std::size_t>(exhibit)], 0.f, 0.f};
}

Canvas ovalEmblem()
{
    auto canvas = Canvas {1024, 640};
    canvas.clear(hex(0xd8d8d4, 0.f));

    for (int i = 0; i < 7; ++i)
        canvas.strokeEllipse(Box2 {40.f, 60.f, 944.f, 520.f}.inset(13.f * static_cast<float>(i)),
                             i == 0 ? 12.f : 4.f,
                             hex(0xd8d8d4));

    canvas.drawText("NOX",
                    {512.f, 330.f},
                    330.f,
                    hex(0xd8d8d4),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    return canvas;
}

Canvas fourFaces()
{
    auto canvas = Canvas {1024, 1150};
    canvas.clear(hex(0x101a3c, 0.f));
    canvas.drawText("THE QUARTET",
                    {512.f, 70.f},
                    110.f,
                    hex(0x0e1430),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});

    auto colours = std::array {hex(0xb8283c), hex(0xd9d9d6), hex(0xd6cf2e), hex(0x8c1d34)};

    for (int i = 0; i < 4; ++i)
    {
        auto x = 70.f + 450.f * static_cast<float>(i % 2);
        auto y = 170.f + 480.f * static_cast<float>(i / 2);
        canvas.fillRect({x, y, 430.f, 460.f}, colours[static_cast<std::size_t>(i)]);
        canvas.fillEllipse({x + 60.f, y + 40.f, 310.f, 330.f}, hex(0x111111));
        canvas.fillEllipse({x + 105.f, y + 140.f, 220.f, 260.f}, hex(0xdededa));
        canvas.fillEllipse({x + 90.f, y + 90.f, 250.f, 120.f}, hex(0x111111));
        canvas.fillCircle({x + 170.f, y + 245.f}, 16.f, hex(0x111111));
        canvas.fillCircle({x + 262.f, y + 245.f}, 16.f, hex(0x111111));
        canvas.fillRect({x + 180.f, y + 335.f, 75.f, 12.f}, hex(0x111111));
    }

    return canvas;
}

Canvas comicCover()
{
    auto canvas = Canvas {1024, 1300};
    canvas.clear(hex(0x141414, 0.f));
    canvas.fillRect({20.f, 20.f, 984.f, 1260.f}, hex(0x17181a));
    canvas.fillRect({20.f, 20.f, 984.f, 110.f},
                    Paint::checkerboard(36.f, hex(0x111111), hex(0xe8e8e4)));
    canvas.fillPolygon({{60, 330}, {240, 170}, {420, 260}, {600, 160}, {960, 330}, {700, 420}, {300, 430}},
                       hex(0xb0268c));
    canvas.drawText("NIGHTOWL",
                    {512.f, 330.f},
                    158.f,
                    hex(0xf2d21e),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true, .rotation = 6.f});
    canvas.drawText("HOOT! WHO GOES THERE?",
                    {512.f, 500.f},
                    62.f,
                    hex(0x5fc36a),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    canvas.fillCurve({{120, 1150}, {200, 700}, {330, 600}, {450, 760}, {520, 1150}}, hex(0x2c5fb4));
    canvas.fillCurve({{480, 1150}, {560, 760}, {720, 620}, {860, 800}, {930, 1150}}, hex(0xe08a28));
    canvas.fillCircle({325.f, 640.f}, 80.f, hex(0x9aa2ae));
    canvas.fillCircle({715.f, 655.f}, 80.f, hex(0xe6c23a));

    for (int i = 0; i < 3; ++i)
        canvas.fillRect({60.f + 310.f * static_cast<float>(i), 1130.f, 280.f, 120.f}, hex(0xe8e8e4));

    return canvas;
}

Canvas inkBlots()
{
    auto canvas = Canvas {1024, 1024};
    canvas.clear(hex(0x1d1917, 0.f));
    auto ink = hex(0x1d1917, 0.75f);

    for (int i = 0; i < 9; ++i)
    {
        auto from = static_cast<float>(i);
        auto x = 250.f + 65.f * from;
        auto sway = 90.f * std::sin(from * 1.7f);
        canvas.drawCurve({{x - 180.f, 60.f + 40.f * from}, {x + sway, 300.f}, {x - sway, 560.f}, {x + 120.f, 940.f - 50.f * from}},
                         14.f + 6.f * static_cast<float>(i % 3),
                         ink);
        canvas.fillCircle({x + sway, 300.f}, 34.f, ink);
    }

    canvas.fillCircle({780.f, 420.f}, 22.f, hex(0x8c2018));
    return canvas;
}

Canvas greenPanel()
{
    auto canvas = Canvas {900, 1100};
    canvas.clear(hex(0x37a03c, 0.f));
    canvas.fillRect({20.f, 20.f, 860.f, 1060.f}, hex(0x37a03c));
    canvas.fillEllipse({230.f, 330.f, 480.f, 620.f}, hex(0xefefec));
    canvas.fillCurve({{200, 700}, {170, 420}, {420, 250}, {720, 330}, {780, 720}, {690, 520}, {480, 420}, {300, 520}},
                     hex(0x121212));
    canvas.fillEllipse({330.f, 600.f, 90.f, 36.f}, hex(0x121212));
    canvas.fillEllipse({520.f, 600.f, 90.f, 36.f}, hex(0x121212));
    canvas.fillEllipse({410.f, 790.f, 120.f, 46.f}, hex(0x121212));
    canvas.fillEllipse({420.f, 60.f, 420.f, 210.f}, hex(0xcfe04a));
    canvas.drawText("OH NO!",
                    {630.f, 165.f},
                    90.f,
                    hex(0x121212),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    return canvas;
}

BodyOptions optionsFor(int exhibit)
{
    auto options = BodyOptions {};
    options.placement = at(placeOf(exhibit));
    auto& outfit = options.outfit;

    if (exhibit == Standing)
    {
        options.shape = {.height = 1.8f, .build = -0.15f};
        options.skin = Materials::skinFair;
        outfit.shirt.front = ShirtPrint {ovalEmblem(), {0.25f, 0.156f}, 0.1f};
        outfit.trousers = {.isShorts = true, .hasCargoPockets = true, .wash = 0.4f};
        outfit.shoes.hasBands = true;
        options.placement.rotation = turnY(12.f);
    }

    if (exhibit == Seated)
    {
        options.shape = {.height = 1.78f, .build = -0.55f};
        outfit.shirt.colour = {0.02f, 0.055f, 0.33f};
        outfit.shirt.front = ShirtPrint {fourFaces(), {0.27f, 0.303f}, 0.06f};
        outfit.trousers = {.wash = 0.75f};
        outfit.wristThing = WristThing::Band;
        outfit.wristSide = Side::Right;
    }

    if (exhibit == Kneeling)
    {
        options.skin = Materials::skinFair;
        outfit.shirt.colour = {0.115f, 0.085f, 0.065f};
        outfit.shirt.front = ShirtPrint {inkBlots(), {0.3f, 0.3f}, 0.03f, 0.05f};
        outfit.trousers = {.cloth = TrouserCloth::Camouflage, .isShorts = true, .hasCargoPockets = true};
        outfit.shoes = {.kind = ShoeKind::Sandals};
        options.placement.rotation = turnY(-48.f);
    }

    if (exhibit == CrossLegged)
    {
        options.shape = {.height = 1.78f, .build = 0.65f};
        outfit.shirt.colour = {0.2f, 0.42f, 0.12f};
        outfit.shirt.fit = 0.6f;
        outfit.shirt.front = ShirtPrint {comicCover(), {0.32f, 0.406f}, 0.05f, 0.f, PrintFinish::Decal};
        outfit.trousers = {.wash = 0.08f};
        outfit.wristThing = WristThing::Watch;
    }

    if (exhibit == LyingBack)
    {
        options.shape = {.height = 1.76f, .build = 0.05f};
        options.skin = Materials::skinTan;
        outfit.shirt.front = ShirtPrint {greenPanel(), {0.27f, 0.33f}, 0.07f};
        outfit.trousers = {.cloth = TrouserCloth::Tartan, .isShorts = true};
        outfit.shoes = {.kind = ShoeKind::Bare};
        options.placement.rotation = turnY(-38.f);
    }

    return options;
}

Pose poseFor(int exhibit, const BodySkeleton& skeleton, float seconds)
{
    auto breath = 0.6f * std::sin(1.6f * seconds + static_cast<float>(exhibit));

    if (exhibit == Standing)
    {
        auto pose = stand(skeleton, {.stance = 0.26f, .weightShift = 0.5f});
        leanTorso(pose, breath, 0.f, 4.f);
        aimAtPoint(skeleton, pose, {0.5f, 1.5f, 3.f});
        return pose;
    }

    if (exhibit == Seated)
    {
        auto pose = sit(skeleton, {.lean = 16.f + breath});

        for (auto side: {Side::Left, Side::Right})
        {
            auto sign = signOf(side);
            auto along = 0.04f * std::sin(1.3f * seconds + sign);
            reachWrist(skeleton,
                       pose,
                       side,
                       {.position = {sign * 0.17f + along, 0.83f, 0.4f},
                        .rotation = handTurn({-0.15f * sign, -0.12f, 1.f}, {0.f, -1.f, 0.f})});
        }

        aimAtPoint(skeleton, pose, {0.f, 0.75f, 0.65f});
        return pose;
    }

    if (exhibit == Kneeling)
    {
        auto pose = kneel(skeleton, {.sitBack = 0.12f, .lean = 8.f + breath});

        for (auto side: {Side::Left, Side::Right})
        {
            auto sign = signOf(side);
            reachWrist(skeleton,
                       pose,
                       side,
                       {.position = {sign * 0.12f, 1.f, 0.48f},
                        .rotation = handTurn({-0.2f * sign, 0.f, 1.f}, {0.f, -1.f, 0.f})});
        }

        aimAtPoint(skeleton, pose, {0.f, 0.95f, 0.7f});
        return pose;
    }

    if (exhibit == CrossLegged)
    {
        auto pose = sitCrossLegged(skeleton, {.lean = 14.f + breath});
        reachWrist(skeleton,
                   pose,
                   Side::Left,
                   {.position = {0.3f, 0.33f, 0.32f},
                    .rotation = handTurn({0.1f, -0.35f, 1.f}, {0.f, -1.f, -0.2f})});
        reachWrist(skeleton,
                   pose,
                   Side::Right,
                   {.position = {-0.36f, 1.1f, 0.24f},
                    .rotation = handTurn({0.1f, 1.f, 0.3f}, {0.f, -0.2f, 1.f})});
        return pose;
    }

    auto pose = lieBack(skeleton, {.recline = 52.f + 0.3f * breath});
    reachWrist(skeleton,
               pose,
               Side::Right,
               {.position = {-0.1f, 0.76f, 0.09f},
                .rotation = handTurn({1.f, 0.1f, 0.2f}, {0.f, -0.75f, -0.6f}),
                .elbowRaise = 18.f});
    return pose;
}

class BodyGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        builder.add("Ground", makeFloor(16.f, 12.f), grey);

        for (int i = 0; i < exhibitCount; ++i)
            bodies[static_cast<std::size_t>(i)] = addBody(builder, optionsFor(i));

        addSeats(builder);

        builder.spot({.name = "Key", .intensity = 105.f, .size = 0.35f},
                     {-2.8f, 3.6f, 4.2f},
                     {0.1f, 0.7f, 0.f},
                     40.f,
                     56.f);
        builder.spot({.name = "Rim", .intensity = 55.f, .size = 0.5f, .castsShadows = false},
                     {3.4f, 3.2f, -3.4f},
                     {0.f, 0.8f, 0.f},
                     45.f,
                     62.f);
        builder.setEnvironment({}, 0.4f);
    }

    void pose(double filmTime, StagePose& stage) const override
    {
        auto seconds = static_cast<float>(filmTime);

        for (int i = 0; i < exhibitCount; ++i)
        {
            const auto& body = bodies[static_cast<std::size_t>(i)];
            applyPose(stage, body, poseFor(i, body.skeleton, seconds));
        }
    }

private:
    static void addSeats(StageBuilder& builder)
    {
        auto leather = builder.material(Materials::leather(builder));
        auto stool = placeOf(Seated);
        builder.add("Stool",
                    Shapes::cushion({0.4f, 0.1f, 0.36f}, {.edge = 0.03f, .puff = 0.004f}),
                    leather,
                    at(stool + Vec3 {0.f, 0.405f, -0.03f}));
        builder.add("StoolLeg", makeCylinder(0.03f, 0.36f), leather, at(stool + Vec3 {0.f, 0.f, -0.03f}));

        auto sofa = builder.group("Sofa", at(placeOf(LyingBack), turnY(-38.f)));
        builder.add("SofaSeat",
                    Shapes::cushion({0.8f, 0.4f, 0.75f}, {.edge = 0.05f, .puff = 0.004f}),
                    leather,
                    at({0.f, 0.21f, -0.12f}),
                    sofa);
        builder.add("SofaBack",
                    Shapes::cushion({0.8f, 0.75f, 0.14f}, {.edge = 0.05f, .puff = 0.004f}),
                    leather,
                    at({0.f, 0.62f, -0.445f}, turnX(-46.f)),
                    sofa);
    }

    std::array<BodyParts, exhibitCount> bodies;
};

CameraPose wide(double)
{
    return {.eye = {0.f, 1.7f, 5.4f}, .target = {0.f, 0.78f, 0.f}, .fieldOfView = 34.f};
}

CameraPose seated(double)
{
    auto place = placeOf(Seated);
    return {.eye = place + Vec3 {1.15f, 1.35f, 1.75f},
            .target = place + Vec3 {0.f, 0.8f, 0.1f},
            .fieldOfView = 42.f};
}

CameraPose overhead(double)
{
    auto place = placeOf(Seated);
    return {.eye = place + Vec3 {0.f, 3.f, 0.2f},
            .target = place + Vec3 {0.f, 0.f, 0.2f},
            .fieldOfView = 40.f};
}

CameraPose armClose(double)
{
    auto place = placeOf(Seated);
    return {.eye = place + Vec3 {1.f, 1.3f, 0.75f},
            .target = place + Vec3 {0.2f, 0.98f, 0.14f},
            .fieldOfView = 34.f};
}
} // namespace

AVENGER_STAGE("characters/bodies", BodyGallery)

AVENGER_TAKE("characters/bodies-wide", "characters/bodies", wide, Look {})
AVENGER_TAKE("characters/bodies-seated", "characters/bodies", seated, Look {})
AVENGER_TAKE("characters/bodies-overhead", "characters/bodies", overhead, Look {})
AVENGER_TAKE("characters/bodies-arm-close", "characters/bodies", armClose, Look {})
} // namespace Avenger
