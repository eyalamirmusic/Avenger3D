#include "Film/Stages/JordanStudioCast.h"

#include "Film/Characters/Cast.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger
{
namespace
{
using namespace Characters;

constexpr auto toDegrees = 180.f / std::numbers::pi_v<float>;
constexpr auto up = Vec3 {0.f, 1.f, 0.f};
constexpr auto bothSides = {Side::Left, Side::Right};

// The tops of the thighs above their bones, for a thigh of usual girth, and the
// folds of the shorts on them.
constexpr auto thighThickness = 0.078f;
constexpr auto clothThickness = 0.012f;

// The tablet's middle, ahead of the hips: its near edge is clear of the belly.
constexpr auto tabletAhead = 0.33f;

constexpr auto tableSeatHeight = 0.46f;

constexpr auto elbowsOut = 20.f;

// Where the footage has him against the zones, by the size and height of his head
// in the picture. In the standing shots, which all end at his hips, he is this
// much higher than a man of 1.75 on the floor. He kneels at the bass half of the
// keys, sits close to the desk, and at the synth as high as on a bar stool.
constexpr auto standingRise = 0.14f;
constexpr auto kneelingShift = Vec3 {0.1f, 0.f, 0.36f};
constexpr auto kneelingKeys = JordanKeys {.left = 31, .right = 50, .tilt = 25.f};
constexpr auto deskShift = Vec3 {0.2f, 0.f, 0.f};
constexpr auto synthShift = Vec3 {-0.27f, 0.3f, 0.13f};

struct Setting
{
    Vec3 position;
    float facing = 0.f;
    float lean = 0.f;
    JordanHead head = JordanHead::Bare;
};

Setting settingFrom(const Setting& usual, const JordanOptions& options)
{
    return {.position = usual.position + options.shift,
            .facing = usual.facing + options.turn,
            .lean = options.lean.value_or(usual.lean),
            .head = options.head.value_or(usual.head)};
}

Vec3 pointOn(const TRS& place, const Vec3& point)
{
    return combined(place, at(point)).translation;
}

TRS instrumentPlace(const Sets::StudioAnchor& anchor)
{
    return at(anchor.position, turnY(anchor.facing) * turnY(180.f));
}

// Head bowed to what he plays.
void lookDownAt(const JordanStudioStage& stage, FigurePose& pose, const Vec3& point)
{
    lookAt(stage.jordanFigure, pose, point, {.chest = 0.1f, .head = 0.9f});
}

void playTablet(const JordanStudioStage& stage, FigurePose& pose, const TRS& tablet)
{
    lookDownAt(stage, pose, tablet.translation);
    handsOverTablet(stage, pose, tablet);
}

void playWorkstation(const JordanStudioStage& stage, FigurePose& pose, const JordanKeys& keys)
{
    auto place = workstationPlace(stage);

    if (const auto* key = stage.workstation.findKey((keys.left + keys.right) / 2))
        lookAt(stage.jordanFigure,
               pose,
               pointOn(place, key->fingertip),
               {.chest = 0.1f, .head = 0.7f});

    handsOverKeys(stage, pose, stage.workstation, place, keys);
}

Vec3 middleOf(const JordanStudioStage& stage, const FigurePose& pose, Joint left, Joint right)
{
    auto joints = placementsOf(stage.jordanFigure.body.skeleton, pose.body);
    auto middle = (joints[indexOf(left)].translation + joints[indexOf(right)].translation) * 0.5f;
    return pointOn(pose.place, middle);
}

FigurePose seated(const JordanStudioStage& stage, const Setting& setting, SeatPlace seat = {})
{
    seat.seat = setting.position;
    seat.facing = setting.facing;
    seat.lean = setting.lean;
    auto pose = seatAt(stage.jordanFigure, seat);
    putOnJordan(pose, setting.head);
    return pose;
}

Vector<const Props::KeyboardKey*> whiteKeysOf(const Props::KeyboardParts& keyboard)
{
    auto white = Vector<const Props::KeyboardKey*> {};

    for (const auto& key: keyboard.keys)
        if (!key.isBlack)
            white.add(&key);

    return white;
}

// Of the white key with this note, or of the one below a black one's.
int indexOfNote(const Vector<const Props::KeyboardKey*>& white, int note)
{
    auto index = 0;

    for (int i = 0; i < static_cast<int>(white.size()); ++i)
        if (white[i]->note <= note)
            index = i;

    return index;
}
} // namespace

void putOnJordan(FigurePose& jordan, JordanHead head)
{
    auto name = head == JordanHead::Headphones ? "headphones"
                : head == JordanHead::Bare     ? "none"
                                               : "headphones-glasses";
    dress(jordan, CastMember::Jordan, "brown-print", name);
}

TRS workstationPlace(const JordanStudioStage& stage)
{
    return instrumentPlace(stage.set.workstation);
}

TRS synthStationPlace(const JordanStudioStage& stage)
{
    return instrumentPlace(stage.set.synth);
}

FigurePose jordanStanding(const JordanStudioStage& stage, const JordanOptions& options)
{
    auto feet = pointOn(workstationPlace(stage), stage.workstation.playerPosition);
    auto setting = settingFrom({.position = feet + up * standingRise,
                                .facing = stage.set.workstationZone.facing,
                                .lean = 11.f,
                                .head = JordanHead::Headphones},
                               options);
    auto pose = standAt(stage.jordanFigure,
                        {.position = setting.position,
                         .facing = setting.facing,
                         .options = {.stance = 0.26f},
                         .lean = setting.lean});
    putOnJordan(pose, setting.head);
    playWorkstation(stage, pose, {});
    return pose;
}

FigurePose jordanKneeling(const JordanStudioStage& stage, const JordanOptions& options)
{
    const auto& zone = stage.set.workstationKneelZone;
    auto setting = settingFrom({.position = zone.position + kneelingShift,
                                .facing = zone.facing,
                                .lean = 0.f,
                                .head = JordanHead::Headphones},
                               options);
    auto pose = poseAt(setting.position,
                       setting.facing,
                       kneel(stage.jordanFigure.body.skeleton, {.lean = setting.lean}));
    putOnJordan(pose, setting.head);
    playWorkstation(stage, pose, kneelingKeys);
    return pose;
}

FigurePose jordanOnLowSeat(const JordanStudioStage& stage, const JordanOptions& options)
{
    const auto& zone = stage.set.floorZone;
    auto setting = settingFrom(
        {.position = zone.position, .facing = zone.facing, .lean = 20.f}, options);
    auto pose = seated(stage, setting, {.feetForward = 0.4f, .kneesApart = 0.34f});
    playTablet(stage, pose, lapTablet(stage, pose));
    return pose;
}

FigurePose jordanOnCarpet(const JordanStudioStage& stage, const JordanOptions& options)
{
    const auto& zone = stage.set.carpetZone;
    auto setting = settingFrom(
        {.position = zone.position, .facing = zone.facing, .lean = 12.f}, options);
    auto pose =
        poseAt(setting.position,
               setting.facing,
               sitCrossLegged(stage.jordanFigure.body.skeleton, {.lean = setting.lean}));
    putOnJordan(pose, setting.head);
    playTablet(stage, pose, lapTablet(stage, pose));
    return pose;
}

FigurePose jordanAtDesk(const JordanStudioStage& stage, const JordanOptions& options)
{
    const auto& zone = stage.set.deskZone;
    auto setting = settingFrom(
        {.position = zone.position + deskShift, .facing = zone.facing, .lean = 40.f}, options);
    auto pose = seated(stage, setting);
    playTablet(stage, pose, stage.placeOf(JordanTabletPlace::DeskKeys));
    return pose;
}

FigurePose jordanAtSynth(const JordanStudioStage& stage, const JordanOptions& options)
{
    const auto& zone = stage.set.synthZone;
    auto setting = settingFrom(
        {.position = zone.position + synthShift, .facing = zone.facing, .lean = 42.f}, options);
    auto pose = seated(stage, setting);
    playTablet(stage, pose, stage.placeOf(JordanTabletPlace::SynthKeys));
    return pose;
}

FigurePose jordanHandsOnly(const JordanStudioStage& stage, const JordanOptions& options)
{
    const auto& tablet = stage.placeOf(JordanTabletPlace::DarkTable);
    auto seat = tablet.translation + tablet.rotation * Vec3 {0.f, 0.f, 0.56f};
    seat.y = tableSeatHeight;
    auto setting =
        settingFrom({.position = seat, .facing = 180.f, .lean = 4.f}, options);
    auto pose = seated(stage, setting);
    playTablet(stage, pose, tablet);
    return pose;
}

void showJordan(StagePose& pose, const JordanStudioStage& stage, const FigurePose& jordan)
{
    pose.show(stage.jordan);
    applyFigurePose(pose, stage.jordanFigure, jordan);
}

TRS lapTablet(const JordanStudioStage& stage, const FigurePose& jordan, float tilt)
{
    // From hips to knees rather than FigurePoints::lap, whose slope is wrong with
    // the legs crossed. The two agree to a millimetre on a seat.
    auto hips = middleOf(stage, jordan, Joint::LeftThigh, Joint::RightThigh);
    auto knees = middleOf(stage, jordan, Joint::LeftShin, Joint::RightShin);
    auto toKnees = normalize(knees - hips);
    auto rise = std::asin(std::clamp(toKnees.y, -1.f, 1.f)) * toDegrees;
    auto facing = std::atan2(toKnees.x, toKnees.z) * toDegrees;

    // The picture's bottom, +Z, is towards him.
    auto turn = turnY(facing + 180.f) * turnX(std::max(tilt, rise));
    auto halfDepth = 0.5f * Props::ipadSize.z;
    auto thickness = thighThickness * stage.jordanFigure.body.skeleton.girth + clothThickness;
    auto nearEdge = hips + toKnees * (tabletAhead - halfDepth) + up * thickness;
    return at(nearEdge - turn * Vec3 {0.f, 0.f, halfDepth}, turn);
}

FigurePose underTablet(const JordanStudioStage& stage, FigurePose jordan, const TRS& tablet)
{
    auto facingOf = [](const TRS& place)
    {
        auto bottom = place.rotation * Vec3 {0.f, 0.f, 1.f};
        return std::atan2(bottom.x, bottom.z) * toDegrees;
    };
    auto mine = lapTablet(stage, jordan);
    auto turn = turnY(facingOf(tablet) - facingOf(mine));
    auto toHips = jordan.place.translation - mine.translation;
    toHips.y = 0.f;

    auto hips = tablet.translation + turn * toHips;
    hips.y = jordan.place.translation.y;
    jordan.place = at(hips, turn * jordan.place.rotation);
    return jordan;
}

void moveSeatUnder(StagePose& pose, const JordanStudioStage& stage, const FigurePose& jordan)
{
    auto seat = pose.rest(stage.set.seat);
    auto facing = jordan.place.rotation * Vec3 {0.f, 0.f, 1.f};
    seat.translation.x = jordan.place.translation.x;
    seat.translation.z = jordan.place.translation.z;
    seat.rotation = turnY(std::atan2(facing.x, facing.z) * toDegrees);
    pose.place(stage.set.seat, seat);
}

void placeTabletAt(StagePose& pose, const JordanStudioStage& stage, const TRS& tablet)
{
    pose.show(stage.tablet.root);
    pose.place(stage.tablet.root, tablet);
    pose.hide(stage.darkTable);
}

float handsOverTablet(const JordanStudioStage& stage,
                      FigurePose& jordan,
                      const TRS& tablet,
                      float hover)
{
    auto worst = 0.f;

    for (auto side: bothSides)
    {
        // The picture's left is his left.
        auto out = -signOf(side);
        auto point = pointOn(
            tablet, {out * 0.052f, Props::ipadGlassHeight + hover, 0.012f});
        const auto& hand = stage.jordanFigure.hand(side).skeleton;
        jordan.hand(side) = keyboardHand(hand, {.keySpacing = 0.021f});
        worst = std::max(
            worst,
            touchWith(stage.jordanFigure,
                      jordan,
                      side,
                      Finger::Middle,
                      point,
                      tablet.rotation * Vec3 {0.f, -1.f, 0.f},
                      {.fingers = tablet.rotation * Vec3 {-out * 0.3f, 0.f, -1.f},
                       .elbowRaise = elbowsOut}));
    }

    return worst;
}

float handsOverKeys(const JordanStudioStage& stage,
                    FigurePose& jordan,
                    const Props::KeyboardParts& keyboard,
                    const TRS& place,
                    const JordanKeys& keys)
{
    const auto& figure = stage.jordanFigure;
    auto white = whiteKeysOf(keyboard);
    auto worst = 0.f;

    for (auto side: bothSides)
    {
        auto isLeft = side == Side::Left;
        auto middle = indexOfNote(white, isLeft ? keys.left : keys.right);

        // The thumbs are towards each other; short fingers nearer to him.
        auto pointFor = [&](Finger finger)
        {
            auto step = static_cast<int>(Finger::Middle) - static_cast<int>(finger);
            auto index = std::clamp(middle + (isLeft ? step : -step),
                                    0,
                                    static_cast<int>(white.size()) - 1);
            auto nearer = finger == Finger::Thumb    ? 0.035f
                          : finger == Finger::Little ? 0.014f
                                                     : 0.f;
            return pointOn(place,
                           white[index]->fingertip + Vec3 {0.f, keys.hover, -nearer});
        };

        jordan.hand(side) = keyboardHand(figure.hand(side).skeleton);
        auto inwards = isLeft ? -0.12f : 0.12f;
        auto held = place.rotation * turnX(-keys.tilt);
        worst = std::max(
            worst,
            touchWith(figure,
                      jordan,
                      side,
                      Finger::Middle,
                      pointFor(Finger::Middle),
                      held * Vec3 {0.f, -1.f, 0.f},
                      {.fingers = held * Vec3 {inwards, 0.f, 1.f}}));

        for (auto finger: {Finger::Thumb, Finger::Index, Finger::Ring, Finger::Little})
            bendFingerTo(figure, jordan, side, finger, pointFor(finger), up);
    }

    return worst;
}
} // namespace Avenger
