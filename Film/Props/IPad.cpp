#include "Film/Props/IPad.h"

#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;

constexpr auto metresPerUnit = ipadDisplaySize.x / ipadScreenUnits.x;

// Thin layers over the glass, far enough apart for the depth buffer.
constexpr auto screenLift = 0.00005f;
constexpr auto overlayLift = 0.00015f;
constexpr auto keyLift = 0.00025f;
constexpr auto lightLift = 0.00035f;

const char* nameOf(IPadScreen screen)
{
    switch (screen)
    {
        case IPadScreen::Start: return "IPadStart";
        case IPadScreen::Recording: return "IPadRecording";
        case IPadScreen::KeysBlue: return "IPadKeysBlue";
        case IPadScreen::LeadBlue: return "IPadLeadBlue";
        case IPadScreen::LeadViolet: return "IPadLeadViolet";
        case IPadScreen::LeadMagenta: return "IPadLeadMagenta";
    }

    return "IPadScreen";
}

Vec3 onGlass(Vec2 units, float lift)
{
    auto fromCentre = (units - ipadScreenUnits * 0.5f) * metresPerUnit;
    return {fromCentre.x, ipadGlassHeight + lift, fromCentre.y};
}

// Lays a panel of one by one metre over a part of the screen.
TRS over(const Box2& box, float lift)
{
    auto placement = at(onGlass(box.centre(), lift), turnX(-90.f));
    placement.scale = {box.width * metresPerUnit, box.height * metresPerUnit, 1.f};
    return placement;
}

TRS hidden()
{
    return at({0.f, ipadGlassHeight, 0.f}, {}, 0.f);
}

class IPadBuilder
{
public:
    IPadBuilder(StageBuilder& builderToUse, const IPadOptions& optionsToUse)
        : builder(builderToUse)
        , options(optionsToUse)
    {
    }

    IPadParts build(const TRS& placement, NodeHandle parent)
    {
        parts.root = builder.group("IPad", placement, parent);
        aluminium = builder.material(Materials::brushedAluminium(builder));
        dark = builder.material(Materials::mattePlastic(builder, {0.008f, 0.008f, 0.009f}));

        addBody();
        addControls();
        addScreens();
        addTouches();

        if (options.dockCable)
            addDockCable();

        if (options.audioCable)
            addAudioCable();

        // From behind the glass, or it would show as a white dot in it.
        if (options.spill > 0.f)
            builder.spot({.name = "IPadSpill",
                          .colour = options.spillColour,
                          .intensity = options.spill,
                          .range = 1.2f,
                          .size = 0.12f,
                          .castsShadows = false},
                         {0.f, -0.03f, 0.f},
                         {0.f, 1.f, 0.0001f},
                         40.f,
                         80.f,
                         parts.root);

        parts.leftGrip = builder.group("LeftGrip", at({-0.5f * ipadSize.x, 0.006f, 0.f}), parts.root);
        parts.rightGrip = builder.group("RightGrip", at({0.5f * ipadSize.x, 0.006f, 0.f}), parts.root);
        return parts;
    }

private:
    void addPart(const std::string& name, Primitive mesh, MaterialHandle material, const TRS& placement)
    {
        builder.add(name, std::move(mesh), material, placement, parts.root);
    }

    void addBody()
    {
        auto lyingFlat = [](float height) { return at({0.f, height, 0.f}, turnX(-90.f)); };
        auto outline = rectangleOutline({ipadSize.x, ipadSize.z}, 0.0125f, 14);

        // A shell with a softly curved back, and the upright rim over it.
        addPart("Shell", extrude(outline, 0.0122f, {.edge = 0.0059f, .edgeSegments = 8}), aluminium, lyingFlat(0.0061f));
        addPart("Rim", extrude(outline, 0.0068f, {.edge = 0.0003f, .edgeSegments = 2}), aluminium, lyingFlat(0.0092f));

        auto gasket = rectangleOutline({ipadSize.x - 0.0018f, ipadSize.z - 0.0018f}, 0.0116f, 14);
        addPart("Gasket", extrude(gasket, 0.0006f), dark, lyingFlat(0.0126f));

        auto front = rectangleOutline({ipadSize.x - 0.0024f, ipadSize.z - 0.0024f}, 0.0113f, 14);
        auto glass = builder.material(Materials::screenGlass(builder));
        addPart("Glass", extrude(front, 0.001f, {.edge = 0.0003f}), glass, lyingFlat(ipadGlassHeight - 0.0005f));
    }

