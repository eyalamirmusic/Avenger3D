#include "Film/Stages/LiveRoomCast.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
using namespace Characters;

constexpr auto degrees = 57.29578f;
constexpr auto upwards = Vec3 {0.f, 1.f, 0.f};

TRS inverseOf(const TRS& place)
{
    auto back = place.rotation.conjugate();
    return at((back * place.translation) * -1.f, back);
}

Vec3 pointIn(const TRS& place, const Vec3& point)
{
    return place.translation + place.rotation * point;
}

Vec3 mixed(const Vec3& from, const Vec3& to, float amount)
{
    return from + (to - from) * amount;
}

float headingOf(const Vec3& direction)
{
    return std::atan2(direction.x, direction.z) * degrees;
}

TRS jointIn(const FigureParts& figure, const FigurePose& pose, Joint joint)
{
    return combined(pose.place,
                    placementsOf(figure.body.skeleton, pose.body)[Characters::indexOf(joint)]);
}

// ------------------------------------------------------------------ drummer

float reachOf(const LiveRoomStage& stage, Side side)
{
    const auto& sticks = stage.held.sticks;
    return side == Side::Left ? sticks.left.reach : sticks.right.reach;
}

// A direction of the kit's space.
Vec3 turnedWithKit(const Vec3& direction)
{
    return fromDrumKit(direction) - fromDrumKit({});
}

// Level or up to the high cymbals, down to the drums.
float pitchFor(float height)
{
    auto high = std::clamp((height - 0.7f) / 0.6f, 0.f, 1.f);
    return 14.f - 26.f * high;
}

// ------------------------------------------------------------------- figures

// Lowers the hips over feet that stay on the floor. Where the legs are too short
// to go up, the whole figure does.
void raiseHips(const FigureParts& figure, FigurePose& pose, float height, float stance)
{
    if (height > 0.f)
    {
        pose.place.translation.y += height;
        return;
    }

    pose.body.pelvis.y += height;

    for (auto side: {Side::Left, Side::Right})
        placeFoot(figure.body.skeleton,
                  pose.body,
                  side,
                  {.position = {signOf(side) * 0.5f * stance, 0.f, 0.f},
                   .rotation = turnY(signOf(side) * 9.f)});
}

// ---------------------------------------------------------------- guitarist

constexpr auto guitaristStance = 0.27f;
constexpr auto pickTip = 0.018f;

// Hanging on somebody who stands at the origin: the neck to his left, up and to
// the front, the body's lower edge at the hip.
TRS usualHang()
{
    return at({-0.11f, 0.965f, 0.165f}, turnY(-20.f) * turnX(-6.f) * turnZ(36.f));
}

FigurePose calmGuitarist(const FigureParts& figure)
{
    return standAt(figure, {.options = {.stance = guitaristStance}, .lean = 2.f});
}

FigurePose standingGuitarist(const FigureParts& figure,
                             const GuitaristPlace& place,
                             const Vec3& feet,
                             float heading)
{
    return standAt(figure,
                   {.position = feet,
                    .facing = heading,
                    .options = {.stance = guitaristStance, .weightShift = 0.25f},
                    .lean = place.lean});
}

FigurePose seatedGuitarist(const FigureParts& figure,
                           const GuitaristPlace& place,
                           const Vec3& seat,
                           float heading)
{
    return seatAt(figure,
                  {.seat = seat,
                   .facing = heading,
                   .lean = place.lean + 8.f,
                   .feetForward = 0.36f,
                   .kneesApart = 0.34f});
}

// On the fingerboard's middle, +X to the nut and +Y out of the board.
TRS neckAt(const Props::GuitarParts& guitar, const TRS& place, float fret)
{
    const auto& board = guitar.fretboard;
    auto middle = (board.openPoint(2, fret) + board.openPoint(3, fret)) * 0.5f;
    return combined(place, at(middle, turnX(90.f)));
}

