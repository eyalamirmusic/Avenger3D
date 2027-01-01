#include "Film/Characters/CageShapes.h"
#include "Film/Characters/CastHeads.h"
#include "Film/Characters/Eye.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
const HeadSurface& singer()
{
    static const auto surface = HeadSurface {castHead(CastMember::Vocalist).shape};
    return surface;
}

const CageShapes& shapes()
{
    static const auto all = CageShapes {singer()};
    return all;
}

struct Sum
{
    const char* name;
    FacePose face;
    float teethBared = 0.f;
};

// jawOpen in units of cageJawDegrees.
constexpr Sum sums[] = {
    {"jaw", {.jawOpen = 1.f}},
    {"wide", {.mouthWide = 1.f}},
    {"round", {.mouthRound = 1.f}},
    {"smile", {.smile = 1.f}},
    {"raise", {.upperLipRaise = 1.f}},
    {"drop", {.lowerLipDrop = 1.f}},
    {"strain", {.strain = 1.f}},
    {"brows up", {.brows = {1.f, 1.f}}},
    {"brows down", {.brows = {-1.f, -1.f}}},
    {"half a blink", {.lids = {0.5f, 0.5f}}},
    {"blink", {.lids = {1.f, 1.f}}},
    {"bared", {}, 1.f},
    {"bared, jaw", {.jawOpen = 0.2f}, 1.f},
    {"jaw, wide", {.jawOpen = 1.f, .mouthWide = 1.f}},
    {"jaw, round", {.jawOpen = 1.f, .mouthRound = 1.f}},
    {"half a jaw, round", {.jawOpen = 0.5f, .mouthRound = 1.f}},
    {"jaw, half round", {.jawOpen = 1.f, .mouthRound = 0.5f}},
    {"pursed", {.jawOpen = 0.12f, .mouthRound = 0.9f}},
    {"smile, blink", {.smile = 1.f, .lids = {1.f, 1.f}}},
    {"strain, jaw", {.jawOpen = 1.f, .strain = 1.f}},
};

Vec3 millimetres(const Primitive& mesh, int index)
{
    return mesh.vertices[index].position * 1000.f;
}

Vec3 crossOf(const Primitive& mesh, int triangle)
{
    auto corner = [&](int number)
    { return millimetres(mesh, static_cast<int>(mesh.indices[triangle + number])); };
    return cross(corner(1) - corner(0), corner(2) - corner(0));
}

// How far the front of a row of teeth is forward, as makeTeeth in Head.cpp has it.
float teethFront(float x, bool isUpper)
{
    auto lips = singer().point(singer().spotAt(0.f, HeadSurface::mouthLine)).z * 1000.f;
    return lips - 8.8f - (isUpper ? 0.f : 2.6f) + 2.4f - 0.03f * x * x;
}

// A point from the lower teeth's place at rest to where applyFacePose takes them.
Vec3 onJaw(const Vec3& point, float jaw)
{
    constexpr auto radians = 3.14159265f / 180.f;
    auto share = jaw * cageJawDegrees / HeadSurface::jawDegrees;
    auto hinge = HeadSurface::jawHinge() * 1000.f;
    auto teeth = Vec3 {0.f, HeadSurface::mouthLine * 1000.f, 90.f} - hinge;
    auto turned = [](const Vec3& arm, float degrees)
    {
        auto turn = degrees * radians;
        return Vec3 {arm.x,
                     arm.y * std::cos(turn) - arm.z * std::sin(turn),
                     arm.y * std::sin(turn) + arm.z * std::cos(turn)};
    };
    auto open = turned(teeth, HeadSurface::jawDegrees);
    return hinge + teeth + (open - teeth) * share
           + turned(point - hinge - teeth, HeadSurface::jawDegrees * share);
}
} // namespace

