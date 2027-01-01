#include "Film/Characters/Body.h"

#include "Film/Characters/Lighten.h"
#include "Film/Characters/NeckFold.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
using Shapes::Axis;

constexpr auto jointNames = PerJoint<const char*> {"Pelvis",
                                                   "SpineLow",
                                                   "SpineMid",
                                                   "Chest",
                                                   "Neck",
                                                   "Head",
                                                   "LeftCollar",
                                                   "LeftUpperArm",
                                                   "LeftForearm",
                                                   "LeftForearmTwist",
                                                   "LeftHand",
                                                   "LeftThigh",
                                                   "LeftShin",
                                                   "LeftFoot",
                                                   "LeftToes",
                                                   "RightCollar",
                                                   "RightUpperArm",
                                                   "RightForearm",
                                                   "RightForearmTwist",
                                                   "RightHand",
                                                   "RightThigh",
                                                   "RightShin",
                                                   "RightFoot",
                                                   "RightToes"};

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float bell(float value)
{
    return std::exp(-value * value);
}

// Reddens the back of an arm round its elbow, at this height.
Primitive elbowAt(Primitive mesh, float height)
{
    for (auto& vertex: mesh.vertices)
    {
        auto red = bell((vertex.position.y - height) / 0.035f)
                   * smoothStep(0.2f, -0.7f, vertex.normal.z);
        vertex.colour.y *= 1.f - 0.18f * red;
        vertex.colour.z *= 1.f - 0.18f * red;
    }

    return mesh;
}

// The skin that shows.
class Sculptor
{
public:
    Sculptor(StageBuilder& builderToUse,
             const BodyOptions& optionsToUse,
             const BodyParts& partsToUse)
        : builder(builderToUse)
        , options(optionsToUse)
        , parts(partsToUse)
        , s(partsToUse.skeleton.scale)
        , g(partsToUse.skeleton.girth / partsToUse.skeleton.scale)
        , skin(builderToUse.material(
              Materials::skin(builderToUse,
                              {.tone = optionsToUse.skin,
                               .variation = 0.6f,
                               .shine = optionsToUse.skinShine,
                               .grazing = 0.25f})))
    {
    }

    void build()
    {
        addNeck();
        addArms();

        if (options.hasPlaceholders)
            addPlaceholders();
    }

    // The legs and feet that show with this outfit, built the first time.
    Vector<NodeHandle> bareSkinOf(const Outfit& outfit)
    {
        auto result = Vector<NodeHandle> {};
        auto kind = outfit.shoes.kind;

        auto use = [&](Vector<NodeHandle>& ready, auto&& add)
        {
            auto first = builder.getModel().nodes.size();

            if (ready.empty())
            {
                add();

                for (int i = first; i < builder.getModel().nodes.size(); ++i)
                    ready.add(NodeHandle {i});
            }

            for (auto node: ready)
                result.add(node);
        };

        // Only what the hollow of a long trouser leg shows.
        if (outfit.trousers.isShorts)
            use(wholeLegs, [&] { addThighs(); addShins(1.f); });
        else if (kind != ShoeKind::Trainers)
            use(lowLegs, [&] { addShins(0.55f); });

        if (kind == ShoeKind::Sandals)
            use(sandalFeet, [&] { addFeet(0.018f); });

        if (kind == ShoeKind::Bare)
            use(bareFeet, [&] { addFeet(0.f); });

        return result;
    }

private:
    void addPair(const std::string& name, const Primitive& fine, Joint leftJoint)
    {
        auto mesh = lightened(fine, 0.4f);
        builder.add("Left" + name, mesh, skin, {}, parts.joint(leftJoint));
        builder.add("Right" + name,
                    Shapes::mirrored(mesh, Axis::X),
                    skin,
                    {},
                    parts.joint(on(Side::Right, leftJoint)));
    }

