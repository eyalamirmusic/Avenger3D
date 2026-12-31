#include "Film/Props/KeyboardWorkshop.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <utility>

namespace Avenger::Props
{
using EACPModels::Primitive;
using Shapes::roundedBox;
using Shapes::transformed;

namespace
{
constexpr auto millimetre = 0.001f;

// Half the sweep of a knob, from its middle setting.
constexpr auto knobSweep = 140.f;

Primitive knobBody(const KnobStyle& style)
{
    auto radius = 0.5f * style.diameter * millimetre;
    auto height = style.height * millimetre;
    auto grip = style.isSkirted ? 0.68f * radius : 0.9f * radius;
    auto top = style.isSkirted ? 0.6f * radius : 0.72f * radius;
    auto skirt = style.isSkirted ? 0.24f * height : 0.12f * height;

    return Shapes::lathe({{0.f, 0.f},
                          {radius, 0.f},
                          {radius, 0.5f * skirt},
                          {grip, skirt},
                          {top, height},
                          {0.f, height}},
                         {.segments = 32, .edge = 0.0007f, .edgeSegments = 1});
}

// A line over a knob's top and down its side, pointing to -Z.
Primitive knobPointer(const KnobStyle& style)
{
    auto radius = 0.5f * style.diameter * millimetre;
    auto height = style.height * millimetre;
    auto grip = style.isSkirted ? 0.68f * radius : 0.9f * radius;
    auto top = style.isSkirted ? 0.6f * radius : 0.72f * radius;
    auto width = std::max(0.0011f, 0.14f * radius);

    auto line = Shapes::chamferedBox({width, 0.0005f, 0.8f * top}, 0.0001f);
    line = transformed(std::move(line), at({0.f, height, -0.55f * top}));

    auto drop = 0.7f * height;
    auto lean = std::atan2(grip - top, 0.85f * height);
    auto side = Shapes::chamferedBox({width, drop, 0.0006f}, 0.0001f);
    auto z = -(top + std::tan(lean) * 0.5f * drop);
    auto degrees = lean * 180.f / std::numbers::pi_v<float>;
    Shapes::append(line,
                   transformed(std::move(side),
                               at({0.f, height - 0.5f * drop, z}, turnX(degrees))));
    return line;
}

Primitive buttonCap(const Vec2& size)
{
    auto cap = roundedBox({size.x, 0.0056f, size.y}, 0.0008f, 2);
    cap = transformed(std::move(cap), at({0.f, 0.0024f, 0.f}));

    // Raised in the middle, for the finger to find.
    auto rise =
        Shapes::chamferedBox({0.62f * size.x, 0.0024f, 0.62f * size.y}, 0.0006f);
    Shapes::append(cap, transformed(std::move(rise), at({0.f, 0.0052f, 0.f})));
    return cap;
}

std::string keyOf(const std::string& kind, float a, float b, bool flag = false)
{
    return kind + "/" + std::to_string(a) + "/" + std::to_string(b)
           + (flag ? "/s" : "");
}

EACPModels::Material glowing(const Vec3& colour, bool isLit)
{
    auto material = EACPModels::Material {};
    material.name = isLit ? "Lamp" : "DarkLamp";
    auto dim = colour * 0.12f + Vec3 {0.02f, 0.02f, 0.02f};
    material.baseColourFactor = {dim.x, dim.y, dim.z, 1.f};
    material.metallicFactor = 0.f;
    material.roughnessFactor = 0.25f;

    if (isLit)
    {
        material.emissiveFactor = colour;
        material.emissiveStrength = 3.f;
    }

    return material;
}
} // namespace

const KeyboardKey* KeyboardParts::findKey(int note) const
{
    for (const auto& key: keys)
        if (key.note == note)
            return &key;

    return nullptr;
}

const KeyboardControl* KeyboardParts::findControl(std::string_view name) const
{
    for (const auto& control: controls)
        if (control.name == name)
            return &control;

    return nullptr;
}

void pressKey(StagePose& pose, const KeyboardKey& key, float amount)
{
    pose.turn(key.node, turnX(key.pressedDegrees * std::clamp(amount, 0.f, 1.f)));
}

Vec3 pointInRoot(StageBuilder& builder,
                 NodeHandle node,
                 NodeHandle root,
                 const Vec3& point)
{
    auto& nodes = builder.getModel().nodes;
    auto place = point;

    for (int i = node.index; i >= 0 && i != root.index; i = nodes[i].parent)
    {
        const auto& local = nodes[i].local;
        place = transformPoint(
            Mat4::fromTRS(local.translation, local.rotation, local.scale), place);
    }

    return place;
}

Primitive alongKeys(const Vector<Vec2>& sideView, float width, float edge)
{
    auto settings = Shapes::ExtrudeSettings {.edge = edge, .edgeSegments = 4};
    return transformed(Shapes::extrude(sideView, width, settings),
                       at({}, turnY(-90.f)));
}

EACPModels::Material evenBlack(StageBuilder& builder, float roughness)
{
    auto material = Materials::mattePlastic(builder, {0.013f, 0.013f, 0.014f});
    material.name = "EvenBlack";
    material.metallicRoughnessTexture = {};
    material.metallicFactor = 0.f;
    material.roughnessFactor = roughness;
    return material;
}

void giveKeys(StageBuilder& builder,
              KeyboardParts& keyboard,
              const KeyBedOptions& options,
              const Vec3& position)
{
    auto bed = addKeyBed(builder, options, at(position), keyboard.instrument);

    for (auto key: bed.keys)
    {
        key.fingertip =
            pointInRoot(builder, key.node, keyboard.root, key.fingertipOnKey);
        keyboard.keys.add(key);
    }

    keyboard.keyboardCentre =
        pointInRoot(builder, bed.root, keyboard.root, {0.f, 0.f, 0.5f * bed.depth});
    keyboard.keyTopHeight = keyboard.keyboardCentre.y;
}

ControlPanel::ControlPanel(StageBuilder& builderToUse,
                           KeyboardParts& keyboardToUse,
                           const std::string& nameToUse,
                           const Vec2& millimetres,
                           const TRS& centre,
                           float pixelsPerMillimetre)
    : canvas(static_cast<int>(std::lround(millimetres.x * pixelsPerMillimetre)),
             static_cast<int>(std::lround(millimetres.y * pixelsPerMillimetre)),
             pixelsPerMillimetre)
    , builder(builderToUse)
    , keyboard(keyboardToUse)
    , name(nameToUse)
    , size(millimetres)
    , node(builderToUse.group(nameToUse, centre, keyboardToUse.instrument))
{
}

Vec3 ControlPanel::point(const Vec2& position, float height) const
{
    return {(position.x - 0.5f * size.x) * millimetre,
            height * millimetre,
            (position.y - 0.5f * size.y) * millimetre};
}

void ControlPanel::addControl(const std::string& controlName,
                              ControlKind kind,
                              NodeHandle controlNode,
                              const Vec3& touchOnNode)
{
    auto control = KeyboardControl {};
    control.name = controlName;
    control.kind = kind;
    control.node = controlNode;
    control.touch = pointInRoot(builder, controlNode, keyboard.root, touchOnNode);
    keyboard.controls.add(control);
}

MeshHandle ControlPanel::cachedMesh(const std::string& key,
                                    const std::function<MeshHandle()>& make)
{
    auto found = meshes.find(key);

    if (found == meshes.end())
        found = meshes.emplace(key, make()).first;

    return found->second;
}

MaterialHandle ControlPanel::capMaterial(CapColour colour)
{
    auto key = "cap/" + std::to_string(static_cast<int>(colour));
    auto found = materials.find(key);

    if (found != materials.end())
        return found->second;

    auto tint = Vec3 {0.016f, 0.016f, 0.018f};

    if (colour == CapColour::Grey)
        tint = {0.24f, 0.24f, 0.25f};
    else if (colour == CapColour::Cream)
        tint = {0.66f, 0.55f, 0.36f};
    else if (colour == CapColour::Red)
        tint = {0.5f, 0.02f, 0.015f};
    else if (colour == CapColour::White)
        tint = {0.72f, 0.72f, 0.68f};

    auto handle = builder.material(Materials::mattePlastic(builder, tint));
    materials.emplace(key, handle);
    return handle;
}

void ControlPanel::label(const std::string& text,
                         const Vec2& position,
                         float textSize,
                         const Rgba& colour)
{
    // As large as on the film's red keyboard, where it reads from half a metre.
    canvas.drawText(text,
                    position,
                    1.25f * textSize,
                    colour,
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true,
                     .letterSpacing = 0.03f});
}