void lookAsAsked(const LiveRoomStage& stage,
                 FigurePose& pose,
                 const GuitaristPlace& place,
                 const TRS& guitar)
{
    auto neck = neckAt(stage.held.guitar, guitar, place.hands.fret).translation;
    lookAt(stage.performers.guitarist,
           pose,
           place.lookTo.value_or(neck),
           {.chest = 0.05f, .head = 0.75f});
}

void placeChair(StagePose& pose,
                const LiveRoomStage& stage,
                const FigurePose& player,
                bool hasChair)
{
    auto chair = stage.room.dressing.foldingChair;

    if (!hasChair)
        return;

    auto floor = player.place.translation;
    pose.place(chair,
               at({floor.x, 0.f, floor.z},
                  turnY(headingOf(player.place.rotation * Vec3 {0.f, 0.f, 1.f}))));
    pose.show(chair);
}

void showGuitar(StagePose& pose, const LiveRoomStage& stage, const TRS& guitar, bool hasStrap)
{
    const auto& held = stage.held;
    pose.place(held.guitarHold, guitar);
    pose.show(held.guitarHold);

    if (hasStrap)
        pose.show(held.strap);
    else
        pose.hide(held.strap);
}

void measureFit(PlacedGuitarist& player, const TRS& natural)
{
    player.off = player.guitar.translation - natural.translation;
    auto turn = player.guitar.rotation * natural.rotation.conjugate();
    player.turnedOff = 2.f * std::acos(std::min(std::abs(turn.w), 1.f)) * degrees;
}
} // namespace

// ------------------------------------------------------------------ drummer

FigurePose drummerAtKit(const LiveRoomStage& stage, const DrummerPlace& place)
{
    const auto& figure = stage.performers.drummer;
    const auto& pedals = stage.performers.pedals;
    const auto& kit = stage.drumKit;
    const auto& leftPedal = place.isLeftFootOnHiHat ? pedals.hiHat : pedals.leftKick;
    auto pose = seatAt(figure,
                       {.seat = fromDrumKit(kit.seat.point),
                        .facing = stage.positions.drummer.headingDegrees,
                        .lean = place.lean,
                        .leftFoot = leftPedal.at(
                            place.leftPress.value_or(place.isLeftFootOnHiHat ? 1.f : 0.f)),
                        .rightFoot = pedals.rightKick.at(place.rightPress)});
    dress(pose, CastMember::Drummer, place.outfit, place.accessories);

    const auto& snare = kit[Props::Drum::Snare].head;
    lookAt(figure, pose, fromDrumKit(snare.point + Vec3 {-0.05f, 0.15f, 0.35f}));
    pose.right = stickHand(figure.right.skeleton);
    pose.left = stickHand(figure.left.skeleton);
    strikeWith(stage, pose, Side::Right, snare.point + Vec3 {-0.03f, 0.f, 0.f}, {.lift = 0.04f});
    strikeWith(stage, pose, Side::Left, snare.point + Vec3 {0.03f, 0.f, 0.02f}, {.lift = 0.04f});
    return pose;
}

void showDrummer(StagePose& pose,
                 const LiveRoomStage& stage,
                 const FigurePose& drummer,
                 const StickRock& rock)
{
    const auto& figure = stage.performers.drummer;
    const auto& held = stage.held;
    applyFigurePose(pose, figure, drummer);
    pose.show(figure.root);

    auto put = [&](NodeHandle hold, Side side, float lifted)
    {
        pose.place(hold,
                   heldIn(figure, drummer, side, stickInHand(figure.hand(side).skeleton, lifted)));
        pose.show(hold);
    };
    put(held.rightStickHold, Side::Right, rock.right);
    put(held.leftStickHold, Side::Left, rock.left);
}

FigurePose seatDrummer(StagePose& pose, const LiveRoomStage& stage, const DrummerPlace& place)
{
    auto drummer = drummerAtKit(stage, place);
    showDrummer(pose, stage, drummer);
    return drummer;
}

