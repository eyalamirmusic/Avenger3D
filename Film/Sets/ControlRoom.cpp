#include "Film/Sets/ControlRoom.h"

#include "Film/Core/Shapes.h"
#include "Film/Kit/Canvas/Canvas.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Avenger::Sets
{
namespace
{
using EACPModels::Primitive;
using EACPModels::Vector;

constexpr auto width = controlRoomSize.x;
constexpr auto height = controlRoomSize.y;
constexpr auto length = controlRoomSize.z;

// Turns for turnY(), by what they face in the bible's directions.
constexpr auto towardsSofaWall = -90.f;
constexpr auto towardsWindowWall = 90.f;
constexpr auto towardsPiano = 180.f;
constexpr auto towardsEntrance = 0.f;

// The openings, in the bible's numbers.
struct Opening
{
    // Along the wall, in the bible's coordinate of that wall.
    float from = 0.f;
    float to = 0.f;
    float bottom = 0.f;
    float top = 0.f;

    float middle() const { return (from + to) * 0.5f; }
    float span() const { return to - from; }
    float rise() const { return top - bottom; }
};

constexpr auto outsideWindow = Opening {1.95f, 2.8f, 1.25f, 2.2f};
constexpr auto liveWindow = Opening {2.85f, 4.2f, 1.f, 1.95f};
constexpr auto liveDoor = Opening {1.6f, 2.45f, 0.f, 2.f};
constexpr auto entranceDoor = Opening {2.6f, 3.45f, 0.f, 2.f};

// A wall's own space: y up, z = 0 its surface and +Z into the room, x along it
// to the right as one faces it. `sign` takes the bible's coordinate to x.
struct Wall
{
    TRS on(float along, float y, float out = 0.f, const Quat& turn = {}) const
    {
        return at({sign * along, y, out}, turn);
    }

    NodeHandle node;
    float sign = 1.f;
};

struct Stain
{
    float along = 0.f;
    float y = 0.f;
    Vec2 radius;
    float strength = 0.f;
};

struct Paint3
{
    MaterialHandle wall;
    MaterialHandle ceiling;
    MaterialHandle whiteTrim;
    MaterialHandle whitePlastic;
    MaterialHandle creamPlastic;
    MaterialHandle birchUp;
    MaterialHandle birchAlong;
    MaterialHandle panel;
    MaterialHandle paleBlue;
    MaterialHandle greyBar;
    MaterialHandle foam;
    MaterialHandle darkFoam;
    MaterialHandle floor;
    MaterialHandle chrome;
    MaterialHandle brass;
    MaterialHandle blackPlastic;
    MaterialHandle blackGloss;
    MaterialHandle blackMetal;
    MaterialHandle rubber;
    MaterialHandle glass;
    MaterialHandle blackCloth;
    MaterialHandle blueCloth;
    MaterialHandle lamp;
    MaterialHandle daylight;
};

float smoothFalloff(float distance)
{
    auto t = std::clamp(1.f - distance, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// Slow unevenness between -1 and 1, without a visible repeat.
float mottle(float x, float y)
{
    return (std::sin(x * 2.3f + 1.7f * std::sin(y * 1.9f))
            + std::sin(y * 3.1f + 1.3f * std::sin(x * 2.7f + 0.8f))
            + std::sin((x + y) * 5.3f + 2.1f))
           / 3.f;
}

Primitive uprightGrid(float w, float h, float cell)
{
    auto settings = Shapes::SheetSettings {};
    settings.columns = std::max(1, static_cast<int>(std::ceil(w / cell)));
    settings.rows = std::max(1, static_cast<int>(std::ceil(h / cell)));
    return Shapes::transformed(
        Shapes::sheet(w, h, [](float, float) { return 0.f; }, settings),
        at({}, turnX(90.f)));
}

// A plastered wall with holes for its openings, in the wall's own space.
Primitive wallSurface(float sign,
                      float span,
                      const Vector<Opening>& openings,
                      const Vector<Stain>& stains)
{
    auto across = Vector<float> {0.f, span};
    auto up = Vector<float> {0.f, height};

    for (const auto& opening: openings)
    {
        across.push_back(opening.from);
        across.push_back(opening.to);
        up.push_back(opening.bottom);
        up.push_back(opening.top);
    }

    std::sort(across.begin(), across.end());
    std::sort(up.begin(), up.end());

    auto isOpen = [&](float along, float y)
    {
        return std::any_of(openings.begin(),
                           openings.end(),
                           [&](const Opening& o)
                           {
                               return along > o.from && along < o.to && y > o.bottom
                                      && y < o.top;
                           });
    };

    auto pieces = Vector<Primitive> {};

    for (int i = 0; i + 1 < static_cast<int>(across.size()); ++i)
        for (int j = 0; j + 1 < static_cast<int>(up.size()); ++j)
        {
            auto w = across[i + 1] - across[i];
            auto h = up[j + 1] - up[j];
            auto along = across[i] + w * 0.5f;
            auto y = up[j] + h * 0.5f;

            if (w < 1e-4f || h < 1e-4f || isOpen(along, y))
                continue;

            pieces.push_back(Shapes::transformed(uprightGrid(w, h, 0.08f),
                                                 at({sign * along, y, 0.f})));
        }

    auto surface = Shapes::mapPlanar(Shapes::merged(pieces), {0.f, 0.f, 1.f});

    return Shapes::coloured(
        std::move(surface),
        [&](const Vec3& p, const Vec3&)
        {
            auto along = sign * p.x;
            auto colour = Vec3 {1.f, 1.f, 1.f} * (0.965f + 0.035f * mottle(along, p.y));

            // Scuffed and dusty towards the floor.
            auto dirt = 0.12f * smoothFalloff(p.y / 0.5f);
            colour = colour * (1.f - dirt);

            for (const auto& stain: stains)
            {
                auto dx = (along - stain.along) / stain.radius.x;
                auto dy = (p.y - stain.y) / stain.radius.y;
                // With a ragged outline and an uneven middle.
                auto reach = std::sqrt(dx * dx + dy * dy)
                             + 0.28f * mottle(along * 6.f, p.y * 7.f);
                auto amount = stain.strength * smoothFalloff(reach)
                              * (0.75f + 0.25f * mottle(p.y * 9.f, along * 8.f));
                colour.x *= 1.f - 0.1f * amount;
                colour.y *= 1.f - 0.24f * amount;
                colour.z *= 1.f - 0.62f * amount;
            }

            return colour;
        });
}

class RoomBuilder
{
public:
    RoomBuilder(StageBuilder& builderToUse, const ControlRoomOptions& optionsToUse)
        : b(builderToUse)
        , options(optionsToUse)
    {
    }

    ControlRoomParts build()
    {
        parts.root = b.group("ControlRoom");
        makeMaterials();
        addShell();
        addOutsideWindow();
        addLiveRoomWindow();
        addLiveRoomDoor();
        addEntranceDoor();
        addSofaWallThings();
        addWaterCooler();
        addCrate();
        addPianoWallThings();
        addRack();
        addDesk();
        addDeskThings();
        addShelfCorner();

        if (options.toy)
            addToy();

        addCables();

        if (options.backdrop)
            addBackdrop();

        addCeilingLamps();

        if (options.lights)
            addLights();

        addAnchors();
        return parts;
    }

private:
    // --- helpers

    static TRS on(float x, float y, float z, float yaw = 0.f)
    {
        return at(controlRoomPoint(x, y, z), turnY(yaw));
    }

    NodeHandle add(const std::string& name,
                   Primitive mesh,
                   MaterialHandle material,
                   const TRS& placement,
                   NodeHandle parent)
    {
        return b.add(name, std::move(mesh), material, placement, parent);
    }

    NodeHandle box(const std::string& name,
                   const Vec3& size,
                   MaterialHandle material,
                   const Vec3& centre,
                   NodeHandle parent,
                   float edge = 0.003f)
    {
        return add(
            name, Shapes::roundedBox(size, edge, 2), material, at(centre), parent);
    }

    NodeHandle cable(const std::string& name,
                     const Vector<Vec3>& path,
                     float radius,
                     MaterialHandle material,
                     NodeHandle parent)
    {
        auto settings = Shapes::SweepSettings {};
        settings.around = 8;
        settings.samplesPerSpan = 8;
        return add(
            name, Shapes::sweep(path, radius, settings), material, {}, parent);
    }

    // An arched pull, upright, standing out of a door by `out`.
    static Primitive bowHandle(float span, float out, float radius)
    {
        auto half = span * 0.5f;
        auto path = Shapes::roundedPath({{0.f, -half, 0.f},
                                         {0.f, -half, out},
                                         {0.f, half, out},
                                         {0.f, half, 0.f}},
                                        out * 0.7f);
        auto settings = Shapes::SweepSettings {};
        settings.smooth = false;
        settings.around = 12;
        return Shapes::sweep(path, radius, settings);
    }

    void makeMaterials()
    {
        using namespace Materials;

        m.wall = b.material(paintedWall(b, {0.82f, 0.79f, 0.715f}, 0.5f));
        m.ceiling = b.material(paintedWall(b, {0.86f, 0.86f, 0.84f}, 0.5f));
        m.whiteTrim = b.material(paintedWall(b, {0.8f, 0.8f, 0.78f}, 0.15f, 0.45f));
        m.whitePlastic = b.material(mattePlastic(b, {0.76f, 0.77f, 0.77f}));
        m.creamPlastic = b.material(mattePlastic(b, {0.7f, 0.66f, 0.53f}));
        m.birchUp = b.material(wood(
            b, {.tone = WoodTone::Birch, .grain = Grain::AlongV, .roughness = 0.42f}));
        m.birchAlong = b.material(wood(
            b, {.tone = WoodTone::Birch, .grain = Grain::AlongU, .roughness = 0.42f}));
        // Smoother than the kit's coarse panel cloth, as in shots 037 and 097.
        m.panel = b.material(felt(b, {0.36f, 0.42f, 0.51f}));
        m.paleBlue = b.material(paintedWall(b, {0.45f, 0.53f, 0.66f}, 0.15f, 0.45f));
        m.greyBar = b.material(powderCoat(b, {0.24f, 0.26f, 0.3f}));
        m.foam = b.material(acousticFoam(b, {0.57f, 0.61f, 0.68f}));
        // Lighter than the kit's charcoal: the backdrop has little light of its
        // own.
        m.darkFoam = b.material(acousticFoam(b, {0.085f, 0.088f, 0.092f}));

        auto laminate = scaled(
            floorboards(b, {.tone = WoodTone::Oak, .wear = 0.3f, .grain = Grain::AlongV}),
            0.19f / 0.12f);
        laminate.baseColourFactor = {1.f, 0.74f, 0.52f, 1.f};
        m.floor = b.material(laminate);

        m.chrome = b.material(chrome(b));
        auto brass = nickel(b, 0.2f);
        brass.name = "HookBrass";
        brass.baseColourFactor = {0.86f, 0.62f, 0.26f, 1.f};
        m.brass = b.material(brass);
        m.blackPlastic = b.material(mattePlastic(b));
        m.blackGloss = b.material(glossyPlastic(b));
        m.blackMetal = b.material(powderCoat(b));
        m.rubber = b.material(rubber(b));
        m.glass = b.material(clearGlass(b));
        m.blackCloth = b.material(
            wovenFabric(b, {.colour = {0.018f, 0.018f, 0.02f}, .threadPitch = 0.0005f}));
        m.blueCloth = b.material(
            wovenFabric(b, {.colour = {0.02f, 0.1f, 0.34f}, .threadPitch = 0.0005f}));

        m.lamp = glowing("LampDiffuser", {1.f, 0.985f, 0.95f}, 6.f);
        m.daylight = glowing("CurtainDaylight", {0.97f, 0.99f, 1.f}, 2.4f);
        parts.lampCover = m.lamp;
        parts.daylight = m.daylight;
    }

    MaterialHandle glowing(const std::string& name, const Vec3& colour, float strength)
    {
        auto material = EACPModels::Material {};
        material.name = name;
        material.baseColourFactor = {0.8f, 0.8f, 0.8f, 1.f};
        material.metallicFactor = 0.f;
        material.roughnessFactor = 0.7f;
        material.emissiveFactor = colour;
        material.emissiveStrength = strength;
        return b.material(material);
    }

    MaterialHandle plastic(const Vec3& colour)
    {
        return b.material(Materials::mattePlastic(b, colour));
    }

    // --- shell

    Wall makeWall(const std::string& name, const TRS& placement, float sign)
    {
        return {b.group(name, placement, parts.root), sign};
    }

    void addShell()
    {
        sofaWall = makeWall("SofaWall", at({}, turnY(90.f)), 1.f);
        pianoWall = makeWall("PianoWall", at({0.f, 0.f, -length}), 1.f);
        windowWall = makeWall("WindowWall", at({width, 0.f, 0.f}, turnY(-90.f)), -1.f);
        entranceWall = makeWall("EntranceWall", at({}, turnY(180.f)), -1.f);
        parts.sofaWall = sofaWall.node;
        parts.pianoWall = pianoWall.node;
        parts.windowWall = windowWall.node;
        parts.entranceWall = entranceWall.node;

        add("Plaster",
            wallSurface(1.f, length, {}, {{0.35f, 1.7f, {0.5f, 0.5f}, 0.25f}}),
            m.wall,
            {},
            sofaWall.node);
        add("Plaster",
            wallSurface(1.f,
                        width,
                        {outsideWindow},
                        {{2.55f, 1.17f, {0.28f, 0.08f}, 0.9f}}),
            m.wall,
            {},
            pianoWall.node);
        add("Plaster",
            wallSurface(-1.f,
                        length,
                        {liveDoor, liveWindow},
                        {{1.2f, 1.13f, {0.32f, 0.2f}, 0.85f},
                         {0.62f, 1.1f, {0.42f, 0.18f}, 0.45f},
                         {0.35f, 1.75f, {0.3f, 0.4f}, 0.35f},
                         {1.05f, 2.15f, {0.5f, 0.25f}, 0.4f}}),
            m.wall,
            {},
            windowWall.node);
        add("Plaster",
            wallSurface(-1.f, width, {entranceDoor}, {}),
            m.wall,
            {},
            entranceWall.node);

        auto middle = Vec3 {width * 0.5f, 0.f, -length * 0.5f};
        auto flat = [](float w, float d)
        {
            return Shapes::mapPlanar(
                Shapes::sheet(
                    w, d, [](float, float) { return 0.f; }, {.columns = 1, .rows = 1}),
                {0.f, 1.f, 0.f});
        };
        parts.floor =
            add("Floor", flat(width, length), m.floor, at(middle), parts.root);
        parts.ceiling = b.group("Ceiling", at({middle.x, height, middle.z}), parts.root);
        add("Plaster",
            flat(width, length),
            m.ceiling,
            at({}, turnX(180.f)),
            parts.ceiling);

        // The one thin line across the ceiling in shot 121.
        box("Batten", {width, 0.006f, 0.03f}, m.whiteTrim, {0.f, -0.003f, 0.55f},
            parts.ceiling, 0.002f);

        addSkirting(sofaWall, 0.f, length);
        addSkirting(pianoWall, 0.f, width);
        addSkirting(windowWall, 0.f, liveDoor.from - 0.06f);
        addSkirting(windowWall, liveDoor.to + 0.06f, length);
        addSkirting(entranceWall, 0.f, entranceDoor.from - 0.06f);
        addSkirting(entranceWall, entranceDoor.to + 0.06f, width);
    }

    void addSkirting(const Wall& wall, float from, float to)
    {
        add("Skirting",
            Shapes::roundedBox({to - from, 0.075f, 0.014f}, 0.004f, 2),
            m.whiteTrim,
            wall.on((from + to) * 0.5f, 0.0375f, 0.007f),
            wall.node);
    }

    // Boards that line the wall's thickness, and a flat frame around them.
    void addLining(const Wall& wall,
                   const Opening& o,
                   float depth,
                   MaterialHandle material,
                   float border,
                   bool hasSill)
    {
        constexpr auto t = 0.014f;
        auto z = -depth * 0.5f;
        auto side = Vec3 {t, o.rise(), depth};
        auto lintel = Vec3 {o.span(), t, depth};
        auto put = [&](const std::string& name, const Vec3& size, float along, float y, float out)
        {
            add(name,
                Shapes::roundedBox(size, 0.0025f, 2),
                material,
                wall.on(along, y, out),
                wall.node);
        };

        put("LiningSide", side, o.from + t * 0.5f, o.bottom + o.rise() * 0.5f, z);
        put("LiningSide", side, o.to - t * 0.5f, o.bottom + o.rise() * 0.5f, z);
        put("LiningTop", lintel, o.middle(), o.top - t * 0.5f, z);

        constexpr auto proud = 0.018f;
        auto bottom = hasSill ? o.bottom - border : o.bottom;
        auto trimHeight = o.top + border - bottom;
        auto trim = Vec3 {border, trimHeight, proud};
        auto trimY = bottom + trimHeight * 0.5f;
        put("TrimSide", trim, o.from - border * 0.5f, trimY, proud * 0.5f);
        put("TrimSide", trim, o.to + border * 0.5f, trimY, proud * 0.5f);
        put("TrimTop",
            {o.span(), border, proud},
            o.middle(),
            o.top + border * 0.5f,
            proud * 0.5f);

        if (hasSill)
        {
            put("LiningSill", lintel, o.middle(), o.bottom + t * 0.5f, z);
            put("TrimSill",
                {o.span() + 2.f * border + 0.04f, 0.026f, proud + 0.03f},
                o.middle(),
                o.bottom - 0.013f,
                (proud + 0.03f) * 0.5f);
        }
    }

    // --- windows and doors

    void addOutsideWindow()
    {
        const auto& o = outsideWindow;
        addLining(pianoWall, o, 0.12f, m.whiteTrim, 0.05f, true);

        auto y = o.bottom + o.rise() * 0.5f;
        auto sash = o.span() * 0.5f + 0.01f;

        for (auto side: {-1.f, 1.f})
        {
            auto x = o.middle() + side * (o.span() - sash) * 0.5f;
            auto z = side < 0.f ? -0.05f : -0.075f;
            add("Sash",
                Shapes::frame({sash, o.rise() - 0.02f}, 0.045f, 0.024f, 0.004f),
                m.whiteTrim,
                pianoWall.on(x, y, z),
                pianoWall.node);
            add("Pane",
                Shapes::roundedBox({sash - 0.08f, o.rise() - 0.1f, 0.004f}, 0.001f, 1),
                m.glass,
                pianoWall.on(x, y, z),
                pianoWall.node);
        }

        // A drawn curtain with the day behind it, in soft upright folds.
        auto folds = Shapes::SheetSettings {.columns = 160, .rows = 2};
        add("Curtain",
            Shapes::coloured(
                Shapes::transformed(
                    Shapes::sheet(
                        o.span(),
                        o.rise(),
                        [](float x, float)
                        { return 0.008f * std::sin(x * 95.f + 1.4f * std::sin(x * 17.f)); },
                        folds),
                    at({}, turnX(90.f))),
                [](const Vec3& p, const Vec3&)
                {
                    auto shade = 0.93f + 0.07f * std::sin(p.x * 95.f + 0.5f);
                    return Vec3 {shade, shade, shade};
                }),
            m.daylight,
            pianoWall.on(o.middle(), y, -0.108f),
            pianoWall.node);
    }

    void addLiveRoomWindow()
    {
        const auto& o = liveWindow;
        addLining(windowWall, o, controlRoomSharedWall, m.whiteTrim, 0.055f, true);

        auto y = o.bottom + o.rise() * 0.5f;
        add("InnerFrame",
            Shapes::frame({o.span() - 0.028f, o.rise() - 0.028f}, 0.035f, 0.03f, 0.004f),
            m.greyBar,
            windowWall.on(o.middle(), y, -0.075f),
            windowWall.node);
        add("LiveRoomGlass",
            Shapes::roundedBox({o.span() - 0.09f, o.rise() - 0.09f, 0.006f}, 0.001f, 1),
            m.glass,
            windowWall.on(o.middle(), y, -0.075f),
            windowWall.node);

        // The painted blue-grey board between the sill and the desk.
        addFabricPanel(windowWall, 2.88f, 4.2f, 0.76f, 0.93f);
        addPaleBluePanel();
    }

    // Shot 109: a smooth pale blue board in a grey frame, above the window and
    // past its corner towards the door. It covers the top of the window's frame.
    void addPaleBluePanel()
    {
        constexpr auto from = 2.56f;
        constexpr auto to = 3.86f;
        constexpr auto low = 1.93f;
        constexpr auto high = 2.44f;
        auto g = b.group("PaleBluePanel",
                         windowWall.on((from + to) * 0.5f, (low + high) * 0.5f, 0.02f),
                         windowWall.node);
        box("Board", {to - from - 0.02f, high - low - 0.02f, 0.03f},
            b.material(Materials::paintedWall(b, {0.55f, 0.7f, 0.79f}, 0.05f, 0.35f)),
            {0.f, 0.f, 0.015f}, g);
        add("Frame", Shapes::frame({to - from, high - low}, 0.03f, 0.04f, 0.004f),
            b.material(Materials::powderCoat(b, {0.36f, 0.42f, 0.5f})), at({0.f, 0.f, 0.02f}), g);
    }

    void addHinge(NodeHandle leaf, float x, float y)
    {
        add("Hinge",
            Shapes::frustum(0.007f, 0.007f, 0.09f, {.edge = 0.002f, .segments = 16}),
            m.chrome,
            at({x, y - 0.045f, 0.006f}),
            leaf);
        box("HingePlate", {0.03f, 0.09f, 0.002f}, m.chrome, {x - 0.015f, y, 0.001f}, leaf,
            0.0008f);
    }

    void addLiveRoomDoor()
    {
        const auto& o = liveDoor;
        addLining(windowWall, o, controlRoomSharedWall, m.birchUp, 0.055f, false);

        // The threshold, between this room's floor and the next one's.
        add("Threshold",
            Shapes::roundedBox({o.span(), 0.012f, controlRoomSharedWall + 0.02f}, 0.004f, 2),
            m.birchAlong,
            windowWall.on(o.middle(), 0.001f, -controlRoomSharedWall * 0.5f),
            windowWall.node);

        // The hinge is at the bible's z = 1.6: the leaf runs to -x from it.
        auto placement =
            windowWall.on(o.from + 0.016f, 0.f, 0.004f, turnY(options.liveRoomDoorAngle));
        auto leaf = b.group("LiveRoomDoor", placement, windowWall.node);
        parts.liveRoomDoor = leaf;

        auto w = o.span() - 0.034f;
        auto h = o.top - 0.024f;
        box("Leaf", {w, h, 0.042f}, m.birchUp, {-w * 0.5f, h * 0.5f + 0.006f, -0.021f},
            leaf, 0.002f);

        for (auto y: {0.24f, 1.f, 1.76f})
            addHinge(leaf, 0.f, y);

        // A bow handle and a lock on each face, and the strike on the edge.
        auto handleX = -w + 0.075f;
        auto handle = b.mesh("DoorBow", bowHandle(0.15f, 0.05f, 0.0065f), m.chrome);
        auto rose = b.mesh("DoorRose",
                           Shapes::frustum(0.019f, 0.017f, 0.007f, {.edge = 0.002f}),
                           m.chrome);

        for (auto side: {1.f, -1.f})
        {
            auto z = side > 0.f ? 0.f : -0.042f;
            auto turn = side > 0.f ? Quat {} : turnY(180.f);
            auto flat = side > 0.f ? turnX(90.f) : turnX(-90.f);
            b.add("Handle", handle, at({handleX, 1.08f, z}, turn), leaf);
            b.add("HandleRose", rose, at({handleX, 1.005f, z}, flat), leaf);
            b.add("HandleRose", rose, at({handleX, 1.155f, z}, flat), leaf);
            b.add("LockRose", rose, at({handleX, 0.9f, z}, flat), leaf);
        }

        box("LockPlate", {0.0025f, 0.2f, 0.022f}, m.chrome, {-w - 0.0005f, 1.f, -0.021f},
            leaf, 0.0008f);

        addPoster(leaf, {-w * 0.5f - 0.02f, 1.45f, 0.0015f});
    }

    void addEntranceDoor()
    {
        const auto& o = entranceDoor;
        addLining(entranceWall, o, 0.12f, m.whiteTrim, 0.065f, false);

        auto leaf = b.group("EntranceDoor",
                            entranceWall.on(o.to - 0.016f, 0.f, -0.03f),
                            entranceWall.node);
        parts.entranceDoor = leaf;

        auto w = o.span() - 0.034f;
        auto h = o.top - 0.024f;
        box("Leaf", {w, h, 0.04f}, m.paleBlue, {w * 0.5f, h * 0.5f + 0.006f, -0.02f}, leaf,
            0.002f);
        box("PushBar", {w - 0.1f, 0.055f, 0.012f}, m.greyBar, {w * 0.5f, 0.72f, 0.006f},
            leaf);
        box("KickPlate", {w - 0.04f, 0.2f, 0.002f}, m.greyBar, {w * 0.5f, 0.13f, 0.001f},
            leaf, 0.0008f);

        for (auto y: {0.24f, 1.76f})
            addHinge(leaf, 0.f, y);

        auto x = w - 0.07f;
        box("LeverPlate", {0.04f, 0.2f, 0.006f}, m.chrome, {x, 1.02f, 0.003f}, leaf, 0.002f);
        auto lever = Shapes::SweepSettings {.smooth = false, .around = 12};
        add("Lever",
            Shapes::sweep(
                Shapes::roundedPath({{x, 1.05f, 0.f}, {x, 1.05f, 0.05f}, {x - 0.11f, 1.05f, 0.05f}},
                                    0.015f),
                0.008f,
                lever),
            m.chrome,
            {},
            leaf);

        // A coat peg at the end of its screw, seen in shot 083.
        add("Peg",
            Shapes::lathe({{0.f, 0.f}, {0.011f, 0.f}, {0.006f, 0.008f}, {0.008f, 0.026f}, {0.f, 0.03f}},
                          {.segments = 20, .edge = 0.001f}),
            m.chrome,
            at({w * 0.5f, 1.55f, 0.f}, turnX(90.f)),
            leaf);
    }

    void addPoster(NodeHandle leaf, const Vec3& centre)
    {
        auto c = Canvas {768, 1440, 1.92f}; // 400 x 750
        c.clear(hex(0x101114));
        c.fillRect({0, 0, 400, 750},
                   Paint::linear({0, 0}, {0, 750}, hex(0x1a1c22), hex(0x08090b)));
        auto pale = hex(0xe9ecee);
        auto blue = hex(0x5db4e8);
        auto red = hex(0xd8352b);

        c.strokeCircle({310, 90}, 52, 7, pale);
        c.strokeCircle({310, 90}, 38, 3, blue);
        c.drawCurve({{282, 104}, {300, 74}, {316, 104}, {338, 70}}, 8, pale);
        c.drawText("Harbour Lane", {26, 92}, 31, pale, {.bold = true});
        c.drawText("MUSIC ROOMS", {28, 116}, 15, blue, {.letterSpacing = 0.12f});
        c.drawText("LESSONS",
                   {200, 196},
                   74,
                   blue,
                   {.align = TextAlign::Centre, .bold = true, .outline = 2.f, .outlineColour = pale});
        c.drawText("Rock, Pop, Fusion, Funk, Blues",
                   {200, 228}, 21, pale, {.align = TextAlign::Centre, .bold = true});
        c.drawText("ALL AGES AND LEVELS",
                   {200, 272}, 27, red, {.align = TextAlign::Centre, .bold = true});
        c.fillRect({24, 290, 352, 3}, red);

        auto y = 322.f;
        for (const auto* line: {"guitar and electric bass",
                                "drums and percussion",
                                "piano, keys and synths",
                                "singing and harmony",
                                "ear training, theory",
                                "band workshop every week",
                                "home recording basics",
                                "first lesson is free"})
        {
            c.fillCircle({36, y - 6}, 3, blue);
            c.drawText(line, {50, y}, 20, hex(0xc9ced2));
            y += 31.f;
        }

        // A guitar's neck across the foot, and the slips to tear off.
        c.drawLine({-10, 690}, {410, 560}, 34, hex(0x3b2a20));
        for (int i = 0; i < 5; ++i)
            c.drawLine({-10, 678.f + 6.f * static_cast<float>(i)},
                       {410, 548.f + 6.f * static_cast<float>(i)},
                       1.2f,
                       hex(0xb9b3a4));
        c.drawText("call 555 0142",
                   {200, 728}, 30, pale, {.align = TextAlign::Centre, .bold = true});
        c.addGrain();

        add("LessonPoster",
            makePanel(0.4f, 0.75f),
            printMaterial(b, "LessonPoster", c, 0.45f),
            at(centre),
            leaf);
    }

    // --- things on walls

    void addFabricPanel(const Wall& wall, float from, float to, float low, float high)
    {
        add("FabricPanel",
            Shapes::roundedBox({to - from, high - low, 0.04f}, 0.007f, 3),
            m.panel,
            wall.on((from + to) * 0.5f, (low + high) * 0.5f, 0.02f),
            wall.node);
    }

    void addSocket(const Wall& wall, float along, float y, int count)
    {
        auto w = 0.045f * static_cast<float>(count) + 0.03f;
        auto group = b.group("Socket", wall.on(along, y), wall.node);
        box("Plate", {w, 0.078f, 0.011f}, m.whitePlastic, {0.f, 0.f, 0.0055f}, group);

        for (int i = 0; i < count; ++i)
        {
            auto x = 0.045f * (static_cast<float>(i) - 0.5f * static_cast<float>(count - 1));
            add("Well",
                Shapes::ring(0.0195f, 0.0165f, 24),
                m.creamPlastic,
                at({x, 0.f, 0.0115f}, turnX(90.f)),
                group);

            for (auto hole: {Vec2 {-0.0085f, 0.003f}, Vec2 {0.0085f, 0.003f}, Vec2 {0.f, -0.009f}})
                add("Hole",
                    Shapes::disc(0.0026f, 10),
                    m.blackPlastic,
                    at({x + hole.x, hole.y, 0.0116f}, turnX(90.f)),
                    group);
        }
    }

    void addSofaWallThings()
    {
        // Foam sheets of 0.5 by 0.45 m from z = 1.15 to 3.6, their seams a
        // little open and no two quite alike.
        auto foam = Shapes::FoamSettings {.cell = 0.05f, .depth = 0.042f, .base = 0.012f};
        auto sheet = b.mesh("FoamSheet", Shapes::pyramidFoam({0.488f, 0.447f}, foam), m.foam);
        auto strip = b.mesh("FoamStrip", Shapes::pyramidFoam({0.44f, 0.447f}, foam), m.foam);
        auto panel = b.group("SofaFoam", {}, sofaWall.node);

        for (int row = 0; row < 2; ++row)
        {
            auto y = 1.25f + 0.225f + 0.45f * static_cast<float>(row);
            b.add("Foam", strip, sofaWall.on(1.372f, y, 0.001f), panel);

            for (int i = 0; i < 4; ++i)
            {
                auto wobble = static_cast<float>((i * 7 + row * 5) % 5) - 2.f;
                b.add("Foam",
                      sheet,
                      sofaWall.on(1.845f + 0.4915f * static_cast<float>(i),
                                  y + 0.0006f * wobble,
                                  0.001f + 0.0008f * std::abs(wobble),
                                  turnZ(0.12f * wobble)),
                      panel);
            }
        }

        addCupboards();
        addSocket(sofaWall, 3.65f, 0.95f, 2);

        // The ribbed blue-grey pillar in the corner by the piano.
        auto pillar = b.group("Pillar", sofaWall.on(4.f, 0.f), sofaWall.node);
        box("Core", {0.244f, height, 0.19f}, m.panel, {0.f, height * 0.5f, 0.095f}, pillar, 0.006f);
        auto rib = b.mesh(
            "Rib", Shapes::roundedBox({0.023f, height - 0.004f, 0.02f}, 0.007f, 3), m.panel);

        for (int i = 0; i < 9; ++i)
            b.add("Rib",
                  rib,
                  at({0.0275f * (static_cast<float>(i) - 4.f), height * 0.5f, 0.19f}),
                  pillar);

        // The power strip on the cream wall beside it, its lead hanging down.
        auto power = b.group("PowerStrip", sofaWall.on(3.79f, 0.98f), sofaWall.node);
        box("Bar", {0.06f, 0.3f, 0.04f}, m.whitePlastic, {0.f, 0.f, 0.02f}, power, 0.006f);
        box("Switch", {0.022f, 0.028f, 0.006f}, plastic({0.6f, 0.02f, 0.015f}),
            {0.f, 0.115f, 0.042f}, power, 0.002f);

        for (int i = 0; i < 4; ++i)
            add("Outlet",
                Shapes::disc(0.02f, 24),
                m.greyBar,
                at({0.f, 0.065f - 0.057f * static_cast<float>(i), 0.0402f}, turnX(90.f)),
                power);

        box("Plug", {0.034f, 0.034f, 0.045f}, m.blackPlastic, {0.f, 0.008f, 0.062f}, power, 0.008f);
        cable("Lead",
              {{0.f, 0.008f, 0.085f},
               {0.01f, -0.08f, 0.1f},
               {0.025f, -0.4f, 0.05f},
               {0.06f, -0.75f, 0.04f},
               {0.1f, -0.955f, 0.09f},
               {0.05f, -0.97f, 0.3f}},
              0.004f,
              m.rubber,
              power);
    }

    void addCupboards()
    {
        // Two tall doors above two shorter ones, z 0.5 to 1.2.
        auto tall = b.group("TallCupboard", on(0.f, 0.f, 0.85f, towardsWindowWall), parts.root);
        constexpr auto w = 0.7f;
        constexpr auto d = 0.5f;
        constexpr auto h = 2.1f;
        box("Carcass", {w, h - 0.07f, d - 0.022f}, m.birchUp,
            {0.f, 0.07f + (h - 0.07f) * 0.5f, (d - 0.022f) * 0.5f}, tall);
        box("Plinth", {w - 0.02f, 0.07f, d - 0.06f}, m.blackPlastic,
            {0.f, 0.035f, (d - 0.06f) * 0.5f}, tall);

        auto handle = b.mesh("CupboardBow", bowHandle(0.11f, 0.03f, 0.0045f), m.chrome);

        for (auto side: {-1.f, 1.f})
            for (auto isUpper: {false, true})
            {
                auto low = isUpper ? 0.83f : 0.075f;
                auto high = isUpper ? h - 0.003f : 0.826f;
                box("Door",
                    {w * 0.5f - 0.004f, high - low, 0.019f},
                    m.birchUp,
                    {side * w * 0.25f, (low + high) * 0.5f, d - 0.0105f},
                    tall,
                    0.0018f);
                b.add("Handle",
                      handle,
                      at({side * 0.045f, isUpper ? low + 0.14f : high - 0.14f, d - 0.001f}),
                      tall);
            }

        // The low counter with drawers beside it, pale ledge on top. The drawers
        // are shallow: behind them it is open towards the sofa (shot 115).
        auto counter = b.group("Counter", on(0.f, 0.f, 1.35f, towardsWindowWall), parts.root);
        constexpr auto cw = 0.33f;
        constexpr auto drawers = 0.13f;
        box("Carcass", {cw, 0.65f, drawers}, m.birchUp,
            {0.f, 0.395f, d - 0.022f - drawers * 0.5f}, counter);
        box("Plinth", {cw - 0.02f, 0.07f, drawers - 0.038f}, m.blackPlastic,
            {0.f, 0.035f, d - 0.06f - (drawers - 0.038f) * 0.5f}, counter);
        box("WallPost", {cw, 0.72f, 0.03f}, m.birchUp, {0.f, 0.36f, 0.015f}, counter);
        box("Top", {0.35f, 0.028f, d + 0.015f}, m.birchAlong, {0.f, 0.736f, (d + 0.015f) * 0.5f},
            counter, 0.005f);
        addUnderCounter(counter);

        for (int i = 0; i < 4; ++i)
        {
            auto y = 0.075f + 0.16125f * (static_cast<float>(i) + 0.5f);
            box("Drawer", {cw - 0.004f, 0.158f, 0.019f}, m.birchAlong, {0.f, y, d - 0.0105f},
                counter, 0.0018f);
            b.add("Handle", handle, at({0.f, y + 0.02f, d - 0.001f}, turnZ(90.f)), counter);
        }

        if (options.cupboardSide)
            addCupboardSide();
    }

    // What is kept in the open gap: a dark box with coloured things on it.
    void addUnderCounter(NodeHandle counter)
    {
        auto kept = b.group("UnderCounter", at({0.f, 0.f, 0.16f}), counter);
        box("Box", {0.28f, 0.46f, 0.2f}, m.blackPlastic, {0.f, 0.23f, 0.f}, kept, 0.008f);
        add("YellowBag",
            Shapes::cushion({0.15f, 0.15f, 0.12f}, {.edge = 0.04f, .puff = 0.01f}),
            plastic({0.42f, 0.4f, 0.02f}),
            at({-0.04f, 0.535f, 0.03f}, turnY(14.f)),
            kept);
        box("RedTin", {0.08f, 0.11f, 0.08f}, plastic({0.5f, 0.03f, 0.03f}),
            {-0.09f, 0.516f, -0.07f}, kept, 0.006f);
    }

    // The side of a deep cupboard at the sofa's end, a metre into the room: all
    // that the guitarist's shots see of it.
    void addCupboardSide()
    {
        constexpr auto reach = 1.f;
        constexpr auto high = 2.1f;
        constexpr auto front = 0.019f;
        auto side = b.group("CupboardSide", on(0.f, 0.f, 1.611f), parts.root);
        parts.cupboardSide = side;
        box("Side", {reach - front - 0.002f, high, 0.042f}, m.birchUp,
            {(reach - front - 0.002f) * 0.5f, high * 0.5f, 0.f}, side, 0.002f);
        box("DoorEdge", {front, high - 0.075f, 0.042f}, m.birchUp,
            {reach - front * 0.5f, 0.075f + (high - 0.075f) * 0.5f, 0.f}, side, 0.0018f);
    }

    void addPianoWallThings()
    {
        // The grey-blue boards that fill the wall under the window.
        addFabricPanel(pianoWall, 1.88f, 2.92f, 0.08f, 0.9f);
        addFabricPanel(pianoWall, 1.88f, 2.92f, 0.906f, 1.185f);

        // A sepia print in a gilded wood frame.
        auto c = Canvas {900, 1300, 2.f}; // 450 x 650
        c.clear(hex(0xcdb58a));
        c.fillRect({0, 0, 450, 650},
                   Paint::linear({0, 0}, {0, 650}, hex(0xe0cda4), hex(0xa98a5a)));
        c.fillCircle({300, 170}, 64, Paint::radial({300, 170}, 64, hex(0xf2e6c6), hex(0xdcc798)));
        c.fillPolygon({{0, 330}, {90, 250}, {170, 310}, {260, 230}, {360, 320}, {450, 270}, {450, 420}, {0, 420}},
                      hex(0xa88b5e));
        c.fillPolygon({{0, 400}, {450, 372}, {450, 520}, {0, 520}}, hex(0x8b6d43));

        // An old quayside: masts, houses, their reflections.
        for (int i = 0; i < 7; ++i)
        {
            auto x = 22.f + 62.f * static_cast<float>(i);
            auto tall = 74.f + static_cast<float>((i * 37) % 48);
            c.fillRect({x, 404.f - tall, 50, tall}, hex(i % 2 == 0 ? 0x6e5230 : 0x7d6039));
            c.fillPolygon({{x - 4, 404.f - tall}, {x + 25, 376.f - tall}, {x + 54, 404.f - tall}},
                          hex(0x533b20));

            for (int j = 0; j < 4; ++j)
                c.fillRect({x + 9.f + 21.f * static_cast<float>(j % 2),
                            416.f - tall + 26.f * static_cast<float>(j / 2),
                            10,
                            14},
                           hex(0xd9c08d));
        }

        for (auto x: {96.f, 214.f, 332.f})
        {
            c.fillCurve({{x - 54, 462}, {x + 56, 458}, {x + 34, 488}, {x - 36, 490}}, hex(0x3f2c17));
            c.drawLine({x, 462}, {x + 3, 300}, 4, hex(0x3f2c17));
            c.fillPolygon({{x + 6, 310}, {x + 50, 440}, {x + 6, 444}}, hex(0xdac596));
        }

        c.drawText("THE OLD HARBOUR",
                   {225, 578}, 32, hex(0x47321b),
                   {.align = TextAlign::Centre, .bold = true, .letterSpacing = 0.08f});
        c.drawText("evening concerts by the water",
                   {225, 610}, 19, hex(0x47321b), {.align = TextAlign::Centre, .italic = true});
        c.addGrain({.speckle = 0.08f, .blotches = 0.12f});

        auto gilt = Materials::lacqueredWood(
            b, {.tone = Materials::WoodTone::Oak, .grain = Materials::Grain::AlongU, .stain = {1.f, 0.78f, 0.42f}});
        auto picture = b.group("SepiaPoster", pianoWall.on(0.45f, 1.75f), pianoWall.node);
        add("Print", makePanel(0.45f, 0.65f), printMaterial(b, "SepiaPrint", c, 0.35f),
            at({0.f, 0.f, 0.006f}), picture);
        add("Frame", Shapes::frame({0.5f, 0.7f}, 0.03f, 0.022f, 0.005f), b.material(gilt),
            at({0.f, 0.f, 0.011f}), picture);

        addSocket(pianoWall, 3.1f, 0.95f, 3);
    }

    // --- cooler, crate

    void addWaterCooler()
    {
        auto g = b.group("WaterCooler", on(0.f, 0.f, 0.25f, towardsWindowWall), parts.root);

        // It stands on a birch cabinet.
        constexpr auto shelfHeight = 0.46f;
        box("Cabinet", {0.42f, shelfHeight - 0.026f, 0.4f}, m.birchUp,
            {0.f, (shelfHeight - 0.026f) * 0.5f, 0.2f}, g);
        box("CabinetTop", {0.45f, 0.026f, 0.43f}, m.birchAlong, {0.f, shelfHeight - 0.013f, 0.215f},
            g, 0.005f);

        auto white = b.material(Materials::glossyPlastic(b, {0.78f, 0.79f, 0.79f}));
        auto body = b.group("Body", at({0.03f, shelfHeight, 0.2f}), g);
        box("Foot", {0.3f, 0.09f, 0.32f}, white, {0.f, 0.05f, 0.f}, body, 0.022f);
        box("Back", {0.3f, 0.36f, 0.2f}, white, {0.f, 0.24f, -0.06f}, body, 0.02f);

        for (auto side: {-1.f, 1.f})
            box("Cheek", {0.028f, 0.33f, 0.3f}, white, {side * 0.136f, 0.24f, -0.005f}, body, 0.012f);

        box("Head", {0.304f, 0.16f, 0.325f}, white, {0.f, 0.37f, 0.f}, body, 0.026f);
        box("Tray", {0.22f, 0.012f, 0.12f}, m.greyBar, {0.f, 0.099f, 0.085f}, body);
        auto slat = b.mesh("TraySlat", Shapes::roundedBox({0.2f, 0.004f, 0.005f}, 0.0015f, 1), m.whitePlastic);

        for (int i = 0; i < 8; ++i)
            b.add("Slat", slat, at({0.f, 0.107f, 0.036f + 0.014f * static_cast<float>(i)}), body);

        auto red = plastic({0.62f, 0.025f, 0.015f});
        auto cold = plastic({0.05f, 0.2f, 0.6f});

        for (auto side: {-1.f, 1.f})
        {
            auto x = side * 0.055f;
            add("Spout", Shapes::frustum(0.011f, 0.015f, 0.05f, {.edge = 0.003f, .segments = 20}),
                white, at({x, 0.19f, 0.09f}), body);
            box("SpoutArm", {0.026f, 0.026f, 0.08f}, white, {x, 0.236f, 0.07f}, body, 0.008f);
            add("Tap", Shapes::roundedBox({0.036f, 0.013f, 0.06f}, 0.005f, 3), side < 0.f ? red : cold,
                at({x, 0.257f, 0.118f}, turnX(24.f)), body);
        }

        add("Spot", Shapes::disc(0.013f, 24), red, at({-0.055f, 0.17f, 0.0415f}, turnX(90.f)), body);

        auto label = Canvas {512, 256};
        label.clear(hex(0xf2f5f6));
        label.fillCurve({{70, 150}, {150, 60}, {300, 70}, {210, 110}, {190, 180}}, hex(0x2c7fc4));
        label.fillCurve({{190, 180}, {230, 110}, {330, 80}, {300, 150}}, hex(0x79bfe6));
        label.drawText("clearwell", {256, 226}, 58, hex(0x1d4f86), {.align = TextAlign::Centre, .bold = true});
        add("Label", makePanel(0.085f, 0.0425f), printMaterial(b, "CoolerLabel", label, 0.4f),
            at({0.05f, 0.375f, 0.1632f}), body);

        // The upturned bottle, half in its collar.
        auto water = Materials::clearGlass(b);
        water.name = "WaterBottle";
        water.baseColourFactor = {0.42f, 0.66f, 0.82f, 1.f};
        auto profile = Vector<Shapes::ProfilePoint> {{0.f, 0.f}, {0.03f, 0.f}, {0.034f, 0.03f}, {0.11f, 0.075f},
                                                     {0.132f, 0.1f}};
        for (int i = 0; i < 4; ++i)
        {
            auto y = 0.13f + 0.062f * static_cast<float>(i);
            profile.push_back({0.134f, y});
            profile.push_back({0.127f, y + 0.012f});
            profile.push_back({0.134f, y + 0.024f});
        }
        profile.push_back({0.134f, 0.385f});
        profile.push_back({0.115f, 0.41f});
        profile.push_back({0.f, 0.405f});
        add("Bottle", Shapes::lathe(profile, {.segments = 64, .edge = 0.005f}), b.material(water),
            at({0.f, 0.43f, -0.005f}), body);
        add("Collar", Shapes::tube(0.118f, 0.012f, 0.03f, {.edge = 0.004f}), white,
            at({0.f, 0.44f, -0.005f}), body);

        // Cups in their tube, on the side of the entrance wall.
        auto cups = b.group("Cups", at({-0.155f, shelfHeight + 0.24f, 0.22f}), g);
        auto cup = b.mesh("Cup",
                          Shapes::tube(0.034f, 0.0015f, 0.012f, {.edge = 0.0005f, .segments = 28}),
                          m.whitePlastic);
        for (int i = 0; i < 22; ++i)
            b.add("Cup", cup, at({0.f, 0.014f * static_cast<float>(i), 0.f}), cups);
        add("Holder", Shapes::tube(0.041f, 0.003f, 0.09f, {.edge = 0.001f}), white, at({0.f, 0.16f, 0.f}),
            cups);
        add("Tube", Shapes::tube(0.038f, 0.0015f, 0.3f), m.glass, at({0.f, 0.05f, 0.f}), cups);

        // The bottle of something amber.
        auto amber = Materials::clearGlass(b);
        amber.name = "AmberBottle";
        amber.baseColourFactor = {0.75f, 0.32f, 0.04f, 1.f};
        auto bottle = b.group("AmberBottle", at({-0.165f, shelfHeight, 0.35f}), g);
        add("Glass",
            Shapes::lathe({{0.f, 0.f}, {0.03f, 0.f}, {0.03f, 0.13f}, {0.013f, 0.17f}, {0.013f, 0.2f}, {0.f, 0.2f}},
                          {.segments = 32, .edge = 0.005f}),
            b.material(amber), {}, bottle);
        add("Cap", Shapes::frustum(0.0155f, 0.0155f, 0.028f, {.edge = 0.002f, .segments = 24}),
            plastic({0.02f, 0.3f, 0.06f}), at({0.f, 0.195f, 0.f}), bottle);
    }

    // Upright bars between two rims, wider at the top: baskets and trays.
    void addSlattedBasket(const Vec3& size, float bar, MaterialHandle material, NodeHandle parent)
    {
        auto pieces = Vector<Primitive> {};
        auto put = [&](const Vec3& s, const Vec3& centre)
        { pieces.push_back(Shapes::transformed(Shapes::chamferedBox(s, bar * 0.2f), at(centre))); };

        for (auto y: {bar, size.y * 0.5f, size.y - bar * 0.5f})
            for (auto side: {-1.f, 1.f})
            {
                put({size.x, bar * 1.1f, bar}, {0.f, y, side * size.z * 0.5f});
                put({bar, bar * 1.1f, size.z}, {side * size.x * 0.5f, y, 0.f});
            }

        put({size.x, bar * 0.6f, size.z}, {0.f, bar * 0.3f, 0.f});
        auto step = bar * 2.4f;
        auto countX = static_cast<int>(size.x / step);
        auto countZ = static_cast<int>(size.z / step);

        for (int i = 0; i <= countX; ++i)
            for (auto side: {-1.f, 1.f})
                put({bar, size.y - bar, bar * 0.7f},
                    {size.x * (static_cast<float>(i) / static_cast<float>(countX) - 0.5f),
                     size.y * 0.5f, side * size.z * 0.5f});

        for (int i = 1; i < countZ; ++i)
            for (auto side: {-1.f, 1.f})
                put({bar * 0.7f, size.y - bar, bar},
                    {side * size.x * 0.5f, size.y * 0.5f,
                     size.z * (static_cast<float>(i) / static_cast<float>(countZ) - 0.5f)});

        add("Slats", Shapes::merged(pieces), material, {}, parent);
    }

    // Woven willow: canes that pass in front of and behind upright stakes.
    void addWickerBasket(const Vec2& size, float tall, MaterialHandle material, NodeHandle parent)
    {
        constexpr auto pi = 3.14159265f;
        constexpr auto stakes = 26;
        constexpr auto rings = 11;
        auto pieces = Vector<Primitive> {};
        auto rim = [&](float angle, float grow, float y)
        {
            auto c = std::cos(angle);
            auto s = std::sin(angle);

            // Between an ellipse and a rectangle.
            auto k = std::pow(std::pow(std::abs(c), 3.5f) + std::pow(std::abs(s), 3.5f), -1.f / 3.5f);
            return Vec3 {c * k * size.x * 0.5f * grow, y, s * k * size.y * 0.5f * grow};
        };
        auto settings = Shapes::SweepSettings {.smooth = false, .closed = true, .around = 6};

        for (int r = 0; r < rings; ++r)
        {
            auto share = (static_cast<float>(r) + 0.5f) / static_cast<float>(rings);
            auto path = Vector<Vec3> {};

            for (int i = 0; i < stakes * 6; ++i)
            {
                auto turn = static_cast<float>(i) / static_cast<float>(stakes * 6);
                auto wave = std::sin(turn * pi * static_cast<float>(stakes) + (r % 2 == 0 ? 0.f : pi));
                path.push_back(rim(turn * 2.f * pi, 0.86f + 0.14f * share + 0.018f * wave, share * tall));
            }
            pieces.push_back(Shapes::sweep(path, tall / static_cast<float>(rings) * 0.52f, settings));
        }

        auto lip = Vector<Vec3> {};
        for (int i = 0; i < 72; ++i)
            lip.push_back(rim(static_cast<float>(i) / 72.f * 2.f * pi, 1.01f, tall));
        pieces.push_back(Shapes::sweep(lip, 0.006f, settings));
        pieces.push_back(Shapes::transformed(Shapes::roundedBox({size.x * 0.76f, 0.006f, size.y * 0.76f}, 0.002f, 1),
                                             at({0.f, 0.004f, 0.f})));

        for (auto side: {-1.f, 1.f})
            pieces.push_back(Shapes::sweep({{side * size.x * 0.5f, tall, -0.035f},
                                            {side * size.x * 0.53f, tall + 0.035f, 0.f},
                                            {side * size.x * 0.5f, tall, 0.035f}},
                                           0.005f,
                                           {.around = 8}));

        add("Wicker", Shapes::merged(pieces), material, {}, parent);
    }

    void addCrate()
    {
        // 8 cm further from the wall than in the bible, where the pillar would
        // stand in it.
        auto g = b.group("Crate", on(0.38f, 0.f, 3.785f, towardsWindowWall), parts.root);
        parts.crate = g;
        box("Base", {0.4f, 0.24f, 0.34f}, m.blackPlastic, {0.f, 0.12f, 0.f}, g, 0.008f);
        auto crate = b.group("Tray", at({0.f, 0.242f, 0.f}), g);
        constexpr auto w = 0.4f;
        constexpr auto d = 0.3f;
        constexpr auto h = 0.35f;
        constexpr auto t = 0.006f;
        box("Bottom", {w - 0.03f, t, d - 0.03f}, m.whitePlastic, {0.f, t * 0.5f, 0.f}, crate, 0.002f);

        for (auto side: {-1.f, 1.f})
        {
            box("Long", {w - 0.01f, h, t}, m.whitePlastic, {0.f, h * 0.5f, side * (d * 0.5f - 0.01f)},
                crate, 0.002f);
            box("Short", {t, h, d - 0.02f}, m.whitePlastic, {side * (w * 0.5f - 0.01f), h * 0.5f, 0.f},
                crate, 0.002f);
        }
        add("Rim", Shapes::frame({w + 0.012f, d + 0.012f}, 0.022f, 0.016f, 0.004f), m.whitePlastic,
            at({0.f, h - 0.006f, 0.f}, turnX(-90.f)), crate);

        // Cables heaped to the brim, and a few that spill over.
        for (int i = 0; i < 7; ++i)
        {
            auto k = static_cast<float>(i);
            auto path = Vector<Vec3> {};
            for (int j = 0; j < 16; ++j)
            {
                auto a = static_cast<float>(j) * 0.95f + k;
                path.push_back({0.12f * std::cos(a) + 0.03f * std::sin(k * 2.f),
                                0.29f + 0.045f * std::sin(a * 0.7f + k * 1.3f) + 0.006f * k,
                                0.085f * std::sin(a * 1.07f) + 0.015f * std::cos(k)});
            }
            cable("Tangle", path, 0.0036f, i % 4 == 3 ? m.greyBar : m.rubber, crate);
        }
        cable("Spill",
              {{0.05f, 0.33f, 0.05f}, {0.07f, 0.375f, 0.13f}, {0.08f, 0.3f, 0.17f}, {0.09f, 0.02f, 0.18f},
               {0.14f, -0.225f, 0.24f}, {0.3f, -0.237f, 0.3f}, {0.34f, -0.237f, 0.5f}},
              0.0035f, m.rubber, crate);

        parts.greenBasket =
            b.group("GreenBasket", on(0.385f, 0.6f, 3.785f, towardsWindowWall + 3.f), parts.root);
        addWickerBasket({0.32f, 0.21f}, 0.11f, plastic({0.02f, 0.14f, 0.09f}), parts.greenBasket);
    }

    // --- rack and desk

    void addRack()
    {
        auto g = b.group("Rack", on(2.35f, 0.f, 4.3f), parts.root);
        constexpr auto w = 0.9f;
        constexpr auto d = 0.5f;
        constexpr auto h = 0.75f;
        box("Shelf", {w, 0.034f, d}, m.blackPlastic, {0.f, h - 0.017f, 0.f}, g, 0.006f);

        for (auto side: {-1.f, 1.f})
            box("Side", {0.024f, h - 0.034f, d - 0.04f}, m.blackPlastic,
                {side * (w * 0.5f - 0.03f), (h - 0.034f) * 0.5f, 0.f}, g);

        auto front = d * 0.5f - 0.05f;
        auto rail = b.mesh("RackRail", Shapes::roundedBox({0.02f, 0.62f, 0.02f}, 0.002f, 1), m.blackMetal);
        for (auto side: {-1.f, 1.f})
            b.add("Rail", rail, at({side * 0.237f, 0.36f, front - 0.015f}), g);

        auto knob = b.mesh("RackKnob",
                           Shapes::lathe({{0.f, 0.f}, {0.0085f, 0.f}, {0.007f, 0.014f}, {0.f, 0.014f}},
                                         {.segments = 20, .edge = 0.0012f}),
                           m.blackPlastic);
        auto screw = b.mesh("RackScrew", Shapes::frustum(0.004f, 0.003f, 0.002f, {.segments = 12}), m.chrome);
        auto socket = b.mesh("RackSocket", Shapes::ring(0.011f, 0.006f, 20), m.chrome);
        auto plug = b.mesh("RackPlug", Shapes::frustum(0.0085f, 0.007f, 0.045f, {.edge = 0.002f, .segments = 16}),
                           m.blackMetal);
        auto line = b.mesh("RackMark", Shapes::roundedBox({0.0015f, 0.007f, 0.001f}, 0.0004f, 1), m.whitePlastic);
        auto redLight = b.mesh("RackLightRed", makeSphere(0.0028f, 10), glowing("LedRed", {1.f, 0.08f, 0.04f}, 6.f));
        auto greenLight =
            b.mesh("RackLightGreen", makeSphere(0.0028f, 10), glowing("LedGreen", {0.15f, 1.f, 0.2f}, 4.f));
        auto blueFace = b.material(Materials::powderCoat(b, {0.045f, 0.07f, 0.13f}));

        struct Unit
        {
            int height = 1;
            int knobs = 0;
            int sockets = 0;
            bool isBlue = false;
        };
        auto units = Vector<Unit> {{2, 8, 0, false}, {1, 12, 0, true}, {2, 0, 8, true}, {1, 6, 0, false},
                                   {2, 9, 0, false}, {3, 0, 8, false}, {1, 10, 0, false}};
        constexpr auto unitHeight = 0.04445f;
        auto top = 0.68f;

        for (int u = 0; u < static_cast<int>(units.size()); ++u)
        {
            const auto& unit = units[u];
            auto uh = unitHeight * static_cast<float>(unit.height);
            auto y = top - uh * 0.5f;
            top -= uh + 0.001f;
            box("UnitFace", {0.482f, uh - 0.001f, 0.004f}, unit.isBlue ? blueFace : m.blackPlastic,
                {0.f, y, front}, g, 0.001f);
            box("UnitCase", {0.44f, uh - 0.004f, 0.3f}, m.blackPlastic, {0.f, y, front - 0.153f}, g, 0.001f);

            for (auto side: {-1.f, 1.f})
                b.add("Screw", screw, at({side * 0.232f, y, front + 0.002f}, turnX(90.f)), g);

            for (int i = 0; i < unit.knobs; ++i)
            {
                auto x = -0.19f + 0.36f * static_cast<float>(i) / static_cast<float>(unit.knobs);
                auto turn = static_cast<float>((i * 53 + u * 31) % 270) - 135.f;
                b.add("Knob", knob, at({x, y, front + 0.002f}, turnX(90.f)), g);
                b.add("Mark", line,
                      at(Vec3 {x, y, front + 0.0163f} + turnZ(turn) * Vec3 {0.f, 0.004f, 0.f}, turnZ(turn)), g);
            }

            for (int i = 0; i < 3; ++i)
                b.add("Light", (i + u) % 3 == 0 ? redLight : greenLight,
                      at({0.185f + 0.013f * static_cast<float>(i), y + (unit.knobs > 0 ? 0.f : uh * 0.3f),
                          front + 0.003f}),
                      g);

            for (int i = 0; i < unit.sockets; ++i)
            {
                auto x = -0.195f + 0.05f * static_cast<float>(i);
                b.add("Socket", socket, at({x, y, front + 0.0025f}, turnX(90.f)), g);

                if ((i + u) % 4 == 3)
                    continue;

                b.add("Plug", plug, at({x, y, front + 0.002f}, turnX(90.f)), g);
                auto sway = 0.02f * std::sin(static_cast<float>(i * 5 + u));
                cable("Patch",
                      {{x, y, front + 0.045f},
                       {x + sway * 0.3f, y - 0.02f, front + 0.085f},
                       {x + sway, y * 0.55f, front + 0.075f + 0.01f * static_cast<float>(i % 3)},
                       {x + sway * 2.f, 0.02f, front + 0.05f},
                       {0.1f + x * 0.4f, 0.006f, front - 0.03f}},
                      0.003f, m.rubber, g);
            }
        }

        // Papers left on the shelf.
        for (int i = 0; i < 3; ++i)
        {
            auto k = static_cast<float>(i);
            add("Paper", Shapes::roundedBox({0.21f, 0.0012f, 0.297f}, 0.0004f, 1), m.whitePlastic,
                at({0.2f + 0.02f * k, h + 0.001f + 0.0014f * k, 0.03f}, turnY(8.f * k - 20.f)), g);
        }
    }

    void addDesk()
    {
        // Its user looks at the window wall: x 2.9 to 3.6, z 2.65 to 4.25.
        auto g = b.group("Desk", on(3.25f, 0.f, 3.45f, towardsSofaWall), parts.root);
        constexpr auto w = 1.6f;
        constexpr auto d = 0.7f;
        constexpr auto h = 0.74f;
        box("Top", {w, 0.028f, d}, m.birchAlong, {0.f, h - 0.014f, 0.f}, g, 0.005f);

        for (auto x: {-w * 0.5f + 0.03f, 0.35f, w * 0.5f - 0.03f})
            box("Leg", {0.025f, h - 0.03f, d - 0.06f}, m.birchUp, {x, (h - 0.03f) * 0.5f, -0.01f}, g);

        box("Back", {w - 0.08f, 0.36f, 0.018f}, m.birchAlong, {0.f, 0.52f, -d * 0.5f + 0.06f}, g);

        // The keyboard's shelf, pulled out towards the user.
        parts.keyboardTray = b.group("KeyboardTray", at({-0.215f, 0.63f, 0.24f}), g);
        box("Board", {1.02f, 0.018f, 0.42f}, m.birchAlong, {}, parts.keyboardTray, 0.003f);
        box("Lip", {1.02f, 0.045f, 0.018f}, m.birchAlong, {0.f, 0.006f, 0.215f}, parts.keyboardTray, 0.004f);

        for (auto side: {-1.f, 1.f})
            box("Runner", {0.012f, 0.035f, 0.4f}, m.chrome, {side * 0.518f, 0.01f, -0.06f},
                parts.keyboardTray, 0.002f);

        addComputerKeyboard(b.group("ComputerKeyboard", at({0.05f, 0.009f, 0.07f}, turnY(-3.f)),
                                    parts.keyboardTray));

        auto mouse = b.group("Mouse", at({0.36f, 0.009f, 0.06f}, turnY(10.f)), parts.keyboardTray);
        add("Shell", Shapes::blob({0.06f, 0.034f, 0.108f}, {.boxiness = 0.3f, .detail = 12}), m.whitePlastic,
            at({0.f, 0.012f, 0.f}), mouse);

        // The computer under the far end.
        box("Computer", {0.19f, 0.43f, 0.45f}, m.blackGloss, {0.56f, 0.225f, -0.03f}, g, 0.006f);
    }

    void addComputerKeyboard(NodeHandle parent)
    {
        box("Tray", {0.43f, 0.006f, 0.12f}, b.material(Materials::brushedAluminium(b)), {0.f, 0.006f, 0.f},
            parent, 0.002f);
        auto keys = Vector<Primitive> {};
        for (int row = 0; row < 6; ++row)
            for (int i = 0; i < 21; ++i)
            {
                auto isSpace = row == 0 && i >= 4 && i <= 8;
                if (isSpace && i != 6)
                    continue;

                auto size = Vec3 {isSpace ? 0.096f : 0.0165f, 0.005f, row == 5 ? 0.0095f : 0.0165f};
                auto z = 0.048f - 0.0192f * static_cast<float>(row) + (row == 5 ? -0.0005f : 0.f);
                keys.push_back(Shapes::transformed(Shapes::chamferedBox(size, 0.001f),
                                                   at({-0.198f + 0.0198f * static_cast<float>(i), 0.0105f, z})));
            }
        add("Keys", Shapes::merged(keys), m.whitePlastic, {}, parent);
    }

    static Canvas editorPicture(bool isMixer)
    {
        auto c = Canvas {1680, 1050, 1.f};
        c.clear(hex(0xf4f7fa));
        c.fillRect({0, 0, 1680, 26}, hex(0xc9dbf2));
        c.drawText(isMixer ? "Mixer - Session 4" : "Untitled Session - Edit", {14, 19}, 15, hex(0x24364d));
        c.fillRect({0, 26, 1680, 66}, Paint::linear({0, 26}, {0, 92}, hex(0x3a4a60), hex(0x223044)));

        for (int i = 0; i < 26; ++i)
            c.fillRoundedRect({16.f + 38.f * static_cast<float>(i), 42, 30, 32}, 5,
                              hex(i % 5 == 2 ? 0x59a5e8 : 0x8b9cb2));

        c.fillRoundedRect({1080, 36, 300, 46}, 6, hex(0x0d151f));
        c.drawText("00:02:34.180", {1230, 60}, 32, hex(0x9fe3ff),
                   {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
        c.fillRect({0, 92, 1680, 24}, hex(0xdfe7ef));

        for (int i = 0; i < 48; ++i)
            c.fillRect({230.f + 30.f * static_cast<float>(i), i % 4 == 0 ? 98.f : 107.f, 1.5f,
                        i % 4 == 0 ? 18.f : 9.f},
                       hex(0x8193a5));

        for (int track = 0; track < 9; ++track)
        {
            auto y = 120.f + 88.f * static_cast<float>(track);
            c.fillRect({0, y, 222, 84}, hex(track % 2 == 0 ? 0x9fc3ec : 0xb4d2f2));
            c.fillRoundedRect({12, y + 12, 90, 20}, 4, hex(0xf6fafd));
            c.drawText("Audio " + std::to_string(track + 1), {18, y + 27}, 14, hex(0x23384f));
            c.fillCircle({150, y + 22}, 8, hex(track == 2 ? 0xe4473a : 0x6d87a5));
            c.fillCircle({176, y + 22}, 8, hex(0x6d87a5));
            c.fillRect({12, y + 54, 180, 6}, hex(0x6f8fb3));
            c.fillRect({12, y + 54, 60.f + static_cast<float>((track * 41) % 100), 6}, hex(0x2c74c9));
            c.fillRect({222, y + 84, 1458, 1.5f}, hex(0xd5dde6));

            if (track > 6)
                continue;

            auto x = 232.f + static_cast<float>((track * 97) % 260);
            auto wide = 520.f + static_cast<float>((track * 211) % 700);
            c.fillRect({x, y + 5, wide, 74}, hex(0xe3eefb));
            c.strokeRect({x, y + 5, wide, 74}, 1.5f, hex(0x9db9d8));

            for (auto p = x + 4.f; p < x + wide - 4.f; p += 4.f)
            {
                auto loud = 5.f + 24.f * std::abs(std::sin(p * 0.031f + static_cast<float>(track)))
                                      * std::abs(std::sin(p * 0.37f + static_cast<float>(track) * 2.f));
                c.fillRect({p, y + 42.f - loud, 2.f, loud * 2.f}, hex(0x5b8ec4));
            }
        }

        c.fillRect({0, 920, 1680, 130}, hex(0xbfd8f4));
        for (int i = 0; i < 14; ++i)
            c.fillRoundedRect({14.f + 118.f * static_cast<float>(i), 934, 108, 98}, 5, hex(0xe9f2fc));
        c.fillRect({840, 92, 2, 828}, hex(0xd0392d));
        return c;
    }

    NodeHandle addMonitor(const std::string& name, float x, float z, float yaw, MaterialHandle screen)
    {
        auto g = b.group(name, on(x, 0.74f, z, yaw), parts.root);
        add("Foot",
            Shapes::transformed(
                Shapes::lathe({{0.f, 0.f}, {0.108f, 0.f}, {0.108f, 0.006f}, {0.08f, 0.013f}, {0.f, 0.016f}},
                              {.segments = 48, .edge = 0.002f}),
                TRS {.scale = {1.25f, 1.f, 0.9f}}),
            m.blackGloss, {}, g);
        box("Neck", {0.06f, 0.09f, 0.022f}, m.blackGloss, {0.f, 0.055f, -0.02f}, g, 0.008f);

        auto head = b.group("Head", at({0.f, 0.255f, 0.f}, turnX(-4.f)), g);
        box("Back", {0.5f, 0.31f, 0.035f}, m.blackPlastic, {0.f, 0.f, -0.026f}, head, 0.012f);
        add("Bezel", Shapes::frame({0.52f, 0.33f}, 0.023f, 0.024f, 0.004f), m.blackGloss, {}, head);
        box("Pane", {0.485f, 0.295f, 0.01f}, m.blackPlastic, {0.f, 0.f, -0.004f}, head, 0.001f);
        add("Screen", makePanel(0.476f, 0.286f), screen, at({0.f, 0.f, 0.0035f}), head);
        add("PowerLight", makeSphere(0.0016f, 8), powerBlue, at({0.225f, -0.154f, 0.012f}), head);
        cable("Lead",
              {{0.02f, 0.18f, -0.045f}, {0.03f, 0.08f, -0.09f}, {0.06f, 0.008f, -0.12f},
               {0.12f, 0.006f, -0.15f}, {0.14f, -0.12f, -0.23f}},
              0.0035f, m.rubber, g);
        return g;
    }

    void addSpeaker(const TRS& placement)
    {
        auto g = b.group("Speaker", placement, parts.root);
        box("Stand", {0.17f, 0.085f, 0.2f}, m.birchAlong, {0.f, 0.0425f, 0.f}, g);
        auto cabinet = b.group("Cabinet", at({0.f, 0.26f, 0.f}), g);
        box("Case", {0.2f, 0.35f, 0.25f}, m.blackPlastic, {}, cabinet, 0.006f);
        auto facing = [](float y, float out) { return at({0.f, y, 0.125f + out}, turnX(90.f)); };
        add("WooferRim", Shapes::torus(0.076f, 0.0055f, {.around = 12}), m.blackMetal, facing(-0.055f, 0.f), cabinet);
        add("Woofer",
            Shapes::lathe({{0.076f, 0.003f}, {0.066f, 0.007f}, {0.058f, 0.003f}, {0.024f, -0.f + 0.001f}, {0.f, 0.009f}},
                          {.segments = 48}),
            m.rubber, facing(-0.055f, 0.f), cabinet);
        add("TweeterPlate", Shapes::disc(0.045f), m.blackGloss, facing(0.095f, 0.0006f), cabinet);
        add("Tweeter", Shapes::lathe({{0.017f, 0.f}, {0.012f, 0.008f}, {0.f, 0.011f}}, {.segments = 32}),
            m.blackCloth, facing(0.095f, 0.001f), cabinet);
        add("Port", Shapes::disc(0.013f, 24), m.rubber, at({0.07f, -0.15f, 0.1255f}, turnX(90.f)), cabinet);
        add("SpeakerLight", makeSphere(0.002f, 8), powerBlue, at({-0.08f, -0.155f, 0.1255f}), cabinet);
    }

    void addDeskThings()
    {
        powerBlue = glowing("LedBlue", {0.15f, 0.4f, 1.f}, 5.f);
        auto edit = screenMaterial(b, toScreenImage(editorPicture(false), "EditorScreen", 1.15f));
        auto mixer = screenMaterial(b, toScreenImage(editorPicture(true), "MixerScreen", 1.f));
        addMonitor("Monitor", 3.35f, 3.3f, towardsSofaWall + 4.f, edit);
        addMonitor("SecondMonitor", 3.35f, 3.9f, towardsSofaWall - 6.f, mixer);
        addSpeaker(on(3.44f, 0.74f, 2.77f, towardsSofaWall + 8.f));

        constexpr auto top = 0.74f;
        auto basket = b.group("WhiteBasket", on(3.4f, top, 2.98f, towardsSofaWall), parts.root);
        addSlattedBasket({0.12f, 0.075f, 0.17f}, 0.0035f, m.whitePlastic, basket);

        // A blue pot with scissors and pens.
        auto pot = b.group("PenPot", on(3.27f, top, 2.9f), parts.root);
        add("Pot", Shapes::tube(0.036f, 0.003f, 0.095f, {.edge = 0.001f}), plastic({0.03f, 0.13f, 0.4f}), {}, pot);
        add("PotFloor", Shapes::disc(0.034f, 24), m.blackPlastic, at({0.f, 0.01f, 0.f}), pot);
        auto penColours = Vector<Vec3> {{0.7f, 0.5f, 0.03f}, {0.02f, 0.03f, 0.3f}, {0.5f, 0.02f, 0.02f},
                                        {0.7f, 0.7f, 0.68f}, {0.02f, 0.02f, 0.02f}};
        for (int i = 0; i < static_cast<int>(penColours.size()); ++i)
        {
            auto a = 72.f * static_cast<float>(i);
            add("Pen", Shapes::capsule(0.0042f, 0.13f + 0.008f * static_cast<float>(i % 3), 0.0042f, 12),
                plastic(penColours[i]),
                at(turnY(a) * Vec3 {0.012f, 0.012f, 0.f}, turnY(a) * turnZ(-9.f)), pot);
        }
        auto scissors = b.group("Scissors", at({-0.01f, 0.1f, 0.01f}, turnY(35.f) * turnZ(8.f)), pot);
        for (auto side: {-1.f, 1.f})
        {
            add("Loop", Shapes::torus(0.017f, 0.004f, {.segments = 28, .around = 10}), m.blackGloss,
                at({side * 0.02f, 0.052f, 0.f}, turnX(90.f)), scissors);
            box("Blade", {0.009f, 0.11f, 0.002f}, m.chrome, {side * 0.004f, -0.02f, side * 0.0012f}, scissors, 0.0006f);
        }

        // A phone, keys, a clear cup, a blue bag of snacks.
        auto phone = b.group("Phone", on(3.05f, top, 3.42f, towardsSofaWall - 15.f), parts.root);
        box("Case", {0.055f, 0.012f, 0.108f}, m.blackGloss, {0.f, 0.006f, 0.f}, phone, 0.005f);
        box("Glass", {0.045f, 0.001f, 0.064f}, m.greyBar, {0.f, 0.0121f, -0.014f}, phone, 0.0004f);

        auto keys = b.group("Keys", on(3.1f, top, 3.22f), parts.root);
        add("Ring", Shapes::torus(0.014f, 0.0011f, {.segments = 32, .around = 8}), m.chrome, at({0.f, 0.002f, 0.f}), keys);
        for (int i = 0; i < 4; ++i)
            box("Key", {0.05f, 0.002f, 0.009f}, i % 2 == 0 ? m.chrome : m.brass,
                {0.036f, 0.0025f + 0.0015f * static_cast<float>(i), 0.012f * (static_cast<float>(i) - 1.5f)}, keys, 0.0006f);

        add("ClearCup",
            Shapes::lathe({{0.f, 0.f}, {0.023f, 0.f}, {0.033f, 0.082f}, {0.032f, 0.082f}, {0.0215f, 0.0025f}, {0.f, 0.0025f}},
                          {.segments = 40, .edge = 0.0004f}),
            m.glass, on(3.02f, top, 3.02f), parts.root);

        auto snack = Canvas {512, 384};
        snack.clear(hex(0x1746a8));
        snack.fillCurve({{20, 210}, {150, 90}, {380, 110}, {490, 230}, {330, 300}, {120, 310}}, hex(0x2f86e0));
        snack.drawText("CRUNCHO", {256, 220}, 92, hex(0xffffff),
                       {.align = TextAlign::Centre, .bold = true, .italic = true, .outline = 5.f, .outlineColour = hex(0xd63028)});
        snack.drawText("salted corn puffs", {256, 290}, 34, hex(0xf6e36a), {.align = TextAlign::Centre});
        add("SnackBag",
            Shapes::fitUvs(Shapes::sheet(
                0.2f, 0.14f,
                [](float x, float z)
                {
                    auto rim = (1.f - std::pow(std::abs(x) / 0.1f, 4.f)) * (1.f - std::pow(std::abs(z) / 0.07f, 2.f));
                    return 0.006f + std::max(rim, 0.f) * (0.045f + 0.006f * std::sin(x * 90.f + z * 60.f) + 0.004f * std::sin(z * 170.f - x * 40.f));
                },
                {.columns = 48, .rows = 36, .thickness = 0.004f, .flatBack = true})),
            printMaterial(b, "SnackBag", snack, 0.25f),
            at(controlRoomPoint(3.12f, top + 0.003f, 2.8f), turnY(-70.f)), parts.root);

        for (int i = 0; i < 2; ++i)
        {
            auto k = static_cast<float>(i);
            add("Paper", Shapes::roundedBox({0.21f, 0.0012f, 0.297f}, 0.0004f, 1), m.whitePlastic,
                at(controlRoomPoint(3.08f + 0.01f * k, top + 0.001f + 0.0014f * k, 4.02f), turnY(7.f * k - 12.f)), parts.root);
        }
    }

    // --- the corner with the shelf

    void addBag(const TRS& placement, const Vec3& size, MaterialHandle front, NodeHandle parent)
    {
        auto g = b.group("CameraBag", placement, parent);
        add("Body", Shapes::cushion(size, {.edge = 0.022f, .puff = 0.006f, .detail = 12}), m.blackCloth, {}, g);
        box("Flap", {size.x * 0.96f, size.y * 0.42f, 0.012f}, m.blackCloth, {0.f, size.y * 0.27f, size.z * 0.5f}, g, 0.005f);
        box("Pocket", {size.x * 0.74f, size.y * 0.46f, 0.022f}, front, {0.f, -size.y * 0.17f, size.z * 0.5f + 0.004f}, g, 0.009f);
        cable("Zip", {{-size.x * 0.42f, size.y * 0.08f, size.z * 0.5f + 0.008f}, {0.f, size.y * 0.06f, size.z * 0.5f + 0.013f},
                      {size.x * 0.42f, size.y * 0.08f, size.z * 0.5f + 0.008f}},
              0.0016f, m.greyBar, g);
        box("Buckle", {0.022f, 0.03f, 0.007f}, m.blackGloss, {0.f, size.y * 0.09f, size.z * 0.5f + 0.012f}, g, 0.002f);
    }

    void addShelfCorner()
    {
        const auto& wall = windowWall;
        addFabricPanel(wall, 0.98f, 1.5f, 0.3f, 0.95f);
        addFabricPanel(wall, 0.98f, 1.5f, 1.35f, 1.95f);
        addFabricPanel(wall, 0.25f, 0.9f, 0.3f, 1.05f);

        // The shelf, z 0.4 to 0.95. Its own space: x from -0.275 (nearer the
        // door) to 0.275, y from the shelf's top.
        auto g = b.group("WallShelf", wall.on(0.675f, 1.55f), wall.node);
        constexpr auto w = 0.55f;
        constexpr auto d = 0.28f;
        auto outline = Shapes::roundedOutline(
            {{-w * 0.5f, 0.f}, {w * 0.5f, 0.f}, {w * 0.5f, d - 0.03f}, {w * 0.5f - 0.03f, d}, {-w * 0.5f + 0.03f, d}, {-w * 0.5f, d - 0.03f}},
            0.02f);
        // Extruded upright, then laid down: the outline's y becomes z.
        add("Board", Shapes::extrude(outline, 0.022f, {.edge = 0.004f}), m.birchAlong,
            at({0.f, -0.011f, 0.f}, turnX(90.f)), g);
        box("BackBoard", {w - 0.06f, 0.35f, 0.018f}, m.birchAlong, {0.f, -0.197f, 0.009f}, g, 0.004f);

        // Brackets with a hollow curve, from the shelf's front to the wall.
        auto bracket = Vector<Vec2> {{0.f, 0.f}, {0.235f, 0.f}, {0.235f, -0.03f}};
        auto hollow = Vector<Vec2> {{0.235f, -0.03f}, {0.15f, -0.05f}, {0.085f, -0.11f}, {0.05f, -0.2f}, {0.03f, -0.24f}};
        for (const auto& p: Shapes::smoothCurve(hollow, 6))
            if (p.x < 0.234f)
                bracket.push_back(p);
        bracket.push_back({0.f, -0.24f});
        auto gusset = b.mesh("ShelfBracket", Shapes::extrude(bracket, 0.02f, {.edge = 0.003f}), m.birchUp);
        for (auto x: {-0.2f, 0.2f})
            b.add("Bracket", gusset, at({x, -0.022f, 0.018f}, turnY(-90.f)), g);

        // The small white fitting between them.
        box("AirFreshener", {0.055f, 0.06f, 0.03f}, m.whitePlastic, {-0.02f, -0.18f, 0.033f}, g, 0.012f);

        // Seven brass hooks at y = 1.25.
        auto hook = b.mesh("BrassHook",
                           Shapes::lathe({{0.f, 0.f}, {0.012f, 0.f}, {0.012f, 0.003f}, {0.0045f, 0.007f}, {0.0045f, 0.024f},
                                          {0.0105f, 0.03f}, {0.0115f, 0.037f}, {0.007f, 0.044f}, {0.f, 0.046f}},
                                         {.segments = 24}),
                           m.brass);
        constexpr auto hookY = -0.3f;
        for (int i = 0; i < 7; ++i)
            b.add("Hook", hook, at({-0.21f + 0.07f * static_cast<float>(i), hookY, 0.018f}, turnX(90.f)), g);

        // Two bags on their straps, their feet at y 0.35.
        auto hang = [&](float x, float bagX, float bagY, const Vec3& size, MaterialHandle front, float out)
        {
            auto group = b.group("HangingBag", at({0.f, 0.f, 0.f}), g);
            auto up = Vec3 {0.f, 0.f, 1.f};
            for (auto side: {-1.f, 1.f})
                add("Strap",
                    Shapes::strap({{x, hookY + 0.008f, 0.043f + 0.002f * side},
                                   {x + side * 0.012f, hookY - 0.03f, 0.044f + 0.002f * side},
                                   {(x + bagX) * 0.5f + side * 0.03f, (hookY + bagY) * 0.5f, 0.055f + out * 0.4f},
                                   {bagX + side * size.x * 0.44f, bagY + size.y * 0.5f, 0.06f + out},
                                   {bagX + side * size.x * 0.49f, bagY + size.y * 0.2f, 0.06f + out}},
                                  0.022f, 0.0022f, {.up = up}),
                    m.blackCloth, {}, group);
            addBag(at({bagX, bagY, 0.06f + out}, turnZ(bagX * 12.f)), size, front, group);
        };
        hang(-0.07f, -0.14f, -1.07f, {0.19f, 0.2f, 0.11f}, m.blueCloth, 0.05f);
        hang(0.07f, 0.1f, -1.1f, {0.22f, 0.19f, 0.13f}, m.blackCloth, 0.06f);

        // The long loose straps on the next hooks.
        for (auto x: {0.f, 0.14f})
            add("LooseStrap",
                Shapes::strap({{x - 0.004f, hookY + 0.008f, 0.045f}, {x + 0.012f, hookY - 0.1f, 0.05f}, {x + 0.03f, hookY - 0.35f, 0.055f},
                               {x + 0.015f, hookY - 0.62f + x, 0.058f}},
                              0.026f, 0.002f, {.up = {0.f, 0.f, 1.f}}),
                m.blackCloth, {}, g);

        // A black 19-inch box with a small tilted screen on it.
        auto unit = b.group("ShelfUnit", at({-0.045f, 0.f, 0.145f}), g);
        box("Case", {0.43f, 0.085f, 0.23f}, m.blackMetal, {0.f, 0.048f, 0.f}, unit, 0.004f);
        box("Face", {0.43f, 0.08f, 0.006f}, m.blackPlastic, {0.f, 0.048f, 0.117f}, unit, 0.002f);
        auto knob = b.mesh("ShelfKnob", Shapes::frustum(0.009f, 0.0075f, 0.013f, {.edge = 0.0015f, .segments = 20}), m.blackGloss);
        for (int i = 0; i < 6; ++i)
            b.add("Knob", knob, at({0.03f + 0.028f * static_cast<float>(i), 0.042f, 0.12f}, turnX(90.f)), unit);
        add("PowerRed", makeSphere(0.003f, 10), glowing("ShelfLed", {1.f, 0.06f, 0.03f}, 6.f), at({-0.17f, 0.04f, 0.121f}), unit);
        box("Window", {0.09f, 0.026f, 0.001f}, m.greyBar, {-0.09f, 0.05f, 0.1205f}, unit, 0.0004f);

        auto c = Canvas {800, 480};
        c.clear(hex(0x1a5fd0));
        c.fillRect({0, 0, 800, 210}, Paint::linear({0, 0}, {800, 210}, hex(0x0c2212), hex(0x6f8a3c)));
        c.fillCurve({{180, 200}, {260, 60}, {420, 40}, {520, 130}, {430, 205}}, hex(0xc6b56a));
        c.fillRect({0, 210, 800, 270}, Paint::linear({0, 210}, {0, 480}, hex(0x2f7ff0), hex(0x1450ba)));
        c.drawText("CH 1", {40, 290}, 52, hex(0xffffff), {.bold = true});
        c.drawText("INPUT  -12 dB", {40, 350}, 40, hex(0xd4e6ff));
        c.fillRect({40, 390, 520, 24}, hex(0x0b3278));
        c.fillRect({40, 390, 310, 24}, hex(0x9fe870));
        auto tilted = b.group("SmallScreen", at({-0.03f, 0.158f, 0.045f}, turnY(-10.f) * turnX(-22.f) * turnZ(5.f)), unit);
        box("Case", {0.19f, 0.125f, 0.024f}, m.blackGloss, {0.f, 0.f, -0.012f}, tilted, 0.006f);
        add("Picture", makePanel(0.16f, 0.096f), screenMaterial(b, toScreenImage(c, "ShelfScreen", 1.3f)), at({0.f, 0.004f, 0.0006f}), tilted);
        box("Prop", {0.05f, 0.09f, 0.03f}, m.blackPlastic, {-0.03f, 0.125f, 0.005f}, unit, 0.004f);

        // White leads bunched at the shelf's end.
        for (int i = 0; i < 4; ++i)
        {
            auto k = static_cast<float>(i);
            cable("WhiteLead",
                  {{0.13f, 0.06f + 0.012f * k, 0.03f}, {0.2f, 0.075f + 0.012f * k, 0.1f + 0.02f * k}, {0.245f, 0.03f + 0.008f * k, 0.14f + 0.02f * k},
                   {0.25f, 0.01f, 0.2f - 0.02f * k}, {0.283f, -0.03f, 0.16f + 0.01f * k}, {0.288f, -0.1f - 0.02f * k, 0.1f}, {0.27f, -0.05f, 0.03f}},
                  0.0032f, i % 2 == 0 ? m.whitePlastic : m.greyBar, g);
        }

        // The light switch by the corner.
        auto light = b.group("LightSwitch", wall.on(0.3f, 1.45f), wall.node);
        box("Plate", {0.08f, 0.08f, 0.012f}, m.creamPlastic, {0.f, 0.f, 0.006f}, light, 0.004f);
        for (auto side: {-1.f, 1.f})
            add("Rocker", Shapes::roundedBox({0.027f, 0.052f, 0.007f}, 0.002f, 2), m.whitePlastic,
                at({side * 0.0145f, 0.f, 0.0135f}, turnX(side * 4.f)), light);

        addSocket(entranceWall, 2.3f, 0.35f, 2);
    }

    // --- loose things

    void addToy()
    {
        // Sits 0.35 tall, legs forward, its own +Z the way it looks.
        parts.toy = b.group("Toy", on(0.27f, 0.75f, 1.35f, towardsWindowWall - 12.f), parts.root);
        auto orange = b.material(Materials::felt(b, {0.9f, 0.23f, 0.025f}));
        auto black = b.material(Materials::felt(b, {0.012f, 0.012f, 0.013f}));
        auto redFelt = b.material(Materials::felt(b, {0.72f, 0.025f, 0.02f}));
        auto white = b.material(Materials::felt(b, {0.8f, 0.8f, 0.78f}));
        auto green = b.material(Materials::felt(b, {0.05f, 0.3f, 0.1f}));
        auto yellow = b.material(Materials::felt(b, {0.95f, 0.55f, 0.05f}));
        auto stripes = [](const Vec3& p, const Vec3&)
        {
            const Vec3 colours[] = {{0.72f, 0.03f, 0.025f}, {0.03f, 0.09f, 0.5f}, {0.85f, 0.85f, 0.82f}, {0.9f, 0.6f, 0.04f}};
            return colours[static_cast<int>(std::floor((p.y + 1.f) / 0.017f)) % 4];
        };
        // Colours are per point, so the striped parts need a fine mesh.
        auto striped = b.material(Materials::felt(b, {1.f, 1.f, 1.f}));

        add("Body", Shapes::coloured(Shapes::blob({0.13f, 0.17f, 0.105f}, {.boxiness = 0.25f, .top = {0.75f, 0.75f}, .detail = 40}), stripes),
            striped, at({0.f, 0.085f, 0.f}), parts.toy);

        for (auto side: {-1.f, 1.f})
        {
            add("Sleeve", Shapes::coloured(Shapes::blob({0.042f, 0.11f, 0.042f}, {.boxiness = 0.2f, .detail = 24}), stripes),
                striped, at({side * 0.075f, 0.1f, 0.018f}, turnZ(side * 28.f) * turnX(-18.f)), parts.toy);
            add("Hand", Shapes::blob({0.036f, 0.04f, 0.03f}, {.detail = 10}), orange, at({side * 0.103f, 0.045f, 0.038f}), parts.toy);
            add("Leg", Shapes::capsule(0.022f, 0.1f, 0.02f, 20), green,
                at({side * 0.035f, 0.024f, 0.03f}, turnY(side * 14.f) * turnX(90.f)), parts.toy);
            add("Shoe", Shapes::blob({0.042f, 0.056f, 0.045f}, {.detail = 10}), black, at({side * 0.064f, 0.032f, 0.147f}), parts.toy);
            add("Ear", Shapes::blob({0.02f, 0.034f, 0.026f}, {.detail = 8}), orange, at({side * 0.066f, 0.243f, 0.f}), parts.toy);

            // Button eyes, their thread a white dot, and yellow cheek patches.
            add("Eye", Shapes::frustum(0.0085f, 0.0085f, 0.005f, {.edge = 0.0015f, .segments = 20}), m.blackGloss,
                at({side * 0.026f, 0.257f, 0.0505f}, turnY(side * 24.f) * turnX(84.f)), parts.toy);
            add("Thread", makeSphere(0.0022f, 8), white, at({side * 0.028f, 0.2575f, 0.0555f}), parts.toy);
            add("Cheek", Shapes::blob({0.022f, 0.022f, 0.008f}, {.detail = 8}), yellow,
                at({side * 0.042f, 0.23f, 0.0405f}, turnY(side * 46.f)), parts.toy);
        }

        // A green scarf.
        add("Scarf", Shapes::torus(0.034f, 0.0125f, {.segments = 36, .around = 12}), green, at({0.f, 0.176f, 0.f}), parts.toy);
        add("ScarfEnd", Shapes::blob({0.028f, 0.075f, 0.014f}, {.boxiness = 0.6f, .detail = 10}), green,
            at({0.022f, 0.14f, 0.052f}, turnZ(12.f) * turnX(-8.f)), parts.toy);

        add("Head", Shapes::blob({0.128f, 0.135f, 0.115f}, {.boxiness = 0.1f, .detail = 24}), orange, at({0.f, 0.243f, 0.f}), parts.toy);
        add("Nose", makeSphere(0.0155f, 20), redFelt, at({0.f, 0.24f, 0.062f}), parts.toy);
        cable("Mouth", {{-0.028f, 0.217f, 0.0505f}, {0.f, 0.207f, 0.0555f}, {0.028f, 0.217f, 0.0505f}}, 0.0022f, black, parts.toy);

        auto locks = Vector<Primitive> {};
        for (int i = 0; i < 46; ++i)
        {
            // Spread over the crown by the golden angle.
            auto share = (static_cast<float>(i) + 0.5f) / 46.f;
            auto y = 1.f - 0.72f * share;
            auto r = std::sqrt(1.f - y * y);
            auto a = static_cast<float>(i) * 2.399963f;
            auto out = Vec3 {r * std::cos(a), y, r * std::sin(a)};

            if (out.z > 0.62f && out.y < 0.62f)
                continue;

            auto root = Vec3 {out.x * 0.06f, 0.243f + out.y * 0.064f, out.z * 0.054f};
            auto side = normalize(Vec3 {-out.z, 0.35f * r * std::sin(a * 3.f), out.x});
            // A loop of yarn, wide enough not to fold into itself.
            auto loop = Shapes::bezier(root, root + out * 0.032f, root + out * 0.032f + side * 0.03f, root + side * 0.03f, 12);
            locks.push_back(Shapes::sweep(loop, 0.0055f, {.smooth = false, .around = 8}));
        }
        add("Hair", Shapes::merged(locks), black, {}, parts.toy);
    }

    void addCables()
    {
        auto floorCable = [&](std::initializer_list<Vec2> points, float radius)
        {
            auto path = Vector<Vec3> {};
            for (const auto& p: points)
                path.push_back(controlRoomPoint(p.x, radius + 0.0005f, p.y));
            cable("FloorCable", path, radius, m.rubber, parts.root);
        };
        floorCable({{2.5f, 4.f}, {2.42f, 3.8f}, {2.6f, 3.6f}, {2.8f, 3.66f}, {2.95f, 3.5f}, {3.2f, 3.5f}}, 0.0035f);
        floorCable({{2.2f, 4.02f}, {2.3f, 3.86f}, {2.75f, 3.82f}, {2.9f, 3.3f}, {3.3f, 3.1f}}, 0.004f);
        floorCable({{2.86f, 2.7f}, {2.7f, 2.9f}, {2.84f, 3.1f}, {3.05f, 3.f}, {3.2f, 2.85f}}, 0.003f);

        auto strip = b.group("DeskPower", on(3.02f, 0.f, 3.02f, 80.f), parts.root);
        box("Bar", {0.3f, 0.036f, 0.055f}, m.whitePlastic, {0.f, 0.018f, 0.f}, strip, 0.005f);
        for (int i = 0; i < 4; ++i)
            box("Plug", {0.032f, 0.036f, 0.032f}, i == 2 ? m.whitePlastic : m.blackPlastic,
                {-0.09f + 0.06f * static_cast<float>(i), 0.052f, 0.f}, strip, 0.007f);
    }

    // --- beyond the window

    void addBackdrop()
    {
        constexpr auto near = width + controlRoomSharedWall;
        constexpr auto far = 5.5f;
        constexpr auto from = 1.4f;
        constexpr auto to = 5.2f;
        parts.backdrop = b.group("LiveRoomBackdrop", {}, parts.root);
        auto g = parts.backdrop;

        auto foam = Shapes::FoamSettings {.cell = 0.075f, .depth = 0.05f, .base = 0.02f, .tip = 0.2f, .closed = false};
        auto depth = far - near;
        auto y = height * 0.5f;
        auto half = height * 0.5f - 0.006f;
        auto end = b.mesh("BackdropFoamEnd", Shapes::pyramidFoam({(to - from) * 0.5f - 0.01f, half}, foam), m.darkFoam);
        auto side = b.mesh("BackdropFoamSide", Shapes::pyramidFoam({depth, half}, foam), m.darkFoam);

        for (auto tier: {-1.f, 1.f})
        {
            auto tierY = y + tier * height * 0.25f;
            for (auto part: {-1.f, 1.f})
                b.add("Foam", end, on(far, tierY, (from + to) * 0.5f + part * (to - from) * 0.25f, towardsSofaWall), g);
            b.add("Foam", side, on((near + far) * 0.5f, tierY, from, towardsPiano), g);
            b.add("Foam", side, on((near + far) * 0.5f, tierY, to, towardsEntrance), g);
        }

        auto flat = [&]
        {
            return Shapes::mapPlanar(uprightGrid(depth, to - from, 10.f), {0.f, 0.f, 1.f});
        };
        auto middle = [&](float level) { return controlRoomPoint((near + far) * 0.5f, level, (from + to) * 0.5f); };
        add("Floor", flat(), m.floor, at(middle(0.f), turnX(-90.f)), g);
        add("Ceiling", flat(), m.greyBar, at(middle(height), turnX(90.f)), g);

        // The far side of the seams, so nothing shows through.
        box("Backing", {0.02f, height, to - from}, m.blackPlastic, controlRoomPoint(far + 0.011f, y, (from + to) * 0.5f), g);

        // The white strip of round sockets, a stand, a hanging coil.
        auto strip = b.group("SocketStrip", on(far - 0.06f, 1.18f, 3.35f, towardsSofaWall), g);
        box("Plate", {0.4f, 0.08f, 0.012f}, m.whitePlastic, {}, strip);
        for (int i = 0; i < 5; ++i)
            add("Hole", Shapes::disc(0.018f, 20), m.blackPlastic, at({-0.15f + 0.075f * static_cast<float>(i), 0.f, 0.0065f}, turnX(90.f)), strip);

        auto stand = b.group("Stand", on(4.7f, 0.f, 2.3f), g);
        auto pole = b.mesh("BackdropPole", Shapes::frustum(0.011f, 0.009f, 1.f, {.segments = 16}), m.blackMetal);
        b.add("Pole", pole, at({0.f, 0.25f, 0.f}), stand);
        b.add("Boom", pole, at({0.f, 1.24f, 0.f}, turnZ(-68.f)), stand);
        for (int i = 0; i < 3; ++i)
            add("Leg", Shapes::frustum(0.007f, 0.007f, 0.42f, {.segments = 12}), m.blackMetal,
                at({0.f, 0.3f, 0.f}, turnY(120.f * static_cast<float>(i) + 20.f) * turnZ(-135.f)), stand);

        auto coil = Vector<Vec3> {};
        for (int i = 0; i < 60; ++i)
        {
            auto a = static_cast<float>(i) * 0.62f;
            coil.push_back(controlRoomPoint(far - 0.09f - 0.012f * std::sin(a * 0.31f), 1.62f + 0.13f * std::sin(a), 4.05f + 0.075f * std::cos(a)));
        }
        cable("Coil", coil, 0.006f, m.rubber, g);
    }

    // --- light

    void addCeilingLamps()
    {
        for (auto x: {1.2f, 2.5f})
        {
            auto g = b.group("CeilingLamp", on(x, height, 2.3f), parts.root);
            add("Frame", Shapes::frame({0.34f, 1.24f}, 0.03f, 0.05f, 0.004f), m.whiteTrim, at({0.f, -0.025f, 0.f}, turnX(90.f)), g);
            box("Diffuser", {0.29f, 0.02f, 1.19f}, m.lamp, {0.f, -0.022f, 0.f}, g, 0.004f);
        }
    }

    void addLights()
    {
        auto cool = Vec3 {0.96f, 0.985f, 1.f};

        // One key with a shadow under each lamp. A wider cone would light the
        // walls at a grazing angle and streak them with the shadow map's steps.
        for (auto x: {1.2f, 2.5f})
            b.spot({.name = "CeilingKey", .colour = cool, .intensity = 7.f, .size = 0.6f},
                   controlRoomPoint(x, height - 0.06f, 2.3f), controlRoomPoint(x, 0.f, 2.3f), 36.f, 62.f, parts.root);

        // Without shadows: the lamps on the walls, the light that comes back
        // from the floor, and the window's.
        for (auto z: {1.2f, 3.4f})
            b.point({.name = "WallFill", .colour = cool, .intensity = 3.6f, .castsShadows = false},
                    controlRoomPoint(1.85f, 1.75f, z), parts.root);
        b.rect({.name = "FloorBounce", .colour = {1.f, 0.96f, 0.9f}, .intensity = 3.f, .castsShadows = false},
               controlRoomPoint(1.8f, 0.05f, 2.3f), controlRoomPoint(1.8f, 2.5f, 2.3f), {3.f, 4.f}, parts.root);
        b.rect({.name = "WindowLight", .colour = {0.93f, 0.97f, 1.f}, .intensity = 2.5f, .castsShadows = false},
               controlRoomPoint(2.375f, 1.72f, 4.52f), controlRoomPoint(2.1f, 1.f, 1.f), {0.8f, 0.9f}, parts.root);

        // One-sided and turned away from this room, so none of it leaks back.
        if (options.backdrop)
            for (auto z: {2.1f, 3.6f})
                b.rect({.name = "BackdropGlow", .colour = {1.f, 0.96f, 0.9f}, .intensity = 6.f, .castsShadows = false},
                       controlRoomPoint(3.82f, 2.1f, z), controlRoomPoint(5.5f, 1.2f, z), {0.5f, 0.3f}, parts.root);

        b.setEnvironment(EACPModels::HdrImage::filled(64, 32, {0.95f, 0.98f, 1.f}), 1.05f);
    }

    // --- anchors

    ControlRoomAnchor anchor(const std::string& name, const Vec3& bible, float yaw, const Vec3& size = {})
    {
        auto position = controlRoomPoint(bible.x, bible.y, bible.z);
        auto turn = turnY(yaw);
        return {b.group("Anchor" + name, at(position, turn), parts.root), position,
                turn * Vec3 {0.f, 0.f, 1.f}, yaw, size};
    }

    void addAnchors()
    {
        auto& a = parts.anchors;
        a.sofa = anchor("Sofa", {0.45f, 0.f, 2.55f}, towardsWindowWall, {2.f, 0.8f, 0.85f});
        a.piano = anchor("Piano", {1.1f, 0.f, 4.3f}, towardsEntrance, {1.5f, 1.25f, 0.6f});
        a.officeChair = anchor("OfficeChair", {2.3f, 0.f, 3.2f}, towardsWindowWall, {0.6f, 1.f, 0.6f});
        a.pianoBench = anchor("PianoBench", {1.1f, 0.f, 3.75f}, towardsPiano, {0.55f, 0.5f, 0.33f});
        a.amplifier = anchor("Amplifier", {2.5f, 0.f, 1.6f}, towardsSofaWall);
        a.redPedal = anchor("RedPedal", {1.55f, 0.f, 2.3f}, towardsWindowWall);
        a.bluePedal = anchor("BluePedal", {1.55f, 0.f, 2.48f}, towardsWindowWall);

        a.keyboardAtKeysStand = anchor("KeyboardAtKeysStand", {1.45f, 0.f, 3.f}, towardsWindowWall);
        a.keyboardAtPiano = anchor("KeyboardAtPiano", {1.7f, 0.f, 3.15f}, towardsEntrance);
        a.keyboardAtDesk = anchor("KeyboardAtDesk", {2.6f, 0.f, 2.55f}, towardsEntrance);

        a.sofaZone = anchor("ZoneSofa", {0.5f, 0.f, 2.3f}, towardsWindowWall);
        a.sofaZonePianoEnd = anchor("ZoneSofaPianoEnd", {0.5f, 0.f, 3.1f}, towardsWindowWall);
        a.sofaFront = anchor("ZoneSofaFront", {1.1f, 0.f, 2.4f}, towardsPiano);
        a.sofaFrontSeated = anchor("ZoneSofaFrontSeated", {1.1f, 0.f, 3.1f}, towardsWindowWall);
        a.keysStand = anchor("ZoneKeysStand", {1.f, 0.f, 3.f}, towardsWindowWall);
        a.pianoFront = anchor("ZonePianoFront", {1.7f, 0.f, 3.6f}, towardsEntrance);
        a.pianoFrontStanding = anchor("ZonePianoFrontStanding", {1.f, 0.f, 3.5f}, towardsEntrance + 20.f);
        a.desk = anchor("ZoneDesk", {2.6f, 0.f, 3.f}, towardsEntrance);
        a.deskTop = anchor("ZoneDeskTop", {3.05f, 0.74f, 3.2f}, towardsWindowWall);
        a.shelf = anchor("ZoneShelf", {2.8f, 0.f, 0.9f}, towardsEntrance);
        a.shelfSeated = anchor("ZoneShelfSeated", {2.9f, 0.f, 1.1f}, towardsSofaWall);
        a.entrance = anchor("ZoneEntrance", {2.6f, 0.f, 0.6f}, -45.f);
        a.cupboard = anchor("ZoneCupboard", {0.9f, 0.f, 0.9f}, towardsWindowWall);
        a.pedals = anchor("ZonePedals", {1.5f, 0.f, 2.3f}, towardsWindowWall);

        a.pianoLid = anchor("PianoLid", {1.25f, 1.25f, 4.35f}, towardsEntrance);
        a.sofaSeat = anchor("SofaSeat", {0.45f, 0.42f, 1.9f}, towardsWindowWall);
    }

    StageBuilder& b;
    ControlRoomOptions options;
    ControlRoomParts parts;
    Paint3 m;
    MaterialHandle powerBlue;
    Wall sofaWall, pianoWall, windowWall, entranceWall;
};
} // namespace

ControlRoomParts addControlRoom(StageBuilder& builder, const ControlRoomOptions& options)
{
    return RoomBuilder {builder, options}.build();
}
} // namespace Avenger::Sets
