#include "Film/Core/Take.h"
#include "Film/Stages/ControlRoomCast.h"

// The assembled control room. Without people: two wides, one take per light set,
// and five that stand about where real setups were filmed, to compare the
// background with the footage. With them: everyone at once, and each at his
// usual place with his instrument.
namespace Avenger
{
namespace
{
// Eyes and targets are in the bible's coordinates.
CameraPose looking(const Vec3& eye, const Vec3& target, float fieldOfView, float roll = 0.f)
{
    return {.eye = Sets::controlRoomPoint(eye.x, eye.y, eye.z),
            .target = Sets::controlRoomPoint(target.x, target.y, target.z),
            .roll = roll,
            .fieldOfView = fieldOfView};
}

// From the corner by the entrance door, to the sofa and the piano.
CameraPose wideA(double)
{
    return looking({3.05f, 1.95f, 0.12f}, {1.35f, 0.9f, 3.4f}, 62.f);
}

// From the corner by the piano, to the desk, the birch door and the shelf.
CameraPose wideB(double)
{
    return looking({0.35f, 2.05f, 4.3f}, {2.95f, 0.95f, 1.5f}, 62.f);
}

// Everything that can stand about the room, at rest.
void showInstruments(StagePose& pose, const ControlRoomStage& stage)
{
    pose.show(stage.redBrownGuitar.root);
    pose.show(stage.sunburstGuitar.root);
    pose.show(stage.bass.root);
}

void atRest(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    showInstruments(pose, stage);
}

template <ControlRoomLights lights>
void litBy(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, lights);
    dressSofa(pose, stage, SofaDressing::GuitarSession);
}

// Over the keyboard to the sofa: shot 011.
CameraPose sofaSide(double)
{
    return looking({2.2f, 1.6f, 3.35f}, {1.1f, 0.97f, 3.42f}, 50.f, -26.f);
}

void sofaSideBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    placeKeyboard(pose, stage, KeyboardPlace::Sofa, seatedKeyHeight);
    dressSofa(pose, stage, SofaDressing::BagAndMicrophone);
    pose.place(stage.officeChair.root, stage.places.chairAtKeyboard);
}

// Across the keyboard to the piano: shot 037.
CameraPose pianoSide(double)
{
    return looking({1.55f, 1.62f, 2.42f}, {1.55f, 0.98f, 3.72f}, 42.f, 3.f);
}

void pianoSideBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    placeKeyboard(pose, stage, KeyboardPlace::Piano, seatedKeyHeight);
    pose.place(stage.officeChair.root, stage.places.chairByPiano);
}

// Over the player's right shoulder to the desk and the door: shot 090.
CameraPose deskSide(double)
{
    return looking({2.15f, 1.68f, 3.4f}, {3.28f, 1.f, 2.7f}, 50.f, 12.f);
}

// The same place from across the keyboard: shot 079.
CameraPose deskFront(double)
{
    return looking({1.95f, 1.4f, 1.95f}, {2.95f, 0.98f, 2.9f}, 48.f);
}

void deskSideBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    placeKeyboard(pose, stage, KeyboardPlace::Desk, standingKeyHeight);
    pose.turn(stage.room.liveRoomDoor, turnY(38.f));
    pose.place(stage.officeChair.root, stage.places.chairByPiano);
}

// To the birch door and the shelf: shot 097.
CameraPose doorSide(double)
{
    return looking({1.4f, 1.32f, 1.2f}, {3.6f, 1.3f, 1.02f}, 40.f);
}

void doorSideBlocking(double, StagePose& pose)
{
    useLights(pose, controlRoomStage(), ControlRoomLights::Warm);
}

// ---- With the performers

using namespace Characters;

