#include "Film/Props/DrumKit.h"

#include "Film/Core/Shapes.h"
#include "Film/Kit/Canvas/Canvas.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Materials/Noise.h"
#include "Film/Kit/Materials/SurfaceTextures.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace Avenger::Props
{
using namespace Shapes;

namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

// ---------------------------------------------------------------- placement

float toRadians(float degrees)
{
    return degrees * pi / 180.f;
}

Vec3 pointOf(const TRS& frame, const Vec3& local)
{
    return frame.translation + frame.rotation * local;
}

TRS within(const TRS& outer, const TRS& inner)
{
    return at(pointOf(outer, inner.translation),
              outer.rotation * inner.rotation,
              inner.scale.x);
}

Vec3 localOf(const TRS& frame, const Vec3& point)
{
    return frame.rotation.conjugate() * (point - frame.translation);
}

// Turns +Y to `direction` the shortest way.
Quat alongY(const Vec3& direction)
{
    auto to = normalize(direction);

    if (to.y > 0.99999f)
        return {};

    if (to.y < -0.99999f)
        return turnX(180.f);

    auto axis = normalize(cross(Vec3 {0.f, 1.f, 0.f}, to));
    return Quat::fromAxisAngle(axis, std::acos(to.y));
}

// Turns +Y to `direction` and +X as near to `side` as that allows.
Quat facing(const Vec3& direction, const Vec3& side)
{
    auto y = normalize(direction);
    auto x = normalize(side - y * dot(side, y));
    auto z = cross(x, y);
    auto matrix = Mat4 {};
    matrix.setColumn(0, {x.x, x.y, x.z, 0.f});
    matrix.setColumn(1, {y.x, y.y, y.z, 0.f});
    matrix.setColumn(2, {z.x, z.y, z.z, 0.f});
    matrix.setColumn(3, {0.f, 0.f, 0.f, 1.f});
    return Quat::fromMat4(matrix);
}

// On a circle about +Y: 0 degrees is +Z, 90 is +X.
Vec3 around(float degrees, float radius, float height = 0.f)
{
    auto angle = toRadians(degrees);
    return {radius * std::sin(angle), height, radius * std::cos(angle)};
}

// ---------------------------------------------------------------- materials

struct Finishes
{
    // The hoops, lugs and rods of the drums are the lighter chrome.
    MaterialHandle hoopChrome;
    MaterialHandle chrome, nickel, aluminium, black, plastic, rubber;
    MaterialHandle amber, darkAmber, head, blackHead, bronze;
    MaterialHandle red, blackFelt, greyFelt, whiteFelt, leather, wood, cloth;
    MaterialHandle grille;
};

// Traced reflections have one colour for all of the dark room, which leaves plain
// chrome an even grey. Light and dark streaks lie along U here, round the hoops
// and, as rod() turns its UVs, along the tubes. `darkest` is the dark ones'
// brightness; the rougher, the wider the lamps' own streaks.
Material streakedChrome(StageBuilder& builder, float darkest, float roughness)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.3f, 0.045f};
    recipe.width = 64;
    recipe.height = 256;
    recipe.hasNormal = false;
    recipe.texel = [darkest, roughness](const Vec2& uv)
    {
        auto streak = Noise::fractal(uv, {1, 7}, 2, 241);
        auto light = std::clamp(0.6f + 2.6f * streak, 0.f, 1.f);
        light = light * light * (3.f - 2.f * light);

        auto texel = SurfaceTexel {};
        texel.metalness = 1.f;
        texel.colour = Vec3 {0.96f, 0.97f, 0.98f} * (darkest + (1.f - darkest) * light);
        texel.roughness = roughness;
        return texel;
    };

    auto material = metal("StreakedChrome", {1.f, 1.f, 1.f}, roughness);
    setTextures(material,
                surfaceTextures(builder,
                                textureKey("streaked-chrome", darkest, roughness),
                                recipe));
    return material;
}

// Smooth pale brass with fine rings from the lathe: U runs round the cymbal, V
// outwards. Real metal would reflect the dark room and go brown, so part of it is
// not metal: that part follows the lamps.
Material lathedBrass(StageBuilder& builder)
{
    constexpr auto metalness = 0.86f;
    constexpr auto roughness = 0.36f;

    auto recipe = SurfaceRecipe {};
    recipe.size = {0.3f, 0.1f};
    recipe.width = 64;
    recipe.height = 1024;
    recipe.texel = [](const Vec2& uv)
    {
        auto grooves = Noise::fractal(uv, {1, 80}, 2, 251, 0.7f);
        auto bands = Noise::fractal(uv, {1, 9}, 2, 252);

        auto texel = SurfaceTexel {};
        texel.metalness = metalness;
        texel.colour =
            Vec3 {0.70f, 0.50f, 0.26f} * (0.92f + 0.34f * grooves + 0.10f * bands);
        texel.roughness = roughness + 0.03f * bands;
        texel.height = 0.00004f * grooves;
        return texel;
    };

    auto material = metal("LathedBrass", {1.f, 1.f, 1.f}, roughness);
    setTextures(material, surfaceTextures(builder, "drum-kit-brass/", recipe));

    // Dark until a take sets its glow, which then shows the rings.
    material.emissiveTexture = material.baseColourTexture;

    // Highlights stretch across the rings, into the soft spokes of a cymbal.
    material.anisotropy =
        EACPModels::AnisotropyLayer {.strength = 0.55f, .rotation = pi * 0.5f};
    return material;
}

Finishes makeFinishes(StageBuilder& builder)
{
    using namespace Materials;
    auto finishes = Finishes {};
    finishes.chrome = builder.material(streakedChrome(builder, 0.12f, 0.1f));

    // Partly not metal, for the same reason as the cymbals.
    auto hoops = streakedChrome(builder, 0.55f, 0.2f);
    hoops.name = "HoopChrome";
    hoops.metallicFactor = 0.75f;
    finishes.hoopChrome = builder.material(std::move(hoops));
    finishes.nickel = builder.material(nickel(builder));
    finishes.aluminium = builder.material(brushedAluminium(builder, Grain::AlongV));
    finishes.black = builder.material(powderCoat(builder));
    finishes.plastic = builder.material(mattePlastic(builder));
    finishes.rubber = builder.material(rubber(builder));

    // More honey than the kit's orange.
    auto lacquer = [&](const std::string& name, const Vec3& factor)
    {
        auto material = amberLacquer(builder);
        material.name = name;
        material.baseColourFactor.x *= factor.x;
        material.baseColourFactor.y *= factor.y;
        material.baseColourFactor.z *= factor.z;
        return builder.material(std::move(material));
    };
    finishes.amber = lacquer("HoneyLacquer", {0.80f, 1.12f, 0.42f});
    finishes.darkAmber = lacquer("DarkHoneyLacquer", {0.32f, 0.45f, 0.20f});

    finishes.head = builder.material(drumHead(builder, 0.3f));
    finishes.blackHead =
        builder.material("BlackHead", {0.012f, 0.012f, 0.012f}, 0.42f);

    finishes.bronze = builder.material(lathedBrass(builder));

    auto red = nickel(builder);
    red.name = "RedAnodised";
    red.baseColourFactor = {0.62f, 0.025f, 0.02f, 1.f};
    finishes.red = builder.material(std::move(red));

    finishes.blackFelt = builder.material(felt(builder, {0.02f, 0.02f, 0.021f}));
    finishes.greyFelt = builder.material(felt(builder, {0.045f, 0.045f, 0.044f}));
    finishes.whiteFelt = builder.material(felt(builder, {0.75f, 0.73f, 0.68f}));
    finishes.leather =
        builder.material(leather(builder, {.colour = {0.016f, 0.016f, 0.017f}}));
    finishes.wood = builder.material(
        wood(builder,
             {.tone = WoodTone::Maple, .grain = Grain::AlongV, .roughness = 0.5f}));
    finishes.cloth = builder.material(
        wovenFabric(builder, {.colour = {0.014f, 0.014f, 0.015f}}));
    finishes.grille = builder.material(microphoneGrille(builder, grilleBlack));
    return finishes;
}

// Gathers small parts, so that each material of a rigid piece is one mesh.
class Batch
{
public:
    void put(MaterialHandle material, const Primitive& mesh, const TRS& place = {})
    {
        auto placed = transformed(mesh, place);

        for (auto& [handle, gathered]: meshes)
            if (handle.index == material.index)
            {
                append(gathered, placed);
                return;
            }

        meshes.emplace_back(material, std::move(placed));
    }

    void build(StageBuilder& builder,
               const std::string& name,
               NodeHandle parent,
               const TRS& place = {})
    {
        auto number = 0;

        for (auto& [handle, gathered]: meshes)
            builder.add(name + " " + std::to_string(++number),
                        std::move(gathered),
                        handle,
                        place,
                        parent);

        meshes.clear();
    }

private:
    std::vector<std::pair<MaterialHandle, Primitive>> meshes;
};

// ------------------------------------------------------------ small hardware

// U along +Y, for the chrome's streaks.
Primitive withTurnedUvs(Primitive mesh)
{
    for (auto& vertex: mesh.vertices)
        vertex.uv0 = {vertex.uv0.y, vertex.uv0.x};

    return withTangents(std::move(mesh));
}

void rod(Batch& batch,
         MaterialHandle material,
         const Vec3& from,
         const Vec3& to,
         float radius,
         int segments = 20)
{
    // Rounded ends show on tubes, not on bolts.
    auto edge = radius < 0.0055f ? 0.f : std::min(radius * 0.25f, 0.0012f);
    batch.put(material,
              withTurnedUvs(frustum(radius,
                                    radius,
                                    length(to - from),
                                    {.edge = edge, .segments = segments})),
              at(from, alongY(to - from)));
}

// A flat strip on edge: `side` is the way its thickness lies.
void bar(Batch& batch,
         MaterialHandle material,
         const Vec3& from,
         const Vec3& to,
         float width,
         float thickness,
         const Vec3& side)
{
    auto edge = std::min(width, thickness) * 0.25f;
    batch.put(material,
              withTurnedUvs(chamferedBox({thickness, length(to - from), width}, edge)),
              at((from + to) * 0.5f, facing(to - from, side)));
}

Primitive wingNutMesh()
{
    auto hub = lathe({{0.f, 0.f},
                      {0.0075f, 0.f},
                      {0.0075f, 0.004f},
                      {0.0058f, 0.013f},
                      {0.f, 0.013f}},
                     {.segments = 16, .edge = 0.0008f, .edgeSegments = 1});
    auto wing = extrude(roundedOutline({{0.004f, 0.002f},
                                        {0.012f, 0.005f},
                                        {0.019f, 0.017f},
                                        {0.016f, 0.022f},
                                        {0.010f, 0.018f},
                                        {0.004f, 0.011f}},
                                       0.002f,
                                       1),
                        0.0032f,
                        {.edge = 0.0009f, .edgeSegments = 1});
    return merged({hub, wing, transformed(wing, at({}, turnY(180.f)))});
}

// A threaded bolt whose wings end up `reach` out from the origin along +Y.
void wingBolt(Batch& batch, const Finishes& finishes, const TRS& place, float reach)
{
    static const auto wings = wingNutMesh();
    rod(batch, finishes.nickel, place.translation,
        pointOf(place, {0.f, reach, 0.f}), 0.003f, 12);
    batch.put(finishes.chrome, wings, within(place, at({0.f, reach, 0.f})));
}

// The round toothed clutch where a boom turns, its axis along +Y.
void joint(Batch& batch,
           const Finishes& finishes,
           MaterialHandle body,
           const TRS& place,
           float radius)
{
    auto cheek = lathe({{0.f, 0.0025f},
                        {radius, 0.0025f},
                        {radius, 0.011f, Corner::Auto, 0.0008f},
                        {radius * 0.86f, 0.0135f},
                        {radius * 0.74f, 0.0135f},
                        {radius * 0.68f, 0.0105f},
                        {radius * 0.4f, 0.0105f},
                        {radius * 0.36f, 0.0145f},
                        {0.f, 0.0145f}},
                       {.segments = 32, .edgeSegments = 1});
    batch.put(body, cheek, place);
    batch.put(body, cheek, within(place, at({}, turnX(180.f))));

    auto tooth = makeBox({0.0028f, 0.006f, 0.006f});

    for (int i = 0; i < 26; ++i)
    {
        auto degrees = static_cast<float>(i) * 360.f / 26.f;
        batch.put(finishes.nickel,
                  tooth,
                  within(place, at(around(degrees, radius - 0.002f), turnY(degrees))));
    }

    auto screw = lathe({{0.f, 0.f},
                        {radius * 0.24f, 0.f},
                        {radius * 0.24f, 0.004f},
                        {radius * 0.12f, 0.004f},
                        {radius * 0.10f, 0.0025f},
                        {0.f, 0.0025f}},
                       {.segments = 24, .edge = 0.0005f, .edgeSegments = 1});
    batch.put(finishes.nickel, screw, within(place, at({0.f, 0.014f, 0.f})));
}

// Where one tube slides into the next: a collar with a slot and a wing bolt.
void collar(Batch& batch,
            const Finishes& finishes,
            MaterialHandle body,
            const TRS& place,
            float tubeRadius,
            float yaw)
{
    auto r = tubeRadius + 0.0055f;
    batch.put(body,
              lathe({{tubeRadius, -0.022f},
                     {r, -0.022f},
                     {r, -0.012f},
                     {r - 0.0015f, -0.010f},
                     {r - 0.0015f, 0.004f},
                     {r + 0.0008f, 0.006f},
                     {r + 0.0008f, 0.020f},
                     {tubeRadius * 0.7f, 0.022f},
                     {tubeRadius * 0.7f, -0.022f}},
                    {.segments = 32, .closed = true, .edge = 0.0009f,
                     .edgeSegments = 1}),
              place);
    auto out = within(place, at({0.f, 0.012f, 0.f}, turnY(yaw)));
    batch.put(body,
              chamferedBox({0.016f, 0.014f, 0.018f}, 0.002f),
              within(out, at({0.f, 0.f, r + 0.006f})));
    wingBolt(batch,
             finishes,
             within(out, at({0.f, 0.f, r + 0.010f}, turnX(90.f))),
             0.014f);
}

Primitive footMesh()
{
    return lathe({{0.f, 0.f},
                  {0.014f, 0.f},
                  {0.016f, 0.004f},
                  {0.015f, 0.014f},
                  {0.010f, 0.026f},
                  {0.f, 0.028f}},
                 {.segments = 24, .edge = 0.002f, .edgeSegments = 2});
}