auto shapesFitTheCage = test("CageShapes/tablesFitTheCage") = []
{
    check(CageShapes::expectedPoints() == cageFaceCount().points);

    // A point's number means the place its name says.
    const auto& rest = shapes().rest();
    auto eye = singer().eyeCentre(0) * 1000.f;

    for (auto isUpper: {false, true})
    {
        auto edge = shapes().lidEdge(isUpper);

        for (int i = 0; i < 5; ++i)
        {
            auto arm = millimetres(rest, edge[i]) - eye;
            check(std::abs(arm.x) < 12.f && arm.y * (isUpper ? 1.f : -1.f) > 1.f && arm.y < 6.f);
        }
    }

    for (auto index: shapes().lips())
    {
        auto place = millimetres(rest, index);
        check(std::abs(place.x) < 30.f && place.y > -18.f && place.y < 8.f && place.z > 75.f);
    }

    for (int i = 0; i < cageShapeCount; ++i)
    {
        auto widest = 0.f;

        for (const auto& move: shapes().moves(static_cast<CageShape>(i)))
            widest = std::max(widest, length(move) * 1000.f);

        std::printf("%s moves the skin up to %.1f mm\n",
                    cageShapeName(static_cast<CageShape>(i)),
                    static_cast<double>(widest));
        check(shapes().moves(static_cast<CageShape>(i)).size() == rest.vertices.size());
        check(widest > 3.f && widest < 32.f);
    }
};

auto shapesKeepTheirHalf = test("CageShapes/keepToTheirMeshes") = []
{
    const auto& rest = shapes().rest();
    constexpr auto split = HeadSurface::faceSplit * 1000.f;
    auto worst = 0.f;

    for (int v = 0; v < rest.vertices.size(); ++v)
    {
        auto place = millimetres(rest, v);
        auto move = [&](CageShape shape) { return shapes().moves(shape)[v] * 1000.f; };

        for (int i = 0; i < cageShapeCount; ++i)
        {
            auto shape = static_cast<CageShape>(i);
            auto isLower = shape <= CageShape::TeethBared;
            auto isSided = shape >= CageShape::BrowUp;

            if ((isLower && place.y >= cageLowerTop) || (isSided && place.y <= split)
                || (isSided && place.x == 0.f))
                worst = std::max(worst, length(move(shape)));
        }

        if (place.y <= split)
            worst = std::max(worst,
                             length(move(CageShape::Strain) - move(CageShape::MouthWide) * strainWide
                                    - move(CageShape::Smile) * strainSmile));
    }

    std::printf("across the seams: %.5f mm\n", static_cast<double>(worst));
    check(worst < 1e-3f);
};

auto shapesDoNotFlip = test("CageShapes/noTriangleTurnsOver") = []
{
    const auto& rest = shapes().rest();

    for (const auto& sum: sums)
    {
        auto posed = shapes().posed(cageWeights(sum.face, sum.teethBared));
        auto flipped = 0;

        for (int i = 0; i < posed.indices.size(); i += 3)
        {
            auto now = crossOf(posed, i);
            auto normal = Vec3 {};

            for (auto number: {0, 1, 2})
                normal += posed.vertices[static_cast<int>(posed.indices[i + number])].normal;

            // Turned against its own neighbours, and not only by a jaw's turn.
            if (dot(now, normal) > 0.f || dot(now, crossOf(rest, i)) > 0.f)
                continue;

            if (++flipped <= 4)
            {
                auto place = millimetres(rest, static_cast<int>(posed.indices[i]));
                std::printf("%s: flipped at %.1f %.1f %.1f mm\n",
                            sum.name,
                            static_cast<double>(place.x),
                            static_cast<double>(place.y),
                            static_cast<double>(place.z));
            }
        }

        if (flipped > 0)
            std::printf("%s: %d flipped\n", sum.name, flipped);

        check(flipped == 0);
    }
};