    void addControls()
    {
        // The home button: a shallow dish with a printed square.
        auto homeX = -0.25f * (ipadSize.x + ipadDisplaySize.x);
        auto top = ipadGlassHeight + screenLift;
        auto dish = builder.material("HomeDish", {0.012f, 0.012f, 0.014f}, 0.32f);
        auto edge = builder.material("HomeEdge", {0.03f, 0.03f, 0.034f}, 0.2f);
        auto print = builder.material("HomePrint", {0.62f, 0.63f, 0.66f}, 0.6f);
        addPart("HomeButton", disc(0.0055f), dish, at({homeX, top, 0.f}));
        addPart("HomeButtonEdge", ring(0.0058f, 0.0054f), edge, at({homeX, top + 0.00003f, 0.f}));

        auto square = Vector<Vec3> {};

        for (const auto& corner: rectangleOutline({0.0036f, 0.0036f}, 0.0008f, 4))
            square.push_back({corner.x, 0.f, corner.y});

        addPart("HomeButtonSquare", strap(square, 0.0003f, 0.00004f, {.smooth = false, .closed = true}), print, at({homeX, top + 0.00005f, 0.f}));

        auto right = 0.5f * ipadSize.x;
        auto front = 0.5f * ipadSize.z;
        addPart("LockButton", roundedBox({0.0012f, 0.0024f, 0.0095f}, 0.0005f, 3), dark, at({right, 0.0078f, 0.066f}));
        addPart("VolumeButton", roundedBox({0.021f, 0.0024f, 0.0012f}, 0.0005f, 3), dark, at({0.078f, 0.0078f, front}));
        addPart("MuteSwitch", roundedBox({0.0055f, 0.0024f, 0.0012f}, 0.0005f, 3), dark, at({0.1f, 0.0078f, front}));

        auto facingRight = turnZ(-90.f);
        auto socketRim = builder.material(Materials::nickel(builder));
        addPart("HeadphoneSocketRim", ring(0.0024f, 0.0018f), socketRim, at({right + 0.00008f, 0.0078f, socketZ}, facingRight));
        addPart("HeadphoneSocket", disc(0.0019f), dark, at({right + 0.00006f, 0.0078f, socketZ}, facingRight));

        addPart("DockSlot", roundedBox({0.0006f, 0.0028f, 0.0215f}, 0.0002f, 2), dark, at({-right, 0.0078f, 0.f}));

        // The speaker: rows of holes beside the dock.
        auto facingLeft = turnZ(90.f);
        auto hole = builder.mesh("SpeakerHole", disc(0.0005f), dark);

        for (int row = 0; row < 2; ++row)
            for (int i = 0; i < 14; ++i)
                builder.add("SpeakerHole",
                            hole,
                            at({-right - 0.00006f, 0.0072f + 0.0014f * static_cast<float>(row), 0.034f + 0.0015f * static_cast<float>(i)}, facingLeft),
                            parts.root);
    }

    NodeHandle addPicture(const std::string& name, const Canvas& canvas, MeshHandle& mesh, const TRS& placement)
    {
        auto material = screenMaterial(builder, toScreenImage(canvas, name, options.brightness));
        mesh = builder.mesh(name, makePanel(1.f, 1.f), material);
        return builder.add(name, mesh, placement, parts.root);
    }

    // Emission faded out by the picture's alpha.
    MaterialHandle glowMaterial(const std::string& name, const Canvas& canvas)
    {
        auto material = EACPModels::Material {};
        material.name = name;
        material.baseColourTexture = canvasTexture(builder, canvas, name);
        material.baseColourFactor = {0.f, 0.f, 0.f, 1.f};
        material.metallicFactor = 0.f;
        material.roughnessFactor = 0.08f;
        material.emissiveTexture = material.baseColourTexture;
        material.emissiveFactor = {1.f, 1.f, 1.f};
        material.emissiveStrength = options.brightness * 1.15f;
        material.alphaMode = EACPModels::AlphaMode::Blend;
        return builder.material(std::move(material));
    }

