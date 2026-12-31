#include "Film/Stages/LiveRoomStage.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/Cables.h"
#include "Film/Props/WallArt.h"
#include "Film/Stages/LiveRoomCast.h"

#include <cmath>

namespace Avenger
{
namespace
{
using Props::Grille;
using Props::MicrophoneKind;
using Props::TabletArt;

constexpr auto degrees = 57.29578f;

// Where the lips are in a microphone rig's own space.
constexpr auto rigMouthHeight = 1.45f;

// The carpet under the kit.
constexpr auto matHeight = 0.0095f;

LiveRoomStage& parts()
{
    static auto handles = LiveRoomStage {};
    return handles;
}

Vec3 pointIn(const TRS& place, const Vec3& point)
{
    return place.translation + place.rotation * point;
}

LiveRoomSpot spotAt(const Vec3& feet, float heading)
{
    auto ahead = turnY(heading) * Vec3 {0.f, 0.f, 0.1f};
    return {.feet = feet,
            .headingDegrees = heading,
            .mouth = feet + ahead + Vec3 {0.f, rigMouthHeight, 0.f}};
}

LiveRoomPositions positionsFrom(const Sets::LiveRoomAnchors& anchors)
{
    auto spot = [](const Sets::LiveRoomAnchor& anchor)
    { return spotAt(anchor.position, anchor.headingDegrees); };

    // Two are not where the bible guesses: by the window as large before it as in
    // shot 117, by the amplifier as far from it as in shot 076.
    return {.vocalWindow = spotAt(Sets::fromBible(4.7f, 0.f, 3.4f), 90.f),
            .vocalWindowNorth = spotAt(Sets::fromBible(4.45f, 0.f, 4.55f), 90.f),
            .vocalDoor = spot(anchors.vocalDoor),
            .vocalBanner = spot(anchors.vocalBanner),
            .vocalFoam = spot(anchors.vocalFoam),
            .vocalCorner = spot(anchors.vocalCorner),
            .guitarByAmp = spotAt(Sets::fromBible(5.7f, 0.f, 4.4f), 0.f),
            .guitarByWindow = spot(anchors.guitarWindow),
            .drummer = spot(anchors.drums)};
}

// ------------------------------------------------------------------- drums

void addDrums(StageBuilder& builder)
{
    auto& stage = parts();
    stage.drums = builder.group("Drums", drumKitPlace());

    // The set has a bag of sticks too: this one is where the film's views of the
    // kit have it.
    stage.drumKit = Props::addDrumKit(builder, {.parent = stage.drums});

    // Microphone cables lying about on the mat, on the hi-hat's side.
    auto loose = [&](const std::string& name,
                     const Vec3& from,
                     const Vec3& to,
                     const Vec3& centre,
                     float radius,
                     int seed)
    {
        Props::addCable(builder,
                        {.position = from, .plug = Props::PlugKind::None},
                        {.position = to, .plug = Props::PlugKind::None},
                        {.name = name,
                         .seed = seed,
                         .floor = 0.002f,
                         .through = Props::cableLoops(centre, radius, 2.4f, 40.f),
                         .parent = stage.drums});
    };
    loose("DrumCableA",
          {0.72f, 0.006f, 0.75f},
          {0.25f, 0.006f, 0.12f},
          {0.52f, 0.002f, 0.32f},
          0.13f,
          3);
    loose("DrumCableB",
          {0.8f, 0.006f, 0.1f},
          {0.05f, 0.006f, 0.28f},
          {0.42f, 0.002f, 0.18f},
          0.09f,
          8);
}

// --------------------------------------------------------------- amplifier

// Low, on a cast foot with three legs, pointing at the speaker.
NodeHandle addAmplifierMicrophone(StageBuilder& builder, NodeHandle parent)
{
    const auto& amplifier = parts().amplifier;
    auto tip = amplifier.microphone + Vec3 {0.f, 0.f, 0.16f};
    auto root =
        builder.group("AmplifierMicrophone", at({tip.x, 0.f, tip.z + 0.2f}), parent);
    auto metal = builder.material(Materials::powderCoat(builder));
    auto plastic = builder.material(Materials::mattePlastic(builder));
    auto grille = builder.material(
        Materials::microphoneGrille(builder, {0.1f, 0.1f, 0.105f}));

    for (auto turn: {20.f, 140.f, 260.f})
        builder.add("Leg",
                    Shapes::sweep({{0.f, 0.045f, 0.f},
                                   {0.f, 0.036f, 0.06f},
                                   {0.f, 0.014f, 0.13f},
                                   {0.f, 0.009f, 0.155f}},
                                  0.0115f,
                                  {.scales = {1.4f, 1.1f, 0.85f, 0.75f}}),
                    metal,
                    at({}, turnY(turn)),
                    root);

    builder.add("Hub",
                Shapes::frustum(0.022f, 0.016f, 0.05f, {.edge = 0.003f}),
                metal,
                at({0.f, 0.03f, 0.f}),
                root);
    builder.add("Column",
                Shapes::frustum(0.0095f, 0.0095f, tip.y + 0.02f, {.edge = 0.002f}),
                metal,
                at({0.f, 0.05f, 0.f}),
                root);
    builder.add("Joint",
                Shapes::roundedBox({0.03f, 0.036f, 0.034f}, 0.006f),
                plastic,
                at({0.f, tip.y, 0.f}),
                root);

    // Lies along -Z from the column to the grille of the amplifier.
    auto along = at({0.f, tip.y, 0.f}, turnX(-90.f));
    builder.add("Body",
                Shapes::lathe({{0.f, -0.02f},
                               {0.011f, -0.02f},
                               {0.0125f, 0.03f},
                               {0.0165f, 0.135f},
                               {0.f, 0.135f}},
                              {.segments = 40, .edge = 0.002f}),
                plastic,
                along,
                root);
    builder.add("Head",
                Shapes::lathe({{0.f, 0.135f},
                               {0.019f, 0.137f},
                               {0.021f, 0.15f},
                               {0.021f, 0.188f},
                               {0.f, 0.192f}},
                              {.segments = 40, .edge = 0.005f}),
                grille,
                along,
                root);
    return root;
}

void addAmplifier(StageBuilder& builder)
{
    auto& stage = parts();
    const auto& anchor = stage.room.anchors.amplifier;
    auto corner = builder.group("AmplifierCorner",
                                at(anchor.position, turnY(anchor.headingDegrees)));
    stage.amplifierCorner = corner;
    stage.amplifier = Props::addAmp(builder, {.parent = corner});
    stage.amplifierMicrophone = addAmplifierMicrophone(builder, corner);
    const auto& amplifier = stage.amplifier;

    // To the guitarist, its spare length in front of the amplifier.
    Props::addCable(builder,
                    {.position = amplifier.input, .outwards = amplifier.inputOutwards},
                    {.position = {0.75f, 0.006f, 0.62f}, .plug = Props::PlugKind::None},
                    {.name = "GuitarCable",
                     .through = Props::cableLoops({0.28f, 0.f, 0.44f}, 0.15f, 3.2f, 200.f),
                     .parent = corner});
    auto foot = amplifier.microphone + Vec3 {0.f, 0.f, 0.38f};
    Props::addCable(builder,
                    {.position = {foot.x, 0.09f, foot.z},
                     .outwards = {0.2f, -1.f, 0.6f},
                     .plug = Props::PlugKind::None},
                    {.position = {-0.5f, 0.006f, 0.9f}, .plug = Props::PlugKind::None},
                    {.name = "AmplifierMicrophoneCable",
                     .seed = 4,
                     .through = Props::cableLoops({0.12f, 0.f, 0.62f}, 0.1f, 2.2f, 90.f),
                     .parent = corner});
    Props::addCable(builder,
                    {.position = amplifier.mains,
                     .outwards = {0.f, 0.f, -1.f},
                     .plug = Props::PlugKind::None},
                    {.position = {0.42f, 0.006f, -0.2f}, .plug = Props::PlugKind::None},
                    {.name = "MainsCable", .slack = 0.02f, .parent = corner});
}

// ------------------------------------------------------------- microphones

struct RigPlan
{
    std::string name;
    MicrophoneKind microphone = MicrophoneKind::Silver;
    Grille grille = Grille::Woven;
    float clampLean = Props::MicrophoneOptions {}.clampLean;