// All four in the places they have most.
void castBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    const auto& people = stage.performers;
    placeKeyboard(pose, stage, KeyboardPlace::Desk, standingKeyHeight);
    pose.place(stage.bench.root, stage.places.benchAtSofaFront);
    pose.place(stage.officeChair.root, at(Sets::controlRoomPoint(1.95f, 0.f, 3.95f), turnY(150.f)));

    auto keys = atKeyboard(pose, stage, {.isSeated = false});
    handsOnKeys(pose, stage, keys);
    applyFigurePose(pose, people.keys, keys);

    auto bassist = seated(pose, stage, CastMember::Bassist, ControlRoomSeat::Bench);
    giveInstrument(pose, stage, CastMember::Bassist, bassist, HeldInstrument::Bass, {.hasStrap = true});
    applyFigurePose(pose, people.bassist, bassist);

    auto guitarist = seated(pose, stage, CastMember::Guitarist, ControlRoomSeat::SofaAtCupboards);
    giveInstrument(pose, stage, CastMember::Guitarist, guitarist, HeldInstrument::RedBrownGuitar);
    applyFigurePose(pose, people.guitarist, guitarist);

    applyFigurePose(pose, people.secondMan, seated(pose, stage, CastMember::SecondMan, ControlRoomSeat::SofaMiddle));
}

// Across the keys to the sofa: shot 029, but wider.
CameraPose keysView(double)
{
    return looking({2.15f, 1.55f, 1.75f}, {1.15f, 0.72f, 3.05f}, 52.f);
}

void keysBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    dressSofa(pose, stage, SofaDressing::Laptop);
    auto player = atKeyboard(pose, stage);
    handsOnKeys(pose, stage, player);
    applyFigurePose(pose, stage.performers.keys, player);
}

// From the front with the sofa behind him: shot 061, but wider.
CameraPose bassistView(double)
{
    return looking({2.75f, 1.2f, 2.6f}, {1.15f, 0.72f, 3.02f}, 46.f);
}

void bassistBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    pose.hide(stage.keyboard.root);
    pose.hide(stage.officeChair.root);
    pose.place(stage.bench.root, stage.places.benchAtSofaFront);
    auto player = seated(pose, stage, CastMember::Bassist, ControlRoomSeat::Bench);
    giveInstrument(pose, stage, CastMember::Bassist, player, HeldInstrument::Bass, {.hasStrap = true});
    applyFigurePose(pose, stage.performers.bassist, player);
}

// The sofa from the front: shots 059 and 113.
CameraPose sofaView(double)
{
    return looking({2.55f, 1.25f, 2.35f}, {0.6f, 0.68f, 2.2f}, 44.f);
}

void guitaristBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    pose.hide(stage.keyboard.root);
    dressSofa(pose, stage, SofaDressing::GuitarSession);
    auto player = seated(pose, stage, CastMember::Guitarist, ControlRoomSeat::SofaAtCupboards);
    giveInstrument(pose, stage, CastMember::Guitarist, player, HeldInstrument::RedBrownGuitar);
    applyFigurePose(pose, stage.performers.guitarist, player);
}

// One plays, the other has the neck: shot 118.
void duoBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    pose.hide(stage.keyboard.root);
    auto player = seated(pose, stage, CastMember::Guitarist, ControlRoomSeat::SofaAtCupboards);
    giveInstrument(pose, stage, CastMember::Guitarist, player, HeldInstrument::RedBrownGuitar,
                   {.rise = 42.f, .hasStrap = true, .hands = {.left = false}});
    applyFigurePose(pose, stage.performers.guitarist, player);

    auto other = seated(pose, stage, CastMember::SecondMan, ControlRoomSeat::SofaMiddle, {.facing = 78.f});
    reachForNeck(pose, stage, CastMember::SecondMan, other, HeldInstrument::RedBrownGuitar);
    applyFigurePose(pose, stage.performers.secondMan, other);
}

// The two who play on their feet, on their straps: shots 059, 097 and 123.
CameraPose standingView(double)
{
    return looking({3.05f, 1.45f, 2.f}, {1.05f, 0.92f, 2.85f}, 50.f);
}

void standingBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    pose.hide(stage.keyboard.root);
    pose.hide(stage.officeChair.root);
    auto guitarist = standing(pose, stage, CastMember::Guitarist, standingPlace(ControlRoomZone::SofaFront), {.outfit = "emblem-shorts", .accessories = "none"});
    giveInstrument(pose, stage, CastMember::Guitarist, guitarist, HeldInstrument::RedBrownGuitar);
    applyFigurePose(pose, stage.performers.guitarist, guitarist);

    auto place = standingPlace(ControlRoomZone::PianoFront);
    place.facing = 60.f;
    auto bassist = standing(pose, stage, CastMember::Bassist, place, {.outfit = "green-comic-cable"});
    giveInstrument(pose, stage, CastMember::Bassist, bassist, HeldInstrument::Bass, {.bassStrap = Props::BassStrapStyle::LightPunched});
    applyFigurePose(pose, stage.performers.bassist, bassist);
}

