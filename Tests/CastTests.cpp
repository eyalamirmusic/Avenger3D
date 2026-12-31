#include "Film/Characters/Cast.h"
#include "Film/Characters/CastPrints.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
struct Person
{
    explicit Person(CastMember who)
        : member(who)
        , parts(addFigure(builder, castFigure(who)))
    {
    }

    int triangles() const
    {
        const auto& model = builder.getModel();
        auto count = 0;

        for (const auto& node: model.nodes)
            if (node.meshIndex >= 0)
                count += Shapes::triangleCount(model.meshes[node.meshIndex].primitives[0]);

        return count;
    }

    // Hidden nodes are a speck far below the floor.
    static bool shows(const StagePose& stage, NodeHandle node)
    {
        auto placed = stage.evaluate().worldMatrixOf(node.index).decompose();
        return placed.translation.y > -100.f;
    }

    CastMember member;
    mutable StageBuilder builder;
    FigureParts parts;
};

const Person& person(CastMember member)
{
    static auto made = std::map<CastMember, std::unique_ptr<Person>> {};
    auto& entry = made[member];

    if (!entry)
    {
        auto start = std::chrono::steady_clock::now();
        entry = std::make_unique<Person>(member);
        auto took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start);
        std::printf("%s: %d triangles, %d outfits, %.2f s\n",
                    castName(member),
                    entry->triangles(),
                    static_cast<int>(entry->parts.body.outfits.size()),
                    took.count());
    }

    return *entry;
}

// 225,000 for a figure in one outfit, which the second man's hair and beard
// need, and 60,000 for every other.
auto castBuilds = test("Cast/everyMemberBuildsWithinBudget") = []
{
    for (auto member: castMembers)
    {
        const auto& made = person(member);
        auto outfits = static_cast<int>(made.parts.body.outfits.size());
        check(outfits == castFigure(member).outfits.size());
        check(made.triangles() < 225000 + 60000 * (outfits - 1));
    }
};

auto castNames = test("Cast/everyNameResolves") = []
{
    for (auto member: castMembers)
    {
        const auto& parts = person(member).parts;
        auto numbers = std::set<int> {};
        auto names = std::set<std::string_view> {};

        for (const auto& outfit: outfitsOf(member))
        {
            check(outfitOf(member, outfit.id) == outfit.index);
            check(outfit.index >= 0 && outfit.index < static_cast<int>(parts.body.outfits.size()));
            numbers.insert(outfit.index);
            names.insert(outfit.id);

            auto pose = FigurePose {};
            dress(pose, member, outfit.id);
            check(pose.outfit == outfit.index);
            check(pose.accessories == accessoryOf(member, outfit.accessories));
        }

        check(static_cast<int>(numbers.size()) == static_cast<int>(parts.body.outfits.size()));
        check(static_cast<int>(names.size()) == static_cast<int>(outfitsOf(member).size()));

        auto sets = accessoriesOf(member);
        check(sets.size() == parts.head.accessories.size());

        for (int i = 0; i < sets.size(); ++i)
        {
            auto pose = FigurePose {};
            dress(pose, member, outfitsOf(member)[0].id, sets[i].id);
            check(pose.accessories == i);
        }
    }
};

auto castUnknown = test("Cast/unknownNamesThrow") = []
{
    auto throws = [](auto&& call)
    {
        try
        {
            call();
        }
        catch (const std::invalid_argument&)
        {
            return true;
        }

        return false;
    };

    check(throws([] { outfitOf(CastMember::Keys, "red"); }));
    check(throws([] { accessoryOf(CastMember::Keys, "headphones"); }));
};

auto castOneOutfit = test("Cast/exactlyOneOutfitShows") = []
{
    for (auto member: castMembers)
    {
        const auto& made = person(member);
        const auto& outfits = made.parts.body.outfits;

        for (const auto& named: outfitsOf(member))
        {
            auto pose = standAt(made.parts, {});
            dress(pose, member, named.id);
            auto stage = StagePose {made.builder.getModel()};
            applyFigurePose(stage, made.parts, pose);

            auto worn = std::set<int> {};

            for (auto node: outfits[named.index])
            {
                worn.insert(node.index);
                check(made.shows(stage, node));
            }

            for (const auto& outfit: outfits)
                for (auto node: outfit)
                    if (!worn.contains(node.index))
                        check(!made.shows(stage, node));
        }
    }
};

auto castAccessories = test("Cast/accessoriesShowByName") = []
{
    const auto& bassist = person(CastMember::Bassist);
    auto stage = StagePose {bassist.builder.getModel()};
    applyFigurePose(stage, bassist.parts, standAt(bassist.parts, {}));
    const auto& sets = bassist.parts.head.accessories;
    check(!bassist.shows(stage, sets[1].glasses));

    dress(stage, bassist.parts, CastMember::Bassist, "green-comic-cable");
    check(bassist.shows(stage, sets[2].glasses) && bassist.shows(stage, sets[2].cable));

    dress(stage, bassist.parts, CastMember::Bassist, "green-comic");
    check(!bassist.shows(stage, sets[2].glasses) && !bassist.shows(stage, sets[2].cable));
};

auto castHeights = test("Cast/buildsDiffer") = []
{
    auto shape = [](CastMember member) { return castFigure(member).shape; };
    check(shape(CastMember::SecondMan).height > shape(CastMember::Guitarist).height);
    check(shape(CastMember::Guitarist).height > shape(CastMember::Vocalist).height);
    check(shape(CastMember::Vocalist).height > shape(CastMember::Drummer).height);
    check(shape(CastMember::Vocalist).build > shape(CastMember::Jordan).build);
    check(shape(CastMember::Jordan).build > shape(CastMember::Guitarist).build);
    check(shape(CastMember::Guitarist).build > shape(CastMember::Keys).build);
};

// A print keeps its picture's proportions, and leaves the shirt to be seen
// unless it is a full rectangle. AVENGER3D_CANVAS_DUMP writes them out.
auto castPrints = test("Cast/printsKeepTheirProportions") = []
{
    struct Named
    {
        const char* name;
        ShirtPrint print;
    };

    const Named prints[] = {{"slogan", CastPrints::slogan()},
                            {"fourFaces", CastPrints::fourFaces()},
                            {"twigs", CastPrints::twigs()},
                            {"handwriting", CastPrints::handwriting()},
                            {"lensEmblem", CastPrints::lensEmblem()},
                            {"inkedFace", CastPrints::inkedFace()},
                            {"pennant", CastPrints::pennant()},
                            {"comicCover", CastPrints::comicCover()},
                            {"fourGlasses", CastPrints::fourGlasses()},
                            {"smallMark", CastPrints::smallMark()}};

    for (const auto& [name, print]: prints)
    {
        auto drawn = print.picture.getWidth() / print.picture.getHeight();
        auto worn = print.size.x / print.size.y;
        check(std::abs(drawn / worn - 1.f) < 0.03f);

        auto middleInk = 0;

        for (int y = 0; y < print.picture.getPixelHeight(); y += 8)
            for (int x = 0; x < print.picture.getPixelWidth(); x += 8)
                middleInk += print.picture.getPixel(x, y).a > 0.5f ? 1 : 0;

        check(middleInk > 40);

        if (const auto* folder = std::getenv("AVENGER3D_CANVAS_DUMP"))
            savePng(print.picture, std::string {folder} + "/print-" + name + ".png");
    }
};
} // namespace
