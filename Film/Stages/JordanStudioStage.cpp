#include "Film/Stages/JordanStudioStage.h"

#include "Film/Characters/Cast.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

namespace Avenger
{
namespace
{
using namespace Props;

constexpr auto tableTop = Vec3 {0.f, 0.72f, 0.9f};

JordanStudioStage& parts()
{
    static auto handles = JordanStudioStage {};
    return handles;
}

template <typename Enum>
std::size_t indexOf(Enum value)
{
    return static_cast<std::size_t>(value);
}

TRS under(const TRS& parent, const TRS& child)
{
    return {.translation = parent.translation + parent.rotation * child.translation,
            .rotation = parent.rotation * child.rotation};
}

class LightRig
{
public:
    explicit LightRig(StageBuilder& builderToUse)
        : builder(builderToUse)
    {
    }

    void build()
    {
        addWorkstationLeft();
        addWorkstationRight();
        addTablet();
        addSynth();
        addFloor();
        addDesk();
    }

private:
    static constexpr auto cool = Vec3 {0.82f, 0.91f, 1.f};
    static constexpr auto white = Vec3 {1.f, 0.97f, 0.93f};
    static constexpr auto warm = Vec3 {1.f, 0.88f, 0.74f};

    void begin(JordanStudioLights which, const std::string& name)
    {
        isOn = which == JordanStudioLights::WorkstationLeft;
        set = &parts().lights[indexOf(which)];
        set->group = builder.group(name + "Lights", {}, parts().set.root);
        prefix = name;
    }

    NodeHandle lamp(const std::string& name,
                    const Vec3& colour,
                    float intensity,
                    const Vec3& from,
                    const Vec3& target,
                    float inner,
                    float outer,
                    float size)
    {
        return builder.spot({.name = prefix + name,
                             .colour = colour,
                             .intensity = intensity,
                             .size = size,
                             .isOn = isOn},
                            from,
                            target,
                            inner,
                            outer,
                            set->group);
    }

    // Without shadows, for the edges of black things.
    void soft(const std::string& name,
              const Vec3& colour,
              float intensity,
              const Vec3& from,
              const Vec3& target,
              const Vec2& size)
    {
        builder.rect({.name = prefix + name,
                      .colour = colour,
                      .intensity = intensity,
                      .castsShadows = false,
                      .isOn = isOn},
                     from,
                     target,
                     size,
                     set->group);
    }

    // The white lamp over the keyboards in the back corner, and the monitor.
    void addBackCorner(float strength)
    {
        lamp("RackLamp", white, 6.f * strength, {-2.2f, 1.6f, -1.02f}, {-2.02f, 0.9f, -0.85f}, 40.f, 72.f, 0.06f);
        soft("MonitorGlow", {0.8f, 0.95f, 0.95f}, 0.12f, {-0.55f, 1.42f, -0.46f}, {0.4f, 1.2f, -0.1f}, {0.35f, 0.29f});
    }

    // Just above the usual camera: what the workstation's end, which faces it,
    // and its near edges reflect.
    void addStrip()
    {
        soft("Strip", cool, 5.f, {-0.1f, 1.75f, 1.75f}, {-0.2f, 1.08f, -0.1f}, {1.f, 0.12f});
    }

    void addWorkstationLeft()
    {
        begin(JordanStudioLights::WorkstationLeft, "WorkstationLeft");
        set->key = lamp("Key", white, 34.f, {-1.45f, 2.3f, 1.05f}, {-0.1f, 1.1f, -0.9f}, 24.f, 58.f, 0.12f);
        soft("Rim", cool, 1.8f, {2.3f, 2.3f, -1.9f}, {0.f, 0.9f, -0.5f}, {0.5f, 0.4f});
        soft("Fill", white, 1.4f, {0.f, 2.55f, 0.2f}, {0.f, 0.f, 0.f}, {2.4f, 2.4f});
        addStrip();
        addBackCorner(1.f);
    }

    void addWorkstationRight()
    {
        begin(JordanStudioLights::WorkstationRight, "WorkstationRight");
        set->key = lamp("Key", white, 34.f, {1.2f, 2.3f, 1.4f}, {-0.15f, 1.1f, -0.9f}, 24.f, 56.f, 0.16f);
        soft("Rim", cool, 1.6f, {-2.2f, 2.35f, -1.5f}, {-0.2f, 1.f, -0.7f}, {0.5f, 0.4f});
        soft("Window", {0.55f, 0.78f, 1.f}, 1.2f, {2.1f, 2.2f, -2.3f}, {0.9f, 1.f, -1.4f}, {0.6f, 0.42f});
        soft("Fill", white, 1.4f, {0.f, 2.55f, 0.2f}, {0.f, 0.f, 0.f}, {2.4f, 2.4f});
        addStrip();
        addBackCorner(0.5f);
    }