    void addNeck()
    {
        const auto& skeleton = parts.skeleton;
        auto shape = NeckForm {skeleton};
        auto neckLength = shape.length;
        auto wide = 1.f + 0.12f * (g - 1.f) / 0.13f;

        auto neck = Stack {};
        neck.sections = {
            {.y = -0.035f, .halfWidth = 0.062f * wide, .halfDepth = 0.06f * wide, .z = -0.002f},
            {.y = 0.f, .halfWidth = shape.lowWidth, .halfDepth = shape.lowDepth, .z = 0.f},

            // The mouth opens right in front of it: no deeper for anyone.
            {.y = neckLength,
             .halfWidth = shape.topWidth,
             .halfDepth = NeckForm::topDepth,
             .z = NeckForm::topForward}};

        neck.relief = [neckLength](float angle, float y)
        { return NeckForm::relief(angle, y / neckLength) * smoothStep(0.f, 0.03f, y); };
        neck.scale = {s, s, s};
        builder.add("NeckSkin",
                    lightened(cutFrom(neck,
                                      {.from = -0.035f,
                                       .to = neckLength,
                                       .domeHeight = 0.7f,
                                       .columns = 56,
                                       .rowHeight = 0.006f}),
                              0.6f),
                    skin,
                    {},
                    parts.joint(Joint::Neck));

        // What one sees inside the collar.
        auto top = skeleton.bindOf(Joint::Neck).translation;
        auto breast = Stack {};
        breast.sections = {
            {.y = 0.1f, .halfWidth = 0.13f, .halfDepth = 0.09f, .z = -0.006f},
            {.y = 0.15f, .halfWidth = 0.1f, .halfDepth = 0.074f, .z = -0.014f},
            {.y = 0.175f, .halfWidth = 0.066f, .halfDepth = 0.056f, .z = -0.014f},
            {.y = 0.19f, .halfWidth = 0.045f, .halfDepth = 0.042f, .z = -0.014f}};
        breast.relief = [](float angle, float y)
        {
            // Collar bones, and the notch between them.
            auto off = std::abs(std::remainder(angle, 360.f));
            auto bone = bell((off - 32.f) / 20.f) * bell((y - 0.166f) / 0.007f);
            return 0.0025f * bone;
        };
        breast.scale = {s, top.y / 0.19f, s};
        builder.add("BreastSkin",
                    cutFrom(breast,
                            {.from = 0.1f,
                             .to = 0.19f,
                             .start = StackEnd::Open,
                             .domeHeight = 0.3f,
                             .columns = 48,
                             .rowHeight = 0.007f}),
                    skin,
                    {},
                    parts.joint(Joint::Chest));
    }

