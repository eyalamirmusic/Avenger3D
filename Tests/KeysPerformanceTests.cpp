#include "Film/Characters/Cast.h"
#include "Film/Performance/Keyframes.h"
#include "Film/Performance/Keys.h"
#include "Film/Takes/Keys/HandsTopDownTrace.h"
#include "Film/Takes/Keys/SideRightFaceToCameraTrace.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <string>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using namespace Avenger::Performance;

namespace
{
constexpr auto sides = std::array {Side::Left, Side::Right};
constexpr auto digits = std::array {
    Finger::Thumb, Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};
constexpr auto benchHeight = 0.48f;
constexpr auto frame = 1.0 / 50.0;

const SongMap& song()
{
    static const auto map =
        SongMap {MakeASound::FilePath {std::string {AVENGER3D_ASSETS_DIR} + "/Audio/track.wav"}};
    return map;
}

// Everything away from the stage's middle and turned, as on the film's stages.
struct Band
{
    Band()
        : keyboard(Props::addRedKeyboard(builder, {.keyTopHeight = 0.85f}, keyboardPlace()))
        , player(addFigure(builder, castFigure(CastMember::Keys)))
    {
    }

    static TRS keyboardPlace() { return at({1.3f, 0.f, -0.8f}, turnY(35.f)); }

    FigurePose base() const
    {
        auto seat = combined(keyboardPlace(), at({0.f, benchHeight, -0.54f}));
        return seatAt(player, {.seat = seat.translation, .facing = 35.f});
    }

    FigurePose played(double time, const KeysPlaying& how, StagePose& stage) const
    {
        return playKeys(player, keyboard, keyboardPlace(), base(), time, how, stage);
    }

    FigurePose played(double time, const KeysPlaying& how) const
    {
        auto stage = StagePose {builder.getModel()};
        return played(time, how, stage);
    }

    mutable StageBuilder builder;
    Props::RedKeyboardParts keyboard;
    FigureParts player;
};

const Band& band()
{
    static const auto made = Band {};
    return made;
}

KeysPlaying part(KeysPart left, KeysPart right)
{
    auto how = KeysPlaying {};
    how.left = {.keys = {13.f, 20.f}, .part = left};
    how.right = {.keys = {24.f, 33.f}, .part = right};
    how.song = &song();
    return how;
}

std::map<std::string, KeysPlaying> allParts()
{
    auto standing = part(KeysPart::Chords, KeysPart::Chords);
    standing.density = 1.5f;
    standing.force = 1.3f;
    standing.headbang = 1.f;

    auto crossing = part(KeysPart::Chords, KeysPart::Chords);
    crossing.left.keys = {17.f, 21.f};
    crossing.left.leapTo = KeyRange {30.f, 34.f};
    crossing.right.keys = {24.f, 28.f};

    return {{"auto", part(KeysPart::Auto, KeysPart::Auto)},
            {"runs", part(KeysPart::Runs, KeysPart::Runs)},
            {"broken", part(KeysPart::BrokenChords, KeysPart::BrokenChords)},
            {"hard chords", standing},
            {"crossing", crossing}};
}

float turnBetween(const Quat& a, const Quat& b)
{
    auto between = a.conjugate() * b;
    return 2.f * std::atan2(length(between.xyz()), std::abs(between.w)) * 57.2958f;
}

struct Largest
{
    float body = 0.f;
    float finger = 0.f;
    double when = 0.0;
    int joint = 0;