float strikeWith(const LiveRoomStage& stage,
                 FigurePose& drummer,
                 Side side,
                 const Vec3& kitPoint,
                 const StrikeOptions& options)
{
    const auto& figure = stage.performers.drummer;
    auto tip = fromDrumKit(kitPoint) + upwards * options.lift;

    // From about the elbow, a little out from the shoulder and before it.
    auto shoulder = jointIn(figure, drummer, on(side, Joint::LeftUpperArm)).translation;
    auto elbow = shoulder + turnedWithKit({signOf(side) * 0.07f, 0.f, 0.06f});
    auto across = tip - elbow;
    auto pitch = options.pitch.value_or(pitchFor(tip.y));

    // Beside him the elbow goes out and the stick points more to the front: the
    // arm cannot fold up behind it.
    auto near = std::clamp((0.62f - std::hypot(across.x, across.z)) / 0.2f, 0.f, 1.f);
    auto outwards = -signOf(side) * 45.f * near;
    auto heading = headingOf({across.x, 0.f, across.z}) + outwards + options.turn;
    auto turn = turnY(heading) * turnX(pitch);
    auto grip = at(tip - turn * Vec3 {0.f, 0.f, reachOf(stage, side)}, turn);
    holdAt(figure,
           drummer,
           side,
           grip,
           stickInHand(figure.hand(side).skeleton, options.rock),
           {.elbowRaise = 8.f});
    return length(stickTip(stage, drummer, side, options.rock) - tip);
}

void leanTowards(FigurePose& drummer, Side side, const Vec3& kitPoint, float amount)
{
    // Seen from the seat; the shoulder comes round on the other side.
    auto far = std::hypot(kitPoint.x, kitPoint.z);
    auto sideways = far > 1e-3f ? kitPoint.x / far : 0.f;
    auto ahead = far > 1e-3f ? kitPoint.z / far : 1.f;
    auto left = 14.f * sideways;
    auto twist = 24.f * sideways - signOf(side) * 14.f * std::max(ahead, 0.f);
    leanTorso(drummer.body,
              amount * 14.f * std::max(ahead, 0.f),
              amount * left,
              amount * twist);
}

Vec3 stickTip(const LiveRoomStage& stage, const FigurePose& drummer, Side side, float rock)
{
    const auto& figure = stage.performers.drummer;
    auto stick = heldIn(figure, drummer, side, stickInHand(figure.hand(side).skeleton, rock));
    return pointIn(stick, {0.f, 0.f, reachOf(stage, side)});
}

// ------------------------------------------------------------------- singer

PlacedSinger singerAt(const LiveRoomStage& stage, const SingerPlace& place)
{
    constexpr auto stance = 0.3f;
    const auto& figure = stage.performers.singer;
    auto singer = PlacedSinger {.facing = place.spot.facing()};
    auto& pose = singer.pose;
    pose = standAt(figure,
                   {.position = place.spot.feet,
                    .facing = place.spot.headingDegrees,
                    .options = {.stance = stance, .weightShift = 0.2f},
                    .lean = place.lean});
    dress(pose, CastMember::Vocalist, place.outfit, place.accessories);

    auto points = pointsOf(figure, pose);
    auto eyes = (points.eyes[0] + points.eyes[1]) * 0.5f;
    auto up = place.chinUp / degrees;
    lookAt(figure,
           pose,
           eyes + (singer.facing * std::cos(up) + upwards * std::sin(up)) * 4.f,
           {.chest = 0.f, .head = 1.f});
    auto lips = [&] { return pointsOf(figure, pose).mouth.translation; };

    if (place.mouth)
    {
        raiseHips(figure, pose, place.mouth->y - lips().y, stance);
        auto rest = *place.mouth - lips();
        pose.place.translation = pose.place.translation + rest;
    }

    singer.mouth = lips();
    return singer;
}

void showSinger(StagePose& pose, const LiveRoomStage& stage, const FigurePose& singer)
{
    applyFigurePose(pose, stage.performers.singer, singer);
    pose.show(stage.performers.singer.root);
}

PlacedSinger
    standSinger(StagePose& pose, const LiveRoomStage& stage, const SingerPlace& place)
{
    auto singer = singerAt(stage, place);
    showSinger(pose, stage, singer.pose);
    return singer;
}

