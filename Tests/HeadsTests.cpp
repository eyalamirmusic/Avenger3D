#include "Film/Characters/CastHeads.h"
#include "Film/Characters/FacePose.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
// With hair, glasses, headphones and cable. The brief's aim was about 60,000.
constexpr auto triangleBudget = 90000;

bool isClose(const Vec3& a, const Vec3& b)
{
    return length(a - b) < 1e-5f;
}

int hairTriangles(StageBuilder& builder)
{
    auto count = 0;

    for (const auto& mesh: builder.getModel().meshes)
        if (mesh.name.starts_with("Hair") || mesh.name == "Ringlets")
            count += Shapes::triangleCount(mesh.primitives[0]);

    return count;
}

const EACPModels::Primitive& meshOf(const StageBuilder& builder, NodeHandle node)
{
    const auto& model = const_cast<StageBuilder&>(builder).getModel();
    return model.meshes[model.nodes[node.index].meshIndex].primitives[0];
}

// Where a vertex of a morphed mesh is with these weights.
Vec3 morphed(const EACPModels::Primitive& mesh, int vertex, const Vector<float>& weights)
{
    auto result = mesh.vertices[vertex].position;

    for (int i = 0; i < mesh.morphTargets.size() && i < weights.size(); ++i)
        result += mesh.morphTargets[i].positions[vertex] * weights[i];

    return result;
}
} // namespace

auto everyoneHasAHead = test("Heads/castBuildsUnderBudget") = []
{
    for (auto member: castMembers)
    {
        auto builder = StageBuilder {};
        auto parts = addHead(builder, castHead(member));
        check(parts.root.isValid());
        check(parts.jaw.isValid());
        check(parts.eyes[0].isValid() && parts.eyes[1].isValid());
        check(!parts.lowerFace.empty());
        check(!parts.upperFace[0].empty() && !parts.upperFace[1].empty());
        check(!parts.bust.isValid());
        std::printf("%s: %d triangles, %d of them hair\n",
                    castName(member),
                    parts.triangles,
                    hairTriangles(builder));
        check(parts.triangles > 20000);
        check(parts.triangles < triangleBudget);
    }
};

// His eyes and glasses show under the fringe. Beside them it may hang lower, and
// so may single stray hairs.
auto fringeIsHigh = test("Heads/singersFringeStaysOffHisEyes") = []
{
    auto builder = StageBuilder {};
    addHead(builder, castHead(CastMember::Vocalist));
    auto lowest = 1.f;

    for (const auto& mesh: builder.getModel().meshes)
        if (mesh.name == "HairLocks")
            for (const auto& vertex: mesh.primitives[0].vertices)
                if (vertex.position.z > 0.05f && std::abs(vertex.position.x) < 0.048f)
                    lowest = std::min(lowest, vertex.position.y);

    std::printf("Vocalist: fringe down to %f\n", static_cast<double>(lowest));
    check(lowest > 0.08f);
    check(lowest < 0.13f);
};

// As in the footage: wide and shallow, thin, and all but touching his brows,
// without going into them.
auto fineGlasses = test("Heads/singersGlassesSitCloseToHisFace") = []
{
    auto builder = StageBuilder {};
    auto options = castHead(CastMember::Vocalist);
    addHead(builder, options);
    auto surface = HeadSurface {options.shape, options.age};
    auto rims = 0;

    for (const auto& mesh: builder.getModel().meshes)
        if (mesh.name == "EyewearRim")
        {
            ++rims;
            auto low = Vec3 {1.f, 1.f, 1.f};
            auto high = Vec3 {-1.f, -1.f, -1.f};
            auto nearest = 1.f;
            const auto& vertices = mesh.primitives[0].vertices;

            for (const auto& vertex: vertices)
            {
                const auto& place = vertex.position;
                low = {std::min(low.x, place.x), std::min(low.y, place.y), 0.f};
                high = {std::max(high.x, place.x), std::max(high.y, place.y), 0.f};
            }

            // Spots of a sculpted face are not where their numbers say.
            for (auto x = low.x; x < high.x; x += 0.0015f)
                for (auto y = 0.045f; y < 0.088f; y += 0.0015f)
                {
                    auto skin = surface.point(surface.spotAt(x, y));

                    for (const auto& vertex: vertices)
                        if (std::hypot(vertex.position.x - skin.x, vertex.position.y - skin.y)
                            < 0.001f)
                            nearest = std::min(nearest, vertex.position.z - skin.z);
                }

            std::printf("Singer's lens: %.1f x %.1f mm, %.2f mm from the skin\n",
                        1000. * static_cast<double>(high.x - low.x),
                        1000. * static_cast<double>(high.y - low.y),
                        1000. * static_cast<double>(nearest));
            check(high.x - low.x > 0.048f && high.x - low.x < 0.054f);
            check(high.y - low.y > 0.024f && high.y - low.y < 0.029f);
            check(nearest > 0.f && nearest < 0.004f);
        }

    check(rims == 2);
};

