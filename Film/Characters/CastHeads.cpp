#include "Film/Characters/CastHeads.h"

namespace Avenger::Characters
{
namespace
{
constexpr auto black = Vec3 {0.012f, 0.010f, 0.009f};
constexpr auto darkBrown = Vec3 {0.040f, 0.022f, 0.012f};

HeadOptions jordan()
{
    auto head = HeadOptions {};
    head.shape = {.width = 0.97f,
                  .jaw = 0.97f,
                  .chin = 1.1f,
                  .forehead = 1.06f,
                  .cheeks = 0.3f,
                  .underChin = 0.25f,
                  .noseLength = 1.12f,
                  .noseWidth = 1.08f,
                  .noseBump = 0.45f,
                  .ears = 1.1f,
                  .lips = 0.72f,
                  .eyes = 0.94f,
                  .browRidge = 1.35f,
                  .occiput = 1.f};
    head.strongNeck = true;
    head.skinTone = {0.55f, 0.265f, 0.138f};
    head.skinShine = 0.7f;
    head.eyeColour = {0.11f, 0.13f, 0.14f};
    head.hairColour = {0.20f, 0.18f, 0.16f};
    head.beardColour = {0.47f, 0.45f, 0.41f};
    head.browColour = {0.16f, 0.12f, 0.09f};
    head.browWeight = 0.6f;
    head.age = 0.9f;
    head.hair = HairStyle::Bald;
    head.facialHair = FacialHair::LongGoatee;
    head.headphones = HeadphoneStyle::AllBlack;
    head.headphoneCable = HeadphoneCable::LeftCup;
    return head;
}

HeadOptions vocalist()
{
    auto head = HeadOptions {};
    head.shape = {.width = 1.05f,
                  .jaw = 1.045f,
                  .chin = 0.9f,
                  .cheeks = 0.75f,
                  .underChin = 0.65f,
                  .noseLength = 1.f,
                  .noseWidth = 1.08f,
                  .noseBump = 0.05f,
                  .lips = 0.66f,
                  .mouthWidth = 1.04f,
                  .eyes = 0.95f,
                  .browRidge = 1.15f,
                  .softness = 1.f,
                  .noseSoftness = 1.f,
                  .folds = 1.f,
                  .upperTeeth = 1.f,
                  .openCorners = 1.f,
                  .crooked = 0.6f,
                  .heavyLids = 0.9f,
                  .lowBrows = 1.f,
                  .tongueGroove = 0.15f,
                  .noseWings = 1.06f,
                  .nostrils = 1.15f,
                  .upperLip = 1.3f,
                  .lowerLip = 1.5f,
                  .lipBow = 1.5f,
                  .sculpted = true};
    head.eyeColour = {0.022f, 0.012f, 0.007f};
    head.lashes = 0.55f;
    head.eyeWhite = 0.5f;
    head.deepEyes = 1.f;
    head.sparseBrows = 0.7f;
    head.lipRed = 0.75f;
    head.skinTone = {0.48f, 0.320f, 0.232f};
    head.skinShine = 0.12f;
    head.blush = 0.5f;
    head.hairColour = black;
    head.beardColour = black;
    head.browColour = {0.052f, 0.038f, 0.029f};
    head.browWeight = 1.35f;
    head.age = 0.05f;
    head.hair = HairStyle::SideFringe;
    head.facialHair = FacialHair::Stubble;
    head.glasses = GlassesStyle::FineMetal;
    head.headphones = HeadphoneStyle::SilverRing;
    head.headphoneCable = HeadphoneCable::RightCupBareWires;
    head.cheekMoles = true;
    return head;
}

HeadOptions keys()
{
    auto head = HeadOptions {};
    head.shape = {.width = 0.98f,
                  .jaw = 0.98f,
                  .chin = 1.05f,
                  .cheeks = 0.5f,
                  .noseLength = 1.1f,
                  .noseWidth = 1.05f,
                  .noseBump = 0.35f,
                  .mouthWidth = 1.08f,
                  .eyes = 1.05f,
                  .lowBrows = 0.5f};
    head.skinTone = {0.46f, 0.295f, 0.168f};
    head.hairColour = {0.044f, 0.031f, 0.023f};
    head.beardColour = darkBrown;
    head.browColour = black;
    head.browWeight = 2.2f;
    head.hair = HairStyle::BigCurls;
    head.facialHair = FacialHair::Stubble;
    return head;
}

HeadOptions drummer()
{
    auto head = HeadOptions {};
    head.shape = {.width = 0.98f,
                  .jaw = 1.05f,
                  .chin = 1.2f,
                  .cheeks = 0.15f,
                  .underChin = 0.1f,
                  .noseLength = 1.1f,
                  .noseWidth = 1.1f,
                  .ears = 1.05f,
                  .lips = 0.85f,
                  .eyes = 0.96f,
                  .browRidge = 1.4f};
    head.skinTone = {0.42f, 0.234f, 0.104f};
    head.skinShine = 0.65f;
    head.hairColour = black;
    head.beardColour = black;
    head.browColour = darkBrown;
    head.browWeight = 0.9f;
    head.age = 0.7f;
    head.hair = HairStyle::Shaved;
    head.facialHair = FacialHair::Stubble;
    head.headphones = HeadphoneStyle::SilverRing;
    head.headphoneCable = HeadphoneCable::LeftCup;
    return head;
}

HeadOptions guitarist()
{
    auto head = HeadOptions {};
    head.shape = {.width = 0.96f,
                  .jaw = 0.95f,
                  .cheeks = 0.35f,
                  .underChin = 0.1f,
                  .noseLength = 1.02f,
                  .noseWidth = 0.95f,
                  .eyes = 1.05f};
    head.skinTone = {0.52f, 0.385f, 0.265f};
    head.hairColour = black;
    head.beardColour = black;
    head.browColour = black;
    head.browWeight = 1.2f;
    head.age = 0.05f;
    head.hair = HairStyle::ShortThick;
    head.facialHair = FacialHair::ShortBeard;
    head.earStud = true;
    return head;
}

HeadOptions bassist()
{
    auto head = HeadOptions {};
    head.shape = {.width = 0.96f,
                  .jaw = 1.02f,
                  .chin = 1.1f,
                  .cheeks = 0.3f,
                  .underChin = 0.1f,
                  .noseLength = 1.08f,
                  .noseWidth = 1.1f,
                  .noseBump = 0.4f,
                  .lips = 1.15f};
    head.skinTone = {0.38f, 0.240f, 0.138f};
    head.hairColour = black;
    head.beardColour = black;
    head.browColour = black;
    head.browWeight = 1.3f;
    head.hair = HairStyle::Buzz;
    head.facialHair = FacialHair::HeavyStubble;
    return head;
}

HeadOptions secondMan()
{
    auto head = HeadOptions {};
    head.shape = {.width = 1.05f,
                  .jaw = 1.08f,
                  .cheeks = 0.85f,
                  .underChin = 0.5f,
                  .noseWidth = 1.15f};
    head.skinTone = {0.52f, 0.310f, 0.210f};
    head.hairColour = black;
    head.beardColour = black;
    head.browColour = black;
    head.browWeight = 1.3f;
    head.hair = HairStyle::Shaggy;
    head.facialHair = FacialHair::FullBeard;
    head.glasses = GlassesStyle::ThinRectangular;
    return head;
}

HeadOptions usualHead(CastMember member)
{
    switch (member)
    {
        case CastMember::Jordan:
            return jordan();
        case CastMember::Vocalist:
            return vocalist();
        case CastMember::Keys:
            return keys();
        case CastMember::Drummer:
            return drummer();
        case CastMember::Guitarist:
            return guitarist();
        case CastMember::Bassist:
            return bassist();
        case CastMember::SecondMan:
            return secondMan();
    }

    return {};
}
} // namespace

const char* castName(CastMember member)
{
    static constexpr const char* names[] = {
        "Jordan", "Vocalist", "Keys", "Drummer", "Guitarist", "Bassist", "SecondMan"};
    return names[static_cast<int>(member)];
}

HeadOptions castHead(CastMember member, HeadVariant variant)
{
    auto head = usualHead(member);
    head.name = std::string {castName(member)} + "Head";

    switch (variant)
    {
        case HeadVariant::Usual:
            break;
        case HeadVariant::NoHeadphones:
            head.headphones = HeadphoneStyle::None;
            break;
        case HeadVariant::Headphones:
            if (head.headphones == HeadphoneStyle::None)
                head.headphones = HeadphoneStyle::AllBlack;
            break;
        case HeadVariant::Glasses:
            if (head.glasses == GlassesStyle::None)
                head.glasses = GlassesStyle::BlackFrame;
            break;
        case HeadVariant::Sunglasses:
            head.glasses = GlassesStyle::Wraparound;
            break;
        case HeadVariant::SunglassesAndCable:
            head.glasses = GlassesStyle::Wraparound;
            head.cableRoundHead = true;
            break;
    }

    return head;
}
} // namespace Avenger::Characters
