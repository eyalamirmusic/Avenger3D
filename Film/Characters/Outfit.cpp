#include "Film/Characters/Outfit.h"

#include "Film/Characters/Lighten.h"
#include "Film/Characters/ShoulderCloth.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
using namespace Shapes;

// Heights of the torso's joints for 1.75 m, as makeSkeleton() has them.
constexpr auto hipY = 0.93f;
constexpr auto spineLowY = 1.03f;
constexpr auto spineMidY = 1.14f;
constexpr auto chestY = 1.26f;

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float wave(float degrees)
{
    return std::sin(degrees * std::numbers::pi_v<float> / 180.f);
}

// 1 inside a patch on a stack, falling to 0 over its edge: pockets.
float patch(float angle,
            float y,
            float middle,
            float halfAngle,
            float low,
            float high,
            float edge,
            float edgeAngle)
{
    auto off = std::abs(std::remainder(angle - middle, 360.f));
    return smoothStep(halfAngle + edgeAngle, halfAngle, off)
           * smoothStep(low - edge, low, y) * smoothStep(high + edge, high, y);
}

class Tailor
{
public:
    Tailor(StageBuilder& builderToUse,
           const BodySkeleton& skeletonToUse,
           const Outfit& outfitToUse,
           const OutfitNodes& nodesToUse)
        : builder(builderToUse)
        , skeleton(skeletonToUse)
        , outfit(outfitToUse)
        , nodes(nodesToUse)
        , s(skeletonToUse.scale)
        , build(std::clamp(skeletonToUse.shape.build, -1.f, 1.f))
    {
    }

    OutfitParts dress(OutfitParts parts)
    {
        // All that a step adds.
        auto put = [&](Vector<NodeHandle>& into, void (Tailor::*add)())
        {
            if (!into.empty())
                return;

            auto first = builder.getModel().nodes.size();
            (this->*add)();

            for (int i = first; i < builder.getModel().nodes.size(); ++i)
                into.add(NodeHandle {i});
        };

        put(parts.shirt, &Tailor::addShirt);
        put(parts.trousers, &Tailor::addTrousers);
        put(parts.shoes, &Tailor::addShoes);
        put(parts.wristThing, &Tailor::addWristThing);
        return parts;
    }

    Stack shirtStack() const { return torso(); }

private:
    // Of the triangles that make the folds smooth, these are enough to draw them.
    static constexpr auto clothShare = 0.4f;

    NodeHandle node(Joint joint) const { return nodes.joints[indexOf(joint)]; }

    NodeHandle node(Side side, Joint leftJoint) const
    {
        return node(on(side, leftJoint));
    }

    // Built for the left, mirrored for the right.
    void addPair(const std::string& name,
                 const Primitive& fine,
                 MaterialHandle material,
                 Joint leftJoint)
    {
        auto mesh = lightened(fine, clothShare);
        builder.add("Left" + name, mesh, material, {}, node(leftJoint));
        builder.add("Right" + name,
                    Shapes::mirrored(mesh, Axis::X),
                    material,
                    {},
                    node(Side::Right, leftJoint));
    }