// The second man's hair is thrown back: nothing down to his brows, and long to
// his nape.
auto tossedHairIsOffTheFace = test("Heads/secondMansHairStaysOffHisFace") = []
{
    auto builder = StageBuilder {};
    addHead(builder, castHead(CastMember::SecondMan));
    auto lowestInFront = 1.f;
    auto lowestBehind = 1.f;

    for (const auto& mesh: builder.getModel().meshes)
        if (mesh.name == "HairLocks")
            for (const auto& vertex: mesh.primitives[0].vertices)
            {
                const auto& place = vertex.position;

                if (place.z > 0.05f && std::abs(place.x) < 0.04f)
                    lowestInFront = std::min(lowestInFront, place.y);

                if (place.z < -0.04f)
                    lowestBehind = std::min(lowestBehind, place.y);
            }

    std::printf("SecondMan: hair down to %f in front, %f behind\n",
                static_cast<double>(lowestInFront),
                static_cast<double>(lowestBehind));
    check(lowestInFront > 0.09f);
    check(lowestBehind < 0.f);
};

auto variantsWear = test("Heads/variantsWearWhatTheyShould") = []
{
    auto worn = [](CastMember member, HeadVariant variant)
    {
        auto builder = StageBuilder {};
        return addHead(builder, castHead(member, variant));
    };
    auto usual = HeadVariant::Usual;
    check(worn(CastMember::Vocalist, usual).glasses.isValid());
    check(worn(CastMember::Vocalist, usual).headphones.isValid());
    check(!worn(CastMember::Bassist, usual).glasses.isValid());
    check(worn(CastMember::Bassist, HeadVariant::SunglassesAndCable).glasses.isValid());
    check(!worn(CastMember::Jordan, HeadVariant::NoHeadphones).headphones.isValid());
    check(worn(CastMember::Jordan, HeadVariant::Glasses).glasses.isValid());
    check(worn(CastMember::Guitarist, HeadVariant::Headphones).cups[1].isValid());
};

auto headSize = test("Heads/skinHasTheStatedSize") = []
{
    auto builder = StageBuilder {};
    auto options = HeadOptions {};
    options.hair = HairStyle::Bald;
    auto parts = addHead(builder, options);
    auto low = Vec3 {1.f, 1.f, 1.f};
    auto high = low * -1.f;
    auto skins = Vector<NodeHandle> {};
    skins.add(parts.lowerFace[0]);
    skins.add(parts.upperFace[0][0]);
    skins.add(parts.upperFace[1][0]);
    auto rest = Vector<float> {};
    rest.add(1.f);

    for (auto node: skins)
    {
        const auto& mesh = meshOf(builder, node);

        for (int i = 0; i < mesh.vertices.size(); ++i)
        {
            auto point = morphed(mesh, i, rest);
            low = min(low, point);
            high = max(high, point);
        }
    }

    check(std::abs(high.y - 0.185f) < 0.003f);
    check(std::abs(low.y + 0.070f) < 0.003f);
    check(std::abs(high.x + low.x) < 0.001f);
    check(high.x > 0.070f && high.x < 0.085f);
    check(high.z > 0.105f && high.z < 0.122f);
};

// The renderer adds at most eight targets to a mesh.
auto fewTargets = test("Heads/noMeshHasMoreTargetsThanTheRendererAdds") = []
{
    check(targetShapes(FaceRegion::Lower).size() <= 8);
    check(targetShapes(FaceRegion::Upper).size() <= 8);
};