void ControlPanel::knob(const std::string& knobName,
                        const Vec2& position,
                        const KnobStyle& style,
                        const std::string& text)
{
    auto radius = 0.5f * style.diameter;

    for (int i = 0; i < style.ticks; ++i)
    {
        auto share = static_cast<float>(i) / static_cast<float>(style.ticks - 1);
        auto angle =
            (2.f * share - 1.f) * knobSweep * std::numbers::pi_v<float> / 180.f;
        auto out = Vec2 {std::sin(angle), -std::cos(angle)};
        canvas.drawLine(position + out * (radius + 1.2f),
                        position + out * (radius + 2.8f),
                        0.45f,
                        hex(0xeee8d8));
    }

    canvas.fillCircle(position, radius + 0.7f, hex(0x08080a, 0.75f));

    if (!text.empty())
        label(text, position + Vec2 {0.f, radius + 4.6f});

    // Every knob stands differently, as if left there after the last song.
    auto setting = std::fmod(static_cast<float>(++knobCount) * 0.618f, 1.f);
    auto turned = -(2.f * setting - 1.f) * 0.8f * knobSweep;
    auto body = cachedMesh(
        keyOf("knob", style.diameter, style.height, style.isSkirted),
        [&]
        {
            return builder.mesh(
                "Knob", knobBody(style), capMaterial(CapColour::Black));
        });
    auto pointer = cachedMesh(
        keyOf("pointer", style.diameter, style.height, style.isSkirted),
        [&]
        {
            return builder.mesh(
                "Pointer", knobPointer(style), capMaterial(CapColour::White));
        });

    auto knobNode = builder.add(knobName, body, at(point(position), turnY(turned)), node);
    builder.add(knobName + " pointer", pointer, {}, knobNode);
    addControl(knobName,
               ControlKind::Knob,
               knobNode,
               {0.f, style.height * millimetre, 0.f});
}