struct TripodSettings
{
    float spread = 0.27f;
    float height = 0.34f;
    float braceHeight = 0.15f;
    float yaw = 0.f;
    std::vector<float> legs {0.f, 120.f, 240.f};
    float tube = 0.0145f;
};

// Double-braced legs around an upright tube at `base` on the floor.
void tripod(Batch& batch,
            const Finishes& finishes,
            MaterialHandle metal,
            const Vec3& base,
            const TripodSettings& settings)
{
    auto hub = lathe({{settings.tube, -0.013f},
                      {settings.tube + 0.007f, -0.013f},
                      {settings.tube + 0.007f, 0.013f},
                      {settings.tube, 0.013f}},
                     {.segments = 32, .closed = true, .edge = 0.0015f,
                      .edgeSegments = 2});
    batch.put(metal, hub, at(base + Vec3 {0.f, settings.height, 0.f}));
    batch.put(metal, hub, at(base + Vec3 {0.f, settings.braceHeight, 0.f}));
    rod(batch,
        metal,
        base + Vec3 {0.f, 0.05f, 0.f},
        base + Vec3 {0.f, settings.height + 0.02f, 0.f},
        settings.tube,
        32);

    static const auto foot = footMesh();

    for (auto leg: settings.legs)
    {
        auto degrees = settings.yaw + leg;
        auto side = around(degrees + 90.f, 1.f);
        auto top = base + around(degrees, settings.tube + 0.010f, settings.height);
        auto low = base + around(degrees, settings.spread, 0.018f);
        auto middle = lerp(top, low, 0.52f);
        auto inner =
            base + around(degrees, settings.tube + 0.010f, settings.braceHeight);

        for (auto offset: {-0.0085f, 0.0085f})
        {
            auto shift = side * offset;
            bar(batch, metal, top + shift, low + shift, 0.0135f, 0.0024f, side);
            bar(batch,
                metal,
                inner + shift * 0.62f,
                middle + shift * 0.62f,
                0.0115f,
                0.0022f,
                side);
        }

        for (const auto& pin: {top, middle, inner, lerp(top, low, 0.93f)})
            rod(batch,
                finishes.nickel,
                pin - side * 0.0125f,
                pin + side * 0.0125f,
                0.0034f,
                12);

        batch.put(finishes.rubber,
                  foot,
                  at(low - Vec3 {0.f, 0.018f, 0.f}, turnY(degrees)));
    }
}

void cable(Batch& batch,
           const Finishes& finishes,
           const Vector<Vec3>& points,
           float radius = 0.0029f)
{
    // The curve may dip between its points: not into the floor.
    auto path = smoothCurve(points, 8);

    for (auto& point: path)
        point.y = std::max(point.y, radius);

    batch.put(finishes.rubber, sweep(path, radius, {.smooth = false, .around = 6}));
}

// ------------------------------------------------------------------- prints

const auto ink = hex(0x15130f);

// A picture lying on a surface that faces +Y, its top towards -Z. `height` is
// the surface's own, from the picture's middle.
void print(StageBuilder& builder,
           const std::string& name,
           const Canvas& canvas,
           float width,
           const TRS& place,
           NodeHandle parent,
           const HeightFunction& height = [](float, float) { return 0.f; })
{
    auto depth = width * canvas.getHeight() / canvas.getWidth();
    auto patch = sheet(width, depth, height, {.columns = 24, .rows = 16});

    for (auto& vertex: patch.vertices)
        vertex.uv0 = {vertex.position.x / width + 0.5f,
                      vertex.position.z / depth + 0.5f};

    builder.add(name,
                withTangents(std::move(patch)),
                decalMaterial(builder, name, canvas, 0.55f),
                place,
                parent);
}

Canvas clearCanvas(int width, int height, const Rgba& colour)
{
    auto canvas = Canvas {width, height};
    auto background = colour;
    background.a = 0.f;
    canvas.clear(background);
    return canvas;
}

Canvas headBadge()
{
    auto canvas = clearCanvas(384, 192, ink);
    canvas.strokeEllipse({14, 24, 356, 144}, 16, ink);
    canvas.drawText("AVENGE",
                    {192, 97},
                    76,
                    ink,
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true});
    return canvas;
}

Canvas markerWord(const std::string& word)
{
    auto blue = hex(0x1d3fae);
    auto canvas = clearCanvas(384, 160, blue);
    canvas.drawText(word,
                    {192, 82},
                    word.size() > 5 ? 98.f : 112.f,
                    blue,
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true,
                     .italic = true,
                     .rotation = -4.f});
    return canvas;
}

Canvas yellowTag()
{
    auto canvas = Canvas {512, 512};
    canvas.clear(hex(0xffe000));
    canvas.fillRect({0, 0, 512, 512},
                    Paint::linear({0, 0}, {512, 512}, hex(0xffe91c), hex(0xf5cf00)));
    // A quick face with its hair on end.
    canvas.drawCurve({{150, 210}, {170, 380}, {262, 432}, {352, 372}, {366, 214}},
                     13, ink);
    canvas.drawCurve({{128, 226}, {168, 104}, {206, 186}, {246, 76}, {286, 182},
                      {338, 92}, {388, 222}},
                     13, ink);
    canvas.strokeCircle({214, 262}, 24, 10, ink);
    canvas.strokeCircle({306, 258}, 24, 10, ink);
    canvas.drawCurve({{206, 350}, {262, 374}, {318, 340}}, 12, ink);
    canvas.addGrain({.speckle = 0.03f});
    return canvas;
}

// Block letters over the lower halves of many rings, like ripples.
Canvas ringedWord()
{
    auto canvas = clearCanvas(1024, 640, ink);

    for (int ring = 0; ring < 9; ++ring)
    {
        auto radius = 48.f + 40.f * static_cast<float>(ring);
        auto arc = Points {};

        for (int step = 0; step <= 40; ++step)
        {
            auto angle = pi * (0.02f + 0.96f * static_cast<float>(step) / 40.f);
            arc.push_back({512.f + radius * std::cos(angle),
                           232.f + radius * std::sin(angle)});
        }

        canvas.drawPolyline(arc, 13, ink);
    }

    canvas.drawText("AVENGER",
                    {512, 128},
                    196,
                    ink,
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true,
                     .letterSpacing = 0.04f});
    return canvas;
}

Canvas blockLetters(const std::string& letters, const std::string& small)
{
    auto canvas = clearCanvas(640, 384, ink);

    if (!small.empty())
        canvas.drawText(small,
                        {320, 40},
                        36,
                        ink,
                        {.align = TextAlign::Centre, .anchor = TextAnchor::Middle});

    auto options = TextOptions {.align = TextAlign::Centre,
                                .anchor = TextAnchor::Middle,
                                .bold = true};
    options.outline = 14.f;
    options.outlineColour = ink;
    canvas.drawText(letters, {320, 220}, 300, ink, options);
    return canvas;
}

// ------------------------------------------------------------------- anchors

StrikeAnchor strikeAnchor(StageBuilder& builder,
                          const std::string& name,
                          NodeHandle parent,
                          const TRS& parentInKit,
                          const Vec3& local,
                          const Vec3& normal)
{
    auto unit = normalize(normal);
    return {builder.group(name, at(local, alongY(unit)), parent),
            pointOf(parentInKit, local),
            parentInKit.rotation * unit};
}

// -------------------------------------------------------------------- drums

struct DrumShape
{
    std::string name;
    float radius = 0.f;
    float depth = 0.f;
    int lugs = 6;
    float firstLug = 0.f;

    // One lug halfway down for both rods, as on the snare.
    bool sharedLugs = false;
    bool woodenHoops = false;
};

Primitive headMesh(float radius)
{
    return mapPlanar(lathe({{radius - 0.002f, -0.010f},
                            {radius - 0.004f, -0.0035f},
                            {radius - 0.010f, -0.0004f},
                            {radius - 0.018f, 0.f},
                            {radius * 0.6f, 0.f},
                            {radius * 0.25f, 0.f},
                            {0.f, 0.f}},
                           {.segments = 96}),
                     {0.f, 1.f, 0.f});
}

// Pressed steel, flanged three times.
Primitive steelHoop(float radius, bool isClose)
{
    auto a = radius + 0.0015f;
    return lathe({{a + 0.0135f, -0.0115f},
                  {a + 0.0135f, -0.0088f},
                  {a + 0.0045f, -0.0075f},
                  {a + 0.0026f, -0.005f},
                  {a + 0.0026f, 0.0095f},
                  {a + 0.0072f, 0.0115f},
                  {a + 0.0066f, 0.0142f},
                  {a + 0.0012f, 0.0132f},
                  {a, 0.0105f},
                  {a, -0.0085f},
                  {a + 0.003f, -0.0112f}},
                 {.segments = 96, .closed = true,
                  .edge = isClose ? 0.0007f : 0.f, .edgeSegments = 1});
}

// A round puck with rings turned into its face, facing +Y, its foot at y = 0.
Primitive lugMesh()
{
    return lathe({{0.f, -0.002f},
                  {0.0125f, -0.002f},
                  {0.0125f, 0.007f},
                  {0.0215f, 0.009f},
                  {0.0215f, 0.0185f, Corner::Auto, 0.0009f},
                  {0.0172f, 0.0205f},
                  {0.0166f, 0.0180f},
                  {0.0140f, 0.0180f},
                  {0.0134f, 0.0212f},
                  {0.0100f, 0.0212f},
                  {0.0094f, 0.0187f},
                  {0.0070f, 0.0187f},
                  {0.0064f, 0.0222f},
                  {0.f, 0.0228f}},
                 {.segments = 32, .edgeSegments = 2,
                  .creaseDegrees = 25.f});
}

// A tuning rod: its square head, washer and thread, from the hoop at y = 0.
void tensionRod(Batch& batch,
                const Finishes& finishes,
                const TRS& place,
                float reach)
{
    rod(batch,
        finishes.nickel,
        pointOf(place, {0.f, -reach, 0.f}),
        pointOf(place, {0.f, 0.002f, 0.f}),
        0.0027f,
        12);
    batch.put(finishes.chrome,
              frustum(0.0068f, 0.0058f, 0.0022f, {.segments = 18}),
              place);
    batch.put(finishes.chrome,
              chamferedBox({0.0062f, 0.0095f, 0.0062f}, 0.0009f),
              within(place, at({0.f, 0.0065f, 0.f})));
}

// One end's hoop, rods and lugs. In the frame of that end's head, +Y outwards.
void drumEnd(Batch& batch,
             const Finishes& finishes,
             const DrumShape& shape,
             const TRS& end,
             float lugDepth,
             float turn)
{
    static const auto lug = lugMesh();
    auto r = shape.radius;

    if (shape.woodenHoops)
    {
        batch.put(finishes.amber,
                  lathe({{r + 0.016f, -0.014f},
                         {r + 0.016f, 0.024f},
                         {r + 0.003f, 0.024f},
                         {r + 0.003f, -0.014f}},
                        {.segments = 112, .closed = true, .edge = 0.002f,
                         .edgeSegments = 2}),
                  end);
        batch.put(finishes.aluminium,
                  lathe({{r + 0.0164f, -0.001f},
                         {r + 0.0164f, 0.012f},
                         {r + 0.0150f, 0.012f},
                         {r + 0.0150f, -0.001f}},
                        {.segments = 112, .closed = true}),
                  end);
    }
    else
        batch.put(finishes.chrome, steelHoop(r, shape.sharedLugs), end);

    auto rodRadius = r + (shape.woodenHoops ? 0.0200f : 0.0145f);

    for (int i = 0; i < shape.lugs; ++i)
    {
        auto degrees = turn
                       + 360.f * static_cast<float>(i)
                             / static_cast<float>(shape.lugs);
        auto out = within(end, at({}, turnY(degrees)));

        if (shape.woodenHoops)
        {
            // A claw hooked over the hoop.
            batch.put(finishes.chrome,
                      chamferedBox({0.022f, 0.005f, 0.030f}, 0.0012f),
                      within(out, at({0.f, 0.0262f, r + 0.013f})));
            batch.put(finishes.chrome,
                      chamferedBox({0.022f, 0.040f, 0.006f}, 0.0016f),
                      within(out, at({0.f, 0.008f, r + 0.0205f})));
            batch.put(finishes.chrome,
                      chamferedBox({0.016f, 0.012f, 0.016f}, 0.0022f),
                      within(out, at({0.f, -0.012f, rodRadius + 0.004f})));
            rod(batch,
                finishes.nickel,
                pointOf(out, {0.f, -lugDepth, rodRadius}),
                pointOf(out, {0.f, 0.010f, rodRadius + 0.004f}),
                0.003f,
                12);
            batch.put(finishes.chrome,
                      chamferedBox({0.0065f, 0.012f, 0.0065f}, 0.001f),
                      within(out, at({0.f, 0.014f, rodRadius + 0.005f})));
        }
        else
        {
            // The hoop's ear.
            batch.put(finishes.chrome,
                      chamferedBox({0.024f, 0.0032f, 0.013f}, 0.0009f),
                      within(out, at({0.f, -0.0096f, rodRadius + 0.001f})));
            tensionRod(batch,
                       finishes,
                       within(out, at({0.f, -0.008f, rodRadius})),
                       lugDepth - 0.008f);
        }

        if (lugDepth > 0.f && (!shape.sharedLugs || turn == shape.firstLug))
            batch.put(finishes.chrome,
                      lug,
                      within(out,
                             at({0.f, -lugDepth, r - 0.003f}, turnX(90.f))));
    }
}