// The face is three meshes: where they meet, every shape must move them alike.
auto noCracks = test("Heads/facesPartsStayTogether") = []
{
    auto surface = HeadSurface {HeadShape {}};
    auto place = [&](float x, float height, const FaceShape& face)
    { return surface.point(surface.spotAt(x, height), face); };

    for (auto x = -0.06f; x <= 0.06f; x += 0.005f)
    {
        auto rest = place(x, HeadSurface::faceSplit, {});

        for (auto face: {FaceShape {.jaw = 1.f},
                         FaceShape {.wide = 1.f},
                         FaceShape {.round = 1.f},
                         FaceShape {.drop = 1.f},
                         FaceShape {.browUp = 1.f},
                         FaceShape {.browDown = 1.f},
                         FaceShape {.blink = 1.f}})
            check(isClose(place(x, HeadSurface::faceSplit, face), rest));
    }

    for (auto height = 0.05f; height < 0.18f; height += 0.005f)
        for (auto face: {FaceShape {.browUp = 1.f}, FaceShape {.browDown = 1.f}})
            check(isClose(place(0.f, height, face), place(0.f, height, {})));
};

auto mouthOpens = test("Heads/jawOpensTheMouth") = []
{
    auto surface = HeadSurface {HeadShape {}};
    auto spot = surface.spotAt(0.f, HeadSurface::mouthLine);
    auto gap = [&](const FaceShape& face)
    {
        auto lower = spot;
        lower.isUpper = false;
        return surface.point(spot, face).y - surface.point(lower, face).y;
    };
    check(std::abs(gap({})) < 1e-5f);
    check(gap({.jaw = 1.f}) > 0.03f);
    check(gap({.drop = 1.f}) > 0.004f);
};

// Or there is a hole in the cheek to look through.
auto cornersClosed = test("Heads/lipsMeetAtTheCornersInEveryShape") = []
{
    auto surface = HeadSurface {HeadShape {}};

    for (auto x: {surface.mouthHalfWidth(), surface.mouthHalfWidth() + 0.001f})
        for (auto side: {-1.f, 1.f})
            for (const auto& face: targetShapes(FaceRegion::Lower))
            {
                auto upper = surface.spotAt(side * (x + 1e-5f), HeadSurface::mouthLine);
                auto lower = upper;
                lower.isUpper = false;
                check(isClose(surface.point(upper, face), surface.point(lower, face)));
            }
};

// The singer's own nose and mouth are held to the same: no cracks, no holes.
auto singerHoldsTogether = test("Heads/singersNoseAndMouthStayClosed") = []
{
    auto surface = HeadSurface {castHead(CastMember::Vocalist).shape};

    for (auto side: {-1.f, 1.f})
        for (const auto& face: targetShapes(FaceRegion::Lower, true))
        {
            // His cage is one mesh there, and is asked a little above and below
            // the line: right in the corner that is on two lips already.
            auto x = side * (surface.mouthHalfWidth() + 0.001f);
            auto upper = surface.spotAt(x, HeadSurface::mouthLine);
            auto lower = upper;
            lower.isUpper = false;

            // The skin stretches tenfold between the two as the jaw drops.
            auto apart = length(surface.point(upper, face) - surface.point(lower, face));
            check(apart < 0.0005f);
        }

    for (auto x = -0.06f; x <= 0.06f; x += 0.005f)
        for (const auto& face: {FaceShape {.jaw = 1.f},
                                FaceShape {.wide = 1.f},
                                FaceShape {.round = 1.f},
                                FaceShape {.drop = 1.f}})
        {
            auto spot = surface.spotAt(x, HeadSurface::faceSplit);
            check(isClose(surface.point(spot, face), surface.point(spot)));
        }
};

auto teethShow = test("Heads/upperTeethBaresTheTeethAsTheJawDrops") = []
{
    auto rise = [](float upperTeeth)
    {
        auto surface = HeadSurface {HeadShape {.upperTeeth = upperTeeth}};
        auto spot = surface.spotAt(0.f, HeadSurface::mouthLine);
        return surface.point(spot, {.jaw = 0.7f}).y - surface.point(spot).y;
    };
    check(rise(1.f) > 0.005f);
    check(rise(1.f) > rise(0.f) + 0.003f);
};

auto lidsCover =test("Heads/lidsStayOutsideTheEyeball") = []
{
    auto surface = HeadSurface {HeadShape {}};
    auto centre = surface.eyeCentre(0);

    for (auto blink: {0.f, 0.5f, 1.f})
        for (auto x = -0.008f; x <= 0.008f; x += 0.002f)
            for (auto y = -0.006f; y <= 0.006f; y += 0.002f)
            {
                auto spot = surface.spotAt(centre.x + x, HeadSurface::eyeLine + y);
                auto far = length(surface.point(spot, {.blink = blink}) - centre);
                check(far > surface.eyeRadius());
            }
};