    Stack torso() const
    {
        const auto& shirt = outfit.shirt;
        auto loose = 0.016f * (shirt.fit - 0.45f);
        auto belly = 0.055f * std::max(build, 0.f);
        auto wide = 1.f + 0.11f * build;
        auto hips = 0.5f + 0.5f * skeleton.shape.hipWidth;
        auto shoulders = 0.4f + 0.6f * skeleton.shape.shoulderWidth;

        auto section = [&](float y,
                           float halfWidth,
                           float halfDepth,
                           float z,
                           float power = 2.35f,
                           float room = 1.f)
        {
            auto swell = belly * std::exp(-std::pow((y - 1.06f) / 0.13f, 2.f));
            auto chest = smoothStep(1.1f, 1.3f, y);

            // A tight shirt still has to cover where the shoulders go in.
            if (loose < 0.f)
                room *= smoothStep(1.4f, 1.26f, y);

            return Section {.y = y,
                            .halfWidth = halfWidth * wide * std::lerp(hips, shoulders, chest)
                                         + loose * room + 0.3f * swell,
                            .halfDepth = halfDepth * wide + loose * room + 0.5f * swell,
                            .z = z + 0.5f * swell,
                            .power = power};
        };

        auto stack = Stack {};
        stack.sections = {section(0.8f, 0.191f, 0.139f, 0.f, 2.5f, 1.6f),
                          section(0.88f, 0.188f, 0.137f, 0.f, 2.5f, 1.4f),
                          section(0.95f, 0.183f, 0.131f, 0.f, 2.45f, 1.2f),
                          section(spineLowY, 0.17f, 0.12f, 0.f),
                          section(spineMidY, 0.163f, 0.113f, 0.002f),
                          section(1.2f, 0.166f, 0.114f, 0.003f),
                          section(chestY, 0.171f, 0.118f, 0.003f),
                          section(1.32f, 0.178f, 0.121f, 0.001f),
                          section(1.365f, 0.177f, 0.117f, -0.004f),
                          section(1.4f, 0.162f, 0.103f, -0.009f, 2.3f, 0.5f),
                          section(1.425f, 0.138f, 0.089f, -0.013f, 2.1f, 0.f),
                          section(1.445f, 0.095f, 0.077f, -0.013f, 2.f, 0.f),
                          section(1.458f, 0.076f, 0.071f, -0.012f, 2.f, 0.f),
                          section(1.468f, 0.07f, 0.068f, -0.011f, 2.f, 0.f)};

        auto crease = 1.05f + 0.9f * shirt.fit;
        auto fold = [&](float angle, float y, float endAngle, float endY, float width, float height)
        { stack.folds.add({angle, y, endAngle, endY, width, height * crease}); };

        // From the armpits across the chest and back.
        fold(68.f, 1.34f, 24.f, 1.235f, 0.013f, 0.0055f);
        fold(-70.f, 1.35f, -30.f, 1.22f, 0.014f, 0.0055f);
        fold(80.f, 1.3f, 52.f, 1.18f, 0.012f, 0.0055f);
        fold(-78.f, 1.29f, -48.f, 1.16f, 0.011f, 0.006f);
        fold(112.f, 1.34f, 150.f, 1.24f, 0.014f, 0.006f);
        fold(-114.f, 1.35f, -155.f, 1.22f, 0.014f, 0.006f);
        fold(100.f, 1.27f, 135.f, 1.15f, 0.013f, 0.005f);
        fold(-102.f, 1.25f, -140.f, 1.13f, 0.012f, 0.005f);

        // Hanging from the shoulders beside the collar.
        fold(58.f, 1.415f, 40.f, 1.3f, 0.012f, 0.004f);
        fold(-54.f, 1.41f, -44.f, 1.28f, 0.013f, 0.004f);

        // Where it sags onto the hips.
        fold(105.f, 1.1f, 38.f, 1.045f, 0.013f, 0.0065f);
        fold(-108.f, 1.085f, -44.f, 1.03f, 0.012f, 0.0065f);
        fold(95.f, 1.055f, 50.f, 0.99f, 0.011f, 0.006f);
        fold(-98.f, 1.02f, -55.f, 0.96f, 0.013f, 0.004f);
        fold(-20.f, 1.075f, 45.f, 1.09f, 0.013f, 0.0035f);
        fold(125.f, 1.08f, 190.f, 1.04f, 0.013f, 0.0065f);
        fold(-120.f, 1.11f, -185.f, 1.075f, 0.014f, 0.006f);
        fold(140.f, 1.02f, 200.f, 0.985f, 0.012f, 0.005f);

        auto bottom = hemY();
        stack.relief = [bottom, crease, edge = collarEdge(shirt)](float angle, float y)
        {
            auto low = smoothStep(bottom + 0.14f, bottom, y);
            auto body = smoothStep(1.44f, 1.36f, y);
            auto shape = 0.0035f * wave(4.f * angle + 40.f) * low
                         + 0.0025f * wave(7.f * angle + 110.f) * low;
            auto uneven = 0.0016f * wave(3.f * angle + 900.f * y)
                          * wave(1300.f * y - 2.f * angle + 60.f);

            // Shoulder blades, and the hollow between them and of the chest.
            auto behind = std::abs(std::remainder(angle - 180.f, 360.f));
            auto back = std::exp(-std::pow((y - 1.33f) / 0.055f, 2.f))
                        * (0.006f * std::exp(-std::pow((behind - 36.f) / 17.f, 2.f))
                           - 0.003f * std::exp(-std::pow(behind / 14.f, 2.f)));
            auto stitched = 0.0009f * smoothStep(bottom + 0.0205f, bottom + 0.018f, y);

            // The collar's band.
            auto ribbed = 0.002f * smoothStep(edge - 0.0175f, edge - 0.014f, y);
            return 0.7f * crease * (shape + uneven * body) + back * body + stitched
                   + ribbed;
        };

        stack.foldShare = [this](float angle, float y)
        {
            auto under = [&](const std::optional<ShirtPrint>& print, float middle)
            {
                if (!print)
                    return 0.f;

                auto top = printTop(*print);
                auto low = top - print->size.y / skeleton.torsoScale;
                auto side = degreesOf(0.5f * print->size.x);
                return patch(angle,
                             y,
                             middle + degreesOf(print->shift),
                             side,
                             low,
                             top,
                             0.02f,
                             9.f);
            };
            return 1.f
                   - 0.78f * std::max(under(shirtOf().front, 0.f), under(shirtOf().back, 180.f));
        };

        // The collar hangs lower in front.
        stack.deform = [](const Vec3& point)
        {
            auto up = smoothStep(1.39f, 1.46f, point.y);
            auto front = std::clamp((point.z + 0.013f) / 0.07f, -1.f, 1.f);
            return Vec3 {point.x,
                         point.y - up * (0.024f * front + 0.003f),
                         point.z + 0.004f * up * front};
        };

        stack.scale = {s, skeleton.torsoScale, s};
        return stack;
    }

    float hemY() const { return hipY - outfit.shirt.length; }

