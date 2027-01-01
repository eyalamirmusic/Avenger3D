#include "Film/Takes/Guitarist/FretboardCloseNeckSideTrace.h"
#include "Film/Takes/Guitarist/SeatedGuitar.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using namespace Avenger::Performance;

namespace
{
constexpr auto traceFrom = 123.60;
constexpr auto traceTo = 128.20;
constexpr auto step = 0.01;

constexpr auto four = std::array {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

struct Played
{
    TRS guitar;
    FigurePose pose;
};

const FigureParts& player()
{
    return controlRoomStage().performers.guitarist;
}

const Props::GuitarParts& guitar()
{
    return controlRoomStage().redBrownGuitar;
}

// As the take has him.
const SeatedGuitarist& tracedSeat()
{
    static const auto seated = sitOnSofaWithGuitar({.yaw = 112.f,
                                                    .rise = 14.1f,
                                                    .faceUp = 27.8f,
                                                    .lean = 20.f});
    return seated;
}

Played playTrace(double time)
{
    auto stage = StagePose {findStage(controlRoomStageId)->getModel()};
    auto how = GuitarPlaying {.part = {.style = GuitarStyle::SingleNotes, .fill = 1.f},
                              .rock = 0.4f,
                              .trace = &neckSideTrace()};
    const auto& seat = tracedSeat();
    return {seat.guitar,
            playGuitar(player(), guitar(), seat.guitar, seat.base, time, how, stage)};
}

Vec3 onGuitar(const Played& played, const Vec3& point)
{
    return played.guitar.rotation.conjugate() * (point - played.guitar.translation);
}

Vec3 tipOf(const Played& played, Finger finger)
{
    return onGuitar(played, fingertipOf(player(), played.pose, Side::Left, finger).centre);
}

float sizeOf(const Vec3& v)
{
    return std::sqrt(eacp::Maths::dot(v, v));
}

// How deep a ball is in the neck, between its back and the fingerboard.
float depthInNeck(const Vec3& centre, float radius)
{
    const auto& neck = guitar().fretboard;
    auto local = centre - neck.origin;
    auto back = neck.backAt(local.x);
    auto middle = 0.5f * (neck.top + back);

    // The back is round, the fingerboard's edges are not.
    auto corner = local.z < middle ? 0.01f : 0.003f;
    auto y = std::abs(local.y) - neck.halfWidthAt(local.x) + corner;
    auto z = std::abs(local.z - middle) - 0.5f * (neck.top - back) + corner;
    auto outside = std::hypot(std::max(y, 0.f), std::max(z, 0.f))
                   + std::min(std::max(y, z), 0.f) - corner;
    return std::max(radius - outside, 0.f);
}

auto tracedIsPure = test("TracedGuitar/sameTimeSamePose") = []
{
    auto once = playTrace(125.62);
    playTrace(127.4);
    auto again = playTrace(125.62);

    // Not ==: gcc may round the two calls of tipOf() in one line differently.
    for (auto finger: four)
        check(sizeOf(tipOf(once, finger) - tipOf(again, finger)) < 1e-6f);
};

// Against the table's own numbers, by the fingerboard's measurements.
auto tracedFingersLand = test("TracedGuitar/pressedFingertipsAreOnTheirStringAndFret") = []
{
    const auto& neck = guitar().fretboard;
    auto worstAlong = 0.f;
    auto worstAcross = 0.f;
    auto worstOff = 0.f;
    auto pressed = 0;

    for (const auto& row: neckSideTrace().frets)
    {
        auto played = playTrace(row.time);

        for (std::size_t i = 0; i < 4; ++i)
        {
            const auto& finger = row.fingers[i];

            if (finger.touch != FingerTouch::Pressed)
                continue;

            ++pressed;
            auto tip = fingertipOf(player(), played.pose, Side::Left, four[i]);
            auto string = 6 - static_cast<int>(finger.string);
            auto local = onGuitar(played, tip.centre)
                         - neck.normalAt(string, finger.fret) * tip.radius - neck.origin;

            // Between the fret and the middle of its space.
            auto fret = neck.fretDistance(finger.fret);
            auto space = neck.fretDistance(finger.fret - 1.f) - fret;
            worstAlong = std::max(worstAlong, std::abs((local.x - fret) / space - 0.25f));
            worstAcross =
                std::max(worstAcross, std::abs(local.y - neck.stringYAt(string, local.x)));
            worstOff = std::max(worstOff, std::abs(local.z - neck.surfaceAt(local.y)));
        }
    }

    std::printf("TG land: %d pressed, along %.2f of a fret, across %.1f mm, off %.1f mm\n",
                pressed,
                worstAlong,
                1000.f * worstAcross,
                1000.f * worstOff);
    check(pressed > 60);
    check(worstAlong < 0.25f);
    check(worstAcross < 0.0025f);
    check(worstOff < 0.0035f);
};

auto tracedHandsAreHuman = test("TracedGuitar/nothingMovesFasterThanAHand") = []
{
    auto before = playTrace(traceFrom);
    auto fastestTip = 0.f, fastestWrist = 0.f, fastestPick = 0.f;
    auto tipTime = 0.0, wristTime = 0.0, pickTime = 0.0;
    auto wristOf = [](const Played& played, Side side)
    { return onGuitar(played, heldIn(player(), played.pose, side).translation); };
    auto keep = [](float& most, double& when, float value, double time)
    {
        if (value > most)
        {
            most = value;
            when = time;
        }
    };

    for (auto time = traceFrom + step; time < traceTo; time += step)
    {
        auto now = playTrace(time);
        auto perSecond = 1.f / static_cast<float>(step);

        for (auto finger: four)
            keep(fastestTip,
                 tipTime,
                 sizeOf(tipOf(now, finger) - tipOf(before, finger)) * perSecond,
                 time);

        keep(fastestWrist,
             wristTime,
             sizeOf(wristOf(now, Side::Left) - wristOf(before, Side::Left)) * perSecond,
             time);
        keep(fastestPick,
             pickTime,
             sizeOf(wristOf(now, Side::Right) - wristOf(before, Side::Right)) * perSecond,
             time);
        before = now;
    }

    std::printf("TG speed m/s: fingertip %.2f at %.2f, wrist %.2f at %.2f, picking wrist %.2f "
                "at %.2f\n",
                fastestTip,
                tipTime,
                fastestWrist,
                wristTime,
                fastestPick,
                pickTime);

    // A quick shift of a guitarist's hand is about 1 to 1.5 m/s.
    check(fastestTip < 2.2f);
    check(fastestWrist < 1.3f);
    check(fastestPick < 1.3f);
};

auto tracedJointsAreHuman = test("TracedGuitar/jointsStayWithinTheirLimits") = []
{
    auto lowestKnuckle = 90.f, highestKnuckle = 0.f, highestMiddle = 0.f, widest = 0.f;
    auto lowTime = 0.0, bentTime = 0.0;

    for (auto time = traceFrom; time < traceTo; time += step)
    {
        const auto pose = playTrace(time).pose.hand(Side::Left);

        for (const auto& finger: pose.fingers)
        {
            if (finger.curl[0] < lowestKnuckle)
            {
                lowestKnuckle = finger.curl[0];
                lowTime = time;
            }

            if (finger.curl[1] > highestMiddle)
            {
                highestMiddle = finger.curl[1];
                bentTime = time;
            }

            highestKnuckle = std::max(highestKnuckle, finger.curl[0]);
            widest = std::max(widest, std::abs(finger.spread));
        }
    }

    std::printf("TG joints: knuckle %.0f (%.2f) to %.0f, middle to %.0f (%.2f), spread %.0f\n",
                lowestKnuckle,
                lowTime,
                highestKnuckle,
                highestMiddle,
                bentTime,
                widest);
    check(lowestKnuckle > -15.f);
    check(highestKnuckle < 94.f);
    check(highestMiddle < 114.f);
};

auto tracedFingersStayOut = test("TracedGuitar/noFingerPassesThroughTheNeck") = []
{
    const auto& skeleton = player().left.skeleton;
    auto deepest = std::array<float, 5> {};
    auto when = std::array<double, 5> {};

    for (auto time = traceFrom; time < traceTo; time += 2.0 * step)
    {
        auto played = playTrace(time);
        auto wrist = heldIn(player(), played.pose, Side::Left);

        for (std::size_t f = 0; f < 5; ++f)
            for (int part = 0; part < 3; ++part)
                for (auto share: {0.1f, 0.4f, 0.7f, 0.95f})
                {
                    const auto& digit = skeleton.digits[f];
                    auto index = static_cast<std::size_t>(part);

                    // The thumb's root is in the palm's flesh.
                    if (f == 0 && part == 0 && share < 0.5f)
                        continue;

                    auto length = digit.lengths[index] - (part == 2 ? digit.radii[3] : 0.f);
                    auto radius = std::lerp(digit.radii[index], digit.radii[index + 1], share);
                    auto point = pointOnFinger(skeleton,
                                               played.pose.hand(Side::Left),
                                               static_cast<Finger>(f),
                                               part,
                                               {0.f, 0.f, share * length});
                    auto centre =
                        onGuitar(played, wrist.translation + wrist.rotation * point);

                    if (auto depth = depthInNeck(centre, radius); depth > deepest[f])
                    {
                        deepest[f] = depth;
                        when[f] = time;
                    }
                }
    }

    for (std::size_t f = 0; f < 5; ++f)
    {
        std::printf("TG neck: digit %d is %.1f mm in it at %.2f\n",
                    static_cast<int>(f),
                    1000.f * deepest[f],
                    when[f]);

        // Pads and flesh give way by a few millimetres.
        check(deepest[f] < 0.004f);
    }
};

auto tracedThumbShows = test("TracedGuitar/theThumbShowsOverTheNeck") = []
{
    const auto& neck = guitar().fretboard;
    auto lowest = 1.f;

    for (auto time = traceFrom; time < traceTo; time += 0.04)
    {
        auto tip = tipOf(playTrace(time), Finger::Thumb) - neck.origin;
        lowest = std::min(lowest, tip.y - neck.halfWidthAt(tip.x));
        check(tip.z < neck.top - neck.thickness);
    }

    std::printf("TG thumb: its tip's middle is %.1f mm over the edge\n", 1000.f * lowest);
    check(lowest > 0.f);
};

auto tracedPickFollows = test("TracedGuitar/thePickFollowsTheWaves") = []
{
    auto worst = 0.f;

    for (const auto& row: neckSideTrace().picks)
    {
        auto tip = tracedPickTip(neckSideTrace(), guitar(), row.time);
        auto string = static_cast<std::size_t>(6 - static_cast<int>(row.string));
        worst = std::max(worst, std::abs(tip.y - guitar().pickPoints[string].y));

        // The hand gets there.
        auto played = playTrace(row.time);
        auto wrist = onGuitar(played, heldIn(player(), played.pose, Side::Right).translation);
        check(sizeOf(wrist - tip) < 0.14f);
    }

    check(worst < 0.001f);
};
} // namespace
