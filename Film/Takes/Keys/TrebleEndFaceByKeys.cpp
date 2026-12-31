#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"
#include "Film/Takes/Keys/ReachingHands.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

// Shots 092 and 093: from the treble end along the keys, close. The keyboard
// stands as in keys/treble-end-canted.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Desk,
                                    .keyTopHeight = standingKeyHeight,
                                    .moved = {-0.323f, 0.f, -0.137f},
                                    .turned = 32.3f,
                                    .eye = {0.847f, 0.42f, 0.159f},
                                    .target = {0.083f, -0.055f, 0.13f},
                                    .roll = -9.4f,
                                    .fieldOfView = 18.8f};

CameraPose camera(double)
{
    return shot.camera();
}

// A hand at a film time. It glides from each of these to the next.
struct HandKey
{
    double time = 0.0;

    // Where the middle fingertip is, on the instrument.
    Vec3 tip;

    // Degrees: the wrist up over the fingertips, and the fingers to the treble.
    float pitch = 0.f;
    float yaw = 0.f;

    // 0 has the fingers flat, 1 arched with the thumb hanging down.
    float arch = 0.f;

    // Degrees, the little finger away from the others.
    float little = 0.f;

    // Metres it rises over the keys halfway here.
    float hop = 0.f;
};

using HandTrack = std::vector<HandKey>;

HandKey handAt(const HandTrack& track, double time)
{
    auto next = std::ranges::find_if(track, [&](const HandKey& key) { return key.time > time; });

    if (next == track.begin())
        return track.front();

    if (next == track.end())
        return track.back();

    const auto& from = *std::prev(next);
    auto part = static_cast<float>((time - from.time) / (next->time - from.time));
    auto share = part * part * (3.f - 2.f * part);
    auto mixed = [&](float a, float b) { return a + (b - a) * share; };
    auto risen = Vec3 {0.f, 4.f * share * (1.f - share) * next->hop, 0.f};

    return {.time = time,
            .tip = from.tip + (next->tip - from.tip) * share + risen,
            .pitch = mixed(from.pitch, next->pitch),
            .yaw = mixed(from.yaw, next->yaw),
            .arch = mixed(from.arch, next->arch),
            .little = mixed(from.little, next->little)};
}

// Both read off the footage. The far hand lies low, arched until it flattens
// at 118.2.
const HandTrack& farHand()
{
    static const auto track = HandTrack {
        {117.16, {0.106f, 0.013f, 0.025f}, -11.f, -14.f, 0.8f, 0.f},
        {117.3, {0.106f, 0.013f, 0.025f}, -10.f, -14.f, 1.f, 0.f},
        {117.44, {0.106f, 0.013f, 0.025f}, -11.f, -14.f, 0.75f, 0.f},
        {117.76, {0.106f, 0.013f, 0.025f}, -11.f, -14.f, 0.8f, 0.f},
        {117.9, {0.106f, 0.013f, 0.025f}, -10.f, -14.f, 0.95f, 0.f},
        {118.08, {0.107f, 0.013f, 0.028f}, -9.f, -12.f, 0.65f, 0.f},
        {118.26, {0.111f, 0.013f, 0.043f}, -5.f, -5.f, 0.1f, 0.f},
        {118.44, {0.111f, 0.013f, 0.043f}, -5.f, -5.f, 0.1f, 0.f},
        {118.6, {0.111f, 0.013f, 0.04f}, -4.f, -5.f, 0.2f, 0.f},
        {118.94, {0.111f, 0.013f, 0.043f}, -5.f, -5.f, 0.15f, 0.f},
        {119.16, {0.111f, 0.055f, 0.075f}, -8.f, -5.f, 0.3f, 0.f}};
    return track;
}

// The near one lies flat, moves to the panel at 118.1 and spreads.
const HandTrack& nearHand()
{
    static const auto track = HandTrack {
        {117.36, {0.291f, 0.013f, 0.072f}, 2.f, -24.f, 0.05f, 0.f},
        {117.46, {0.291f, 0.017f, 0.072f}, 1.f, -24.f, 0.05f, 0.f},
        {117.58, {0.291f, 0.013f, 0.072f}, 2.f, -24.f, 0.05f, 0.f},
        {117.98, {0.291f, 0.013f, 0.072f}, 2.f, -24.f, 0.05f, 0.f},
        {118.3, {0.281f, 0.013f, 0.02f}, -3.f, -17.f, 0.15f, 6.f, 0.037f},
        {118.4, {0.281f, 0.013f, 0.02f}, -3.f, -17.f, 0.15f, 6.f},
        {118.58, {0.279f, 0.013f, 0.02f}, -1.f, -17.f, 0.2f, 16.f},
        {118.76, {0.279f, 0.013f, 0.02f}, -1.f, -17.f, 0.2f, 16.f},
        {118.84, {0.279f, 0.02f, 0.022f}, -2.f, -17.f, 0.15f, 16.f},
        {118.92, {0.279f, 0.013f, 0.02f}, -1.f, -17.f, 0.2f, 16.f},
        {119.16, {0.281f, 0.075f, 0.055f}, -8.f, -17.f, 0.15f, 14.f}};
    return track;
}