    // Hand (1 is the left one), finger from 1, joint from 0.
    double fingerWhen = 0.0;
    int which = 0;
};

void compare(const FigurePose& a, const FigurePose& b, double time, Largest& largest)
{
    for (std::size_t i = 0; i < a.body.turns.size(); ++i)
        if (auto turn = turnBetween(a.body.turns[i], b.body.turns[i]); turn > largest.body)
        {
            largest.body = turn;
            largest.when = time;
            largest.joint = static_cast<int>(i);
        }

    for (auto side: sides)
        for (std::size_t finger = 0; finger < 4; ++finger)
            for (std::size_t joint = 0; joint < 3; ++joint)
            {
                auto turn = std::abs(a.hand(side).fingers[finger].curl[joint]
                                     - b.hand(side).fingers[finger].curl[joint]);

                if (turn <= largest.finger)
                    continue;

                largest.finger = turn;
                largest.fingerWhen = time;
                largest.which = static_cast<int>(100 * (side == Side::Left ? 1 : 2)
                                                 + 10 * (finger + 2) + joint);
            }
}

bool isSame(const FigurePose& a, const FigurePose& b)
{
    auto largest = Largest {};
    compare(a, b, 0.0, largest);
    return largest.body < 1e-3f && largest.finger < 1e-3f
           && length(a.place.translation - b.place.translation) < 1e-6f;
}

// Where the ball of the fingertip rests, in the keyboard's space.
Vec3 contactOf(const FigurePose& pose, Side side, Finger finger)
{
    auto tip = fingertipOf(band().player, pose, side, finger);
    auto place = Band::keyboardPlace();
    auto point = tip.centre - Vec3 {0.f, tip.radius, 0.f};
    return place.rotation.conjugate() * (point - place.translation);
}

// What the film's shot from above follows.
KeysPlaying tracedPlaying()
{
    auto how = KeysPlaying {};
    how.leftTrace = HandsTopDownTrace::left();
    how.rightTrace = HandsTopDownTrace::right();
    how.song = &song();
    return how;
}

// The shot from the treble end, where keys are seen going down.
KeysPlaying tracedPressing()
{
    auto how = KeysPlaying {};
    how.leftTrace = SideRightFaceToCameraTrace::left();
    how.rightTrace = SideRightFaceToCameraTrace::right();
    how.song = &song();
    return how;
}

std::vector<int> keysDown(double time, const KeysPlaying& how)
{
    auto stage = StagePose {band().builder.getModel()};
    auto rest = stage.getPose().locals;
    band().played(time, how, stage);
    auto down = std::vector<int> {};

    for (const auto& key: band().keyboard.keys)
        if (turnBetween(rest[key.node.index].rotation,
                        stage.getPose().locals[key.node.index].rotation)
            > 0.05f)
            down.push_back(key.note);

    return down;
}
} // namespace

auto keysPure = test("KeysPerformance/isTheSameWhenAskedAgain") = []
{
    for (const auto& [name, how]: allParts())
        for (auto time: {3.0, 28.9, 62.31, 110.77})
        {
            auto first = band().played(time, how);
            band().played(time + 1.3, how);
            check(isSame(first, band().played(time, how)));
        }
};

auto keysOnTarget = test("KeysPerformance/fingersArePressingTheirKeysOnTheStrikes") = []
{
    for (const auto& [name, how]: allParts())
    {
        auto count = 0;
        auto off = 0;
        auto worst = Vec3 {};

        for (auto from: {24.0, 60.0, 80.0, 150.0})
            for (const auto& strike: strikesOf(band().keyboard, how, from, from + 5.0))
            {
                auto stage = StagePose {band().builder.getModel()};
                auto pose = band().played(strike.time, how, stage);
                const auto& key = *band().keyboard.findKey(strike.note);
                auto contact = contactOf(pose, strike.side, strike.finger);

                // Along the key: from its back, as far as the finger is there.
                auto back = key.fingertip.z + key.fingertipOnKey.z;
                auto along = back - contact.z;
                auto depth = key.travel * along / key.fingertipOnKey.z;
                auto miss = Vec3 {std::abs(contact.x - key.fingertip.x),
                                  std::abs(contact.y - (key.fingertip.y - depth)),
                                  0.f};
                worst.x = std::max(worst.x, miss.x);
                worst.y = std::max(worst.y, miss.y);
                auto isOff = miss.x > 0.004f || miss.y > 0.003f;
                off += isOff ? 1 : 0;

                if (isOff && off < 12)
                    std::printf("MEASURE   %.2f %s finger %d on %d: x %.1f y %.1f along %.0f\n",
                                strike.time,
                                strike.side == Side::Left ? "left" : "right",
                                static_cast<int>(strike.finger) + 1,
                                strike.note,
                                1000.f * (contact.x - key.fingertip.x),
                                1000.f * (contact.y - (key.fingertip.y - depth)),
                                1000.f * along);
                ++count;

                check(along > 0.03f && along < 0.148f);
                auto turned = stage.getPose().locals[key.node.index].rotation;
                check(std::abs(turnBetween(Quat {}, turned) - key.pressedDegrees) < 0.2f);
            }

        std::printf("MEASURE %s: %d notes in 20 s, %d off, worst %.1f mm across, %.1f mm high\n",
                    name.c_str(),
                    count,
                    off,
                    1000.f * worst.x,
                    1000.f * worst.y);
        check(count > 60);
        check(off * 50 <= count);
    }
};

