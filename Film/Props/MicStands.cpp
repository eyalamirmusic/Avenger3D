#include "Film/Props/MicStands.h"

#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <EACPModels/LevelOfDetail/MeshSimplification.h>
#include <EACPModels/Procedural/Quads.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;

constexpr auto pi = std::numbers::pi_v<float>;

float degreesOf(float radians)
{
    return radians * 180.f / pi;
}

Vec3 around(float degrees, float radius, float y)
{
    auto angle = degrees * pi / 180.f;
    return {radius * std::sin(angle), y, radius * std::cos(angle)};
}

// The rotation that takes +Z to `direction`, with +X level.
Quat facingAlong(const Vec3& direction)
{
    return aimAt({}, -direction);
}

Primitive drum(float radius, float height, float edge = 0.0015f, int segments = 40)
{
    return transformed(frustum(radius, radius, height, {.edge = edge, .segments = segments}),
                       at({0.f, -0.5f * height, 0.f}));
}

Primitive pipe(const Vec3& from, const Vec3& to, float radius)
{
    return sweep({from, to},
                 radius,
                 {.smooth = false,
                  .startCap = Cap::Flat,
                  .endCap = Cap::Flat,
                  .capEdge = 0.001f,
                  .around = 28});
}

// A screw along +Y out of the origin with a cross bar to turn it by.
Primitive tightener(float reach = 0.03f)
{
    auto grip = blend({limb({-0.021f, reach, 0.f}, {0.021f, reach, 0.f}, 0.0052f, 0.0052f),
                       limb({0.f, reach - 0.012f, 0.f}, {0.f, reach, 0.f}, 0.0068f)},
                      {.softness = 0.005f, .cell = 0.0014f});

    // The blend's cells are as small along the bar as around it. The stands have
    // dozens of these: what is within 0.04 mm of the fine form is enough. The limit
    // is a share of the bar's length.
    auto settings = EACPModels::SimplificationSettings {};
    settings.maximumError = 0.00004f / 0.052f;
    grip = EACPModels::simplifyPrimitive(grip, 0.3f, settings);
    return merged({grip, pipe({}, {0.f, reach - 0.01f, 0.f}, 0.0034f)});
}

struct StandFinish
{
    MaterialHandle black, plastic, rubber, steel;
};

StandFinish makeStandFinish(StageBuilder& builder)
{
    // A fine grain: at full strength it looks like leather up close.
    auto paint = Materials::powderCoat(builder);
    auto plastic = Materials::mattePlastic(builder);
    paint.normalScale = 0.3f;
    plastic.normalScale = 0.3f;

    return {.black = builder.material(paint),
            .plastic = builder.material(plastic),
            .rubber = builder.material(Materials::rubber(builder)),
            .steel = builder.material(Materials::nickel(builder))};
}

// Three legs folded out from a collar, with braces to a second one below it.
void addTripod(StageBuilder& builder,
               const StandFinish& finish,
               float spread,
               float collarAt,
               float turn,
               NodeHandle parent)
{
    auto legs = Primitive {};
    auto feet = Primitive {};
    auto collars = merged({transformed(drum(0.0215f, 0.036f, 0.003f), at({0.f, collarAt, 0.f})),
                           transformed(drum(0.0195f, 0.026f, 0.003f), at({0.f, 0.1f, 0.f}))});

    for (int i = 0; i < 3; ++i)
    {
        auto degrees = turn + 120.f * static_cast<float>(i);
        auto hinge = around(degrees, 0.026f, collarAt);
        auto foot = around(degrees, spread, 0.012f);
        auto direction = normalize(foot - hinge);
        append(legs, pipe(hinge, foot, 0.0078f));

        auto brace = lerp(hinge, foot, 0.46f);
        auto low = around(degrees, 0.022f, 0.1f);
        append(legs,
               transformed(strap({low, brace}, 0.0115f, 0.0025f, {.smooth = false}), {}));
        // Half inside the collars, and all of it down by the floor.
        append(collars,
               transformed(roundedBox({0.013f, 0.024f, 0.022f}, 0.002f, 2),
                           at(around(degrees, 0.024f, collarAt), turnY(degrees))));
        append(collars,
               transformed(roundedBox({0.012f, 0.016f, 0.016f}, 0.002f, 2),
                           at(around(degrees, 0.02f, 0.1f), turnY(degrees))));
        append(collars,
               transformed(drum(0.0042f, 0.021f, 0.001f, 20),
                           at(brace, turnY(degrees) * turnZ(90.f))));
        append(feet,
               sweep({foot - direction * 0.028f, foot},
                     0.0105f,
                     {.scales = {0.9f, 1.f}, .smooth = false, .around = 20}));
    }

    builder.add("Legs", std::move(legs), finish.black, {}, parent);
    builder.add("Collars", std::move(collars), finish.plastic, {}, parent);
    builder.add("Feet", std::move(feet), finish.rubber, {}, parent);
}