    // 90 lays the microphone's end towards his left and -90 towards his right,
    // the other way round from what MicStands.h says.
    float roll = 0.f;
    float tilt = 0.f;

    // The stand's foot, seen from under the lips: x to his left, z ahead.
    Vec3 standAt;
    float standHeight = 1.25f;
    Vec3 popFilterStem {0.f, -1.f, 0.f};
};

MicrophoneRig addRig(StageBuilder& builder, const RigPlan& plan)
{
    constexpr auto filterGap = MicrophoneSpot {}.filterGap;
    auto root = builder.group("Rig " + plan.name);
    return {.root = root,
            .parts = Props::addVocalMicrophone(
                builder,
                {.microphone = plan.microphone,
                 .grille = plan.grille,
                 .clampLean = plan.clampLean,
                 .parent = root,
                 .mouth = {0.f, rigMouthHeight, 0.f},
                 .distance = 0.14f,
                 .roll = plan.roll,
                 .tilt = plan.tilt,
                 .standAt = plan.standAt,
                 .standHeight = plan.standHeight,
                 .popFilterDistance = 0.14f - filterGap,
                 .popFilterStem = plan.popFilterStem,
                 .popFilterRadius = 0.065f,
                 .popFilterOpacity = 0.98f})};
}

LiveRoomMicrophones addMicrophones(StageBuilder& builder)
{
    constexpr auto toHisLeft = 1.f;
    constexpr auto toHisRight = -1.f;
    auto rig = [&](const RigPlan& plan) { return addRig(builder, plan); };

    return {
        .silverSlung = rig({.name = "SilverSlung",
                            .roll = -130.f,
                            .standAt = {toHisLeft * 0.6f, 0.f, 0.5f},
                            .standHeight = 1.2f}),
        .silverUpright = rig({.name = "SilverUpright",
                              .standAt = {toHisLeft * 0.42f, 0.f, 0.72f},
                              .standHeight = 1.2f}),
        .silverHanging = rig({.name = "SilverHanging",
                              .grille = Grille::Textured,
                              .roll = 180.f,
                              .standAt = {toHisLeft * 0.5f, 0.f, 0.78f},
                              .standHeight = 1.75f,
                              .popFilterStem = {0.f, 1.f, 0.f}}),
        .silverEndOn = rig({.name = "SilverEndOn",
                            .grille = Grille::Textured,
                            .tilt = 80.f,
                            .standAt = {toHisLeft * 0.2f, 0.f, 0.9f}}),
        .darkUpright = rig({.name = "DarkUpright",
                            .microphone = MicrophoneKind::Dark,
                            .clampLean = -6.f,
                            .standAt = {toHisLeft * 0.4f, 0.f, 0.75f},
                            .standHeight = 1.2f}),
        .darkTilted = rig({.name = "DarkTilted",
                           .microphone = MicrophoneKind::Dark,
                           .roll = 30.f,
                           .standAt = {toHisRight * 0.55f, 0.f, 0.5f},
                           .standHeight = 1.1f}),
        .darkLevel = rig({.name = "DarkLevel",
                          .microphone = MicrophoneKind::Dark,
                          .roll = -80.f,
                          .standAt = {toHisLeft * 0.6f, 0.f, 0.5f}}),
        .pencil = rig({.name = "Pencil",
                       .microphone = MicrophoneKind::Pencil,
                       .standAt = {toHisLeft * 0.5f, 0.f, 0.72f}})};
}

void poseMicrophone(StagePose& pose, const MicrophoneRig& rig, const MicrophoneSpot& spot)
{
    const auto& built = rig.parts;
    auto facing = normalize(spot.facing);
    auto level = std::sqrt(facing.x * facing.x + facing.z * facing.z);
    pose.place(rig.root,
               at({spot.mouth.x, 0.f, spot.mouth.z},
                  turnY(std::atan2(facing.x, facing.z) * degrees)));

    // From here on in the rig's own space, where he faces +Z.
    auto capsule = Vec3 {0.f, spot.mouth.y, 0.f}
                   + Vec3 {0.f, facing.y, level}
                         * (spot.distance + built.microphone.capsuleDepth);
    auto lean = turnX(-std::atan2(facing.y, level) * degrees);
    const auto& joint = pose.rest(built.microphone.root);
    auto jointNow = capsule + lean * (joint.translation - built.capsulePosition);
    pose.place(built.microphone.root, at(jointNow, lean * joint.rotation));

    // The stand follows on the floor and its upper tube goes up or down.
    auto moved = jointNow - joint.translation;
    pose.shift(built.stand.root, {moved.x, 0.f, moved.z});
    pose.shift(built.stand.column, {0.f, moved.y, 0.f});
    auto nearer = spot.filterGap - MicrophoneSpot {}.filterGap;
    pose.shift(built.popFilter.root,
               moved - Vec3 {0.f, facing.y, level} * nearer);

    // The cable stays on the floor and reaches as high as the microphone.
    auto cable = pose.rest(built.cable);
    cable.translation = cable.translation + Vec3 {moved.x, 0.f, moved.z};
    cable.scale.y = jointNow.y / joint.translation.y;
    pose.place(built.cable, cable);
}

// ---------------------------------------------------- the singer's other things

void addSingersThings(StageBuilder& builder)
{
    auto& stage = parts();
    stage.microphones = addMicrophones(builder);

    // Where front-music-stand has it, showing the tablet to the camera.
    const auto& north = stage.positions.vocalWindowNorth;
    stage.musicStand = Props::addMusicStand(
        builder,
        {.placement = at(north.feet + Vec3 {0.22f, 0.f, 0.f}, turnY(90.f)),
         .height = 0.79f,
         .lean = 14.f});

    const auto& door = stage.positions.vocalDoor;
    auto held = at(door.mouth + Vec3 {0.45f, -0.2f, 0.f}, turnY(-90.f));

    for (auto art: {TabletArt::Ember,
                    TabletArt::Crouch,
                    TabletArt::Sky,
                    TabletArt::Wing,
                    TabletArt::Mist})
    {
        auto isOnStand = art == TabletArt::Mist;
        stage.tablets[static_cast<std::size_t>(art)] = Props::addTablet(
            builder,
            {.placement = isOnStand ? at({0.f, 0.f, 0.0105f}) : held,
             .parent = isOnStand ? stage.musicStand.rest : NodeHandle {},
             .art = art});
    }

    stage.singerLight = builder.spot({.name = "SingerLight",
                                      .colour = {1.f, 0.99f, 0.96f},
                                      .intensity = 7.f,
                                      .size = 0.3f,
                                      .isOn = false},
                                     stage.positions.vocalWindow.mouth
                                         + Vec3 {0.9f, 0.7f, 0.f},
                                     stage.positions.vocalWindow.mouth,
                                     22.f,
                                     40.f);
}

void addHeldProps(StageBuilder& builder)
{
    auto& held = parts().held;
    const auto& guitarist = parts().positions.guitarByAmp;
    held.guitarHold = builder.group("GuitarHold",
                                    at(guitarist.feet + Vec3 {0.f, 1.f, 0.16f},
                                       turnY(guitarist.headingDegrees)));
    held.guitar = Props::addSunburstGuitar(builder, {.parent = held.guitarHold});
    held.strap = Props::addGuitarStrap(
        builder,
        held.guitar,
        {},
        {.path = strapPathFor(parts().performers.guitarist, held.guitar)});
    held.pick = Props::addGuitarPick(
        builder, {.placement = at(guitarist.feet + Vec3 {-0.2f, 1.1f, 0.25f})});

    auto place = drumKitPlace();
    auto stickAt = [&](const Vec3& grip, float turn)
    { return at(pointIn(place, grip), place.rotation * turnY(turn) * turnX(5.f)); };
    held.rightStickHold =
        builder.group("RightStickHold", stickAt({-0.1f, 0.722f, 0.52f}, 26.f));
    held.leftStickHold =
        builder.group("LeftStickHold", stickAt({0.22f, 0.722f, 0.5f}, -34.f));
    held.sticks =
        Props::addDrumSticks(builder, held.rightStickHold, held.leftStickHold);
}

class LiveRoom final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto& stage = parts();
        stage.room = Sets::addLiveRoom(builder, {.wallArt = false});
        stage.positions = positionsFrom(stage.room.anchors);
        stage.banner =
            Props::addBanner(builder, {.placement = Sets::bannerPlace()}).root;
        stage.picture = Props::addFramedSkyline(
                            builder,
                            {.placement = Sets::picturePlace(), .size = {0.5f, 0.36f}})
                            .root;