    void addArms()
    {
        const auto& skeleton = parts.skeleton;
        auto elbow = -skeleton.upperArm / s;
        auto wrist = -skeleton.forearm / s;
        auto middle = 0.45f * wrist;

        // The hand is as large as the figure is tall, however heavy.
        auto hand = options.wristSize;

        auto upper = Stack {};
        upper.sections = {
            {.y = elbow, .halfWidth = 0.038f * g, .halfDepth = 0.039f * g},
            {.y = 0.75f * elbow, .halfWidth = 0.039f * g, .halfDepth = 0.043f * g, .z = 0.001f},
            {.y = 0.45f * elbow, .halfWidth = 0.043f * g, .halfDepth = 0.05f * g, .z = 0.003f},
            {.y = -0.03f, .halfWidth = 0.047f * g, .halfDepth = 0.053f * g}};
        upper.scale = {s, s, s};

        // As far as one can look into the shortest sleeve: a tight one would
        // let it through.
        auto shortest = options.outfit.shirt.sleeve;

        for (const auto& outfit: options.moreOutfits)
            shortest = std::min(shortest, outfit.shirt.sleeve);

        auto top = std::min(std::clamp(shortest, 0.3f, 0.95f) * elbow + 0.02f, -0.03f);
        addPair("UpperArmSkin",
                elbowAt(cutFrom(upper, {.from = elbow, .to = top, .columns = 44, .rowHeight = 0.011f}),
                        elbow * s),
                Joint::LeftUpperArm);

        // Flat and wide at the wrist, and widest a third down, on the outside.
        auto lower = Stack {};
        lower.sections = {
            {.y = wrist, .halfWidth = 0.0195f * hand, .halfDepth = 0.0275f * hand},
            {.y = 0.86f * wrist,
             .halfWidth = std::lerp(0.0225f * g, 0.0205f * hand, 0.5f),
             .halfDepth = std::lerp(0.029f * g, 0.0282f * hand, 0.5f)},
            {.y = 0.68f * wrist, .halfWidth = 0.0295f * g, .halfDepth = 0.0338f * g},

            // Round and straight where the forearm twists about itself, or its
            // two halves would show an edge.
            {.y = 0.52f * wrist, .halfWidth = 0.0372f * g, .halfDepth = 0.0372f * g},
            {.y = middle, .halfWidth = 0.0395f * g, .halfDepth = 0.0395f * g},
            {.y = 0.37f * wrist, .halfWidth = 0.0418f * g, .halfDepth = 0.0418f * g},
            {.y = 0.2f * wrist, .halfWidth = 0.043f * g, .halfDepth = 0.044f * g, .x = 0.004f, .z = 0.002f},
            {.y = 0.f, .halfWidth = 0.0385f * g, .halfDepth = 0.039f * g}};
        lower.relief = [wrist](float angle, float y)
        {
            // The bump of the ulna at the back of the wrist, on the little
            // finger's side, and the tendons inside it.
            auto bump = bell((angle - 128.f) / 24.f) * bell((y - 0.9f * wrist) / 0.012f);
            auto tendon = bell((angle + 78.f) / 9.f) + bell((angle + 100.f) / 9.f);
            auto fade = smoothStep(wrist, 0.94f * wrist, y);
            return 0.004f * bump * fade
                   + 0.0011f * tendon * fade * smoothStep(0.55f * wrist, 0.85f * wrist, y);
        };
        lower.scale = {s, s, s};
        addPair("ForearmSkin",
                elbowAt(cutFrom(lower, {.from = middle, .to = 0.f, .columns = 48, .rowHeight = 0.008f}),
                        0.f),
                Joint::LeftForearm);
        lower.origin = {0.f, middle, 0.f};
        addPair("LowerForearmSkin",
                cutFrom(lower,
                        {.from = wrist,
                         .to = middle,
                         .domeHeight = 0.0195f / 0.0275f,
                         .columns = 48,
                         .rowHeight = 0.007f}),
                Joint::LeftForearmTwist);
    }

    void addThighs()
    {
        const auto& skeleton = parts.skeleton;
        auto knee = -skeleton.thigh / s;
        auto stack = Stack {};
        stack.sections = {
            {.y = knee, .halfWidth = 0.051f * g, .halfDepth = 0.053f * g},
            {.y = 0.8f * knee, .halfWidth = 0.056f * g, .halfDepth = 0.06f * g, .z = 0.002f},
            {.y = 0.4f * knee, .halfWidth = 0.068f * g, .halfDepth = 0.074f * g}};
        stack.scale = {s, s, s};
        addPair("ThighSkin",
                cutFrom(stack, {.from = knee, .to = 0.4f * knee, .columns = 48, .rowHeight = 0.014f}),
                Joint::LeftThigh);
    }