// Shell, heads, hoops, lugs and rods under one node at the batter head's
// middle, +Y out of the head.
DrumParts addDrum(StageBuilder& builder,
                  Finishes finishes,
                  const DrumShape& shape,
                  MaterialHandle shell,
                  const TRS& place,
                  NodeHandle kit)
{
    finishes.chrome = finishes.hoopChrome;

    auto parts = DrumParts {};
    parts.radius = shape.radius;
    parts.root = builder.group(shape.name, place, kit);

    auto batch = Batch {};
    auto r = shape.radius;
    batch.put(shell,
              frustum(r - 0.003f,
                      r - 0.003f,
                      shape.depth - 0.004f,
                      {.open = true, .segments = 96}),
              at({0.f, 0.002f - shape.depth, 0.f}));

    auto bottom = at({0.f, -shape.depth, 0.f}, turnX(180.f));
    auto head = shape.woodenHoops ? finishes.blackHead : finishes.head;
    batch.put(head, headMesh(r));
    batch.put(head, headMesh(r), bottom);

    auto lugDepth = shape.sharedLugs
                        ? shape.depth * 0.5f
                        : std::min(0.056f, shape.depth * 0.32f);
    drumEnd(batch, finishes, shape, {}, lugDepth, shape.firstLug);

    // Upside down, angles run the other way from the back.
    drumEnd(batch, finishes, shape, bottom, lugDepth, 180.f - shape.firstLug);

    // The air vent, between two lugs.
    auto vent = within(at({}, turnY(shape.firstLug
                                    + 180.f / static_cast<float>(shape.lugs))),
                       at({0.f, -shape.depth * 0.5f, r - 0.0035f}, turnX(90.f)));
    batch.put(finishes.nickel,
              transformed(lathe({{0.f, 0.f},
                                 {0.016f, 0.f},
                                 {0.016f, 0.0016f},
                                 {0.006f, 0.0022f},
                                 {0.005f, 0.0034f},
                                 {0.0035f, 0.0034f},
                                 {0.0032f, 0.0005f},
                                 {0.f, 0.0005f}},
                                {.segments = 32, .edge = 0.0004f,
                                 .edgeSegments = 1}),
                          {}),
              vent);
    batch.build(builder, shape.name + " part", parts.root);

    parts.head = strikeAnchor(
        builder, shape.name + " strike", parts.root, place, {}, {0.f, 1.f, 0.f});

    auto back = place.rotation.conjugate() * Vec3 {0.f, 0.f, -1.f};
    back.y = 0.f;

    if (length(back) > 0.1f)
        parts.rim = strikeAnchor(builder,
                                 shape.name + " rim",
                                 parts.root,
                                 place,
                                 normalize(back) * (r + 0.005f)
                                     + Vec3 {0.f, 0.0142f, 0.f},
                                 {0.f, 1.f, 0.f});
    return parts;
}

// ------------------------------------------------------------------ cymbals

struct CymbalShape
{
    float radius = 0.2f;

    float bellRadius() const { return radius * 0.235f; }
    float bellHeight() const { return radius * 0.085f; }
    float bowHeight() const { return radius * 0.105f; }

    // The upper surface over the middle, 0 at the hole.
    float heightAt(float distance) const
    {
        auto share = std::clamp(distance / bellRadius(), 0.f, 1.f);
        auto bell = bellHeight() * std::pow(share, 2.4f);

        if (distance <= bellRadius())
            return -bell;

        auto out = (distance - bellRadius()) / (radius - bellRadius());
        return -bell - bowHeight() * (0.35f * out + 0.65f * out * out);
    }

    float drop() const { return -heightAt(radius); }
};

constexpr auto cymbalThickness = 0.0011f;
constexpr auto holeRadius = 0.0055f;

Primitive cymbalMesh(const CymbalShape& shape)
{
    auto distances = std::vector<float> {holeRadius};

    for (int i = 1; i <= 7; ++i)
        distances.push_back(holeRadius
                            + (shape.bellRadius() - holeRadius)
                                  * static_cast<float>(i) / 7.f);

    for (int i = 1; i <= 7; ++i)
        distances.push_back(shape.bellRadius()
                            + (shape.radius - shape.bellRadius())
                                  * static_cast<float>(i) / 7.f);

    auto profile = Vector<ProfilePoint> {};

    for (auto distance: distances)
        profile.add({distance, shape.heightAt(distance) - cymbalThickness});

    for (auto it = distances.rbegin(); it != distances.rend(); ++it)
        profile.add({*it, shape.heightAt(*it)});

    auto mesh = lathe(profile, {.segments = 88, .closed = true});

    // The tone grooves follow the distance from the middle on both faces.
    for (auto& vertex: mesh.vertices)
    {
        auto& p = vertex.position;
        vertex.uv0.y = std::sqrt(p.x * p.x + p.z * p.z);
    }

    return withTangents(std::move(mesh));
}

// The same with a ring of large round holes: each hole's sector is a patch of
// its own, spun out from the hole to the sector's sides.
Primitive holedCymbalMesh(const CymbalShape& shape, int holes, float holeSize)
{
    constexpr auto steps = 32;
    constexpr auto rings = 3;
    auto middle = shape.radius * 0.64f;
    auto inside = shape.radius * 0.36f;
    auto outside = shape.radius * 0.92f;
    auto half = pi / static_cast<float>(holes);
    auto mesh = Primitive {};

    auto vertex = [&](float distance, float angle, bool isTop)
    {
        auto v = Vertex {};
        v.position = {distance * std::sin(angle),
                      shape.heightAt(distance) - (isTop ? 0.f : cymbalThickness),
                      distance * std::cos(angle)};
        v.normal = {0.f, isTop ? 1.f : -1.f, 0.f};
        v.uv0 = {angle * shape.radius, distance};
        mesh.vertices.add(v);
        return static_cast<std::uint32_t>(mesh.vertices.size() - 1);
    };
    auto triangle = [&](std::uint32_t a, std::uint32_t b, std::uint32_t c)
    {
        mesh.indices.add(a);
        mesh.indices.add(b);
        mesh.indices.add(c);
    };

    // `isTop` faces up when the columns run to +X seen from the front and the
    // rows inwards.
    auto patch = [&](int columns, int rows, bool isTop, auto&& place)
    {
        auto base = static_cast<std::uint32_t>(mesh.vertices.size());
        auto stride = static_cast<std::uint32_t>(columns + 1);

        for (int row = 0; row <= rows; ++row)
            for (int column = 0; column <= columns; ++column)
            {
                auto polar = place(column, row);
                vertex(polar.x, polar.y, isTop);
            }

        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
            {
                auto a = base + static_cast<std::uint32_t>(row) * stride
                         + static_cast<std::uint32_t>(column);
                auto b = a + 1;
                auto c = b + stride;
                auto d = a + stride;

                if (isTop)
                {
                    triangle(a, b, c);
                    triangle(a, c, d);
                }
                else
                {
                    triangle(a, c, b);
                    triangle(a, d, c);
                }
            }
    };

    for (auto isTop: {true, false})
    {
        auto annulus = [&](float from, float to, int rows)
        {
            patch(holes * 16,
                  rows,
                  isTop,
                  [&](int column, int row)
                  {
                      auto share = static_cast<float>(row) / static_cast<float>(rows);
                      return Vec2 {from + (to - from) * share,
                                   half
                                       * (2.f * static_cast<float>(column) / 16.f
                                          - 1.f)};
                  });
        };

        annulus(inside, holeRadius, 10);
        annulus(shape.radius, outside, 2);

        for (int hole = 0; hole < holes; ++hole)
        {
            auto centre = 2.f * half * static_cast<float>(hole);

            patch(steps,
                  rings,
                  isTop,
                  [&](int column, int row)
                  {
                      auto turn = 2.f * pi * static_cast<float>(column)
                                  / static_cast<float>(steps);
                      auto across = std::sin(turn);
                      auto up = std::cos(turn);
                      auto reach = 1e9f;

                      if (std::abs(across) > 1e-5f)
                          reach = half * middle / std::abs(across);

                      if (up > 1e-5f)
                          reach = std::min(reach, (outside - middle) / up);

                      if (up < -1e-5f)
                          reach = std::min(reach, (inside - middle) / up);

                      auto share = static_cast<float>(row) / static_cast<float>(rings);
                      auto far = reach + (holeSize - reach) * share;
                      return Vec2 {middle + up * far, centre + across * far / middle};
                  });
        }
    }

    // The cut edges of the holes, and the rim.
    auto wall = [&](int columns, auto&& place)
    {
        for (int column = 0; column < columns; ++column)
        {
            auto from = place(column);
            auto to = place(column + 1);
            auto a = vertex(from.x, from.y, false);
            auto b = vertex(to.x, to.y, false);
            auto c = vertex(to.x, to.y, true);
            auto d = vertex(from.x, from.y, true);
            triangle(a, b, c);
            triangle(a, c, d);
        }
    };

    wall(holes * 16,
         [&](int column)
         {
             return Vec2 {shape.radius,
                          2.f * half * static_cast<float>(column) / 16.f};
         });

    for (int hole = 0; hole < holes; ++hole)
        wall(steps,
             [&](int column)
             {
                 auto turn = -2.f * pi * static_cast<float>(column)
                             / static_cast<float>(steps);
                 return Vec2 {middle + holeSize * std::cos(turn),
                              2.f * half * static_cast<float>(hole)
                                  + holeSize * std::sin(turn) / middle};
             });

    return withTangents(withSmoothNormals(std::move(mesh), 40.f));
}

struct CymbalPrint
{
    Canvas canvas;
    float width = 0.f;

    // Where round the cymbal, and how far out its middle is, of the radius.
    float degrees = 0.f;
    float distance = 0.62f;
};

// The cymbal and its anchors, on a node at `place` whose +Y is the tilter's.
CymbalParts addCymbal(StageBuilder& builder,
                      const Finishes& finishes,
                      const std::string& name,
                      const CymbalShape& shape,
                      Primitive mesh,
                      const std::vector<CymbalPrint>& prints,
                      const TRS& place,
                      NodeHandle parent)
{
    auto parts = CymbalParts {};
    parts.radius = shape.radius;
    parts.cymbal = builder.group(name, place, parent);
    builder.add(name + " bronze", std::move(mesh), finishes.bronze, {}, parts.cymbal);

    auto number = 0;

    for (const auto& picture: prints)
    {
        auto out = shape.radius * picture.distance;
        auto surface = [&](float x, float z)
        {
            return shape.heightAt(std::sqrt(x * x + (z + out) * (z + out)))
                   - shape.heightAt(out);
        };
        print(builder,
              name + " print " + std::to_string(++number),
              picture.canvas,
              picture.width,
              within(at({}, turnY(picture.degrees)),
                     at({0.f, shape.heightAt(out) + 0.0005f, out})),
              parts.cymbal,
              surface);
    }

    // Towards the drummer.
    auto back = place.rotation.conjugate()
                * normalize(Vec3 {-place.translation.x, 0.f, -place.translation.z});
    back.y = 0.f;
    back = normalize(back);
    auto edge = back * shape.radius
                + Vec3 {0.f, shape.heightAt(shape.radius) - 0.0005f, 0.f};
    auto bow =
        back * (shape.radius * 0.62f)
        + Vec3 {0.f, shape.heightAt(shape.radius * 0.62f), 0.f};
    parts.edge = strikeAnchor(builder,
                              name + " edge",
                              parts.cymbal,
                              place,
                              edge,
                              back * 0.8f + Vec3 {0.f, 0.6f, 0.f});
    parts.bow = strikeAnchor(builder,
                             name + " bow",
                             parts.cymbal,
                             place,
                             bow,
                             back * 0.15f + Vec3 {0.f, 1.f, 0.f});
    return parts;
}

Primitive feltMesh(float radius, float height)
{
    return lathe({{0.004f, 0.f},
                  {radius, 0.f},
                  {radius, height},
                  {0.004f, height}},
                 {.segments = 28, .closed = true, .edge = height * 0.3f,
                  .edgeSegments = 2});
}

// What holds a cymbal: below it a cup, a felt and a post, above it a felt and a
// wing nut. `place` is the cymbal's.
void tilter(Batch& batch,
            const Finishes& finishes,
            const TRS& place,
            float below,
            float above = 0.036f)
{
    rod(batch,
        finishes.nickel,
        pointOf(place, {0.f, -below, 0.f}),
        pointOf(place, {0.f, above, 0.f}),
        0.0038f,
        16);
    batch.put(finishes.chrome,
              frustum(0.0075f, 0.0075f, below - 0.022f,
                      {.edge = 0.001f, .segments = 24}),
              within(place, at({0.f, -below, 0.f})));
    batch.put(finishes.chrome,
              frustum(0.014f, 0.017f, 0.004f, {.edge = 0.001f, .segments = 32}),
              within(place, at({0.f, -0.0195f, 0.f})));
    batch.put(finishes.blackFelt,
              feltMesh(0.0175f, 0.0135f),
              within(place, at({0.f, -0.0155f, 0.f})));
    batch.put(finishes.greyFelt,
              feltMesh(0.0165f, 0.013f),
              within(place, at({0.f, 0.001f, 0.f})));
    static const auto wings = wingNutMesh();
    batch.put(finishes.chrome,
              wings,
              within(place, at({0.f, above - 0.021f, 0.f}, turnY(35.f), 1.15f)));
}

struct StandSettings
{
    Vec3 base;
    float elbow = 0.8f;
    TripodSettings legs;
    bool hasBlackBoom = false;
    float jointRadius = 0.024f;

    // How far the boom goes on behind the elbow.
    float tail = 0.07f;
};

// Floor to tilter for a cymbal at `cymbal`.
void cymbalStand(Batch& batch,
                 const Finishes& finishes,
                 const TRS& cymbal,
                 const StandSettings& settings)
{
    const auto& base = settings.base;
    tripod(batch, finishes, finishes.chrome, base, settings.legs);

    auto up = [&](float height) { return base + Vec3 {0.f, height, 0.f}; };
    auto seam = std::max(0.5f, settings.elbow * 0.62f);
    rod(batch, finishes.chrome, up(0.05f), up(seam), 0.0128f, 32);
    rod(batch, finishes.chrome, up(seam), up(settings.elbow), 0.0095f, 28);
    collar(batch, finishes, finishes.chrome, at(up(seam)), 0.0128f, 150.f);

    auto elbow = up(settings.elbow);
    auto below = 0.075f;
    auto knee = pointOf(cymbal, {0.f, -below, 0.f});
    auto boom = normalize(knee - elbow);
    auto level = cross(boom, Vec3 {0.f, 1.f, 0.f});
    auto side = length(level) > 0.05f ? normalize(level) : Vec3 {1.f, 0.f, 0.f};
    auto metal = settings.hasBlackBoom ? finishes.black : finishes.chrome;

    rod(batch, metal, elbow - boom * settings.tail, knee, 0.0085f, 28);
    batch.put(finishes.rubber,
              frustum(0.0105f, 0.0100f, 0.022f, {.edge = 0.002f, .segments = 24}),
              at(elbow - boom * (settings.tail + 0.008f), alongY(boom)));

    auto aside = elbow + side * 0.016f;
    joint(batch, finishes, metal, at(aside, alongY(side)), settings.jointRadius);
    rod(batch, metal, elbow - side * 0.022f, aside, 0.0125f, 24);
    wingBolt(batch, finishes, at(elbow - side * 0.02f, alongY(-side)), 0.016f);

    joint(batch,
          finishes,
          metal,
          at(knee, alongY(side)),
          settings.jointRadius * 0.72f);
    wingBolt(batch, finishes, at(knee - side * 0.012f, alongY(-side)), 0.012f);
    tilter(batch, finishes, cymbal, below);
}

// ------------------------------------------------------------- double pedal