auto keysSmooth = test("KeysPerformance/movesWithoutJumps") = []
{
    for (const auto& [name, how]: allParts())
    {
        auto largest = Largest {};

        for (auto from: {0.0, 26.0, 78.0, 158.0, 194.0})
        {
            auto before = band().played(from, how);

            for (auto time = from + frame; time < from + 6.0; time += frame)
            {
                auto now = band().played(time, how);
                compare(before, now, time, largest);
                before = now;
            }
        }

        std::printf("MEASURE %s: in a frame at most %.1f degrees at %.2f s (joint %d), "
                    "fingers %.1f at %.2f s (%d)\n",
                    name.c_str(),
                    largest.body,
                    largest.when,
                    largest.joint,
                    largest.finger,
                    largest.fingerWhen,
                    largest.which);
        // A hand that jumps over the other one turns faster than any other.
        check(largest.body < (name == "crossing" ? 32.f : 18.f));

        // One joint of a finger that strikes; its tip moves less than 2 cm.
        check(largest.finger < 55.f);
    }
};

auto keysTall = test("KeysPerformance/standingPlayerKeepsHisHeight") = []
{
    const auto& player = band().player;
    auto place = Band::keyboardPlace();
    place.translation.y += 0.1f;

    auto how = part(KeysPart::Auto, KeysPart::Auto);
    how.posture = KeysPosture::Standing;
    how.bend = 0.f;
    how.tapFoot.reset();

    // Leaning a little, his head bowed to the keys as far as it may.
    auto feet = combined(Band::keyboardPlace(), at({0.f, 0.f, -0.5f})).translation;
    auto base = standAt(player, {.position = feet, .facing = 35.f, .lean = 6.f});
    base.body[Joint::Head] = turnX(16.f);

    auto eyeHeight = [&](const FigurePose& pose)
    {
        auto points = pointsOf(player, pose);
        return 0.5f * (points.eyes[0].y + points.eyes[1].y);
    };

    auto stood = eyeHeight(base);
    auto lowest = 1.f;
    auto highest = -1.f;

    for (auto time: {3.0, 28.3, 46.7, 58.6, 80.8, 109.0, 138.3, 166.2})
    {
        auto stage = StagePose {band().builder.getModel()};
        auto pose = playKeys(player, band().keyboard, place, base, time, how, stage);
        auto moved = eyeHeight(pose) - stood;
        std::printf("MEASURE EYES %.1f s: %.1f mm\n", time, 1000.f * moved);
        lowest = std::min(lowest, moved);
        highest = std::max(highest, moved);

        // On the floor, if only with the balls of the feet.
        const auto& skeleton = player.body.skeleton;
        auto joints = placementsOf(skeleton, pose.body);
        auto ball = Vec3 {0.f, -skeleton.ankleHeight, 0.12f * skeleton.scale};

        for (auto foot: {Joint::LeftFoot, Joint::RightFoot})
        {
            const auto& ankle = joints[indexOf(foot)];
            auto height = (ankle.translation + ankle.rotation * ball).y;
            std::printf("MEASURE EYES foot: ball %.1f mm, ankle %.1f mm\n",
                        1000.f * height,
                        1000.f * (ankle.translation.y - skeleton.ankleHeight));
            check(std::abs(height) < 0.01f);
        }
    }

    check(lowest > -0.02f);
    check(highest < 0.02f);
};

auto keysSilent = test("KeysPerformance/playsNothingWithoutMusic") = []
{
    auto how = part(KeysPart::Auto, KeysPart::Auto);
    check(strikesOf(band().keyboard, how, -5.0, 0.0).empty());
    check(strikesOf(band().keyboard, how, song().getDuration(), 260.0).empty());

    auto silence = SongMap {};
    how.song = &silence;
    check(strikesOf(band().keyboard, how, 0.0, 200.0).empty());

    // Over the keys, not on them.
    auto pose = band().played(50.0, how);

    for (auto side: sides)
        for (auto finger: digits)
            check(contactOf(pose, side, finger).y > 0.85f + 0.02f);
};