    void addShins(float part)
    {
        auto ankle = -parts.skeleton.shin / s;
        auto stack = Stack {};
        stack.sections = {
            {.y = ankle, .halfWidth = 0.031f * g, .halfDepth = 0.036f * g},
            {.y = 0.85f * ankle, .halfWidth = 0.03f * g, .halfDepth = 0.036f * g, .z = -0.004f},
            {.y = 0.6f * ankle, .halfWidth = 0.042f * g, .halfDepth = 0.047f * g, .z = -0.009f},
            {.y = 0.32f * ankle, .halfWidth = 0.053f * g, .halfDepth = 0.058f * g, .z = -0.012f},
            {.y = 0.12f * ankle, .halfWidth = 0.05f * g, .halfDepth = 0.053f * g, .z = -0.005f},
            {.y = 0.f, .halfWidth = 0.051f * g, .halfDepth = 0.053f * g}};
        stack.relief = [ankle](float angle, float y)
        {
            auto off = std::abs(std::remainder(angle, 360.f));

            // The kneecap, the tendon under it, the shin bone, and the ankles.
            auto cap = 0.008f * bell(off / 32.f) * bell((y + 0.004f) / 0.028f);
            auto tendon = 0.006f * bell(off / 18.f) * bell((y + 0.055f) / 0.022f);
            auto bone = 0.003f * bell(off / 12.f) * smoothStep(-0.07f, -0.12f, y);
            auto sides = 0.007f * bell((off - 88.f) / 26.f)
                         * bell((y - ankle - 0.004f) / 0.016f);
            return cap + tendon + bone + sides;
        };
        stack.scale = {s, s, s};
        addPair("ShinSkin",
                cutFrom(stack,
                        {.from = ankle,
                         .to = (1.f - part) * ankle,
                         .domeHeight = 1.f,
                         .columns = 60,
                         .rowHeight = 0.01f}),
                Joint::LeftShin);
    }

    void addFeet(float lift)
    {
        using namespace Shapes;

        auto floor = -0.085f + lift;
        auto foot =
            Shapes::blend({ball({0.f, floor + 0.034f, -0.03f}, {0.03f, 0.034f, 0.034f}),
                           limb({0.f, -0.012f, 0.f},
                                {-0.004f, floor + 0.05f, 0.075f},
                                0.034f,
                                0.026f),
                           limb({0.004f, floor + 0.028f, 0.f},
                                {0.022f, floor + 0.022f, 0.11f},
                                0.026f,
                                0.021f),
                           limb({-0.01f, floor + 0.045f, 0.05f},
                                {-0.024f, floor + 0.026f, 0.122f},
                                0.024f,
                                0.026f),
                           limb({-0.02f, floor + 0.026f, 0.135f},
                                {0.03f, floor + 0.021f, 0.12f},
                                0.024f,
                                0.019f),
                           block({0.f, floor - 0.05f, 0.05f}, {0.3f, 0.1f, 0.4f}, 0.001f)
                               .soft(0.006f)
                               .carved()},
                          {.softness = 0.03f, .cell = 0.0042f});
        addPair("FootSkin", placed(foot, {}), Joint::LeftFoot);

        auto toes = Vector<BlendPart> {};
        toes.add(limb({-0.02f, floor + 0.026f, 0.135f}, {0.03f, floor + 0.021f, 0.122f}, 0.0235f, 0.0185f));

        for (int i = 0; i < 5; ++i)
        {
            auto from = static_cast<float>(i);
            auto x = -0.029f + 0.0172f * from - (i > 0 ? -0.003f : 0.f);
            auto length = i == 0 ? 0.196f : 0.194f - 0.0085f * from - 0.0012f * from * from;
            auto radius = i == 0 ? 0.0135f : 0.0092f - 0.0004f * from;
            auto low = floor + radius;
            toes.add(limb({x, low + 0.006f, 0.14f - 0.003f * from},
                          {x - 0.002f, low + 0.005f, length - 0.017f},
                          radius,
                          radius * 0.95f)
                         .soft(0.007f));
            toes.add(ball({x - 0.002f, low, length - radius}, {radius * 1.06f, radius * 0.95f, radius * 1.1f})
                         .soft(0.006f));
        }

        toes.add(block({0.f, floor - 0.05f, 0.15f}, {0.3f, 0.1f, 0.3f}, 0.001f).soft(0.004f).carved());
        auto toeJoint = parts.skeleton.bindOf(Joint::LeftToes).translation / s;
        addPair("ToeSkin",
                placed(Shapes::blend(toes, {.softness = 0.012f, .cell = 0.0026f}), toeJoint),
                Joint::LeftToes);
    }

    Primitive placed(Primitive mesh, const Vec3& origin) const
    {
        return Shapes::transformed(std::move(mesh), at(origin * -s, {}, s));
    }