        addDrums(builder);
        addAmplifier(builder);
        addSingersThings(builder);
        stage.performers = addLiveRoomPerformers(builder, stage.drumKit);
        addHeldProps(builder);
    }

    void pose(double, StagePose& pose) const override
    {
        const auto& stage = parts();
        const auto& microphones = stage.microphones;
        const auto& positions = stage.positions;
        useLiveRoom(pose, stage, LiveRoomUse::Vocal);

        auto rest = [&](const MicrophoneRig& rig, const LiveRoomSpot& spot)
        {
            poseMicrophone(pose, rig, {.mouth = spot.mouth, .facing = spot.facing()});
            pose.hide(rig.root);
        };
        rest(microphones.silverSlung, positions.vocalWindow);
        rest(microphones.silverUpright, positions.vocalBanner);
        rest(microphones.silverHanging, positions.vocalDoor);
        rest(microphones.silverEndOn, positions.vocalWindow);
        rest(microphones.darkUpright, positions.vocalFoam);
        rest(microphones.darkTilted, positions.vocalWindowNorth);
        rest(microphones.darkLevel, positions.vocalFoam);
        rest(microphones.pencil, positions.vocalBanner);

        pose.hide(stage.musicStand.root);

        for (auto art:
             {TabletArt::Ember, TabletArt::Crouch, TabletArt::Sky, TabletArt::Wing})
            pose.hide(stage[art].root);

        const auto& held = stage.held;

        for (auto node:
             {held.guitarHold, held.pick, held.rightStickHold, held.leftStickHold})
            pose.hide(node);

        const auto& performers = stage.performers;

        for (auto node: {performers.drummer.root,
                         performers.singer.root,
                         performers.guitarist.root})
            pose.hide(node);
    }
};
} // namespace