// All of it turns by this much from rest to the head.
constexpr auto beaterRest = -42.f;
constexpr auto beaterSwing = 52.f;
constexpr auto axleHeight = 0.15f;
constexpr auto sprocketRadius = 0.036f;
constexpr auto boardLength = 0.27f;
constexpr auto boardAngle = 14.f;
constexpr auto hingeHeight = 0.024f;
constexpr auto springLever = 0.026f;
constexpr auto springLength = 0.082f;

float boardRun()
{
    return boardLength * std::cos(toRadians(boardAngle));
}

float toeHeight()
{
    return hingeHeight + boardLength * std::sin(toRadians(boardAngle));
}

float chainLength()
{
    return axleHeight - toeHeight();
}

// Two rows of a roller chain, from the origin down.
Primitive chainMesh(const std::vector<TRS>& links)
{
    auto plate = extrude(roundedOutline({{-0.0026f, -0.0068f},
                                         {0.0026f, -0.0068f},
                                         {0.0032f, 0.f},
                                         {0.0026f, 0.0068f},
                                         {-0.0026f, 0.0068f},
                                         {-0.0032f, 0.f}},
                                        0.0018f,
                                        2),
                         0.0011f);
    auto roller = transformed(
        frustum(0.0027f, 0.0027f, 0.0160f, {.segments = 10}),
        at({-0.008f, 0.f, 0.f}, turnZ(-90.f)));
    auto link = Primitive {};

    for (auto x: {-0.0072f, -0.0010f, 0.0010f, 0.0072f})
        append(link, transformed(plate, at({x, 0.f, 0.f}, turnY(90.f))));

    append(link, transformed(roller, at({0.f, 0.0042f, 0.f})));
    append(link, transformed(roller, at({0.f, -0.0042f, 0.f})));

    auto chain = Primitive {};

    for (const auto& place: links)
        append(chain, transformed(link, place));

    return chain;
}

Primitive springMesh(float radius, float height, int turns)
{
    auto path = Vector<Vec3> {};
    auto samples = turns * 16;

    for (int i = 0; i <= samples; ++i)
    {
        auto share = static_cast<float>(i) / static_cast<float>(samples);
        auto angle = share * static_cast<float>(turns) * 360.f;
        path.add(around(angle, radius, share * height));
    }

    return sweep(path, 0.0011f, {.smooth = false, .around = 6});
}

// The barrel along +Z: a white striking half and a black back half.
void beater(Batch& batch, const Finishes& finishes, float x, float height)
{
    rod(batch, finishes.chrome, {x, -0.03f, 0.f}, {x, height, 0.f}, 0.0031f, 16);
    auto forwards = at({x, height, 0.f}, turnX(90.f));
    batch.put(finishes.blackFelt,
              lathe({{0.f, -0.025f},
                     {0.022f, -0.025f},
                     {0.0245f, -0.018f},
                     {0.0245f, 0.f},
                     {0.f, 0.f}},
                    {.segments = 40, .edge = 0.003f}),
              forwards);
    batch.put(finishes.whiteFelt,
              lathe({{0.f, 0.f},
                     {0.0242f, 0.f},
                     {0.0242f, 0.017f},
                     {0.018f, 0.024f},
                     {0.f, 0.026f}},
                    {.segments = 40, .edge = 0.003f}),
              forwards);
    batch.put(finishes.chrome,
              chamferedBox({0.016f, 0.024f, 0.020f}, 0.002f),
              at({x, 0.f, 0.f}));
    rod(batch, finishes.nickel, {x, 0.f, -0.010f}, {x, 0.f, -0.018f}, 0.0035f, 10);
}

Primitive sprocketMesh()
{
    auto outline = Vector<Vec2> {};
    constexpr auto teeth = 18;

    for (int i = 0; i < teeth * 4; ++i)
    {
        auto angle = 2.f * pi * static_cast<float>(i) / (teeth * 4.f);
        auto radius = sprocketRadius - ((i % 4) < 2 ? 0.0005f : 0.0045f);
        outline.add({radius * std::cos(angle), radius * std::sin(angle)});
    }

    return transformed(extrude(outline, 0.004f, {.edge = 0.0004f, .edgeSegments = 1}),
                       at({}, turnY(90.f)));
}

struct PedalSettings
{
    std::string name;
    TRS place;
    bool isLeft = false;
};

// One pedal: its frame's origin is on the floor under the axle, the footboard
// towards -Z.
KickPedalParts addPedal(StageBuilder& builder,
                        const Finishes& finishes,
                        const PedalSettings& settings,
                        NodeHandle kit)
{
    auto parts = KickPedalParts {};
    const auto& name = settings.name;
    auto root = builder.group(name, settings.place, kit);
    auto fixed = Batch {};
    auto hingeZ = sprocketRadius - boardRun();

    // Base plate, heel and the two posts that carry the axle.
    fixed.put(finishes.aluminium,
              roundedBox({0.088f, 0.006f, 0.080f}, 0.002f, 2),
              at({0.f, 0.007f, hingeZ - 0.034f}));
    fixed.put(finishes.aluminium,
              roundedBox({0.080f, 0.012f, 0.066f}, 0.003f, 2),
              at({0.f, 0.015f, hingeZ - 0.040f}));
    rod(fixed, finishes.chrome, {-0.040f, hingeHeight - 0.003f, hingeZ},
        {0.040f, hingeHeight - 0.003f, hingeZ}, 0.0042f, 16);

    for (auto x: {-0.030f, 0.030f})
        rod(fixed, finishes.chrome, {x, 0.009f, hingeZ - 0.01f}, {x, 0.009f, 0.02f},
            0.0036f, 14);

    fixed.put(finishes.black,
              roundedBox({0.136f, 0.007f, 0.075f}, 0.002f, 2),
              at({0.f, 0.0065f, 0.008f}));

    for (auto x: {-0.056f, 0.056f})
    {
        auto post = extrude(roundedOutline({{-0.017f, 0.f},
                                            {0.020f, 0.f},
                                            {0.012f, 0.070f},
                                            {0.013f, 0.146f},
                                            {0.008f, 0.158f},
                                            {-0.008f, 0.158f},
                                            {-0.013f, 0.146f},
                                            {-0.011f, 0.070f}},
                                           0.004f,
                                           3),
                            0.011f,
                            {.edge = 0.0015f, .edgeSegments = 2});
        fixed.put(settings.isLeft ? finishes.black : finishes.aluminium,
                  post,
                  at({x, 0.008f, 0.f}, turnY(-90.f)));
        auto cap = lathe({{0.f, 0.f},
                          {0.0125f, 0.f},
                          {0.0125f, 0.005f},
                          {0.006f, 0.0065f},
                          {0.f, 0.0065f}},
                         {.segments = 28, .edge = 0.0008f, .edgeSegments = 2});
        fixed.put(finishes.chrome,
                  cap,
                  at({x + (x < 0.f ? -0.0055f : 0.0055f), axleHeight, 0.f},
                     turnZ(x < 0.f ? 90.f : -90.f)));
    }

    // The spring's lower hook with its tuning nut.
    auto springX = settings.isLeft ? 0.074f : -0.074f;
    auto springZ = springLever * -1.f;
    auto springTop = axleHeight;
    fixed.put(finishes.aluminium,
              roundedBox({0.030f, 0.010f, 0.020f}, 0.002f, 2),
              at({springX * 0.90f, springTop - springLength - 0.020f, springZ + 0.004f}));
    rod(fixed,
        finishes.nickel,
        {springX, springTop - springLength - 0.034f, springZ},
        {springX, springTop - springLength + 0.004f, springZ},
        0.0026f,
        12);
    wingBolt(fixed,
             finishes,
             at({springX, springTop - springLength - 0.026f, springZ}, turnX(180.f)),
             0.004f);

    // The clamp on the hoop, under the right pedal only.
    if (!settings.isLeft)
    {
        fixed.put(finishes.black,
                  roundedBox({0.046f, 0.012f, 0.050f}, 0.003f, 2),
                  at({0.f, 0.016f, 0.036f}));
        wingBolt(fixed, finishes, at({0.035f, 0.012f, 0.02f}), 0.018f);
    }

    fixed.build(builder, name + " frame", root);

    // The footboard, along +Z from its hinge.
    parts.footboard =
        builder.group(name + " footboard",
                      at({0.f, hingeHeight, hingeZ}, turnX(-boardAngle)),
                      root);
    auto board = Batch {};
    auto outline = roundedOutline({{-0.037f, 0.006f},
                                   {0.037f, 0.006f},
                                   {0.040f, 0.120f},
                                   {0.036f, 0.225f},
                                   {0.020f, 0.262f},
                                   {-0.020f, 0.262f},
                                   {-0.036f, 0.225f},
                                   {-0.040f, 0.120f}},
                                  0.010f,
                                  4);
    board.put(finishes.aluminium,
              extrude(outline, 0.005f, {.edge = 0.0012f, .edgeSegments = 2}),
              at({0.f, 0.f, 0.f}, turnX(90.f)));

    // Grip: raised round studs, and long ribs at the heel.
    auto stud = frustum(0.0034f, 0.0022f, 0.0022f, {.segments = 12});

    for (int row = 0; row < 8; ++row)
        for (int column = 0; column < 5; ++column)
        {
            auto x = (static_cast<float>(column) - 2.f) * 0.0135f
                     + ((row % 2) != 0 ? 0.0034f : -0.0034f);
            board.put(finishes.aluminium,
                      stud,
                      at({x, 0.0022f, 0.095f + 0.0165f * static_cast<float>(row)}));
        }

    for (int rib = 0; rib < 4; ++rib)
        board.put(finishes.black,
                  roundedBox({0.056f, 0.0024f, 0.0048f}, 0.001f, 1),
                  at({0.f, 0.003f, 0.026f + 0.013f * static_cast<float>(rib)}));

    board.put(finishes.chrome,
              roundedBox({0.026f, 0.010f, 0.016f}, 0.002f, 2),
              at({0.f, 0.005f, boardLength - 0.004f}));
    board.build(builder, name + " board", parts.footboard);

    // The axle, with the sprocket, its half turn of chain and the spring lever.
    parts.axle = builder.group(
        name + " axle", at({0.f, axleHeight, 0.f}, turnX(beaterRest)), root);
    auto axle = Batch {};
    auto unturn = at({}, turnX(-beaterRest));
    auto axleEnd = settings.isLeft ? 0.066f : 0.004f;
    rod(axle, finishes.chrome, {-0.080f, 0.f, 0.f}, {axleEnd, 0.f, 0.f}, 0.0058f, 20);

    if (settings.isLeft)
        rod(axle, finishes.chrome, {0.f, 0.f, 0.f}, {0.082f, 0.f, 0.f}, 0.0058f, 20);

    static const auto sprocket = sprocketMesh();
    auto sprocketX = settings.isLeft ? 0.f : -0.036f;

    for (auto x: {-0.0041f, 0.0041f})
        axle.put(finishes.nickel, sprocket, at({sprocketX + x, 0.f, 0.f}));

    auto wrapped = std::vector<TRS> {};

    for (int i = 0; i < 12; ++i)
    {
        // From where the free chain leaves it, up and over towards the heel.
        auto degrees = 15.f * static_cast<float>(i);
        auto angle = toRadians(degrees);
        wrapped.push_back(
            at({sprocketX,
                (sprocketRadius + 0.001f) * std::sin(angle),
                (sprocketRadius + 0.001f) * std::cos(angle)},
               turnX(-degrees)));
    }

    axle.put(finishes.nickel, chainMesh(wrapped), unturn);
    auto leverX = springX;
    axle.put(finishes.aluminium,
             roundedBox({0.007f, 0.013f, springLever + 0.014f}, 0.002f, 2),
             within(unturn, at({leverX, 0.f, -springLever * 0.5f})));

    if (!settings.isLeft)
    {
        beater(axle, finishes, -0.016f, 0.150f);
        parts.beater = parts.axle;
    }

    axle.build(builder, name + " axle part", parts.axle);

    // The free chain, drawn out as the board goes down.
    parts.chain = builder.group(
        name + " chain", at({sprocketX, axleHeight, sprocketRadius + 0.001f}), root);
    auto hanging = std::vector<TRS> {};
    auto links = static_cast<int>(std::ceil(chainLength() / 0.0092f));

    for (int i = 0; i < links; ++i)
        hanging.push_back(at(
            {0.f,
             -chainLength() * (static_cast<float>(i) + 0.5f) / static_cast<float>(links),
             0.f}));

    builder.add(
        name + " chain links", chainMesh(hanging), finishes.nickel, {}, parts.chain);

    parts.spring = builder.group(name + " spring",
                                 at({springX, springTop - springLength, springZ}),
                                 root);
    builder.add(name + " coil",
                springMesh(0.0068f, springLength, 13),
                finishes.nickel,
                {},
                parts.spring);
    return parts;
}

// One half of a universal joint, along +Y: a fork and its set screw.
void universalJoint(Batch& batch, const Finishes& finishes, const TRS& place)
{
    batch.put(finishes.red,
              lathe({{0.f, -0.030f},
                     {0.0095f, -0.030f},
                     {0.0095f, -0.008f},
                     {0.f, -0.008f}},
                    {.segments = 32, .edge = 0.001f, .edgeSegments = 2}),
              place);

    for (auto x: {-0.0070f, 0.0070f})
        batch.put(finishes.red,
                  roundedBox({0.0036f, 0.020f, 0.0125f}, 0.0015f, 2),
                  within(place, at({x, 0.f, 0.f})));

    batch.put(finishes.nickel,
              roundedBox({0.0100f, 0.0100f, 0.0100f}, 0.0015f, 2),
              place);
    rod(batch,
        finishes.nickel,
        pointOf(place, {-0.0105f, 0.f, 0.f}),
        pointOf(place, {0.0105f, 0.f, 0.f}),
        0.0024f,
        12);
    rod(batch,
        finishes.nickel,
        pointOf(place, {0.f, -0.019f, 0.009f}),
        pointOf(place, {0.f, -0.019f, 0.0125f}),
        0.0026f,
        10);
}

