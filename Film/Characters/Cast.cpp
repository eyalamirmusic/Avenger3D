#include "Film/Characters/Cast.h"

#include "Film/Characters/CastPrints.h"

#include <stdexcept>
#include <string>

namespace Avenger::Characters
{
namespace
{
constexpr auto blackCotton = Vec3 {0.014f, 0.0145f, 0.016f};

// Denim's 0 comes out mid-blue; below it only the palest threads stay.
constexpr auto darkWash = -0.2f;

BodyShape shapeOf(CastMember member)
{
    switch (member)
    {
        case CastMember::Jordan:
            return {.height = 1.75f, .build = 0.12f, .shoulderWidth = 0.91f};
        case CastMember::Vocalist:
            return {.height = 1.78f, .build = 0.6f, .shoulderWidth = 0.94f};
        case CastMember::Keys:
            return {.height = 1.78f, .build = -0.6f, .shoulderWidth = 0.88f};
        case CastMember::Drummer:
            return {.height = 1.74f, .build = -0.1f, .shoulderWidth = 0.98f, .hipWidth = 0.96f};
        case CastMember::Guitarist:
            return {.height = 1.8f, .build = -0.25f, .shoulderWidth = 0.88f};
        case CastMember::Bassist:
            return {.height = 1.76f, .build = -0.35f, .shoulderWidth = 0.93f, .hipWidth = 0.96f};
        case CastMember::SecondMan:
            return {.height = 1.84f, .build = 0.75f, .shoulderWidth = 0.98f};
    }

    return {};
}

Vector<Outfit> jordanOutfits()
{
    auto brown = Outfit {};
    brown.shirt = {.colour = {0.066f, 0.045f, 0.031f}, .fit = 0.55f, .length = 0.08f, .neckline = 0.019f, .front = CastPrints::twigs(), .back = CastPrints::handwriting()};
    brown.trousers = {.cloth = TrouserCloth::Camouflage, .isShorts = true, .hasCargoPockets = true, .fit = 0.6f};
    brown.shoes = {.kind = ShoeKind::Sandals, .colour = {0.03f, 0.022f, 0.017f}, .socks = std::nullopt};
    return {brown};
}

Vector<Outfit> vocalistOutfits()
{
    auto green = Outfit {};
    green.shirt = {.colour = {0.235f, 0.315f, 0.165f}, .fit = 0.6f, .sleeve = 0.72f, .length = 0.095f, .front = CastPrints::comicCover()};
    green.trousers = {.wash = darkWash, .fit = 0.45f};
    green.shoes = {.kind = ShoeKind::Sandals, .colour = {0.025f, 0.02f, 0.017f}, .socks = std::nullopt};

    auto red = green;
    red.shirt.colour = {0.5f, 0.022f, 0.036f};
    red.shirt.front = CastPrints::smallMark();

    auto navy = green;
    navy.shirt.colour = {0.014f, 0.019f, 0.036f};
    navy.shirt.front = CastPrints::fourGlasses();
    return {green, red, navy};
}

Vector<Outfit> keysOutfits()
{
    auto blue = Outfit {};
    blue.shirt = {.colour = {0.035f, 0.054f, 0.155f}, .fit = 0.5f, .sleeve = 0.68f, .length = 0.085f, .front = CastPrints::fourFaces()};
    blue.trousers = {.cloth = TrouserCloth::Plain, .colour = {0.072f, 0.075f, 0.078f}, .fit = 0.35f};
    return {blue};
}

Vector<Outfit> drummerOutfits()
{
    auto black = Outfit {};
    black.shirt = {.colour = blackCotton, .fit = 0.4f, .sleeve = 0.62f, .front = CastPrints::slogan()};
    black.trousers = {.cloth = TrouserCloth::Plain, .colour = {0.013f, 0.013f, 0.015f}};
    black.shoes = {.colour = {0.12f, 0.12f, 0.125f}, .soleColour = {0.34f, 0.33f, 0.31f}};

    auto blue = Outfit {};
    blue.shirt = {.colour = {0.024f, 0.036f, 0.24f}, .fit = 0.35f, .sleeve = 0.6f};
    blue.trousers = {.cloth = TrouserCloth::Plain, .colour = {0.034f, 0.035f, 0.039f}};
    blue.shoes = {.colour = {0.5f, 0.48f, 0.43f}, .soleColour = {0.6f, 0.58f, 0.53f}};
    return {black, blue};
}

Vector<Outfit> guitaristOutfits()
{
    auto shorts = Outfit {};
    shorts.shirt = {.colour = blackCotton, .fit = 0.5f, .sleeve = 0.72f, .length = 0.09f, .front = CastPrints::lensEmblem()};
    shorts.trousers = {.isShorts = true, .hasCargoPockets = true, .wash = -0.02f, .fit = 0.5f};
    shorts.shoes = {.colour = {0.085f, 0.088f, 0.095f}, .hasBands = true};

    auto trousers = shorts;
    trousers.trousers = {.cloth = TrouserCloth::Plain, .hasCargoPockets = true, .colour = {0.036f, 0.041f, 0.052f}, .fit = 0.5f};

    auto tartan = shorts;
    tartan.shirt = {.colour = {0.018f, 0.045f, 0.25f}, .fit = 0.5f, .sleeve = 0.68f};
    tartan.trousers = {.cloth = TrouserCloth::Tartan, .isShorts = true, .fit = 0.5f};
    return {shorts, trousers, tartan};
}

Vector<Outfit> bassistOutfits()
{
    auto comic = Outfit {};
    comic.shirt = {.colour = blackCotton, .fit = 0.4f, .sleeve = 0.6f, .front = CastPrints::inkedFace()};
    comic.trousers = {.cloth = TrouserCloth::Plain, .colour = {0.017f, 0.017f, 0.02f}, .fit = 0.32f};
    comic.shoes = {.colour = {0.02f, 0.02f, 0.022f}, .soleColour = {0.03f, 0.03f, 0.03f}};
    return {comic};
}

Vector<Outfit> secondManOutfits()
{
    auto charcoal = Outfit {};
    charcoal.shirt = {.colour = {0.034f, 0.037f, 0.042f}, .fit = 0.6f, .sleeve = 0.72f, .length = 0.075f, .front = CastPrints::pennant()};
    charcoal.trousers = {.wash = darkWash, .fit = 0.5f};
    return {charcoal};
}

Vector<Outfit> clothesOf(CastMember member)
{
    switch (member)
    {
        case CastMember::Jordan:
            return jordanOutfits();
        case CastMember::Vocalist:
            return vocalistOutfits();
        case CastMember::Keys:
            return keysOutfits();
        case CastMember::Drummer:
            return drummerOutfits();
        case CastMember::Guitarist:
            return guitaristOutfits();
        case CastMember::Bassist:
            return bassistOutfits();
        case CastMember::SecondMan:
            return secondManOutfits();
    }

    return {};
}

// Hands belong to the build.
float fingersOf(CastMember member)
{
    switch (member)
    {
        case CastMember::Vocalist:
        case CastMember::SecondMan:
            return 1.1f;
        case CastMember::Drummer:
        case CastMember::Bassist:
            return 1.04f;
        case CastMember::Keys:
            return 0.93f;
        case CastMember::Jordan:
        case CastMember::Guitarist:
            break;
    }

    return 1.f;
}

[[noreturn]] void unknown(CastMember member, std::string_view what, std::string_view id)
{
    throw std::invalid_argument {std::string {castName(member)} + " has no "
                                 + std::string {what} + " \"" + std::string {id} + "\""};
}

CastOutfit outfitCalled(CastMember member, std::string_view id)
{
    for (const auto& outfit: outfitsOf(member))
        if (outfit.id == id)
            return outfit;

    unknown(member, "outfit", id);
}
} // namespace

Vector<CastOutfit> outfitsOf(CastMember member)
{
    switch (member)
    {
        case CastMember::Jordan:
            return {{"brown-print", 0, "headphones"}};
        case CastMember::Vocalist:
            return {{"green-check", 0, "headphones"},
                    {"red", 1, "headphones"},
                    {"navy", 2, "headphones"}};
        case CastMember::Keys:
            return {{"blue-print", 0, "none"}};
        case CastMember::Drummer:
            return {{"black-slogan", 0, "headphones"},
                    {"blue-plain", 1, "headphones"},
                    {"feet-only", 1, "headphones"}};
        case CastMember::Guitarist:
            return {{"emblem-shorts", 0, "headphones"},
                    {"emblem-long", 1, "none"},
                    {"blue-tartan", 2, "none"}};
        case CastMember::Bassist:
            return {{"green-comic", 0, "none"},
                    {"green-comic-cable", 0, "sunglasses-cable"}};
        case CastMember::SecondMan:
            return {{"charcoal-flag", 0, "none"}};
    }

    return {};
}

Vector<CastAccessories> accessoriesOf(CastMember member)
{
    auto usual = accessoriesOf(castHead(member));
    auto bare = usual;
    bare.headphones = HeadphoneStyle::None;
    bare.headphoneCable = HeadphoneCable::None;

    auto roundNeck = usual;
    roundNeck.headphoneWear = HeadphoneWear::RoundNeck;
    roundNeck.headphoneCable = HeadphoneCable::None;

    switch (member)
    {
        case CastMember::Jordan:
        {
            auto glasses = accessoriesOf(castHead(member, HeadVariant::Glasses));
            return {{"headphones", usual}, {"none", bare}, {"headphones-glasses", glasses}};
        }
        case CastMember::Vocalist:
        case CastMember::Drummer:
            return {{"headphones", usual}, {"none", bare}, {"round-neck", roundNeck}};
        case CastMember::Guitarist:
            return {{"headphones", accessoriesOf(castHead(member, HeadVariant::Headphones))},
                    {"none", bare}};
        case CastMember::Bassist:
            return {{"none", usual},
                    {"sunglasses", accessoriesOf(castHead(member, HeadVariant::Sunglasses))},
                    {"sunglasses-cable",
                     accessoriesOf(castHead(member, HeadVariant::SunglassesAndCable))}};
        case CastMember::Keys:
        case CastMember::SecondMan:
            break;
    }

    return {{"none", usual}};
}

FigureOptions castFigure(CastMember member)
{
    auto options = FigureOptions {.shape = shapeOf(member), .head = castHead(member)};
    options.outfits = clothesOf(member);
    options.fingerThickness = fingersOf(member);

    // The footage is often close to his hands, and they are lean.
    if (member == CastMember::Guitarist)
    {
        options.handBoniness = 0.7f;
        options.handVeins = 0.35f;
    }

    auto sets = accessoriesOf(member);
    const auto& first = sets[0].worn;
    options.head.glasses = first.glasses;
    options.head.headphones = first.headphones;
    options.head.headphoneWear = first.headphoneWear;
    options.head.headphoneCable = first.headphoneCable;
    options.head.cableRoundHead = first.cableRoundHead;

    for (int i = 1; i < sets.size(); ++i)
        options.head.moreAccessories.add(sets[i].worn);

    return options;
}

int outfitOf(CastMember member, std::string_view outfit)
{
    return outfitCalled(member, outfit).index;
}

int accessoryOf(CastMember member, std::string_view accessories)
{
    auto sets = accessoriesOf(member);

    for (int i = 0; i < sets.size(); ++i)
        if (sets[i].id == accessories)
            return i;

    unknown(member, "accessories", accessories);
}

void dress(FigurePose& pose,
           CastMember member,
           std::string_view outfit,
           std::string_view accessories)
{
    auto worn = outfitCalled(member, outfit);
    pose.outfit = worn.index;
    pose.accessories =
        accessoryOf(member, accessories.empty() ? worn.accessories : accessories);
}

void dress(StagePose& stage,
           const FigureParts& figure,
           CastMember member,
           std::string_view outfit,
           std::string_view accessories)
{
    auto pose = FigurePose {};
    dress(pose, member, outfit, accessories);
    showOutfit(stage, figure, pose.outfit);
    showAccessories(stage, figure, pose.accessories);
}
} // namespace Avenger::Characters
