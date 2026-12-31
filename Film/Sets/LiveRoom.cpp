#include "Film/Sets/LiveRoom.h"

#include "Film/Core/Shapes.h"
#include "Film/Kit/Canvas/Canvas.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Detail/MeshBuilder.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <utility>

namespace Avenger::Sets
{
namespace
{
using namespace Shapes;
using EACPModels::Material;

constexpr auto pi = std::numbers::pi_v<float>;

// The room in the bible's coordinates.
constexpr auto westX = 3.75f;
constexpr auto eastX = 6.95f;
constexpr auto southZ = 1.4f;
constexpr auto northZ = 5.2f;
constexpr auto width = eastX - westX;
constexpr auto depth = northZ - southZ;
constexpr auto height = 2.5f;
constexpr auto wallThickness = 0.15f;

// Along the west wall from its south end: the window, the door and the panel.
constexpr auto windowLeft = 2.85f - southZ;
constexpr auto windowRight = 4.2f - southZ;
constexpr auto windowBottom = 1.f;
constexpr auto windowTop = 1.95f;
constexpr auto doorLeft = 1.6f - southZ;
constexpr auto doorRight = 2.45f - southZ;
constexpr auto doorTop = 2.f;
constexpr auto trimWidth = 0.06f;
constexpr auto slopeBottom = 2.f;
constexpr auto slopeReach = 0.6f;
constexpr auto slopeStart = doorRight + trimWidth;
constexpr auto skirtingHeight = 0.07f;

// 0 to 1, the same every time.
float chance(int seed)
{
    auto bits = static_cast<std::uint32_t>(seed) * 2654435761u + 0x9e3779b9u;
    bits ^= bits >> 15;
    bits *= 2246822519u;
    bits ^= bits >> 13;
    bits *= 3266489917u;
    bits ^= bits >> 16;
    return static_cast<float>(bits % 65536u) / 65535.f;
}

float mixed(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

struct Paints
{
    explicit Paints(StageBuilder& builder)
    {
        auto foamLook = Materials::acousticFoam(builder, {0.142f, 0.15f, 0.134f});
        foam = builder.material(foamLook);

        auto cutLook = Materials::acousticFoam(builder, {0.5f, 0.5f, 0.47f});
        cutLook.name = "FoamCutEdge";
        cutFoam = builder.material(cutLook);

        white = builder.material(
            Materials::paintedWall(builder, {0.74f, 0.75f, 0.73f}, 0.15f, 0.45f));
        cream = builder.material(
            Materials::paintedWall(builder, {0.62f, 0.58f, 0.48f}, 0.5f, 0.82f));
        ceiling = builder.material(
            Materials::paintedWall(builder, {0.36f, 0.365f, 0.36f}, 0.5f, 0.82f));
        dark = builder.material(
            Materials::paintedWall(builder, {0.02f, 0.02f, 0.019f}, 0.5f, 0.82f));
        charcoal = builder.material(
            Materials::paintedWall(builder, {0.078f, 0.082f, 0.074f}, 0.15f, 0.5f));
        birch = builder.material(
            Materials::wood(builder,
                            {.tone = Materials::WoodTone::Birch,
                             .grain = Materials::Grain::AlongV}));
        birchTrim = builder.material(
            Materials::wood(builder,
                            {.tone = Materials::WoodTone::Maple,
                             .grain = Materials::Grain::AlongV}));
        floor = builder.material(Materials::floorboards(
            builder, {.tone = Materials::WoodTone::Oak, .wear = 0.35f}));
        chrome = builder.material(Materials::chrome(builder));
        nickel = builder.material(Materials::nickel(builder));
        plastic = builder.material(Materials::mattePlastic(builder));
        whitePlastic =
            builder.material(Materials::mattePlastic(builder, {0.68f, 0.67f, 0.62f}));
        cable = builder.material(
            Materials::glossyPlastic(builder, {0.022f, 0.022f, 0.023f}));
        blackMetal = builder.material(Materials::powderCoat(builder));
        hole = builder.material("Hole", {0.003f, 0.003f, 0.003f}, 0.9f);
    }

    MaterialHandle foam, cutFoam, white, cream, ceiling, dark, charcoal;
    MaterialHandle birch, birchTrim, floor, chrome, nickel;
    MaterialHandle plastic, whitePlastic, cable, blackMetal, hole;
};

// A builder with the room's materials and one parent, to say both only once.
struct Site
{
    NodeHandle add(const std::string& name,
                   Primitive mesh,
                   MaterialHandle material,
                   const TRS& placement = {}) const
    {
        return builder.add(name, std::move(mesh), material, placement, parent);
    }

    Site group(const std::string& name, const TRS& placement = {}) const
    {
        return {builder, paints, builder.group(name, placement, parent)};
    }

    StageBuilder& builder;
    const Paints& paints;
    NodeHandle parent;
};

Primitive upright(Primitive mesh)
{
    return transformed(std::move(mesh), at({}, turnX(90.f)));
}

// ---------------------------------------------------------------- the foam

struct Patch
{
    Vec2 low, high;
};

// Which sides of a patch show the pale inside of freshly cut foam.
struct PaleSides
{
    bool left = false, right = false, bottom = false, top = false;
};

// Convoluted ("egg crate") foam: rounded bumps in staggered rows, whose saddles
// are higher along one diagonal, so that they run together into slanting rows.
struct FoamWave
{
    // From bump to bump along a row; the next row is half of it further.
    static constexpr auto pitch = 0.063f;
    static constexpr auto base = 0.014f;
    static constexpr auto depth = 0.042f;
    static constexpr auto rowShare = 0.54f;

    // 0 at the bottom of the pits, 1 on the bumps.
    float level(const Vec2& point) const
    {
        auto a = angle(point.x, shiftX);
        auto b = angle(point.y, shiftY);
        return 0.5f
               + 0.5f
                     * (rowShare * std::cos(a - b)
                        + (1.f - rowShare) * std::cos(a + b));
    }

    float heightAt(const Vec2& point) const
    {
        return base + lift + depth * rounded(level(point));
    }

    Vec3 normalAt(const Vec2& point) const
    {
        constexpr auto step = 0.0008f;
        auto slope = [&](const Vec2& along)
        {
            return (heightAt(point + along * step) - heightAt(point - along * step))
                   / (2.f * step);
        };
        return normalize(Vec3 {-slope({1.f, 0.f}), -slope({0.f, 1.f}), 1.f});
    }

    // Plumper bumps than a plain wave, with narrower pits.
    static float rounded(float level)
    {
        return std::pow(std::max(level, 0.f), 0.7f);
    }

    static float angle(float distance, float shift)
    {
        return 2.f * pi * (distance / pitch + shift);
    }

    float shiftX = 0.f, shiftY = 0.f;
    float lift = 0.f;
};

// Foam sheets, all of one wall together. Pits are darkened in the vertex
// colours: they are too fine for the shadow maps.
class FoamLayer
{
public:
    // One sheet of foam. `divisions` is quads from bump to bump, an even number so
    // that they hit the tops of the bumps and the bottoms of the pits: 6 for close
    // ups, 4 elsewhere.
    void addSheet(const Patch& patch, int divisions, const PaleSides& pale)
    {
        auto seed = ++sheets * 17 + static_cast<int>(patch.low.x * 100.f);
        auto step = 1.f / static_cast<float>(divisions);
        auto wave = FoamWave {};
        wave.shiftX = step * std::floor(chance(seed) * static_cast<float>(divisions));
        wave.shiftY =
            step * std::floor(chance(seed + 1) * static_cast<float>(divisions));
        wave.lift = 0.004f * chance(seed + 2);

        auto shade = 0.92f + 0.16f * chance(seed + 3);
        auto spacing = FoamWave::pitch * step;
        auto columns = linesBetween(patch.low.x, patch.high.x, spacing);
        auto rows = linesBetween(patch.low.y, patch.high.y, spacing);
        auto first = static_cast<Shapes::Detail::Index>(shades.size());

        for (auto y: rows)
            for (auto x: columns)
            {
                auto point = Vec2 {x, y};
                bumps.vertex({x, y, wave.heightAt(point)}, wave.normalAt(point), point);
                shades.add(shade * openness(wave.level(point), divisions > 4));
            }

        auto stride = static_cast<Shapes::Detail::Index>(columns.size());

        for (int row = 0; row + 1 < rows.size(); ++row)
            for (int column = 0; column + 1 < columns.size(); ++column)
            {
                auto low = first + static_cast<Shapes::Detail::Index>(row) * stride
                           + static_cast<Shapes::Detail::Index>(column);

                // Split along the rows of bumps, or their crests are jagged.
                bumps.quad(low, low + 1, low + stride + 1, low + stride);
            }

        addCut(wave, columns, patch.low.y, true, -1.f, pale.bottom, shade);
        addCut(wave, columns, patch.high.y, true, 1.f, pale.top, shade);
        addCut(wave, rows, patch.low.x, false, -1.f, pale.left, shade);
        addCut(wave, rows, patch.high.x, false, 1.f, pale.right, shade);
    }

    // A part of a wall: sheets of a metre, butted together.
    void cover(const Patch& patch,
               const std::function<int(const Vec2&)>& divisionsAt,
               const PaleSides& pale = {})
    {
        constexpr auto sheetSize = 1.f;
        constexpr auto gap = 0.0015f;
        auto across = seamsBetween(patch.low.x, patch.high.x, sheetSize);
        auto up = seamsBetween(patch.low.y, patch.high.y, sheetSize);

        for (int row = 0; row + 1 < up.size(); ++row)
            for (int column = 0; column + 1 < across.size(); ++column)
            {
                auto isFirst = column == 0;
                auto isLast = column + 2 == across.size();
                auto isBottom = row == 0;
                auto isTop = row + 2 == up.size();
                auto sheet = Patch {{across[column] + gap, up[row] + gap},
                                    {across[column + 1] - gap, up[row + 1] - gap}};
                addSheet(sheet,
                         divisionsAt((sheet.low + sheet.high) * 0.5f),
                         {.left = pale.left && isFirst,
                          .right = pale.right && isLast,
                          .bottom = pale.bottom && isBottom,
                          .top = pale.top && isTop});
            }
    }

    void finish(const Site& site, const std::string& name)
    {
        auto mesh = bumps.finish();

        for (int i = 0; i < mesh.vertices.size(); ++i)
        {
            auto shade = shades[i];
            mesh.vertices[i].colour = {shade, shade, shade, 1.f};
        }

        site.add(name, std::move(mesh), site.paints.foam);

        if (hasPaleCuts)
            site.add(name + "CutEdge", paleCuts.finish(), site.paints.cutFoam);
    }

private:
    // How much of the light around it a point of the foam gets. A coarse sheet
    // smears its few points' shades and normals over whole bumps: its own curve
    // gives it a fine one's brightness, and nearly its contrast, once lit.
    static float openness(float level, bool isFine)
    {
        auto from = isFine ? 0.14f : 0.3f;
        auto over = isFine ? 0.62f : 0.5f;
        auto t = std::clamp((level - from) / over, 0.f, 1.f);
        return mixed(0.02f, isFine ? 1.f : 1.28f, t * t * (3.f - 2.f * t));
    }

    static Vector<float> linesBetween(float low, float high, float spacing)
    {
        auto lines = Vector<float> {};
        lines.add(low);

        for (auto index = static_cast<int>(std::ceil(low / spacing + 0.2f));
             static_cast<float>(index) * spacing < high - 0.2f * spacing;
             ++index)
            lines.add(static_cast<float>(index) * spacing);

        lines.add(high);
        return lines;
    }

    // Seams lie on whole metres of the wall, unless that leaves a sliver.
    static Vector<float> seamsBetween(float low, float high, float size)
    {
        constexpr auto sliver = 0.12f;
        auto seams = Vector<float> {};
        seams.add(low);

        for (auto seam = std::ceil((low + sliver) / size) * size; seam < high - sliver;
             seam += size)
            seams.add(seam);

        seams.add(high);
        return seams;
    }

    // The cut face along one side, from the wall up to the bumps.
    void addCut(const FoamWave& wave,
                const Vector<float>& lines,
                float side,
                bool isLevel,
                float direction,
                bool isPale,
                float shade)
    {
        auto normal =
            isLevel ? Vec3 {0.f, direction, 0.f} : Vec3 {direction, 0.f, 0.f};
        auto& target = isPale ? paleCuts : bumps;
        hasPaleCuts = hasPaleCuts || isPale;

        // Whether low-to-high runs counter-clockwise, seen from outside.
        auto isForward = isLevel == (direction < 0.f);
        auto previous = Array2 {};

        for (int i = 0; i < lines.size(); ++i)
        {
            auto point = isLevel ? Vec2 {lines[i], side} : Vec2 {side, lines[i]};
            auto top = wave.heightAt(point);
            auto along = Vec2 {lines[i], 0.f};
            auto current = Array2 {
                target.vertex({point.x, point.y, 0.f}, normal, along),
                target.vertex({point.x, point.y, top}, normal, along + Vec2 {0.f, top})};

            if (!isPale)
            {
                shades.add(0.1f * shade);
                shades.add(0.55f * shade * openness(wave.level(point), true));
            }

            if (i > 0 && isForward)
                target.quad(previous.low, current.low, current.high, previous.high);
            else if (i > 0)
                target.quad(current.low, previous.low, previous.high, current.high);

            previous = current;
        }
    }

    struct Array2
    {
        Shapes::Detail::Index low = 0, high = 0;
    };

    Shapes::Detail::MeshBuilder bumps, paleCuts;
    Vector<float> shades;
    int sheets = 0;
    bool hasPaleCuts = false;
};

int plainFoam(const Vec2&)
{
    return 4;
}

// Finer where cameras come close: at head height, along a stretch of a wall.
std::function<int(const Vec2&)> fineBetween(float from, float to)
{
    return [=](const Vec2& middle)
    {
        auto isFine =
            middle.y > 1.f && middle.y < 2.f && middle.x > from && middle.x < to;
        return isFine ? 6 : 4;
    };
}

// ---------------------------------------------------------------- small parts

Primitive box(const Vec3& size, float edge = 0.003f)
{
    return chamferedBox(size, edge);
}

// A one-sided piece of wall facing the room.
Primitive plaster(const Vec2& low, const Vec2& high, float z = 0.f)
{
    auto mesh = Shapes::Detail::MeshBuilder {};
    mesh.face(
        {{low.x, low.y, z}, {high.x, low.y, z}, {high.x, high.y, z}, {low.x, high.y, z}},
        {0.f, 0.f, 1.f});
    return mesh.finish();
}

// Upright ribs, the back at z = 0.
Primitive ribbedBoard(const Vec2& size, float pitch, float relief)
{
    auto wave = [=](float x, float)
    { return relief * std::pow(std::abs(std::cos(pi * x / pitch)), 0.35f); };

    return upright(
        sheet(size.x,
              size.y,
              wave,
              {.columns = static_cast<int>(std::lround(size.x / pitch * 12.f)),
               .rows = 1,
               .thickness = 0.012f,
               .flatBack = true}));
}

struct CoilSettings
{
    float width = 0.35f;
    float height = 0.42f;
    float thickness = 0.09f;
    float radius = 0.0036f;
    int turns = 15;
    int seed = 1;
};

// A cable wound up and hung on a hook at the origin, against a wall behind it.
Primitive cableCoil(const CoilSettings& settings)
{
    constexpr auto samples = 24;
    auto path = Vector<Vec3> {};

    auto wander = [&](int turn, int channel)
    { return chance(settings.seed * 1000 + turn * 7 + channel) * 2.f - 1.f; };

    for (int i = 0; i <= settings.turns * samples; ++i)
    {
        auto turn = i / samples;
        auto share = static_cast<float>(i % samples) / static_cast<float>(samples);
        auto eased = share * share * (3.f - 2.f * share);
        auto drift = [&](int channel)
        { return mixed(wander(turn, channel), wander(turn + 1, channel), eased); };

        auto angle = 2.f * pi * share;
        auto halfWidth = 0.5f * settings.width * (0.84f + 0.17f * drift(0));
        auto halfHeight = 0.5f * settings.height * (0.88f + 0.12f * drift(1));

        // Drawn together at the hook, spread out where it hangs.
        auto spread = 0.5f - 0.5f * std::cos(angle);
        path.add(
            {halfWidth * std::sin(angle) * (0.72f + 0.28f * spread)
                 + 0.02f * drift(2) * spread,
             -halfHeight * (1.f - std::cos(angle)) + 0.008f * drift(3),
             0.02f + settings.thickness * (0.2f + 0.8f * spread) * 0.5f * (1.f + drift(4))});
    }

    return sweep(path, settings.radius, {.smooth = false, .around = 6});
}

// The tie around its top, the tail and a hook.
void addCableCoil(const Site& site,
                  const std::string& name,
                  const CoilSettings& settings,
                  const TRS& placement)
{
    auto coil = site.group(name, placement);
    const auto& paints = coil.paints;
    coil.add("Cable", cableCoil(settings), paints.cable);

    auto depthAtTop = 0.02f + 0.1f * settings.thickness;
    coil.add("Tie",
             torus(0.021f, 0.007f, {.segments = 20, .around = 8}),
             paints.plastic,
             at({0.035f, -0.018f, depthAtTop}, turnZ(68.f)));
    coil.add("Hook",
             sweep(roundedPath({{0.f, 0.03f, -0.045f},
                                {0.f, 0.f, -0.02f},
                                {0.f, -0.012f, 0.05f},
                                {0.f, 0.03f, 0.055f}},
                               0.012f,
                               5),
                   0.003f,
                   {.smooth = false, .around = 8}),
             paints.nickel);

    auto drop = settings.height;
    coil.add("Tail",
             sweep({{0.04f, -0.02f, depthAtTop + 0.015f},
                    {0.06f, -0.3f * drop, settings.thickness + 0.015f},
                    {0.045f, -0.8f * drop, settings.thickness + 0.02f},
                    {0.07f, -1.2f * drop, 0.07f}},
                   settings.radius,
                   {.around = 7}),
             paints.cable);
    coil.add("Plug",
             lathe({{0.f, 0.f},
                    {0.0028f, 0.002f},
                    {0.0028f, 0.03f},
                    {0.0085f, 0.031f},
                    {0.0085f, 0.066f},
                    {0.005f, 0.075f},
                    {0.f, 0.075f}},
                   {.segments = 14}),
             paints.nickel,
             at({0.07f, -1.2f * drop - 0.07f, 0.07f}));
}

// ---------------------------------------------------------------- west wall

void addWindow(const Site& west, LiveRoomParts& parts)
{
    const auto& paints = west.paints;
    auto size = Vec2 {windowRight - windowLeft, windowTop - windowBottom};
    auto window = west.group("Window",
                             at({0.5f * (windowLeft + windowRight),
                                 0.5f * (windowBottom + windowTop),
                                 0.f}));
    parts.window = window.parent;

    // Thin: the takes' cameras are fitted to its outer edge.
    constexpr auto casingWidth = 0.022f;
    constexpr auto sashWidth = 0.014f;
    window.add("Casing", frame(size, casingWidth, 0.03f, 0.004f), paints.white);

    // The lining through the wall.
    auto inner = size - Vec2 {1.f, 1.f} * (2.f * casingWidth - 0.01f);
    auto lining = Vector<Primitive> {};

    for (auto side: {-1.f, 1.f})
    {
        lining.add(transformed(box({0.02f, inner.y + 0.04f, wallThickness}),
                               at({side * (0.5f * inner.x + 0.01f), 0.f, -0.075f})));
        lining.add(transformed(box({inner.x, 0.02f, wallThickness}),
                               at({0.f, side * (0.5f * inner.y + 0.01f), -0.075f})));
    }

    window.add("Lining", merged(lining), paints.white);
    window.add("Sash",
               frame(inner, sashWidth, 0.04f, 0.004f),
               paints.white,
               at({0.f, 0.f, -0.085f}));
    window.add("Seal",
               frame(inner - Vec2 {1.f, 1.f} * (2.f * sashWidth - 0.004f),
                     0.006f,
                     0.034f,
                     0.001f),
               paints.plastic,
               at({0.f, 0.f, -0.085f}));
    window.add("Ledge",
               roundedBox({size.x - 0.05f, 0.024f, 0.12f}, 0.005f),
               paints.white,
               at({0.f, -0.5f * size.y + casingWidth, 0.005f}));

    auto glass = Materials::clearGlass(west.builder);
    parts.glass = window.add("Glass",
                             makeBox({inner.x - 2.f * sashWidth + 0.01f,
                                      inner.y - 2.f * sashWidth + 0.01f,
                                      0.006f}),
                             west.builder.material(glass),
                             at({0.f, 0.f, -0.085f}));

    // A thin cable across the corner of the glass.
    window.add("Wire",
               sweep({{0.42f, -0.36f, 0.05f},
                      {0.47f, -0.15f, 0.045f},
                      {0.5f, 0.12f, 0.05f},
                      {0.56f, 0.34f, 0.055f},
                      {0.6f, 0.5f, 0.07f}},
                     0.0025f,
                     {.around = 7}),
               paints.cable);
}

void addBirchDoor(const Site& west, LiveRoomParts& parts)
{
    const auto& paints = west.paints;
    auto middle = 0.5f * (doorLeft + doorRight);
    auto opening = doorRight - doorLeft;

    auto trim = Vector<Primitive> {};
    auto trimHeight = doorTop + trimWidth;

    for (auto side: {-1.f, 1.f})
        trim.add(transformed(
            roundedBox({trimWidth, trimHeight, wallThickness + 0.03f}, 0.004f, 2),
            at({middle + side * 0.5f * (opening + trimWidth),
                0.5f * trimHeight,
                -0.5f * wallThickness + 0.015f})));

    west.add("DoorTrim", merged(trim), paints.birchTrim);
    west.add("DoorHead",
             transformed(roundedBox({trimWidth, opening, wallThickness + 0.03f}, 0.004f, 2),
                         at({}, turnZ(90.f))),
             paints.birchTrim,
             at({middle, doorTop + 0.5f * trimWidth, -0.5f * wallThickness + 0.015f}));
    west.add("WhiteStrip",
             box({opening + 2.f * trimWidth, 0.1f, 0.02f}),
             paints.white,
             at({middle, trimHeight + 0.05f, 0.01f}));
    west.add("Threshold",
             box({opening, 0.012f, wallThickness}),
             paints.birchTrim,
             at({middle, 0.006f, -0.5f * wallThickness}));

    auto door = west.group("BirchDoor", at({doorLeft, 0.f, -0.045f}));
    parts.birchDoor = door.parent;
    auto leaf = Vec3 {opening - 0.006f, doorTop - 0.016f, 0.042f};
    door.add("Leaf",
             roundedBox(leaf, 0.003f, 2),
             paints.birch,
             at({0.5f * opening, 0.5f * leaf.y + 0.013f, 0.f}));

    for (auto side: {-1.f, 1.f})
    {
        auto plate = side * (0.5f * leaf.z + 0.003f);
        auto name = std::string(side > 0.f ? "Room" : "Far");
        door.add(name + "Plate",
                 roundedBox({0.04f, 0.2f, 0.006f}, 0.0025f, 2),
                 paints.nickel,
                 at({opening - 0.065f, 1.02f, plate}));
        door.add(name + "Lever",
                 sweep(roundedPath({{0.f, 0.f, 0.f},
                                    {0.f, 0.f, side * 0.05f},
                                    {-0.12f, 0.f, side * 0.05f}},
                                   0.015f,
                                   6),
                       0.009f,
                       {.smooth = false, .around = 14}),
                 paints.nickel,
                 at({opening - 0.065f, 1.06f, plate}));
    }

    for (auto y: {0.22f, 1.f, 1.78f})
        door.add("Hinge",
                 frustum(0.007f, 0.007f, 0.09f, {.edge = 0.002f, .segments = 14}),
                 paints.nickel,
                 at({0.f, y - 0.045f, 0.5f * leaf.z + 0.004f}));
}

void addWestWall(const Site& west, LiveRoomParts& parts)
{
    const auto& paints = west.paints;
    auto doorOuterLeft = doorLeft - trimWidth;

    west.add("Plaster",
             merged({plaster({0.f, 0.f}, {doorLeft, height}),
                     plaster({doorLeft, doorTop}, {doorRight, height}),
                     plaster({doorRight, 0.f}, {windowLeft, height}),
                     plaster({windowLeft, 0.f}, {windowRight, windowBottom + 0.01f}),
                     plaster({windowLeft, windowTop - 0.01f}, {windowRight, height}),
                     plaster({windowRight, 0.f}, {depth, height})}),
             paints.dark);

    auto foam = FoamLayer {};
    auto fine = fineBetween(0.f, depth);
    foam.cover({{0.f, skirtingHeight}, {doorOuterLeft, height}}, plainFoam);
    foam.cover({{doorOuterLeft, doorTop + trimWidth + 0.1f}, {slopeStart, height}},
               plainFoam);
    foam.cover({{slopeStart, skirtingHeight}, {windowLeft, slopeBottom}},
               fine,
               {.right = true});
    foam.cover({{windowLeft, skirtingHeight}, {windowRight, windowBottom}},
               plainFoam,
               {.top = true});
    foam.addSheet({{windowLeft, windowTop}, {windowRight, slopeBottom}},
                  6,
                  {.bottom = true});
    foam.cover({{windowRight, skirtingHeight}, {windowRight + 0.1f, slopeBottom}},
               fine,
               {.left = true});
    foam.cover({{3.6f, skirtingHeight}, {depth, slopeBottom}}, fine);
    foam.finish(west, "WestFoam");

    // The slanting edge of the ceiling, above everything but the door.
    auto rise = height - slopeBottom;
    auto angle = std::atan2(slopeReach, rise) * 180.f / pi;
    auto slope = west.group("Slope", at({0.f, slopeBottom, 0.f}, turnX(angle)));
    auto slopeFoam = FoamLayer {};
    slopeFoam.cover({{slopeStart, 0.012f}, {depth, std::hypot(rise, slopeReach)}},
                    plainFoam);
    slopeFoam.finish(slope, "SlopeFoam");

    auto cheek = Shapes::Detail::MeshBuilder {};
    cheek.face({{slopeStart, slopeBottom, 0.f},
                {slopeStart, height, 0.f},
                {slopeStart, height, slopeReach}},
               {-1.f, 0.f, 0.f});
    west.add("SlopeCheek", cheek.finish(), paints.charcoal);

    addWindow(west, parts);
    addBirchDoor(west, parts);

    // Ribs up to the singer's chin, a smooth board from there on.
    constexpr auto ribsTop = 1.56f;
    west.add("RibbedPanel",
             ribbedBoard({0.7f, ribsTop - skirtingHeight}, 0.04f, 0.012f),
             paints.charcoal,
             at({3.25f, 0.5f * (ribsTop + skirtingHeight), 0.005f}));
    west.add("SmoothPanel",
             roundedBox({0.7f, slopeBottom - ribsTop, 0.022f}, 0.002f, 2),
             paints.charcoal,
             at({3.25f, 0.5f * (slopeBottom + ribsTop), 0.011f}));

    auto coils = west.group("WindowCable", at({3.f, 1.76f, 0.05f}));
    parts.windowCable = coils.parent;
    addCableCoil(coils, "CoilA", {.turns = 17, .seed = 3}, {});
    addCableCoil(coils,
                 "CoilB",
                 {.width = 0.27f, .height = 0.5f, .thickness = 0.05f, .turns = 8, .seed = 8},
                 at({0.05f, 0.012f, 0.045f}, turnZ(-4.f)));
}

// ---------------------------------------------------------------- north wall

// Round three-hole sockets in a row, two of them in use.
void addSocketStrip(const Site& north, LiveRoomParts& parts)
{
    const auto& paints = north.paints;

    // At waist height, lower than in the bible: measured in shots 010 and 076.
    constexpr auto stripHeight = 0.82f;
    constexpr auto toFloor = 0.007f - stripHeight;
    auto strip = north.group("SocketStrip", at({5.45f - westX, stripHeight, 0.055f}));
    parts.socketStrip = strip.parent;
    strip.add("Body", roundedBox({0.5f, 0.09f, 0.036f}, 0.008f, 4), paints.whitePlastic);

    auto rim = strip.builder.mesh("SocketRim",
                                  upright(torus(0.0215f, 0.002f, {.segments = 32, .around = 8})),
                                  strip.builder.material(Materials::mattePlastic(
                                      strip.builder, {0.16f, 0.155f, 0.14f})));
    auto well = strip.builder.mesh(
        "SocketWell", upright(disc(0.0205f, 32)), paints.whitePlastic);
    auto hole = strip.builder.mesh("SocketHole", upright(disc(0.0032f, 12)), paints.hole);
    auto front = 0.0182f;

    for (int i = 0; i < 5; ++i)
    {
        auto x = -0.19f + 0.09f * static_cast<float>(i);
        strip.builder.add("Rim", rim, at({x, 0.f, front}), strip.parent);
        strip.builder.add("Well", well, at({x, 0.f, front + 0.0002f}), strip.parent);

        for (auto offset: {Vec2 {-0.0095f, 0.004f}, {0.0095f, 0.004f}, {0.f, -0.01f}})
            strip.builder.add("Hole",
                              hole,
                              at({x + offset.x, offset.y, front + 0.0005f}),
                              strip.parent);
    }

    auto plugMesh = upright(lathe({{0.f, 0.f},
                                   {0.019f, 0.f},
                                   {0.0195f, 0.012f},
                                   {0.013f, 0.03f},
                                   {0.006f, 0.05f},
                                   {0.f, 0.05f}},
                                  {.segments = 28, .edge = 0.0015f}));

    for (auto socket: {1, 4})
    {
        auto x = -0.19f + 0.09f * static_cast<float>(socket);
        strip.add("Plug", plugMesh, paints.plastic, at({x, 0.f, front}));
        strip.add("Lead",
                  sweep({{x, 0.f, front + 0.045f},
                         {x + 0.004f, -0.02f, front + 0.075f},
                         {x + 0.012f, -0.16f, 0.055f},
                         {x - 0.01f, -0.42f, 0.03f},
                         {x + 0.03f, toFloor + 0.143f, 0.035f},
                         {x + 0.045f, toFloor + 0.008f, 0.09f},
                         {x + 0.05f, toFloor, 0.17f},
                         {x - 0.02f, toFloor, 0.3f}},
                        0.0035f,
                        {.around = 8}),
                  paints.cable);
    }

    // The strip's own cable comes down a sheet's seam from the ceiling.
    parts.hangingCord = north.add(
        "HangingCord",
        sweep({{1.55f, height, 0.07f},
               {1.545f, 2.1f, 0.066f},
               {1.552f, 1.7f, 0.068f},
               {1.54f, stripHeight + 0.2f, 0.066f},
               {1.545f, stripHeight + 0.04f, 0.06f}},
              0.003f,
              {.around = 8}),
        north.builder.material(
            Materials::mattePlastic(north.builder, {0.42f, 0.38f, 0.24f})));
}

void addJackBox(const Site& north, LiveRoomParts& parts)
{
    const auto& paints = north.paints;
    auto jacks = north.group("JackBox", at({4.f - westX, 0.9f, 0.055f}));
    parts.jackBox = jacks.parent;

    // Face, legends and all are one print on a folded steel box.
    auto face = Canvas {512, 512};
    face.clear(hex(0x17181a));
    auto ink = hex(0xc9ccca);

    for (int row = 0; row < 4; ++row)
        for (int column = 0; column < 4; ++column)
        {
            auto centre = Vec2 {82.f + 116.f * static_cast<float>(column),
                                88.f + 116.f * static_cast<float>(row)};
            face.fillRoundedRect(
                {centre.x - 42.f, centre.y - 40.f, 84.f, 84.f}, 6.f, hex(0x9da19f));
            face.drawText(std::to_string(row * 4 + column + 1),
                          centre + Vec2 {0.f, -53.f},
                          18.f,
                          ink,
                          {.align = TextAlign::Centre, .anchor = TextAnchor::Middle});
        }

    face.addGrain({.speckle = 0.1f, .blotches = 0.12f});
    jacks.add("Body", roundedBox({0.22f, 0.22f, 0.06f}, 0.004f, 3), paints.blackMetal);
    jacks.add("Face",
              makePanel(0.21f, 0.21f),
              printMaterial(jacks.builder, "JackBoxFace", face, 0.5f),
              at({0.f, 0.f, 0.0305f}));

    auto socket = jacks.builder.mesh("Jack",
                                     upright(lathe({{0.0155f, 0.f},
                                                    {0.0155f, 0.003f},
                                                    {0.0125f, 0.0035f},
                                                    {0.0115f, 0.007f},
                                                    {0.0105f, 0.008f},
                                                    {0.0075f, 0.008f},
                                                    {0.0075f, 0.001f}},
                                                   {.segments = 28})),
                                     paints.nickel);
    auto hole = jacks.builder.mesh("JackHole", upright(disc(0.0078f, 20)), paints.hole);

    for (int row = 0; row < 4; ++row)
        for (int column = 0; column < 4; ++column)
        {
            auto scale = 0.21f / 512.f;
            auto x = (82.f + 116.f * static_cast<float>(column) - 256.f) * scale;
            auto y = (256.f - 88.f - 116.f * static_cast<float>(row)) * scale;
            jacks.builder.add("Jack", socket, at({x, y, 0.031f}), jacks.parent);
            jacks.builder.add("JackHole", hole, at({x, y, 0.0325f}), jacks.parent);
        }

    for (auto x: {-0.1f, 0.1f})
        for (auto y: {-0.1f, 0.1f})
            jacks.add("Screw",
                      upright(lathe({{0.f, 0.f}, {0.004f, 0.f}, {0.003f, 0.0018f}, {0.f, 0.0022f}},
                                    {.segments = 14})),
                      paints.nickel,
                      at({x, y, 0.0308f}));

    jacks.add("Trunk",
              sweep({{-0.02f, -0.1f, 0.f},
                     {-0.025f, -0.3f, 0.01f},
                     {0.01f, -0.6f, 0.005f},
                     {0.f, -0.84f, 0.01f},
                     {0.05f, -0.885f, 0.08f}},
                    0.0075f,
                    {.around = 10}),
              paints.cable);
}

void addGreyDoor(const Site& north, LiveRoomParts& parts)
{
    const auto& paints = north.paints;
    auto door = north.group("GreyDoor", at({width - 0.325f, 0.f, 0.f}));
    parts.greyDoor = door.parent;
    door.add("Leaf",
             roundedBox({0.65f, 2.1f, 0.05f}, 0.004f, 2),
             paints.charcoal,
             at({0.f, 1.05f, 0.025f}));

    // A ribbed lower half and boards screwed over the upper one.
    door.add("Ribs",
             ribbedBoard({0.6f, 1.12f}, 0.075f, 0.008f),
             paints.charcoal,
             at({0.f, 0.63f, 0.05f}));
    door.add("UpperBoard",
             roundedBox({0.58f, 0.44f, 0.016f}, 0.003f, 2),
             paints.charcoal,
             at({-0.01f, 1.45f, 0.058f}));
    door.add("TopBoard",
             roundedBox({0.46f, 0.36f, 0.014f}, 0.003f, 2),
             paints.charcoal,
             at({0.05f, 1.87f, 0.057f}));

    for (auto spot: {Vec3 {-0.27f, 1.64f, 0.f},
                     {0.25f, 1.64f, 0.f},
                     {-0.27f, 1.26f, 0.f},
                     {0.25f, 1.26f, 0.f}})
        door.add("Screw",
                 upright(lathe({{0.f, 0.f}, {0.0045f, 0.f}, {0.0035f, 0.0015f}, {0.f, 0.002f}},
                               {.segments = 14})),
                 paints.nickel,
                 at({spot.x, spot.y, 0.066f}));
}

void addNorthWall(const Site& north, LiveRoomParts& parts)
{
    north.add("Plaster", plaster({0.f, 0.f}, {width, height}), north.paints.dark);

    auto doorStart = width - 0.65f;
    auto foam = FoamLayer {};
    foam.cover({{0.f, skirtingHeight}, {doorStart, height}}, fineBetween(1.f, width));
    foam.cover({{doorStart, 2.1f}, {width, height}}, plainFoam);
    foam.finish(north, "NorthFoam");

    addSocketStrip(north, parts);
    addJackBox(north, parts);
    addGreyDoor(north, parts);
}

// ---------------------------------------------------------------- south wall

// A broad nib held at a slant, which is what makes black letter.
void drawNib(Canvas& canvas, const Points& path, float nib, const Paint& ink)
{
    auto edge = Vec2 {0.5f * nib * 0.77f, -0.5f * nib * 0.64f};

    for (int i = 0; i + 1 < static_cast<int>(path.size()); ++i)
    {
        auto from = path[static_cast<std::size_t>(i)];
        auto to = path[static_cast<std::size_t>(i + 1)];
        auto outline = Points {};
        outline.push_back(from - edge);
        outline.push_back(from + edge);
        outline.push_back(to + edge);
        outline.push_back(to - edge);
        canvas.fillPolygon(outline, ink);
    }
}

// Our own: a word in black letter under a rising sun, gold and red on midnight
// blue.
Canvas makeBannerArt()
{
    auto art = Canvas {1280, 1152, 1.28f};
    art.clear(hex(0x141926));

    auto gold = Paint::linear({0.f, 380.f}, {0.f, 720.f}, hex(0xf0d47c), hex(0xb98a2c));
    auto red = Paint {hex(0xa02320)};
    auto centre = Vec2 {500.f, 330.f};

    for (int i = 0; i < 13; ++i)
    {
        auto angle = pi * (0.06f + 0.88f * static_cast<float>(i) / 12.f);
        auto isLong = i % 2 == 0;
        auto along = Vec2 {-std::cos(angle), -std::sin(angle)};
        auto across = Vec2 {-along.y, along.x};
        auto tip = centre + along * (isLong ? 270.f : 200.f);
        auto foot = centre + along * 120.f;
        auto ray = Points {};
        ray.push_back(foot - across * 15.f);
        ray.push_back(tip);
        ray.push_back(foot + across * 15.f);
        art.fillPolygon(ray, isLong ? red : gold);
    }

    art.fillCircle(centre, 104.f, red);
    art.fillCircle(centre + Vec2 {0.f, 14.f}, 88.f, hex(0x141926));
    art.fillRect({330.f, 336.f, 340.f, 110.f}, hex(0x141926));

    auto stroke = [&](std::initializer_list<Vec2> points, float nib = 50.f)
    { drawNib(art, Points {points}, nib, gold); };

    // V I G I L
    stroke({{90.f, 400.f}, {130.f, 430.f}, {130.f, 640.f}, {175.f, 690.f}});
    stroke({{215.f, 405.f}, {250.f, 440.f}, {250.f, 610.f}, {175.f, 690.f}});
    stroke({{335.f, 430.f}, {365.f, 455.f}, {365.f, 660.f}, {395.f, 685.f}});
    stroke({{600.f, 445.f}, {545.f, 405.f}, {470.f, 470.f}, {470.f, 640.f}, {520.f, 690.f}});
    stroke({{520.f, 690.f}, {600.f, 640.f}, {600.f, 560.f}, {550.f, 540.f}});
    stroke({{700.f, 430.f}, {730.f, 455.f}, {730.f, 660.f}, {760.f, 685.f}});
    stroke({{830.f, 385.f}, {860.f, 415.f}, {860.f, 640.f}, {895.f, 680.f}, {950.f, 630.f}});
    stroke({{300.f, 385.f}, {380.f, 385.f}}, 24.f);
    stroke({{665.f, 385.f}, {745.f, 385.f}}, 24.f);

    // A flourish below, and a small line of capitals.
    art.drawCurve({{120.f, 770.f}, {300.f, 740.f}, {500.f, 775.f}, {700.f, 740.f}, {880.f, 770.f}},
                  9.f,
                  red);
    art.drawText("KEEP THE LONG WATCH",
                 {500.f, 835.f},
                 36.f,
                 hex(0xc9b98a),
                 {.align = TextAlign::Centre,
                  .anchor = TextAnchor::Middle,
                  .bold = true,
                  .letterSpacing = 0.18f});
    art.strokeRect({26.f, 26.f, 948.f, 848.f}, 5.f, hex(0x8a6a2a));
    art.addGrain({.speckle = 0.1f, .blotches = 0.14f});
    return art;
}

// Hangs from its top corners at y = 0, one picture over all of it.
Primitive bannerCloth(const Vec2& size)
{
    constexpr auto columns = 40;
    constexpr auto rows = 28;
    auto fold = [&](float u, float v)
    {
        // It sags between the eyelets, and hangs in soft upright folds.
        auto droop = v * v;
        auto wave = 0.02f * std::sin(u * 9.f + 0.6f) + 0.009f * std::sin(u * 21.f + v * 2.f);
        auto curl = 0.03f * std::pow(std::abs(2.f * u - 1.f), 4.f) * v;
        return Vec3 {(u - 0.5f) * size.x * (1.f - 0.012f * droop),
                     -v * size.y - 0.018f * std::pow(std::sin(pi * u), 2.f) * (1.f - 0.5f * v),
                     0.018f + wave * (0.35f + 0.65f * v) + curl};
    };

    auto cloth = Shapes::Detail::MeshBuilder {};
    cloth.grid(columns,
               rows,
               [&](int column, int row)
               {
                   auto u = static_cast<float>(column) / columns;
                   auto v = 1.f - static_cast<float>(row) / rows;
                   constexpr auto step = 0.004f;
                   auto across = fold(u + step, v) - fold(u - step, v);
                   auto up = fold(u, v - step) - fold(u, v + step);
                   cloth.vertex(fold(u, v), normalize(cross(across, up)), {u, 1.f - v});
               });

    // The weave in metres, the picture over all of it.
    auto mesh = cloth.finish();

    for (auto& vertex: mesh.vertices)
    {
        vertex.uv1 = vertex.uv0;
        vertex.uv0 = {vertex.uv0.x * size.x, vertex.uv0.y * size.y};
    }

    return mesh;
}

void addBanner(const Site& cupboards, LiveRoomParts& parts, const Vec3& position)
{
    auto banner = cupboards.group("Banner", at(position));
    parts.banner = banner.parent;
    auto size = Vec2 {1.f, 0.9f};
    auto cloth = bannerCloth(size);
    banner.add("Cloth",
               cloth,
               banner.builder.material(Materials::clothPrint(
                   banner.builder, "BannerArt", toImage(makeBannerArt(), "BannerArt"))));
    banner.add("ClothBack",
               transformed(flipped(cloth), at({0.f, 0.f, -0.001f})),
               banner.builder.material(Materials::wovenFabric(
                   banner.builder, {.colour = {0.008f, 0.01f, 0.018f}})));

    for (auto side: {-1.f, 1.f})
    {
        auto x = side * 0.475f;
        banner.add("Eyelet",
                   upright(torus(0.009f, 0.0025f, {.segments = 24, .around = 8})),
                   banner.paints.nickel,
                   at({x, -0.025f, 0.03f}));
        banner.add("Cord",
                   sweep({{x, -0.025f, 0.032f},
                          {x + side * 0.012f, 0.03f, 0.022f},
                          {x + side * 0.004f, 0.075f, 0.012f}},
                         0.0022f,
                         {.around = 7}),
                   banner.paints.whitePlastic);
    }
}

void addCupboards(const Site& south, LiveRoomParts& parts, bool hasBanner)
{
    const auto& paints = south.paints;
    auto size = Vec3 {1.8f, 0.6f, 0.35f};
    auto cupboards = south.group("Cupboards", at({eastX - 4.9f, 2.1f, 0.f}));
    parts.cupboards = cupboards.parent;

    auto doorThickness = 0.018f;
    auto carcass = size.z - doorThickness - 0.002f;
    cupboards.add("Carcass",
                  box({size.x, size.y, carcass}, 0.0015f),
                  paints.birch,
                  at({0.f, 0.f, 0.5f * carcass}));

    auto leaf = size.x / 4.f;

    // Their lower ends are 5 cm above the doors' lower edges.
    auto handleHeight = -0.5f * size.y + 0.05f + 0.066f;

    for (int i = 0; i < 4; ++i)
    {
        auto x = (static_cast<float>(i) - 1.5f) * leaf;
        auto front = size.z - 0.5f * doorThickness;

        // Each cut from another part of the veneer.
        auto door = roundedBox({leaf - 0.004f, size.y - 0.004f, doorThickness}, 0.002f, 2);

        for (auto& vertex: door.vertices)
            vertex.uv0 = vertex.uv0 + Vec2 {0.17f * static_cast<float>(i), 0.f};

        cupboards.add("Door" + std::to_string(i + 1),
                      std::move(door),
                      paints.birch,
                      at({x, 0.f, front}));

        auto side = i % 2 == 0 ? 1.f : -1.f;
        cupboards.add("Handle",
                      sweep(bezier({0.f, -0.064f, 0.f},
                                   {0.f, -0.05f, 0.042f},
                                   {0.f, 0.05f, 0.042f},
                                   {0.f, 0.064f, 0.f},
                                   20),
                            0.005f,
                            {.smooth = false, .around = 12}),
                      paints.chrome,
                      at({x + side * (0.5f * leaf - 0.045f), handleHeight, size.z}));
    }

    // The bible's banner: x 4.6 to 5.6, y 1.1 to 2.0.
    if (hasBanner)
        addBanner(cupboards, parts, {4.9f - 5.1f, 2.f - 2.1f, size.z + 0.002f});
}

// A lone tower on a hill at dusk.
Canvas makePictureArt()
{
    auto art = Canvas {640, 448};
    art.clear(hex(0x20202a));
    art.fillRect({0.f, 0.f, 640.f, 448.f},
                 Paint::linear({0.f, 0.f}, {0.f, 330.f}, hex(0x1b2233), hex(0x8a5a3a)));
    art.fillCircle({430.f, 190.f}, 46.f, hex(0xd9b98a));
    art.fillCurve({{-40.f, 460.f}, {40.f, 330.f}, {210.f, 270.f}, {360.f, 330.f}, {520.f, 300.f}, {690.f, 350.f}, {690.f, 480.f}},
                  hex(0x15161a));
    art.fillRect({196.f, 150.f, 34.f, 140.f}, hex(0x101114));
    art.fillPolygon({{186.f, 152.f}, {213.f, 100.f}, {240.f, 152.f}}, hex(0x101114));
    art.addGrain({.speckle = 0.08f, .blotches = 0.12f});
    return art;
}

void addPicture(const Site& south, LiveRoomParts& parts)
{
    auto picture = south.group("Picture", at({0.45f, 2.25f, 0.045f}, turnX(3.f)));
    parts.picture = picture.parent;
    picture.add("Frame",
                frame({0.5f, 0.36f}, 0.028f, 0.022f, 0.004f),
                south.paints.blackMetal);
    picture.add("Print",
                makePanel(0.446f, 0.306f),
                printMaterial(picture.builder, "PictureArt", makePictureArt(), 0.35f));
}

void addSouthWall(const Site& south, LiveRoomParts& parts, bool hasWallArt)
{
    const auto& paints = south.paints;
    constexpr auto ledgeEnd = 1.1f;
    constexpr auto ledgeHeight = 2.f;
    auto cupboardLeft = eastX - 5.8f;
    auto cupboardRight = eastX - 4.f;
    auto boardLeft = eastX - 4.95f;
    auto boardRight = eastX - 4.45f;

    south.add("Plaster",
              merged({plaster({0.f, 0.f}, {ledgeEnd, ledgeHeight}),
                      plaster({ledgeEnd, 0.f}, {width, height})}),
              paints.dark);
    south.add("CreamWall",
              plaster({0.f, ledgeHeight}, {ledgeEnd, height}, 0.03f),
              paints.cream);
    south.add("CreamLedge",
              roundedBox({ledgeEnd, 0.03f, 0.1f}, 0.006f, 3),
              paints.cream,
              at({0.5f * ledgeEnd, ledgeHeight, 0.05f}));

    auto foam = FoamLayer {};
    foam.cover({{0.f, skirtingHeight}, {ledgeEnd, ledgeHeight - 0.016f}}, plainFoam);
    foam.cover({{ledgeEnd, skirtingHeight}, {boardLeft, 1.8f}}, plainFoam);
    foam.cover({{boardRight, skirtingHeight}, {width, 1.8f}}, plainFoam);
    foam.cover({{cupboardRight, 1.8f}, {width, height}}, plainFoam);
    foam.finish(south, "SouthFoam");

    south.add("CreamBoard",
              roundedBox({boardRight - boardLeft - 0.004f, 1.8f - skirtingHeight, 0.03f}, 0.003f, 2),
              paints.cream,
              at({0.5f * (boardLeft + boardRight), 0.5f * (1.8f + skirtingHeight), 0.015f}));
    south.add("AboveCupboards",
              plaster({cupboardLeft, 2.4f}, {cupboardRight, height}, 0.03f),
              paints.cream);
    south.add("WallBox",
              roundedBox({0.12f, 0.12f, 0.04f}, 0.008f, 4),
              paints.whitePlastic,
              at({0.62f, 1.84f, 0.06f}));
    south.add("WallBoxLid",
              roundedBox({0.1f, 0.1f, 0.004f}, 0.0018f, 2),
              paints.whitePlastic,
              at({0.62f, 1.84f, 0.0815f}));

    if (hasWallArt)
        addPicture(south, parts);

    addCupboards(south, parts, hasWallArt);

    auto coils = south.group("CupboardCables", at({eastX - 4.05f, 1.68f, 0.05f}));
    parts.cupboardCables = coils.parent;
    addCableCoil(coils,
                 "CoilA",
                 {.width = 0.24f, .height = 0.34f, .turns = 13, .seed = 21},
                 at({-0.11f, 0.f, 0.f}));
    addCableCoil(coils,
                 "CoilB",
                 {.width = 0.22f, .height = 0.42f, .thickness = 0.07f, .turns = 9, .seed = 34},
                 at({0.1f, 0.03f, 0.f}));
}

// ---------------------------------------------------------------- shell

void addFloorAndCeiling(const Site& room, LiveRoomParts& parts)
{
    const auto& paints = room.paints;
    auto middle = fromBible(0.5f * (westX + eastX), 0.f, 0.5f * (southZ + northZ));
    auto floor = Shapes::Detail::MeshBuilder {};
    auto low = fromBible(westX - 0.02f, 0.f, southZ);
    auto high = fromBible(eastX, 0.f, northZ);
    floor.face({{low.x, 0.f, low.z}, {high.x, 0.f, low.z}, {high.x, 0.f, high.z}, {low.x, 0.f, high.z}},
               {0.f, 1.f, 0.f});
    room.add("Floor", floor.finish(), paints.floor);

    auto ceiling = room.group("Ceiling", at({middle.x, height, middle.z}));
    parts.ceiling = ceiling.parent;
    ceiling.add("Slab",
                transformed(makeFloor(width, depth), at({0.f, 0.02f, 0.f}, turnX(180.f))),
                paints.dark);

    constexpr auto columns = 3;
    constexpr auto rows = 6;
    auto size = Vec2 {width / columns, depth / rows};
    auto tile = ceiling.builder.mesh("CeilingPanel",
                                     box({size.x - 0.005f, 0.014f, size.y - 0.005f}, 0.0025f),
                                     paints.ceiling);

    for (int column = 0; column < columns; ++column)
        for (int row = 0; row < rows; ++row)
            ceiling.builder.add("Panel",
                                tile,
                                at({(static_cast<float>(column) - 1.f) * size.x,
                                    0.007f,
                                    (static_cast<float>(row) - 2.5f) * size.y}),
                                ceiling.parent);

    auto ventAt = fromBible(6.35f, height, 2.35f);
    auto vent = room.group("Vent", at({ventAt.x, height - 0.008f, ventAt.z}, turnX(90.f)));
    vent.add("Frame", frame({0.42f, 0.22f}, 0.028f, 0.016f, 0.003f), paints.whitePlastic);
    vent.add("Dark", makePanel(0.38f, 0.18f), paints.hole, at({0.f, 0.f, -0.006f}));

    for (int i = 0; i < 8; ++i)
        vent.add("Slat",
                 box({0.37f, 0.018f, 0.0016f}, 0.0004f),
                 paints.whitePlastic,
                 at({0.f, -0.07f + 0.02f * static_cast<float>(i), 0.f}, turnX(38.f)));
}

void addSkirting(const Site& wall, const std::string& name, float from, float to)
{
    wall.add(name,
             roundedBox({to - from, skirtingHeight, 0.014f}, 0.003f, 2),
             wall.paints.charcoal,
             at({0.5f * (from + to), 0.5f * skirtingHeight, 0.007f}));
}

void addSkirtings(const LiveRoomParts& parts, const Site& room)
{
    auto on = [&](NodeHandle wall) { return Site {room.builder, room.paints, wall}; };
    addSkirting(on(parts.west), "SkirtingA", 0.f, doorLeft - trimWidth);
    addSkirting(on(parts.west), "SkirtingB", slopeStart, depth);
    addSkirting(on(parts.north), "Skirting", 0.f, width - 0.65f);
    addSkirting(on(parts.east), "Skirting", 0.f, depth);
    addSkirting(on(parts.south), "Skirting", 0.f, width);
}

// ---------------------------------------------------------------- dressing

Primitive carpetSpiral(float radius, float length)
{
    constexpr auto turns = 3.6f;
    constexpr auto samples = 110;
    auto outline = Vector<Vec2> {};
    auto pitch = 0.78f * radius / turns;
    auto pile = 0.8f * pitch;

    auto on = [&](int i, float inset)
    {
        auto share = static_cast<float>(i) / samples;
        auto angle = 2.f * pi * turns * share;
        auto reach = radius * 0.2f + 0.8f * radius * share - inset;
        return Vec2 {reach * std::cos(angle), reach * std::sin(angle)};
    };

    for (int i = 0; i <= samples; ++i)
        outline.add(on(i, 0.f));

    for (int i = samples; i >= 0; --i)
        outline.add(on(i, pile));

    return transformed(extrude(outline, length, {.edge = 0.002f, .edgeSegments = 1}),
                       at({0.f, 0.5f * length, 0.f}, turnX(-90.f)));
}

void addDrumDressing(const Site& room, LiveRoomParts& parts)
{
    auto& dressing = parts.dressing;
    auto& builder = room.builder;

    auto mat = room.group("DrumMat", at(fromBible(5.75f, 0.f, 3.05f)));
    dressing.mat = mat.parent;
    auto ripple = [](float x, float z)
    {
        return 0.009f + 0.0012f * std::sin(x * 5.f + z * 3.f)
               + 0.0008f * std::sin(z * 11.f - x * 4.f);
    };
    mat.add("Carpet",
            sheet(2.f, 1.6f, ripple, {.columns = 24, .rows = 20, .thickness = 0.008f, .flatBack = true}),
            builder.material(Materials::carpet(builder, {0.075f, 0.077f, 0.08f})),
            at({0.f, 0.0005f, 0.f}));

    auto roll = room.group("CarpetRoll",
                           at(fromBible(6.2f, 0.f, 4.8f), turnY(25.f) * turnX(-2.5f)));
    dressing.carpetRoll = roll.parent;
    roll.add("Roll",
             carpetSpiral(0.15f, 1.7f),
             builder.material(Materials::carpet(builder, {0.2f, 0.235f, 0.28f})));

    auto bag = room.group("StickBag", at(fromBible(6.35f, 0.f, 4.05f), turnY(-70.f)));
    dressing.stickBag = bag.parent;
    auto nylon = builder.material(Materials::wovenFabric(
        builder, {.colour = {0.012f, 0.012f, 0.013f}, .threadPitch = 0.0009f}));
    bag.add("Back", cushion({0.45f, 0.022f, 0.25f}, {.edge = 0.01f, .puff = 0.006f, .detail = 8}), nylon, at({0.f, 0.012f, 0.f}));
    bag.add("Pocket", cushion({0.41f, 0.03f, 0.14f}, {.edge = 0.014f, .puff = 0.008f, .detail = 8}), nylon, at({0.f, 0.032f, 0.05f}));
    auto stick = builder.mesh(
        "SpareStick",
        lathe({{0.f, 0.f},
               {0.0065f, 0.004f},
               {0.0073f, 0.02f},
               {0.0073f, 0.29f},
               {0.0035f, 0.38f},
               {0.0052f, 0.388f},
               {0.004f, 0.4f},
               {0.f, 0.402f}},
              {.segments = 16}),
        builder.material(Materials::wood(
            builder, {.tone = Materials::WoodTone::Maple, .grain = Materials::Grain::AlongV})));

    for (int i = 0; i < 7; ++i)
    {
        auto x = -0.16f + 0.05f * static_cast<float>(i);
        auto lean = 6.f * (chance(i + 60) - 0.5f);
        builder.add("Stick",
                    stick,
                    at({x, 0.05f + 0.006f * chance(i + 70), 0.1f},
                       turnY(lean) * turnX(-90.f)),
                    bag.parent);
    }

    // On the north wall, over the grey door's left edge.
    auto tag = room.group("YellowTag", at(fromBible(6.27f, 1.5f, northZ - 0.075f), turnZ(-7.f)));
    dressing.yellowTag = tag.parent;
    auto paper = sheet(0.075f,
                       0.1f,
                       [](float x, float z) { return 1.6f * x * x + 0.9f * z * z; },
                       {.columns = 10, .rows = 10, .thickness = 0.0006f});
    tag.add("Paper",
            upright(paper),
            builder.material("YellowPaper", {0.62f, 0.42f, 0.03f}, 0.75f));
    tag.add("String",
            sweep({{0.f, 0.045f, 0.003f}, {0.004f, 0.075f, 0.f}, {-0.003f, 0.12f, -0.02f}}, 0.0008f, {.around = 6}),
            room.paints.whitePlastic);
}

void addGigBag(const Site& room, LiveRoomParts& parts)
{
    auto& builder = room.builder;

    // As broad as in the footage, its top at 1.2 m.
    auto place = at(fromBible(6.35f, 0.f, 4.72f), turnY(-8.f) * turnX(-5.f));
    place.scale = {1.35f, 1.09f, 1.35f};
    auto bag = room.group("GigBag", place);
    parts.dressing.gigBag = bag.parent;

    auto cloth = builder.material(Materials::wovenFabric(
        builder, {.colour = {0.06f, 0.01f, 0.014f}, .threadPitch = 0.0008f}));
    auto trim = builder.material(Materials::wovenFabric(
        builder, {.colour = {0.012f, 0.012f, 0.013f}, .threadPitch = 0.0009f}));

    auto outline = smoothOutline({{0.f, 0.f},
                                  {0.15f, 0.012f},
                                  {0.198f, 0.08f},
                                  {0.2f, 0.28f},
                                  {0.18f, 0.5f},
                                  {0.125f, 0.72f},
                                  {0.1f, 0.96f},
                                  {0.075f, 1.08f},
                                  {0.f, 1.1f},
                                  {-0.075f, 1.08f},
                                  {-0.1f, 0.96f},
                                  {-0.125f, 0.72f},
                                  {-0.18f, 0.5f},
                                  {-0.2f, 0.28f},
                                  {-0.198f, 0.08f},
                                  {-0.15f, 0.012f}},
                                 8);

    // Padding swells between the seams.
    auto puffed = [](const Vec3& point)
    {
        auto reach = std::min(1.f, std::abs(point.x) / 0.19f);
        auto swell = 1.f + 0.12f * (1.f - reach * reach) + 0.02f * std::sin(point.y * 23.f);
        auto taper = mixed(1.f, 0.62f, std::clamp((point.y - 0.45f) / 0.6f, 0.f, 1.f));
        return Vec3 {point.x, point.y, point.z * swell * taper};
    };

    bag.add("Body",
            deformed(extrude(outline, 0.2f, {.edge = 0.035f, .edgeSegments = 5}), puffed),
            cloth);

    auto pocket = roundedOutline({{-0.15f, 0.07f}, {0.15f, 0.07f}, {0.14f, 0.5f}, {-0.14f, 0.5f}}, 0.04f);
    bag.add("Pocket", extrude(pocket, 0.05f, {.edge = 0.018f, .edgeSegments = 4}), cloth, at({0.f, 0.f, 0.105f}));

    auto seam = Vector<Vec3> {};

    for (const auto& point: pocket)
        seam.add({point.x * 0.985f, 0.285f + (point.y - 0.285f) * 0.985f, 0.128f});

    bag.add("PocketPiping", sweep(seam, 0.0035f, {.smooth = false, .closed = true, .around = 8}), trim);

    for (auto z: {-0.055f, 0.055f})
    {
        auto piping = Vector<Vec3> {};

        for (const auto& point: outline)
            piping.add(puffed({point.x * 1.002f, 0.55f + (point.y - 0.55f) * 1.002f, z}));

        bag.add("Piping", sweep(piping, 0.004f, {.smooth = false, .closed = true, .around = 8}), trim);
    }

    bag.add("Handle",
            strap({{-0.07f, 0.68f, 0.07f}, {-0.05f, 0.7f, 0.125f}, {0.05f, 0.7f, 0.125f}, {0.07f, 0.68f, 0.07f}},
                  0.032f,
                  0.005f),
            trim);
    bag.add("ZipPull",
            roundedBox({0.008f, 0.03f, 0.002f}, 0.0008f, 2),
            room.paints.nickel,
            at({0.11f, 0.47f, 0.134f}, turnZ(12.f)));
}

void addVocalDressing(const Site& room, LiveRoomParts& parts)
{
    auto& builder = room.builder;
    const auto& paints = room.paints;
    auto chair = room.group("FoldingChair", at(fromBible(6.f, 0.f, 4.7f), turnY(-22.f)));
    parts.dressing.foldingChair = chair.parent;

    auto tubeSettings = SweepSettings {.smooth = false, .around = 14};
    chair.add("FrontFrame",
              sweep(roundedPath({{-0.215f, 0.f, 0.23f},
                                 {-0.215f, 0.82f, -0.2f},
                                 {0.215f, 0.82f, -0.2f},
                                 {0.215f, 0.f, 0.23f}},
                                0.05f,
                                8),
                    0.011f,
                    tubeSettings),
              paints.blackMetal);
    chair.add("BackFrame",
              sweep(roundedPath({{-0.19f, 0.f, -0.24f},
                                 {-0.19f, 0.43f, 0.15f},
                                 {0.19f, 0.43f, 0.15f},
                                 {0.19f, 0.f, -0.24f}},
                                0.04f,
                                8),
                    0.01f,
                    tubeSettings),
              paints.blackMetal);

    for (auto rail: {Vec2 {0.12f, 0.167f}, {0.13f, -0.125f}})
        chair.add("Rail",
                  sweep({{-0.2f, rail.x, rail.y}, {0.2f, rail.x, rail.y}}, 0.007f, {.smooth = false, .around = 10}),
                  paints.blackMetal);

    chair.add("Seat",
              cushion({0.4f, 0.028f, 0.38f}, {.edge = 0.012f, .puff = 0.008f, .detail = 8}),
              paints.plastic,
              at({0.f, 0.45f, 0.02f}, turnX(-3.f)));
    auto curve = [](float x, float) { return 0.45f * x * x; };
    chair.add("Backrest",
              upright(sheet(0.41f, 0.17f, curve, {.columns = 24, .rows = 6, .thickness = 0.012f})),
              paints.plastic,
              at({0.f, 0.72f, -0.15f}, turnX(-27.f)));

    auto bag = room.group("BlackBag", at(fromBible(6.45f, 0.f, 4.55f), turnY(35.f)));
    parts.dressing.blackBag = bag.parent;
    auto nylon = builder.material(Materials::wovenFabric(
        builder, {.colour = {0.01f, 0.01f, 0.011f}, .threadPitch = 0.0009f}));
    auto slump = [](const Vec3& point)
    {
        auto crease = 0.008f * std::sin(point.x * 31.f + point.y * 17.f)
                      + 0.006f * std::sin(point.z * 43.f - point.x * 13.f);
        return point + Vec3 {0.f, crease * (point.y + 0.15f) * 4.f, crease};
    };
    bag.add("Body",
            blob({0.44f, 0.3f, 0.24f},
                 {.boxiness = 0.6f, .boxinessAbove = 0.6f, .top = {0.8f, 0.6f}, .detail = 24, .deform = slump}),
            nylon,
            at({0.f, 0.148f, 0.f}));
    bag.add("Strap",
            strap({{-0.16f, 0.24f, 0.05f}, {-0.1f, 0.34f, 0.08f}, {0.04f, 0.36f, 0.1f}, {0.15f, 0.24f, 0.06f}},
                  0.035f,
                  0.004f),
            nylon);
}

// ---------------------------------------------------------------- backdrop

// The control room as the window shows it, in its own places on the bible's plan.
void addBackdrop(const Site& room, LiveRoomParts& parts)
{
    auto& builder = room.builder;
    const auto& paints = room.paints;
    auto beyond = room.group("WindowBackdrop");
    parts.backdrop = beyond.parent;

    // Its light must not reach through the wall, so its walls glow a little.
    auto glowing = [&](const Vec3& colour, float glow)
    {
        auto material = Materials::paintedWall(builder, colour, 0.5f, 0.82f);
        material.emissiveFactor = colour;
        material.emissiveStrength = glow;
        return builder.material(material);
    };

    auto wall = glowing({0.62f, 0.62f, 0.58f}, 0.22f);
    auto white = glowing({0.75f, 0.77f, 0.78f}, 0.25f);

    constexpr auto far = 4.6f;
    auto sofaWall = beyond.group("SofaWall", at(fromBible(0.f, 0.f, 0.f), turnY(90.f)));
    sofaWall.add("Wall", plaster({0.f, 0.f}, {far, height}), wall);
    sofaWall.add("Foam",
                 pyramidFoam({1.7f, 0.95f}, {.closed = true}),
                 builder.material(Materials::acousticFoam(builder, {0.3f, 0.32f, 0.35f})),
                 at({1.95f, 1.75f, 0.f}));

    auto pianoWall = beyond.group("PianoWall", at(fromBible(0.f, 0.f, far)));
    pianoWall.add("Wall", plaster({0.f, 0.f}, {3.6f, height}), wall);
    pianoWall.add("WindowFrame", frame({0.95f, 1.05f}, 0.06f, 0.06f, 0.005f), white, at({2.375f, 1.72f, 0.02f}));
    pianoWall.add("WindowBar", box({0.05f, 0.95f, 0.05f}), white, at({2.375f, 1.72f, 0.02f}));
    auto daylight = Material {};
    daylight.name = "Daylight";
    daylight.metallicFactor = 0.f;
    daylight.emissiveFactor = {0.86f, 0.95f, 1.f};
    daylight.emissiveStrength = 1.3f;
    pianoWall.add("Daylight", makePanel(0.85f, 0.95f), builder.material(daylight), at({2.375f, 1.72f, 0.005f}));

    auto entranceWall = beyond.group("EntranceWall", at(fromBible(3.6f, 0.f, 0.f), turnY(180.f)));
    entranceWall.add("Wall", plaster({0.f, 0.f}, {3.6f, height}), wall);

    auto middle = fromBible(1.8f, 0.f, 0.5f * far);
    beyond.add("Floor", transformed(mapPlanar(makeFloor(3.6f, far), {0.f, 1.f, 0.f}), at(middle)), paints.floor);
    beyond.add("Ceiling",
               transformed(makeFloor(3.6f, far), at({middle.x, height, middle.z}, turnX(180.f))),
               white);

    // On the desk: a monitor's back, papers, and the toy's orange head.
    beyond.add("Desk", box({0.75f, 0.04f, 1.9f}), paints.birchTrim, at(fromBible(3.2f, 0.74f, 3.3f)));
    auto monitor = beyond.group("Monitor", at(fromBible(2.95f, 1.18f, 3.45f), turnY(78.f)));
    monitor.add("Shell", roundedBox({0.5f, 0.33f, 0.035f}, 0.01f, 3), paints.plastic);
    monitor.add("Bulge", roundedBox({0.26f, 0.2f, 0.03f}, 0.012f, 3), paints.plastic, at({0.f, -0.02f, 0.03f}));
    monitor.add("Neck", roundedBox({0.07f, 0.28f, 0.03f}, 0.008f, 2), paints.plastic, at({0.f, -0.28f, 0.01f}));

    auto toy = beyond.group("Toy", at(fromBible(1.55f, 1.2f, 4.2f), turnY(50.f)));
    auto orange = builder.material("ToyOrange", {0.75f, 0.17f, 0.02f}, 0.7f);
    toy.add("Head", blob({0.17f, 0.19f, 0.16f}, {.detail = 8}), orange, at({0.f, 0.26f, 0.f}));
    toy.add("Nose", makeSphere(0.022f, 16), builder.material("ToyRed", {0.55f, 0.02f, 0.02f}, 0.5f), at({0.f, 0.26f, 0.09f}));
    toy.add("Hair", blob({0.185f, 0.15f, 0.16f}, {.detail = 8}), paints.plastic, at({0.f, 0.31f, -0.028f}));

    auto stripes = Canvas {64, 128};
    auto colours = {hex(0xb52a22), hex(0x2a4a9c), hex(0xe8e4da), hex(0xd8b030)};
    auto y = 0.f;

    for (int repeat = 0; repeat < 2; ++repeat)
        for (const auto& colour: colours)
        {
            stripes.fillRect({0.f, y, 64.f, 16.f}, colour);
            y += 16.f;
        }

    toy.add("Shirt",
            fitUvs(blob({0.2f, 0.22f, 0.14f}, {.boxiness = 0.3f, .detail = 8})),
            printMaterial(builder, "ToyShirt", stripes),
            at({0.f, 0.1f, 0.f}));
    beyond.add("PianoTop", box({1.45f, 1.18f, 0.55f}, 0.008f), paints.plastic, at(fromBible(1.2f, 0.59f, 4.32f)));

    builder.spot({.name = "BackdropLight",
                  .colour = {0.95f, 0.98f, 1.f},
                  .intensity = 13.f,
                  .size = 0.5f,
                  .castsShadows = false},
                 fromBible(3.45f, 2.3f, 2.6f),
                 fromBible(0.f, 1.f, 2.7f),
                 60.f,
                 80.f,
                 beyond.parent);
}

// ---------------------------------------------------------------- light

struct LightPlan
{
    // The one lamp's beam, and where it is aimed.
    Vec3 from, target;
    Vec3 colour;
    float key = 0.f;
    float inner = 0.f, outer = 0.f;

    // What it spreads all around, without shadows.
    float spill = 0.f;

    // From the control room.
    float window = 0.f;
};

LightPlan planFor(LiveRoomUse use)
{
    switch (use)
    {
        case LiveRoomUse::Drums:
            // On the drummer and his kit only: the floor and the amplifier behind
            // the toms are outside the beam.
            return {.from = fromBible(5.2f, 2.36f, 3.25f),
                    .target = fromBible(5.95f, 0.8f, 3.1f),
                    .colour = {1.f, 0.955f, 0.88f},
                    .key = 19.6f,
                    .inner = 25.f,
                    .outer = 46.f,
                    .spill = 1.f,
                    .window = 0.25f};

        case LiveRoomUse::Guitar:
            return {.from = fromBible(5.35f, 2.36f, 3.2f),
                    .target = fromBible(5.75f, 1.f, 4.7f),
                    .colour = {1.f, 0.98f, 0.94f},
                    .key = 24.f,
                    .inner = 24.f,
                    .outer = 62.f,
                    .spill = 1.8f,
                    .window = 0.6f};

        // From over the window, onto the back of a singer who faces the room.
        case LiveRoomUse::VocalBacklit:
            return {.from = fromBible(4.05f, 2.3f, 4.05f),
                    .target = fromBible(4.65f, 1.4f, 3.4f),
                    .colour = {0.82f, 0.91f, 1.f},
                    .key = 16.f,
                    .inner = 30.f,
                    .outer = 62.f,
                    .spill = 3.5f,
                    .window = 2.4f};

        case LiveRoomUse::Vocal:
            break;
    }

    return {.from = fromBible(5.3f, 2.38f, 3.3f),
            .target = fromBible(5.25f, 0.8f, 3.3f),
            .colour = {1.f, 0.985f, 0.93f},
            .key = 18.f,
            .inner = 50.f,
            .outer = 76.f,
            .spill = 6.f,
            .window = 1.2f};
}

void addLamp(const Site& room, LiveRoomParts& parts)
{
    auto lamp = room.group("Lamp", at(fromBible(5.3f, height, 3.3f)));
    parts.lamp = lamp.parent;

    auto opal = Material {};
    opal.name = "OpalGlass";
    opal.baseColourFactor = {0.85f, 0.85f, 0.82f, 1.f};
    opal.metallicFactor = 0.f;
    opal.roughnessFactor = 0.35f;
    opal.emissiveFactor = {1.f, 0.97f, 0.9f};
    opal.emissiveStrength = 6.f;

    lamp.add("Bowl",
             lathe({{0.f, -0.075f}, {0.09f, -0.071f}, {0.15f, -0.055f}, {0.187f, -0.022f}, {0.187f, -0.012f}},
                   {.segments = 64, .creaseDegrees = 60.f}),
             lamp.builder.material(opal));
    lamp.add("Rim", tube(0.2f, 0.016f, 0.03f, {.edge = 0.004f, .segments = 64}), room.paints.whitePlastic, at({0.f, -0.03f, 0.f}));
}

NodeHandle addLightSet(const Site& room, const std::string& name, LiveRoomUse use)
{
    auto plan = planFor(use);
    auto& builder = room.builder;
    auto lights = builder.group(name, {}, room.parent);
    auto isOn = use == LiveRoomUse::Vocal;
    builder.spot({.name = "RoomKey",
                  .colour = plan.colour,
                  .intensity = plan.key,
                  .size = 0.3f,
                  .isOn = isOn},
                 plan.from,
                 plan.target,
                 plan.inner,
                 plan.outer,
                 lights);

    auto below = fromBible(5.3f, 2.3f, 3.3f);
    builder.point({.name = "RoomSpill",
                   .colour = plan.colour,
                   .intensity = plan.spill,
                   .size = 0.4f,
                   .castsShadows = false,
                   .isOn = isOn},
                  below,
                  lights);

    auto pane = fromBible(westX + 0.05f, 1.48f, 3.52f);
    builder.rect({.name = "WindowGlow",
                  .colour = {0.86f, 0.95f, 1.f},
                  .intensity = plan.window,
                  .castsShadows = false,
                  .isOn = isOn},
                 pane,
                 pane + Vec3 {1.f, -0.1f, 0.f},
                 {1.2f, 0.8f},
                 lights);
    return lights;
}

LiveRoomLights addLights(const Site& room)
{
    room.builder.setEnvironment({}, 0.12f);
    return {.drums = addLightSet(room, "DrumLights", LiveRoomUse::Drums),
            .guitar = addLightSet(room, "GuitarLights", LiveRoomUse::Guitar),
            .vocal = addLightSet(room, "VocalLights", LiveRoomUse::Vocal),
            .vocalBacklit =
                addLightSet(room, "VocalBacklights", LiveRoomUse::VocalBacklit)};
}

// ---------------------------------------------------------------- anchors

LiveRoomAnchor addAnchor(const Site& room, const std::string& name, const Vec3& position, float heading)
{
    return {room.builder.group("Anchor " + name, at(position, turnY(heading)), room.parent),
            position,
            heading};
}

LiveRoomAnchors addAnchors(const Site& room)
{
    constexpr auto toEast = 90.f;
    constexpr auto toWest = -90.f;
    constexpr auto toNorth = 180.f;
    constexpr auto toSouth = 0.f;

    auto anchor = [&](const std::string& name, float x, float z, float heading)
    { return addAnchor(room, name, fromBible(x, 0.f, z), heading); };

    auto anchors = LiveRoomAnchors {};
    anchors.drums = anchor("drums", 6.35f, 3.1f, toWest);
    anchors.drumKit = anchor("drum-kit", 5.75f, 3.f, toWest);
    anchors.guitarNe = anchor("guitar-ne", 5.9f, 4.4f, toSouth);
    anchors.guitarWindow = anchor("guitar-window", 4.4f, 3.8f, 45.f);
    anchors.vocalWindow = anchor("vocal-window", 4.5f, 3.4f, toEast);
    anchors.vocalDoor = anchor("vocal-door", 4.5f, 2.1f, toEast);
    anchors.vocalBanner = anchor("vocal-banner", 4.9f, 2.1f, toNorth);
    anchors.vocalFoam = anchor("vocal-foam", 5.2f, 3.3f, toWest);
    anchors.vocalCorner = anchor("vocal-corner", 5.6f, 3.9f, -45.f);

    // Not the bible's guess: measured in shot 076.
    anchors.amplifier = anchor("amplifier", 5.12f, 4.89f, toSouth);
    anchors.windowHand =
        addAnchor(room, "window-hand", fromBible(3.6f, 1.55f, 3.5f), toEast);
    return anchors;
}
} // namespace

Vec3 fromBible(float x, float y, float z)
{
    return {x, y, -z};
}

TRS bannerPlace()
{
    return at(fromBible(5.1f, 1.55f, southZ + 0.352f), turnY(180.f));
}

TRS picturePlace()
{
    return at(fromBible(eastX - 0.45f, 2.25f, southZ + 0.045f), turnY(180.f) * turnX(3.f));
}

LiveRoomParts addLiveRoom(StageBuilder& builder, const LiveRoomOptions& options)
{
    auto paints = Paints {builder};
    auto parts = LiveRoomParts {};
    parts.root = builder.group("LiveRoom");
    auto room = Site {builder, paints, parts.root};

    auto west = room.group("WestWall", at(fromBible(westX, 0.f, southZ), turnY(90.f)));
    auto north = room.group("NorthWall", at(fromBible(westX, 0.f, northZ)));
    auto east = room.group("EastWall", at(fromBible(eastX, 0.f, northZ), turnY(-90.f)));
    auto south = room.group("SouthWall", at(fromBible(eastX, 0.f, southZ), turnY(180.f)));
    parts.west = west.parent;
    parts.north = north.parent;
    parts.east = east.parent;
    parts.south = south.parent;

    addFloorAndCeiling(room, parts);
    addWestWall(west, parts);
    addNorthWall(north, parts);
    addSouthWall(south, parts, options.wallArt);

    // Nothing but foam: the backdrop of the drums and of the close-ups.
    east.add("Plaster", plaster({0.f, 0.f}, {depth, height}), paints.dark);
    auto foam = FoamLayer {};
    // Fine behind a singer at the `vocal-foam` anchor and behind the drummer.
    foam.cover({{0.f, skirtingHeight}, {depth, height}}, fineBetween(1.f, 3.f));
    foam.finish(east, "EastFoam");

    addSkirtings(parts, room);
    addLamp(room, parts);
    addDrumDressing(room, parts);
    addGigBag(room, parts);
    addVocalDressing(room, parts);
    parts.anchors = addAnchors(room);

    if (options.backdrop)
        addBackdrop(room, parts);

    if (options.lights)
        parts.lights = addLights(room);

    return parts;
}

void lightLiveRoom(StagePose& pose, const LiveRoomParts& parts, LiveRoomUse use)
{
    const auto& lights = parts.lights;
    auto lightOnlyFor = [&](NodeHandle set, LiveRoomUse wanted)
    {
        if (use == wanted)
            pose.switchOn(set);
        else
            pose.switchOff(set);
    };

    lightOnlyFor(lights.drums, LiveRoomUse::Drums);
    lightOnlyFor(lights.guitar, LiveRoomUse::Guitar);
    lightOnlyFor(lights.vocal, LiveRoomUse::Vocal);
    lightOnlyFor(lights.vocalBacklit, LiveRoomUse::VocalBacklit);
}

float liveRoomSurroundings(LiveRoomUse use)
{
    switch (use)
    {
        case LiveRoomUse::Drums:
            return 0.42f;
        case LiveRoomUse::Guitar:
            return 0.5f;
        case LiveRoomUse::VocalBacklit:
            return 0.7f;
        case LiveRoomUse::Vocal:
            break;
    }

    return 1.f;
}

void dressLiveRoom(StagePose& pose, const LiveRoomParts& parts, LiveRoomUse use)
{
    auto showIf = [&](NodeHandle node, bool isThere)
    {
        if (isThere)
            pose.show(node);
        else
            pose.hide(node);
    };

    const auto& dressing = parts.dressing;
    auto isVocal = use == LiveRoomUse::Vocal || use == LiveRoomUse::VocalBacklit;

    for (auto node:
         {dressing.mat, dressing.stickBag, dressing.carpetRoll, dressing.yellowTag})
        showIf(node, use == LiveRoomUse::Drums);

    showIf(dressing.gigBag, use == LiveRoomUse::Guitar);

    for (auto node: {dressing.foldingChair, dressing.blackBag})
        showIf(node, isVocal);
}
} // namespace Avenger::Sets
