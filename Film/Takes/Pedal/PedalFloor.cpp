#include "Film/Takes/Pedal/PedalFloor.h"

#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/Cables.h"

#include <algorithm>

namespace Avenger::PedalFloor
{
namespace
{
using Characters::Joint;
using Characters::Side;

struct PedalSet
{
    NodeHandle root;
    Props::PedalParts pedal;
};

struct Parts
{
    NodeHandle floor;
    PedalSet red;
    PedalSet blue;
    NodeHandle spareCable;
    Characters::BodyParts body;
    NodeHandle key;
    NodeHandle fill;

    const PedalSet& of(Props::PedalKind kind) const
    {
        return kind == Props::PedalKind::Red ? red : blue;
    }
};

Parts& parts()
{
    static auto handles = Parts {};
    return handles;
}

const Parts& builtParts()
{
    findStage(stageId);
    return parts();
}

constexpr auto shod = 0;
constexpr auto barefoot = 1;

class PedalFloorStage final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto& p = parts();

        // One plank fills these pictures: the floorboards' seams, this near, are
        // far wider than the laminate's hairlines.
        auto laminate = Materials::wood(builder,
                                        {.tone = Materials::WoodTone::Oak,
                                         .roughness = 0.42f,
                                         .stain = {0.95f, 0.92f, 0.92f}});
        p.floor = builder.add("Floor", makeFloor(5.f, 5.f), builder.material(laminate));

        p.red = addSet(builder, Props::PedalKind::Red);
        p.blue = addSet(builder, Props::PedalKind::Blue);
        addRedCables(builder, p.red);
        addBlueCables(builder, p.blue);
        p.spareCable = builder.group("SpareCable");
        addSpareCable(builder, p.spareCable);
        addSitter(builder, p);

        p.key = builder.spot({.name = "Key", .intensity = 14.f, .size = 0.25f},
                             {-0.8f, 1.7f, 0.5f},
                             {0.f, 0.03f, 0.f},
                             30.f,
                             48.f);
        p.fill = builder.point({.name = "Fill", .intensity = 2.f, .castsShadows = false},
                               {0.7f, 1.2f, -0.9f});
        builder.setEnvironment({}, 0.35f);
    }

    void pose(double, StagePose& pose) const override
    {
        const auto& p = parts();
        pose.hide(p.blue.root);
        pose.hide(p.spareCable);
        pose.hide(p.body.root);
        Characters::showOutfit(pose, p.body, shod);
    }

private:
    static PedalSet addSet(StageBuilder& builder, Props::PedalKind kind)
    {
        auto isRed = kind == Props::PedalKind::Red;
        auto root = builder.group(isRed ? "RedSet" : "BlueSet");
        return {.root = root,
                .pedal = Props::addPedal(builder, {.kind = kind, .parent = root})};
    }

    static Props::CableEnd plugged(const Props::PedalJack& jack)
    {
        return {.position = jack.position, .outwards = jack.outwards};
    }

    static void addRedCables(StageBuilder& builder, const PedalSet& set)
    {
        const auto& pedal = set.pedal;
        Props::addCable(builder,
                        plugged(pedal.input),
                        {.position = {0.75f, 0.004f, -0.42f}},
                        {.name = "GuitarCable",
                         .through = {{0.24f, 0.012f, 0.012f},
                                     {0.31f, 0.f, -0.04f},
                                     {0.42f, 0.f, -0.17f}},
                         .parent = set.root});
        Props::addCable(builder,
                        plugged(pedal.output),
                        {.position = {-0.9f, 0.004f, 0.1f}},
                        {.name = "AmpCable",
                         .through = {{-0.24f, 0.012f, 0.032f}, {-0.4f, 0.f, 0.05f}},
                         .parent = set.root});
        Props::addCable(builder,
                        {.position = pedal.power.position,
                         .outwards = pedal.power.outwards,
                         .plug = Props::PlugKind::None},
                        {.position = {-0.14f, 0.002f, -0.5f}},
                        {.name = "PowerCable",
                         .radius = 0.0021f,
                         .through = {{-0.135f, 0.012f, -0.02f},
                                     {-0.155f, 0.f, -0.05f},
                                     {-0.165f, 0.f, -0.1f}},
                         .blackPlugs = true,
                         .parent = set.root});
    }