    void addPlaceholders()
    {
        auto head = Shapes::blob({0.155f * s, 0.232f * s, 0.195f * s},
                                 {.boxiness = 0.1f,
                                  .top = {0.98f, 1.f},
                                  .bottom = {0.72f, 0.74f},
                                  .detail = 26});
        builder.add("PlaceholderHead",
                    std::move(head),
                    skin,
                    at({0.f, 0.114f * s, 0.014f * s}),
                    parts.neckTop);

        using namespace Shapes;
        auto hand = Shapes::blend(
            {block({0.f, -0.002f, 0.052f}, {0.08f, 0.03f, 0.09f}, 0.014f),
             limb({0.f, 0.f, 0.f}, {0.f, 0.f, 0.03f}, 0.022f, 0.02f),
             block({0.002f, -0.006f, 0.105f}, {0.076f, 0.022f, 0.09f}, 0.0105f, turnX(8.f)),
             block({0.002f, -0.018f, 0.158f}, {0.072f, 0.019f, 0.066f}, 0.0092f, turnX(20.f)),
             limb({-0.026f, -0.006f, 0.03f}, {-0.056f, -0.014f, 0.075f}, 0.016f, 0.0125f),
             limb({-0.056f, -0.014f, 0.075f}, {-0.058f, -0.019f, 0.108f}, 0.0125f, 0.0105f)},
            {.softness = 0.018f, .cell = 0.0036f});
        addPair("PlaceholderHand", placed(hand, {}), Joint::LeftHand);
    }

    StageBuilder& builder;
    const BodyOptions& options;
    const BodyParts& parts;
    float s = 1.f;
    float g = 1.f;
    MaterialHandle skin;
    Vector<NodeHandle> wholeLegs, lowLegs, sandalFeet, bareFeet;
};

void addAnchors(StageBuilder& builder, BodyParts& parts)
{
    const auto& skeleton = parts.skeleton;
    auto s = skeleton.scale;
    auto g = skeleton.girth;

    auto pair = [&](const std::string& name, Joint leftJoint, const Vec3& left)
    {
        auto add = [&](Side side)
        {
            auto offset = Vec3 {signOf(side) * left.x, left.y, left.z};
            return builder.group((side == Side::Left ? "Left" : "Right") + name,
                                 at(offset),
                                 parts.joint(on(side, leftJoint)));
        };
        return NodePair {add(Side::Left), add(Side::Right)};
    };

    parts.shoulderTops = pair("ShoulderTop", Joint::LeftCollar, {0.07f * s, 0.062f * s, -0.012f * s});
    parts.hips = pair("Hip", Joint::LeftThigh, {0.098f * g, 0.f, 0.f});
    parts.knees = pair("Knee", Joint::LeftShin, {0.f, 0.f, skeleton.kneeRadius});
    parts.ankles = pair("Ankle", Joint::LeftFoot, {});
    parts.balls = pair("Ball",
                       Joint::LeftFoot,
                       {-0.006f * s, -skeleton.ankleHeight, 0.125f * s});
    parts.lap = builder.group("Lap", {}, parts.joint(Joint::Pelvis));
    parts.seat = builder.group(
        "Seat", at({0.f, -skeleton.seatDrop, -0.02f * s}), parts.joint(Joint::Pelvis));
}

float liftOf(const Quat& thigh)
{
    auto bone = thigh * Vec3 {0.f, -1.f, 0.f};
    return std::clamp(bone.z, 0.f, 1.f) * smoothStep(0.9f, 0.3f, -bone.y);
}

TRS hemPlacement(const BodySkeleton& skeleton, const Pose& pose)
{
    auto lift = 0.5f
                * (liftOf(pose[Joint::LeftThigh]) + liftOf(pose[Joint::RightThigh]));
    auto back = Vec3 {0.f, 0.f, -0.008f * skeleton.scale * lift};
    auto placement = at(hemOffset(skeleton) + back, turnX(-4.f * lift));
    placement.scale = {1.f + 0.02f * lift, 1.f - 0.12f * lift, 1.f + 0.06f * lift};
    return placement;
}
} // namespace