// Where a thinner tube slides into a thicker one.
void addClutch(StageBuilder& builder,
               const StandFinish& finish,
               const Vec3& position,
               NodeHandle parent)
{
    auto sleeve = lathe({{0.f, -0.032f},
                         {0.0165f, -0.032f},
                         {0.0185f, -0.022f},
                         {0.0185f, 0.018f},
                         {0.013f, 0.028f},
                         {0.f, 0.028f}},
                        {.segments = 40, .edge = 0.002f});
    append(sleeve, transformed(tightener(0.042f), at({}, turnX(90.f) * turnZ(90.f))));
    builder.add("Clutch", std::move(sleeve), finish.plastic, at(position), parent);
}
} // namespace

BoomStandParts addBoomStand(StageBuilder& builder, const BoomStandOptions& options)
{
    auto finish = makeStandFinish(builder);
    auto height = std::max(options.height, 0.6f);
    auto parts = BoomStandParts {};
    parts.root = builder.group("BoomStand", options.placement, options.parent);
    addTripod(builder, finish, 0.3f, 0.235f, options.legTurn, parts.root);

    // The upper tube reaches down inside the lower one.
    auto lowerTop = std::min(0.86f, height - 0.12f);
    builder.add("LowerTube",
                pipe({0.f, 0.06f, 0.f}, {0.f, lowerTop, 0.f}, 0.0125f),
                finish.black,
                {},
                parts.root);
    addClutch(builder, finish, {0.f, lowerTop, 0.f}, parts.root);

    parts.column = builder.group("Column", at({0.f, height, 0.f}), parts.root);
    auto inside = std::min(0.34f, lowerTop - 0.1f);
    builder.add("UpperTube",
                pipe({0.f, lowerTop - height - inside, 0.f}, {0.f, -0.022f, 0.f}, 0.0088f),
                finish.black,
                {},
                parts.column);

    // The joint: a fork on the column, a toothed disc and a clamp for the boom.
    parts.swivel = builder.group("Swivel", at({}, turnY(options.boomTurn)), parts.column);
    auto fork = merged({transformed(drum(0.0135f, 0.03f, 0.002f), at({0.f, -0.034f, 0.f})),
                        transformed(roundedBox({0.012f, 0.04f, 0.03f}, 0.003f),
                                    at({-0.018f, -0.011f, 0.f})),
                        transformed(roundedBox({0.034f, 0.012f, 0.026f}, 0.003f),
                                    at({-0.008f, -0.026f, 0.f})),
                        transformed(drum(0.0195f, 0.011f, 0.0015f),
                                    at({-0.018f, 0.f, 0.f}, turnZ(90.f))),
                        transformed(tightener(0.034f),
                                    at({-0.022f, 0.f, 0.f}, turnZ(90.f)))});
    builder.add("Fork", std::move(fork), finish.plastic, {}, parts.swivel);

    parts.boom = builder.group("Boom", at({}, turnX(-options.boomAngle)), parts.swivel);
    auto clamp = merged({transformed(drum(0.0195f, 0.008f, 0.0015f),
                                     at({-0.0082f, 0.f, 0.f}, turnZ(90.f))),
                         transformed(drum(0.0145f, 0.046f, 0.002f), at({}, turnX(90.f))),
                         transformed(tightener(0.036f), at({0.f, 0.f, 0.008f}))});
    builder.add("BoomClamp", std::move(clamp), finish.plastic, {}, parts.boom);

    parts.tube = builder.group("BoomSlide", {}, parts.boom);
    auto reach = options.boomLength;
    builder.add("BoomTube",
                pipe({0.f, 0.f, -options.boomBack}, {0.f, 0.f, reach - 0.012f}, 0.0078f),
                finish.black,
                {},
                parts.tube);
    builder.add("Counterweight",
                transformed(lathe({{0.f, -0.045f},
                                   {0.017f, -0.045f},
                                   {0.0205f, -0.03f},
                                   {0.0205f, 0.03f},
                                   {0.014f, 0.042f},
                                   {0.f, 0.042f}},
                                  {.segments = 40, .edge = 0.003f}),
                            at({0.f, 0.f, -options.boomBack}, turnX(90.f))),
                finish.rubber,
                {},
                parts.tube);
    auto nut = lathe({{0.f, reach - 0.03f},
                      {0.0105f, reach - 0.03f},
                      {0.0105f, reach - 0.014f},
                      {0.f, reach - 0.014f}},
                     {.segments = 6, .edge = 0.0008f});
    append(nut,
           lathe({{0.f, reach - 0.014f},
                  {0.0062f, reach - 0.014f},
                  {0.0062f, reach - 0.002f},
                  {0.f, reach - 0.002f}},
                 {.segments = 28, .edge = 0.0006f}));
    builder.add("TipThread", transformed(nut, at({}, turnX(90.f))), finish.steel, {}, parts.tube);
    parts.tip = builder.group("Tip", at({0.f, 0.f, reach}), parts.tube);

    parts.jointPosition = {0.f, height, 0.f};
    parts.tipPosition =
        parts.jointPosition
        + turnY(options.boomTurn) * (turnX(-options.boomAngle) * Vec3 {0.f, 0.f, reach});
    return parts;
}

