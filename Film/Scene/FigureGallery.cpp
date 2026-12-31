#include "Film/Characters/Figure.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Boxes.h"

#include <array>
#include <cmath>

// Whole people, each at something the film needs: standing with a head that
// nods, playing on a slab, kneeling with wrists that bend, cross-legged with a
// slab on the lap, lying back; and one person twice, in two outfits.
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
    LyingBack,
    FirstOutfit,
    SecondOutfit
};

constexpr auto exhibitCount = 7;
constexpr auto slabTop = 0.74f;
constexpr auto seatHeight = 0.47f;
constexpr auto sofaTurn = -38.f;

Vec3 placeOf(int exhibit)
{
    constexpr auto x =
        std::array {-2.45f, -1.25f, 0.f, 1.3f, 2.6f, -3.95f, -3.25f};
    return {x[static_cast<std::size_t>(exhibit)], 0.f, 0.f};
}

// Where the fingers of the seated one land, thumb to little finger.
Vec3 keyPoint(Side side, int finger)
{
    auto out = side == Side::Left ? 0.f : 1.f;
    auto step = 0.0235f * static_cast<float>(finger);
    auto x = side == Side::Left ? 0.14f + step : -0.14f - step;
    auto z = finger == 0 ? 0.405f : 0.445f - (finger == 4 ? 0.016f : 0.f);
    return placeOf(Seated) + Vec3 {x, slabTop, z + 0.01f * out};
}

Canvas ringPrint()
{
    auto canvas = Canvas {800, 800};
    canvas.clear(hex(0xe2dfd6, 0.f));

    for (int i = 0; i < 5; ++i)
        canvas.strokeEllipse(
            Box2 {60.f, 60.f, 680.f, 680.f}.inset(60.f * static_cast<float>(i)),
            i % 2 == 0 ? 26.f : 8.f,
            i % 2 == 0 ? hex(0xe2dfd6) : hex(0xc23a2c));

    return canvas;
}

FigureOptions optionsFor(int exhibit)
{
    auto options = FigureOptions {};
    options.placement = at(placeOf(exhibit));
    auto& outfit = options.outfits[0];

    if (exhibit == Standing)
    {
        options.shape = {.height = 1.72f, .build = 0.4f};
        options.head = castHead(CastMember::Vocalist);
        outfit.shirt.front = ShirtPrint {ringPrint(), {0.22f, 0.22f}, 0.1f};
        outfit.trousers = {.wash = 0.3f};
    }

    if (exhibit == Seated)
    {
        options.shape = {.height = 1.78f, .build = -0.55f};
        options.head = castHead(CastMember::Keys);
        outfit.shirt.colour = {0.02f, 0.055f, 0.33f};
        outfit.trousers = {.wash = 0.75f};
    }

    if (exhibit == Kneeling)
    {
        options.head = castHead(CastMember::Guitarist);
        outfit.shirt.colour = {0.115f, 0.085f, 0.065f};
        outfit.trousers = {.cloth = TrouserCloth::Camouflage, .isShorts = true};
        outfit.shoes = {.kind = ShoeKind::Sandals};
    }

    if (exhibit == CrossLegged)
    {
        options.shape = {.height = 1.8f, .build = 0.3f};
        options.head = castHead(CastMember::Jordan, HeadVariant::NoHeadphones);
        outfit.shirt.colour = {0.2f, 0.42f, 0.12f};
        outfit.trousers = {.wash = 0.08f};
    }

    if (exhibit == LyingBack)
    {
        options.shape = {.height = 1.76f};
        options.head = castHead(CastMember::Bassist, HeadVariant::Sunglasses);
        outfit.trousers = {.cloth = TrouserCloth::Tartan, .isShorts = true};
        outfit.shoes = {.kind = ShoeKind::Bare};
    }

    if (exhibit >= FirstOutfit)
    {
        options.head = castHead(CastMember::Drummer);
        auto roundNeck = accessoriesOf(options.head);
        roundNeck.headphoneWear = HeadphoneWear::RoundNeck;
        roundNeck.headphoneCable = HeadphoneCable::None;
        options.head.moreAccessories = {roundNeck,
                                        {.glasses = GlassesStyle::Wraparound}};
        outfit.shirt.front = ShirtPrint {ringPrint(), {0.24f, 0.24f}, 0.08f};
        auto other = Outfit {};
        other.shirt.colour = {0.5f, 0.48f, 0.42f};
        other.shirt.fit = 0.15f;
        other.trousers = {.isShorts = true, .wash = 0.6f};
        other.shoes = {.kind = ShoeKind::Bare};
        options.outfits.add(other);
    }

    return options;
}