    const Shirt& shirtOf() const { return outfit.shirt; }

    // A print's upper edge, below the collar.
    float printTop(const ShirtPrint& print) const
    {
        return 1.445f - print.drop / skeleton.torsoScale;
    }

    // Metres around the chest, near its front or back.
    float degreesOf(float metres) const
    {
        return 180.f * metres / (std::numbers::pi_v<float> * 0.145f * s);
    }

    void addShirt()
    {
        const auto& shirt = outfit.shirt;
        cotton = builder.material(Materials::cottonJersey(builder, shirt.colour));

        auto stack = torso();
        auto prints = Vector<const ShirtPrint*> {};
        auto inks = Vector<MaterialHandle> {};

        for (const auto* print: {&shirt.front, &shirt.back})
            if (*print)
            {
                auto name = std::string {print == &shirt.front ? "Front" : "Back"}
                            + "Print"
                            + std::to_string(builder.getModel().nodes.size());
                prints.add(&**print);
                inks.add((*print)->finish == PrintFinish::Decal
                             ? decalMaterial(builder, name, (*print)->picture, 0.85f)
                             : builder.material(Materials::clothPrint(
                                 builder, name, toImage((*print)->picture, name))));
            }

        auto part = [&](const std::string& name,
                        NodeHandle parent,
                        float originY,
                        const StackRange& range)
        {
            stack.origin = {0.f, originY, 0.f};
            builder.add(
                name, lightened(cutFrom(stack, range), clothShare), cotton, {}, parent);

            for (int i = 0; i < prints.size(); ++i)
            {
                const auto& print = *prints[i];
                auto isBack = shirt.back && prints[i] == &*shirt.back;
                auto around = degreesOf(print.shift);
                auto picture =
                    pictureOn(stack,
                              range,
                              {.angle = (isBack ? 180.f : 0.f) + around,
                               .top = printTop(print),
                               .size = print.size});

                if (picture.indices.empty())
                    continue;

                if (print.finish == PrintFinish::Decal)
                    for (auto& vertex: picture.vertices)
                        vertex.uv0 = {vertex.uv1.x, 1.f - vertex.uv1.y};

                builder.add(name + (isBack ? "BackPrint" : "FrontPrint"),
                            lightened(withTangents(std::move(picture)), clothShare),
                            inks[i],
                            {},
                            parent);
            }
        };

        constexpr auto columns = 120;
        part("ShirtHem",
             nodes.hem,
             spineLowY,
             {.from = hemY(),
              .to = spineLowY,
              .start = StackEnd::Hem,
              .columns = columns,
              .rowHeight = 0.0065f});
        part("ShirtBelly",
             node(Joint::SpineLow),
             spineLowY,
             {.from = spineLowY, .to = spineMidY, .columns = columns, .rowHeight = 0.0075f});
        part("ShirtWaist",
             node(Joint::SpineMid),
             spineMidY,
             {.from = spineMidY, .to = chestY, .columns = columns, .rowHeight = 0.0075f});
        part("ShirtChest",
             node(Joint::Chest),
             chestY,
             {.from = chestY,
              .to = collarEdge(shirt),
              .end = StackEnd::Hem,
              .thickness = 0.0035f,
              .hollow = 0.05f,
              .columns = columns,
              .rowHeight = 0.0065f,
              .hole = ShoulderCloth::isOpening});

        // The stack's origin is the chest's still.
        auto arm = sleeve();
        addPair("Sleeve",
                cutFrom(arm,
                        {.from = sleeveEnd(),
                         .to = ShoulderCloth::sleeveTop,
                         .start = StackEnd::Hem,
                         .end = StackEnd::Open,
                         .hollow = 0.06f,
                         .columns = 80,
                         .rowHeight = 0.0065f}),
                cotton,
                Joint::LeftUpperArm);

        for (auto side: {Side::Left, Side::Right})
            addShoulderCloth(builder,
                             {.torso = stack, .sleeve = arm, .skeleton = skeleton},
                             side,
                             nodes.joints,
                             cotton);
    }

    // Less than the sleeve's: the cloth lies on the joint and hangs from there.
    float shoulderRadius() const
    {
        return 0.044f * (1.f + 0.13f * build) + 0.008f * (outfit.shirt.fit - 0.45f);
    }

    float sleeveEnd() const
    {
        return -std::clamp(outfit.shirt.sleeve, 0.3f, 0.95f) * skeleton.upperArm / s;
    }