    // The key is for the lap; the table has a weak cool lamp and a soft sheen.
    void addTablet()
    {
        begin(JordanStudioLights::Tablet, "Tablet");
        set->key = lamp("Key", warm, 1.6f, {2.2f, 2.3f, 0.4f}, {1.45f, 0.65f, 1.1f}, 14.f, 34.f, 0.1f);
        lamp("TableLamp", cool, 1.6f, {-0.95f, 1.75f, 1.15f}, {-0.1f, 0.72f, 0.9f}, 12.f, 34.f, 0.2f);
        soft("Sheen", cool, 0.55f, {-0.4f, 1.6f, -0.2f}, {0.15f, 0.7f, 0.95f}, {0.8f, 0.3f});
    }

    void addSynth()
    {
        begin(JordanStudioLights::Synth, "Synth");
        set->key = lamp("Key", warm, 24.f, {-1.2f, 2.5f, 2.25f}, {-1.65f, 0.85f, 1.05f}, 12.f, 40.f, 0.1f);
        soft("Rim", cool, 0.8f, {-1.f, 2.2f, 0.f}, {-1.8f, 0.9f, 0.9f}, {0.5f, 0.3f});
        soft("Fill", white, 0.5f, {-1.f, 2.55f, 0.6f}, {-1.4f, 0.f, 0.8f}, {1.8f, 1.8f});
    }

    void addFloor()
    {
        begin(JordanStudioLights::Floor, "Floor");
        set->key = lamp("Key", cool, 15.f, {1.05f, 2.5f, 0.45f}, {1.05f, 0.6f, 1.1f}, 22.f, 58.f, 0.1f);
        lamp("CarpetKey", white, 7.f, {0.35f, 2.5f, -0.1f}, {0.8f, 0.3f, -0.4f}, 18.f, 46.f, 0.12f);
        soft("Rim", cool, 1.4f, {-0.9f, 2.2f, 1.5f}, {1.f, 0.8f, 1.2f}, {0.6f, 0.4f});
        soft("FarLamp", warm, 0.5f, {1.95f, 1.5f, 2.3f}, {1.1f, 0.9f, 1.f}, {0.5f, 0.4f});
        soft("Fill", white, 0.7f, {0.6f, 2.55f, 0.4f}, {0.6f, 0.f, 0.4f}, {2.f, 2.f});
    }

    void addDesk()
    {
        begin(JordanStudioLights::Desk, "Desk");
        set->key = lamp("Key", {1.f, 0.46f, 0.32f}, 4.2f, {2.35f, 2.35f, 1.55f}, {1.8f, 0.7f, 1.f}, 14.f, 40.f, 0.1f);
        soft("Rim", {0.62f, 0.76f, 1.f}, 0.5f, {0.3f, 2.3f, 2.2f}, {1.4f, 0.8f, 1.1f}, {0.6f, 0.4f});
        soft("Fill", cool, 0.15f, {1.4f, 2.55f, 0.6f}, {1.5f, 0.f, 0.9f}, {1.8f, 1.8f});
    }

    StageBuilder& builder;
    JordanStudioLightSet* set = nullptr;
    std::string prefix;
    bool isOn = false;
};

class JordanStudio final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        parts() = {};
        parts().set = Sets::addJordanStudio(
            builder,
            {.cupboardDoorAngle = 0.f,
             .lighting = {.workstation = 0.f,
                          .rack = 0.f,
                          .desk = 0.f,
                          .synth = 0.f,
                          .fill = 0.f}});
        addInstruments(builder);
        addDarkTable(builder);
        addTablet(builder);
        LightRig {builder}.build();

        parts().jordan = builder.group("Jordan");
        auto jordan = Characters::castFigure(Characters::CastMember::Jordan);
        jordan.parent = parts().jordan;
        parts().jordanFigure = Characters::addFigure(builder, jordan);
    }

