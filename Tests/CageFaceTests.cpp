#include "Film/Characters/CageFace.h"
#include "Film/Characters/CastHeads.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
constexpr auto cageTriangleBudget = 40000;

// His head as it would be without the cage.
const HeadSurface& singer()
{
    static const auto surface = []
    {
        auto shape = castHead(CastMember::Vocalist).shape;
        shape.sculpted = false;
        return HeadSurface {shape};
    }();
    return surface;
}

const HeadSurface& sculpted()
{
    static const auto surface = []
    {
        auto shape = castHead(CastMember::Vocalist).shape;
        shape.sculpted = true;
        return HeadSurface {shape};
    }();
    return surface;
}

const Primitive& cageFace(bool isOpen)
{
    static const auto rest = makeCageFace(singer(), {.open = 0.f});
    static const auto open = makeCageFace(singer(), {.open = 1.f});
    return isOpen ? open : rest;
}

// How often each directed edge is used.
std::map<std::pair<int, int>, int> directedEdges(const Primitive& mesh)
{
    auto edges = std::map<std::pair<int, int>, int> {};

    for (int i = 0; i < mesh.indices.size(); i += 3)
        for (auto side: {0, 1, 2})
            ++edges[{static_cast<int>(mesh.indices[i + side]),
                     static_cast<int>(mesh.indices[i + (side + 1) % 3])}];

    return edges;
}
} // namespace

auto cageIsOneSkin = test("CageFace/isClosedButForTheEyesAndNeck") = []
{
    auto edges = directedEdges(cageFace(false));
    auto next = std::map<int, int> {};

    for (const auto& [edge, uses]: edges)
    {
        // Twice in one direction: two neighbours that face opposite ways.
        check(uses == 1);

        if (!edges.contains({edge.second, edge.first}))
            next[edge.first] = edge.second;
    }

    // The borders' loops: behind each eye's lids, and the neck.
    auto loops = 0;

    while (!next.empty())
    {
        ++loops;
        auto at = next.begin()->first;

        for (auto found = next.find(at); found != next.end(); found = next.find(at))
        {
            at = found->second;
            next.erase(found);
        }
    }

    check(loops == 3);
};

auto cageFacesOut = test("CageFace/hasNoFlippedFaces") = []
{
    for (auto isOpen: {false, true})
    {
        const auto& mesh = cageFace(isOpen);
        check(Shapes::volumeOf(mesh) > 0.f);
        auto against = 0;

        for (int i = 0; i < mesh.indices.size(); i += 3)
        {
            auto corner = [&](int number) -> const EACPModels::Vertex&
            { return mesh.vertices[static_cast<int>(mesh.indices[i + number])]; };
            auto across = cross((corner(1).position - corner(0).position) * 1000.f,
                                (corner(2).position - corner(0).position) * 1000.f);
            auto normal = corner(0).normal + corner(1).normal + corner(2).normal;

            if (dot(across, normal) > 0.f)
                continue;

            auto place = corner(0).position * 1000.f;
            std::printf("cage, open %d: a flipped triangle at %.1f %.1f %.1f mm\n",
                        isOpen,
                        static_cast<double>(place.x),
                        static_cast<double>(place.y),
                        static_cast<double>(place.z));
            ++against;
        }

        check(against == 0);
    }
};

auto cageSharesTopology = test("CageFace/bothShapesShareTheTopology") = []
{
    const auto& rest = cageFace(false);
    const auto& open = cageFace(true);
    check(rest.vertices.size() == open.vertices.size());
    check(std::equal(
        rest.indices.begin(), rest.indices.end(), open.indices.begin(), open.indices.end()));

    // The mouth opens and the forehead stays.
    auto widest = 0.f;

    for (int i = 0; i < rest.vertices.size(); ++i)
    {
        auto moved = length(rest.vertices[i].position - open.vertices[i].position);
        widest = std::max(widest, moved);

        if (rest.vertices[i].position.y > 0.05f)
            check(moved < 1e-4f);
    }

    check(widest > 0.02f);
};

auto cageIsLight = test("CageFace/staysInTheTriangleBudget") = []
{
    auto count = cageFaceCount();
    auto triangles = Shapes::triangleCount(cageFace(false));
    std::printf("cage: %d placed by hand, %d points and %d faces in all, %d triangles\n",
                count.handPlaced,
                count.points,
                count.faces,
                triangles);
    check(triangles < cageTriangleBudget);
};