    Stack sleeve() const
    {
        auto g = 1.f + 0.13f * build;
        auto loose = 0.02f * (outfit.shirt.fit - 0.45f);
        auto end = sleeveEnd();
        auto ballRadius = shoulderRadius();

        auto stack = Stack {};
        stack.sections = {{.y = end,
                           .halfWidth = 0.053f * g + loose,
                           .halfDepth = 0.063f * g + loose,
                           .x = 0.001f},
                          {.y = 0.6f * end,
                           .halfWidth = 0.051f * g + loose,
                           .halfDepth = 0.058f * g + loose,
                           .x = -0.002f},
                          {.y = 0.f, .halfWidth = ballRadius, .halfDepth = ballRadius}};

        // The first two hang from the shoulder, on the outside.
        stack.folds = {{62.f, -0.02f, 48.f, end, 0.013f, 0.0045f},
                       {118.f, -0.03f, 135.f, end, 0.013f, 0.0045f},
                       {-70.f, -0.045f, 10.f, -0.09f, 0.011f, 0.0075f},
                       {-110.f, -0.05f, -185.f, -0.1f, 0.011f, 0.0075f},
                       {-60.f, -0.085f, 30.f, -0.135f, 0.01f, 0.007f},
                       {-120.f, -0.085f, -200.f, -0.14f, 0.01f, 0.007f},
                       {60.f, -0.075f, 120.f, -0.115f, 0.012f, 0.005f}};
        stack.relief = [end](float angle, float y)
        {
            auto low = smoothStep(end + 0.08f, end, y);
            return (0.0025f * wave(3.f * angle + 30.f) + 0.0015f * wave(5.f * angle)) * low
                   + 0.0009f * smoothStep(end + 0.0205f, end + 0.018f, y);
        };
        stack.scale = {s, s, s};
        return stack;
    }

    MaterialHandle trouserMaterial()
    {
        const auto& trousers = outfit.trousers;

        switch (trousers.cloth)
        {
            case TrouserCloth::Denim:
                return builder.material(Materials::denim(builder, trousers.wash));
            case TrouserCloth::Camouflage:
                return builder.material(Materials::camouflage(builder));
            case TrouserCloth::Tartan:
                return builder.material(tartan());
            case TrouserCloth::Plain:
                break;
        }

        return builder.material(Materials::wovenFabric(
            builder,
            {.colour = trousers.colour, .threadPitch = 0.0005f, .unevenness = 0.2f}));
    }

    EACPModels::Material tartan()
    {
        constexpr auto tile = 0.13f;
        auto canvas = Canvas {512, 512};
        canvas.clear(hex(0x8f9296));

        for (auto isUpright: {false, true})
        {
            auto band = [&](float start, float width, const Rgba& colour)
            {
                canvas.fillRect(isUpright ? Box2 {start, 0.f, width, 512.f}
                                          : Box2 {0.f, start, 512.f, width},
                                colour);
            };

            band(40.f, 150.f, hex(0x34373c, 0.5f));
            band(105.f, 20.f, hex(0x15171a, 0.6f));
            band(250.f, 30.f, hex(0x34373c, 0.5f));
            band(330.f, 10.f, hex(0xe6e6e2, 0.7f));
            band(380.f, 60.f, hex(0x4c5158, 0.5f));
            band(470.f, 6.f, hex(0x8a2f33, 0.7f));
        }

        // Its threads come from the plain cloth, the pattern goes over them.
        auto material = Materials::wovenFabric(
            builder,
            {.colour = {0.6f, 0.6f, 0.6f}, .threadPitch = 0.0005f, .unevenness = 0.2f});
        const auto& tone = outfit.trousers.colour;
        auto isTinted = tone.x > 0.1f;
        material.baseColourFactor =
            isTinted ? Vec4 {tone.x, tone.y, tone.z, 1.f} : Vec4 {1.f, 1.f, 1.f, 1.f};
        material.baseColourTexture = builder.texture(toImage(canvas, "Tartan"), true);
        material.baseColourTexture.transform.scale = {1.f / tile, 1.f / tile};
        return material;
    }