auto blinkCloses = test("CageShapes/aBlinkShutsOverTheEyeball") = []
{
    const auto& rest = shapes().rest();
    auto upper = shapes().lidEdge(true);
    auto lower = shapes().lidEdge(false);
    auto shut = shapes().posed(cageWeights({.lids = {1.f, 1.f}}));

    for (int i = 0; i < upper.size(); ++i)
    {
        check(rest.vertices[upper[i]].position.y - rest.vertices[lower[i]].position.y > 0.003f);
        auto gap = (shut.vertices[upper[i]].position.y - shut.vertices[lower[i]].position.y) * 1000.f;

        if (gap > 0.1f)
            std::printf("lids %d: %.2f mm apart\n", i, static_cast<double>(gap));

        check(gap < 0.1f);
    }

    // On the whole way down, alone and with what narrows the eye besides.
    auto ball = singer().eyeRadius() * 1000.f;

    for (auto extra: {FacePose {}, FacePose {.smile = 1.f}, FacePose {.strain = 1.f},
                      FacePose {.brows = {-1.f, -1.f}}})
        for (auto lid = 0.f; lid < 1.01f; lid += 0.125f)
        {
            extra.lids[0] = lid;
            auto posed = shapes().posed(cageWeights(extra));
            auto nearest = 100.f;

            for (int v = 0; v < posed.vertices.size(); ++v)
                for (auto side: {0, 1})
                {
                    auto arm = millimetres(posed, v) - singer().eyeCentre(side) * 1000.f;

                    // The lids' front; behind the corners they end inside the socket.
                    if (arm.z > 0.5f * ball && std::abs(arm.x) < 12.f)
                        nearest = std::min(nearest, length(arm) - ball);
                }

            if (nearest < corneaBulge * 1000.f - 0.15f)
                std::printf("lids %.2f, smile %.0f, strain %.0f, brow %.0f: %.2f mm off the eye\n",
                            static_cast<double>(lid),
                            static_cast<double>(extra.smile),
                            static_cast<double>(extra.strain),
                            static_cast<double>(extra.brows[0]),
                            static_cast<double>(nearest));

            check(nearest > 0.3f);
        }
};

auto lipsStayBeforeTeeth = test("CageShapes/lipsSlideOverTheTeeth") = []
{
    const auto& rest = shapes().rest();
    auto isLip = Vector<int> {};
    isLip.resize(rest.vertices.size(), 0);

    // The lips' skin down to the inside's edge, by where it is at rest.
    for (int v = 0; v < rest.vertices.size(); ++v)
    {
        auto place = millimetres(rest, v);
        isLip[v] = std::abs(place.x) < 20.f && place.y > -20.f && place.y < 10.f
                           && place.z > teethFront(place.x, true) + 0.4f
                       ? 1
                       : 0;
    }

    for (const auto& sum: sums)
    {
        auto posed = shapes().posed(cageWeights(sum.face, sum.teethBared));
        auto worst = 0.f;
        auto at = Vec3 {};

        for (int v = 0; v < posed.vertices.size(); ++v)
        {
            if (isLip[v] == 0)
                continue;

            auto place = millimetres(posed, v);

            for (auto isUpper: {true, false})
            {
                auto edge = HeadSurface::mouthLine * 1000.f - (isUpper ? 0.8f : 2.8f);
                auto tall = isUpper ? 9.8f : 8.2f;
                auto x = std::abs(place.x);

                if (x > 20.f)
                    continue;

                auto front = Vec3 {0.f, edge, teethFront(x, isUpper)};
                auto foot = front + Vec3 {0.f, isUpper ? tall : -tall, 0.f};

                if (!isUpper)
                {
                    front = onJaw(front, sum.face.jawOpen);
                    foot = onJaw(foot, sum.face.jawOpen);
                }

                auto share = (place.y - front.y) / (foot.y - front.y);

                if (share < 0.f || share > 1.f)
                    continue;

                auto behind = front.z + (foot.z - front.z) * share - place.z;

                if (behind > worst)
                {
                    worst = behind;
                    at = millimetres(rest, v);
                }
            }
        }

        if (worst > 0.f)
            std::printf("%s: %.2f mm into the teeth at %.1f %.1f %.1f\n",
                        sum.name,
                        static_cast<double>(worst),
                        static_cast<double>(at.x),
                        static_cast<double>(at.y),
                        static_cast<double>(at.z));

        check(worst < 0.3f);
    }
};