void bringMicrophone(StagePose& pose,
                     const LiveRoomStage& stage,
                     const MicrophoneRig& rig,
                     const PlacedSinger& singer,
                     const MicrophoneForSinger& options)
{
    auto heading = turnY(headingOf(singer.facing) + options.toHisLeft);
    placeMicrophone(pose,
                    rig,
                    {.mouth = singer.mouth,
                     .facing = heading * turnX(options.down) * Vec3 {0.f, 0.f, 1.f},
                     .distance = options.distance});

    if (options.light > 0.f)
        lightSinger(pose, stage, singer.mouth, singer.facing, options.light);
}

void openArms(const LiveRoomStage& stage, FigurePose& singer, float amount)
{
    const auto& figure = stage.performers.singer;
    auto open = singer;
    auto s = figure.body.skeleton.scale;
    auto chest = jointIn(figure, singer, Joint::Chest);

    // From between the shoulders, for the left arm; the palms to the front and
    // up, the elbows bent.
    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);
        auto wrist = chest.translation
                     + singer.place.rotation * (Vec3 {sign * 0.47f, 0.f, 0.27f} * s);
        auto fingers = Vec3 {sign * 0.62f, 0.62f, 0.4f};
        auto palm = Vec3 {-sign * 0.35f, 0.45f, 0.8f};
        open.hand(side) = openHand(1.f);
        holdAt(figure,
               open,
               side,
               at(wrist, singer.place.rotation * handTurn(fingers, palm)));
    }

    singer = blend(singer, open, amount);
}

// ---------------------------------------------------------------- guitarist

TRS guitarOnStrap(const LiveRoomStage& stage, const FigurePose& player)
{
    // It goes with the chest, as the strap does.
    const auto& figure = stage.performers.guitarist;
    auto calm = jointIn(figure, calmGuitarist(figure), Joint::Chest);
    auto now = jointIn(figure, player, Joint::Chest);
    return combined(now, combined(inverseOf(calm), usualHang()));
}

TRS guitarOnThigh(const LiveRoomStage& stage, const FigurePose& player)
{
    const auto& figure = stage.performers.guitarist;
    const auto& skeleton = figure.body.skeleton;
    auto thigh = jointIn(figure, player, Joint::RightThigh);
    auto top = pointIn(thigh, {0.f, -0.42f * skeleton.thigh, 0.f})
               + upwards * (0.082f * skeleton.girth);
    return at(top, player.place.rotation * turnY(-14.f) * turnX(-9.f) * turnZ(18.f));
}

void playGuitar(const LiveRoomStage& stage, PlacedGuitarist& player, const GuitarHands& hands)
{
    const auto& figure = stage.performers.guitarist;
    const auto& guitar = stage.held.guitar;
    auto& pose = player.pose;

    // The right hand comes over the body's upper edge, the palm to the strings.
    auto inHand = pickInHand(figure.right.skeleton);
    auto wrist = player.guitar.rotation * handTurn({0.8f, -0.55f, -0.22f}, {0.f, 0.f, -1.f});
    auto turn = wrist * inHand.rotation;
    auto strings = (guitar.pickPoints[2] + guitar.pickPoints[3]) * 0.5f;
    auto tip = pointIn(player.guitar, strings + Vec3 {0.f, 0.f, hands.pickLift});
    pose.right = pickHand(figure.right.skeleton);
    player.pickMiss = holdAt(figure,
                             pose,
                             Side::Right,
                             at(tip - turn * Vec3 {0.f, 0.f, pickTip}, turn),
                             inHand,
                             {.elbowRaise = 14.f});

    // The index finger's natural place is nearer to the nut than the hand's.
    const auto& skeleton = figure.left.skeleton;
    auto shape = NeckShape {.width = 2.f * guitar.fretboard.halfWidth(hands.fret)};
    auto neck = neckAt(guitar, player.guitar, hands.fret);
    neck.translation = pointIn(neck, {-frettingReach(skeleton, Finger::Index), 0.f, 0.f});
    pose.left = frettingHand(skeleton,
                             {FrettingFinger {.string = 2.f},
                              FrettingFinger {.string = 3.f},
                              FrettingFinger {.string = 4.f},
                              FrettingFinger {.string = 2.f, .press = 0.2f}},
                             shape);
    player.fretMiss = holdAt(figure, pose, Side::Left, neck, neckInHand(skeleton, shape));
}