void addDoublePedal(StageBuilder& builder,
                    const Finishes& finishes,
                    DrumKitParts& parts,
                    const Vec3& right,
                    const Vec3& left)
{
    parts.rightPedal = addPedal(
        builder, finishes, {.name = "RightPedal", .place = at(right)}, parts.root);
    parts.leftPedal = addPedal(
        builder,
        finishes,
        {.name = "LeftPedal", .place = at(left), .isLeft = true},
        parts.root);

    // The left foot's beater, beside the right one on the same frame.
    auto lift = Vec3 {0.f, axleHeight, 0.f};
    parts.leftPedal.beater = builder.group(
        "LeftPedal beater", at(right + lift, turnX(beaterRest)), parts.root);
    auto second = Batch {};
    beater(second, finishes, 0.034f, 0.150f);
    rod(second, finishes.chrome, {0.008f, 0.f, 0.f}, {0.078f, 0.f, 0.f}, 0.0058f, 20);
    second.build(builder, "LeftPedal beater part", parts.leftPedal.beater);

    auto from = right + lift + Vec3 {0.082f, 0.f, 0.f};
    auto to = left + lift - Vec3 {0.082f, 0.f, 0.f};
    auto reach = length(to - from);
    parts.leftPedal.shaft =
        builder.group("DriveShaft", at(from, alongY(to - from)), parts.root);
    auto shaft = Batch {};
    universalJoint(shaft, finishes, at({0.f, 0.014f, 0.f}, turnX(180.f)));
    universalJoint(shaft, finishes, at({0.f, reach - 0.014f, 0.f}));
    rod(shaft, finishes.black, {0.f, 0.040f, 0.f}, {0.f, reach * 0.60f, 0.f}, 0.0088f, 28);
    rod(shaft, finishes.black, {0.f, reach * 0.55f, 0.f},
        {0.f, reach - 0.040f, 0.f}, 0.0066f, 6);
    shaft.put(finishes.black,
              lathe({{0.f, -0.012f},
                     {0.0125f, -0.012f},
                     {0.0125f, 0.012f},
                     {0.f, 0.012f}},
                    {.segments = 28, .edge = 0.0015f, .edgeSegments = 2}),
              at({0.f, reach * 0.60f, 0.f}));
    rod(shaft, finishes.nickel, {0.f, reach * 0.60f, 0.010f},
        {0.f, reach * 0.60f, 0.017f}, 0.003f, 10);
    shaft.build(builder, "DriveShaft part", parts.leftPedal.shaft);
}

// ------------------------------------------------------------------- hi-hat

constexpr auto hatTravel = 0.034f;
constexpr auto hatBoardLength = 0.235f;
constexpr auto hatBoardAngle = 6.f;

Canvas hatBoardPrint()
{
    auto white = hex(0xe8e8e4);
    auto canvas = clearCanvas(256, 640, white);
    canvas.drawText("AVENGER",
                    {128, 360},
                    104,
                    white,
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true,
                     .rotation = -90.f});
    canvas.fillEllipse({38, 22, 180, 104}, white);
    canvas.drawText("A3D",
                    {128, 74},
                    60,
                    hex(0x111111),
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true});
    return canvas;
}

// `centre` is where the two edges meet, over the stand.
HiHatParts addHiHat(StageBuilder& builder,
                    const Finishes& finishes,
                    const Vec3& centre,
                    float radius,
                    NodeHandle kit)
{
    auto parts = HiHatParts {};
    parts.radius = radius;
    auto shape = CymbalShape {.radius = radius};
    auto base = Vec3 {centre.x, 0.f, centre.z};
    auto root = builder.group("HiHat", at(base), kit);
    auto drop = shape.drop();
    auto topY = centre.y + drop + cymbalThickness;
    auto bottomY = centre.y - drop - cymbalThickness;

    auto stand = Batch {};
    auto up = [](float height) { return Vec3 {0.f, height, 0.f}; };
    tripod(stand, finishes, finishes.chrome, {},
           {.spread = 0.29f,
            .height = 0.36f,
            .braceHeight = 0.17f,
            .yaw = 0.f,
            .legs = {110.f, 10.f},
            .tube = 0.0150f});
    rod(stand, finishes.chrome, up(0.12f), up(0.56f), 0.0135f, 32);
    rod(stand, finishes.chrome, up(0.56f), up(bottomY - 0.045f), 0.0100f, 28);
    collar(stand, finishes, finishes.chrome, at(up(0.56f)), 0.0135f, 60.f);

    // The seat of the bottom cymbal, with its tilt screw.
    stand.put(finishes.chrome,
              lathe({{0.f, -0.050f},
                     {0.0125f, -0.050f},
                     {0.0125f, -0.030f},
                     {0.024f, -0.022f},
                     {0.024f, -0.017f},
                     {0.f, -0.017f}},
                    {.segments = 36, .edge = 0.001f, .edgeSegments = 2}),
              at(up(bottomY)));
    stand.put(finishes.blackFelt, feltMesh(0.020f, 0.015f), at(up(bottomY - 0.0170f)));
    wingBolt(stand, finishes, at({0.012f, bottomY - 0.040f, 0.f}, turnZ(-90.f)), 0.012f);

    // The heel plate, two rails to the stand and the frame around the pull rod.
    auto toeZ = -0.026f;
    auto hingeZ = toeZ - hatBoardLength * std::cos(toRadians(hatBoardAngle));
    stand.put(finishes.black,
              roundedBox({0.086f, 0.010f, 0.062f}, 0.003f, 2),
              at({0.f, 0.009f, hingeZ - 0.024f}));
    rod(stand, finishes.chrome, {-0.040f, 0.018f, hingeZ}, {0.040f, 0.018f, hingeZ},
        0.004f, 14);

    for (auto x: {-0.034f, 0.034f})
    {
        rod(stand, finishes.chrome, {x, 0.008f, hingeZ - 0.02f}, {x, 0.008f, 0.012f},
            0.0036f, 14);
        bar(stand, finishes.chrome, {x, 0.004f, 0.f}, {x * 0.45f, 0.135f, 0.f},
            0.016f, 0.0035f, {1.f, 0.f, 0.f});
    }

    stand.put(finishes.chrome,
              lathe({{0.f, 0.118f},
                     {0.019f, 0.118f},
                     {0.019f, 0.150f},
                     {0.f, 0.150f}},
                    {.segments = 32, .edge = 0.002f}),
              {});
    stand.build(builder, "HiHat stand", root);

    parts.footboard = builder.group(
        "HiHat footboard", at({0.f, 0.019f, hingeZ}, turnX(-hatBoardAngle)), root);
    auto board = Batch {};
    board.put(finishes.black,
              extrude(roundedOutline({{-0.036f, 0.005f},
                                      {0.036f, 0.005f},
                                      {0.040f, 0.120f},
                                      {0.034f, 0.200f},
                                      {0.014f, 0.236f},
                                      {-0.014f, 0.236f},
                                      {-0.034f, 0.200f},
                                      {-0.040f, 0.120f}},
                                     0.010f,
                                     4),
                      0.005f,
                      {.edge = 0.0012f, .edgeSegments = 2}),
              at({}, turnX(90.f)));
    board.build(builder, "HiHat board", parts.footboard);
    print(builder,
          "HiHat board print",
          hatBoardPrint(),
          0.064f,
          at({0.f, 0.0031f, 0.108f}, turnY(180.f)),
          parts.footboard);

    // Everything on the pull rod.
    parts.lift = builder.group("HiHat lift", {}, root);
    auto pull = Batch {};
    auto toe = 0.019f + hatBoardLength * std::sin(toRadians(hatBoardAngle));
    rod(pull, finishes.chrome, up(toe + 0.02f), up(topY + 0.30f), 0.0031f, 16);
    bar(pull, finishes.nickel, {0.f, toe + 0.004f, toeZ}, {0.f, toe + 0.055f, 0.f},
        0.016f, 0.0016f, {0.f, 0.f, 1.f});
    pull.put(finishes.nickel,
             capsule(0.0031f, 0.0001f, -1.f, 16),
             at(up(topY + 0.30f)));

    // The clutch: felts either side, nuts, and a sleeve with its wing screw.
    pull.put(finishes.blackFelt, feltMesh(0.0165f, 0.011f), at(up(topY + 0.0005f)));
    pull.put(finishes.blackFelt, feltMesh(0.0155f, 0.009f), at(up(topY - 0.0110f)));
    pull.put(finishes.chrome,
             lathe({{0.f, 0.0115f},
                    {0.0125f, 0.0115f},
                    {0.0125f, 0.0165f},
                    {0.0085f, 0.0175f},
                    {0.0085f, 0.0210f},
                    {0.0125f, 0.0220f},
                    {0.0125f, 0.0275f},
                    {0.0072f, 0.0285f},
                    {0.0072f, 0.0420f},
                    {0.0105f, 0.0435f},
                    {0.0105f, 0.0650f},
                    {0.0070f, 0.0670f},
                    {0.f, 0.0670f}},
                   {.segments = 36, .edge = 0.0008f, .edgeSegments = 2}),
             at(up(topY)));
    pull.put(finishes.nickel,
             frustum(0.011f, 0.009f, 0.007f, {.edge = 0.001f, .segments = 6}),
             at(up(topY - 0.0180f)));
    wingBolt(pull,
             finishes,
             at({0.0095f, topY + 0.054f, 0.f}, turnZ(-90.f)),
             0.012f);
    pull.build(builder, "HiHat pull", parts.lift);

    auto topPlace = at(up(topY));
    auto inKit = at(base + up(topY));
    auto top = addCymbal(builder,
                         finishes,
                         "HiHat top",
                         shape,
                         cymbalMesh(shape),
                         {{blockLetters("AVX", ""), 0.052f, 60.f, 0.66f}},
                         topPlace,
                         parts.lift);
    parts.top = top.cymbal;

    parts.bottom = builder.group("HiHat bottom", at(up(bottomY), turnX(180.f)), root);
    builder.add("HiHat bottom bronze",
                cymbalMesh(shape),
                finishes.bronze,
                {},
                parts.bottom);

    // The anchors again, now that the cymbal is known not to stand at `base`.
    auto back = normalize(Vec3 {-base.x, 0.f, -base.z});
    parts.edge = strikeAnchor(builder,
                              "HiHat strike",
                              parts.top,
                              inKit,
                              back * radius + up(-drop - cymbalThickness),
                              back);
    parts.bow = strikeAnchor(builder,
                             "HiHat bow strike",
                             parts.top,
                             inKit,
                             back * (radius * 0.62f)
                                 + up(shape.heightAt(radius * 0.62f)),
                             back * 0.15f + Vec3 {0.f, 1.f, 0.f});
    return parts;
}

// -------------------------------------------------------------- snare's own

void addSnareDetails(StageBuilder& builder,
                     const Finishes& finishes,
                     DrumKitParts& parts,
                     float radius,
                     float depth)
{
    auto root = parts[Drum::Snare].root;
    auto batch = Batch {};

    // The throw-off sits at the front, to the drummer's left; the butt opposite.
    constexpr auto strainer = 57.f;
    auto out = at({}, turnY(strainer));
    auto opposite = at({}, turnY(strainer + 180.f));

    batch.put(finishes.chrome,
              roundedBox({0.030f, 0.066f, 0.014f}, 0.003f, 2),
              within(out, at({0.f, -depth * 0.55f, radius + 0.006f})));
    batch.put(finishes.chrome,
              roundedBox({0.026f, 0.030f, 0.014f}, 0.003f, 2),
              within(out, at({0.f, -depth * 0.74f, radius + 0.015f})));
    rod(batch,
        finishes.nickel,
        pointOf(out, {0.f, -depth * 0.62f, radius + 0.018f}),
        pointOf(out, {0.f, -depth * 0.94f, radius + 0.018f}),
        0.0028f,
        12);
    batch.put(finishes.chrome,
              frustum(0.0075f, 0.0075f, 0.013f, {.edge = 0.001f, .segments = 14}),
              within(out, at({0.f, -depth * 0.60f, radius + 0.018f})));
    batch.put(finishes.chrome,
              roundedBox({0.032f, 0.036f, 0.013f}, 0.003f, 2),
              within(opposite, at({0.f, -depth * 0.70f, radius + 0.006f})));

    for (const auto& side: {out, opposite})
    {
        for (auto x: {-0.009f, 0.009f})
            rod(batch,
                finishes.nickel,
                pointOf(side, {x, -depth * 0.72f, radius + 0.010f}),
                pointOf(side, {x, -depth * 0.72f, radius + 0.0145f}),
                0.0034f,
                10);

        // The strap round the hoop and the plate the wires are soldered to.
        batch.put(finishes.plastic,
                  sweepSection({pointOf(side, {0.f, -depth * 0.80f, radius + 0.014f}),
                                pointOf(side, {0.f, -depth - 0.008f, radius + 0.003f}),
                                pointOf(side, {0.f, -depth - 0.0045f, radius - 0.020f}),
                                pointOf(side, {0.f, -depth - 0.0035f, radius - 0.045f})},
                               rectangleOutline({0.022f, 0.0008f}),
                               {.samplesPerSpan = 8,
                                .up = side.rotation * Vec3 {0.f, 0.3f, 1.f}}));
        batch.put(finishes.nickel,
                  roundedBox({0.050f, 0.0016f, 0.013f}, 0.0006f, 1),
                  within(side, at({0.f, -depth - 0.0026f, radius - 0.044f})));
    }

    // Twenty coiled wires; the coils are the material's.
    auto along = out.rotation * Vec3 {0.f, 0.f, 1.f};
    auto across = out.rotation * Vec3 {1.f, 0.f, 0.f};

    for (int wire = 0; wire < 20; ++wire)
    {
        auto offset = across * ((static_cast<float>(wire) - 9.5f) * 0.0023f)
                      + Vec3 {0.f, -depth - 0.0014f, 0.f};
        rod(batch,
            finishes.nickel,
            offset - along * (radius - 0.045f),
            offset + along * (radius - 0.045f),
            0.0009f,
            6);
    }

    batch.build(builder, "Snare strainer", root);

    parts.strainerLever =
        builder.group("Snare lever",
                      within(out, at({0.f, -depth * 0.68f, radius + 0.022f})),
                      root);
    auto lever = Batch {};
    lever.put(finishes.chrome,
              roundedBox({0.013f, 0.058f, 0.005f}, 0.002f, 2),
              at({0.f, 0.027f, 0.005f}, turnX(6.f)));
    lever.put(finishes.rubber,
              roundedBox({0.016f, 0.020f, 0.008f}, 0.003f, 2),
              at({0.f, 0.052f, 0.008f}, turnX(6.f)));
    rod(lever, finishes.nickel, {-0.014f, 0.f, 0.f}, {0.014f, 0.f, 0.f}, 0.003f, 12);
    lever.build(builder, "Snare lever part", parts.strainerLever);

    // The tag stuck over the far rim, towards the first rack tom.
    auto inset = radius - 0.012f;
    print(builder,
          "Snare tag",
          yellowTag(),
          0.056f,
          within(at({}, turnY(-13.f)), at({0.f, 0.0008f, inset}, turnY(24.f))),
          root,
          [&](float x, float z)
          {
              // Up over the hoop from the head.
              auto turned = turnY(24.f) * Vec3 {x, 0.f, z};
              auto distance = std::sqrt(turned.x * turned.x
                                        + (turned.z + inset) * (turned.z + inset));
              auto rise = std::clamp((distance - radius + 0.008f) / 0.010f, 0.f, 1.f);
              return 0.0150f * rise * rise * (3.f - 2.f * rise);
          });
}

