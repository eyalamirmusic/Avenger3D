#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <cmath>
#include <utility>

namespace Avenger
{
namespace
{
using EACPModels::Vector;
using namespace Shapes;

struct Exhibit
{
    std::string name;
    Primitive mesh;

    // Of the exhibit's own origin above the floor, and the turn about it.
    float height = 0.f;
    Quat rotation {};
};

// A waist and two horns, as on an electric guitar.
Vector<Vec2> guitarOutline()
{
    return smoothOutline({{0.f, -0.2f},
                          {0.13f, -0.17f},
                          {0.16f, -0.08f},
                          {0.115f, 0.02f},
                          {0.13f, 0.12f},
                          {0.095f, 0.175f},
                          {0.045f, 0.1f},
                          {-0.045f, 0.1f},
                          {-0.1f, 0.2f},
                          {-0.14f, 0.14f},
                          {-0.115f, 0.02f},
                          {-0.16f, -0.08f},
                          {-0.13f, -0.17f}});
}

// Bell, bow and edge, over a flat underside a millimetre and a half below.
Primitive cymbal()
{
    auto top = smoothProfile({{0.22f, 0.f},
                              {0.15f, 0.014f},
                              {0.055f, 0.026f},
                              {0.04f, 0.036f},
                              {0.f, 0.045f}});
    auto profile = Vector<ProfilePoint> {};

    for (int i = top.size() - 1; i >= 0; --i)
        profile.add({top[i].radius, top[i].height - 0.0015f, Corner::Smooth});

    for (auto point: top)
        profile.add({point.radius, point.height, Corner::Smooth});

    profile[top.size() - 1].corner = Corner::Sharp;
    profile[top.size()].corner = Corner::Sharp;
    return lathe(profile, {.segments = 96});
}

Primitive drumWithHoop()
{
    return lathe({{0.f, 0.f},
                  {0.2f, 0.f},
                  {0.2f, 0.03f},
                  {0.18f, 0.03f},
                  {0.18f, 0.2f},
                  {0.2f, 0.2f},
                  {0.2f, 0.23f},
                  {0.19f, 0.23f},
                  {0.19f, 0.215f},
                  {0.f, 0.215f}},
                 {.segments = 96, .edge = 0.004f});
}

Primitive blendedHead()
{
    auto skull = ball({0.f, 0.05f, 0.f}, {0.085f, 0.105f, 0.1f});
    auto jaw = ball({0.f, -0.045f, 0.025f}, {0.06f, 0.06f, 0.065f}).soft(0.06f);
    auto neck = limb({0.f, -0.06f, -0.02f}, {0.f, -0.17f, -0.035f}, 0.05f, 0.055f)
                    .soft(0.03f);
    auto nose = limb({0.f, 0.045f, 0.095f}, {0.f, 0.005f, 0.115f}, 0.009f, 0.015f)
                    .soft(0.02f);
    auto parts = Vector<BlendPart> {skull, jaw, neck, nose};

    for (auto side: {-1.f, 1.f})
    {
        parts.add(ball({side * 0.087f, 0.02f, -0.005f}, {0.012f, 0.032f, 0.02f})
                      .soft(0.012f));
        parts.add(ball({side * 0.034f, 0.045f, 0.103f}, {0.018f, 0.012f, 0.014f})
                      .soft(0.02f)
                      .carved());
    }

    return blend(parts, {.softness = 0.02f, .cell = 0.004f});
}

Primitive blendedHand()
{
    auto parts = Vector<BlendPart> {
        block({0.f, 0.f, 0.f}, {0.085f, 0.09f, 0.03f}, 0.014f),
        limb({0.f, -0.04f, 0.f}, {0.f, -0.11f, 0.f}, 0.024f, 0.028f).soft(0.03f),
        limb({0.035f, -0.02f, 0.005f}, {0.075f, 0.035f, 0.02f}, 0.014f, 0.01f)
            .soft(0.02f)};

    for (int i = 0; i < 4; ++i)
    {
        auto x = -0.033f + 0.022f * static_cast<float>(i);
        auto reach = i == 0 ? 0.095f : i == 2 ? 0.125f : 0.115f;
        parts.add(limb({x, 0.035f, 0.f}, {x * 1.25f, reach, 0.018f}, 0.0105f, 0.008f)
                      .soft(0.006f));
    }

    return blend(parts, {.cell = 0.0028f});
}

// Every builder once, eight to a row. From the front row to the back and from
// left to right, as numbered here:
Vector<Exhibit> exhibits()
{
    auto list = Vector<Exhibit> {};
    auto upright = turnX(90.f);

    // 1 to 8: boxes and straight rounds.
    list.add({"RoundedBox", roundedBox({0.4f, 0.25f, 0.3f}, 0.03f, 5), 0.125f});
    list.add({"ChamferedBox", chamferedBox({0.4f, 0.25f, 0.3f}, 0.015f), 0.125f});
    list.add({"Wedge", wedge({0.4f, 0.25f, 0.35f}, 0.008f), 0.125f});
    list.add({"Frame", frame({0.42f, 0.32f}, 0.045f, 0.04f, 0.008f), 0.17f});
    list.add({"Cushion", cushion({0.42f, 0.12f, 0.36f}), 0.06f});
    list.add({"Capsule", capsule(0.07f, 0.22f, 0.045f), 0.07f});
    list.add({"Cone", cone(0.16f, 0.34f)});
    list.add({"Frustum", frustum(0.17f, 0.11f, 0.25f, {.edge = 0.012f})});

    // 9 to 16: rings and turned shapes.
    list.add({"Tube", tube(0.16f, 0.02f, 0.2f, {.edge = 0.006f})});
    list.add({"Disc", disc(0.19f), 0.02f});
    list.add({"Ring", ring(0.19f, 0.11f), 0.02f});
    list.add({"Torus", torus(0.15f, 0.04f), 0.04f});
    list.add({"Bend",
              torus(0.15f, 0.035f, {.sweepDegrees = 200.f, .startDegrees = 90.f}),
              0.09f,
              turnX(90.f)});
    list.add({"Cymbal", cymbal(), 0.08f, turnX(18.f)});
    list.add({"Drum", drumWithHoop()});
    list.add({"PartLathe",
              lathe({{0.f, 0.f}, {0.18f, 0.f}, {0.18f, 0.12f}, {0.f, 0.2f}},
                    {.sweepDegrees = 250.f, .startDegrees = 60.f, .edge = 0.01f})});

    // 17 to 24: paths and outlines.
    list.add({"Cable",
              sweep({{-0.2f, 0.f, 0.1f},
                     {-0.05f, 0.f, -0.12f},
                     {0.05f, 0.03f, 0.1f},
                     {-0.1f, 0.05f, 0.05f},
                     {0.02f, 0.02f, -0.12f},
                     {0.2f, 0.f, 0.05f}},
                    0.012f),
              0.012f});
    list.add({"Finger",
              sweep({{0.f, 0.f, 0.f},
                     {0.f, 0.14f, 0.f},
                     {0.f, 0.25f, 0.05f},
                     {0.f, 0.3f, 0.14f}},
                    0.045f,
                    {.scales = {1.f, 1.05f, 0.85f, 0.6f}, .around = 28}),
              0.045f});
    list.add({"SweptSection",
              sweepSection({{-0.18f, 0.f, 0.f},
                            {-0.05f, 0.12f, 0.f},
                            {0.08f, 0.16f, -0.06f},
                            {0.18f, 0.3f, -0.06f}},
                           {{-0.04f, -0.03f}, {0.04f, -0.03f}, {0.f, 0.045f}},
                           {.startCap = Cap::Flat,
                            .endCap = Cap::Flat,
                            .capEdge = 0.004f,
                            .capSegments = 3}),
              0.05f});
    list.add({"Strap",
              strap({{-0.18f, 0.f, 0.f},
                     {-0.12f, 0.2f, 0.f},
                     {0.f, 0.29f, 0.f},
                     {0.12f, 0.2f, 0.f},
                     {0.18f, 0.f, 0.f}},
                    0.07f,
                    0.008f,
                    {.up = {-1.f, 0.f, 0.f}})});
    list.add({"ClosedSweep",
              sweep({{0.17f, 0.f, 0.f},
                     {0.f, 0.08f, 0.14f},
                     {-0.17f, 0.f, 0.f},
                     {0.f, 0.08f, -0.14f}},
                    0.025f,
                    {.closed = true}),
              0.03f});
    list.add({"BentPipe",
              sweep(roundedPath({{-0.17f, 0.f, 0.f},
                                 {-0.17f, 0.28f, 0.f},
                                 {0.17f, 0.28f, 0.f},
                                 {0.17f, 0.f, 0.f}},
                                0.07f,
                                12),
                    0.018f,
                    {.smooth = false,
                     .startCap = Cap::Flat,
                     .endCap = Cap::Flat,
                     .around = 24})});
    list.add({"GuitarBody",
              extrude(guitarOutline(), 0.045f, {.edge = 0.01f, .edgeSegments = 5}),
              0.21f,
              turnX(-12.f)});
    list.add({"LShape",
              extrude({{-0.16f, -0.16f},
                       {0.16f, -0.16f},
                       {0.16f, -0.04f},
                       {-0.04f, -0.04f},
                       {-0.04f, 0.16f},
                       {-0.16f, 0.16f}},
                      0.08f,
                      {.edge = 0.008f}),
              0.16f});

    // 25 to 32: soft, foam and organic shapes.
    list.add({"Sheet",
              sheet(0.42f,
                    0.4f,
                    [](float x, float z)
                    { return 0.03f * std::sin(x * 25.f) * std::cos(z * 18.f); },
                    {.columns = 48, .rows = 48, .thickness = 0.006f}),
              0.06f});
    list.add({"TuftedPanel", tuftedPanel(0.48f, 0.42f), 0.21f, upright});
    list.add({"PyramidFoam", pyramidFoam({0.45f, 0.45f}), 0.225f});
    list.add({"WedgeFoam", wedgeFoam({0.45f, 0.45f}, {.tip = 0.12f}), 0.225f});
    list.add({"EggBlob",
              blob({0.24f, 0.34f, 0.27f},
                   {.top = {1.05f, 1.05f}, .bottom = {0.55f, 0.65f}}),
              0.17f});
    list.add({"ShoeBlob",
              blob({0.17f, 0.17f, 0.4f},
                   {.boxiness = 0.45f,
                    .boxinessAbove = 0.3f,
                    .top = {0.7f, 0.6f},
                    .lean = {0.f, 0.f, -0.05f}}),
              0.085f});
    list.add({"BlendedHead", blendedHead(), 0.22f});
    list.add({"BlendedHand", blendedHand(), 0.13f, turnY(-20.f)});
    return list;
}

class KitShapesGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material("GlossyGrey", {0.32f, 0.32f, 0.32f}, 0.32f);
        auto floor = builder.material("Floor", {0.2f, 0.2f, 0.21f}, 0.9f);
        builder.add("Ground", makeFloor(14.f, 12.f), floor);

        auto number = 0;

        for (auto& exhibit: exhibits())
        {
            auto column = static_cast<float>(number % 8);
            auto row = static_cast<float>(number / 8);
            builder.add(std::to_string(number + 1) + " " + exhibit.name,
                        std::move(exhibit.mesh),
                        grey,
                        at({(column - 3.5f) * 0.6f, exhibit.height, 1.f - row * 0.75f},
                           exhibit.rotation));
            ++number;
        }

        builder.spot({.name = "Key", .intensity = 90.f, .size = 0.25f},
                     {-2.6f, 3.6f, 3.2f},
                     {0.f, 0.1f, -0.1f},
                     35.f,
                     50.f);
        builder.spot(
            {.name = "Rim", .intensity = 35.f, .size = 0.4f, .castsShadows = false},
            {3.f, 2.6f, -3.f},
            {0.f, 0.1f, 0.f},
            40.f,
            55.f);
        builder.setEnvironment({}, 0.4f);
    }
};
} // namespace

AVENGER_STAGE("kit/shapes", KitShapesGallery)
} // namespace Avenger