const LiveRoomStage& liveRoomStage()
{
    findStage(liveRoomStageId);
    return parts();
}

Vec3 LiveRoomSpot::facing() const
{
    return turnY(headingDegrees) * Vec3 {0.f, 0.f, 1.f};
}

void useLiveRoom(StagePose& pose, const LiveRoomStage& stage, LiveRoomUse use)
{
    Sets::lightLiveRoom(pose, stage.room, use);
    Sets::dressLiveRoom(pose, stage.room, use);

    auto showIf = [&](NodeHandle node, bool isThere)
    {
        if (isThere)
            pose.show(node);
        else
            pose.hide(node);
    };
    auto isDrums = use == LiveRoomUse::Drums;
    showIf(stage.drums, isDrums);
    showIf(stage.amplifierCorner, isDrums || use == LiveRoomUse::Guitar);

    // The kit brings its own bag, and only one take has the carpet.
    pose.hide(stage.room.dressing.stickBag);
    pose.hide(stage.room.dressing.carpetRoll);

    // Nobody records the amplifier while the drums play.
    showIf(stage.amplifierMicrophone, use == LiveRoomUse::Guitar);
}

Look liveRoomLook(LiveRoomUse use)
{
    auto look = Look {};
    look.environmentIntensity = Sets::liveRoomSurroundings(use);
    return look;
}