BoomStandOptions boomStandReaching(const Vec3& foot, float height, const Vec3& tip)
{
    auto options = BoomStandOptions {};
    options.placement = at(foot);
    options.height = std::max(height, 0.6f);
    auto way = tip - foot - Vec3 {0.f, options.height, 0.f};
    auto level = std::hypot(way.x, way.z);
    options.boomTurn = degreesOf(std::atan2(way.x, way.z));
    options.boomAngle = degreesOf(std::atan2(way.y, level));
    options.boomLength = std::max(length(way), 0.06f);
    options.legTurn = options.boomTurn;
    return options;
}

HangingMountParts addHangingMount(StageBuilder& builder, const HangingMountOptions& options)
{
    auto finish = makeStandFinish(builder);
    auto parts = HangingMountParts {};
    parts.root = builder.group("HangingMount", options.placement, options.parent);

    auto plate = transformed(drum(0.045f, 0.008f, 0.002f), at({0.f, -0.004f, 0.f}));
    append(plate, transformed(drum(0.016f, 0.03f, 0.003f), at({0.f, -0.021f, 0.f})));
    builder.add("Plate", std::move(plate), finish.black, {}, parts.root);
    auto screws = Primitive {};

    for (int i = 0; i < 3; ++i)
        append(screws,
               transformed(drum(0.0045f, 0.003f, 0.001f),
                           at(around(60.f + 120.f * static_cast<float>(i), 0.033f, -0.009f))));

    builder.add("Screws", std::move(screws), finish.steel, {}, parts.root);

    parts.tube = builder.group("Pendulum", {}, parts.root);
    auto end = -options.drop;
    builder.add("DropTube",
                pipe({0.f, -0.02f, 0.f}, {0.f, end + 0.012f, 0.f}, 0.0088f),
                finish.black,
                {},
                parts.tube);

    if (options.drop > 0.25f)
        addClutch(builder, finish, {0.f, 0.5f * end, 0.f}, parts.tube);

    builder.add("TipThread",
                transformed(drum(0.0105f, 0.016f, 0.0008f), at({0.f, end + 0.02f, 0.f})),
                finish.steel,
                {},
                parts.tube);
    parts.tip = builder.group("Tip", at({0.f, end, 0.f}), parts.tube);
    parts.tipPosition = {0.f, end, 0.f};
    return parts;
}