    Stack leg() const
    {
        const auto& trousers = outfit.trousers;
        auto g = skeleton.girth / s;
        auto loose = 0.03f * (trousers.fit - 0.4f);
        auto knee = -skeleton.thigh / s;
        auto ankle = knee - skeleton.shin / s;
        auto wide = trousers.isShorts ? 0.018f : 0.f;

        auto stack = Stack {};
        auto section = [&](float y, float halfWidth, float halfDepth, float z, float room)
        {
            stack.sections.add({.y = y,
                                .halfWidth = halfWidth * g + loose * room,
                                .halfDepth = halfDepth * g + loose * room,
                                .z = z});
        };

        section(ankle, 0.056f, 0.062f, -0.004f, 1.f);
        section(ankle + 0.1f, 0.055f, 0.06f, -0.006f, 1.f);
        section(ankle + 0.25f, 0.06f, 0.065f, -0.01f, 1.f);
        section(knee, 0.064f + wide, 0.064f + wide, 0.f, 0.8f);
        section(0.6f * knee, 0.074f + 0.7f * wide, 0.078f + 0.7f * wide, 0.002f, 0.6f);
        section(0.25f * knee, 0.086f + 0.3f * wide, 0.092f + 0.3f * wide, 0.f, 0.3f);
        section(0.f, 0.091f, 0.095f, 0.f, 0.f);

        auto fold = [&](float angle, float y, float endAngle, float endY, float width, float height)
        { stack.folds.add({angle, y, endAngle, endY, width, height}); };

        // From the crotch, at the inside.
        fold(-80.f, -0.11f, -20.f, -0.085f, 0.012f, 0.004f);
        fold(-85.f, -0.15f, -10.f, -0.14f, 0.013f, 0.0055f);
        fold(-95.f, -0.1f, -165.f, -0.075f, 0.012f, 0.0055f);
        fold(-95.f, -0.14f, -175.f, -0.12f, 0.012f, 0.005f);

        if (!trousers.isShorts)
        {
            // Behind the knee and around it, then piling up on the shoe.
            fold(120.f, knee + 0.05f, 235.f, knee + 0.03f, 0.01f, 0.006f);
            fold(110.f, knee + 0.01f, 225.f, knee + 0.02f, 0.01f, 0.0065f);
            fold(130.f, knee - 0.035f, 250.f, knee - 0.02f, 0.01f, 0.006f);
            fold(60.f, knee + 0.07f, 130.f, knee + 0.05f, 0.012f, 0.004f);
            fold(-60.f, knee - 0.05f, -130.f, knee - 0.035f, 0.012f, 0.004f);
            fold(-50.f, knee + 0.06f, 30.f, knee + 0.075f, 0.014f, 0.0035f);
            fold(-100.f, ankle + 0.085f, 60.f, ankle + 0.07f, 0.011f, 0.006f);
            fold(40.f, ankle + 0.125f, 200.f, ankle + 0.105f, 0.012f, 0.006f);
            fold(-30.f, ankle + 0.05f, 110.f, ankle + 0.04f, 0.01f, 0.006f);
            fold(-170.f, ankle + 0.06f, -40.f, ankle + 0.115f, 0.012f, 0.005f);
            fold(-60.f, ankle + 0.165f, 50.f, ankle + 0.15f, 0.014f, 0.004f);
        }

        auto hasPockets = trousers.hasCargoPockets;
        auto isShorts = trousers.isShorts;
        stack.relief = [=](float angle, float y)
        {
            auto away = smoothStep(0.f, -0.06f, y);
            auto uneven = 0.002f * wave(2.f * angle + 1100.f * y)
                          * wave(900.f * y - 3.f * angle) * away;

            // Seams along both sides.
            auto side = std::abs(std::remainder(angle - 90.f, 180.f));
            auto seam = 0.0016f * smoothStep(5.f, 2.5f, side) * away;
            auto relief = uneven + seam;

            if (isShorts)
                relief += 0.004f * wave(3.f * angle + 70.f) * smoothStep(0.5f * knee, knee, y)
                          + 0.001f * smoothStep(knee + 0.043f, knee + 0.04f, y);

            if (hasPockets)
            {
                auto top = 0.42f * knee;
                auto low = 0.8f * knee;
                relief += 0.009f * patch(angle, y, 88.f, 47.f, low, top, 0.006f, 5.f)
                          + 0.005f
                                * patch(angle, y, 88.f, 50.f, top - 0.05f, top + 0.006f, 0.004f, 4.f);
            }

            return relief;
        };
        stack.scale = {s, s, s};
        return stack;
    }

    void addTrousers()
    {
        const auto& trousers = outfit.trousers;
        auto cloth = trouserMaterial();
        auto g = 1.f + 0.11f * build;
        auto hips = 0.4f + 0.6f * skeleton.shape.hipWidth;

        auto seat = Stack {};
        seat.sections = {
            {.y = 0.89f, .halfWidth = 0.165f * g * hips, .halfDepth = 0.113f * g, .z = -0.008f, .power = 2.4f},
            {.y = 0.94f, .halfWidth = 0.173f * g * hips, .halfDepth = 0.119f * g, .z = -0.006f, .power = 2.4f},
            {.y = 1.f, .halfWidth = 0.162f * g * hips, .halfDepth = 0.111f * g, .z = -0.002f, .power = 2.3f},
            {.y = 1.03f, .halfWidth = 0.153f * g * hips, .halfDepth = 0.103f * g, .power = 2.3f}};
        seat.origin = {0.f, hipY, 0.f};
        seat.scale = {s, s, s};
        seat.relief = [](float angle, float y)
        {
            // Back pockets, and the line between the buttocks.
            auto off = std::abs(std::remainder(angle - 180.f, 360.f));
            auto pocket = 0.003f * patch(off, y, 38.f, 20.f, 0.885f, 0.99f, 0.003f, 3.f);
            auto parting = -0.012f * smoothStep(12.f, 0.f, off) * smoothStep(1.f, 0.92f, y);
            return pocket + parting;
        };
        builder.add("TrouserSeat",
                    lightened(cutFrom(seat,
                                      {.from = 0.89f,
                                       .to = 1.03f,
                                       .domeHeight = 0.72f,
                                       .columns = 112}),
                              clothShare),
                    cloth,
                    {},
                    node(Joint::Pelvis));

        auto stack = leg();
        auto knee = -skeleton.thigh / s;
        auto isShorts = trousers.isShorts;
        addPair("Thigh",
                cutFrom(stack,
                        {.from = isShorts ? knee - 0.005f : knee,
                         .to = 0.f,
                         .start = isShorts ? StackEnd::Hem : StackEnd::Dome,
                         .thickness = 0.004f,
                         .hollow = 0.09f,
                         .columns = 88,
                         .rowHeight = 0.009f}),
                cloth,
                Joint::LeftThigh);

        if (isShorts)
            return;

        stack.origin = {0.f, knee, 0.f};
        addPair("TrouserShin",
                cutFrom(stack,
                        {.from = knee - skeleton.shin / s + 0.012f,
                         .to = knee,
                         .start = StackEnd::Hem,
                         .thickness = 0.004f,
                         .hollow = 0.04f,
                         .columns = 80,
                         .rowHeight = 0.0075f}),
                cloth,
                Joint::LeftShin);
    }

