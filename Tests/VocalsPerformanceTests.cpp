#include "Film/Characters/Cast.h"
#include "Film/Performance/Vocals.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using namespace Avenger::Performance;

namespace
{
constexpr auto frame = 0.02;
constexpr auto toDegrees = 57.29578f;

const FigureParts& singer()
{
    static auto builder = StageBuilder {};
    static const auto parts = addFigure(builder, castFigure(CastMember::Vocalist));
    return parts;
}

const SongMap& song()
{
    static const auto map =
        SongMap {MakeASound::FilePath {std::string {AVENGER3D_ASSETS_DIR} + "/Audio/track.wav"}};
    return map;
}

FigurePose standing()
{
    return standAt(singer(), {.position = {0.4f, 0.f, -0.3f}, .facing = 25.f, .lean = 4.f});
}

Singing usual()
{
    auto how = Singing {};
    how.song = &song();
    return how;
}

float angleBetween(const Quat& a, const Quat& b)
{
    auto dot = std::abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return 2.f * std::acos(std::min(dot, 1.f)) * toDegrees;
}

float largestTurn(const FigurePose& a, const FigurePose& b)
{
    auto most = 0.f;

    for (std::size_t i = 0; i < a.body.turns.size(); ++i)
        most = std::max(most, angleBetween(a.body.turns[i], b.body.turns[i]));

    return most;
}

auto phraseTable = test("VocalsPerformance/phrasesAreInOrderAndApart") = []
{
    auto phrases = sungPhrases();
    check(phrases.size() > 30);
    auto last = 36.0;

    for (const auto& phrase: phrases)
    {
        check(phrase.getStart() > last + 0.1);
        check(phrase.getEnd() > phrase.getStart());
        check(phrase.mouth.find_first_not_of(".-siGeaAXoOu?") == std::string_view::npos);
        check(isSinging(phrase.getStart() + 0.01));
        last = phrase.getEnd();
    }

    check(last < 171.0);
    check(!isSinging(20.0) && !isSinging(56.0) && !isSinging(89.0) && !isSinging(146.0));
};

auto silentMouth = test("VocalsPerformance/mouthIsStillAndShutWhenSilent") = []
{
    auto how = usual();
    how.blinkEvery = 0.f;

    // The instrumental, the gaps between the verses, and after the end.
    for (auto from: {2.0, 17.0, 27.0, 54.5, 86.0, 145.0, 172.0})
        for (auto t = from; t < from + 1.0; t += 0.05)
        {
            check(sungMouth(t, song()).jawOpen == 0.f);
            auto face = sing(singer(), standing(), t, how).face;
            check(face.jawOpen == 0.f && face.lowerLipDrop == 0.f);
        }
};

auto openMouth = test("VocalsPerformance/mouthFollowsTheOriginal") = []
{
    // Read off the original: a wide shout, shut lips, and so on.
    for (auto open: {62.88, 66.48, 74.16, 91.92, 104.28, 137.0, 149.88, 159.6, 165.0})
        check(sungMouth(open, song()).jawOpen > 0.45f);

    for (auto shut: {61.44, 77.4, 92.28, 92.76, 97.68, 104.76, 107.4, 151.32, 154.32})
        check(sungMouth(shut, song()).jawOpen < 0.03f);
};

auto longScream = test("VocalsPerformance/longScreamStrainsAndTrembles") = []
{
    auto low = 1.f;
    auto high = 0.f;

    for (auto t = 139.0; t < 143.5; t += frame)
    {
        auto face = sing(singer(), standing(), t, usual()).face;
        check(face.strain > 0.7f);
        check(face.brows[0] < -0.4f && face.brows[1] < -0.4f);
        low = std::min(low, face.jawOpen);
        high = std::max(high, face.jawOpen);
    }

    // Wide open all along, but never still.
    check(low > 0.7f);
    check(high - low > 0.05f);

    for (auto quiet: {20.0, 56.0, 130.0, 146.0})
        check(sing(singer(), standing(), quiet, usual()).face.strain < 0.01f);
};

auto waiting = test("VocalsPerformance/waitingKeepsTheMouthShut") = []
{
    auto how = usual();
    how.isWaiting = true;

    for (auto t = 165.0; t < 167.4; t += 0.1)
        check(sing(singer(), standing(), t, how).face.jawOpen == 0.f);
};

auto pure = test("VocalsPerformance/sameTimeSamePose") = []
{
    for (auto t: {5.0, 36.7, 92.5, 105.3, 137.0, 170.0})
    {
        auto first = sing(singer(), standing(), t, usual());
        sing(singer(), standing(), t + 13.0, usual());
        auto second = sing(singer(), standing(), t, usual());

        for (std::size_t i = 0; i < first.body.turns.size(); ++i)
        {
            const auto& a = first.body.turns[i];
            const auto& b = second.body.turns[i];
            check(a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w);
        }

        check(first.face.jawOpen == second.face.jawOpen);
        check(first.face.gaze.x == second.face.gaze.x);
    }
};

auto smooth = test("VocalsPerformance/movesSmoothly") = []
{
    auto how = usual();
    how.movement = 1.5f;
    how.manner.look = Vec3 {0.8f, 1.5f, 1.f};
    how.moments = {{.from = 136.5,
                    .to = 143.8,
                    .ease = 0.4,
                    .manner = {.chinUp = 10.f, .gesture = SingerGesture::ArmsWide}}};
    auto mostTurn = 0.f;
    auto mostJaw = 0.f;

    for (auto from: {15.0, 36.0, 73.0, 91.0, 104.0, 112.0, 136.0, 143.0, 158.0, 170.0})
    {
        auto before = sing(singer(), standing(), from, how);

        for (int i = 1; i <= 150; ++i)
        {
            auto t = from + frame * i;
            auto now = sing(singer(), standing(), t, how);
            auto turn = largestTurn(before, now);
            auto gestures = (t > 136.4 && t < 137.0) || (t > 143.3 && t < 143.9);

            if (!gestures)
                mostTurn = std::max(mostTurn, turn);

            check(turn < 14.f);
            mostJaw = std::max(mostJaw, std::abs(now.face.jawOpen - before.face.jawOpen));
            before = now;
        }
    }

    std::printf("most in 1/50 s: joint %.2f degrees, jaw %.3f\n", mostTurn, mostJaw);
    check(mostTurn < 2.f);
    check(mostJaw < 0.26f);
};

auto mouthStays = test("VocalsPerformance/mouthStaysAtTheMicrophone") = []
{
    auto how = usual();
    how.movement = 1.5f;
    how.mouthFreedom = 0.01f;
    how.manner.chinUp = 12.f;
    how.manner.look = Vec3 {0.6f, 1.6f, 1.2f};
    how.mouth = pointsOf(singer(), standing()).mouth.translation + Vec3 {0.02f, 0.f, 0.03f};
    auto soles = pointsOf(singer(), standing()).soles[0].translation;
    auto mostSole = 0.f;

    for (auto t = 72.0; t < 86.0; t += 0.11)
    {
        auto points = pointsOf(singer(), sing(singer(), standing(), t, how));
        check(length(points.mouth.translation - *how.mouth) < 0.0105f);
        mostSole = std::max(mostSole, length(points.soles[0].translation - soles));
    }

    std::printf("soles move %.1f mm\n", 1000.f * mostSole);
    check(mostSole < 0.02f);
};

auto eyes = test("VocalsPerformance/eyesShutAndBlinkWhenTold") = []
{
    auto how = usual();
    how.blinkEvery = 0.f;
    how.blinks = {132.9};
    check(sing(singer(), standing(), 132.5, how).face.lids[0] < 0.3f);
    check(sing(singer(), standing(), 132.99, how).face.lids[0] > 0.9f);

    how.moments = {{.from = 134.0, .to = 136.0, .manner = {.eyesShut = 1.f}}};
    check(sing(singer(), standing(), 135.0, how).face.lids[1] > 0.99f);

    how.manner.stare = 1.f;
    check(sing(singer(), standing(), 129.0, how).face.lids[1] < -0.05f);
};

auto gestures = test("VocalsPerformance/gesturesMoveTheHandsAsked") = []
{
    auto wristOf = [](const FigurePose& pose, Joint joint)
    { return placementsOf(singer().body.skeleton, pose.body)[indexOf(joint)].translation; };

    auto how = usual();
    auto loose = sing(singer(), standing(), 170.2, how);
    how.manner.gesture = SingerGesture::Fists;
    auto fists = sing(singer(), standing(), 170.2, how);
    check(wristOf(fists, Joint::LeftHand).y > wristOf(loose, Joint::LeftHand).y + 0.25f);
    check(wristOf(fists, Joint::RightHand).y > wristOf(loose, Joint::RightHand).y + 0.25f);

    how.manner.gesture = SingerGesture::RaisedPalm;
    how.manner.gestureSide = Side::Left;
    auto palm = sing(singer(), standing(), 170.2, how);
    check(wristOf(palm, Joint::LeftHand).y > wristOf(fists, Joint::LeftHand).y);
    check(std::abs(wristOf(palm, Joint::RightHand).y - wristOf(loose, Joint::RightHand).y) < 0.01f);
};
} // namespace