    static void addBlueCables(StageBuilder& builder, const PedalSet& set)
    {
        const auto& pedal = set.pedal;
        Props::addCable(builder,
                        plugged(pedal.input),
                        {.position = {0.02f, 0.004f, 0.62f}},
                        {.name = "GuitarCable",
                         .through = {{0.235f, 0.012f, 0.f},
                                     {0.31f, 0.f, -0.03f},
                                     {0.3f, 0.f, 0.03f},
                                     {0.165f, 0.f, 0.05f},
                                     {0.113f, 0.f, 0.088f},
                                     {0.088f, 0.f, 0.124f},
                                     {0.05f, 0.f, 0.22f}},
                         .parent = set.root});

        for (const auto& jack: {pedal.output, pedal.insert})
            Props::addCable(
                builder,
                plugged(jack),
                {.position = {-0.8f, 0.004f, jack.position.z * 4.f}},
                {.name = "AmpCable",
                 .through = {{-0.25f, 0.012f, jack.position.z}},
                 .parent = set.root});
    }

    static void addSpareCable(StageBuilder& builder, NodeHandle parent)
    {
        Props::addCable(builder,
                        {.position = {-0.6f, 0.004f, 0.12f}, .plug = Props::PlugKind::None},
                        {.position = {-0.6f, 0.004f, 0.5f}, .plug = Props::PlugKind::None},
                        {.name = "Loops",
                         .through = Props::cableLoops(
                             {-0.225f, 0.f, 0.25f}, 0.075f, 3.3f, 200.f),
                         .parent = parent});
    }

    static void addSitter(StageBuilder& builder, Parts& p)
    {
        using namespace Characters;
        auto figure = castFigure(CastMember::Guitarist);
        auto shoes = figure.outfits[outfitOf(CastMember::Guitarist, "emblem-shorts")];
        shoes.shoes.colour = {0.045f, 0.043f, 0.037f};
        shoes.shoes.soleColour = {0.17f, 0.17f, 0.165f};
        shoes.shoes.socks = Vec3 {0.018f, 0.028f, 0.16f};
        auto bare = shoes;
        bare.shoes.kind = ShoeKind::Bare;
        p.body = addBody(builder,
                         {.shape = figure.shape,
                          .outfit = shoes,
                          .moreOutfits = {bare},
                          .hasPlaceholders = false});
        addOchre(builder, p.body);
    }

    // The tab on the toe and the marks on the sides, which are his shoes' alone.
    static void addOchre(StageBuilder& builder, Characters::BodyParts& body)
    {
        using namespace Characters;
        auto ochre = builder.material(Materials::softTouch(builder, {0.42f, 0.2f, 0.025f}));
        auto tab = builder.mesh(
            "ToeTab", Shapes::roundedBox({0.011f, 0.004f, 0.02f}, 0.0015f), ochre);
        auto mark = builder.mesh(
            "SideMark", Shapes::roundedBox({0.003f, 0.007f, 0.036f}, 0.0014f), ochre);

        for (auto side: {Side::Left, Side::Right})
        {
            auto s = body.skeleton.scale;
            auto toes = body.skeleton.bindOf(Joint::LeftToes).translation;
            auto inwards = -signOf(side);
            auto tip = Vec3 {inwards * 0.012f, -0.052f, 0.19f} * s - toes;
            body.outfits[shod].add(
                builder.add("ToeTab",
                            tab,
                            at(tip, turnX(50.f), s),
                            body.joint(on(side, Joint::LeftToes))));

            for (auto across: {-1.f, 1.f})
                body.outfits[shod].add(
                    builder.add("SideMark",
                                mark,
                                at(Vec3 {across * 0.0415f, -0.036f, 0.052f} * s,
                                   turnX(-24.f),
                                   s),
                                body.joint(on(side, Joint::LeftFoot))));
        }
    }
};