// Lying back, and seated on the floor by the amplifier: shots 115 and 088.
CameraPose lowView(double)
{
    return looking({2.05f, 1.75f, 0.35f}, {1.15f, 0.35f, 2.25f}, 56.f);
}

void lowBlocking(double, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    pose.hide(stage.keyboard.root);
    auto guitarist = lyingOnSofa(pose, stage, CastMember::Guitarist);
    giveInstrument(pose, stage, CastMember::Guitarist, guitarist, HeldInstrument::RedBrownGuitar,
                   {.rise = 12.f, .lean = -42.f, .alongThigh = 0.06f, .shift = {0.05f, 0.05f, 0.f}});
    applyFigurePose(pose, stage.performers.guitarist, guitarist);

    auto bassist = seatedOnFloor(pose, stage, CastMember::Bassist, Sets::controlRoomPoint(1.9f, 0.f, 2.6f), 20.f);
    giveInstrument(pose, stage, CastMember::Bassist, bassist, HeldInstrument::Bass);
    applyFigurePose(pose, stage.performers.bassist, bassist);
}

// The other way round: the bass where the take has fitted it to shot 115, and
// the bassist put behind it.
constexpr auto fittedTake = "bassist/on-piano-stool";

CameraPose behindView(double filmTime)
{
    return findTake(fittedTake)->camera(filmTime);
}

void behindBlocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    findTake(fittedTake)->blocking(filmTime, pose);
    auto [player, fit] = seatedBehind(pose, stage, CastMember::Bassist, HeldInstrument::Bass, {.raiseSeat = true});
    wearStrap(pose, stage, HeldInstrument::Bass, true);
    applyFigurePose(pose, stage.performers.bassist, player);
}
} // namespace

AVENGER_TAKE_BLOCKED("stages/control-room-wide-a", "control-room", atRest, wideA, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-wide-b", "control-room", atRest, wideB, controlRoomLook(ControlRoomLights::General))

AVENGER_TAKE_BLOCKED("stages/control-room-light-general", "control-room", litBy<ControlRoomLights::General>, wideA, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-light-warm", "control-room", litBy<ControlRoomLights::Warm>, wideA, controlRoomLook(ControlRoomLights::Warm))
AVENGER_TAKE_BLOCKED("stages/control-room-light-cold", "control-room", litBy<ControlRoomLights::Cold>, wideA, controlRoomLook(ControlRoomLights::Cold))
AVENGER_TAKE_BLOCKED("stages/control-room-light-window", "control-room", litBy<ControlRoomLights::Window>, wideA, controlRoomLook(ControlRoomLights::Window))
AVENGER_TAKE_BLOCKED("stages/control-room-light-pool", "control-room", litBy<ControlRoomLights::Pool>, wideA, controlRoomLook(ControlRoomLights::Pool))
AVENGER_TAKE_BLOCKED("stages/control-room-light-dim", "control-room", litBy<ControlRoomLights::Dim>, wideA, controlRoomLook(ControlRoomLights::Dim))

AVENGER_TAKE_BLOCKED("stages/control-room-sofa-side", "control-room", sofaSideBlocking, sofaSide, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-piano-side", "control-room", pianoSideBlocking, pianoSide, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-desk-side", "control-room", deskSideBlocking, deskSide, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-desk-front", "control-room", deskSideBlocking, deskFront, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-door-side", "control-room", doorSideBlocking, doorSide, controlRoomLook(ControlRoomLights::Warm))

AVENGER_TAKE_BLOCKED("stages/control-room-cast", "control-room", castBlocking, wideA, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-cast-keys", "control-room", keysBlocking, keysView, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-cast-bassist", "control-room", bassistBlocking, bassistView, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-cast-guitarist", "control-room", guitaristBlocking, sofaView, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-cast-duo", "control-room", duoBlocking, sofaView, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-cast-standing", "control-room", standingBlocking, standingView, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-cast-low", "control-room", lowBlocking, lowView, controlRoomLook(ControlRoomLights::General))
AVENGER_TAKE_BLOCKED("stages/control-room-cast-behind", "control-room", behindBlocking, behindView, controlRoomLook(ControlRoomLights::General))
} // namespace Avenger