PopFilterParts addPopFilter(StageBuilder& builder, const PopFilterOptions& options)
{
    auto finish = makeStandFinish(builder);
    auto parts = PopFilterParts {};
    parts.root = builder.group("PopFilter", options.placement, options.parent);
    auto radius = options.radius;
    auto turn = facingAlong(normalize(options.facing));
    parts.ring = builder.group("Ring", at(options.centre, turn), parts.root);

    // Two hoops pressed together over the gauze, a groove between them.
    auto hoop = lathe({{radius - 0.0058f, -0.0055f, Corner::Auto, 0.0022f},
                       {radius, -0.0062f, Corner::Auto, 0.0026f},
                       {radius, -0.0008f, Corner::Auto, 0.0007f},
                       {radius - 0.0014f, 0.f},
                       {radius, 0.0008f, Corner::Auto, 0.0007f},
                       {radius, 0.0062f, Corner::Auto, 0.0026f},
                       {radius - 0.0058f, 0.0055f, Corner::Auto, 0.0022f}},
                      {.segments = 128, .closed = true});
    // Moulded smooth: a coarse grain would show, this close to a lens.
    auto smooth = Materials::mattePlastic(builder);
    smooth.normalScale = 0.25f;
    builder.add("Hoops",
                transformed(std::move(hoop), at({}, turnX(90.f))),
                builder.material(smooth),
                {},
                parts.ring);

    // Each layer lets through the root of what both let through.
    auto gauze = Materials::popFilterMesh(builder);
    gauze.baseColourFactor.w =
        1.f - std::sqrt(1.f - std::clamp(options.opacity, 0.f, 1.f));
    auto gauzeMaterial = builder.material(gauze);

    for (auto side: {-1.f, 1.f})
        builder.add("Gauze",
                    transformed(disc(radius - 0.004f, 72),
                                at({0.f, 0.f, 0.0032f * side}, turnX(side * 90.f))),
                    gauzeMaterial,
                    {},
                    parts.ring);

    // The stem comes to the edge of the ring in the ring's own plane.
    auto normal = normalize(options.facing);
    auto stem = options.stem - normal * dot(options.stem, normal);
    stem = length(stem) > 1e-3f ? normalize(stem) : turn * Vec3 {0.f, -1.f, 0.f};
    auto edge = options.centre + stem * (radius + 0.018f);
    auto reach = std::clamp(0.45f * length(edge), 0.05f, 0.16f);
    auto leaving = normalize(options.leaving);
    auto start = leaving * 0.018f;

    auto path = bezier(start, start + leaving * reach, edge + stem * reach, edge, 40);
    auto neckLength = 0.f;

    for (int i = 1; i < path.size(); ++i)
        neckLength += length(path[i] - path[i - 1]);

    // Wound steel: a ridge every 3 mm.
    auto ridges = static_cast<int>(neckLength / 0.003f);
    auto fine = bezier(start, start + leaving * reach, edge + stem * reach, edge, ridges * 4);
    auto scales = Vector<float> {};

    for (int i = 0; i < fine.size(); ++i)
        scales.add(i % 4 == 0 ? 0.88f : (i % 4 == 2 ? 1.04f : 1.f));

    builder.add("Gooseneck",
                sweep(fine, 0.0046f, {.scales = scales, .smooth = false, .around = 12}),
                finish.black,
                {},
                parts.root);

    auto socket = merged({pipe(edge + stem * 0.006f, edge - stem * 0.014f, 0.0072f),
                          transformed(roundedBox({0.02f, 0.02f, 0.0135f}, 0.003f),
                                      at(edge - stem * 0.016f, turn))});
    builder.add("Stem", std::move(socket), finish.plastic, {}, parts.root);

    // The clamp: a C around the pipe, closed by a knurled screw.
    parts.clamp = builder.group("Clamp", {}, parts.root);
    auto jaws = merged({transformed(roundedBox({0.02f, 0.009f, 0.036f}, 0.002f, 2),
                                    at({0.f, 0.014f, 0.f})),
                        transformed(roundedBox({0.02f, 0.009f, 0.036f}, 0.002f, 2),
                                    at({0.f, -0.014f, 0.f})),
                        transformed(roundedBox({0.02f, 0.036f, 0.009f}, 0.002f, 2),
                                    at({0.f, 0.f, -0.0155f})),
                        pipe({}, leaving * 0.026f, 0.0076f)});
    builder.add("Jaws", std::move(jaws), finish.black, {}, parts.clamp);

    auto grips = Vector<Vec2> {};

    for (int i = 0; i < 36; ++i)
    {
        auto angle = pi * static_cast<float>(i) / 18.f;
        auto size = i % 2 == 0 ? 0.0115f : 0.0104f;
        grips.add({size * std::cos(angle), size * std::sin(angle)});
    }

    auto screw = merged({transformed(extrude(grips, 0.013f, {.edge = 0.0014f}),
                                     at({0.f, 0.04f, 0.004f}, turnX(90.f))),
                         pipe({0.f, 0.f, 0.004f}, {0.f, 0.036f, 0.004f}, 0.0034f)});
    builder.add("ClampScrew", std::move(screw), finish.plastic, {}, parts.clamp);
    return parts;
}