// The sole's point under the ankle, for the ball of the foot to be there.
Characters::LegTarget
    legTarget(const Characters::BodySkeleton& skeleton, const Vec3& ball, const Quat& turn)
{
    return {.position = ball - turn * Vec3 {0.f, 0.f, 0.135f * skeleton.scale},
            .rotation = turn};
}
} // namespace

Vec3 offAt(std::initializer_list<OffKey> keys, double filmTime)
{
    const auto* before = keys.begin();

    for (const auto& key: keys)
    {
        if (key.time > filmTime)
        {
            auto span = std::max(key.time - before->time, 1e-6);
            auto t = static_cast<float>(std::clamp((filmTime - before->time) / span, 0.0, 1.0));
            t = t * t * (3.f - 2.f * t);
            return before->off * (1.f - t) + key.off * t;
        }

        before = &key;
    }

    return before->off;
}

void useFloor(StagePose& pose, const Shot& shot)
{
    const auto& p = builtParts();
    pose.hide(p.red.root);
    pose.show(p.of(shot.pedal).root);
    pose.place(p.floor, at({}, turnY(shot.grain)));

    if (shot.hasSpareCable)
        pose.show(p.spareCable);
}

void placeStep(StagePose& pose, const Shot& shot, const Sitter& sitter, const Step& step)
{
    const auto& p = builtParts();
    const auto& skeleton = p.body.skeleton;
    auto facing = turnY(sitter.yaw);
    auto origin = Vec3 {sitter.hips.x, 0.f, sitter.hips.z};
    auto inBody = [&](const Vec3& point) { return facing.conjugate() * (point - origin); };

    auto body = Characters::sit(skeleton, {.lean = 0.f});
    body.pelvis = {0.f, sitter.hips.y, 0.f};

    auto ball = p.of(shot.pedal).pedal.ballOfFoot[pressedSwitch] + step.off;
    placeFoot(skeleton,
              body,
              sitter.side,
              legTarget(skeleton,
                        inBody(ball),
                        turnY(step.yaw - sitter.yaw) * turnX(step.toesDown)));

    auto other = sitter.side == Side::Left ? Side::Right : Side::Left;
    placeFoot(skeleton, body, other, legTarget(skeleton, inBody(sitter.otherFoot), {}));

    pose.place(p.body.root, at(origin, facing));
    Characters::applyPose(pose, p.body, body);
    Characters::showOutfit(pose, p.body, shot.isBarefoot ? barefoot : shod);
    pose.show(p.body.root);
}

void press(StagePose& pose, const Shot& shot, float amount, bool isLit)
{
    const auto& pedal = builtParts().of(shot.pedal).pedal;
    Props::pressFootswitch(pose, pedal, pressedSwitch, amount);
    Props::setPedalLamp(pose, pedal, pressedSwitch, isLit);
}

void lightFrom(
    StagePose& pose, const Vec3& key, float strength, const Vec3& colour, float fill)
{
    const auto& p = builtParts();
    pose.place(p.key, at(key, aimAt(key, {0.f, 0.03f, 0.f})));
    pose.scaleLight(p.key, strength);
    pose.setLightColour(p.key, colour);
    pose.scaleLight(p.fill, fill);
    pose.setLightColour(p.fill, colour);
}

Look look(float exposure)
{
    auto look = Look {};
    look.exposure = exposure;
    look.occlusionRadius = 0.12f;
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.68f;
    return look;
}

AVENGER_STAGE(stageId, PedalFloorStage)
} // namespace Avenger::PedalFloor