// Every spot is a place on the skin, near where the other heads have it.
auto cageAnswersSpots = test("CageFace/spotsAreWhereTheFeaturesAre") = []
{
    const auto& surface = sculpted();
    auto farthest = 0.f;

    for (auto azimuth = -180.f; azimuth <= 180.f; azimuth += 3.f)
        for (auto height = -0.03f; height <= 0.17f; height += 0.004f)
            farthest = std::max(farthest,
                                length(surface.point({azimuth, height})
                                       - singer().point({azimuth, height})));

    std::printf("cage: at most %f from the other head\n", static_cast<double>(farthest));
    check(farthest < 0.040f);

    // Across the face a spot goes by x.
    for (auto x = -0.05f; x <= 0.05f; x += 0.005f)
        for (auto height: {-0.02f, 0.03f, 0.055f, 0.085f})
            check(std::abs(surface.point(surface.spotAt(x, height)).x - x) < 0.0025f);

    // The lips meet; the lids are apart, and meet in the corners.
    auto gap = [&](float x, float height)
    {
        auto upper = surface.spotAt(x, height);
        auto lower = upper;
        lower.isUpper = false;
        return surface.point(upper).y - surface.point(lower).y;
    };
    auto eye = surface.eyeCentre(0);

    for (auto x: {-0.02f, 0.f, 0.02f})
        check(std::abs(gap(x, HeadSurface::mouthLine)) < 0.002f);

    check(gap(eye.x, HeadSurface::eyeLine) > 0.007f);
    check(gap(-eye.x, HeadSurface::eyeLine) > 0.007f);
    check(gap(eye.x + 0.016f, HeadSurface::eyeLine) < 0.0005f);
    check(surface.lipHeight(0.f, true) > 0.006f);
    check(surface.lipHeight(0.f, false) < -0.008f);

    for (auto x = -0.009f; x <= 0.009f; x += 0.003f)
        for (auto y = -0.006f; y <= 0.0061f; y += 0.002f)
        {
            auto spot = surface.spotAt(eye.x + x, HeadSurface::eyeLine + y);
            // The cornea stands out by 0.7 mm.
            check(length(surface.point(spot) - eye) > surface.eyeRadius() + 0.0007f);
        }
};

auto cageMakesAHead = test("CageFace/makesACompleteHead") = []
{
    auto builder = StageBuilder {};
    auto options = castHead(CastMember::Vocalist);
    options.shape.sculpted = true;
    auto parts = addHead(builder, options);
    const auto& model = builder.getModel();
    auto low = Vec3 {1.f, 1.f, 1.f};
    auto high = low * -1.f;
    std::printf("sculpted head: %d triangles\n", parts.triangles);
    check(parts.triangles < 82000);

    for (auto node: {parts.lowerFace[0], parts.upperFace[0][0], parts.upperFace[1][0]})
    {
        const auto& mesh = model.meshes[model.nodes[node.index].meshIndex].primitives[0];
        check(mesh.morphTargets.size() == 8);
        auto paints = Vec2 {1.f, 0.f};

        for (int i = 0; i < mesh.vertices.size(); ++i)
        {
            const auto& vertex = mesh.vertices[i];
            auto point = vertex.position + mesh.morphTargets[0].positions[i];
            low = min(low, point);
            high = max(high, point);
            paints = {std::min(paints.x, vertex.uv1.x), std::max(paints.y, vertex.uv1.x)};
            check(std::isfinite(vertex.normal.x) && std::isfinite(vertex.tangent.x));
        }

        check(paints.x >= 0.f && paints.y <= 1.f);

        // No triangle goes round the back of the paint.
        for (int i = 0; i < mesh.indices.size(); i += 3)
        {
            auto u = [&](int corner) { return mesh.vertices[mesh.indices[i + corner]].uv1.x; };
            auto points = [&](int corner)
            { return mesh.vertices[mesh.indices[i + corner]].position; };
            auto isCrown = points(0).y > 0.165f;
            check(isCrown
                  || std::max({u(0), u(1), u(2)}) - std::min({u(0), u(1), u(2)}) < 0.2f);
        }
    }

    check(std::abs(high.y - 0.186f) < 0.006f);
    check(low.y < -0.066f && low.y > -0.075f);
};