namespace
{
// A sheet with rows of round holes, in the XY plane, from its lower edge up.
Primitive perforatedDesk(const Vec2& size, int columns, int rows, float pitch, float hole)
{
    constexpr auto thickness = 0.0012f;
    constexpr auto around = 24;
    auto field = Vec2 {pitch * static_cast<float>(columns), pitch * static_cast<float>(rows)};
    auto side = 0.5f * (size.x - field.x);
    auto bottom = 0.5f * (size.y - field.y);
    auto plate = Primitive {};

    auto border = [&](float x, float y, float width, float height)
    {
        append(plate,
               transformed(makePanel(width, height),
                           at({x, y, 0.5f * thickness})));
    };

    border(0.f, 0.5f * bottom, size.x, bottom);
    border(0.f, size.y - 0.5f * bottom, size.x, bottom);
    border(-0.5f * (size.x - side), 0.5f * size.y, side, field.y);
    border(0.5f * (size.x - side), 0.5f * size.y, side, field.y);

    // One square with a hole: from the circle out to the square's edge.
    auto cell = Primitive {};

    for (int i = 0; i < around; ++i)
    {
        auto corner = [&](int step, bool isOuter)
        {
            auto angle = 2.f * pi * static_cast<float>(step) / static_cast<float>(around);
            auto way = Vec3 {std::cos(angle), std::sin(angle), 0.f};
            auto reach = isOuter
                             ? 0.5f * pitch / std::max(std::abs(way.x), std::abs(way.y))
                             : hole;
            return way * reach + Vec3 {0.f, 0.f, 0.5f * thickness};
        };

        auto a = corner(i, false);
        auto b = corner(i, true);
        auto c = corner(i + 1, true);
        auto d = corner(i + 1, false);
        EACPModels::appendQuad(cell, {a, b, c, d}, {0.f, 0.f, 1.f});

        auto down = Vec3 {0.f, 0.f, -thickness};
        auto inwards = normalize(Vec3 {-(a.x + d.x), -(a.y + d.y), 0.f});
        EACPModels::appendQuad(cell, {a, d, d + down, a + down}, inwards);
    }

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
            append(plate,
                   transformed(cell,
                               at({(static_cast<float>(column) + 0.5f) * pitch
                                       - 0.5f * field.x,
                                   bottom + (static_cast<float>(row) + 0.5f) * pitch,
                                   0.f})));

    auto back = transformed(plate, at({}, turnY(180.f)));
    return mapPlanar(merged({plate, back}), {0.f, 0.f, 1.f});
}

// An oval badge with three rising bars: nobody's mark.
Canvas deskBadge()
{
    auto canvas = Canvas {256, 128};
    canvas.clear(hex(0xb9bcc0, 0.f));
    canvas.fillEllipse({4, 4, 248, 120},
                       Paint::linear({0, 0}, {0, 128}, hex(0x9a9da2), hex(0x55585e)));
    canvas.strokeEllipse({14, 13, 228, 102}, 4, hex(0x2a2d31));

    for (int i = 0; i < 5; ++i)
    {
        auto height = i == 2 ? 58.f : (i % 2 == 1 ? 42.f : 26.f);
        canvas.fillRoundedRect({80.f + 21.f * static_cast<float>(i), 64.f - 0.5f * height, 11, height},
                               5,
                               hex(0x23262a));
    }

    return canvas;
}
} // namespace