    void addScreens()
    {
        auto whole = Box2 {0.f, 0.f, ipadScreenUnits.x, ipadScreenUnits.y};

        for (auto screen: options.screens)
        {
            auto mesh = MeshHandle {};
            auto placement = parts.screens.empty() ? over(whole, screenLift) : hidden();
            parts.screens.push_back({screen, addPicture(nameOf(screen), drawIPadScreen(screen), mesh, placement)});
        }

        if (parts.shows(IPadScreen::Recording))
            for (int i = 0; i < ipadLiveWaveforms; ++i)
            {
                auto mesh = MeshHandle {};
                auto name = "IPadLiveWaveform" + std::to_string(i);
                parts.liveWaveforms[static_cast<std::size_t>(i)] = addPicture(name, drawIPadLiveWaveform(i), mesh, hidden());
            }

        if (!parts.shows(IPadScreen::Start) && !parts.shows(IPadScreen::Recording))
            return;

        auto marker = glowMaterial("IPadEndMarker", drawIPadEndMarker());
        parts.endMarker = builder.add("IPadEndMarker", makePanel(1.f, 1.f), marker, hidden(), parts.root);

        auto line = EACPModels::Material {};
        line.name = "IPadEndLine";
        line.baseColourFactor = {0.f, 0.f, 0.f, 1.f};
        line.metallicFactor = 0.f;
        line.emissiveFactor = {1.f, 1.f, 1.f};
        line.emissiveStrength = options.brightness;
        parts.endLine = builder.add("IPadEndLine", makePanel(1.f, 1.f), builder.material(std::move(line)), hidden(), parts.root);
    }

    void addTouches()
    {
        addTouches(parts.touches, "IPadBlue", false);
        addTouches(parts.hotTouches, "IPadHot", true);
    }

    void addTouches(std::array<IPadTouch, ipadFingers>& touches, const std::string& name, bool hot)
    {
        auto key = builder.mesh(name + "KeyLight", makePanel(1.f, 1.f), glowMaterial(name + "KeyLight", drawIPadKeyLight(hot)));
        auto light = builder.mesh(name + "TouchLight", makePanel(1.f, 1.f), glowMaterial(name + "TouchLight", drawIPadTouchLight(hot)));

        for (auto& touch: touches)
        {
            touch.key = builder.add(name + "KeyLight", key, hidden(), parts.root);
            touch.neck = builder.add(name + "NeckLight", key, hidden(), parts.root);
            touch.light = builder.add(name + "TouchLight", light, hidden(), parts.root);
        }
    }

    void addDockCable()
    {
        auto white = whitePlastic();
        auto left = -0.5f * ipadSize.x;
        constexpr auto height = 0.0078f;
        addPart("DockPlug", roundedBox({0.021f, 0.0062f, 0.0262f}, 0.0016f, 4), white, at({left - 0.0108f, height, 0.f}));
        addPart("DockPlugNeck", capsule(0.0022f, 0.006f, 0.0017f), white, at({left - 0.0205f, height, 0.f}, turnZ(90.f)));
        addPart("DockCable",
                sweep({{left - 0.024f, height, 0.f}, {left - 0.045f, 0.0068f, -0.002f}, {left - 0.075f, 0.0035f, -0.02f}, {left - 0.085f, 0.002f, -0.06f}, {left - 0.065f, 0.002f, -0.12f}, {left - 0.08f, 0.002f, -0.2f}, {left - 0.13f, 0.002f, -0.3f}},
                      0.0016f,
                      {.around = 10}),
                white,
                {});
    }

    void addAudioCable()
    {
        auto white = whitePlastic();
        auto right = 0.5f * ipadSize.x;
        constexpr auto height = 0.0078f;
        addPart("AudioPlug", capsule(0.0031f, 0.017f, 0.0024f), white, at({right + 0.002f, height, socketZ}, turnZ(-90.f)));
        addPart("AudioCable",
                sweep({{right + 0.019f, height, socketZ}, {right + 0.05f, 0.0055f, socketZ + 0.004f}, {right + 0.09f, 0.002f, socketZ + 0.03f}, {right + 0.14f, 0.0015f, socketZ + 0.09f}, {right + 0.24f, 0.0015f, socketZ + 0.13f}},
                      0.0013f,
                      {.around = 10}),
                white,
                {});
    }