    // Along the foot from the ankle, which is the origin; the floor is at
    // y = -0.085. The stack's y is the foot's z, and its z the foot's -y.
    static Section footSection(float z, float halfWidth, float top, float bottom, float power = 2.3f)
    {
        return {.y = z,
                .halfWidth = halfWidth,
                .halfDepth = 0.5f * (top - bottom),
                .z = -0.5f * (top + bottom),
                .power = power};
    }

    Primitive footPart(const Stack& stack, StackRange range, bool isToes) const
    {
        auto part = stack;
        auto toeJoint = skeleton.bindOf(Joint::LeftToes).translation / s;
        part.origin = isToes ? Vec3 {0.f, toeJoint.z, -toeJoint.y} : Vec3 {};
        part.scale = {s, s, s};
        return transformed(cutFrom(part, range), at({}, turnX(90.f)));
    }

    void addFootPair(const std::string& name,
                     const Stack& stack,
                     MaterialHandle material,
                     float domeHeight)
    {
        const auto& sections = stack.sections;
        auto heel = sections[0].y;
        auto tip = sections[sections.size() - 1].y;
        auto range = StackRange {.from = heel,
                                 .to = 0.135f,
                                 .domeHeight = domeHeight,
                                 .columns = 44,
                                 .rowHeight = 0.008f};
        addPair(name, footPart(stack, range, false), material, Joint::LeftFoot);
        range.from = 0.135f;
        range.to = tip;
        addPair(name + "Toes", footPart(stack, range, true), material, Joint::LeftToes);
    }

    void addSole(float width, float top, float bottom, MaterialHandle material)
    {
        auto sole = Stack {};
        sole.sections = {footSection(-0.045f, 0.031f * width, top, bottom, 4.f),
                         footSection(-0.02f, 0.038f * width, top, bottom, 4.f),
                         footSection(0.05f, 0.037f * width, top, bottom, 4.f),
                         footSection(0.12f, 0.049f * width, top, bottom, 4.f),
                         footSection(0.155f, 0.048f * width, top, bottom, 4.f),
                         footSection(0.18f, 0.039f * width, top, bottom, 4.f)};

        // A big toe on the inside.
        sole.deform = [](const Vec3& point)
        {
            auto ahead = smoothStep(0.08f, 0.2f, point.y);
            return Vec3 {point.x - 0.012f * ahead, point.y, point.z};
        };

        // The ends bulge as much as the toes, not only as the sole is thick.
        addFootPair("Sole", sole, material, 0.024f / (0.5f * (top - bottom)));
    }

    void addShoes()
    {
        const auto& shoes = outfit.shoes;

        if (outfit.trousers.isShorts && shoes.kind != ShoeKind::Bare && shoes.socks
            && shoes.kind != ShoeKind::Sandals)
            addSocks();

        if (shoes.kind == ShoeKind::Trainers)
            addTrainers();

        if (shoes.kind == ShoeKind::Sandals)
            addSandals();
    }

    void addSocks()
    {
        auto g = skeleton.girth / s;
        auto end = -skeleton.shin / s;
        auto stack = Stack {};
        stack.sections = {{.y = end, .halfWidth = 0.036f * g, .halfDepth = 0.042f * g},
                          {.y = end + 0.06f, .halfWidth = 0.0355f * g, .halfDepth = 0.04f * g, .z = -0.003f},
                          {.y = end + 0.13f, .halfWidth = 0.043f * g, .halfDepth = 0.047f * g, .z = -0.008f}};
        stack.folds = {{-60.f, end + 0.05f, 80.f, end + 0.045f, 0.007f, 0.003f},
                       {60.f, end + 0.075f, 220.f, end + 0.065f, 0.007f, 0.003f}};
        stack.scale = {s, s, s};

        auto sock = [&](const std::string& name, float from, float to, const Vec3& colour)
        {
            addPair(name,
                    cutFrom(stack,
                            {.from = from,
                             .to = to,
                             .start = StackEnd::Open,
                             .end = StackEnd::Hem,
                             .thickness = 0.002f,
                             .hollow = 0.01f,
                             .columns = 48,
                             .rowHeight = 0.005f}),
                    builder.material(Materials::cottonJersey(builder, colour)),
                    Joint::LeftShin);
        };

        auto colour = *outfit.shoes.socks;

        if (!outfit.shoes.hasBands)
        {
            sock("Sock", end, end + 0.12f, colour);
            return;
        }

        sock("Sock", end, end + 0.075f, colour);
        sock("SockBlue", end + 0.075f, end + 0.087f, {0.03f, 0.07f, 0.3f});
        sock("SockMiddle", end + 0.087f, end + 0.099f, colour);
        sock("SockRed", end + 0.099f, end + 0.111f, {0.35f, 0.02f, 0.025f});
        sock("SockTop", end + 0.111f, end + 0.122f, colour);
    }