    void pose(double, StagePose& pose) const override
    {
        const auto& stage = parts();
        pose.hide(stage.tablet.root);
        pose.hide(stage.darkTable);

        for (auto part: stage.tabletCable)
            pose.hide(part);

        // Shown by the takes he is in.
        pose.hide(stage.jordan);
    }

private:
    // The anchors look at the player from the instrument; these props look away.
    static void addInstruments(StageBuilder& builder)
    {
        auto& stage = parts();
        auto turned = at({}, turnY(180.f));
        stage.workstation = addWorkstation(builder,
                                           {.keyTopHeight = jordanWorkstationKeyHeight},
                                           turned,
                                           stage.set.workstation.node);
        stage.synthStation =
            addSynthStation(builder, {.tablet = false}, turned, stage.set.synth.node);
    }

    static void addDarkTable(StageBuilder& builder)
    {
        auto& stage = parts();
        stage.darkTable = builder.group("DarkTable", at(tableTop));
        auto wood = Materials::wood(builder, {.tone = Materials::WoodTone::Walnut});
        wood.baseColourFactor = {0.12f, 0.12f, 0.13f, 1.f};
        builder.add("DarkTableTop",
                    Shapes::roundedBox({1.2f, 0.03f, 0.8f}, 0.004f, 2),
                    builder.material(std::move(wood)),
                    at({0.f, -0.015f, 0.f}),
                    stage.darkTable);

        // Left of the tablet's picture, as the camera of shot 001 sees it.
        stage.tableKeyboard = builder.group(
            "TableKeyboard", at({-0.5f * ipadSize.x - 0.012f, 0.f, 0.f}), stage.darkTable);
        builder.add("PaleBoard",
                    Shapes::roundedBox({0.3f, 0.01f, 0.7f}, 0.002f, 2),
                    builder.material(Materials::wood(builder, {.tone = Materials::WoodTone::Birch})),
                    at({-0.15f, 0.005f, 0.f}),
                    stage.tableKeyboard);
        auto key = builder.mesh("TableKey",
                                Shapes::roundedBox({0.0165f, 0.007f, 0.0165f}, 0.002f, 2),
                                builder.material(Materials::mattePlastic(builder, {0.72f, 0.73f, 0.74f})));

        for (int row = 0; row < 5; ++row)
            for (int i = 0; i < 14; ++i)
                builder.add("TableKey",
                            key,
                            at({-0.014f - 0.019f * static_cast<float>(row),
                                0.0135f,
                                -0.1f + 0.019f * static_cast<float>(i)}),
                            stage.tableKeyboard);
    }

    static void addTablet(StageBuilder& builder)
    {
        auto& stage = parts();
        stage.tablet = addIPad(builder, {.dockCable = true});
        findTabletParts(builder);

        const auto& set = stage.set;
        auto on = [](const Sets::StudioAnchor& anchor)
        { return at(anchor.position, turnY(anchor.facing)); };

        // On the keys, and a little towards the treble.
        auto& places = stage.places;
        places[indexOf(JordanTabletPlace::SynthKeys)] =
            inStage(builder,
                    stage.synthStation.lower.instrument,
                    at({0.12f, 0.0175f, 0.f}, turnX(1.2f)));
        places[indexOf(JordanTabletPlace::DeskKeys)] = on(set.tabletOnDeskKeys);

        // Laps, seen from their owners: ahead of the hips, the far edge raised.
        auto lap = [&](const Sets::StudioAnchor& zone, const Vec3& ahead, float tilt)
        { return under(on(zone), at(ahead, turnY(180.f) * turnX(tilt))); };
        places[indexOf(JordanTabletPlace::DeskLap)] =
            lap(set.deskZone, {0.f, 0.19f, 0.36f}, 22.f);
        places[indexOf(JordanTabletPlace::SeatLap)] =
            lap(set.floorZone, {0.f, 0.17f, 0.34f}, 12.f);
        places[indexOf(JordanTabletPlace::CarpetLap)] =
            lap(set.carpetZone, {0.f, 0.2f, 0.32f}, 14.f);
        places[indexOf(JordanTabletPlace::DarkTable)] = at(tableTop);
    }

