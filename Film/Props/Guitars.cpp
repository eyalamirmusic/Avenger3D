#include "Film/Props/Guitars.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Props/GuitarParts.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>

namespace Avenger::Props
{
using namespace GuitarKit;
using namespace Shapes;

using Parts = GuitarParts;

float Fretboard::fretDistance(float number) const
{
    return scale * std::exp2(-number / 12.f);
}

float Fretboard::pressedDistance(float number) const
{
    if (number < 0.5f)
        return fretDistance(number);

    auto fret = fretDistance(number);
    return fret + 0.25f * (fretDistance(number - 1.f) - fret);
}

float Fretboard::halfWidthAt(float distance) const
{
    return std::lerp(
        halfWidthAtNut, halfWidthAtEnd, (scale - distance) / (scale - end));
}

float Fretboard::halfWidth(float number) const
{
    return halfWidthAt(pressedDistance(number));
}

float Fretboard::surfaceAt(float y) const
{
    return top - radius + std::sqrt(radius * radius - y * y);
}

float Fretboard::backAt(float distance) const
{
    auto along = std::clamp((scale - distance) / (scale - end), 0.f, 1.f);
    return top - thickness - std::lerp(depthAtNut, depthAtEnd, along);
}

float Fretboard::stringYAt(int string, float distance) const
{
    auto spread =
        std::lerp(stringSpreadAtBridge, stringSpreadAtNut, distance / scale);
    return spread * (0.5f - static_cast<float>(string) / 5.f);
}

Vec3 Fretboard::stringPointAt(int string, float distance) const
{
    auto atSaddle = surfaceAt(stringYAt(string, 0.f)) + fretHeight + action;
    auto atNut = surfaceAt(stringYAt(string, scale)) + fretHeight + 0.0006f;
    return Vec3 {distance,
                 stringYAt(string, distance),
                 std::lerp(atSaddle, atNut, distance / scale)}
           + origin;
}

Vec3 Fretboard::fretPoint(int string, float number) const
{
    auto distance = pressedDistance(number);

    if (number < 0.5f)
        return stringPointAt(string, distance);

    auto y = stringYAt(string, distance);
    return Vec3 {distance, y, surfaceAt(y) + fretHeight} + origin;
}

Vec3 Fretboard::openPoint(int string, float number) const
{
    return stringPointAt(string, pressedDistance(number));
}

Vec3 Fretboard::normalAt(int string, float number) const
{
    auto y = stringYAt(string, pressedDistance(number));
    return normalize(Vec3 {0.f, y, std::sqrt(radius * radius - y * y)});
}

Vec3 Fretboard::thumbPoint(float number) const
{
    auto distance = pressedDistance(number);
    return Vec3 {distance, 0.f, backAt(distance)} + origin;
}

namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

// Strings of 0.046 to 0.010 inch, a fifth thicker than real ones so that the
// thin ones hold up in a film frame.
constexpr auto stringRadii = std::array {
    0.0007f, 0.00055f, 0.0004f, 0.00027f, 0.00021f, 0.00017f};
constexpr auto woundStrings = 3;

float smoothStep(float from, float to, float value)
{
    auto t = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// 0 below 0 and `value` above, with a bend about as wide as `softness`.
float softRamp(float value, float softness)
{
    return 0.5f * (value + std::sqrt(value * value + softness * softness))
           - 0.02f * softness;
}

float signedPower(float value, float power)
{
    return std::copysign(std::pow(std::abs(value), power), value);
}

Vector<Vec2> offsetOutline(const Vector<Vec2>& outline, float distance)
{
    auto field = OutlineField {outline};
    auto result = Vector<Vec2> {};

    for (const auto& point: outline)
        result.add(point + field.nearestTo(point).outwards * distance);

    return result;
}

Vector<Vec2> movedOutline(Vector<Vec2> outline, const Vec2& offset)
{
    for (auto& point: outline)
        point += offset;

    return outline;
}

// Lying on a face that looks to +Z.
const Quat& ontoFace()
{
    static const auto rotation = turnX(90.f);
    return rotation;
}

struct HardwareMaterials
{
    explicit HardwareMaterials(StageBuilder& builder)
        : chrome(builder.material(Materials::chrome(builder)))
        , nickel(builder.material(Materials::nickel(builder)))
        , frets(builder.material(Materials::nickel(builder, 0.3f)))
        , wound(builder.material(Materials::woundString(builder)))
        , black(builder.material(Materials::mattePlastic(builder)))
        , blackGloss(builder.material(Materials::glossyPlastic(builder)))
        , cream(builder.material(
              Materials::glossyPlastic(builder, {0.74f, 0.7f, 0.57f})))
    {
        auto dark = Materials::nickel(builder, 0.3f);
        dark.name = "DarkMetal";
        dark.baseColourFactor = {0.075f, 0.073f, 0.075f, 1.f};
        darkMetal = builder.material(dark);
    }

    MaterialHandle chrome, nickel, frets, wound, black, blackGloss, cream, darkMetal;
};

// A headstock's face: its frame is on the face at the nut's front, x towards the
// tip and z out of the face.
struct Headstock
{
    Vec3 place(const Vec3& point) const { return origin + rotation * point; }

    TRS placement(const Vec3& point, const Quat& turn = {}) const
    {
        return at(place(point), rotation * turn);
    }

    Vec3 origin;
    Quat rotation;
    float thickness = 0.014f;

    // Where each string's post stands, and which way its button points.
    std::array<Vec2, guitarStringCount> posts;
    std::array<float, guitarStringCount> sides;

    // From the post to where the button starts.
    std::array<float, guitarStringCount> reaches;
};

// What the two guitars have in common, on nodes whose origin is the middle of
// the saddles.
class GuitarBuilder
{
public:
    GuitarBuilder(StageBuilder& builderToUse,
                  const GuitarOptions& optionsToUse,
                  const std::string& name,
                  const Vec3& restToUse)
        : builder(builderToUse)
        , options(optionsToUse)
        , metal(builderToUse)
        , rest(restToUse)
    {
        parts.root = builder.group(name, options.placement, options.parent);
        frame = builder.group(name + "Frame", at(-rest), parts.root);
    }

    void addNeck(MaterialHandle wood,
                 MaterialHandle board,
                 std::optional<MaterialHandle> binding)
    {
        const auto& neck = parts.fretboard;
        auto sections = Vector<Vector<Vec3>> {};

        for (int i = 0; i <= 28; ++i)
        {
            auto x = std::lerp(neck.end, neck.scale + 0.004f, unit(i, 28));
            auto depth = neck.top - neck.thickness - neck.backAt(x);
            auto squareness = std::lerp(6.f, 2.35f, smoothStep(0.235f, 0.31f, x));
            sections.add(neckSection(
                x, neck.halfWidthAt(x), neck.top - neck.thickness, depth, squareness));
        }

        batch.add(wood, loft(sections));

        auto edge = binding ? 0.0017f : 0.f;
        batch.add(board, boardStrip(-1.f, 1.f, edge, edge, neck.end, neck.scale));

        // Unbound, the board ends in a curve that overhangs the body.
        if (!binding)
        {
            auto overhang = Vector<Vector<Vec3>> {};

            for (int i = 0; i <= 12; ++i)
            {
                auto angle = 0.5f * pi * unit(i, 12) * 0.96f;
                auto width = neck.halfWidthAtEnd * std::cos(angle);
                overhang.add(boardSection(
                    neck.end - 0.0068f * std::sin(angle), -width, width, 0.f));
            }

            batch.add(board, loft(overhang));
        }

        if (binding)
        {
            auto side = [&](float sign)
            {
                auto strip = Vector<Vector<Vec3>> {};

                for (auto x: {neck.end - 0.0017f, neck.scale})
                {
                    auto width = neck.halfWidthAt(x);
                    strip.add(boardSection(x, sign * (width - edge), sign * width, 0.f));
                }

                batch.add(*binding, loft(strip));
            };

            side(1.f);
            side(-1.f);

            auto endWidth = neck.halfWidthAtEnd;
            batch.add(
                *binding,
                loft({boardSection(neck.end - edge, -endWidth, endWidth, -0.0001f),
                      boardSection(neck.end, -endWidth, endWidth, -0.0001f)}));
        }

        for (int fret = 1; fret <= neck.frets; ++fret)
        {
            auto x = neck.fretDistance(static_cast<float>(fret));
            auto wire = fretWire(neck.halfWidthAt(x) - 0.0004f,
                                 neck.fretHeight + 0.0003f,
                                 [&](float y) { return neck.surfaceAt(y); });
            batch.add(metal.frets, std::move(wire), at({x, 0.f, 0.f}));
        }
    }

    void addNut(MaterialHandle material)
    {
        const auto& neck = parts.fretboard;
        auto width = neck.halfWidthAtNut - 0.0003f;
        auto lift = neck.fretHeight + 0.0004f;
        batch.add(material,
                  loft({boardSection(neck.scale, -width, width, lift),
                        boardSection(neck.scale + 0.0026f, -width, width, lift),
                        boardSection(neck.scale + 0.0038f, -width, width, lift - 0.001f)}));
    }

    // A flat inlay on the board.
    void addInlay(MaterialHandle material, const Vector<Vec2>& outline, const Vec2& middle)
    {
        auto onBoard = deformed(flatShape(movedOutline(outline, middle)),
                                [&](const Vec3& point)
                                {
                                    auto z = parts.fretboard.surfaceAt(point.y) + 0.00022f;
                                    return Vec3 {point.x, point.y, z};
                                });
        batch.add(material, std::move(onBoard));
    }

    void addSideDots(MaterialHandle material)
    {
        const auto& neck = parts.fretboard;

        for (int fret: {3, 5, 7, 9, 12, 15, 17, 19, 21, 24})
        {
            if (fret > neck.frets)
                continue;

            auto isDouble = fret % 12 == 0;

            for (int i = 0; i < (isDouble ? 2 : 1); ++i)
            {
                auto x = 0.5f
                         * (neck.fretDistance(static_cast<float>(fret))
                            + neck.fretDistance(static_cast<float>(fret - 1)));
                x += isDouble ? 0.0055f * static_cast<float>(i) - 0.00275f : 0.f;
                auto place = Vec3 {x, neck.halfWidthAt(x) + 0.0001f, neck.top - 0.0033f};
                batch.add(material, disc(0.0011f, 16), at(place));
            }
        }
    }

    // The part that sounds on its own node, and the rest: from the nut to its
    // post and round it, and behind the saddle to `anchor`.
    void addStrings(const Headstock& head,
                    const std::array<Vec3, guitarStringCount>& anchors)
    {
        for (int s = 0; s < guitarStringCount; ++s)
        {
            auto index = static_cast<std::size_t>(s);
            auto radius = stringRadii[index];
            auto material = s < woundStrings ? metal.wound : metal.nickel;
            auto saddle = parts.fretboard.stringPointAt(s, 0.f);
            auto nut = parts.fretboard.stringPointAt(s, parts.fretboard.scale);
            auto settings = SweepSettings {.smooth = false,
                                           .startCap = Cap::Flat,
                                           .endCap = Cap::Flat,
                                           .around = 10,
                                           .creaseDegrees = 70.f};

            auto sounding = sweep({Vec3 {}, nut - saddle}, radius, settings);
            parts.strings[index] = builder.add("String" + std::to_string(s),
                                               std::move(sounding),
                                               material,
                                               at(saddle),
                                               frame);

            const auto& post = head.posts[index];
            auto coil = 0.0029f + radius;
            auto side = head.sides[index] > 0.f ? -1.f : 1.f;
            auto path = Vector<Vec3> {nut, nut + Vec3 {0.0036f, 0.f, -0.0002f}};

            for (int step = 0; step <= 48; ++step)
            {
                auto angle = 2.f * pi * static_cast<float>(step) / 18.f;
                auto height = 0.0082f - 2.1f * radius * static_cast<float>(step) / 18.f;
                path.add(head.place({post.x + coil * std::sin(angle),
                                     post.y + side * coil * std::cos(angle),
                                     height}));
            }

            batch.add(material, sweep(path, radius, settings));
            batch.add(material,
                      sweep({anchors[index], saddle, saddle + Vec3 {0.0004f, 0.f, 0.f}},
                            radius,
                            settings));
        }
    }

    void addTuners(const Headstock& head)
    {
        auto postMesh = lathe({{0.0052f, 0.f},
                               {0.0052f, 0.0008f},
                               {0.0044f, 0.0018f},
                               {0.0032f, 0.0022f},
                               {0.0029f, 0.0035f},
                               {0.0027f, 0.0075f},
                               {0.0032f, 0.0105f},
                               {0.0032f, 0.0125f},
                               {0.0026f, 0.0131f},
                               {0.f, 0.0131f}},
                              {.segments = 32});
        auto nutMesh = extrude(circleOutline(0.0054f, 6), 0.0022f, {.edge = 0.0003f});
        auto housing = roundedBox({0.0145f, 0.021f, 0.0105f}, 0.0022f);
        auto oval = blob({0.0178f, 0.0135f, 0.0062f},
                         {.boxiness = 0.25f, .bottom = {0.6f, 0.9f}, .detail = 12});
        auto key = merged({transformed(std::move(oval), at({0.f, 0.0072f, 0.f})),
                           transformed(frustum(0.0026f, 0.0021f, 0.006f, {.segments = 20}),
                                       at({0.f, -0.004f, 0.f}))});
        auto keyMesh = builder.mesh("TunerKey", std::move(key), metal.chrome);

        for (int s = 0; s < guitarStringCount; ++s)
        {
            auto index = static_cast<std::size_t>(s);
            const auto& post = head.posts[index];
            auto side = head.sides[index];
            auto shaftZ = -head.thickness - 0.0055f;
            auto turn = side > 0.f ? Quat {} : turnZ(180.f);
            auto reach = head.reaches[index];

            batch.add(metal.chrome,
                      postMesh,
                      head.placement({post.x, post.y, 0.0015f}, ontoFace()));
            batch.add(metal.chrome,
                      nutMesh,
                      head.placement({post.x, post.y, 0.0008f}, turnZ(17.f * post.x * 900.f)));
            batch.add(metal.chrome,
                      housing,
                      head.placement({post.x, post.y, shaftZ + 0.0008f}));
            batch.add(metal.chrome,
                      frustum(0.0021f, 0.0021f, reach, {.segments = 16}),
                      head.placement({post.x, post.y, shaftZ}, turn));

            // Each player leaves them standing at another angle.
            auto stand = turnY(static_cast<float>((s * 47) % 70) - 30.f);
            parts.tuners[index] = builder.add(
                "Tuner" + std::to_string(s),
                keyMesh,
                head.placement({post.x, post.y + side * reach, shaftZ}, turn * stand),
                frame);
        }
    }

    // The neck's end turning into the headstock's face.
    void addThroat(MaterialHandle wood, const Headstock& head, float length)
    {
        const auto& neck = parts.fretboard;
        auto sections = Vector<Vector<Vec3>> {};
        auto top = neck.top - 0.004f;
        auto face = head.origin.z;
        auto back = neck.backAt(neck.scale);

        for (int i = 0; i <= 14; ++i)
        {
            auto along = unit(i, 14);
            auto drop = 1.f - (1.f - along) * (1.f - along);
            auto z = std::lerp(top, face + 0.0001f, drop);
            auto low = std::lerp(back, face - head.thickness + 0.0004f, along);
            sections.add(neckSection(neck.scale + 0.0032f + along * length,
                                     neck.halfWidthAtNut + 0.0002f,
                                     z,
                                     z - low,
                                     std::lerp(2.35f, 7.f, along)));
        }

        batch.add(wood, loft(sections));
    }

    // The slab as one body of wood, and its other parts.
    void addSlab(const Slab& slab,
                 const Vector<MaterialHandle>& materials,
                 const TRS& placement,
                 const Vec2& textureCentre = {})
    {
        for (int i = 0; i < slab.parts.size(); ++i)
        {
            auto mesh = slab.parts[i];

            if (mesh.indices.empty())
                continue;

            for (auto& vertex: mesh.vertices)
                vertex.uv0 -= textureCentre;

            batch.add(materials[i], std::move(mesh), placement);
        }
    }

    void addStrapButton(const Vec3& position, const Vec3& direction, bool isAtHorn)
    {
        auto outwards = normalize(direction);
        auto mesh = lathe({{0.0062f, 0.f},
                           {0.0058f, 0.001f},
                           {0.0036f, 0.004f},
                           {0.0036f, 0.0075f},
                           {0.0072f, 0.0105f},
                           {0.0072f, 0.012f},
                           {0.0058f, 0.0132f},
                           {0.f, 0.0136f}},
                          {.segments = 32, .edge = 0.0004f});
        batch.add(metal.chrome, std::move(mesh), at(position, standingAlong(outwards)));

        auto face = position + outwards * 0.0085f - rest;
        (isAtHorn ? parts.hornButton : parts.endButton) = face;
        (isAtHorn ? parts.hornDirection : parts.endDirection) = outwards;
    }

    void addPlug(const Vec3& position, const Vec3& direction)
    {
        auto outwards = normalize(direction);
        auto length = 0.f;

        if (options.hasPlug)
        {
            auto mesh = lathe({{0.0062f, 0.f},
                               {0.0062f, 0.004f},
                               {0.0072f, 0.005f},
                               {0.0072f, 0.03f},
                               {0.0058f, 0.034f},
                               {0.0036f, 0.036f},
                               {0.003f, 0.05f},
                               {0.f, 0.05f}},
                              {.segments = 32, .edge = 0.0005f});
            batch.add(metal.black, std::move(mesh), at(position, standingAlong(outwards)));
            length = 0.049f;
        }

        parts.cable = position + outwards * length - rest;
        parts.cableDirection = outwards;
    }

    Parts finish()
    {
        batch.addTo(builder, "Guitar", frame);

        for (int s = 0; s < guitarStringCount; ++s)
        {
            auto index = static_cast<std::size_t>(s);
            const auto& neck = parts.fretboard;
            parts.saddle[index] = neck.stringPointAt(s, 0.f) - rest;
            parts.nut[index] = neck.stringPointAt(s, neck.scale) - rest;
            parts.pickPoints[index] = neck.stringPointAt(s, pickDistance) - rest;
        }

        parts.fretboard.origin = -rest;
        return parts;
    }

    static float unit(int step, int count)
    {
        return static_cast<float>(step) / static_cast<float>(count);
    }

    StageBuilder& builder;
    GuitarOptions options;
    HardwareMaterials metal;
    Batch batch;
    Parts parts;
    NodeHandle frame;

    // The guitar's origin, seen from the saddles.
    Vec3 rest;
    float pickDistance = 0.075f;

private:
    // Flat on top, round behind; squarer as `squareness` grows from 2.
    static Vector<Vec3>
        neckSection(float x, float halfWidth, float top, float depth, float squareness)
    {
        constexpr auto steps = 24;
        auto section = Vector<Vec3> {};

        for (int i = 0; i <= steps; ++i)
        {
            auto angle = pi * unit(i, steps);
            auto power = 2.f / squareness;
            auto y = i == 0 ? 1.f : i == steps ? -1.f : signedPower(std::cos(angle), power);
            auto z = i == 0 || i == steps ? 0.f : std::pow(std::sin(angle), power);
            section.add({x, halfWidth * y, top - depth * z});
        }

        return section;
    }

    Vector<Vec3> boardSection(float x, float from, float to, float lift) const
    {
        const auto& neck = parts.fretboard;
        auto low = std::min(from, to);
        auto high = std::max(from, to);
        auto bevel = std::min(0.0004f, (high - low) * 0.2f);
        auto bottom = neck.top - neck.thickness;
        auto section = Vector<Vec3> {{x, high, bottom},
                                     {x, high, neck.surfaceAt(high) + lift - bevel}};
        constexpr auto steps = 14;

        for (int i = 0; i <= steps; ++i)
        {
            auto y = std::lerp(high - bevel, low + bevel, unit(i, steps));
            section.add({x, y, neck.surfaceAt(y) + lift});
        }

        section.add({x, low, neck.surfaceAt(low) + lift - bevel});
        section.add({x, low, bottom});
        return section;
    }

    Primitive boardStrip(float from,
                         float to,
                         float insetLow,
                         float insetHigh,
                         float start,
                         float stop) const
    {
        auto sections = Vector<Vector<Vec3>> {};

        for (auto x: {start, stop})
        {
            auto width = parts.fretboard.halfWidthAt(x);
            sections.add(
                boardSection(x, from * width + insetLow, to * width - insetHigh, 0.f));
        }

        return loft(sections);
    }
};

// Pole pieces in a row across the strings.
void addPoles(GuitarBuilder& guitar, MaterialHandle material, float x, float top)
{
    for (int s = 0; s < guitarStringCount; ++s)
    {
        auto y = guitar.parts.fretboard.stringYAt(s, x) * 0.985f;
        guitar.batch.add(material,
                         frustum(0.0025f, 0.0025f, 0.002f, {.edge = 0.0004f, .segments = 20}),
                         at({x, y, top - 0.0012f}, ontoFace()));
    }
}

// ---------------------------------------------------------------- sunburst

constexpr auto burstTop = 0.022f;

Vector<Vec2> burstOutline()
{
    return smoothOutline(
        {{-0.165f, 0.f},     {-0.158f, 0.062f},   {-0.131f, 0.117f},
         {-0.084f, 0.151f},  {-0.022f, 0.16f},    {0.04f, 0.145f},
         {0.092f, 0.127f},   {0.142f, 0.124f},    {0.192f, 0.136f},
         {0.24f, 0.15f},     {0.276f, 0.153f},    {0.299f, 0.143f},
         {0.305f, 0.126f},   {0.292f, 0.111f},    {0.265f, 0.1f},
         {0.243f, 0.085f},   {0.232f, 0.063f},    {0.235f, 0.04f},
         {0.246f, 0.028f},   {0.249f, 0.f},       {0.243f, -0.027f},
         {0.226f, -0.035f},  {0.214f, -0.053f},   {0.212f, -0.078f},
         {0.224f, -0.102f},  {0.244f, -0.121f},   {0.254f, -0.137f},
         {0.245f, -0.15f},   {0.217f, -0.151f},   {0.172f, -0.138f},
         {0.127f, -0.122f},  {0.086f, -0.118f},   {0.04f, -0.127f},
         {-0.01f, -0.146f},  {-0.062f, -0.156f},  {-0.108f, -0.145f},
         {-0.143f, -0.106f}, {-0.16f, -0.055f}},
        16);
}

void addBurstBody(GuitarBuilder& guitar)
{
    auto outline = burstOutline();
    auto settings = SlabSettings {};

    // Cut away under the picking arm, and behind for the ribs.
    settings.front = [](const Vec2& point, float)
    {
        auto beyond = dot(point - Vec2 {-0.06f, 0.108f}, normalize(Vec2 {-0.42f, 0.9f}));
        return burstTop - 0.33f * softRamp(beyond, 0.014f);
    };
    settings.back = [](const Vec2& point, float)
    {
        auto beyond = dot(point - Vec2 {0.07f, 0.082f}, normalize(Vec2 {0.12f, 1.f}));
        auto near = (point.x - 0.06f) / 0.085f;
        return -burstTop + 0.38f * softRamp(beyond, 0.014f) * std::exp(-near * near);
    };
    settings.frontRim = roundRim(0.0085f, 6);
    settings.backRim = roundRim(0.0085f, 5);

    auto slab = makeSlab(outline, settings);
    auto centre = Vec2 {0.07f, 0.f};
    auto lacquer = Materials::sunburstLacquer(
        guitar.builder,
        {.outline = movedOutline(outline, -centre),
         .size = {0.52f, 0.36f},
         .edgeWidth = 0.1f,
         .centre = {0.55f, 0.165f, 0.022f},
         .middle = {0.2f, 0.03f, 0.007f},
         .edge = {0.012f, 0.007f, 0.006f},
         .grain = Materials::Grain::AlongU});
    guitar.addSlab(slab, {guitar.builder.material(lacquer)}, {}, centre);

    auto rest = guitar.rest;
    auto arm = Vec2 {-0.045f, 0.142f};
    guitar.parts.forearmRest = Vec3 {arm.x, arm.y, slab.front.heightAt(arm)} - rest;
    guitar.parts.forearmNormal = slab.front.normalAt(arm);
}

void addGuardScrews(GuitarBuilder& guitar, float top)
{
    constexpr float places[][2] {{0.2165f, 0.0685f},
                                 {0.158f, 0.0555f},
                                 {0.088f, 0.0505f},
                                 {0.0215f, 0.0465f},
                                 {-0.0305f, -0.0655f},
                                 {-0.0715f, -0.1115f},
                                 {-0.012f, -0.127f},
                                 {0.062f, -0.1055f},
                                 {0.143f, -0.1105f},
                                 {0.2305f, -0.1315f},
                                 {0.1765f, -0.0395f}};

    for (const auto& [x, y]: places)
        addScrew(guitar.batch,
                 guitar.metal.darkMetal,
                 guitar.metal.black,
                 at({x, y, top}, ontoFace() * turnY(x * 4000.f)));
}

void addPickguard(GuitarBuilder& guitar)
{
    auto outline = smoothOutline(
        {{0.2245f, 0.03f},    {0.2235f, 0.048f},   {0.2268f, 0.0655f},
         {0.2225f, 0.0762f},  {0.2115f, 0.0758f},  {0.191f, 0.0668f},
         {0.15f, 0.061f},     {0.1f, 0.0572f},     {0.05f, 0.0545f},
         {0.0225f, 0.0525f},  {0.0145f, 0.0465f},  {0.014f, 0.02f},
         {0.014f, -0.02f},    {0.0136f, -0.043f},  {0.0075f, -0.0505f},
         {-0.01f, -0.0535f},  {-0.034f, -0.0585f}, {-0.057f, -0.0725f},
         {-0.073f, -0.0935f}, {-0.0785f, -0.11f},  {-0.0695f, -0.1235f},
         {-0.045f, -0.1335f}, {-0.01f, -0.1325f},  {0.04f, -0.1155f},
         {0.085f, -0.1063f},  {0.127f, -0.1102f},  {0.171f, -0.1255f},
         {0.213f, -0.1385f},  {0.2335f, -0.1385f}, {0.2375f, -0.1285f},
         {0.2265f, -0.1135f}, {0.2085f, -0.0945f}, {0.2f, -0.0745f},
         {0.2025f, -0.0525f}, {0.213f, -0.0365f},  {0.2245f, -0.03f}},
        8);
    auto mint = guitar.builder.material(
        Materials::glossyPlastic(guitar.builder, {0.63f, 0.69f, 0.565f}));

    guitar.batch.add(guitar.metal.blackGloss,
                     extrude(offsetOutline(outline, 0.0005f), 0.0022f),
                     at({0.f, 0.f, burstTop - 0.0003f}));
    guitar.batch.add(mint,
                     extrude(outline, 0.0014f, {.edge = 0.0005f, .edgeSegments = 1}),
                     at({0.f, 0.f, burstTop + 0.0014f}));
}

void addBurstPickups(GuitarBuilder& guitar, float guardTop)
{
    auto& batch = guitar.batch;
    auto top = guardTop + 0.0058f;

    for (auto x: {0.1525f, 0.0975f})
    {
        auto cover = rectangleOutline({0.0178f, 0.0835f}, 0.0088f, 10);
        batch.add(guitar.metal.cream,
                  extrude(cover, 0.012f, {.edge = 0.0016f, .edgeSegments = 4}),
                  at({x, 0.f, top - 0.006f}));
        addPoles(guitar, guitar.metal.darkMetal, x, top + 0.0002f);

        for (auto y: {0.0468f, -0.0468f})
            addScrew(batch,
                     guitar.metal.darkMetal,
                     guitar.metal.black,
                     at({x, y, guardTop}, ontoFace()),
                     0.0024f);
    }

    auto x = 0.0415f;
    batch.add(guitar.metal.cream,
              extrude(rectangleOutline({0.0375f, 0.0835f}, 0.0065f, 8),
                      0.012f,
                      {.edge = 0.0016f, .edgeSegments = 4}),
              at({x, 0.f, top - 0.0055f}));
    batch.add(guitar.metal.black,
              chamferedBox({0.0007f, 0.075f, 0.0004f}, 0.0001f),
              at({x, 0.f, top + 0.0006f}));

    for (auto row: {-0.0092f, 0.0092f})
        addPoles(guitar, guitar.metal.darkMetal, x + row, top + 0.0007f);

    for (auto y: {0.0468f, -0.0468f})
        addScrew(batch,
                 guitar.metal.darkMetal,
                 guitar.metal.black,
                 at({x, y, guardTop}, ontoFace()),
                 0.0024f);
}

void addVibratoBridge(GuitarBuilder& guitar)
{
    auto& batch = guitar.batch;
    auto chrome = guitar.metal.chrome;
    auto plateTop = burstTop + 0.0032f;

    batch.add(chrome,
              extrude(rectangleOutline({0.0355f, 0.0845f}, 0.0022f),
                      0.0022f,
                      {.edge = 0.0006f}),
              at({-0.0075f, 0.f, plateTop - 0.0011f}));

    // The flange at the back that the length screws go through.
    batch.add(chrome,
              roundedBox({0.0018f, 0.0845f, 0.0105f}, 0.0007f),
              at({-0.0245f, 0.f, plateTop + 0.004f}));

    for (int s = 0; s < guitarStringCount; ++s)
    {
        auto saddle = guitar.parts.fretboard.stringPointAt(s, 0.f);
        auto y = saddle.y;
        auto top = saddle.z - 0.0004f;
        auto length = 0.0165f;
        auto lean = std::atan2(0.0035f, length) * 180.f / pi;

        // Bent steel: higher in front, where the string breaks over it.
        batch.add(guitar.metal.nickel,
                  roundedBox({length, 0.0098f, 0.0026f}, 0.0008f),
                  at({-length * 0.5f + 0.0014f, y, top - 0.0029f}, turnY(-lean)));
        batch.add(guitar.metal.nickel,
                  roundedBox({0.0024f, 0.0098f, top - plateTop - 0.001f}, 0.0008f),
                  at({0.0008f, y, 0.5f * (top + plateTop) - 0.0004f}));
        batch.add(guitar.metal.black,
                  chamferedBox({0.0075f, 0.0022f, 0.0006f}, 0.0002f),
                  at({-0.0085f, y, top - 0.0021f}, turnY(-lean)));

        for (auto side: {-0.0033f, 0.0033f})
            batch.add(guitar.metal.darkMetal,
                      frustum(0.0011f, 0.0011f, top - plateTop, {.segments = 10}),
                      at({-0.0022f, y + side, plateTop}, ontoFace()));

        batch.add(chrome,
                  frustum(0.0011f, 0.0011f, 0.0125f, {.segments = 10}),
                  at({-0.0262f, y, plateTop + 0.0045f}, turnZ(-90.f)));
        batch.add(chrome,
                  frustum(0.0023f, 0.002f, 0.0014f, {.edge = 0.0003f, .segments = 14}),
                  at({-0.0253f, y, plateTop + 0.0045f}, turnZ(90.f)));
        addScrew(batch,
                 chrome,
                 guitar.metal.black,
                 at({0.0062f, y * 1.34f, plateTop - 0.0002f}, ontoFace()),
                 0.0025f);
    }
}

void addVibratoArm(GuitarBuilder& guitar)
{
    auto pivot = Vec3 {0.0015f, -0.0372f, burstTop + 0.003f};
    auto path = Vector<Vec3> {{0.f, 0.f, -0.002f},
                              {0.f, 0.f, 0.01f},
                              {-0.0005f, -0.0045f, 0.0195f},
                              {-0.002f, -0.018f, 0.0265f},
                              {-0.009f, -0.06f, 0.031f},
                              {-0.0175f, -0.102f, 0.0265f}};
    auto& builder = guitar.builder;
    guitar.parts.vibratoArm = builder.group("VibratoArm", at(pivot), guitar.frame);
    builder.add("ArmRod",
                sweep(path, 0.0025f, {.around = 20}),
                guitar.metal.chrome,
                {},
                guitar.parts.vibratoArm);

    auto along = normalize(path.back() - path[4]);
    auto tip = lathe({{0.0034f, 0.f},
                      {0.0042f, 0.003f},
                      {0.0048f, 0.016f},
                      {0.0044f, 0.0205f},
                      {0.0026f, 0.0228f},
                      {0.f, 0.0232f}},
                     {.segments = 28, .creaseDegrees = 60.f});
    builder.add("ArmTip",
                std::move(tip),
                guitar.metal.cream,
                at(path.back() - along * 0.004f, standingAlong(along)),
                guitar.parts.vibratoArm);
    builder.add("ArmCollar",
                lathe({{0.0052f, 0.f}, {0.0052f, 0.003f}, {0.0028f, 0.0045f}, {0.f, 0.0045f}},
                      {.segments = 24, .edge = 0.0004f}),
                guitar.metal.chrome,
                at({0.f, 0.f, 0.f}, ontoFace()),
                guitar.parts.vibratoArm);
    guitar.parts.armTip = pivot + path.back() + along * 0.012f - guitar.rest;
}

// A ribbed cream knob with its numbers' skirt.
void addBurstKnob(GuitarBuilder& guitar, const Vec3& position, float turn)
{
    auto ribs = Vector<Vec2> {};

    for (int i = 0; i < 88; ++i)
    {
        auto angle = 2.f * pi * static_cast<float>(i) / 88.f;
        auto radius = 0.0087f + (i % 4 < 2 ? 0.f : 0.0004f);
        ribs.add({radius * std::cos(angle), radius * std::sin(angle)});
    }

    auto crown = transformed(extrude(ribs, 0.0115f, {.edge = 0.0009f, .creaseDegrees = 80.f}),
                             at({0.f, 0.0088f, 0.f}, turnX(-90.f)));
    auto skirt = lathe({{0.0122f, 0.0005f},
                        {0.0121f, 0.0018f},
                        {0.0098f, 0.0046f},
                        {0.0082f, 0.0056f},
                        {0.f, 0.0056f}},
                       {.segments = 56, .edge = 0.0004f});
    auto& builder = guitar.builder;
    auto knob = builder.add("Knob",
                            merged({std::move(crown), std::move(skirt)}),
                            guitar.metal.cream,
                            at(position, ontoFace() * turnY(turn)),
                            guitar.frame);

    // Ticks on the slope of the skirt, for its numbers.
    auto ticks = Batch {};

    for (int i = 0; i < 11; ++i)
    {
        auto degrees = 28.f * static_cast<float>(i);
        auto direction = turnY(degrees);
        ticks.add(guitar.metal.black,
                  chamferedBox({0.0003f, 0.0002f, i % 5 == 0 ? 0.0022f : 0.0013f}, 0.00005f),
                  at(direction * Vec3 {0.f, 0.0034f, 0.01095f}, direction * turnX(50.f)));
    }

    ticks.addTo(builder, "KnobTicks", knob);
    guitar.parts.knobs.add(knob);
}

void addBladeSwitch(GuitarBuilder& guitar,
                    const Vec3& position,
                    float turn,
                    MaterialHandle screws)
{
    auto rotation = turnZ(turn);
    guitar.batch.add(guitar.metal.black,
                     chamferedBox({0.027f, 0.0026f, 0.0006f}, 0.0001f),
                     at(position, rotation));

    for (auto side: {-0.0195f, 0.0195f})
        addScrew(guitar.batch,
                 screws,
                 guitar.metal.black,
                 at(position + rotation * Vec3 {side, 0.f, 0.f}, ontoFace()),
                 0.0024f);

    auto& builder = guitar.builder;
    guitar.parts.selector = builder.group(
        "Selector",
        at(position - Vec3 {0.f, 0.f, 0.004f}, rotation * turnY(24.f)),
        guitar.frame);
    builder.add("SelectorBlade",
                chamferedBox({0.0052f, 0.0014f, 0.014f}, 0.0003f),
                guitar.metal.nickel,
                at({0.f, 0.f, 0.007f}),
                guitar.parts.selector);
    builder.add("SelectorTip",
                transformed(blob({0.0082f, 0.012f, 0.006f}, {.boxiness = 0.45f}),
                            at({}, turnX(90.f))),
                guitar.metal.blackGloss,
                at({0.f, 0.f, 0.0165f}),
                guitar.parts.selector);
}

void addBurstJack(GuitarBuilder& guitar)
{
    auto middle = Vec3 {-0.108f, -0.092f, burstTop};
    auto rotation = turnZ(38.f);
    auto outline = smoothOutline({{-0.034f, 0.f},
                                  {-0.027f, 0.0105f},
                                  {-0.006f, 0.0148f},
                                  {0.017f, 0.0115f},
                                  {0.031f, 0.f},
                                  {0.017f, -0.0115f},
                                  {-0.006f, -0.0148f},
                                  {-0.027f, -0.0105f}},
                                 8);
    auto& batch = guitar.batch;
    batch.add(guitar.metal.chrome,
              extrude(outline, 0.003f, {.edge = 0.0013f, .edgeSegments = 4}),
              at(middle, rotation));

    // The sunken cup: a dark shell with a bright, sloping floor.
    auto cup = rotation * turnY(-24.f);
    batch.add(guitar.metal.chrome,
              deformed(torus(0.0105f, 0.0013f),
                       [](const Vec3& p) { return Vec3 {p.x * 1.35f, p.y, p.z}; }),
              at(middle + rotation * Vec3 {-0.004f, 0.f, 0.0013f}, rotation * turnX(90.f)));
    batch.add(guitar.metal.darkMetal,
              deformed(disc(0.0105f), [](const Vec3& p) { return Vec3 {p.x * 1.35f, p.y, p.z}; }),
              at(middle + rotation * Vec3 {-0.004f, 0.f, 0.00165f}, rotation * turnX(90.f)));

    auto socket = middle + rotation * Vec3 {-0.006f, 0.f, 0.002f};
    batch.add(guitar.metal.chrome,
              lathe({{0.0062f, 0.f}, {0.0062f, 0.0035f}, {0.0045f, 0.0045f}, {0.f, 0.0045f}},
                    {.segments = 28, .edge = 0.0003f}),
              at(socket, cup * ontoFace()));

    for (auto x: {-0.0275f, 0.0245f})
        addScrew(batch,
                 guitar.metal.chrome,
                 guitar.metal.black,
                 at(middle + rotation * Vec3 {x, 0.f, 0.0014f}, ontoFace()),
                 0.0024f);

    auto direction = cup * Vec3 {0.f, 0.f, 1.f};
    guitar.addPlug(socket + direction * 0.004f, direction);
}

// Not in the film, but seen when the player turns.
void addBurstBack(GuitarBuilder& guitar, MaterialHandle plate)
{
    auto& batch = guitar.batch;
    auto facingBack = turnY(180.f);
    auto low = -burstTop;

    batch.add(guitar.metal.chrome,
              extrude(rectangleOutline({0.064f, 0.051f}, 0.004f), 0.0018f, {.edge = 0.0006f}),
              at({0.2f, 0.f, low - 0.0006f}, facingBack));
    batch.add(plate,
              extrude(rectangleOutline({0.137f, 0.066f}, 0.006f), 0.0018f, {.edge = 0.0004f}),
              at({0.04f, -0.012f, low - 0.0006f}, facingBack));

    for (auto x: {0.176f, 0.224f})
        for (auto y: {-0.018f, 0.018f})
            addScrew(batch,
                     guitar.metal.chrome,
                     guitar.metal.black,
                     at({x, y, low - 0.0015f}, turnX(-90.f)),
                     0.0042f);

    for (auto x: {-0.022f, 0.102f})
        for (auto y: {-0.039f, 0.015f})
            addScrew(batch,
                     guitar.metal.darkMetal,
                     guitar.metal.black,
                     at({x, y, low - 0.0015f}, turnX(-90.f)));
}

void addBurstHeadstock(GuitarBuilder& guitar, MaterialHandle maple)
{
    const auto& neck = guitar.parts.fretboard;
    auto head = Headstock {};
    head.thickness = 0.0138f;
    head.origin = {neck.scale, 0.f, 0.0238f};

    for (int s = 0; s < guitarStringCount; ++s)
    {
        auto index = static_cast<std::size_t>(s);
        auto step = static_cast<float>(s);
        head.posts[index] = {0.0435f + 0.0245f * step, 0.0158f - 0.0064f * step};
        head.sides[index] = 1.f;
        head.reaches[index] = 0.024f;
    }

    // Our own shape: a stepped shoulder, then a blunt nose that hooks back.
    auto outline = smoothOutline({{0.008f, 0.0205f},   {0.02f, 0.0222f},
                                  {0.0275f, 0.028f},   {0.036f, 0.0315f},
                                  {0.06f, 0.0245f},    {0.11f, 0.0115f},
                                  {0.158f, -0.001f},   {0.176f, -0.003f},
                                  {0.187f, -0.011f},   {0.1915f, -0.0255f},
                                  {0.1885f, -0.041f},  {0.177f, -0.0535f},
                                  {0.1605f, -0.0565f}, {0.147f, -0.049f},
                                  {0.13f, -0.0418f},   {0.1f, -0.0372f},
                                  {0.066f, -0.0315f},  {0.036f, -0.0248f},
                                  {0.02f, -0.0214f},   {0.008f, -0.0205f}},
                                 10);
    auto settings = SlabSettings {.cell = 0.0022f};
    settings.front = [](const Vec2&, float) { return 0.f; };
    settings.back = [depth = head.thickness](const Vec2&, float) { return -depth; };
    settings.frontRim = roundRim(0.0022f, 4);
    settings.backRim = roundRim(0.0035f, 4);
    guitar.addSlab(makeSlab(outline, settings), {maple}, head.placement({}));
    guitar.addThroat(maple, head, 0.03f);
    guitar.addTuners(head);

    // The guides that hold the thin strings down.
    for (auto pair: {0, 1})
    {
        auto first = 2 + 2 * pair;
        auto x = pair == 0 ? 0.07f : 0.052f;
        auto y = 0.5f * (neck.stringYAt(first, neck.scale) + neck.stringYAt(first + 1, neck.scale));
        guitar.batch.add(guitar.metal.chrome,
                         roundedBox({0.0035f, 0.0105f, 0.0012f}, 0.0005f),
                         head.placement({x, y - 0.0003f * static_cast<float>(pair), 0.0088f}));
        guitar.batch.add(guitar.metal.chrome,
                         frustum(0.0014f, 0.0014f, 0.009f, {.segments = 14}),
                         head.placement({x, y, 0.f}, ontoFace()));
    }

    auto anchors = std::array<Vec3, guitarStringCount> {};

    for (int s = 0; s < guitarStringCount; ++s)
    {
        auto saddle = neck.stringPointAt(s, 0.f);
        anchors[static_cast<std::size_t>(s)] = {-0.0105f, saddle.y, saddle.z - 0.0048f};
    }

    guitar.addStrings(head, anchors);
}

// --------------------------------------------------------------- red-brown

constexpr auto carvedTop = 0.0228f;

// How far the edge lies below the middle: the film's body rises towards the
// neck, so that the horns' edges come nearly level with the pickups.
float carvedDropAt(float x)
{
    return std::clamp(0.0105f - 0.04f * x, 0.0035f, 0.0155f);
}

// Traced from the film's overhead and body shots, which agree within a few
// millimetres. Behind the bridge it is stretched to end at the strap button.
Vector<Vec2> carvedOutline()
{
    return smoothOutline(
        {{-0.1695f, 0.f},      {-0.1705f, 0.046f},   {-0.1638f, 0.098f},
         {-0.1517f, 0.1225f},  {-0.129f, 0.1425f},   {-0.1f, 0.155f},
         {-0.0665f, 0.161f},   {-0.04f, 0.1605f},    {-0.0165f, 0.1535f},
         {0.0065f, 0.1385f},   {0.031f, 0.121f},     {0.056f, 0.1095f},
         {0.085f, 0.105f},     {0.105f, 0.1062f},    {0.125f, 0.109f},
         {0.145f, 0.1132f},    {0.167f, 0.1195f},    {0.194f, 0.1285f},
         {0.221f, 0.1355f},    {0.252f, 0.1388f},    {0.279f, 0.136f},
         {0.295f, 0.1303f},    {0.3035f, 0.121f},   {0.3035f, 0.111f},
         {0.296f, 0.1025f},    {0.28f, 0.0975f},     {0.261f, 0.0945f},
         {0.2485f, 0.0905f},   {0.232f, 0.084f},     {0.2205f, 0.0748f},
         {0.2125f, 0.0645f},   {0.208f, 0.0535f},    {0.2075f, 0.045f},
         {0.2105f, 0.0368f},   {0.2165f, 0.0305f},   {0.226f, 0.022f},
         {0.231f, 0.008f},     {0.228f, -0.008f},    {0.215f, -0.02f},
         {0.193f, -0.0285f},   {0.173f, -0.0365f},   {0.1615f, -0.0455f},
         {0.1585f, -0.056f},   {0.161f, -0.0705f},   {0.1675f, -0.0858f},
         {0.18f, -0.0978f},    {0.198f, -0.1045f},   {0.215f, -0.1085f},
         {0.2265f, -0.1125f},  {0.2312f, -0.1185f},  {0.2303f, -0.1258f},
         {0.2215f, -0.1318f},  {0.2085f, -0.136f},   {0.196f, -0.138f},
         {0.1795f, -0.1365f},  {0.159f, -0.1313f},   {0.139f, -0.1235f},
         {0.1165f, -0.1155f},  {0.095f, -0.112f},    {0.0758f, -0.1143f},
         {0.0605f, -0.1204f},  {0.0445f, -0.1288f},  {0.021f, -0.1408f},
         {0.f, -0.1498f},      {-0.021f, -0.1565f},  {-0.0435f, -0.16f},
         {-0.0687f, -0.1602f}, {-0.0945f, -0.1555f}, {-0.114f, -0.147f},
         {-0.133f, -0.1335f},  {-0.1465f, -0.119f},  {-0.1545f, -0.1025f},
         {-0.1625f, -0.062f}},
        8);
}

// Cream, a thin dark line, and the thick cream edge that goes down the side.
Vector<RimRing> boundRim(float depth)
{
    auto rings = Vector<RimRing> {{0.0036f, 0.f, 0.f, 0},
                                  {0.003f, 0.f, 0.f, 1},
                                  {0.0025f, 0.f, 0.f, 2},
                                  {0.0012f, 0.f, 0.f, 1}};

    for (int i = 1; i <= 4; ++i)
    {
        auto turn = 22.5f * static_cast<float>(i);
        auto angle = turn * pi / 180.f;
        rings.add({std::max(0.f, 0.0012f * (1.f - std::sin(angle))),
                   0.0012f * (1.f - std::cos(angle)),
                   turn,
                   1});
    }

    rings.back().inset = 0.f;
    rings.add({0.f, depth, 90.f, 1});
    return rings;
}

// Returns the top's height, for what stands on it.
HeightGrid addCarvedBody(GuitarBuilder& guitar, const Vector<MaterialHandle>& materials)
{
    auto settings = SlabSettings {.cell = 0.0035f};
    settings.front = [](const Vec2& point, float depth)
    { return carvedTop - carvedDropAt(point.x) * (1.f - smoothStep(-0.012f, 0.05f, depth)); };
    settings.back = [](const Vec2& point, float)
    {
        auto beyond = dot(point - Vec2 {0.075f, 0.08f}, normalize(Vec2 {0.12f, 1.f}));
        auto near = (point.x - 0.07f) / 0.08f;
        return -0.0215f + 0.28f * softRamp(beyond, 0.014f) * std::exp(-near * near);
    };
    settings.blurs = 10;
    settings.frontRim = boundRim(0.0065f);
    settings.backRim = roundRim(0.0036f, 4);

    auto slab = makeSlab(carvedOutline(), settings);

    // Stained darker towards the edge.
    slab.parts[0] = coloured(std::move(slab.parts[0]),
                             [&](const Vec3& position, const Vec3&)
                             {
                                 auto depth = slab.front.depthAt({position.x, position.y});
                                 auto light =
                                     std::lerp(0.42f, 1.f, smoothStep(0.f, 0.06f, depth));
                                 return Vec3 {light, light, light};
                             });
    guitar.addSlab(slab, materials, {});

    auto arm = Vec2 {-0.045f, 0.146f};
    guitar.parts.forearmRest = Vec3 {arm.x, arm.y, slab.front.heightAt(arm)} - guitar.rest;
    guitar.parts.forearmNormal = slab.front.normalAt(arm);
    return slab.front;
}

void addHumbucker(GuitarBuilder& guitar, float x, float top)
{
    auto& batch = guitar.batch;
    batch.add(guitar.metal.black,
              extrude(rectangleOutline({0.0445f, 0.0885f}, 0.004f),
                      0.008f,
                      {.edge = 0.0016f}),
              at({x, 0.f, carvedTop + 0.001f}));
    batch.add(guitar.metal.black,
              extrude(rectangleOutline({0.0375f, 0.0715f}, 0.0022f),
                      0.014f,
                      {.edge = 0.0012f}),
              at({x, 0.f, top - 0.007f}));

    // The tape's edge and two rows of slugs, black on black.
    for (auto row: {-0.0092f, 0.0092f})
        addPoles(guitar, guitar.metal.blackGloss, x + row, top + 0.0004f);

    batch.add(guitar.metal.blackGloss,
              chamferedBox({0.0012f, 0.066f, 0.0004f}, 0.0001f),
              at({x, 0.f, top}));

    for (auto side: {-1.f, 1.f})
    {
        addScrew(batch,
                 guitar.metal.nickel,
                 guitar.metal.black,
                 at({x, side * 0.0398f, carvedTop + 0.005f}, ontoFace()),
                 0.0021f);

        for (auto end: {-1.f, 1.f})
            addScrew(batch,
                     guitar.metal.darkMetal,
                     guitar.metal.black,
                     at({x + end * 0.0185f, side * 0.0408f, carvedTop + 0.005f}, ontoFace()),
                     0.0019f);
    }
}

std::array<Vec3, guitarStringCount> addFixedBridge(GuitarBuilder& guitar)
{
    auto& batch = guitar.batch;
    auto anchors = std::array<Vec3, guitarStringCount> {};
    auto crest = guitar.parts.fretboard.stringPointAt(2, 0.f).z;
    auto lean = turnZ(-2.6f);

    batch.add(guitar.metal.darkMetal,
              extrude(rectangleOutline({0.0125f, 0.0865f}, 0.006f, 10),
                      0.0085f,
                      {.edge = 0.0014f, .edgeSegments = 4}),
              at({-0.001f, 0.f, crest - 0.0068f}, lean));

    for (auto side: {-1.f, 1.f})
    {
        auto foot = lean * Vec3 {0.f, side * 0.0372f, 0.f};
        batch.add(guitar.metal.darkMetal,
                  lathe({{0.0068f, 0.f},
                         {0.0064f, 0.0012f},
                         {0.0052f, 0.0022f},
                         {0.0032f, 0.0024f},
                         {0.0032f, crest - carvedTop - 0.0015f},
                         {0.0018f, crest - carvedTop - 0.0009f},
                         {0.f, crest - carvedTop - 0.0009f}},
                        {.segments = 32}),
                  at({foot.x - 0.001f, foot.y, carvedTop - 0.0004f}, ontoFace()));
    }

    for (int s = 0; s < guitarStringCount; ++s)
    {
        auto index = static_cast<std::size_t>(s);
        auto saddle = guitar.parts.fretboard.stringPointAt(s, 0.f);
        auto height = saddle.z - stringRadii[index] - (crest - 0.0048f);
        auto block = extrude({{-0.0042f, 0.f}, {0.0042f, 0.f}, {0.0009f, height}, {-0.0009f, height}},
                             0.0072f,
                             {.edge = 0.0003f});
        batch.add(guitar.metal.nickel,
                  std::move(block),
                  at({0.f, saddle.y, crest - 0.0048f}, turnX(90.f)));
        batch.add(guitar.metal.nickel,
                  frustum(0.0016f, 0.0015f, 0.0014f, {.edge = 0.0003f, .segments = 14}),
                  at({-0.0071f, saddle.y, crest - 0.0062f}, turnZ(90.f)));

        // Down into the body, in a row that slants a little.
        auto hole = Vec3 {-0.057f + 0.0019f * static_cast<float>(s), saddle.y * 1.02f, carvedTop};
        anchors[index] = hole - Vec3 {0.0015f, 0.f, 0.002f};
        batch.add(guitar.metal.darkMetal,
                  torus(0.0024f, 0.0006f, {.segments = 24, .around = 10}),
                  at(hole, ontoFace()));
        batch.add(guitar.metal.black, disc(0.0024f, 20), at(hole + Vec3 {0.f, 0.f, 0.0002f}, ontoFace()));
    }

    return anchors;
}

void addCarvedKnob(GuitarBuilder& guitar, const Vec3& position, float turn)
{
    auto& builder = guitar.builder;
    auto barrel = lathe({{0.0092f, 0.0004f},
                         {0.0092f, 0.0125f},
                         {0.0086f, 0.0142f},
                         {0.f, 0.0142f}},
                        {.segments = 56, .edge = 0.0004f});
    auto knob = builder.add("Knob",
                            std::move(barrel),
                            guitar.metal.darkMetal,
                            at(position, ontoFace() * turnY(turn)),
                            guitar.frame);
    builder.add("KnobCap",
                lathe({{0.0082f, 0.f},
                       {0.0076f, 0.0011f},
                       {0.0056f, 0.0022f},
                       {0.003f, 0.0028f},
                       {0.f, 0.003f}},
                      {.segments = 56, .creaseDegrees = 60.f}),
                guitar.metal.chrome,
                at({0.f, 0.0141f, 0.f}),
                knob);
    builder.add("KnobMark",
                chamferedBox({0.0008f, 0.008f, 0.0004f}, 0.0001f),
                guitar.metal.cream,
                at({0.f, 0.0078f, 0.0092f}),
                knob);
    guitar.parts.knobs.add(knob);
}

void addCarvedHeadstock(GuitarBuilder& guitar,
                        const Vector<MaterialHandle>& materials,
                        const std::array<Vec3, guitarStringCount>& anchors)
{
    const auto& neck = guitar.parts.fretboard;
    auto head = Headstock {};
    head.thickness = 0.0145f;
    head.origin = {neck.scale + 0.0036f, 0.f, neck.top - 0.0062f};
    head.rotation = turnY(11.f);
    head.posts = {Vec2 {0.05f, 0.0262f},
                  Vec2 {0.0855f, 0.0232f},
                  Vec2 {0.1225f, 0.0205f},
                  Vec2 {0.1265f, -0.0205f},
                  Vec2 {0.0885f, -0.0232f},
                  Vec2 {0.052f, -0.0262f}};
    head.sides = {1.f, 1.f, 1.f, -1.f, -1.f, -1.f};
    head.reaches = {0.0275f, 0.0275f, 0.0285f, 0.0285f, 0.0275f, 0.0275f};

    // Flared twice, and cut off in a slanting hollow with the long corner below.
    auto edge = smoothCurve({Vec2 {-0.0125f, 0.0213f},
                             Vec2 {0.004f, 0.0214f},
                             Vec2 {0.0165f, 0.0268f},
                             Vec2 {0.029f, 0.0392f},
                             Vec2 {0.0385f, 0.0458f},
                             Vec2 {0.052f, 0.0452f},
                             Vec2 {0.082f, 0.0402f},
                             Vec2 {0.118f, 0.0382f},
                             Vec2 {0.15f, 0.0408f},
                             Vec2 {0.1735f, 0.0465f}},
                            8);
    auto end = smoothCurve({Vec2 {0.1765f, 0.0435f},
                            Vec2 {0.1725f, 0.03f},
                            Vec2 {0.1725f, 0.012f},
                            Vec2 {0.178f, -0.0095f},
                            Vec2 {0.189f, -0.031f},
                            Vec2 {0.2f, -0.0465f}},
                           8);
    auto under = smoothCurve({Vec2 {0.1965f, -0.0515f},
                              Vec2 {0.176f, -0.0485f},
                              Vec2 {0.146f, -0.0418f},
                              Vec2 {0.114f, -0.0385f},
                              Vec2 {0.082f, -0.0402f},
                              Vec2 {0.052f, -0.0452f},
                              Vec2 {0.0385f, -0.0458f},
                              Vec2 {0.029f, -0.0392f},
                              Vec2 {0.0165f, -0.0268f},
                              Vec2 {0.004f, -0.0214f},
                              Vec2 {-0.0125f, -0.0213f}},
                             8);
    auto outline = Vector<Vec2> {};

    for (const auto* run: {&edge, &end, &under})
        for (const auto& point: *run)
            outline.add(point);

    auto settings = SlabSettings {.cell = 0.0022f};
    settings.front = [](const Vec2&, float) { return 0.f; };
    settings.back = [depth = head.thickness](const Vec2&, float) { return -depth; };
    settings.frontRim = boundRim(0.0055f);
    settings.backRim = roundRim(0.0036f, 4);
    guitar.addSlab(makeSlab(outline, settings), materials, head.placement({}));

    auto cover = roundedOutline(smoothCurve({Vec2 {0.0045f, -0.0102f},
                                             Vec2 {0.0135f, -0.0124f},
                                             Vec2 {0.026f, -0.0112f},
                                             Vec2 {0.0375f, -0.0062f},
                                             Vec2 {0.047f, 0.f},
                                             Vec2 {0.0375f, 0.0062f},
                                             Vec2 {0.026f, 0.0112f},
                                             Vec2 {0.0135f, 0.0124f},
                                             Vec2 {0.0045f, 0.0102f}},
                                            6),
                                0.0006f,
                                3);
    guitar.batch.add(materials[1],
                     extrude(offsetOutline(cover, 0.0008f), 0.0016f, {.edge = 0.0003f}),
                     head.placement({0.f, 0.f, 0.0004f}));
    guitar.batch.add(guitar.metal.blackGloss,
                     extrude(cover, 0.0016f, {.edge = 0.0004f}),
                     head.placement({0.f, 0.f, 0.0009f}));

    guitar.addTuners(head);
    guitar.addStrings(head, anchors);
}

Vec3 smoothMiddle(const Vec3& a, const Vec3& b, float amount, const Vec3& offset)
{
    return lerp(a, b, amount) + offset;
}
} // namespace

Parts addSunburstGuitar(StageBuilder& builder, const GuitarOptions& options)
{
    auto guitar =
        GuitarBuilder {builder, options, "SunburstGuitar", Vec3 {0.086f, -0.118f, 0.f}};
    auto maple = builder.material(Materials::lacqueredWood(
        builder,
        {.tone = Materials::WoodTone::Maple, .stain = {1.12f, 1.06f, 1.f}}));
    auto guardTop = burstTop + 0.0021f;

    addBurstBody(guitar);
    addPickguard(guitar);
    addGuardScrews(guitar, guardTop);
    addBurstPickups(guitar, guardTop);
    addVibratoBridge(guitar);
    addVibratoArm(guitar);
    addBurstKnob(guitar, {0.0405f, -0.0705f, guardTop}, 35.f);
    addBurstKnob(guitar, {-0.0115f, -0.0945f, guardTop}, -60.f);
    addBladeSwitch(guitar, {0.0905f, -0.0805f, guardTop}, 28.f, guitar.metal.darkMetal);
    addBurstJack(guitar);
    addBurstBack(guitar, guitar.metal.cream);

    guitar.addNeck(maple, maple, std::nullopt);
    guitar.addNut(guitar.metal.cream);

    const auto& neck = guitar.parts.fretboard;
    auto dot = circleOutline(0.0032f, 24);

    for (int fret: {3, 5, 7, 9, 12, 15, 17, 19, 21})
    {
        auto x = 0.5f
                 * (neck.fretDistance(static_cast<float>(fret))
                    + neck.fretDistance(static_cast<float>(fret - 1)));

        for (auto side: {-1.f, 1.f})
            if (fret == 12 || side > 0.f)
                guitar.addInlay(
                    guitar.metal.darkMetal, dot, {x, fret == 12 ? side * 0.0125f : 0.f});
    }

    addBurstHeadstock(guitar, maple);
    guitar.addStrapButton({0.3035f, 0.131f, 0.f}, {1.f, 0.12f, 0.f}, true);
    guitar.addStrapButton({-0.1645f, 0.f, 0.f}, {-1.f, 0.f, 0.f}, false);
    return guitar.finish();
}

Parts addRedBrownGuitar(StageBuilder& builder, const GuitarOptions& options)
{
    auto guitar =
        GuitarBuilder {builder, options, "RedBrownGuitar", Vec3 {0.086f, -0.116f, 0.f}};
    auto& neck = guitar.parts.fretboard;
    neck.frets = 24;
    neck.end = 0.1545f;
    neck.top = 0.0335f;
    neck.radius = 0.355f;
    neck.thickness = 0.0062f;
    neck.depthAtNut = 0.0138f;
    neck.depthAtEnd = 0.0155f;
    guitar.pickDistance = 0.08f;

    // Maple's quiet grain under a dark stain: the film's shows hardly any.
    auto stained = Materials::wood(builder,
                                   {.tone = Materials::WoodTone::Maple,
                                    .roughness = 0.4f,
                                    .stain = {0.13f, 0.062f, 0.1f}});
    stained.normalScale = 0.4f;
    stained.name = "RedBrownSatin";
    auto wood = builder.material(stained);
    auto binding =
        builder.material(Materials::glossyPlastic(builder, {0.78f, 0.73f, 0.52f}));
    auto ebony = builder.material(Materials::wood(
        builder,
        {.tone = Materials::WoodTone::Walnut, .roughness = 0.42f, .stain = {0.045f, 0.062f, 0.1f}}));
    auto slabMaterials = Vector<MaterialHandle> {wood, binding, guitar.metal.black};

    auto top = addCarvedBody(guitar, slabMaterials);
    guitar.addNeck(wood, ebony, binding);
    guitar.addNut(guitar.metal.black);
    guitar.addSideDots(guitar.metal.black);

    auto silver = builder.material(Materials::nickel(builder, 0.32f));
    auto twelfth = 0.5f * (neck.fretDistance(12.f) + neck.fretDistance(11.f));
    guitar.addInlay(silver,
                    {{-0.0035f, 0.0155f},
                     {0.0042f, 0.0155f},
                     {0.0006f, 0.006f},
                     {0.0062f, 0.0068f},
                     {-0.0028f, -0.0085f},
                     {-0.0008f, 0.0012f},
                     {-0.006f, 0.f}},
                    {twelfth, 0.001f});
    guitar.addInlay(silver,
                    {{0.0048f, -0.003f},
                     {0.0016f, -0.0148f},
                     {-0.0062f, -0.0128f},
                     {-0.0022f, -0.0112f},
                     {0.0008f, -0.0062f}},
                    {twelfth, 0.f});

    addHumbucker(guitar, 0.1275f, 0.0332f);
    addHumbucker(guitar, 0.0345f, 0.0345f);
    auto anchors = addFixedBridge(guitar);

    auto onTop = [&](float x, float y) { return Vec3 {x, y, top.heightAt({x, y})}; };
    addCarvedKnob(guitar, onTop(0.05f, -0.0665f), 30.f);
    addCarvedKnob(guitar, onTop(0.012f, -0.0815f), -25.f);
    addCarvedKnob(guitar, onTop(-0.026f, -0.0965f), 70.f);
    addBladeSwitch(guitar, onTop(0.0935f, -0.0715f), 62.f, guitar.metal.darkMetal);

    addCarvedHeadstock(guitar, slabMaterials, anchors);
    guitar.addStrapButton({0.303f, 0.1265f, -0.004f}, {0.99f, 0.12f, 0.f}, true);
    guitar.addStrapButton({-0.1695f, 0.f, -0.002f}, {-1.f, 0.f, 0.f}, false);
    guitar.addPlug({-0.1255f, -0.1385f, -0.004f}, {-0.75f, -0.66f, 0.f});
    return guitar.finish();
}

NodeHandle addGuitarStrap(StageBuilder& builder,
                          const Parts& guitar,
                          const Vec3& shoulder,
                          const StrapOptions& options)
{
    auto horn = guitar.hornButton;
    auto end = guitar.endButton;
    auto points = options.path;

    if (points.empty())
        points = {smoothMiddle(horn, shoulder, 0.3f, {0.015f, 0.f, 0.02f}),
                  smoothMiddle(horn, shoulder, 0.75f, {0.012f, 0.f, 0.03f}),
                  shoulder,
                  smoothMiddle(shoulder, end, 0.3f, {0.f, 0.f, -options.backDepth}),
                  smoothMiddle(shoulder, end, 0.75f, {-0.02f, 0.f, -options.backDepth})};

    auto path = Vector<Vec3> {horn};

    for (const auto& point: points)
        path.add(point);

    path.add(end);
    path = smoothCurve(path, 16);

    // Leather from both buttons, 7 cm, over the webbing's ends.
    auto travelled = Vector<float> {0.f};

    for (int i = 1; i < path.size(); ++i)
        travelled.add(travelled.back() + length(path[i] - path[i - 1]));

    auto total = travelled.back();
    auto webbing = Vector<Vec3> {};
    auto hornLeather = Vector<Vec3> {};
    auto endLeather = Vector<Vec3> {};

    for (int i = 0; i < path.size(); ++i)
    {
        auto along = travelled[i];

        if (along > 0.04f && along < total - 0.04f)
            webbing.add(path[i]);
        if (along < 0.085f)
            hornLeather.add(path[i]);
        if (along > total - 0.085f)
            endLeather.add(path[i]);
    }

    auto root = builder.group("GuitarStrap", {}, guitar.root);
    auto cloth = builder.material(Materials::wovenFabric(
        builder, {.colour = options.colour, .threadPitch = 0.0005f}));
    auto leather = builder.material(Materials::leather(builder, {.gloss = 0.35f, .wear = 0.7f}));
    auto front = Vec3 {0.f, 0.f, 1.f};
    auto flat = SweepSettings {.smooth = false,
                               .startCap = Cap::Flat,
                               .endCap = Cap::Flat,
                               .capEdge = 0.0005f,
                               .up = front};
    builder.add("Webbing", strap(webbing, options.width, 0.0022f, flat), cloth, {}, root);

    // The end leather's front faces the other way round, behind the player.
    auto addLeather = [&](const Vector<Vec3>& leatherPath, bool isHorn)
    {
        auto settings = flat;
        settings.scales = isHorn ? Vector<float> {0.62f, 0.95f, 1.f, 1.f}
                                 : Vector<float> {1.f, 1.f, 0.95f, 0.62f};
        builder.add("StrapLeather",
                    strap(leatherPath, options.width * 1.02f, 0.0044f, settings),
                    leather,
                    {},
                    root);
    };

    addLeather(hornLeather, true);
    addLeather(endLeather, false);
    return root;
}

NodeHandle addGuitarPick(StageBuilder& builder, const PickOptions& options)
{
    auto outline = smoothOutline({{0.f, -0.018f},
                                  {0.0042f, -0.0135f},
                                  {0.0125f, 0.0035f},
                                  {0.0112f, 0.0102f},
                                  {0.f, 0.012f},
                                  {-0.0112f, 0.0102f},
                                  {-0.0125f, 0.0035f},
                                  {-0.0042f, -0.0135f}},
                                 8);
    auto plastic = builder.material(Materials::glossyPlastic(builder, options.colour));
    return builder.add("GuitarPick",
                       extrude(outline, 0.0009f, {.edge = 0.0003f}),
                       plastic,
                       options.placement,
                       options.parent);
}
} // namespace Avenger::Props