void ControlPanel::button(const std::string& buttonName,
                          const Vec2& position,
                          const Vec2& capSize,
                          CapColour colour,
                          const std::string& text)
{
    auto hole = Box2 {position.x - 0.5f * capSize.x,
                      position.y - 0.5f * capSize.y,
                      capSize.x,
                      capSize.y};
    canvas.fillRoundedRect(hole.inset(-0.6f), 1.2f, hex(0x060607));

    if (!text.empty())
        label(text, position + Vec2 {0.f, 0.5f * capSize.y + 3.f});

    auto key = keyOf("button" + std::to_string(static_cast<int>(colour)),
                     capSize.x,
                     capSize.y);
    auto mesh = cachedMesh(
        key,
        [&]
        {
            return builder.mesh(
                "Button", buttonCap(capSize * millimetre), capMaterial(colour));
        });
    auto buttonNode = builder.add(buttonName, mesh, at(point(position)), node);
    addControl(buttonName, ControlKind::Button, buttonNode, {0.f, 0.0064f, 0.f});
}

void ControlPanel::slider(const std::string& sliderName,
                          const Vec2& position,
                          float travel,
                          float setting,
                          const std::string& text)
{
    canvas.fillRoundedRect(
        {position.x - 1.f, position.y - 0.5f * travel, 2.f, travel},
        1.f,
        hex(0x030303));

    for (int i = 0; i <= 10; ++i)
    {
        auto y = position.y + travel * (0.1f * static_cast<float>(i) - 0.5f) * 0.9f;
        auto reach = i % 5 == 0 ? 3.f : 2.f;
        canvas.drawLine({position.x + 4.f, y},
                        {position.x + 4.f + reach, y},
                        0.3f,
                        hex(0xd8d8d8, 0.8f));
    }

    if (!text.empty())
        label(text, position + Vec2 {0.f, 0.5f * travel + 4.f});

    auto mesh = cachedMesh(
        "slider",
        [&]
        {
            auto cap = roundedBox({0.0085f, 0.007f, 0.015f}, 0.0012f, 2);
            cap = transformed(std::move(cap), at({0.f, 0.0075f, 0.f}));
            Shapes::append(cap,
                           transformed(Shapes::chamferedBox({0.0018f, 0.006f, 0.005f},
                                                            0.0002f),
                                       at({0.f, 0.002f, 0.f})));
            return builder.mesh(
                "SliderCap", std::move(cap), capMaterial(CapColour::Black));
        });
    auto line = cachedMesh(
        "slider-line",
        [&]
        {
            return builder.mesh("SliderLine",
                                Shapes::chamferedBox({0.0086f, 0.0004f, 0.0011f}, 0.0001f),
                                capMaterial(CapColour::White));
        });

    auto y = position.y + travel * (0.5f - setting) * 0.85f;
    auto capNode = builder.add(sliderName, mesh, at(point({position.x, y})), node);
    builder.add(sliderName + " line", line, at({0.f, 0.0111f, 0.f}), capNode);
    addControl(sliderName, ControlKind::Slider, capNode, {0.f, 0.0112f, 0.f});
}