Canvas numberScale()
{
    auto canvas = Canvas {512, 384};
    canvas.clear(hex(0xc9cbcc));

    for (int tick = 0; tick < 25; ++tick)
    {
        auto y = 12.f + 15.f * static_cast<float>(tick);
        auto isLong = tick % 5 == 0;

        for (auto x: {40.f, 300.f})
            canvas.drawLine({x, y}, {x + (isLong ? 74.f : 42.f), y}, 5, ink);
    }

    auto number = 6;

    for (auto y: {12.f + 75.f, 12.f + 150.f, 12.f + 225.f, 12.f + 300.f})
    {
        --number;

        for (auto x: {170.f, 430.f})
            canvas.drawText(std::to_string(number),
                            {x, y},
                            78,
                            ink,
                            {.align = TextAlign::Centre,
                             .anchor = TextAnchor::Middle,
                             .bold = true});
    }

    return canvas;
}

// A black column with a basket on a toothed tilter; beside it the chrome arm
// with the numbered scale.
void addSnareStand(StageBuilder& builder,
                   const Finishes& finishes,
                   const TRS& snare,
                   float radius,
                   float depth,
                   NodeHandle kit)
{
    auto batch = Batch {};
    auto under = pointOf(snare, {0.f, -depth, 0.f});
    auto base = Vec3 {under.x, 0.f, under.z};
    auto up = [&](float height) { return base + Vec3 {0.f, height, 0.f}; };

    tripod(batch,
           finishes,
           finishes.black,
           base,
           {.spread = 0.225f,
            .height = 0.21f,
            .braceHeight = 0.07f,
            .yaw = 10.f,
            .tube = 0.0170f});
    auto hub = under.y - 0.075f;
    rod(batch, finishes.black, up(0.05f), up(hub - 0.03f), 0.0158f, 36);

    // The ribbed grip of the height nut.
    batch.put(finishes.plastic,
              frustum(0.0205f, 0.0205f, 0.036f, {.edge = 0.002f, .segments = 40}),
              at(up(hub - 0.085f)));

    for (int rib = 0; rib < 22; ++rib)
    {
        auto degrees = static_cast<float>(rib) * 360.f / 22.f;
        batch.put(finishes.plastic,
                  chamferedBox({0.0030f, 0.028f, 0.0030f}, 0.0007f),
                  at(up(hub - 0.067f) + around(degrees, 0.0207f), turnY(degrees)));
    }

    joint(batch, finishes, finishes.chrome, at(up(hub), turnZ(90.f)), 0.021f);
    rod(batch, finishes.chrome, up(hub), under - Vec3 {0.f, 0.018f, 0.f}, 0.009f, 24);

    // Three bent arms that grip the bottom hoop.
    for (auto degrees: {-20.f, 100.f, 220.f})
    {
        auto arm = Vector<Vec3> {};

        for (const auto& point: {Vec3 {0.f, -0.052f, 0.f},
                                 Vec3 {0.f, -0.046f, 0.045f},
                                 Vec3 {0.f, -0.034f, 0.110f},
                                 Vec3 {0.f, -0.024f, radius + 0.004f},
                                 Vec3 {0.f, -0.008f, radius + 0.024f},
                                 Vec3 {0.f, 0.014f, radius + 0.024f}})
            arm.add(under + snare.rotation * (turnY(degrees) * point));

        batch.put(finishes.chrome,
                  withTurnedUvs(sweep(roundedPath(arm, 0.012f, 5), 0.0045f,
                                      {.smooth = false, .around = 14})));
        auto tip = at(under + snare.rotation * (turnY(degrees)
                                                * Vec3 {0.f, 0.004f, radius + 0.020f}),
                      snare.rotation * turnY(degrees));
        batch.put(finishes.rubber,
                  roundedBox({0.022f, 0.034f, 0.017f}, 0.004f, 3), tip);
    }

    // The chrome arm on the drummer's left of the column.
    auto post = base + Vec3 {0.060f, 0.f, -0.004f};
    auto on = [&](float height) { return post + Vec3 {0.f, height, 0.f}; };
    rod(batch, finishes.chrome, on(0.13f), on(0.36f), 0.0105f, 32);
    rod(batch, finishes.chrome, on(0.36f), on(0.40f), 0.0085f, 28);
    collar(batch, finishes, finishes.chrome, at(on(0.33f)), 0.0105f, 20.f);
    joint(batch, finishes, finishes.chrome, at(on(0.405f) + Vec3 {0.010f, 0.f, 0.f},
                                               turnZ(-90.f)),
          0.025f);

    for (auto height: {0.15f, 0.392f})
        batch.put(finishes.chrome,
                  roundedBox({0.062f, 0.016f, 0.020f}, 0.003f, 2),
                  at(base + Vec3 {0.030f, height, -0.002f}));

    batch.build(builder, "SnareStand", kit);

    auto sleeve = frustum(0.0112f, 0.0112f, 0.075f, {.open = true, .segments = 40});

    for (auto& vertex: sleeve.vertices)
    {
        auto turn = std::atan2(vertex.normal.x, vertex.normal.z) / (2.f * pi);

        // The seam's two edges are the same place: tell them apart by u.
        if (turn > 0.49f && vertex.uv0.x < 0.01f)
            turn -= 1.f;

        if (turn < -0.49f && vertex.uv0.x > 0.01f)
            turn += 1.f;

        vertex.uv0 = {turn + 0.5f, 1.f - vertex.position.y / 0.075f};
    }

    builder.add("SnareStand scale",
                withTangents(std::move(sleeve)),
                printMaterial(builder, "SnareStand scale", numberScale(), 0.3f),
                at(on(0.225f)),
                kit);
}

// ------------------------------------------------------- mounts, legs, stool

void addTomMounts(Batch& batch,
                  const Finishes& finishes,
                  const std::vector<TRS>& toms,
                  const std::vector<float>& radii,
                  const Vec3& foot,
                  float height)
{
    auto up = [&](float y) { return Vec3 {foot.x, y, foot.z}; };
    batch.put(finishes.chrome,
              roundedBox({0.060f, 0.010f, 0.050f}, 0.003f, 2),
              at(up(foot.y + 0.002f)));
    rod(batch, finishes.chrome, up(foot.y), up(height), 0.0125f, 32);
    collar(batch, finishes, finishes.chrome, at(up(foot.y + 0.035f)), 0.0125f, 0.f);

    for (std::size_t i = 0; i < toms.size(); ++i)
    {
        const auto& tom = toms[i];
        auto start = up(height - 0.022f - 0.040f * static_cast<float>(i));
        batch.put(finishes.chrome,
                  frustum(0.020f, 0.020f, 0.032f, {.edge = 0.003f, .segments = 32}),
                  at(start - Vec3 {0.f, 0.016f, 0.f}));

        // Onto the shell, halfway down, from the post's side.
        auto towards = localOf(tom, start);
        towards.y = 0.f;
        towards = normalize(towards);
        auto plate = pointOf(tom, towards * (radii[i] + 0.004f)
                                      + Vec3 {0.f, -0.095f, 0.f});
        auto outside = pointOf(tom, towards * (radii[i] + 0.030f)
                                        + Vec3 {0.f, -0.095f, 0.f});
        auto outwards = normalize(outside - plate);
        batch.put(finishes.chrome,
                  roundedBox({0.044f, 0.010f, 0.070f}, 0.003f, 2),
                  at(plate, facing(outwards, cross(outwards, Vec3 {0.f, 1.f, 0.f}))));
        joint(batch,
              finishes,
              finishes.chrome,
              at(outside, alongY(cross(outwards, Vec3 {0.f, 1.f, 0.f}))),
              0.017f);
        rod(batch, finishes.chrome, outside, start, 0.0065f, 20);
        wingBolt(batch,
                 finishes,
                 at(start + Vec3 {0.f, 0.f, 0.018f}, turnX(90.f)),
                 0.014f);
    }
}

void addFloorTomLegs(Batch& batch,
                     const Finishes& finishes,
                     const TRS& drum,
                     float radius,
                     float depth)
{
    static const auto foot = footMesh();

    for (auto degrees: {45.f, 165.f, 285.f})
    {
        auto side = within(drum, at({}, turnY(degrees)));
        auto top = pointOf(side, {0.f, -depth * 0.36f, radius + 0.020f});
        auto low = pointOf(side, {0.f, -depth * 0.80f, radius + 0.020f});
        auto out = normalize(Vec3 {low.x - drum.translation.x, 0.f,
                                   low.z - drum.translation.z});
        auto ankle = low - Vec3 {0.f, 0.06f, 0.f} + out * 0.004f;
        auto toe = Vec3 {ankle.x, 0.020f, ankle.z} + out * 0.045f;
        batch.put(finishes.chrome,
                  withTurnedUvs(sweep(roundedPath({top, low, ankle, toe}, 0.03f, 6),
                                      0.0050f,
                                      {.smooth = false, .around = 16})));
        batch.put(finishes.rubber, foot, at({toe.x, 0.f, toe.z}));

        batch.put(finishes.chrome,
                  roundedBox({0.030f, 0.046f, 0.014f}, 0.004f, 3),
                  within(side, at({0.f, -depth * 0.60f, radius + 0.004f})));
        batch.put(finishes.chrome,
                  frustum(0.0125f, 0.0125f, 0.034f, {.edge = 0.003f, .segments = 28}),
                  within(side, at({0.f, -depth * 0.60f - 0.017f, radius + 0.020f})));
        wingBolt(batch,
                 finishes,
                 within(side,
                        at({0.f, -depth * 0.60f, radius + 0.030f}, turnX(90.f))),
                 0.012f);
    }
}

void addBassSpurs(Batch& batch,
                  const Finishes& finishes,
                  const Vec3& centre,
                  float radius,
                  float frontZ)
{
    static const auto foot = footMesh();

    for (auto side: {-1.f, 1.f})
    {
        auto angle = toRadians(118.f);
        auto shell = centre
                     + Vec3 {side * std::sin(angle) * radius,
                             std::cos(angle) * radius,
                             0.f};
        shell.z = frontZ - 0.12f;
        auto toe = Vec3 {centre.x + side * (radius + 0.10f), 0.f, frontZ + 0.03f};
        auto out = Vec3 {side * std::sin(angle), std::cos(angle), 0.f};
        joint(batch, finishes, finishes.chrome, at(shell + out * 0.012f, alongY(out)),
              0.021f);
        rod(batch, finishes.chrome, shell + out * 0.022f,
            toe + Vec3 {0.f, 0.016f, 0.f}, 0.0058f, 18);
        batch.put(finishes.rubber, foot, at(toe));
    }
}

void addStool(Batch& batch, const Finishes& finishes, float height)
{
    batch.put(finishes.leather,
              lathe({{0.f, -0.078f},
                     {0.150f, -0.078f},
                     {0.166f, -0.066f},
                     {0.171f, -0.040f},
                     {0.165f, -0.014f},
                     {0.140f, -0.002f},
                     {0.070f, 0.f},
                     {0.f, -0.004f}},
                    {.segments = 80, .edge = 0.006f, .creaseDegrees = 50.f}),
              at({0.f, height, 0.f}));
    batch.put(finishes.rubber,
              torus(0.170f, 0.0032f, {.segments = 80, .around = 10}),
              at({0.f, height - 0.058f, 0.f}));
    batch.put(finishes.black,
              frustum(0.045f, 0.060f, 0.014f, {.edge = 0.002f, .segments = 40}),
              at({0.f, height - 0.092f, 0.f}));
    rod(batch, finishes.chrome, {0.f, 0.22f, 0.f}, {0.f, height - 0.09f, 0.f}, 0.0125f,
        28);
    tripod(batch,
           finishes,
           finishes.black,
           {},
           {.spread = 0.25f,
            .height = 0.27f,
            .braceHeight = 0.12f,
            .yaw = 180.f,
            .tube = 0.0165f});
    collar(batch, finishes, finishes.black, at({0.f, 0.30f, 0.f}), 0.0165f, 200.f);
}

// ------------------------------------------------------------------- sticks

constexpr auto stickLength = 0.408f;
constexpr auto gripFromButt = 0.13f;

// From the butt at the origin to the tip along +Y.
Primitive stickMesh()
{
    constexpr auto r = 0.0073f;
    constexpr auto end = stickLength;
    return lathe({{0.f, 0.f},
                  {r * 0.72f, 0.0004f},
                  {r * 0.96f, 0.003f},
                  {r, 0.007f},
                  {r, 0.16f},
                  {r, end - 0.092f},
                  {r * 0.90f, end - 0.070f},
                  {r * 0.70f, end - 0.042f},
                  {r * 0.47f, end - 0.018f},
                  {r * 0.42f, end - 0.0125f},
                  {r * 0.58f, end - 0.0095f},
                  {r * 0.66f, end - 0.0062f},
                  {r * 0.56f, end - 0.0028f},
                  {r * 0.30f, end - 0.0006f},
                  {0.f, end}},
                 {.segments = 28, .creaseDegrees = 80.f});
}

// A black roll-up bag hung open on the far stand, with sticks and brushes.
void addStickBag(Batch& batch, const Finishes& finishes, const TRS& place)
{
    batch.put(finishes.cloth,
              cushion({0.26f, 0.030f, 0.46f},
                      {.edge = 0.012f, .puff = 0.006f, .detail = 6}),
              within(place, at({0.f, 0.f, 0.f}, turnX(90.f))));
    batch.put(finishes.cloth,
              cushion({0.24f, 0.024f, 0.24f},
                      {.edge = 0.010f, .puff = 0.006f, .detail = 6}),
              within(place, at({0.f, -0.100f, 0.022f}, turnX(90.f))));
    static const auto stick = stickMesh();
    auto number = 0;

    for (auto x: {-0.090f, -0.074f, -0.046f, -0.029f})
    {
        auto lean = static_cast<float>(number % 3) * 1.4f - 1.f;
        batch.put(finishes.wood,
                  stick,
                  within(place,
                         at({x, -0.195f + 0.006f * static_cast<float>(number % 2),
                             0.024f},
                            turnZ(lean))));
        ++number;
    }

    for (auto x: {0.036f, 0.066f})
    {
        auto brush = within(place, at({x, -0.17f, 0.024f}, turnZ(-4.f)));
        rod(batch, finishes.rubber, brush.translation,
            pointOf(brush, {0.f, 0.25f, 0.f}), 0.0062f, 16);

        for (int wire = 0; wire < 14; ++wire)
        {
            auto fan = (static_cast<float>(wire) - 6.5f) / 6.5f;
            rod(batch,
                finishes.nickel,
                pointOf(brush, {fan * 0.003f, 0.25f, 0.f}),
                pointOf(brush, {fan * 0.024f, 0.36f, 0.f}),
                0.0006f,
                5);
        }
    }

    for (auto x: {-0.10f, 0.10f})
        batch.put(finishes.cloth,
                  sweepSection({pointOf(place, {x, 0.215f, 0.f}),
                                pointOf(place, {x * 0.7f, 0.30f, -0.03f}),
                                pointOf(place, {0.f, 0.34f, -0.075f})},
                               rectangleOutline({0.016f, 0.002f}),
                               {.samplesPerSpan = 8}));
}