void showGuitarist(StagePose& pose, const LiveRoomStage& stage, const FigurePose& guitarist)
{
    const auto& figure = stage.performers.guitarist;
    applyFigurePose(pose, figure, guitarist);
    pose.show(figure.root);

    // The pick's tip is along its -Y and its faces are along Z.
    auto grip = heldIn(figure, guitarist, Side::Right, pickInHand(figure.right.skeleton));
    pose.place(stage.held.pick, combined(grip, at({}, turnZ(-90.f) * turnX(-90.f))));
    pose.show(stage.held.pick);
}

PlacedGuitarist
    standGuitarist(StagePose& pose, const LiveRoomStage& stage, const GuitaristPlace& place)
{
    auto player = PlacedGuitarist {};
    player.pose = standingGuitarist(stage.performers.guitarist,
                                    place,
                                    place.spot.feet,
                                    place.spot.headingDegrees);
    dress(player.pose, CastMember::Guitarist, place.outfit, place.accessories);
    lookAsAsked(stage, player.pose, place, guitarOnStrap(stage, player.pose));
    player.guitar = guitarOnStrap(stage, player.pose);
    playGuitar(stage, player, place.hands);
    showGuitar(pose, stage, player.guitar, true);
    showGuitarist(pose, stage, player.pose);
    return player;
}

PlacedGuitarist
    seatGuitarist(StagePose& pose, const LiveRoomStage& stage, const GuitaristPlace& place)
{
    auto player = PlacedGuitarist {};
    player.pose = seatedGuitarist(stage.performers.guitarist,
                                  place,
                                  place.spot.feet + upwards * place.seatHeight,
                                  place.spot.headingDegrees);
    dress(player.pose, CastMember::Guitarist, place.outfit, place.accessories);
    player.guitar = guitarOnThigh(stage, player.pose);
    lookAsAsked(stage, player.pose, place, player.guitar);
    playGuitar(stage, player, place.hands);
    showGuitar(pose, stage, player.guitar, false);
    showGuitarist(pose, stage, player.pose);
    placeChair(pose, stage, player.pose, place.hasChair);
    return player;
}

PlacedGuitarist guitaristBehind(StagePose& pose,
                                const LiveRoomStage& stage,
                                const TRS& guitar,
                                GuitarPosture posture,
                                const GuitaristPlace& place)
{
    const auto& figure = stage.performers.guitarist;
    auto isStanding = posture == GuitarPosture::Standing;
    auto natural = [&](const FigurePose& player)
    { return isStanding ? guitarOnStrap(stage, player) : guitarOnThigh(stage, player); };
    auto posed = [&](const Vec3& feet, float heading, float seatHeight)
    {
        return isStanding
                   ? standingGuitarist(figure, place, feet, heading)
                   : seatedGuitarist(figure, place, feet + upwards * seatHeight, heading);
    };

    // From how it is on somebody at the origin to where and which way he is.
    auto strings = Vec3 {0.f, 0.f, 1.f};
    auto usual = natural(posed({}, 0.f, place.seatHeight));
    auto heading = headingOf(guitar.rotation * strings) - headingOf(usual.rotation * strings);
    auto feet = guitar.translation - turnY(heading) * usual.translation;
    auto higher = feet.y;
    feet.y = 0.f;

    // He can sink into his knees, but not grow; a seat goes both ways.
    auto seatHeight = std::clamp(place.seatHeight + higher, 0.3f, 0.75f);
    auto player = PlacedGuitarist {.guitar = guitar};
    player.pose = posed(feet, heading, seatHeight);

    if (isStanding && higher < 0.f)
        raiseHips(figure, player.pose, std::max(higher, -0.2f), guitaristStance);

    dress(player.pose, CastMember::Guitarist, place.outfit, place.accessories);

    // The guitar stays, so he moves for what turning the head did to the chest.
    lookAsAsked(stage, player.pose, place, guitar);
    auto rest = guitar.translation - natural(player.pose).translation;
    player.pose.place.translation = player.pose.place.translation + Vec3 {rest.x, 0.f, rest.z};
    measureFit(player, natural(player.pose));
    playGuitar(stage, player, place.hands);
    showGuitarist(pose, stage, player.pose);

    if (!isStanding)
        placeChair(pose, stage, player.pose, place.hasChair);

    return player;
}