void ControlPanel::lamp(const Vec2& position, const Vec3& glow, bool isLit)
{
    canvas.fillCircle(position, 1.8f, hex(0x0a0a0c));
    auto key = keyOf("lamp", glow.x, glow.y + glow.z * 7.f, isLit);
    auto mesh = cachedMesh(
        key,
        [&]
        {
            auto dome = Shapes::lathe(
                Shapes::smoothProfile(
                    {{0.0013f, 0.f}, {0.0011f, 0.0009f}, {0.f, 0.0013f}}, 4),
                {.segments = 16});
            return builder.mesh(
                "Lamp", std::move(dome), builder.material(glowing(glow, isLit)));
        });
    builder.add("Lamp", mesh, at(point(position)), node);
}

void ControlPanel::screw(const Vec2& position)
{
    canvas.fillCircle(position, 2.1f, hex(0x0a0606, 0.8f));
    auto mesh = cachedMesh(
        "screw",
        [&]
        {
            auto head = Shapes::lathe({{0.f, 0.f},
                                       {0.0017f, 0.f},
                                       {0.0016f, 0.0006f},
                                       {0.0009f, 0.0007f},
                                       {0.0008f, 0.0001f},
                                       {0.f, 0.0001f}},
                                      {.segments = 16});
            return builder.mesh("Screw",
                                std::move(head),
                                builder.material(Materials::nickel(builder)));
        });
    builder.add("Screw", mesh, at(point(position)), node);
}

NodeHandle ControlPanel::display(const std::string& displayName,
                                 const Box2& box,
                                 const Canvas& picture,
                                 float brightness)
{
    auto bezel = capMaterial(CapColour::Black);
    auto place = point(box.centre(), 0.6f);
    auto width = box.width * millimetre;
    auto height = box.height * millimetre;
    builder.add(displayName + " bezel",
                Shapes::frame({width + 0.006f, height + 0.006f}, 0.0032f, 0.002f, 0.0006f),
                bezel,
                at(place, turnX(-90.f)),
                node);
    return builder.add(
        displayName,
        makePanel(width, height),
        screenMaterial(builder, toScreenImage(picture, displayName, brightness)),
        at(place, turnX(-90.f)),
        node);
}

void ControlPanel::finish(EACPModels::Material lacquer)
{
    auto surface = makePanel(size.x * millimetre, size.y * millimetre);

    // The lacquer's grain goes by metres, the picture once over everything.
    for (auto& vertex: surface.vertices)
    {
        vertex.uv1 = vertex.uv0;
        vertex.uv0 = {vertex.position.x, vertex.position.y};
    }

    lacquer.name = name;
    lacquer.baseColourFactor = {1.f, 1.f, 1.f, 1.f};
    lacquer.baseColourTexture = canvasTexture(builder, canvas, name);
    lacquer.baseColourTexture.texCoord = 1;
    builder.add(name + " surface",
                Shapes::withTangents(std::move(surface)),
                builder.material(std::move(lacquer)),
                at({}, turnX(-90.f)),
                node);
}