    void addTrainers()
    {
        const auto& shoes = outfit.shoes;
        auto cloth = builder.material(Materials::wovenFabric(
            builder, {.colour = shoes.colour, .threadPitch = 0.0012f}));
        auto rubber = builder.material(Materials::rubber(builder, shoes.soleColour));
        auto trim = builder.material(Materials::softTouch(builder, shoes.colour * 0.45f));
        auto lace = builder.material(Materials::cottonJersey(
            builder, shoes.colour * 1.6f + Vec3 {0.12f, 0.12f, 0.12f}));

        auto upper = Stack {};
        upper.sections = {footSection(-0.04f, 0.029f, -0.005f, -0.08f),
                          footSection(-0.015f, 0.038f, 0.022f, -0.08f),
                          footSection(0.03f, 0.04f, 0.02f, -0.08f),
                          footSection(0.075f, 0.043f, -0.008f, -0.08f),
                          footSection(0.12f, 0.048f, -0.026f, -0.08f),
                          footSection(0.155f, 0.046f, -0.034f, -0.08f),
                          footSection(0.18f, 0.035f, -0.041f, -0.08f)};
        upper.relief = [](float angle, float z)
        {
            // The toe cap and the piece around the heel are sewn on top.
            return 0.0018f * smoothStep(0.158f, 0.161f, z)
                   + 0.0016f * smoothStep(0.012f, 0.008f, z)
                   + 0.0018f * smoothStep(33.f, 38.f, std::abs(std::remainder(angle - 180.f, 360.f)))
                         * smoothStep(0.03f, 0.036f, z) * smoothStep(0.115f, 0.109f, z);
        };
        upper.deform = [](const Vec3& point)
        {
            auto ahead = smoothStep(0.08f, 0.2f, point.y);
            return Vec3 {point.x - 0.012f * ahead, point.y, std::min(point.z, 0.068f)};
        };
        addFootPair("Shoe", upper, cloth, 0.62f);
        addSole(1.05f, -0.062f, -0.085f, rubber);

        auto collar = Stack {};
        collar.sections = {{.y = -0.03f, .halfWidth = 0.039f, .halfDepth = 0.05f, .z = 0.004f},
                           {.y = 0.f, .halfWidth = 0.041f, .halfDepth = 0.05f, .z = 0.001f},
                           {.y = 0.03f, .halfWidth = 0.042f, .halfDepth = 0.049f, .z = -0.002f}};
        collar.scale = {s, s, s};
        addPair("ShoeCollar",
                cutFrom(collar,
                        {.from = -0.03f,
                         .to = 0.02f,
                         .start = StackEnd::Open,
                         .end = StackEnd::Hem,
                         .thickness = 0.009f,
                         .hollow = 0.03f,
                         .columns = 56,
                         .rowHeight = 0.005f}),
                trim,
                Joint::LeftFoot);

        auto laces = Vector<Primitive> {};

        for (int i = 0; i < 5; ++i)
        {
            auto z = 0.05f + 0.0135f * static_cast<float>(i);
            auto top = std::lerp(0.0125f, -0.0195f, static_cast<float>(i) / 4.f);
            auto half = 0.021f;
            laces.add(sweep({{-half * s, (top - 0.0055f) * s, z * s},
                             {0.f, top * s, (z + 0.002f) * s},
                             {half * s, (top - 0.0055f) * s, z * s}},
                            0.0022f * s,
                            {.samplesPerSpan = 5, .around = 8}));
        }

        for (auto side: {-1.f, 1.f})
            laces.add(sweep({{0.f, 0.014f * s, 0.048f * s},
                             {side * 0.014f * s, 0.018f * s, 0.049f * s},
                             {side * 0.027f * s, 0.012f * s, 0.052f * s},
                             {side * 0.034f * s, -0.003f * s, 0.057f * s}},
                            0.0018f * s,
                            {.samplesPerSpan = 6, .around = 8}));

        addPair("Laces", merged(laces), lace, Joint::LeftFoot);
    }