TRS lapPlacement(const BodySkeleton& skeleton, const Pose& pose)
{
    auto middle = Vec3 {};
    auto up = Vec3 {};

    for (auto side: {Side::Left, Side::Right})
    {
        const auto& turn = pose[on(side, Joint::LeftThigh)];
        middle += skeleton.bindOf(on(side, Joint::LeftThigh)).translation
                  + turn * Vec3 {0.f, -0.55f * skeleton.thigh, 0.078f * skeleton.girth};
        up += turn * Vec3 {0.f, 0.f, 1.f};
    }

    auto size = length(up);
    up = size > 1e-4f ? up / size : Vec3 {0.f, 0.f, 1.f};
    auto pitch = std::atan2(up.z, up.y) * 180.f / std::numbers::pi_v<float>;
    return at(middle * 0.5f, turnX(pitch));
}

BodyParts addBody(StageBuilder& builder, const BodyOptions& options)
{
    auto parts = BodyParts {};
    parts.skeleton = makeSkeleton(options.shape);
    parts.root = builder.group("Body", options.placement, options.parent);

    auto pose = restPose(parts.skeleton);

    for (int i = 0; i < jointCount; ++i)
    {
        auto joint = static_cast<Joint>(i);
        auto parent =
            joint == Joint::Pelvis ? parts.root : parts.joint(parentOf(joint));
        parts.joints[indexOf(joint)] = builder.group(
            jointNames[indexOf(joint)], localOf(parts.skeleton, pose, joint), parent);
    }

    parts.neckTop = parts.joint(Joint::Head);
    parts.wrists = {parts.joint(Joint::LeftHand), parts.joint(Joint::RightHand)};
    parts.hem = builder.group("Hem",
                              hemPlacement(parts.skeleton, pose),
                              parts.joint(Joint::Pelvis));

    addAnchors(builder, parts);
    auto sculptor = Sculptor {builder, options, parts};
    sculptor.build();

    auto outfits = Vector<const Outfit*> {&options.outfit};

    for (const auto& outfit: options.moreOutfits)
        outfits.add(&outfit);

    auto dressed = Vector<OutfitParts> {};

    for (int i = 0; i < outfits.size(); ++i)
    {
        const auto& outfit = *outfits[i];
        auto ready = OutfitParts {};

        for (int earlier = 0; earlier < i; ++earlier)
        {
            if (haveSameTrousers(outfit, *outfits[earlier]))
                ready.trousers = dressed[earlier].trousers;

            if (haveSameShoes(outfit, *outfits[earlier]))
                ready.shoes = dressed[earlier].shoes;
        }

        auto clothes = addOutfit(
            builder, parts.skeleton, outfit, {parts.joints, parts.hem}, ready);
        auto nodes = sculptor.bareSkinOf(outfit);

        for (const auto* some:
             {&clothes.shirt, &clothes.trousers, &clothes.shoes, &clothes.wristThing})
            for (auto node: *some)
                nodes.add(node);

        parts.outfits.add(std::move(nodes));
        dressed.add(std::move(clothes));
    }

    return parts;
}

void showOutfit(StagePose& stage, const BodyParts& parts, int index)
{
    if (parts.outfits.size() < 2)
        return;

    // Some nodes are in several: hide first, then show.
    for (const auto& outfit: parts.outfits)
        for (auto node: outfit)
            stage.hide(node);

    for (auto node: parts.outfits[std::clamp(index, 0, parts.outfits.size() - 1)])
        stage.show(node);
}

void applyPose(StagePose& stage, const BodyParts& parts, const Pose& pose)
{
    for (int i = 0; i < jointCount; ++i)
    {
        auto joint = static_cast<Joint>(i);
        stage.place(parts.joint(joint), localOf(parts.skeleton, pose, joint));
    }

    stage.place(parts.hem, hemPlacement(parts.skeleton, pose));
    stage.place(parts.lap, lapPlacement(parts.skeleton, pose));
}
} // namespace Avenger::Characters
