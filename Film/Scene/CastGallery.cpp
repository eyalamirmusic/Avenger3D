#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"

// The seven people of the film: in a row at their own heights, each alone in all
// they wear, and their heads close by each other.
namespace Avenger
{
namespace
{
using namespace Characters;

void addStudio(StageBuilder& builder, float aim)
{
    auto grey = builder.material(Materials::studioGrey(builder));
    builder.add("Ground", makeFloor(18.f, 12.f), grey);
    builder.add("Backdrop", makeBox({18.f, 6.f, 0.05f}), grey, at({0.f, 3.f, -4.5f}));

    builder.spot({.name = "Key", .colour = {1.f, 0.96f, 0.9f}, .intensity = 80.f, .size = 0.6f},
                 {-2.6f, 3.6f, 4.8f},
                 {0.f, aim, 0.f},
                 70.f,
                 88.f);
    builder.spot({.name = "Fill",
                  .colour = {0.85f, 0.92f, 1.f},
                  .intensity = 24.f,
                  .size = 0.8f,
                  .castsShadows = false},
                 {3.4f, 2.4f, 4.4f},
                 {0.f, aim, 0.f},
                 70.f,
                 88.f);
    builder.spot({.name = "Rim", .intensity = 35.f, .size = 0.5f, .castsShadows = false},
                 {2.4f, 3.4f, -1.9f},
                 {0.f, aim, 0.f},
                 56.f,
                 70.f);
    builder.setEnvironment({}, 0.4f);
}

class CastRow final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        addStudio(builder, 1.f);

        for (auto member: castMembers)
            figures.add(addFigure(builder, castFigure(member)));
    }

    void pose(double, StagePose& stage) const override
    {
        for (int i = 0; i < figures.size(); ++i)
        {
            auto x = 0.68f * (static_cast<float>(i) - 3.f);
            auto shift = i % 2 == 0 ? 0.4f : -0.4f;
            auto pose = standAt(figures[i],
                                {.position = {x, 0.f, 0.f},
                                 .facing = -3.f * x,
                                 .options = {.weightShift = shift}});
            auto member = castMembers[i];
            dress(pose, member, outfitsOf(member)[0].id);
            applyFigurePose(stage, figures[i], pose);
        }
    }

private:
    Vector<FigureParts> figures;
};

struct Wearing
{
    std::string_view outfit;
    std::string_view accessories;
    float facing = 0.f;
};

// Three of each: the outfits, or other sides of the only one.
Vector<Wearing> wardrobeOf(CastMember member)
{
    switch (member)
    {
        case CastMember::Jordan:
            return {{"brown-print", {}, 12.f},
                    {"brown-print", "none", -75.f},
                    {"brown-print", "headphones-glasses", 165.f}};
        case CastMember::Vocalist:
            return {{"green-check", {}, 12.f}, {"red", {}, 0.f}, {"navy", "round-neck", -12.f}};
        case CastMember::Keys:
            return {{"blue-print", {}, 12.f}, {"blue-print", {}, -60.f}, {"blue-print", {}, 165.f}};
        case CastMember::Drummer:
            return {{"black-slogan", {}, 12.f}, {"blue-plain", {}, 0.f}, {"black-slogan", "none", -70.f}};
        case CastMember::Guitarist:
            return {{"emblem-shorts", {}, 12.f}, {"emblem-long", {}, 0.f}, {"blue-tartan", {}, -12.f}};
        case CastMember::Bassist:
            return {{"green-comic", {}, 12.f},
                    {"green-comic", "sunglasses", 0.f},
                    {"green-comic-cable", {}, -30.f}};
        case CastMember::SecondMan:
            return {{"charcoal-flag", {}, 12.f},
                    {"charcoal-flag", {}, -60.f},
                    {"charcoal-flag", {}, 165.f}};
    }

    return {};
}

template <CastMember member>
class Wardrobe final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        addStudio(builder, 1.f);

        for (int i = 0; i < wardrobeOf(member).size(); ++i)
            figures.add(addFigure(builder, castFigure(member)));
    }

    void pose(double, StagePose& stage) const override
    {
        auto wardrobe = wardrobeOf(member);

        for (int i = 0; i < figures.size(); ++i)
        {
            const auto& wearing = wardrobe[i];
            auto x = 0.85f * (static_cast<float>(i) - 1.f);
            auto pose = standAt(figures[i],
                                {.position = {x, 0.f, 0.f}, .facing = wearing.facing});
            dress(pose, member, wearing.outfit, wearing.accessories);
            applyFigurePose(stage, figures[i], pose);
        }
    }

private:
    Vector<FigureParts> figures;
};

class CastFaces final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        addStudio(builder, 1.5f);

        for (auto member: castMembers)
        {
            auto options = castHead(member);
            options.bust = true;
            auto x = 0.33f * (static_cast<float>(heads.size()) - 3.f);
            heads.add(addHead(builder, options, at({x, 1.45f, 0.f}, turnY(14.f))));
        }
    }

    void pose(double, StagePose& stage) const override
    {
        for (const auto& head: heads)
            applyFacePose(stage, head, {});
    }

private:
    Vector<HeadParts> heads;
};

CameraPose row(double)
{
    return {.eye = {0.f, 1.35f, 6.6f}, .target = {0.f, 0.93f, 0.f}, .fieldOfView = 25.f};
}

CameraPose three(double)
{
    return {.eye = {0.f, 1.35f, 5.2f}, .target = {0.f, 0.94f, 0.f}, .fieldOfView = 23.f};
}

CameraPose faces(double)
{
    return {.eye = {0.f, 1.55f, 3.6f}, .target = {0.f, 1.5f, 0.f}, .fieldOfView = 21.f};
}
} // namespace

AVENGER_STAGE("characters/cast", CastRow)
AVENGER_STAGE("characters/cast-heads", CastFaces)
AVENGER_STAGE("characters/cast-jordan", Wardrobe<CastMember::Jordan>)
AVENGER_STAGE("characters/cast-vocalist", Wardrobe<CastMember::Vocalist>)
AVENGER_STAGE("characters/cast-keys", Wardrobe<CastMember::Keys>)
AVENGER_STAGE("characters/cast-drummer", Wardrobe<CastMember::Drummer>)
AVENGER_STAGE("characters/cast-guitarist", Wardrobe<CastMember::Guitarist>)
AVENGER_STAGE("characters/cast-bassist", Wardrobe<CastMember::Bassist>)
AVENGER_STAGE("characters/cast-second-man", Wardrobe<CastMember::SecondMan>)

AVENGER_TAKE("characters/cast-wide", "characters/cast", row, Look {})
AVENGER_TAKE("characters/cast-faces", "characters/cast-heads", faces, Look {})
AVENGER_TAKE("characters/cast-jordan", "characters/cast-jordan", three, Look {})
AVENGER_TAKE("characters/cast-vocalist", "characters/cast-vocalist", three, Look {})
AVENGER_TAKE("characters/cast-keys", "characters/cast-keys", three, Look {})
AVENGER_TAKE("characters/cast-drummer", "characters/cast-drummer", three, Look {})
AVENGER_TAKE("characters/cast-guitarist", "characters/cast-guitarist", three, Look {})
AVENGER_TAKE("characters/cast-bassist", "characters/cast-bassist", three, Look {})
AVENGER_TAKE("characters/cast-second-man", "characters/cast-second-man", three, Look {})
} // namespace Avenger