auto keysMoments = test("KeysPerformance/momentsTakeTheHandAway") = []
{
    auto how = part(KeysPart::Chords, KeysPart::Chords);
    how.handMoments = {{.side = Side::Left, .from = 60.0, .to = 62.0, .action = HandAction::Fist},
                       {.side = Side::Right,
                        .from = 60.0,
                        .to = 62.0,
                        .action = HandAction::Control,
                        .control = "filter-dial"}};

    for (const auto& strike: strikesOf(band().keyboard, how, 58.0, 64.0))
    {
        check(strike.time <= 60.0 || strike.time >= 61.96);
        check(strike.time > 60.0 || strike.release < 60.05);
    }

    auto pose = band().played(61.0, how);
    auto points = pointsOf(band().player, pose);
    auto fist = heldIn(band().player, pose, Side::Left).translation;
    check(length(fist - points.mouth.translation) < 0.4f);

    const auto& dial = *band().keyboard.findControl("filter-dial");
    auto tip = contactOf(pose, Side::Right, Finger::Index);
    check(length(tip - dial.touch) < 0.012f);

    how.handMoments[1].control = "nothing of the kind";
    auto isRefused = false;

    try
    {
        band().played(61.0, how);
    }
    catch (const std::invalid_argument&)
    {
        isRefused = true;
    }

    check(isRefused);
};

auto keysTold = test("KeysPerformance/strikesWhenATakeSaysSo") = []
{
    auto how = part(KeysPart::Chords, KeysPart::Still);
    how.left.strikes = {84.27, 85.0};
    auto times = std::vector<double> {};

    for (const auto& strike: strikesOf(band().keyboard, how, 83.0, 87.0))
        if (times.empty() || times.back() != strike.time)
            times.push_back(strike.time);

    check(times == how.left.strikes);
};

auto keysTraced = test("KeysPerformance/tracedFingersAreOnTheirKeys") = []
{
    auto how = tracedPlaying();
    auto worst = Vec3 {};

    for (auto side: sides)
        for (const auto& hand: side == Side::Left ? how.leftTrace : how.rightTrace)
        {
            auto pose = band().played(hand.time, how);

            for (auto finger: digits)
            {
                const auto& traced = hand.fingers[static_cast<std::size_t>(finger)];
                const auto& key = *band().keyboard.findKey(traced.note);
                auto contact = contactOf(pose, side, finger);
                auto back = key.fingertip.z + key.fingertipOnKey.z;
                auto miss = Vec3 {
                    std::abs(contact.x - (key.fingertip.x - 0.001f * traced.aside)),
                    std::max(key.fingertip.y - contact.y, 0.f),
                    std::abs(back - contact.z - 0.001f * traced.fromPanel)};
                worst = {std::max(worst.x, miss.x),
                         std::max(worst.y, miss.y),
                         std::max(worst.z, miss.z)};

                if (miss.x > 0.002f || miss.y > 0.002f || miss.z > 0.004f)
                    std::printf("MEASURE   %.2f %s finger %d: x %.1f under %.1f z %.1f\n",
                                hand.time,
                                side == Side::Left ? "left" : "right",
                                static_cast<int>(finger) + 1,
                                1000.f * miss.x,
                                1000.f * miss.y,
                                1000.f * miss.z);
            }
        }

    std::printf("MEASURE traced: worst %.1f mm across, %.1f under, %.1f along\n",
                1000.f * worst.x,
                1000.f * worst.y,
                1000.f * worst.z);
    check(worst.x < 0.002f);
    check(worst.y < 0.002f);
    check(worst.z < 0.004f);
};

auto keysTracedSmooth = test("KeysPerformance/tracedHandsMoveWithoutJumps") = []
{
    constexpr auto step = 1.0 / 200.0;
    auto how = tracedPlaying();
    auto largest = Largest {};
    auto farthest = 0.f;
    auto before = band().played(84.4, how);

    for (auto time = 84.4 + step; time < 85.25; time += step)
    {
        auto now = band().played(time, how);
        compare(before, now, time, largest);

        for (auto side: sides)
            for (auto finger: digits)
                farthest = std::max(farthest,
                                    length(contactOf(now, side, finger)
                                           - contactOf(before, side, finger)));
        before = now;
    }

    std::printf("MEASURE traced: in 5 ms at most %.1f mm, body %.1f, finger %.1f degrees\n",
                1000.f * farthest,
                largest.body,
                largest.finger);

    // The quickest is the slide of the index finger onto the black key, in 40 ms.
    // Per second the fingers may turn as fast as in movesWithoutJumps.
    check(farthest < 0.004f);
    check(largest.body < 5.f);
    check(largest.finger < 55.f * static_cast<float>(step / frame));
};