// As a head it does what the tables say, with everything that lies on it.
auto cageMoves = test("CageFace/movesWithTheExpressions") = []
{
    const auto& surface = sculpted();
    auto lips = [&](const FaceShape& face)
    {
        auto upper = surface.spotAt(0.f, HeadSurface::mouthLine);
        auto lower = upper;
        lower.isUpper = false;
        return surface.point(upper, face).y - surface.point(lower, face).y;
    };
    check(lips({.jaw = 1.f}) > 0.018f);
    check(lips({.bared = 1.f}) > 0.006f);
    check(lips({.drop = 1.f}) > 0.003f);

    auto eye = surface.eyeCentre(0);
    auto brow = surface.spotAt(eye.x, 0.088f);
    check(surface.point(brow, {.browUp = 1.f}).y > surface.point(brow).y + 0.002f);
    check(surface.point(brow, {.browDown = 1.f}).y < surface.point(brow).y - 0.002f);

    // The lids shut, clear of the cornea on their way.
    for (auto side: {-1.f, 1.f})
        for (auto blink: {0.5f, 1.f})
            for (auto x = -0.009f; x <= 0.009f; x += 0.003f)
                for (auto y = -0.006f; y <= 0.0061f; y += 0.002f)
                {
                    auto spot = surface.spotAt(side * (eye.x + x), HeadSurface::eyeLine + y);
                    auto away = surface.point(spot, {.blink = blink})
                                - surface.eyeCentre(side < 0.f ? 1 : 0);
                    check(length(away) > surface.eyeRadius() + 0.0007f);
                }

    for (auto x: {-0.008f, -0.004f, 0.f, 0.004f, 0.008f})
    {
        auto upper = surface.spotAt(eye.x + x, HeadSurface::eyeLine);
        auto lower = upper;
        lower.isUpper = false;
        auto high = surface.point(upper, {.blink = 1.f});
        auto low = surface.point(lower, {.blink = 1.f});

        // The upper lid ends in front of the lower one, its lashes over both.
        check(high.y - low.y < 0.0007f);
        check(high.z > low.z);
    }
};

// Where its meshes meet, the lower one's smile and wide mouth stand for strain.
auto cageStaysWhole = test("CageFace/partsStayTogetherInEveryPose") = []
{
    auto builder = StageBuilder {};
    auto parts = addHead(builder, castHead(CastMember::Vocalist));
    check(parts.isSculpted);
    auto pose = StagePose {builder.getModel()};
    applyFacePose(pose,
                  parts,
                  {.jawOpen = 1.f,
                   .mouthWide = 0.4f,
                   .smile = 0.5f,
                   .upperLipRaise = 0.7f,
                   .teethBared = 0.3f,
                   .strain = 1.f,
                   .brows = {-1.f, -1.f},
                   .lids = {0.6f, 0.6f}});
    const auto& model = builder.getModel();
    auto points = Vector<Vec3> {};
    auto built = Vector<Vec3> {};
    auto sizes = Vector<int> {};

    for (auto node: {parts.lowerFace[0], parts.upperFace[0][0], parts.upperFace[1][0]})
    {
        const auto& mesh = model.meshes[model.nodes[node.index].meshIndex].primitives[0];
        const auto& weights = pose.getPose().weights[node.index];

        for (int i = 0; i < mesh.vertices.size(); ++i)
        {
            auto point = mesh.vertices[i].position;
            built.add(point);

            for (int target = 0; target < weights.size(); ++target)
                point += mesh.morphTargets[target].positions[i] * weights[target];

            points.add(point);
        }

        sizes.add(points.size());
    }

    auto shared = 0;
    auto widest = 0.f;

    for (int i = 0; i < sizes[1]; ++i)
        for (int j = i < sizes[0] ? sizes[0] : sizes[1]; j < points.size(); ++j)
            if (length(built[i] - built[j]) < 1e-7f)
            {
                ++shared;
                widest = std::max(widest, length(points[i] - points[j]));
            }

    std::printf("%d shared points, at most %f apart\n", shared, static_cast<double>(widest));
    check(shared > 60);
    check(widest < 0.00002f);
};

auto cageHasTheHeadsSize =test("CageFace/isAsBigAsTheHead") = []
{
    auto far = cageFace(false).bounds.maximum;
    check(std::abs(far.y - 0.185f) < 0.008f);
    check(std::abs(far.z - 0.112f) < 0.006f);
    check(std::abs(far.x - 0.078f) < 0.004f);
};