void placeMicrophone(StagePose& pose, const MicrophoneRig& rig, const MicrophoneSpot& spot)
{
    poseMicrophone(pose, rig, spot);
    pose.show(rig.root);
}

void lightSinger(StagePose& pose,
                 const LiveRoomStage& stage,
                 const Vec3& mouth,
                 const Vec3& facing,
                 float strength)
{
    auto ahead = normalize(Vec3 {facing.x, 0.f, facing.z});
    auto from = mouth + ahead * 0.9f + Vec3 {0.f, 0.7f, 0.f};
    pose.place(stage.singerLight, at(from, aimAt(from, mouth)));
    pose.scaleLight(stage.singerLight, strength);
    pose.switchOn(stage.singerLight);
}

void placeTabletAtWindow(StagePose& pose,
                         const LiveRoomStage& stage,
                         TabletArt art,
                         float along,
                         float up)
{
    // The anchor is at the tablet's middle, its origin at the lower edge.
    const auto& tablet = stage[art];
    auto middle = stage.room.anchors.windowHand.position + Vec3 {0.f, up, -along};
    pose.place(tablet.root,
               at(middle - Vec3 {0.f, 0.5f * tablet.size.y, 0.f}, turnY(90.f)));
    pose.show(tablet.root);
}

TRS drumKitPlace()
{
    return at(Sets::fromBible(6.35f, matHeight, 3.1f), turnY(-90.f));
}

Vec3 fromDrumKit(const Vec3& point)
{
    return pointIn(drumKitPlace(), point);
}

AVENGER_STAGE(liveRoomStageId, LiveRoom)
} // namespace Avenger