    MaterialHandle whitePlastic()
    {
        return builder.material(Materials::mattePlastic(builder, {0.72f, 0.72f, 0.7f}));
    }

    static constexpr auto socketZ = -0.074f;

    StageBuilder& builder;
    const IPadOptions& options;
    IPadParts parts;
    MaterialHandle aluminium;
    MaterialHandle dark;
};

// The key from its top to the edge nearest the player.
Vec2 pointOnKey(IPadScreen screen, int key, std::optional<float> along)
{
    auto box = ipadKeyBox(screen, key);
    auto neck = ipadKeyNeck(screen, key);
    auto isBlack = isBlackKey(key);
    auto top = isBlack ? box.y : neck.y;
    auto bottom = box.y + box.height;
    auto y = std::lerp(top, bottom, std::clamp(along.value_or(isBlack ? 0.8f : 0.72f), 0.f, 1.f));
    auto isOnNeck = !isBlack && y < box.y;
    return {(isOnNeck ? neck : box).centre().x, y};
}
} // namespace

bool IPadParts::shows(IPadScreen screen) const
{
    return std::any_of(screens.begin(), screens.end(), [&](const auto& entry) { return entry.screen == screen; });
}

IPadParts addIPad(StageBuilder& builder, const IPadOptions& options, const TRS& placement, NodeHandle parent)
{
    return IPadBuilder {builder, options}.build(placement, parent);
}

void showIPadScreen(StagePose& pose, const IPadParts& parts, IPadScreen screen)
{
    if (!parts.shows(screen))
        return;

    auto whole = Box2 {0.f, 0.f, ipadScreenUnits.x, ipadScreenUnits.y};

    for (const auto& entry: parts.screens)
        pose.place(entry.node, entry.screen == screen ? over(whole, screenLift) : hidden());
}

void showLiveWaveform(StagePose& pose, const IPadParts& parts, double filmTime)
{
    auto step = static_cast<long long>(std::floor(filmTime * 12.0));
    auto index = static_cast<std::size_t>(((step % ipadLiveWaveforms) + ipadLiveWaveforms) % ipadLiveWaveforms);

    if (auto node = parts.liveWaveforms[index]; node.isValid())
        pose.place(node, over(ipadWaveBox, overlayLift));
}

void showSampleEnd(StagePose& pose, const IPadParts& parts, float share)
{
    if (!parts.endMarker.isValid())
        return;

    auto x = ipadWaveBox.x + ipadWaveBox.width * std::clamp(share, 0.f, 1.f);
    auto bottom = ipadWaveBox.y + ipadWaveBox.height;
    pose.place(parts.endMarker, over({x, bottom + 1.f, ipadMarkerSize.x, ipadMarkerSize.y}, overlayLift));
    pose.place(parts.endLine, over({x - 1.f, ipadWaveBox.y, 2.f, ipadWaveBox.height}, overlayLift));
}

void touchIPadKey(StagePose& pose, const IPadParts& parts, int finger, IPadScreen screen, int key, std::optional<float> along)
{
    auto range = ipadKeys(screen);

    if (finger < 0 || finger >= ipadFingers || key < range.first || key > range.last)
        return;

    const auto& touches = hasHotTouches(screen) ? parts.hotTouches : parts.touches;
    const auto& touch = touches[static_cast<std::size_t>(finger)];
    pose.place(touch.key, over(ipadKeyBox(screen, key).inset(1.2f), keyLift));

    if (!isBlackKey(key))
    {
        // Down to where the wide part's light begins, without a seam.
        auto neck = ipadKeyNeck(screen, key).inset(1.2f);
        neck.height += 2.4f;
        pose.place(touch.neck, over(neck, keyLift));
    }

    constexpr auto reach = 95.f;
    auto point = pointOnKey(screen, key, along);
    pose.place(touch.light, over({point.x - reach, point.y - reach, 2.f * reach, 2.f * reach}, lightLift));
}

Vec3 ipadPoint(Vec2 screenUnits)
{
    return onGlass(screenUnits, 0.f);
}

Vec3 ipadButtonPosition(IPadButton button)
{
    return ipadPoint(ipadButtonBox(button).centre());
}

Vec3 ipadKeyPosition(IPadScreen screen, int key, std::optional<float> along)
{
    return ipadPoint(pointOnKey(screen, key, along));
}
} // namespace Avenger::Props