MusicStandParts addMusicStand(StageBuilder& builder, const MusicStandOptions& options)
{
    auto finish = makeStandFinish(builder);
    auto parts = MusicStandParts {};
    parts.root = builder.group("MusicStand", options.placement, options.parent);
    addTripod(builder, finish, 0.28f, 0.27f, 180.f, parts.root);

    auto size = Vec2 {0.48f, 0.32f};
    auto hinge = options.height + 0.12f;
    auto split = 0.62f * hinge;
    builder.add("Column",
                merged({pipe({0.f, 0.06f, 0.f}, {0.f, split, 0.f}, 0.0135f),
                        pipe({0.f, split, 0.f}, {0.f, hinge - 0.01f, 0.f}, 0.0095f)}),
                finish.black,
                {},
                parts.root);
    addClutch(builder, finish, {0.f, split, 0.f}, parts.root);

    parts.desk =
        builder.group("Desk", at({0.f, hinge, 0.f}, turnX(-options.lean)), parts.root);
    auto lower = Vec3 {0.f, -0.12f, 0.024f};

    // Rubber's surface is as matt as the desk's paint.
    auto matt = Materials::rubber(builder, {0.012f, 0.012f, 0.013f});
    matt.name = "DeskPaint";
    matt.normalScale = 0.3f;
    builder.add("Sheet",
                perforatedDesk(size, 11, 7, 0.0418f, 0.0088f),
                builder.material(matt),
                at(lower),
                parts.desk);

    // Rolled edges, the lip with its upturned front, and the back's hinge.
    auto half = 0.5f * size.x;
    auto rim = sweep(roundedPath({{-half, 0.f, 0.f},
                                  {-half, size.y, 0.f},
                                  {half, size.y, 0.f},
                                  {half, 0.f, 0.f}},
                                 0.012f),
                     0.0021f,
                     {.smooth = false, .around = 12});
    auto lip = sweepSection(
        {{-half, 0.f, 0.f}, {half, 0.f, 0.f}},
        roundedOutline({{-0.001f, 0.0008f},
                        {-0.001f, -0.0008f},
                        {0.05f, -0.0008f},
                        {0.05f, 0.0125f},
                        {0.0484f, 0.0125f},
                        {0.0484f, 0.0008f}},
                       0.0005f,
                       2),
        {.smooth = false, .startCap = Cap::Flat, .endCap = Cap::Flat, .up = {0.f, 1.f, 0.f}});

    // Whichever way the section came out, the lip belongs in front.
    if (boundsOf(lip).maximum.z < 0.02f)
        lip = transformed(std::move(lip), at({}, turnY(180.f)));

    builder.add("Edges", merged({rim, lip}), finish.black, at(lower), parts.desk);

    auto hingeParts = merged({transformed(roundedBox({0.09f, 0.13f, 0.004f}, 0.0015f),
                                          at({0.f, 0.f, 0.02f})),
                              transformed(drum(0.0125f, 0.05f, 0.002f),
                                          at({0.f, 0.f, 0.006f}, turnZ(90.f))),
                              transformed(tightener(0.036f),
                                          at({0.02f, 0.f, 0.004f}, turnZ(-90.f)))});
    builder.add("Hinge", std::move(hingeParts), finish.plastic, {}, parts.desk);

    builder.add("Badge",
                makePanel(0.046f, 0.023f),
                decalMaterial(builder, "DeskBadge", deskBadge(), 0.75f),
                at(lower + Vec3 {0.f, size.y - 0.0145f, 0.0012f}),
                parts.desk);

    parts.rest = builder.group("Rest", at(lower + Vec3 {0.f, 0.001f, 0.0008f}), parts.desk);
    return parts;
}

