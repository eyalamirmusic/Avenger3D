#include "Film/Stages/ControlRoomCast.h"

#include "Film/Performance/Bass.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

namespace Avenger
{
using namespace Characters;

namespace
{
constexpr auto toDegrees = 180.f / std::numbers::pi_v<float>;

// ---- Places

std::vector<int> parentsOf(const EACPModels::Model& model)
{
    auto parents = std::vector<int>(static_cast<std::size_t>(model.nodes.size()), -1);

    for (int i = 0; i < model.nodes.size(); ++i)
        for (auto child: model.nodes[i].children)
            parents[static_cast<std::size_t>(child)] = i;

    return parents;
}

// Where the pose has the node, in the stage, whether it is hidden or not.
TRS placeNow(const StagePose& pose, NodeHandle node)
{
    static const auto parents = parentsOf(findStage(controlRoomStageId)->getModel());
    auto parentOf = [&](int index) { return parents[static_cast<std::size_t>(index)]; };
    const auto& locals = pose.getPose().locals;
    auto place = locals[node.index];

    for (auto index = parentOf(node.index); index >= 0; index = parentOf(index))
        place = combined(locals[index], place);

    return place;
}

Vec3 pointIn(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * (point * placement.scale);
}

Vec3 pointFrom(const TRS& placement, const Vec3& point)
{
    return placement.rotation.conjugate() * (point - placement.translation);
}

Vec3 onFloor(const Vec3& point)
{
    return {point.x, 0.f, point.z};
}

float yawOf(const Vec3& direction)
{
    return std::atan2(direction.x, direction.z) * toDegrees;
}

float yawOf(const TRS& placement)
{
    return yawOf(placement.rotation * Vec3 {0.f, 0.f, 1.f});
}

// ---- People

std::string_view usualOutfit(CastMember member)
{
    return member == CastMember::Guitarist ? std::string_view {"emblem-long"}
                                           : outfitsOf(member)[0].id;
}

FigurePose shown(StagePose& stage,
                 const FigureParts& figure,
                 CastMember member,
                 FigurePose player,
                 const Wearing& wearing)
{
    stage.show(figure.root);
    dress(player,
          member,
          wearing.outfit.empty() ? usualOutfit(member) : wearing.outfit,
          wearing.accessories);
    return player;
}

TRS jointOf(const FigureParts& figure, const FigurePose& player, Joint joint)
{
    return combined(player.place,
                    placementsOf(figure.body.skeleton, player.body)[indexOf(joint)]);
}

NodeHandle rootOf(const ControlRoomStage& stage, ControlRoomSeat seat)
{
    switch (seat)
    {
        case ControlRoomSeat::Bench:
            return stage.bench.root;
        case ControlRoomSeat::Stool:
            return stage.stool.root;
        case ControlRoomSeat::OfficeChair:
            return stage.officeChair.root;
        default:
            throw std::invalid_argument {"The sofa stays where it is"};
    }
}

// The hips of whoever sits on it go over `hips`.
void bringSeatTo(StagePose& pose,
                 const ControlRoomStage& stage,
                 ControlRoomSeat seat,
                 const Vec3& hips,
                 float facing)
{
    auto root = rootOf(stage, seat);
    auto turn = facing - yawOf(seatPlace(pose, stage, seat)) + yawOf(placeNow(pose, root));
    pose.place(root, at(onFloor(hips), turnY(turn)));
    auto off = hips - seatPlace(pose, stage, seat).translation;
    pose.place(root, at(onFloor(hips + off), turnY(turn)));
}

// From the height it was built with, within what the builders allow. Gives what
// it came to; only the bench and the stool have a top that moves.
float raiseTop(StagePose& pose, const ControlRoomStage& stage, ControlRoomSeat seat, float change)
{
    if (seat != ControlRoomSeat::Bench && seat != ControlRoomSeat::Stool)
        return 0.f;

    auto raised = std::clamp(change, -0.06f, 0.08f);
    pose.shift(seat == ControlRoomSeat::Bench ? stage.bench.top : stage.stool.top,
               {0.f, raised, 0.f});
    return raised;
}

// ---- Instruments

bool isBass(HeldInstrument instrument)
{
    return instrument == HeldInstrument::Bass;
}

const Props::GuitarParts& guitarOf(const ControlRoomStage& stage, HeldInstrument instrument)
{
    return instrument == HeldInstrument::RedBrownGuitar ? stage.redBrownGuitar
                                                        : stage.sunburstGuitar;
}

NodeHandle rootOf(const ControlRoomStage& stage, HeldInstrument instrument)
{
    return isBass(instrument) ? stage.bass.root : guitarOf(stage, instrument).root;
}

NodeHandle strapOf(const ControlRoomPerformers::Straps& straps,
                   HeldInstrument instrument,
                   Props::BassStrapStyle style)
{
    if (isBass(instrument))
        return straps.bass[static_cast<std::size_t>(style)];

    return instrument == HeldInstrument::RedBrownGuitar ? straps.redBrown : straps.sunburst;
}

struct Neck
{
    // As neckInHand() has it, in the instrument's space.
    TRS frame;
    NeckShape shape;
};

Neck neckAt(const ControlRoomStage& stage, HeldInstrument instrument, float fret)
{
    // +X stays along the neck, +Y goes out of the board.
    auto turn = turnX(90.f);

    if (isBass(instrument))
    {
        auto back = Props::BassGeometry::neckBack(fret);
        return {at(Props::BassGeometry::fretPosition(2, fret).board, turn),
                {.width = 2.f * back.halfWidth,
                 .depth = back.thickness,
                 .strings = Props::bassStrings}};
    }

    const auto& board = guitarOf(stage, instrument).fretboard;
    auto middle = (board.openPoint(2, fret) + board.openPoint(3, fret)) * 0.5f;
    middle.z -= board.action;
    return {at(middle, turn),
            {.width = 2.f * board.halfWidth(fret),
             .depth = middle.z - board.thumbPoint(fret).z,
             .strings = Props::guitarStringCount}};
}

bool isSeated(const FigureParts& figure, const FigurePose& player)
{
    auto thigh = jointOf(figure, player, Joint::RightThigh);
    return (thigh.rotation * Vec3 {0.f, -1.f, 0.f}).y > -0.6f;
}

// Where the instrument's origin goes: on the right thigh, or before the right
// hip as low as a strap lets it hang.
Vec3 supportOn(const FigureParts& figure,
               const FigurePose& player,
               HeldInstrument instrument,
               float alongThigh)
{
    const auto& skeleton = figure.body.skeleton;
    auto s = skeleton.scale;

    if (isSeated(figure, player))
    {
        auto thigh = jointOf(figure, player, Joint::RightThigh);
        return pointIn(thigh, {0.f, -alongThigh, 0.078f * skeleton.girth});
    }

    // The guitars' origin is in the middle of the wood, the bass's behind it.
    auto shoulder = pointsOf(figure, player).shoulderTops[0];
    auto before = isBass(instrument) ? 0.135f : 0.155f;
    auto place = pointIn(player.place, {-0.05f * s, 0.f, before * s});
    place.y = shoulder.y - 0.51f * s;
    return place;
}

TRS heldPlace(const FigureParts& figure,
              const FigurePose& player,
              HeldInstrument instrument,
              const Holding& how)
{
    auto rise = how.rise.value_or(isSeated(figure, player) ? 20.f : 28.f);
    auto support = supportOn(figure, player, instrument, how.alongThigh);
    return at(support + player.place.rotation * how.shift,
              player.place.rotation * turnY(how.turn) * turnX(how.lean) * turnZ(rise));
}

float distanceToLine(const Vec3& point, const Vec3& from, const Vec3& to)
{
    auto line = to - from;
    auto along = std::clamp(dot(point - from, line) / dot(line, line), 0.f, 1.f);
    return length(point - (from + line * along));
}

float strapMiss(const FigureParts& figure,
                const FigurePose& player,
                HeldInstrument instrument,
                const TRS& place)
{
    auto shaped = strapLineOn(figure, instrument, isSeated(figure, player)).shoulder;
    return length(pointsOf(figure, player).shoulderTops[0] - pointIn(place, shaped));
}

FigurePose sitAt(const FigureParts& figure, const Vec3& hips, float facing, const Sitting& how)
{
    return seatAt(figure,
                  {.seat = hips,
                   .facing = facing,
                   .lean = how.lean,
                   .feetForward = how.feetForward,
                   .kneesApart = how.kneesApart,
                   .leftFoot = how.leftFoot,
                   .rightFoot = how.rightFoot});
}

float handOnNeck(const FigureParts& figure,
                 FigurePose& player,
                 Side side,
                 const TRS& instrument,
                 const Neck& neck,
                 const ArmOptions& arm)
{
    const auto& skeleton = figure.hand(side).skeleton;
    auto middle = 0.5f * static_cast<float>(neck.shape.strings + 1);
    auto finger = FrettingFinger {.string = middle, .press = 0.35f};
    player.hand(side) = frettingHand(skeleton, {finger, finger, finger, finger}, neck.shape);
    return holdAt(figure,
                  player,
                  side,
                  combined(instrument, neck.frame),
                  neckInHand(skeleton, neck.shape),
                  arm);
}

float pickAtStrings(StagePose& pose,
                    const ControlRoomStage& stage,
                    const FigureParts& figure,
                    FigurePose& player,
                    const TRS& instrument,
                    const Props::GuitarParts& guitar,
                    float elbowRaise)
{
    constexpr auto toTip = 0.018f;
    const auto& skeleton = figure.right.skeleton;

    // The tip to the strings, the flat side across them, the forearm from above.
    auto inGuitar = at(guitar.pickPoints[2] + Vec3 {0.f, 0.f, toTip},
                       handTurn({0.f, 0.f, -1.f}, {-0.9f, 0.45f, 0.f}));
    auto grip = pickInHand(skeleton);
    player.right = pickHand(skeleton);
    auto miss = holdAt(figure,
                       player,
                       Side::Right,
                       combined(instrument, inGuitar),
                       grip,
                       {.elbowRaise = elbowRaise});

    // The pick's own tip is at -Y and its faces look along Z.
    auto held = heldIn(figure, player, Side::Right, grip);
    pose.show(stage.pick);
    pose.place(stage.pick,
               combined(held, at({}, handTurn({1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}))));
    return miss;
}

float fingersOnBass(const FigureParts& figure,
                    FigurePose& player,
                    const TRS& bass,
                    float elbowRaise)
{
    player.right = pluckingHand(0.f, 0.f);
    return touchWith(figure,
                     player,
                     Side::Right,
                     Finger::Index,
                     pointIn(bass, Props::BassGeometry::pluckPoint(2, 1)),
                     bass.rotation * Vec3 {0.15f, 0.25f, -1.f},
                     {.fingers = bass.rotation * Vec3 {0.55f, -1.f, 0.f},
                      .elbowRaise = elbowRaise});
}

// Slides the player on the floor plan until his support is under the origin.
void bringUnder(const FigureParts& figure,
                FigurePose& player,
                HeldInstrument instrument,
                const TRS& place,
                float alongThigh)
{
    auto off = place.translation - supportOn(figure, player, instrument, alongThigh);
    player.place.translation += onFloor(off);
}

// -1 stretches the right leg out, 1 is on the toes.
FootPlace footToMeet(const FootPlace& flat, float facing, float effort)
{
    auto foot = flat;
    foot.position += turnY(facing) * Vec3 {0.f, 0.f, 0.2f * std::max(-effort, 0.f)};
    foot.heelUp = 34.f * std::max(effort, 0.f);
    return foot;
}

PlayerBehind finishedBehind(StagePose& pose,
                            const ControlRoomStage& stage,
                            CastMember member,
                            FigurePose player,
                            HeldInstrument instrument,
                            const Behind& how)
{
    const auto& figure = stage.performers.of(member);
    auto place = instrumentPlace(pose, stage, instrument);
    auto fit = InstrumentFit {.instrument = place};
    fit.support = place.translation.y
                  - supportOn(figure, player, instrument, how.alongThigh).y;
    fit.strap = strapMiss(figure, player, instrument, place);

    auto fretting = neckAt(stage, instrument, how.hands.fret).frame.translation;
    lookAt(figure, player, how.look.value_or(pointIn(place, fretting)));
    handsOnInstrument(pose, stage, member, player, instrument, how.hands, &fit);
    return {player, fit};
}
} // namespace

// ---- Where someone is

TRS seatPlace(const StagePose& pose, const ControlRoomStage& stage, ControlRoomSeat seat)
{
    switch (seat)
    {
        case ControlRoomSeat::Bench:
            return placeNow(pose, stage.bench.seat.hips);
        case ControlRoomSeat::Stool:
            return placeNow(pose, stage.stool.seat.hips);
        case ControlRoomSeat::OfficeChair:
            return placeNow(pose, stage.officeChair.seat.hips);
        default:
            // The sofa counts from the piano, as it is turned in this room.
            return placeNow(pose, stage.sofa.seats[2 - static_cast<std::size_t>(seat)].hips);
    }
}

FigurePose seated(StagePose& pose,
                  const ControlRoomStage& stage,
                  CastMember member,
                  ControlRoomSeat seat,
                  const Sitting& how,
                  const Wearing& wearing)
{
    const auto& figure = stage.performers.of(member);
    auto place = seatPlace(pose, stage, seat);
    auto isSofa = seat <= ControlRoomSeat::SofaAtPiano;
    auto forward = how.forward.value_or(isSofa ? 0.1f : 0.f);
    auto hips = pointIn(place, {0.f, 0.f, forward});
    auto player = sitAt(figure, hips, how.facing.value_or(yawOf(place)), how);
    return shown(pose, figure, member, player, wearing);
}

StandPlace standingPlace(ControlRoomZone zone)
{
    auto in = [](float x, float z, float facing)
    { return StandPlace {.position = Sets::controlRoomPoint(x, 0.f, z), .facing = facing}; };

    switch (zone)
    {
        case ControlRoomZone::SofaFront:
            return in(1.2f, 2.4f, 90.f);
        case ControlRoomZone::PianoFront:
            return in(1.f, 3.5f, 20.f);
        case ControlRoomZone::Shelf:
            return in(2.8f, 0.9f, 0.f);
        case ControlRoomZone::Entrance:
            return in(2.6f, 0.6f, -45.f);
        case ControlRoomZone::Cupboards:
            return in(0.9f, 0.9f, 90.f);
    }

    return {};
}

FigurePose standing(StagePose& pose,
                    const ControlRoomStage& stage,
                    CastMember member,
                    const StandPlace& place,
                    const Wearing& wearing)
{
    const auto& figure = stage.performers.of(member);
    return shown(pose, figure, member, standAt(figure, place), wearing);
}

FigurePose seatedOnFloor(StagePose& pose,
                         const ControlRoomStage& stage,
                         CastMember member,
                         const Vec3& position,
                         float facing,
                         float lean,
                         const Wearing& wearing)
{
    const auto& figure = stage.performers.of(member);
    auto body = sitCrossLegged(figure.body.skeleton, {.lean = lean});
    return shown(pose, figure, member, poseAt(position, facing, body), wearing);
}

FigurePose lyingOnSofa(StagePose& pose,
                       const ControlRoomStage& stage,
                       CastMember member,
                       float recline,
                       const Wearing& wearing)
{
    const auto& figure = stage.performers.of(member);
    auto sofa = placeNow(pose, stage.sofa.root);

    // The sofa's own sleeper has his head at the cupboards: his mirror image.
    auto mirrored = [&](NodeHandle node)
    {
        auto point = pointFrom(sofa, placeNow(pose, node).translation);
        return pointIn(sofa, {-point.x, point.y, point.z});
    };
    auto hips = mirrored(stage.sofa.lying.hips);
    auto shoulders = mirrored(stage.sofa.lying.shoulders);

    // Halfway between the sofa's length and the corner his shoulders are in, so
    // that the feet stay on.
    auto alongSofa = sofa.rotation * Vec3 {1.f, 0.f, 0.f};
    auto toCorner = normalize(onFloor(shoulders - hips));
    auto facing = yawOf((alongSofa + toCorner) * -1.f);
    auto body = lieBack(figure.body.skeleton,
                        {.recline = recline, .seatHeight = hips.y, .feetOnFloor = false});
    return shown(pose, figure, member, poseAt(onFloor(hips), facing, body), wearing);
}

float facingTowards(const Vec3& from, const Vec3& point)
{
    return yawOf(point - from);
}

// ---- At the red keyboard

FigurePose atKeyboard(StagePose& pose, const ControlRoomStage& stage, const AtKeyboard& how)
{
    const auto& figure = stage.performers.keys;
    auto keyboard = placeNow(pose, stage.keyboard.root);
    auto own = stage.keyboard.playerPosition;
    auto usual = -own.z + (how.isSeated ? 0.1f : 0.f);
    auto distance = how.distance > 0.f ? how.distance : usual;
    auto position = pointIn(keyboard, {own.x + how.towardsBass, 0.f, -distance});
    auto facing = yawOf(keyboard) + how.turn;
    auto player = FigurePose {};

    if (how.isSeated)
    {
        if (how.bringSeat)
            bringSeatTo(pose, stage, how.seat, position, facing);

        position.y = seatPlace(pose, stage, how.seat).translation.y;
        player = sitAt(figure, position, facing, {.lean = how.lean.value_or(20.f)});
    }
    else
        player = standAt(figure,
                         {.position = position,
                          .facing = facing,
                          .options = {.stance = 0.3f},
                          .lean = how.lean.value_or(16.f)});

    // The keys are higher or lower than built by how far their instrument is.
    auto instrument = stage.keyboard.instrument;
    auto lift = pose.getPose().locals[instrument.index].translation - pose.rest(instrument).translation;
    lookAt(figure, player, pointIn(keyboard, stage.keyboard.keyboardCentre + lift));
    return shown(pose, figure, CastMember::Keys, player, {});
}

float handsOnKeys(const StagePose& pose,
                  const ControlRoomStage& stage,
                  FigurePose& player,
                  int leftNote,
                  int rightNote)
{
    const auto& figure = stage.performers.keys;
    auto down = Vec3 {0.f, -1.f, 0.f};
    auto worst = 0.f;

    for (auto side: {Side::Left, Side::Right})
    {
        const auto* key = stage.keyboard.findKey(side == Side::Left ? leftNote : rightNote);

        if (key == nullptr)
            throw std::invalid_argument {"The red keyboard has no such note"};

        auto point = pointIn(placeNow(pose, key->node), key->fingertipOnKey);
        auto fingers = player.place.rotation * Vec3 {-0.12f * signOf(side), 0.f, 1.f};
        player.hand(side) = keyboardHand(figure.hand(side).skeleton);
        worst = std::max(
            worst,
            touchWith(figure, player, side, Finger::Middle, point, down, {.fingers = fingers}));
    }

    return worst;
}

// ---- With an instrument

TRS instrumentPlace(const StagePose& pose,
                    const ControlRoomStage& stage,
                    HeldInstrument instrument)
{
    return placeNow(pose, rootOf(stage, instrument));
}

StrapLine strapLineOn(const FigureParts& figure, HeldInstrument instrument, bool isSeatedPlayer)
{
    // The bench's height; the others differ by less than a strap gives.
    auto player = isSeatedPlayer ? sitAt(figure, {0.f, 0.494f, 0.f}, 0.f, {})
                                 : standAt(figure, {});
    auto place = heldPlace(figure, player, instrument, {});
    auto s = figure.body.skeleton.scale;
    auto back = pointIn(jointOf(figure, player, Joint::Chest), {0.f, 0.04f * s, -0.135f * s});
    return {pointFrom(place, pointsOf(figure, player).shoulderTops[0]), pointFrom(place, back)};
}

void handsOnInstrument(StagePose& pose,
                       const ControlRoomStage& stage,
                       CastMember member,
                       FigurePose& player,
                       HeldInstrument instrument,
                       const HandsOnInstrument& hands,
                       InstrumentFit* fit)
{
    const auto& figure = stage.performers.of(member);
    auto place = instrumentPlace(pose, stage, instrument);
    auto left = 0.f;
    auto right = 0.f;
    auto forearm = 0.f;

    if (hands.left)
        left = handOnNeck(figure,
                          player,
                          Side::Left,
                          place,
                          neckAt(stage, instrument, hands.fret),
                          {.elbowRaise = hands.leftElbowRaise});

    if (hands.right && isBass(instrument))
        right = fingersOnBass(figure, player, place, hands.rightElbowRaise);
    else if (hands.right)
    {
        const auto& guitar = guitarOf(stage, instrument);
        right = pickAtStrings(
            pose, stage, figure, player, place, guitar, hands.rightElbowRaise);
        auto elbow = jointOf(figure, player, Joint::RightForearm).translation;
        auto wrist = jointOf(figure, player, Joint::RightHand).translation;
        forearm = distanceToLine(pointIn(place, guitar.forearmRest), elbow, wrist)
                  - 0.036f * figure.body.skeleton.girth;
    }

    if (fit != nullptr)
    {
        fit->leftHand = left;
        fit->rightHand = right;
        fit->forearm = forearm;
    }
}

InstrumentFit giveInstrument(StagePose& pose,
                             const ControlRoomStage& stage,
                             CastMember member,
                             FigurePose& player,
                             HeldInstrument instrument,
                             const Holding& how)
{
    const auto& figure = stage.performers.of(member);
    auto sits = isSeated(figure, player);
    auto fit = InstrumentFit {};
    fit.instrument = heldPlace(figure, player, instrument, how);
    fit.support = how.shift.y;
    auto fretting = neckAt(stage, instrument, how.hands.fret).frame.translation;
    lookAt(figure, player, how.look.value_or(pointIn(fit.instrument, fretting)));
    fit.strap =strapMiss(figure, player, instrument, fit.instrument);

    auto root = rootOf(stage, instrument);
    pose.show(root);
    pose.place(root, fit.instrument);

    if (how.hasStrap.value_or(!sits))
        wearStrap(pose, stage, instrument, sits, how.bassStrap);

    handsOnInstrument(pose, stage, member, player, instrument, how.hands, &fit);
    return fit;
}

void wearStrap(StagePose& pose,
               const ControlRoomStage& stage,
               HeldInstrument instrument,
               bool isSeatedPlayer,
               Props::BassStrapStyle bassStrap)
{
    const auto& people = stage.performers;
    const auto unshaped = ControlRoomPerformers::Straps {.bass = stage.bassStraps,
                                                   .redBrown = stage.redBrownStrap,
                                                   .sunburst = stage.sunburstStrap};

    for (const auto* straps: {&unshaped, &people.seatedStraps, &people.standingStraps})
        for (auto style: {Props::BassStrapStyle::RedStitched,
                          Props::BassStrapStyle::LightPunched,
                          Props::BassStrapStyle::PlainDark})
            pose.hide(strapOf(*straps, instrument, style));

    pose.show(strapOf(isSeatedPlayer ? people.seatedStraps : people.standingStraps,
                      instrument,
                      bassStrap));
}

namespace
{
// Filled by the takes' static objects, before any stage is built.
std::vector<FittedBassStrap::Fit>& fittedStraps()
{
    static auto fits = std::vector<FittedBassStrap::Fit> {};
    return fits;
}

Vec3 withoutPartAlong(const Vec3& vector, const Vec3& axis)
{
    return vector - axis * dot(vector, axis);
}
} // namespace

FittedBassStrap::FittedBassStrap(Fit fit)
    : index(fittedStraps().size())
{
    fittedStraps().push_back(std::move(fit));
}

const std::vector<FittedBassStrap::Fit>& FittedBassStrap::allFits()
{
    return fittedStraps();
}

void FittedBassStrap::wear(StagePose& pose, const FigurePose& player, const TRS& bass) const
{
    const auto& stage = controlRoomStage();
    const auto& strap = stage.performers.fittedBassStraps[index];

    // Any one hides all the usual ones; then that goes as well.
    constexpr auto usual = Props::BassStrapStyle::RedStitched;
    wearStrap(pose, stage, HeldInstrument::Bass, true, usual);
    pose.hide(strapOf(stage.performers.seatedStraps, HeldInstrument::Bass, usual));

    for (const auto& other: stage.performers.fittedBassStraps)
        pose.hide(other.node);

    pose.show(strap.node);
    auto now = Performance::bassStrapFor(stage.performers.bassist, player, bass, usual);
    bendBassStrap(pose, stage, strap.node, strap.shoulder, now.shoulder);
}

void bendBassStrap(StagePose& pose,
                   const ControlRoomStage& stage,
                   NodeHandle strap,
                   const Vec3& shaped,
                   const Vec3& shoulder)
{
    const auto& bass = stage.bass;
    auto buttons = bass.hornButton - bass.tailButton;
    auto axis = normalize(buttons);
    auto from = withoutPartAlong(shaped - bass.tailButton, axis);
    auto to = withoutPartAlong(shoulder - bass.tailButton, axis);

    // Drawn in for a shoulder that is closer. A placement scales only along the
    // bass's axes, so the length is made up and the tilt turned back: both ends
    // stay on their buttons.
    auto drawnIn = std::clamp(length(to) / length(from), 0.65f, 1.1f);
    auto across = drawnIn * std::hypot(buttons.y, buttons.z);
    auto along = std::sqrt(dot(buttons, buttons) - across * across);
    auto scale = Vec3 {along / std::abs(buttons.x), drawnIn, drawnIn};
    auto tilted = normalize(scale * buttons);
    auto tilt = cross(tilted, axis);
    auto untilt = Quat {};

    if (length(tilt) > 0.0001f)
        untilt = Quat::fromAxisAngle(normalize(tilt), std::atan2(length(tilt), dot(tilted, axis)));

    // Then turned about the buttons.
    auto drawn = withoutPartAlong(untilt * (scale * (shaped - bass.tailButton)), axis);
    auto angle = std::atan2(dot(axis, cross(drawn, to)), dot(drawn, to));

    auto about = TRS {};
    about.scale = scale;
    about.rotation = Quat::fromAxisAngle(axis, angle) * untilt;
    about.translation = bass.tailButton - about.rotation * (scale * bass.tailButton);
    pose.place(strap, combined(about, pose.rest(strap)));
}

float reachForNeck(const StagePose& pose,
                   const ControlRoomStage& stage,
                   CastMember member,
                   FigurePose& other,
                   HeldInstrument instrument,
                   float fret)
{
    // A right hand from the thin strings' side has its index finger towards the
    // guitar's body.
    auto neck = neckAt(stage, instrument, fret);
    neck.frame.rotation = neck.frame.rotation * turnY(180.f);
    return handOnNeck(stage.performers.of(member),
                      other,
                      Side::Right,
                      instrumentPlace(pose, stage, instrument),
                      neck,
                      {});
}

PlayerBehind seatedBehind(StagePose& pose,
                          const ControlRoomStage& stage,
                          CastMember member,
                          HeldInstrument instrument,
                          const Behind& how,
                          const Wearing& wearing)
{
    const auto& figure = stage.performers.of(member);
    auto place = instrumentPlace(pose, stage, instrument);
    auto facing = yawOf(place) + how.turn;
    auto seat = seatPlace(pose, stage, how.seat).translation;
    auto sitting = Sitting {.lean = how.lean, .kneesApart = how.kneesApart};

    if (how.raiseSeat)
    {
        // The knees stay down, so halfway along the thigh half of it arrives.
        auto top = supportOn(figure, sitAt(figure, seat, facing, sitting), instrument, how.alongThigh);
        auto change = 2.f * (place.translation.y - top.y);
        seat.y += raiseTop(pose, stage, how.seat, change);
    }

    auto flat = FootPlace {
        .position = pointsOf(figure, sitAt(figure, seat, facing, sitting)).soles[1].translation};

    auto withEffort = [&](float effort)
    {
        sitting.rightFoot = footToMeet(flat, facing, effort);
        return sitAt(figure, seat, facing, sitting);
    };
    auto isTooLow = [&](float effort)
    {
        auto top = supportOn(figure, withEffort(effort), instrument, how.alongThigh);
        return top.y < place.translation.y;
    };

    auto low = -1.f;
    auto high = 1.f;

    for (int i = 0; i < 14; ++i)
    {
        auto middle = 0.5f * (low + high);
        (isTooLow(middle) ? low : high) = middle;
    }

    auto player = withEffort(0.5f * (low + high));
    bringUnder(figure, player, instrument, place, how.alongThigh);

    if (how.bringSeat)
        bringSeatTo(pose, stage, how.seat, player.place.translation, facing);

    player = shown(pose, figure, member, player, wearing);
    auto result = finishedBehind(pose, stage, member, player, instrument, how);
    seat = seatPlace(pose, stage, how.seat).translation;
    result.fit.seat = length(onFloor(seat - result.player.place.translation));
    return result;
}

PlayerBehind standingBehind(StagePose& pose,
                            const ControlRoomStage& stage,
                            CastMember member,
                            HeldInstrument instrument,
                            const Behind& how,
                            const Wearing& wearing)
{
    const auto& figure = stage.performers.of(member);
    auto place = instrumentPlace(pose, stage, instrument);
    auto player = standAt(figure,
                          {.position = onFloor(place.translation),
                           .facing = yawOf(place) + how.turn,
                           .lean = how.lean});
    bringUnder(figure, player, instrument, place, how.alongThigh);
    player = shown(pose, figure, member, player, wearing);
    return finishedBehind(pose, stage, member, player, instrument, how);
}
} // namespace Avenger