NodeHandle addTablet(StageBuilder& builder,
                     const std::string& name,
                     const Canvas& picture,
                     float brightness,
                     const TRS& placement,
                     NodeHandle parent)
{
    constexpr auto width = 0.243f;
    constexpr auto depth = 0.186f;
    auto tablet = builder.group(name, placement, parent);
    auto back = builder.material(Materials::brushedAluminium(builder));
    auto glass = builder.material(Materials::screenGlass(builder));

    builder.add(name + " back",
                transformed(Shapes::extrude(
                                Shapes::rectangleOutline({width, depth}, 0.011f, 8),
                                0.0075f,
                                {.edge = 0.0025f}),
                            at({}, turnX(-90.f))),
                back,
                at({0.f, 0.00375f, 0.f}),
                tablet);
    builder.add(name + " glass",
                transformed(Shapes::extrude(Shapes::rectangleOutline(
                                                {width - 0.002f, depth - 0.002f}, 0.010f, 8),
                                            0.0012f,
                                            {.edge = 0.0004f, .edgeSegments = 1}),
                            at({}, turnX(-90.f))),
                glass,
                at({0.f, 0.0076f, 0.f}),
                tablet);
    builder.add(name + " picture",
                makePanel(0.197f, 0.148f),
                screenMaterial(builder, toScreenImage(picture, name, brightness)),
                at({0.f, 0.0084f, 0.f}, turnX(-90.f)),
                tablet);
    return tablet;
}

void addSquareTube(StageBuilder& builder,
                   const std::string& name,
                   const Vec3& from,
                   const Vec3& to,
                   float width,
                   NodeHandle parent)
{
    auto paint = builder.material(Materials::powderCoat(builder));
    auto cap = builder.material(Materials::rubber(builder));
    auto along = normalize(to - from);
    auto up = std::abs(along.y) > 0.9f ? Vec3 {0.f, 0.f, 1.f} : Vec3 {0.f, 1.f, 0.f};
    auto section = Shapes::rectangleOutline({width, width}, 0.15f * width, 4);
    auto settings = Shapes::SweepSettings {.smooth = false,
                                           .startCap = Shapes::Cap::Flat,
                                           .endCap = Shapes::Cap::Flat,
                                           .capEdge = 0.001f,
                                           .capSegments = 2,
                                           .up = up};
    builder.add(name, Shapes::sweepSection({from, to}, section, settings), paint, {}, parent);

    auto wide = width + 0.005f;
    auto capSection = Shapes::rectangleOutline({wide, wide}, 0.2f * wide, 4);
    settings.capEdge = 0.002f;
    auto caps = Shapes::sweepSection(
        {from - along * 0.004f, from + along * 0.03f}, capSection, settings);
    Shapes::append(caps,
                   Shapes::sweepSection(
                       {to - along * 0.03f, to + along * 0.004f}, capSection, settings));
    builder.add(name + " caps", std::move(caps), cap, {}, parent);
}

void addLead(StageBuilder& builder,
             const std::string& name,
             const Vec3& socket,
             const Vec3& floorEnd,
             NodeHandle parent)
{
    auto rubber = builder.material(Materials::rubber(builder));
    constexpr auto radius = 0.0032f;
    auto out = Vec3 {0.f, 0.f, -1.f};
    auto half = lerp(socket, floorEnd, 0.5f);

    auto lead = Shapes::sweep({socket + out * 0.03f,
                               socket + out * 0.055f + Vec3 {0.f, -0.012f, 0.f},
                               Vec3 {socket.x + 0.01f, socket.y - 0.16f, socket.z - 0.075f},
                               Vec3 {half.x, half.y - 0.1f, socket.z - 0.05f},
                               floorEnd + Vec3 {-0.02f, 0.02f, 0.05f},
                               floorEnd + Vec3 {0.f, radius, 0.f}},
                              radius,
                              {.around = 10});
    Shapes::append(lead,
                   Shapes::sweep({socket, socket + out * 0.034f},
                                 0.0062f,
                                 {.scales = {1.f, 1.f, 0.7f},
                                  .smooth = false,
                                  .startCap = Shapes::Cap::Flat,
                                  .around = 16}));
    builder.add(name, std::move(lead), rubber, {}, parent);
}
} // namespace Avenger::Props
