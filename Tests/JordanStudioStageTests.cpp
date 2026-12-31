#include "Film/Stages/JordanStudioCast.h"

#include "Film/Characters/Cast.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <EACPModels/Shadows/ShadowMaths.h>

#include <NanoTest/NanoTest.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using Props::IPadScreen;

namespace
{
constexpr JordanStudioLights allLights[] = {JordanStudioLights::WorkstationLeft,
                                            JordanStudioLights::WorkstationRight,
                                            JordanStudioLights::Tablet,
                                            JordanStudioLights::Synth,
                                            JordanStudioLights::Floor,
                                            JordanStudioLights::Desk};

const BuiltStage& builtStage()
{
    static const auto* stage = []
    {
        auto start = std::chrono::steady_clock::now();
        const auto* built = findStage(jordanStudioStageId);
        auto taken = std::chrono::steady_clock::now() - start;
        std::printf("jordan-studio: built in %.2f s\n",
                    std::chrono::duration<double>(taken).count());
        return built;
    }();
    return *stage;
}

bool isBelow(const EACPModels::Model& model, int node, NodeHandle parent)
{
    for (; node >= 0; node = model.nodes[node].parent)
        if (node == parent.index)
            return true;

    return false;
}

// How many of these lights shine, by the set they belong to; -1 is no set.
std::multiset<int> litSets(const StageLighting& lighting)
{
    const auto& stage = jordanStudioStage();
    const auto& model = builtStage().getModel();
    auto found = std::multiset<int> {};

    for (const auto& light: lighting.lights)
    {
        auto set = -1;

        for (int i = 0; i < jordanStudioLightSets; ++i)
            if (isBelow(model, light.node, stage.lights[static_cast<std::size_t>(i)].group))
                set = i;

        found.insert(set);
    }

    return found;
}

// Hidden nodes are left as specks a millimetre wide.
bool isShown(const EACPModels::EvaluatedPose& pose, NodeHandle node)
{
    auto world = pose.worldMatrixOf(node.index);
    auto x = transformPoint(world, {1.f, 0.f, 0.f}) - transformPoint(world, {});
    return length(x) > 1e-2f;
}

auto stageBuilds = test("JordanStudioStage/buildsWithValidHandles") = []
{
    const auto& model = builtStage().getModel();
    const auto& stage = jordanStudioStage();

    for (auto node: {stage.set.root,
                     stage.set.cupboardDoor,
                     stage.set.seat,
                     stage.set.synthStool,
                     stage.set.monitor,
                     stage.workstation.root,
                     stage.workstation.instrument,
                     stage.workstation.stand,
                     stage.workstation.tablet,
                     stage.synthStation.root,
                     stage.synthStation.desk,
                     stage.synthStation.synth.instrument,
                     stage.synthStation.lower.instrument,
                     stage.tablet.root,
                     stage.tabletSpill,
                     stage.darkTable,
                     stage.tableKeyboard,
                     stage.jordan})
        check(node.isValid());

    for (const auto& set: stage.lights)
        check(set.group.isValid() && set.key.isValid());

    check(stage.tabletCable.size() == 3);
    check(stage.tablet.screens.size() == Props::allIPadScreens().size());
    check(stage.screenGlows.size() == stage.tablet.screens.size());

    auto triangles = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                triangles += Shapes::triangleCount(primitive);

    // Uncompressed with mipmaps, which is about what the GPU holds.
    auto textureBytes = 0.0;

    for (const auto& image: model.images)
        textureBytes += image.width * 4.0 * image.height * 4.0 / 3.0;

    auto meshBytes = 0.0;

    for (const auto& mesh: model.meshes)
        for (const auto& primitive: mesh.primitives)
            meshBytes += static_cast<double>(primitive.vertices.size()) * sizeof(EACPModels::Vertex)
                         + static_cast<double>(primitive.indices.size()) * 4.0;

    std::printf("jordan-studio: %d triangles, %d textures of %.0f MB, meshes of %.0f MB\n",
                triangles,
                static_cast<int>(model.images.size()),
                textureBytes / 1e6,
                meshBytes / 1e6);
    check(triangles < 900'000);
};

auto oneLightSet = test("JordanStudioStage/useLightsLeavesOneSetOn") = []
{
    const auto& built = builtStage();
    auto isOnly = [](const std::multiset<int>& lit, int set)
    { return !lit.empty() && lit.count(set) == lit.size(); };

    check(isOnly(litSets(built.frameAt(10.0).lighting), 0));

    for (auto which: allLights)
    {
        auto frame = built.frameAt(10.0,
                                   [&](double, StagePose& pose)
                                   { useLights(pose, jordanStudioStage(), which); });
        check(isOnly(litSets(frame.lighting), static_cast<int>(which)));

        auto lights = punctualLights(frame.lighting);
        auto slots = EACPModels::assignShadowSlots(lights);

        // Every lamp that is to have a shadow gets one.
        for (int i = 0; i < static_cast<int>(lights.size()); ++i)
        {
            if (lights[i].type == EACPModels::LightType::Spot && lights[i].castsShadows)
                check(slots[i].kind == EACPModels::ShadowKind::Spot);
        }
    }
};

auto tabletHidden = test("JordanStudioStage/hidesTabletTableAndPerformer") = []
{
    const auto& stage = jordanStudioStage();
    auto frame = builtStage().frameAt(10.0);
    check(!isShown(frame.pose, stage.tablet.root));
    check(!isShown(frame.pose, stage.darkTable));
    check(!isShown(frame.pose, stage.jordan));
    check(isShown(frame.pose, stage.workstation.root));

    for (const auto& light: frame.lighting.lights)
        check(light.node != stage.tabletSpill.index);
};

auto oneScreen = test("JordanStudioStage/showsOneScreenWithItsLight") = []
{
    const auto& stage = jordanStudioStage();

    for (const auto& wanted: stage.tablet.screens)
    {
        auto frame = builtStage().frameAt(
            10.0,
            [&](double, StagePose& pose)
            {
                placeTablet(pose, stage, JordanTabletPlace::DeskKeys);
                showTabletScreen(pose, stage, wanted.screen, 0.5f);
            });

        for (const auto& entry: stage.tablet.screens)
            check(isShown(frame.pose, entry.node) == (entry.screen == wanted.screen));

        auto spills = 0;

        for (const auto& light: frame.lighting.lights)
            if (light.node == stage.tabletSpill.index)
            {
                ++spills;
                check(length(light.light.colour - tabletSpillColour(wanted.screen)) < 1e-3f);
            }

        check(spills == 1);
    }
};

auto endCardTurns = test("JordanStudioStage/endCardTurnsMagenta") = []
{
    check(endCardScreen(191.0) == IPadScreen::LeadBlue);
    check(endCardScreen(191.4) == IPadScreen::LeadMagenta);

    auto cueAt = [](double filmTime)
    {
        return builtStage()
            .frameAt(filmTime,
                     [](double time, StagePose& pose)
                     { showEndCardScreen(pose, jordanStudioStage(), time); })
            .lighting.cue;
    };
    check(cueAt(191.0) != cueAt(191.4));
};

// The picture's bottom is on the player's side, and the glass looks up.
auto tabletPlaces = test("JordanStudioStage/tabletFacesItsPlayer") = []
{
    const auto& stage = jordanStudioStage();
    auto facesZone = [&](JordanTabletPlace place, const Sets::StudioAnchor& zone)
    {
        const auto& tablet = stage.placeOf(place);
        auto towards = zone.position - tablet.translation;
        auto bottom = tablet.rotation * Vec3 {0.f, 0.f, 1.f};
        auto up = tablet.rotation * Vec3 {0.f, 1.f, 0.f};
        check(bottom.x * towards.x + bottom.z * towards.z > 0.f);
        check(up.y > 0.8f);
    };
    facesZone(JordanTabletPlace::SynthKeys, stage.set.synthZone);
    facesZone(JordanTabletPlace::DeskKeys, stage.set.deskZone);
    facesZone(JordanTabletPlace::DeskLap, stage.set.deskZone);
    facesZone(JordanTabletPlace::SeatLap, stage.set.floorZone);
    facesZone(JordanTabletPlace::CarpetLap, stage.set.carpetZone);
};

// The instruments' own player side is where the performer's zones are.
auto playersSide = test("JordanStudioStage/instrumentsFaceTheirPlayers") = []
{
    const auto& stage = jordanStudioStage();
    auto pose = builtStage().poseAt(10.0);
    auto isPlayedFrom = [&](const Props::KeyboardParts& keyboard, const Sets::StudioAnchor& zone)
    {
        auto world = pose.worldMatrixOf(keyboard.root.index);
        auto player = transformPoint(world, keyboard.playerPosition);
        player.y = zone.position.y;
        check(length(player - zone.position) < 0.35f);
    };
    isPlayedFrom(stage.workstation, stage.set.workstationZone);
    isPlayedFrom(stage.synthStation.lower, stage.set.synthZone);

    check(std::abs(stage.workstation.keyTopHeight - jordanWorkstationKeyHeight) < 1e-4f);
};

struct Situation
{
    const char* name;
    FigurePose (*poseOf)(const JordanStudioStage&, const JordanOptions&);
    const char* usualHead;
};

constexpr Situation situations[] = {{"standing", jordanStanding, "headphones"},
                                    {"kneeling", jordanKneeling, "headphones"},
                                    {"low-seat", jordanOnLowSeat, "none"},
                                    {"carpet", jordanOnCarpet, "none"},
                                    {"desk", jordanAtDesk, "none"},
                                    {"synth", jordanAtSynth, "none"},
                                    {"hands-only", jordanHandsOnly, "none"}};

// 0 to 1 across and down the native frame; nothing behind the camera.
std::optional<Vec2> inFrame(const CameraPose& camera, const Vec3& point)
{
    auto forward = normalize(camera.target - camera.eye);
    auto right = normalize(cross(forward, Vec3 {0.f, 1.f, 0.f}));
    auto up = cross(right, forward);
    auto roll = Quat::fromAxisAngle(forward, camera.roll * 3.14159265f / 180.f);
    auto to = point - camera.eye;
    auto deep = dot(to, forward);

    if (deep < 0.01f)
        return {};

    auto half = deep * std::tan(0.5f * camera.fieldOfView * 3.14159265f / 180.f);
    return Vec2 {0.5f + 0.5f * dot(to, roll * right) / (half * 16.f / 9.f),
                 0.5f - 0.5f * dot(to, roll * up) / half};
}

Vec3 jointAt(const FigurePose& pose, Joint joint)
{
    const auto& skeleton = jordanStudioStage().jordanFigure.body.skeleton;
    return combined(pose.place, placementsOf(skeleton, pose.body)[indexOf(joint)]).translation;
}

auto performerExists = test("JordanStudioStage/performerIsBuiltUnderItsGroup") = []
{
    const auto& stage = jordanStudioStage();
    const auto& figure = stage.jordanFigure;
    check(figure.root.isValid() && figure.head.root.isValid());
    check(isBelow(builtStage().getModel(), figure.root.index, stage.jordan));
    check(!isShown(builtStage().frameAt(10.0).pose, figure.root));
};

auto performerShown = test("JordanStudioStage/performerWearsWhatIsAskedFor") = []
{
    const auto& stage = jordanStudioStage();

    for (const auto& situation: situations)
    {
        auto pose = situation.poseOf(stage, {});
        check(pose.accessories == accessoryOf(CastMember::Jordan, situation.usualHead));
        check(situation.poseOf(stage, {.head = JordanHead::Headphones}).accessories
              == accessoryOf(CastMember::Jordan, "headphones"));
        check(situation.poseOf(stage, {.head = JordanHead::Bare}).accessories
              == accessoryOf(CastMember::Jordan, "none"));
        check(situation.poseOf(stage, {.head = JordanHead::HeadphonesAndGlasses}).accessories
              == accessoryOf(CastMember::Jordan, "headphones-glasses"));

        auto frame = builtStage().frameAt(
            10.0, [&](double, StagePose& stagePose) { showJordan(stagePose, stage, pose); });
        check(isShown(frame.pose, stage.jordanFigure.root));
    }
};

auto performerReachesKeys = test("JordanStudioStage/performerReachesTheWorkstation") = []
{
    const auto& stage = jordanStudioStage();
    auto place = workstationPlace(stage);

    // The helper's place is where the instrument is drawn.
    auto world = builtStage().poseAt(10.0).worldMatrixOf(stage.workstation.root.index);
    const auto& centre = stage.workstation.keyboardCentre;
    check(length(transformPoint(world, centre) - combined(place, at(centre)).translation) < 1e-3f);

    // Standing anywhere in the middle, kneeling in the bass.
    struct Reach
    {
        FigurePose pose;
        std::vector<int> notes;
        JordanKeys keys;
    };

    for (const auto& reach: {Reach {jordanStanding(stage), {55, 60, 64, 67, 72}, {}},
                             Reach {jordanKneeling(stage), {31, 36, 40, 45, 50}, {.left = 31, .right = 50, .tilt = 25.f}}})
    {
        for (auto side: {Side::Left, Side::Right})
            for (auto note: reach.notes)
            {
                auto reaching = reach.pose;
                auto key = combined(place, at(stage.workstation.findKey(note)->fingertip));
                auto held = place.rotation * turnX(-reach.keys.tilt);
                auto miss = touchWith(stage.jordanFigure,
                                      reaching,
                                      side,
                                      Finger::Middle,
                                      key.translation,
                                      held * Vec3 {0.f, -1.f, 0.f},
                                      {.fingers = held * Vec3 {0.f, 0.f, 1.f}});
                check(miss < 0.003f);
            }

        auto pose = reach.pose;
        check(handsOverKeys(stage, pose, stage.workstation, place, reach.keys) < 0.003f);
    }
};

auto tabletOnLap = test("JordanStudioStage/tabletLiesOnTheLap") = []
{
    const auto& stage = jordanStudioStage();

    for (auto poseOf: {jordanOnLowSeat, jordanOnCarpet, jordanAtDesk})
        for (auto turn: {0.f, 35.f})
        {
            auto pose = poseOf(stage, {.shift = {0.1f, 0.f, -0.05f}, .turn = turn});
            auto tablet = lapTablet(stage, pose);
            auto halfDepth = 0.5f * Props::ipadSize.z;

            // Between the hips and the knees, the near edge on the thighs and the
            // far one not below them.
            auto hips = (jointAt(pose, Joint::LeftThigh) + jointAt(pose, Joint::RightThigh)) * 0.5f;
            auto knees = (jointAt(pose, Joint::LeftShin) + jointAt(pose, Joint::RightShin)) * 0.5f;
            auto along = normalize(knees - hips);
            auto above = [&](float z)
            {
                auto from = combined(tablet, at({0.f, 0.f, z})).translation - hips;
                return length(from - along * dot(from, along));
            };
            auto ahead = dot(tablet.translation - hips, along);
            check(above(halfDepth) > 0.07f && above(halfDepth) < 0.11f);
            check(above(-halfDepth) > 0.07f && above(-halfDepth) < 0.17f);
            check(ahead > 0.2f && ahead < length(knees - hips));

            // The glass looks up and to his face.
            auto glass = tablet.rotation * Vec3 {0.f, 1.f, 0.f};
            auto eyes = pointsOf(stage.jordanFigure, pose).eyes[0];
            check(dot(glass, normalize(eyes - tablet.translation)) > 0.75f);

            check(handsOverTablet(stage, pose, tablet) < 0.003f);
        }
};

auto movesUnderTablet = test("JordanStudioStage/movesUnderAFittedTablet") = []
{
    const auto& stage = jordanStudioStage();
    const auto& tablet = stage.placeOf(JordanTabletPlace::SeatLap);
    auto pose = underTablet(stage, jordanOnLowSeat(stage, {.turn = 50.f}), tablet);
    auto lap = lapTablet(stage, pose);
    check(std::hypot(lap.translation.x - tablet.translation.x,
                     lap.translation.z - tablet.translation.z)
          < 1e-3f);
    auto bottom = lap.rotation * Vec3 {0.f, 0.f, 1.f};
    auto wanted = tablet.rotation * Vec3 {0.f, 0.f, 1.f};
    check(std::abs(bottom.x * wanted.z - bottom.z * wanted.x) < 1e-3f);
};

auto handsAlone = test("JordanStudioStage/handsOnlyKeepsHeadAndBodyOutOfView") = []
{
    const auto& stage = jordanStudioStage();
    auto pose = jordanHandsOnly(stage);
    auto points = pointsOf(stage.jordanFigure, pose);

    for (const auto* name: {"ipad/touch-keys-hands", "ipad/start-screen"})
    {
        const auto* take = findTake(name);
        check(take != nullptr);

        if (take == nullptr)
            continue;

        auto camera = cameraAt(*take, 30.0);
        auto isSeen = [&](const Vec3& point, float margin)
        {
            auto seen = inFrame(camera, point);
            return seen && seen->x > -margin && seen->x < 1.f + margin && seen->y > -margin
                   && seen->y < 1.f + margin;
        };

        for (auto point: {points.eyes[0],
                          points.eyes[1],
                          points.mouth.translation,
                          points.shoulderTops[0],
                          points.shoulderTops[1],
                          jointAt(pose, Joint::Head),
                          jointAt(pose, Joint::Neck),
                          jointAt(pose, Joint::Chest),
                          jointAt(pose, Joint::SpineLow)})
            check(!isSeen(point, 0.15f));
    }

    auto camera = cameraAt(*findTake("ipad/touch-keys-hands"), 30.0);

    for (auto side: {Side::Left, Side::Right})
    {
        auto tip = fingertipOf(stage.jordanFigure, pose, side, Finger::Middle).position;
        auto seen = inFrame(camera, tip);
        check(seen && seen->x > 0.f && seen->x < 1.f && seen->y > 0.f && seen->y < 1.f);
    }
};

auto stageTakes = test("JordanStudioStage/previewTakesAreRegistered") = []
{
    for (const auto& situation: situations)
    {
        const auto* take = findTake(std::string {"stages/jordan-cast-"} + situation.name);
        check(take != nullptr && take->stage == jordanStudioStageId);
    }

    for (const auto* name: {"wide-a",
                            "wide-b",
                            "light-workstation-left",
                            "light-workstation-right",
                            "light-tablet",
                            "light-synth",
                            "light-floor",
                            "light-desk",
                            "shot-020",
                            "shot-124",
                            "shot-074",
                            "end-card",
                            "shot-001"})
    {
        const auto* take = findTake(std::string {"stages/jordan-studio-"} + name);
        check(take != nullptr && take->stage == jordanStudioStageId);
    }
};
} // namespace