// ----------------------------------------------------- for the stage's build()

namespace
{
// How the ball of a foot lies on an anchor of a footboard at this moment.
FootPlace footOn(const EACPModels::EvaluatedPose& evaluated, const Props::BodyAnchor& anchor)
{
    auto world = evaluated.worldMatrixOf(anchor.node.index);
    auto origin = transformPoint(world, Vec3 {});
    auto ahead = normalize(transformPoint(world, Vec3 {0.f, 0.f, 1.f}) - origin);
    return {.position = origin,
            .toesOut = 0.f,
            .heelUp = -std::asin(std::clamp(ahead.y, -1.f, 1.f)) * degrees};
}
} // namespace

FootPlace LiveRoomPedal::at(float press) const
{
    auto mix = [&](float from, float to) { return from + (to - from) * press; };
    return {.position = mixed(up.position, down.position, press),
            .toesOut = mix(up.toesOut, down.toesOut),
            .heelUp = mix(up.heelUp, down.heelUp)};
}

LiveRoomPerformers addLiveRoomPerformers(StageBuilder& builder, const Props::DrumKitParts& kit)
{
    auto performers = LiveRoomPerformers {};
    performers.drummer = addFigure(builder, castFigure(CastMember::Drummer));
    performers.singer = addFigure(builder, castFigure(CastMember::Vocalist));
    performers.guitarist = addFigure(builder, castFigure(CastMember::Guitarist));

    auto pressed = [&](float press)
    {
        auto pose = StagePose {builder.getModel()};
        Props::poseKickPedal(pose, kit.rightPedal, press);
        Props::poseKickPedal(pose, kit.leftPedal, press);
        Props::poseHiHat(pose, kit.hiHat, 1.f - press);
        return pose.evaluate();
    };
    auto up = pressed(0.f);
    auto down = pressed(1.f);
    auto pedal = [&](const Props::BodyAnchor& anchor)
    { return LiveRoomPedal {footOn(up, anchor), footOn(down, anchor)}; };
    performers.pedals = {.rightKick = pedal(kit.rightFoot),
                         .leftKick = pedal(kit.leftFootOnKick),
                         .hiHat = pedal(kit.leftFootOnHiHat)};
    return performers;
}

Vector<Vec3> strapPathFor(const FigureParts& guitarist, const Props::GuitarParts& guitar)
{
    auto hang = usualHang();
    auto shoulder = pointsOf(guitarist, calmGuitarist(guitarist)).shoulderTops[0]
                    + Vec3 {0.f, 0.006f, 0.f};
    auto horn = pointIn(hang, guitar.hornButton);
    auto end = pointIn(hang, guitar.endButton);
    auto low = mixed(horn, shoulder, 0.35f);
    auto high = mixed(horn, shoulder, 0.75f);
    low.z = std::max(low.z, 0.145f);
    high.z = std::max(high.z, 0.115f);

    auto points = Vector<Vec3> {low,
                                high,
                                shoulder,
                                {0.75f * shoulder.x, shoulder.y - 0.1f, -0.125f},
                                {0.25f * shoulder.x, shoulder.y - 0.28f, -0.15f},
                                {-0.1f, end.y + 0.16f, -0.135f},
                                {-0.2f, end.y + 0.05f, -0.04f}};
    auto toGuitar = inverseOf(hang);
    auto path = Vector<Vec3> {};

    for (const auto& point: points)
        path.add(pointIn(toGuitar, point));

    return path;
}
} // namespace Avenger
