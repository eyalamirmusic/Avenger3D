#include "Film/Characters/CastHeads.h"
#include "Film/Characters/FacePose.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"

#include <iterator>

// The cast in a row, and above them the singer in every expression.
namespace Avenger
{
namespace
{
using namespace Characters;

constexpr Expression shown[] = {Expression::OpenVowel,
                                Expression::MidVowel,
                                Expression::ClosedVowel,
                                Expression::RoundVowel,
                                Expression::PursedVowel,
                                Expression::Smile,
                                Expression::Concentration,
                                Expression::EyesClosed,
                                Expression::Snarl,
                                Expression::Scream};

constexpr auto spacing = 0.46f;
constexpr auto castHeight = 1.30f;
constexpr auto singerHeight = 2.05f;
constexpr auto singerDepth = -0.45f;

Vec3 castPlace(int index)
{
    return {(static_cast<float>(index) - 3.f) * spacing, castHeight, 0.f};
}

Vec3 singerPlace(int index)
{
    return {(static_cast<float>(index) - 4.5f) * spacing, singerHeight, singerDepth};
}

// Below the cast: what some of them wear in single shots, and the headphones'
// other ways of being worn.
Vector<HeadOptions> variants()
{
    auto all = Vector<HeadOptions> {};
    all.add(castHead(CastMember::Jordan, HeadVariant::Glasses));
    all.add(castHead(CastMember::Bassist, HeadVariant::Sunglasses));
    all.add(castHead(CastMember::Bassist, HeadVariant::SunglassesAndCable));
    all.add(castHead(CastMember::Guitarist, HeadVariant::Headphones));
    all.add(castHead(CastMember::Guitarist, HeadVariant::Headphones));
    all[3].headphoneWear = HeadphoneWear::OneEarOff;
    all[4].headphoneWear = HeadphoneWear::RoundNeck;
    all[4].hair = HairStyle::ShortSide;
    return all;
}

class HeadsGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        builder.add("Ground", makeFloor(9.f, 8.f), grey);
        builder.add("Backdrop", makeBox({9.f, 4.f, 0.05f}), grey, at({0.f, 2.f, -1.6f}));

        for (auto member: castMembers)
        {
            auto options = castHead(member);
            options.bust = true;
            cast.add(addHead(builder, options, at(castPlace(cast.size()))));
        }

        while (singers.size() < static_cast<int>(std::size(shown)))
        {
            auto options = castHead(CastMember::Vocalist);
            options.name += std::to_string(singers.size());
            options.bust = true;
            singers.add(addHead(builder, options, at(singerPlace(singers.size()))));
        }

        auto place = castPlace(1) + Vec3 {0.f, -0.72f, 0.35f};

        for (auto& options: variants())
        {
            options.name += "Variant" + std::to_string(cast.size());
            options.bust = true;
            cast.add(addHead(builder, options, at(place)));
            place.x += spacing;
        }

        builder.spot({.name = "Key", .colour = {1.f, 0.95f, 0.88f}, .intensity = 95.f, .size = 0.3f},
                     {-2.4f, 3.6f, 3.6f},
                     {0.f, 1.6f, -0.2f},
                     34.f,
                     48.f);
        builder.spot({.name = "Fill",
                      .colour = {0.82f, 0.9f, 1.f},
                      .intensity = 26.f,
                      .size = 0.6f,
                      .castsShadows = false},
                     {3.2f, 1.8f, 3.4f},
                     {0.f, 1.6f, -0.2f},
                     38.f,
                     52.f);
        builder.spot({.name = "Rim", .intensity = 45.f, .size = 0.4f, .castsShadows = false},
                     {2.6f, 3.6f, -1.4f},
                     {0.f, 1.6f, -0.2f},
                     50.f,
                     65.f);
        builder.setEnvironment({}, 0.45f);
    }

    void pose(double, StagePose& pose) const override
    {
        for (const auto& head: cast)
            applyFacePose(pose, head, {});

        for (int i = 0; i < singers.size(); ++i)
            applyFacePose(pose, singers[i], expression(shown[i]));
    }

private:
    Vector<HeadParts> cast;
    Vector<HeadParts> singers;
};

CameraPose wide(double)
{
    return {.eye = {0.f, 1.55f, 5.4f}, .target = {0.f, 1.36f, 0.f}, .fieldOfView = 29.f};
}

CameraPose castRow(double)
{
    return {.eye = {0.f, 1.42f, 4.4f}, .target = {0.f, 1.33f, 0.f}, .fieldOfView = 24.f};
}

CameraPose singerFront(double)
{
    auto head = singerPlace(0);
    return {.eye = head + Vec3 {0.03f, 0.05f, 0.85f},
            .target = head + Vec3 {0.f, 0.055f, 0.05f},
            .fieldOfView = 21.f};
}

// The scream at the row's end, from its open side.
CameraPose singerProfile(double)
{
    auto head = singerPlace(9);
    return {.eye = head + Vec3 {0.75f, -0.12f, 0.26f},
            .target = head + Vec3 {0.f, 0.035f, 0.035f},
            .fieldOfView = 22.f};
}

CameraPose singerMouth(double)
{
    auto head = singerPlace(0);
    return {.eye = head + Vec3 {0.10f, -0.02f, 0.60f},
            .target = head + Vec3 {0.f, -0.004f, 0.08f},
            .fieldOfView = 11.5f};
}

Look close()
{
    auto look = Look {};
    look.focus.aperture = 8.f;
    return look;
}
} // namespace

AVENGER_STAGE("characters/heads", HeadsGallery)
AVENGER_TAKE("characters/heads-wide", "characters/heads", wide, Look {})
AVENGER_TAKE("characters/heads-cast", "characters/heads", castRow, Look {})
AVENGER_TAKE("characters/heads-singer-front", "characters/heads", singerFront, close())
AVENGER_TAKE("characters/heads-singer-profile", "characters/heads", singerProfile, close())
AVENGER_TAKE("characters/heads-singer-mouth", "characters/heads", singerMouth, close())
} // namespace Avenger