// -------------------------------------------------------------- microphones

// A stage microphone pointing from its tail to its tip.
void stickMicrophone(Batch& batch,
                     const Finishes& finishes,
                     const Vec3& tail,
                     const Vec3& tip,
                     float radius)
{
    auto reach = length(tip - tail);
    auto place = at(tail, alongY(tip - tail));
    auto r = radius;
    batch.put(finishes.plastic,
              lathe({{0.f, 0.f},
                     {r * 0.66f, 0.f},
                     {r * 0.72f, reach * 0.12f},
                     {r * 0.92f, reach * 0.55f},
                     {r * 0.94f, reach * 0.70f},
                     {r * 0.82f, reach * 0.715f},
                     {r * 0.82f, reach * 0.735f},
                     {r, reach * 0.75f},
                     {r, reach * 0.82f},
                     {0.f, reach * 0.82f}},
                    {.segments = 40, .edge = 0.0012f, .edgeSegments = 2}),
              place);
    batch.put(finishes.nickel,
              lathe({{0.f, reach * 0.735f},
                     {r * 0.88f, reach * 0.715f},
                     {r * 0.88f, reach * 0.738f},
                     {0.f, reach * 0.738f}},
                    {.segments = 40}),
              place);
    batch.put(finishes.grille,
              lathe({{0.f, reach * 0.82f},
                     {r * 0.95f, reach * 0.82f},
                     {r * 0.95f, reach * 0.93f},
                     {r * 0.72f, reach * 0.985f},
                     {0.f, reach}},
                    {.segments = 40, .edge = 0.0025f}),
              place);
    rod(batch,
        finishes.nickel,
        pointOf(place, {0.f, -0.032f, 0.f}),
        pointOf(place, {0.f, 0.001f, 0.f}),
        r * 0.62f,
        24);
}

// The clip that holds a microphone, halfway along, and a boom to `from`, which
// goes into a batch of its own.
void microphoneBoom(Batch& batch,
                    Batch& boom,
                    const Finishes& finishes,
                    const Vec3& tail,
                    const Vec3& tip,
                    const Vec3& from,
                    float micRadius)
{
    auto hold = lerp(tail, tip, 0.28f);
    auto along = normalize(tip - tail);
    auto r = micRadius + 0.0028f;
    batch.put(finishes.rubber,
              lathe({{r, -0.020f}, {r, 0.020f}, {r - 0.0035f, 0.020f},
                     {r - 0.0035f, -0.020f}},
                    {.segments = 36, .closed = true, .edge = 0.001f}),
              at(hold, alongY(along)));
    auto away = normalize(from - hold);
    auto swivel = hold + away * (r + 0.024f);
    rod(batch, finishes.rubber, hold + away * (r - 0.002f), swivel, 0.0085f, 20);
    auto side = normalize(cross(away, along));
    joint(batch, finishes, finishes.black, at(swivel, alongY(side)), 0.014f);
    rod(boom, finishes.black, swivel, from, 0.0085f, 24);
}

// A small black clip microphone on a drum's hoop. `place` is on the hoop's top,
// +Z out of the drum.
void clipMicrophone(Batch& batch, const Finishes& finishes, const TRS& place)
{
    batch.put(finishes.plastic,
              roundedBox({0.020f, 0.030f, 0.012f}, 0.003f, 2),
              within(place, at({0.f, -0.002f, 0.012f})));
    batch.put(finishes.plastic,
              roundedBox({0.018f, 0.007f, 0.026f}, 0.002f, 2),
              within(place, at({0.f, 0.012f, 0.004f})));
    auto neck = Vector<Vec3> {};

    for (const auto& point: {Vec3 {0.f, 0.012f, 0.012f},
                             Vec3 {0.f, 0.045f, 0.016f},
                             Vec3 {0.f, 0.062f, -0.008f},
                             Vec3 {0.f, 0.052f, -0.030f}})
        neck.add(pointOf(place, point));

    batch.put(finishes.rubber,
              sweep(neck, 0.0034f, {.samplesPerSpan = 10, .around = 12}));
    auto capsulePlace =
        at(neck[3], alongY(place.rotation * Vec3 {0.f, -0.55f, -0.8f}));
    batch.put(finishes.plastic,
              lathe({{0.f, -0.008f},
                     {0.0075f, -0.006f},
                     {0.0095f, 0.004f},
                     {0.0095f, 0.020f},
                     {0.f, 0.020f}},
                    {.segments = 28, .edge = 0.001f}),
              capsulePlace);
    batch.put(finishes.grille,
              lathe({{0.f, 0.020f}, {0.0088f, 0.020f}, {0.0080f, 0.027f},
                     {0.f, 0.029f}},
                    {.segments = 28, .edge = 0.002f}),
              capsulePlace);
}

// A silver pencil microphone in a cat's-cradle mount.
void cradledMicrophone(Batch& batch,
                       const Finishes& finishes,
                       const Vec3& tail,
                       const Vec3& tip)
{
    auto reach = length(tip - tail);
    auto place = at(tail, alongY(tip - tail));
    batch.put(finishes.nickel,
              lathe({{0.f, 0.f},
                     {0.0095f, 0.f},
                     {0.0100f, reach * 0.62f},
                     {0.0088f, reach * 0.63f},
                     {0.0088f, reach * 0.65f},
                     {0.0105f, reach * 0.66f},
                     {0.0105f, reach * 0.97f},
                     {0.f, reach}},
                    {.segments = 36, .edge = 0.0008f, .edgeSegments = 2}),
              place);
    batch.put(finishes.grille,
              frustum(0.0092f, 0.0092f, 0.0015f, {.segments = 32}),
              within(place, at({0.f, reach, 0.f})));

    for (auto height: {0.28f, 0.58f})
    {
        auto ringPlace = within(place, at({0.f, reach * height, 0.f}));
        batch.put(finishes.plastic,
                  torus(0.030f, 0.0032f, {.segments = 32, .around = 8}),
                  ringPlace);

        for (int cord = 0; cord < 8; ++cord)
        {
            auto degrees = static_cast<float>(cord) * 45.f;
            rod(batch,
                finishes.rubber,
                pointOf(ringPlace, around(degrees, 0.029f)),
                pointOf(ringPlace, around(degrees + 62.f, 0.0108f)),
                0.0011f,
                6);
        }
    }

    for (auto degrees: {45.f, 165.f, 285.f})
        rod(batch,
            finishes.plastic,
            pointOf(place, around(degrees, 0.030f, reach * 0.28f)),
            pointOf(place, around(degrees, 0.030f, reach * 0.58f)),
            0.0024f,
            10);
}

// ---------------------------------------------------------------- the layout

struct DrumSpot
{
    Vec3 head;

    // Where the head's normal leans, with a y of 1.
    Vec3 lean;
    float radius;
    float depth;
};

TRS placeOf(const DrumSpot& spot)
{
    return at(spot.head, alongY(spot.lean));
}

constexpr auto inch = 0.0254f;

const auto snareSpot =
    DrumSpot {{0.10f, 0.65f, 0.60f}, {0.f, 1.f, -0.07f}, 7.f * inch, 6.f * inch};
const auto tom1Spot =
    DrumSpot {{0.03f, 0.83f, 0.975f}, {0.13f, 1.f, -0.20f}, 5.f * inch, 8.f * inch};
const auto tom2Spot =
    DrumSpot {{-0.31f, 0.845f, 0.95f}, {0.14f, 1.f, -0.18f}, 6.f * inch, 9.f * inch};
const auto floorSpot =
    DrumSpot {{-0.45f, 0.70f, 0.60f}, {0.13f, 1.f, -0.04f}, 7.f * inch, 14.f * inch};
const auto bassSpot =
    DrumSpot {{-0.16f, 0.303f, 0.795f}, {0.f, 0.f, -1.f}, 11.f * inch, 18.f * inch};
const auto hatCentre = Vec3 {0.48f, 0.84f, 0.61f};

TRS cymbalPlace(const Vec3& centre, const Vec3& lean)
{
    return at(centre, alongY(lean));
}

const auto splashPlace = cymbalPlace({0.41f, 1.02f, 0.78f}, {0.f, 1.f, -0.10f});
const auto crash1Place = cymbalPlace({0.25f, 1.28f, 1.00f}, {0.02f, 1.f, -0.25f});
const auto effectsPlace = cymbalPlace({0.21f, 1.370f, 1.04f}, {0.05f, 1.f, -0.16f});
const auto smallPlace = cymbalPlace({-0.14f, 1.08f, 1.10f}, {0.18f, 1.f, -0.02f});
const auto ridePlace = cymbalPlace({-0.64f, 1.20f, 0.94f}, {0.50f, 1.f, -0.20f});
const auto crash3Place = cymbalPlace({-0.92f, 1.18f, 0.28f}, {0.45f, 1.f, -0.05f});

void addDrums(StageBuilder& builder, const Finishes& finishes, DrumKitParts& parts)
{
    auto drum = [&](const DrumShape& shape, const DrumSpot& spot, MaterialHandle shell)
    { return addDrum(builder, finishes, shape, shell, placeOf(spot), parts.root); };

    parts.drums[0] = drum({.name = "Snare",
                           .radius = snareSpot.radius,
                           .depth = snareSpot.depth,
                           .lugs = 10,
                           .firstLug = 3.f,
                           .sharedLugs = true},
                          snareSpot,
                          finishes.darkAmber);
    parts.drums[1] = drum({.name = "RackTom1",
                           .radius = tom1Spot.radius,
                           .depth = tom1Spot.depth,
                           .lugs = 6,
                           .firstLug = 40.f},
                          tom1Spot,
                          finishes.amber);
    parts.drums[2] = drum({.name = "RackTom2",
                           .radius = tom2Spot.radius,
                           .depth = tom2Spot.depth,
                           .lugs = 6,
                           .firstLug = 20.f},
                          tom2Spot,
                          finishes.amber);
    parts.drums[3] = drum({.name = "FloorTom",
                           .radius = floorSpot.radius,
                           .depth = floorSpot.depth,
                           .lugs = 8,
                           .firstLug = 22.f},
                          floorSpot,
                          finishes.amber);
    parts.bassDrum = drum({.name = "BassDrum",
                           .radius = bassSpot.radius,
                           .depth = bassSpot.depth,
                           .lugs = 8,
                           .firstLug = 22.5f,
                           .woodenHoops = true},
                          bassSpot,
                          finishes.amber)
                         .head;

    struct Marking
    {
        Drum drum;
        const char* word;
        float wordDegrees;
        float badgeDegrees;
    };

    // Seen from the drummer's right shoulder, words and badges are at the far
    // side of the heads and read the right way up from the stool.
    for (const auto& marking: {Marking {Drum::Snare, "Please", 60.f, 118.f},
                               Marking {Drum::RackTom1, "Change", 12.f, -38.f},
                               Marking {Drum::RackTom2, "The", -28.f, 14.f},
                               Marking {Drum::FloorTom, "Setup", -30.f, 62.f}})
    {
        const auto& drumParts = parts[marking.drum];
        auto name = std::string {marking.word};
        auto out = drumParts.radius - 0.030f;
        auto place = [&](float degrees)
        {
            return within(at({}, turnY(degrees)),
                          at({0.f, 0.0006f, out}, turnY(180.f)));
        };
        print(builder, "Marker " + name, markerWord(name), 0.060f,
              place(marking.wordDegrees), drumParts.root);
        print(builder, "Badge " + name, headBadge(), 0.055f,
              place(marking.badgeDegrees), drumParts.root);
    }

    addSnareDetails(builder, finishes, parts, snareSpot.radius, snareSpot.depth);
    addSnareStand(builder,
                  finishes,
                  placeOf(snareSpot),
                  snareSpot.radius,
                  snareSpot.depth,
                  parts.root);

    // Blue tape on the first tom's hoop and a yellow dot on one of its lugs.
    auto blue = builder.material("BlueTape", {0.015f, 0.09f, 0.5f}, 0.65f);
    auto yellow = builder.material("YellowDot", {0.85f, 0.62f, 0.02f}, 0.6f);
    auto tom = parts[Drum::RackTom1].root;
    builder.add("Blue tape",
                roundedBox({0.040f, 0.0016f, 0.026f}, 0.0006f, 1),
                blue,
                within(at({}, turnY(52.f)),
                       at({0.f, 0.0150f, tom1Spot.radius + 0.003f}, turnY(9.f))),
                tom);
    builder.add("Yellow dot",
                frustum(0.0135f, 0.0135f, 0.0008f, {.segments = 28}),
                yellow,
                within(at({}, turnY(160.f)),
                       at({0.f, -0.056f, tom1Spot.radius + 0.0195f}, turnX(90.f))),
                tom);

    auto hardware = Batch {};
    addTomMounts(hardware,
                 finishes,
                 {placeOf(tom1Spot), placeOf(tom2Spot)},
                 {tom1Spot.radius, tom2Spot.radius},
                 {-0.13f, 0.582f, 1.125f},
                 0.80f);
    addFloorTomLegs(hardware,
                    finishes,
                    placeOf(floorSpot),
                    floorSpot.radius,
                    floorSpot.depth);
    addBassSpurs(hardware,
                 finishes,
                 bassSpot.head,
                 bassSpot.radius,
                 bassSpot.head.z + bassSpot.depth);
    hardware.build(builder, "DrumHardware", parts.root);
}