    // What the tablet's own struct has no handles for.
    static void findTabletParts(StageBuilder& builder)
    {
        auto& stage = parts();
        const auto& model = builder.getModel();

        for (const auto& screen: stage.tablet.screens)
        {
            const auto& mesh = model.meshes[model.nodes[screen.node.index].meshIndex];
            stage.screenGlows.push_back({mesh.primitives[0].materialIndex});
        }

        for (int i = 0; i < static_cast<int>(model.nodes.size()); ++i)
        {
            const auto& node = model.nodes[i];

            if (node.parent != stage.tablet.root.index)
                continue;

            auto name = std::string_view {node.name};

            if (node.lightIndex >= 0)
                stage.tabletSpill = {i};
            else if (name == "DockCable" || name.starts_with("DockPlug"))
                stage.tabletCable.push_back({i});
        }
    }

    static TRS inStage(StageBuilder& builder, NodeHandle parent, TRS place)
    {
        const auto& nodes = builder.getModel().nodes;

        for (int i = parent.index; i >= 0; i = nodes[i].parent)
            place = under(nodes[i].local, place);

        return place;
    }
};

Vec3 mixed(const Vec3& a, const Vec3& b, float share)
{
    return a * (1.f - share) + b * share;
}
} // namespace

const JordanStudioLightSet& JordanStudioStage::lightsOf(JordanStudioLights which) const
{
    return lights[indexOf(which)];
}

const TRS& JordanStudioStage::placeOf(JordanTabletPlace place) const
{
    return places[indexOf(place)];
}

const JordanStudioStage& jordanStudioStage()
{
    findStage(jordanStudioStageId);
    return parts();
}

void useLights(StagePose& pose, const JordanStudioStage& stage, JordanStudioLights which)
{
    for (const auto& set: stage.lights)
        pose.switchOff(set.group);

    pose.switchOn(stage.lightsOf(which).group);
}

void placeTablet(StagePose& pose, const JordanStudioStage& stage, JordanTabletPlace place)
{
    pose.show(stage.tablet.root);
    pose.place(stage.tablet.root, stage.placeOf(place));
    place == JordanTabletPlace::DarkTable ? pose.show(stage.darkTable)
                                          : pose.hide(stage.darkTable);
}

void showTabletCable(StagePose& pose, const JordanStudioStage& stage)
{
    for (auto part: stage.tabletCable)
        pose.show(part);
}

Vec3 tabletSpillColour(IPadScreen screen)
{
    switch (screen)
    {
        case IPadScreen::Start:
        case IPadScreen::Recording:
            return {0.45f, 0.58f, 1.f};
        case IPadScreen::KeysBlue:
            return {0.3f, 0.45f, 1.f};
        case IPadScreen::LeadBlue:
            return {0.5f, 0.66f, 1.f};
        case IPadScreen::LeadViolet:
            return {0.68f, 0.5f, 1.f};
        case IPadScreen::LeadMagenta:
            return {1.f, 0.32f, 0.62f};
    }

    return {1.f, 1.f, 1.f};
}

void showTabletScreen(StagePose& pose, const JordanStudioStage& stage, IPadScreen screen, float glow)
{
    showIPadScreen(pose, stage.tablet, screen);

    for (std::size_t i = 0; i < stage.screenGlows.size(); ++i)
        if (stage.tablet.screens[i].screen == screen)
            pose.scaleGlow(stage.screenGlows[i], glow);

    pose.setLightColour(stage.tabletSpill, tabletSpillColour(screen));
    pose.scaleLight(stage.tabletSpill, glow);
}

IPadScreen endCardScreen(double filmTime)
{
    return filmTime < endCardTurnsMagenta ? IPadScreen::LeadBlue : IPadScreen::LeadMagenta;
}

void showEndCardScreen(StagePose& pose, const JordanStudioStage& stage, double filmTime, float glow)
{
    showTabletScreen(pose, stage, endCardScreen(filmTime), glow);

    // The light on his hands goes over in the 0.2 s that the video takes.
    auto share = std::clamp(static_cast<float>((filmTime - endCardTurnsMagenta + 0.1) / 0.2), 0.f, 1.f);
    pose.setLightColour(stage.tabletSpill,
                        mixed(tabletSpillColour(IPadScreen::LeadBlue),
                              tabletSpillColour(IPadScreen::LeadMagenta),
                              share));
    pose.lightingCue(filmTime < endCardTurnsMagenta ? 0 : 1);
}

void openCupboard(StagePose& pose, const JordanStudioStage& stage, float degrees)
{
    pose.turn(stage.set.cupboardDoor, turnY(-degrees));
}

AVENGER_STAGE(jordanStudioStageId, JordanStudio)
} // namespace Avenger