FigurePose poseFor(int exhibit, const FigureParts& figure, float seconds)
{
    const auto& skeleton = figure.body.skeleton;
    auto place = placeOf(exhibit);

    if (exhibit == Standing)
    {
        // Straight at 0, bowed at 1, thrown back at 3.
        auto pose = standAt(figure, {.position = place, .options = {.weightShift = 0.4f}});
        auto nod = std::sin(0.5f * 3.14159f * seconds);
        auto most = nod > 0.f ? 0.75f : 1.f;
        pose.body[Joint::Neck] = turnX(18.f * nod * most);
        pose.body[Joint::Head] = turnX(24.f * nod * most);
        pose.face = singing(Expression::OpenVowel, 0.35f + 0.65f * std::max(-nod, 0.f));
        return pose;
    }

    if (exhibit == Seated)
    {
        auto pose = seatAt(figure,
                           {.seat = place + Vec3 {0.f, seatHeight, 0.f}, .lean = 14.f});
        lookAt(figure, pose, place + Vec3 {0.f, slabTop, 0.44f});

        for (auto side: {Side::Left, Side::Right})
        {
            auto inwards = side == Side::Left ? -0.12f : 0.12f;
            auto palm = Vec3 {0.f, -1.f, 0.f};
            pose.hand(side) = keyboardHand(figure.hand(side).skeleton);
            touchWith(figure,
                      pose,
                      side,
                      Finger::Middle,
                      keyPoint(side, 2),
                      palm,
                      {.fingers = Vec3 {inwards, 0.f, 1.f}});

            for (auto finger:
                 {Finger::Thumb, Finger::Index, Finger::Ring, Finger::Little})
                bendFingerTo(figure,
                             pose,
                             side,
                             finger,
                             keyPoint(side, static_cast<int>(finger)),
                             {0.f, 1.f, 0.f});
        }

        return pose;
    }

    if (exhibit == Kneeling)
    {
        auto pose = poseAt(place, 0.f, kneel(skeleton, {.sitBack = 0.12f, .lean = 6.f}));
        auto bend = 75.f * std::sin(0.5f * 3.14159f * seconds);

        for (auto side: {Side::Left, Side::Right})
        {
            auto sign = signOf(side);
            holdAt(figure,
                   pose,
                   side,
                   at(place + Vec3 {sign * 0.2f, 1.05f, 0.42f},
                      turnX(sign * bend) * handTurn({0.f, 0.f, 1.f}, {0.f, -1.f, 0.f})));
        }

        lookAt(figure, pose, place + Vec3 {-0.2f, 1.05f, 0.42f});
        return pose;
    }

    if (exhibit == CrossLegged)
    {
        auto pose = poseAt(place, 0.f, sitCrossLegged(skeleton, {.lean = 14.f}));
        auto slab = place + Vec3 {0.f, 0.262f, 0.3f};
        lookAt(figure, pose, slab);
        pose.right = pointingHand(1.f);
        touchWith(figure,
                  pose,
                  Side::Right,
                  Finger::Index,
                  slab + Vec3 {-0.04f, 0.005f, 0.f},
                  {0.15f, -1.f, 0.1f},
                  {.fingers = Vec3 {0.5f, 0.f, 1.f}});
        pose.left = tabletHand(figure.left.skeleton);
        holdAt(figure,
               pose,
               Side::Left,
               at(slab + Vec3 {0.1f, -0.005f, 0.f}, turnY(-90.f)),
               tabletInHand(figure.left.skeleton));
        return pose;
    }

    if (exhibit == LyingBack)
    {
        auto pose = poseAt(place, sofaTurn, lieBack(skeleton, {.recline = 52.f}));
        reachWrist(skeleton,
                   pose.body,
                   Side::Right,
                   {.position = {-0.1f, 0.77f, 0.1f},
                    .rotation = handTurn({1.f, 0.1f, 0.2f}, {0.f, -0.75f, -0.6f}),
                    .elbowRaise = 18.f});
        pose.right = flatHand();
        return pose;
    }

    auto isFirst = exhibit == FirstOutfit;
    auto pose = standAt(figure, {.position = place, .facing = 12.f, .options = {.weightShift = isFirst ? 0.5f : -0.5f}});
    pose.outfit = isFirst ? 0 : 1;
    pose.accessories = isFirst ? 0 : 1 + static_cast<int>(seconds) % 2;
    return pose;
}

class FigureGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        builder.add("Ground", makeFloor(18.f, 12.f), grey);

        for (int i = 0; i < exhibitCount; ++i)
            figures.add(addFigure(builder, optionsFor(i)));

        addFurniture(builder);

        builder.spot({.name = "Key", .intensity = 125.f, .size = 0.35f},
                     {-3.2f, 3.8f, 4.6f},
                     {-0.5f, 0.8f, 0.f},
                     44.f,
                     60.f);
        builder.spot({.name = "Rim", .intensity = 55.f, .size = 0.5f, .castsShadows = false},
                     {3.4f, 3.2f, -3.4f},
                     {-0.4f, 0.8f, 0.f},
                     50.f,
                     66.f);
        builder.setEnvironment({}, 0.4f);
    }

    void pose(double filmTime, StagePose& stage) const override
    {
        auto seconds = static_cast<float>(filmTime);

        for (int i = 0; i < exhibitCount; ++i)
            applyFigurePose(stage, figures[i], poseFor(i, figures[i], seconds));
    }

private:
    static void addFurniture(StageBuilder& builder)
    {
        auto leather = builder.material(Materials::leather(builder));
        auto dark = builder.material(Materials::softTouch(builder, {0.03f, 0.032f, 0.036f}));
        auto mark = builder.material("Mark", {0.6f, 0.08f, 0.04f}, 0.5f);

        auto stool = placeOf(Seated);
        builder.add("Stool",
                    Shapes::cushion({0.4f, 0.1f, 0.36f}, {.edge = 0.03f, .puff = 0.004f}),
                    leather,
                    at(stool + Vec3 {0.f, seatHeight - 0.055f, -0.03f}));
        builder.add("StoolLeg",
                    makeCylinder(0.03f, seatHeight - 0.1f),
                    leather,
                    at(stool + Vec3 {0.f, 0.f, -0.03f}));
        builder.add("KeySlab",
                    Shapes::roundedBox({0.8f, 0.03f, 0.2f}, 0.004f),
                    dark,
                    at(stool + Vec3 {0.f, slabTop - 0.015f, 0.47f}));

        for (auto side: {Side::Left, Side::Right})
            for (int finger = 0; finger < 5; ++finger)
                builder.add("Mark",
                            makeCylinder(0.009f, 0.0004f),
                            mark,
                            at(keyPoint(side, finger)));

        builder.add("LapSlab",
                    Shapes::roundedBox({0.25f, 0.01f, 0.18f}, 0.004f),
                    dark,
                    at(placeOf(CrossLegged) + Vec3 {0.f, 0.262f, 0.3f}));

        auto sofa = builder.group("Sofa", at(placeOf(LyingBack), turnY(sofaTurn)));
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

    Vector<FigureParts> figures;
};

CameraPose nearExhibit(int exhibit, const Vec3& eye, const Vec3& target, float angle)
{
    auto place = placeOf(exhibit);
    return {.eye = place + eye, .target = place + target, .fieldOfView = angle};
}

CameraPose wide(double)
{
    return {.eye = {-0.65f, 1.6f, 7.2f},
            .target = {-0.65f, 0.86f, 0.f},
            .fieldOfView = 34.f};
}

CameraPose neck(double)
{
    return nearExhibit(Standing, {0.12f, 1.38f, 0.75f}, {0.f, 1.5f, 0.f}, 28.f);
}

CameraPose wrist(double)
{
    return nearExhibit(Kneeling, {-0.5f, 1.22f, 0.72f}, {-0.2f, 1.05f, 0.42f}, 30.f);
}

CameraPose handsOnKeys(double)
{
    return nearExhibit(Seated, {0.1f, 1.02f, 0.95f}, {0.02f, 0.76f, 0.4f}, 32.f);
}

CameraPose overhead(double)
{
    return nearExhibit(Seated, {0.f, 2.7f, 0.25f}, {0.f, 0.f, 0.25f}, 34.f);
}

Look close()
{
    auto look = Look {};
    look.focus.aperture = 11.f;
    return look;
}
} // namespace

AVENGER_STAGE("characters/figure", FigureGallery)

AVENGER_TAKE("characters/figure-wide", "characters/figure", wide, Look {})
AVENGER_TAKE("characters/figure-neck", "characters/figure", neck, close())
AVENGER_TAKE("characters/figure-wrist", "characters/figure", wrist, close())
AVENGER_TAKE("characters/figure-hands-on-keys", "characters/figure", handsOnKeys, close())
AVENGER_TAKE("characters/figure-overhead", "characters/figure", overhead, Look {})
} // namespace Avenger