Characters::HandPose lyingHand(const HandKey& key)
{
    using Characters::Finger;

    auto flat = Characters::flatHand();
    flat.thumb.opposition = 18.f;
    flat.thumb.spread = 20.f;

    for (auto& finger: flat.fingers)
        finger.curl = {8.f, 11.f, 7.f};

    auto arched = flat;
    arched.thumb = {.opposition = 48.f, .spread = 34.f, .curl = {4.f, 10.f, 14.f}};

    for (auto& finger: arched.fingers)
        finger.curl = {26.f, 30.f, 16.f};

    auto pose = Characters::blended(flat, arched, key.arch);
    pose.finger(Finger::Little).spread -= key.little;
    pose.finger(Finger::Ring).spread -= 0.25f * key.little;
    return pose;
}

void layHand(Characters::FigurePose& player, Characters::Side side, const HandKey& key)
{
    constexpr auto toRadians = 0.0174533f;
    const auto& figure = controlRoomStage().performers.keys;
    auto onInstrument = [](const Vec3& direction)
    { return shot.inStage(direction) - shot.inStage({}); };

    auto forwards = Vec3 {std::sin(key.yaw * toRadians), 0.f, -std::cos(key.yaw * toRadians)};
    auto down = Vec3 {0.f, -1.f, 0.f};
    auto up = std::sin(key.pitch * toRadians);
    auto level = std::cos(key.pitch * toRadians);

    // The far forearm hangs under its hand, clear of the face.
    auto toElbow = side == Characters::Side::Left ? Vec3 {-0.13f, -0.5f, 0.12f}
                                                  : Vec3 {0.25f, -0.3f, 0.25f};
    auto shoulder =
        Characters::pointsOf(figure, player).shoulderTops[static_cast<std::size_t>(side)];

    player.hand(side) = lyingHand(key);
    Characters::touchWith(
        figure,
        player,
        side,
        Characters::Finger::Middle,
        shot.inStage(key.tip),
        onInstrument(down * level - forwards * up),
        {.fingers = onInstrument(forwards * level + down * up),
         .elbowRaise = 6.f,
         .elbowHint = shoulder + onInstrument(toElbow)});
}

// The head beside the left forearm, mouthing the words to the lens. The hands
// are laid on the keys by their tracks.
KeysPlaying playing()
{
    using Characters::Expression;

    auto how = KeysPlaying {.left = {.keys = {25.f, 29.f}, .part = KeysPart::Still},
                            .right = {.keys = {32.f, 37.f}, .part = KeysPart::Still},
                            .bodyMoments = {{.from = 115.0,
                                             .to = 121.0,
                                             .look = shot.camera().eye,
                                             .chest = 0.3f}},
                            .posture = KeysPosture::Kneeling,
                            .bend = 2.f,
                            .headbang = 0.1f,
                            .glances = 0.f,
                            .face = Expression::Smile,
                            .faceAmount = 0.4f};

    // Read off the footage.
    auto mouth = [&](double from, double to, Expression face)
    { how.bodyMoments.push_back({.from = from, .to = to, .face = face, .ease = 0.08}); };

    mouth(117.12, 117.34, Expression::MidVowel);
    mouth(117.55, 117.75, Expression::ClosedVowel);
    mouth(117.92, 118.12, Expression::MidVowel);
    mouth(118.12, 118.34, Expression::RoundVowel);
    mouth(118.34, 121.0, Expression::Laugh);
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    pose.place(stage.officeChair.root, stage.places.chairByPiano);

    static const auto how = playing();
    auto keyboard = reachingKeyboard(shot, 0.025f);
    const auto& figure = stage.performers.keys;
    auto base = atKeyboard(pose,
                           stage,
                           {.distance = 0.75f, .turn = -35.f, .lean = 55.f, .bringSeat = false});
    leanTorso(base.body, 0.f, 0.f, -15.f);

    auto play = [&](double time)
    { return playKeys(figure, stage.keyboard, keyboard, base, time, how, pose); };

    // Seated on nothing, which the picture does not show: wherever his eyes come
    // to be where they are in the footage, at the height of the keys.
    auto eyesInFootage = shot.inStage({0.08f, 0.085f, 0.283f});

    for (auto pass = 0; pass < 3; ++pass)
    {
        auto eyes = pointsOf(figure, play(117.6)).eyes;
        base.place.translation =
            base.place.translation + eyesInFootage - (eyes[0] + eyes[1]) * 0.5f;
    }

    auto player = play(filmTime);
    layHand(player, Characters::Side::Left, handAt(farHand(), filmTime));
    layHand(player, Characters::Side::Right, handAt(nearHand(), filmTime));
    applyFigurePose(pose, figure, player);
}

Look look()
{
    // His skin pale and slightly cool, with shade under the hands.
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.7f;
    look.grade.saturation = 0.55f;
    look.grade.tint = {0.97f, 1.f, 1.03f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/treble-end-face-by-keys", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