NodeHandle addCable(StageBuilder& builder,
                    const Vector<Vec3>& points,
                    NodeHandle parent,
                    bool hasPlug,
                    float radius)
{
    auto finish = makeStandFinish(builder);
    auto cable = builder.group("Cable", {}, parent);
    builder.add("CableSheath",
                sweep(points, radius, {.samplesPerSpan = 10, .around = 12}),
                finish.rubber,
                {},
                cable);

    if (!hasPlug)
        return cable;

    // The plug's barrel, its rubber boot and the ring between them.
    auto way = normalize(points[1] - points[0]);
    auto placement = at(points[0], facingAlong(way) * turnX(90.f));
    auto barrel = lathe({{0.f, -0.002f},
                         {0.0088f, -0.002f},
                         {0.0088f, 0.008f},
                         {0.0096f, 0.0085f},
                         {0.0096f, 0.036f},
                         {0.f, 0.036f}},
                        {.segments = 40, .edge = 0.0006f});
    auto boot = lathe({{0.f, 0.036f},
                       {0.0092f, 0.036f},
                       {0.0088f, 0.046f},
                       {0.0055f, 0.062f},
                       {radius, 0.066f},
                       {0.f, 0.066f}},
                      {.segments = 32, .edge = 0.0008f});
    builder.add("PlugBarrel", std::move(barrel), finish.steel, placement, cable);
    builder.add("PlugBoot", std::move(boot), finish.rubber, placement, cable);
    return cable;
}