auto keysTracedStill = test("KeysPerformance/tracedKeysMoveOnlyWhenPressed") = []
{
    auto how = tracedPlaying();
    check(strikesOf(band().keyboard, how, 80.0, 90.0).empty());

    for (auto time = 84.4; time < 85.5; time += 0.02)
        check(keysDown(time, how).empty());

    // The right little finger, on F sharp, presses it and lets it go.
    for (auto& hand: how.rightTrace)
        if (hand.time > 84.9 && hand.time < 85.1)
            hand.fingers[4].touch = KeyTouch::Pressed;

    check(keysDown(84.8, how).empty());
    check(keysDown(84.96, how) == std::vector {78});
    check(keysDown(85.0, how) == std::vector {78});
    check(keysDown(85.13, how).empty());

    auto pose = band().played(85.04, how);
    const auto& key = *band().keyboard.findKey(78);
    check(contactOf(pose, Side::Right, Finger::Little).y < key.fingertip.y - 0.002f);

    auto strikes = strikesOf(band().keyboard, how, 80.0, 90.0);
    check(strikes.size() == 1);
    check(strikes[0].note == 78 && strikes[0].finger == Finger::Little);
    check(strikes[0].time == 84.96 && strikes[0].release == 85.04);
};

auto keysTracedPresses = test("KeysPerformance/tracedPressesMoveTheirKeysOnTime") = []
{
    auto how = tracedPressing();
    using Notes = std::vector<int>;

    check(keysDown(34.42, how) == Notes {47, 48, 62});
    check(keysDown(34.50, how) == Notes {62});
    check(keysDown(34.75, how) == Notes {45});
    check(keysDown(35.01, how).empty());
    check(keysDown(35.20, how) == Notes {45});
    check(keysDown(35.32, how) == Notes {45, 62});
    check(keysDown(35.40, how).empty());
    check(keysDown(35.46, how) == Notes {41, 43});
    check(keysDown(35.80, how) == Notes {43, 60});
};

auto keysTracedPressReach = test("KeysPerformance/tracedPressesReachTheirKeysWithoutJumps") = []
{
    auto how = tracedPressing();
    auto across = 0.f;
    auto over = -1.f;

    for (auto side: sides)
        for (const auto& hand: side == Side::Left ? how.leftTrace : how.rightTrace)
        {
            auto pose = band().played(hand.time, how);

            for (auto finger: digits)
            {
                const auto& traced = hand.fingers[static_cast<std::size_t>(finger)];
                const auto& key = *band().keyboard.findKey(traced.note);
                auto contact = contactOf(pose, side, finger);
                auto miss = std::abs(contact.x - (key.fingertip.x - 0.001f * traced.aside));

                if (traced.touch != KeyTouch::Pressed)
                    continue;

                across = std::max(across, miss);
                over = std::max(over, contact.y - key.fingertip.y);            }
        }

    constexpr auto step = 1.0 / 200.0;
    auto largest = Largest {};
    auto farthest = 0.f;
    auto before = band().played(34.4, how);

    for (auto time = 34.4 + step; time < 36.04; time += step)
    {
        auto now = band().played(time, how);
        compare(before, now, time, largest);

        for (auto side: sides)
            for (auto finger: digits)
                farthest = std::max(farthest,
                                    length(contactOf(now, side, finger)
                                           - contactOf(before, side, finger)));
        before = now;
    }

    std::printf("MEASURE presses: %.1f mm across, %.1f over; in 5 ms at most %.1f mm, "
                "body %.1f, finger %.1f degrees at %.3f s\n",
                1000.f * across,
                1000.f * over,
                1000.f * farthest,
                largest.body,
                largest.finger,
                largest.fingerWhen);
    check(across < 0.004f);
    check(over < 0.f);

    // The left hand hops three white keys in a tenth of a second.
    // Long fingers bend quickly when they stop being straight: less than half of
    // what movesWithoutJumps allows one in a frame.
    check(farthest < 0.009f);
    check(largest.body < 5.f);
    check(largest.finger < 27.f);
};

auto keyframesSmooth =test("KeysPerformance/keyframesAreMetAndNotOvershot") = []
{
    struct Frame
    {
        double time;
        float value;
    };

    auto frames = std::vector<Frame> {{1.0, 0.f}, {1.1, 5.f}, {1.5, 6.f}, {1.6, 6.f}, {2.0, 2.f}};
    auto valueAt = [&](double time)
    { return valueBetween(frames, time, [](const Frame& frame) { return frame.value; }); };

    for (const auto& frame: frames)
        check(std::abs(valueAt(frame.time) - frame.value) < 1e-5f);

    check(valueAt(0.0) == 0.f && valueAt(3.0) == 2.f);

    for (auto time = 1.0; time < 1.5; time += 0.01)
        check(valueAt(time + 0.01) >= valueAt(time) - 1e-5f && valueAt(time) < 6.0001f);

    check(std::abs(valueAt(1.55) - 6.f) < 1e-5f);
};