// The fold above the upper lid is cut into it. The white behind it is sunk by
// 0.8 mm there (Eye.cpp), so the fold may just touch the eye's full radius.
auto creaseIsShallow = test("Heads/lidCreaseStaysOutsideTheEyeball") = []
{
    for (auto member: {CastMember::Vocalist, CastMember::Keys, CastMember::Jordan})
    {
        auto surface = HeadSurface {castHead(member).shape};
        auto centre = surface.eyeCentre(0);
        auto nearest = 1.f;

        for (auto blink: {0.f, 0.5f, 1.f})
            for (auto x = -0.006f; x <= 0.006f; x += 0.001f)
                for (auto y = 0.0005f; y <= 0.0100f; y += 0.0005f)
                {
                    auto spot = surface.spotAt(centre.x + x, HeadSurface::eyeLine + y);
                    auto far = length(surface.point(spot, {.blink = blink}) - centre);
                    nearest = std::min(nearest, far - surface.eyeRadius());
                }

        std::printf("lid %f outside the eye\n", static_cast<double>(nearest));
        check(nearest > -0.0002f);
    }
};

// A shout has the brows down over open eyes; half-shut lids look sleepy.
auto shoutGlares = test("Heads/strongExpressionsKeepTheEyesOpen") = []
{
    for (auto name: {Expression::Scream,
                     Expression::Snarl,
                     Expression::Concentration,
                     Expression::Stare,
                     Expression::Strain})
    {
        auto face = expression(name);
        check(face.lids[0] < 0.3f && face.lids[1] < 0.3f);
        check(face.brows[0] < 0.f && face.brows[1] < 0.f);
    }
};

auto posesBlend = test("Heads/posesBlendAndApply") = []
{
    auto half = blend({}, expression(Expression::Scream), 0.5f);
    check(std::abs(half.jawOpen - 0.5f) < 1e-5f);
    check(singing(Expression::OpenVowel, 0.f).jawOpen
          < singing(Expression::OpenVowel, 1.f).jawOpen);
    check(blinkAt(-1.0) == 0.f && blinkAt(0.09) > 0.9f && blinkAt(1.0) == 0.f);

    auto builder = StageBuilder {};
    auto parts = addHead(builder, castHead(CastMember::Vocalist));
    auto pose = StagePose {builder.getModel()};
    applyFacePose(pose, parts, expression(Expression::Scream));
    const auto& weights = pose.getPose().weights[parts.lowerFace[0].index];
    check(weights.size() == 8);
    check(weights[0] == 1.f && weights[1] == 1.f);
    check(weights[7] == 0.f);

    applyFacePose(pose, parts, added({.jawOpen = 0.5f}, expression(Expression::Strain)));
    check(weights[1] == 0.5f);

    // His lower face is sculpted: part of a smile and a wide mouth instead.
    check(weights[7] == 0.f && weights[2] > 0.3f && weights[4] > 0.25f);
    applyFacePose(pose, parts, {.teethBared = 0.8f});
    check(weights[7] == 0.8f && weights[2] == 0.f);

    applyFacePose(pose, parts, expression(Expression::Strain));
    check(pose.getPose().weights[parts.upperFace[0][0].index][7] == 1.f);
};

// Both halves of the upper face have it at one strength, but side by side.
auto strainShows = test("Heads/strainKnitsTheBrowsAndLiftsTheCheeks") = []
{
    auto surface = HeadSurface {HeadShape {}};
    auto moved = [&](float x, float height)
    {
        auto spot = surface.spotAt(x, height);
        return surface.point(spot, {.strain = 1.f}) - surface.point(spot);
    };
    check(moved(0.012f, 0.092f).y < -0.001f && moved(-0.012f, 0.092f).y < -0.001f);
    check(moved(0.012f, 0.092f).x < -0.0005f && moved(-0.012f, 0.092f).x > 0.0005f);
    check(moved(0.037f, 0.033f).y > 0.003f && moved(-0.037f, 0.033f).y > 0.003f);

    for (auto height = 0.05f; height < 0.18f; height += 0.005f)
        check(std::abs(moved(0.f, height).x) < 1e-6f);
};