VocalMicrophoneParts addVocalMicrophone(StageBuilder& builder,
                                        const VocalMicrophoneOptions& options)
{
    auto parts = VocalMicrophoneParts {};
    parts.root = builder.group("VocalMicrophone", {}, options.parent);

    auto facing = normalize(options.facing);
    auto aim = facingAlong(-facing) * turnZ(options.roll) * turnX(options.tilt);
    parts.microphone = addMicrophone(
        builder,
        options.microphone,
        {.parent = parts.root, .grille = options.grille, .clampLean = options.clampLean});

    // The grille's middle is as far behind its surface as the microphone is
    // thick, however it is turned.
    const auto& microphone = parts.microphone;
    parts.capsulePosition =
        options.mouth + facing * (options.distance + microphone.capsuleDepth);
    parts.capsuleAxis = aim * microphone.capsuleAxis;
    auto joint = parts.capsulePosition - aim * microphone.capsulePosition;
    builder.getModel().nodes[microphone.root.index].local = at(joint, aim);

    auto socket = joint + aim * microphone.socketPosition;
    auto out = aim * microphone.socketDirection;

    if (options.support == MicrophoneSupport::None)
        return parts;

    // Where the boom or tube comes from, and the way along it to the tip.
    auto from = Vec3 {};

    if (options.support == MicrophoneSupport::Boom)
    {
        auto stand = boomStandReaching(options.standAt, options.standHeight, joint);
        stand.parent = parts.root;
        parts.stand = addBoomStand(builder, stand);
        from = options.standAt + parts.stand.jointPosition;
    }
    else
    {
        auto plate = Vec3 {joint.x, options.ceilingHeight, joint.z};
        parts.hanger = addHangingMount(builder,
                                       {.placement = at(plate),
                                        .parent = parts.root,
                                        .drop = options.ceilingHeight - joint.y});
        from = plate;
    }

    auto way = normalize(joint - from);
    auto reach = length(joint - from);

    if (options.hasPopFilter)
    {
        auto clampAt = joint - way * std::min(0.12f, 0.4f * reach);
        auto turn = facingAlong(way) * turnY(90.f);
        auto back = turn.conjugate();
        auto centre = options.mouth + facing * options.popFilterDistance;

        // The neck leaves the boom away from the microphone, on the stem's side.
        auto leaving = options.popFilterStem - way * dot(options.popFilterStem, way);
        leaving = length(leaving) > 0.1f ? normalize(leaving)
                                         : normalize(cross(way, Vec3 {0.f, 1.f, 0.f}));
        parts.popFilter = addPopFilter(builder,
                                       {.placement = at(clampAt, turn),
                                        .parent = parts.root,
                                        .centre = back * (centre - clampAt),
                                        .facing = back * facing,
                                        .radius = options.popFilterRadius,
                                        .leaving = back * leaving,
                                        .stem = back * options.popFilterStem,
                                        .opacity = options.popFilterOpacity});
    }

    if (!options.hasCable)
        return parts;

    // Out of the microphone, over to the boom, wound along it, and down.
    auto side = normalize(cross(way, std::abs(way.y) > 0.95f ? Vec3 {1.f, 0.f, 0.f}
                                                             : Vec3 {0.f, 1.f, 0.f}));
    auto over = cross(side, way);
    auto points = Vector<Vec3> {socket, socket + out * 0.07f, socket + out * 0.105f};
    auto first = std::min(0.24f, 0.55f * reach);
    auto landing = joint - way * first;
    auto slack = lerp(points[2], landing, 0.5f) + out * 0.03f - over * 0.05f;
    points.add(slack);

    auto turns = std::max(1.f, std::round((reach - first) / 0.22f));
    auto steps = static_cast<int>(turns) * 8;

    for (int i = 0; i <= steps; ++i)
    {
        auto share = static_cast<float>(i) / static_cast<float>(steps);
        auto along = joint - way * (first + (reach - first - 0.05f) * share);
        auto angle = -0.5f * pi + 2.f * pi * turns * share;

        // Snug on top of the pipe, sagging a little below it.
        auto gap = 0.0115f + 0.004f * (1.f - std::sin(angle));
        points.add(along + (side * std::cos(angle) + over * std::sin(angle)) * gap);
    }

    if (options.support == MicrophoneSupport::Boom)
    {
        auto foot = options.standAt;
        auto height = parts.stand.jointPosition.y;

        for (int i = 1; i <= 14; ++i)
        {
            auto share = static_cast<float>(i) / 14.f;
            auto angle = 2.2f * pi * share + 0.6f;
            auto gap = 0.026f + 0.012f * std::sin(9.f * share);
            points.add(foot
                       + Vec3 {gap * std::sin(angle),
                               height * (1.f - share) + 0.05f * share - 0.03f * (1.f - share),
                               gap * std::cos(angle)});
        }

        auto away = normalize(Vec3 {-way.x + 0.4f * way.z, 0.f, -way.z - 0.4f * way.x});
        auto across = Vec3 {away.z, 0.f, -away.x};
        points.add(foot + away * 0.12f + Vec3 {0.f, 0.0035f, 0.f});
        points.add(foot + away * 0.28f + across * 0.07f + Vec3 {0.f, 0.0032f, 0.f});
        points.add(foot + away * 0.46f - across * 0.05f + Vec3 {0.f, 0.0032f, 0.f});
        points.add(foot + away * 0.72f + across * 0.04f + Vec3 {0.f, 0.0032f, 0.f});
    }

    parts.cable = addCable(builder, points, parts.root);
    return parts;
}
} // namespace Avenger::Props