    void addSandals()
    {
        const auto& shoes = outfit.shoes;
        auto leather = builder.material(Materials::leather(
            builder, {.colour = shoes.colour * 0.5f, .gloss = 0.35f}));
        auto rubber =
            builder.material(Materials::rubber(builder, shoes.soleColour * 0.15f));
        addSole(1.08f, -0.066f, -0.085f, rubber);

        auto band = [&](const Vector<Vec3>& points, float width, const Vec3& up)
        {
            auto path = Vector<Vec3> {};

            for (const auto& point: points)
                path.add(point * s);

            return strap(path, width * s, 0.003f * s, {.samplesPerSpan = 8, .up = up});
        };
        auto forwards = band({{-0.047f, -0.07f, 0.095f},
                              {-0.041f, -0.038f, 0.092f},
                              {0.f, -0.013f, 0.088f},
                              {0.041f, -0.037f, 0.086f},
                              {0.046f, -0.07f, 0.085f}},
                             0.026f,
                             {-1.f, 0.f, 0.f});
        auto around = band({{-0.038f, -0.068f, 0.02f},
                            {-0.038f, -0.03f, 0.035f},
                            {0.f, 0.004f, 0.05f},
                            {0.038f, -0.03f, 0.035f},
                            {0.038f, -0.068f, 0.02f}},
                           0.02f,
                           {-1.f, 0.f, 0.f});
        addPair("SandalStraps", merged({forwards, around}), leather, Joint::LeftFoot);
    }

    void addWristThing()
    {
        if (outfit.wristThing == WristThing::None)
            return;

        auto isWatch = outfit.wristThing == WristThing::Watch;
        auto parent = node(outfit.wristSide, Joint::LeftForearmTwist);
        auto wrist = -0.55f * skeleton.forearm;
        auto y = wrist + (isWatch ? 0.024f : 0.03f) * s;
        auto half = (isWatch ? 0.009f : 0.016f) * s;
        auto g = skeleton.girth;

        auto stack = Stack {};
        stack.sections = {{.y = y - half, .halfWidth = 0.0265f * g, .halfDepth = 0.0325f * g},
                          {.y = y + half, .halfWidth = 0.0285f * g, .halfDepth = 0.034f * g}};
        auto cloth = isWatch ? Materials::leather(builder, {.colour = outfit.wristColour})
                             : Materials::cottonJersey(builder, outfit.wristColour);
        builder.add("WristBand",
                    cutFrom(stack,
                            {.from = y - half,
                             .to = y + half,
                             .start = StackEnd::Hem,
                             .end = StackEnd::Hem,
                             .thickness = 0.003f,
                             .hollow = 0.006f,
                             .columns = 48,
                             .rowHeight = 0.004f}),
                    builder.material(cloth),
                    {},
                    parent);

        if (!isWatch)
            return;

        auto sign = signOf(outfit.wristSide);
        auto placement = at({sign * 0.0265f * g, y, 0.f}, turnZ(-90.f * sign));
        builder.add("WatchCase",
                    lathe({{0.f, 0.f}, {0.018f * s, 0.f}, {0.019f * s, 0.008f * s}, {0.016f * s, 0.01f * s}, {0.f, 0.0095f * s}},
                          {.segments = 40, .edge = 0.001f}),
                    builder.material(Materials::nickel(builder, 0.25f)),
                    placement,
                    parent);
        builder.add("WatchFace",
                    transformed(disc(0.0155f * s, 32), at({0.f, 0.0102f * s, 0.f})),
                    builder.material("WatchFace", {0.02f, 0.02f, 0.025f}, 0.15f),
                    placement,
                    parent);
    }

    StageBuilder& builder;
    const BodySkeleton& skeleton;
    const Outfit& outfit;
    const OutfitNodes& nodes;
    float s = 1.f;
    float build = 0.f;
    MaterialHandle cotton;
};
} // namespace

bool haveSameTrousers(const Outfit& a, const Outfit& b)
{
    const auto& one = a.trousers;
    const auto& other = b.trousers;
    return one.cloth == other.cloth && one.isShorts == other.isShorts
           && one.hasCargoPockets == other.hasCargoPockets
           && one.colour == other.colour && one.wash == other.wash
           && one.fit == other.fit;
}

bool haveSameShoes(const Outfit& a, const Outfit& b)
{
    const auto& one = a.shoes;
    const auto& other = b.shoes;

    // Socks are there under shorts only.
    return one.kind == other.kind && one.colour == other.colour
           && one.soleColour == other.soleColour && one.socks == other.socks
           && one.hasBands == other.hasBands
           && a.trousers.isShorts == b.trousers.isShorts;
}

float collarEdge(const Shirt& shirt)
{
    return 1.463f - shirt.neckline;
}

Vec3 pointOnShirt(const BodySkeleton& skeleton, const Outfit& outfit, float angle, float y)
{
    auto unused = StageBuilder {};
    auto nodes = OutfitNodes {};
    // The stack keeps pointing at its tailor, so the tailor has to outlive it.
    auto tailor = Tailor {unused, skeleton, outfit, nodes};
    auto stack = tailor.shirtStack();
    stack.origin = {0.f, chestY, 0.f};
    return pointOn(stack, angle, y).position;
}

OutfitParts addOutfit(StageBuilder& builder,
                      const BodySkeleton& skeleton,
                      const Outfit& outfit,
                      const OutfitNodes& nodes,
                      const OutfitParts& ready)
{
    return Tailor {builder, skeleton, outfit, nodes}.dress(ready);
}

Vec3 hemOffset(const BodySkeleton& skeleton)
{
    return skeleton.bindOf(Joint::SpineLow).translation;
}
} // namespace Avenger::Characters