void addCymbals(StageBuilder& builder, const Finishes& finishes, DrumKitParts& parts)
{
    auto cymbal = [&](Cymbal which,
                      const std::string& name,
                      float inches,
                      const TRS& place,
                      const std::vector<CymbalPrint>& prints)
    {
        auto shape = CymbalShape {.radius = inches * 0.5f * inch};
        auto mesh = which == Cymbal::Effects ? holedCymbalMesh(shape, 6, 0.0125f)
                                             : cymbalMesh(shape);
        parts.cymbals[static_cast<std::size_t>(which)] = addCymbal(
            builder, finishes, name, shape, std::move(mesh), prints, place, parts.root);
    };

    auto letters = blockLetters("AVX", "");
    cymbal(Cymbal::Splash, "Splash", 8.f, splashPlace, {{letters, 0.050f, 42.f}});
    cymbal(Cymbal::Crash1,
           "Crash1",
           18.f,
           crash1Place,
           {{ringedWord(), 0.150f, 114.f, 0.62f}, {letters, 0.070f, -100.f, 0.7f}});
    cymbal(Cymbal::SmallCrash,
           "SmallCrash",
           12.f,
           smallPlace,
           {{letters, 0.056f, -75.f, 0.66f}});
    cymbal(Cymbal::Crash3, "Crash3", 17.f, crash3Place, {{letters, 0.066f, 172.f, 0.7f}});
    cymbal(Cymbal::Effects, "Effects", 9.f, effectsPlace, {});
    cymbal(Cymbal::Ride,
           "Ride",
           21.f,
           ridePlace,
           {{blockLetters("AV", "POWER RIDE  21\"/53cm"), 0.110f, 4.f, 0.60f},
            {ringedWord(), 0.120f, 176.f, 0.68f}});

    auto stands = Batch {};
    cymbalStand(stands,
                finishes,
                crash1Place,
                {.base = {0.34f, 0.f, 1.08f},
                 .elbow = 0.86f,
                 .legs = {.yaw = 75.f},
                 .jointRadius = 0.028f});

    // The effects cymbal rides on a rod stacked above the first crash.
    auto stackFoot = pointOf(crash1Place, {0.f, 0.036f, 0.f});
    rod(stands, finishes.black, stackFoot,
        pointOf(effectsPlace, {0.f, -0.030f, 0.f}), 0.0085f, 24);
    stands.put(finishes.black,
               frustum(0.013f, 0.013f, 0.022f, {.edge = 0.002f, .segments = 28}),
               at(stackFoot, crash1Place.rotation));
    tilter(stands, finishes, effectsPlace, 0.036f);

    cymbalStand(stands,
                finishes,
                ridePlace,
                {.base = {-0.82f, 0.f, 1.10f},
                 .elbow = 0.98f,
                 .legs = {.yaw = 40.f},
                 .hasBlackBoom = true,
                 .tail = 0.10f});
    cymbalStand(stands,
                finishes,
                crash3Place,
                {.base = {-0.95f, 0.f, 0.06f},
                 .elbow = 0.90f,
                 .legs = {.yaw = 160.f},
                 .hasBlackBoom = true,
                 .tail = 0.10f});

    // Arms clamped to other stands: the splash's and the small crash's.
    auto clamped = [&](const TRS& place, const Vec3& post, float postRadius)
    {
        auto knee = pointOf(place, {0.f, -0.095f, 0.f});
        auto arm = normalize(post - knee);
        auto side = normalize(cross(arm, Vec3 {0.f, 1.f, 0.f}));
        tilter(stands, finishes, place, 0.095f);
        joint(stands, finishes, finishes.chrome, at(knee, alongY(side)), 0.019f);
        wingBolt(stands, finishes, at(knee - side * 0.012f, alongY(-side)), 0.012f);
        rod(stands, finishes.chrome, knee, post + arm * 0.05f + side * 0.022f, 0.0065f, 20);
        stands.put(finishes.chrome,
                   roundedBox({0.046f, 0.040f, 0.030f}, 0.005f, 3),
                   at(post + side * 0.012f,
                      facing({0.f, 1.f, 0.f}, side)));
        wingBolt(stands,
                 finishes,
                 at(post + side * (postRadius + 0.022f), alongY(side)),
                 0.018f);
    };
    clamped(splashPlace, {0.34f, 0.70f, 1.08f}, 0.0095f);
    clamped(smallPlace, {-0.82f, 0.76f, 1.10f}, 0.0095f);
    stands.build(builder, "CymbalStands", parts.root);
}

// Returns the snare microphone's stand.
NodeHandle addMicrophones(StageBuilder& builder, const Finishes& finishes, NodeHandle kit)
{
    auto batch = Batch {};
    auto stand = Batch {};

    // Over the snare from the hi-hat's side, on a black boom stand.
    auto tail = Vec3 {0.345f, 0.795f, 0.715f};
    auto tip = Vec3 {0.205f, 0.700f, 0.690f};
    auto foot = Vec3 {0.74f, 0.f, 1.02f};
    auto head = foot + Vec3 {0.f, 1.00f, 0.f};
    stickMicrophone(batch, finishes, tail, tip, 0.0165f);
    microphoneBoom(batch, stand, finishes, tail, tip, head, 0.0140f);
    tripod(stand,
           finishes,
           finishes.black,
           foot,
           {.spread = 0.26f, .height = 0.24f, .braceHeight = 0.10f, .yaw = 60.f});
    rod(stand, finishes.black, foot + Vec3 {0.f, 0.05f, 0.f}, head, 0.0100f, 28);
    collar(stand, finishes, finishes.black, at(foot + Vec3 {0.f, 0.58f, 0.f}), 0.0100f,
           30.f);
    auto boom = normalize(head - tail);
    auto side = normalize(cross(boom, Vec3 {0.f, 1.f, 0.f}));
    rod(stand, finishes.black, head, head + boom * 0.20f, 0.0085f, 24);
    stand.put(finishes.plastic,
              frustum(0.019f, 0.019f, 0.070f, {.edge = 0.004f, .segments = 32}),
              at(head + boom * 0.18f, alongY(boom)));
    joint(stand, finishes, finishes.black, at(head + side * 0.014f, alongY(side)), 0.027f);
    wingBolt(stand, finishes, at(head - side * 0.004f, alongY(-side)), 0.02f);
    cable(batch,
          finishes,
          {tail - normalize(tip - tail) * 0.03f,
           {0.42f, 0.80f, 0.80f},
           {0.52f, 0.86f, 0.90f},
           {0.70f, 0.90f, 1.03f},
           {0.755f, 0.60f, 1.04f},
           {0.75f, 0.25f, 1.05f},
           {0.80f, 0.014f, 1.16f},
           {0.92f, 0.005f, 1.36f}});

    // Over the first rack tom, clamped to the first crash's stand.
    auto tomTail = Vec3 {0.165f, 0.945f, 1.140f};
    auto tomTip = Vec3 {0.062f, 0.872f, 1.035f};
    stickMicrophone(batch, finishes, tomTail, tomTip, 0.0165f);
    microphoneBoom(
        batch, batch, finishes, tomTail, tomTip, {0.34f, 0.80f, 1.10f}, 0.0140f);
    batch.put(finishes.black,
              roundedBox({0.044f, 0.036f, 0.044f}, 0.006f, 3),
              at({0.34f, 0.80f, 1.085f}));
    cable(batch,
          finishes,
          {tomTail - normalize(tomTip - tomTail) * 0.03f,
           {0.24f, 0.96f, 1.24f},
           {0.31f, 0.78f, 1.20f},
           {0.325f, 0.45f, 1.115f},
           {0.36f, 0.20f, 1.17f},
           {0.40f, 0.030f, 1.24f},
           {0.50f, 0.006f, 1.34f}});

    // Clips on the hoops of the snare, the second tom and the floor tom.
    auto clip = [&](const DrumSpot& spot, float degrees)
    {
        auto place = within(within(placeOf(spot), at({}, turnY(degrees))),
                            at({0.f, 0.0145f, spot.radius + 0.004f}));
        clipMicrophone(batch, finishes, place);
        auto start = pointOf(place, {0.f, -0.014f, 0.016f});
        auto out = place.rotation * Vec3 {0.f, 0.f, 1.f};
        cable(batch,
              finishes,
              {start,
               start + out * 0.030f - Vec3 {0.f, 0.05f, 0.f},
               start + out * 0.040f - Vec3 {0.f, start.y * 0.55f, 0.f},
               Vec3 {start.x + out.x * 0.05f, 0.012f, start.z + out.z * 0.05f},
               Vec3 {start.x + out.x * 0.16f + 0.05f, 0.005f, start.z + out.z * 0.14f}},
              0.0022f);
    };
    clip(snareSpot, 32.f);
    clip(tom2Spot, -62.f);
    clip(floorSpot, -42.f);

    // The pencil microphone over the ride, on an arm from the ride's stand.
    cradledMicrophone(
        batch, finishes, {-0.90f, 1.53f, 1.16f}, {-0.82f, 1.42f, 1.08f});
    rod(batch, finishes.black, {-0.82f, 0.90f, 1.12f}, {-0.93f, 1.50f, 1.20f}, 0.006f, 20);
    rod(batch, finishes.black, {-0.93f, 1.50f, 1.20f}, {-0.885f, 1.488f, 1.160f}, 0.005f, 16);
    batch.put(finishes.black,
              roundedBox({0.036f, 0.032f, 0.040f}, 0.005f, 3),
              at({-0.82f, 0.90f, 1.108f}));
    batch.build(builder, "Microphones", kit);
    auto snareStand = builder.group("SnareMicrophoneStand", {}, kit);
    stand.build(builder, "SnareMicrophoneBoom", snareStand);
    return snareStand;
}

BodyAnchor bodyAnchor(StageBuilder& builder,
                      const std::string& name,
                      NodeHandle kit,
                      const Vec3& point)
{
    return {builder.group(name, at(point), kit), point};
}

// The ball of a foot on a footboard whose hinge is at `hinge` in the kit.
BodyAnchor footAnchor(StageBuilder& builder,
                      const std::string& name,
                      NodeHandle board,
                      const Vec3& hinge,
                      float angle,
                      float along)
{
    auto local = Vec3 {0.f, 0.0045f, along};
    return {builder.group(name, at(local), board),
            pointOf(at(hinge, turnX(-angle)), local)};
}
} // namespace

DrumKitParts addDrumKit(StageBuilder& builder, const DrumKitOptions& options)
{
    auto finishes = makeFinishes(builder);
    auto parts = DrumKitParts {};
    parts.brass = finishes.bronze;
    parts.root = builder.group("DrumKit", options.placement, options.parent);

    addDrums(builder, finishes, parts);
    addCymbals(builder, finishes, parts);
    parts.hiHat = addHiHat(builder, finishes, hatCentre, 7.f * inch, parts.root);

    auto rightPedal = Vec3 {bassSpot.head.x, 0.f, bassSpot.head.z - 0.052f};
    auto leftPedal = Vec3 {0.350f, 0.f, 0.730f};
    addDoublePedal(builder, finishes, parts, rightPedal, leftPedal);

    constexpr auto seatHeight = 0.50f;
    auto extras = Batch {};

    if (options.hasStool)
        addStool(extras, finishes, seatHeight);

    if (options.hasStickBag)
        addStickBag(extras, finishes, at({-0.74f, 0.36f, 0.13f}, turnY(12.f) * turnX(-14.f)));

    extras.build(builder, "Extras", parts.root);

    if (options.hasMicrophones)
        parts.snareMicrophoneStand = addMicrophones(builder, finishes, parts.root);

    auto hingeOf = [](const Vec3& pedal)
    {
        return pedal + Vec3 {0.f, hingeHeight, sprocketRadius - boardRun()};
    };
    parts.seat = bodyAnchor(builder, "Seat", parts.root, {0.f, seatHeight, 0.f});
    parts.rightFoot = footAnchor(builder,
                                 "RightFoot",
                                 parts.rightPedal.footboard,
                                 hingeOf(rightPedal),
                                 boardAngle,
                                 0.185f);
    parts.leftFootOnKick = footAnchor(builder,
                                      "LeftFootOnKick",
                                      parts.leftPedal.footboard,
                                      hingeOf(leftPedal),
                                      boardAngle,
                                      0.185f);
    auto hatHinge = Vec3 {hatCentre.x,
                          0.019f,
                          hatCentre.z - 0.026f
                              - hatBoardLength * std::cos(toRadians(hatBoardAngle))};
    parts.leftFootOnHiHat = footAnchor(builder,
                                       "LeftFootOnHiHat",
                                       parts.hiHat.footboard,
                                       hatHinge,
                                       hatBoardAngle,
                                       0.165f);
    parts.rightHand =
        bodyAnchor(builder, "RightHand", parts.root, {-0.10f, 0.78f, 0.36f});
    parts.leftHand =
        bodyAnchor(builder, "LeftHand", parts.root, {0.27f, 0.78f, 0.36f});
    return parts;
}

void poseKickPedal(StagePose& pose, const KickPedalParts& pedal, float press)
{
    auto swing = beaterSwing * std::clamp(press, 0.f, 1.f);
    auto pulled = sprocketRadius * toRadians(swing);
    pose.turn(pedal.axle, turnX(swing));

    if (pedal.beater.index != pedal.axle.index)
        pose.turn(pedal.beater, turnX(swing));

    if (pedal.shaft.isValid())
        pose.turn(pedal.shaft, turnY(swing));

    pose.turn(pedal.footboard, turnX(pulled / boardRun() * 180.f / pi));

    auto chain = pose.rest(pedal.chain);
    chain.scale.y = (chainLength() + pulled) / chainLength();
    pose.place(pedal.chain, chain);

    auto spring = pose.rest(pedal.spring);
    spring.scale.y = 1.f + springLever * std::sin(toRadians(swing)) / springLength;
    pose.place(pedal.spring, spring);
}

void poseHiHat(StagePose& pose, const HiHatParts& hiHat, float open)
{
    auto rise = hatTravel * std::clamp(open, 0.f, 1.f);
    pose.shift(hiHat.lift, {0.f, rise, 0.f});
    pose.turn(hiHat.footboard, turnX(-rise / hatBoardLength * 180.f / pi));
}

DrumStickPair addDrumSticks(StageBuilder& builder,
                            NodeHandle rightHand,
                            NodeHandle leftHand)
{
    auto wood = builder.material(
        Materials::wood(builder,
                        {.tone = Materials::WoodTone::Maple,
                         .grain = Materials::Grain::AlongV,
                         .roughness = 0.5f}));
    auto mesh = builder.mesh("DrumStick", stickMesh(), wood);

    auto stick = [&](const std::string& name, NodeHandle hand)
    {
        auto parts = DrumStickParts {};
        parts.reach = stickLength - gripFromButt;
        parts.root = builder.group(name, {}, hand);
        builder.add(name + " wood",
                    mesh,
                    at({0.f, 0.f, -gripFromButt}, turnX(90.f)),
                    parts.root);
        parts.tip =
            builder.group(name + " tip", at({0.f, 0.f, parts.reach}), parts.root);
        return parts;
    };

    return {stick("RightStick", rightHand), stick("LeftStick", leftHand)};
}
} // namespace Avenger::Props
