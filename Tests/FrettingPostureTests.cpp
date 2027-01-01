#include "Film/Takes/Guitarist/FretboardCloseNeckSideTrace.h"
#include "Film/Takes/Guitarist/SeatedBodyFrontPhrase.h"
#include "Film/Takes/Guitarist/SeatedFrontHighRiff.h"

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
constexpr auto four = std::array {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

// A player who follows a trace, as a take has him.
struct Traced
{
    FigurePose at(double time) const
    {
        auto stage = StagePose {findStage(stageId)->getModel()};
        return playGuitar(player,
                          guitar,
                          seat.guitar,
                          seat.base,
                          time,
                          {.part = {.style = GuitarStyle::SingleNotes}, .trace = &trace},
                          stage);
    }

    // From the middle of the neck at the saddles.
    Vec3 onNeck(const Vec3& point) const
    {
        return seat.guitar.rotation.conjugate() * (point - seat.guitar.translation)
               - guitar.fretboard.origin;
    }

    const char* name;
    std::string_view stageId;
    const FigureParts& player;
    const Props::GuitarParts& guitar;
    const SeatedGuitarist& seat;
    const GuitarTrace& trace;
    double from, to;
};

std::array<Traced, 3> tracedPlayers()
{
    static const auto onSofa = sitOnSofaWithGuitar({.yaw = 112.f,
                                                    .rise = 14.1f,
                                                    .faceUp = 27.8f,
                                                    .lean = 20.f});
    return {Traced {"seated",
                    liveRoomStageId,
                    liveRoomStage().performers.guitarist,
                    liveRoomStage().held.guitar,
                    SeatedFrontHigh::seated(),
                    SeatedFrontHigh::riff(),
                    5.85,
                    11.45},
            Traced {"neck side",
                    controlRoomStageId,
                    controlRoomStage().performers.guitarist,
                    controlRoomStage().redBrownGuitar,
                    onSofa,
                    neckSideTrace(),
                    123.6,
                    128.2},
            Traced {"body front",
                    controlRoomStageId,
                    controlRoomStage().performers.guitarist,
                    controlRoomStage().redBrownGuitar,
                    SeatedBodyFront::seated(),
                    SeatedBodyFront::trace(),
                    119.12,
                    123.6}};
}

auto postureStaysOnNeck = test("FrettingPosture/floatingFingersRestJustOverTheStrings") = []
{
    for (const auto& traced: tracedPlayers())
    {
        const auto& neck = traced.guitar.fretboard;
        auto highest = 0.f, lowest = 1.f, furthest = -1.f;

        for (auto time = traced.from; time < traced.to; time += 0.02)
        {
            auto pose = traced.at(time);

            for (std::size_t i = 0; i < 4; ++i)
            {
                if (tracedTouch(traced.trace, traced.guitar, time, i).press > 0.f)
                    continue;

                auto tip = fingertipOf(traced.player, pose, Side::Left, four[i]);
                auto local = traced.onNeck(tip.centre);
                auto height = local.z - tip.radius - neck.surfaceAt(local.y);
                highest = std::max(highest, height);
                lowest = std::min(lowest, height);
                furthest = std::max(furthest, std::abs(local.y) - neck.halfWidthAt(local.x));
            }
        }

        std::printf("posture %s: floating %.1f to %.1f mm over the board, %.1f mm past its edge\n",
                    traced.name,
                    1000.f * lowest,
                    1000.f * highest,
                    1000.f * furthest);
        check(lowest > 0.f);
        check(highest < 0.022f);
        check(furthest < 0.f);
    }
};

auto postureStaysTogether = test("FrettingPosture/neighboursAreBentAndSpreadAlike") = []
{
    for (const auto& traced: tracedPlayers())
    {
        auto knuckle = 0.f, middle = 0.f, spread = 0.f, closest = 1.f;

        for (auto time = traced.from; time < traced.to; time += 0.02)
        {
            auto pose = traced.at(time);

            for (std::size_t i = 0; i < 3; ++i)
            {
                auto tip = fingertipOf(traced.player, pose, Side::Left, four[i]);
                auto next = fingertipOf(traced.player, pose, Side::Left, four[i + 1]);
                closest = std::min(closest,
                                   eacp::Maths::length(tip.centre - next.centre) - tip.radius
                                       - next.radius);

                // Two that press go where the notes are.
                if (tracedTouch(traced.trace, traced.guitar, time, i).press > 0.f
                    && tracedTouch(traced.trace, traced.guitar, time, i + 1).press > 0.f)
                    continue;

                const auto& a = pose.hand(Side::Left).fingers[i];
                const auto& b = pose.hand(Side::Left).fingers[i + 1];
                knuckle = std::max(knuckle, std::abs(a.curl[0] - b.curl[0]));
                middle = std::max(middle, std::abs(a.curl[1] - b.curl[1]));
                spread = std::max(spread, std::abs(a.spread - b.spread));
            }
        }

        std::printf("posture %s: neighbours differ by %.0f at the knuckle, %.0f at the middle "
                    "joint, %.0f sideways, tips %.1f mm apart\n",
                    traced.name,
                    knuckle,
                    middle,
                    spread,
                    1000.f * closest);
        check(knuckle < 30.f);
        check(middle < 50.f);
        check(spread < 30.f);

        // Fingertips that lie side by side press each other flat.
        check(closest > -0.006f);
    }
};

auto postureIsSmooth = test("FrettingPosture/noJointJumps") = []
{
    for (const auto& traced: tracedPlayers())
    {
        constexpr auto step = 0.005;
        auto fastest = 0.f;
        auto when = 0.0;
        auto before = traced.at(traced.from).hand(Side::Left);

        for (auto time = traced.from + step; time < traced.to; time += step)
        {
            auto now = traced.at(time).hand(Side::Left);

            for (std::size_t i = 0; i < 4; ++i)
                for (std::size_t joint = 0; joint < 2; ++joint)
                    if (auto moved =
                            std::abs(now.fingers[i].curl[joint] - before.fingers[i].curl[joint]);
                        moved > fastest)
                    {
                        fastest = moved;
                        when = time;
                    }

            before = now;
        }

        std::printf("posture %s: a joint turns %.1f degrees in 5 ms at %.2f\n",
                    traced.name,
                    fastest,
                    when);
        check(fastest < 12.f);
    }
};

auto armComesFromBelow = test("FrettingPosture/theForearmComesToTheNeckFromBelow") = []
{
    const auto traced = tracedPlayers()[0];
    auto highest = -1.f;

    for (auto time = traced.from; time < traced.to; time += 0.05)
    {
        auto pose = traced.at(time);
        auto joints = placementsOf(traced.player.body.skeleton, pose.body);
        const auto& elbow = joints[Characters::indexOf(Joint::LeftForearm)].translation;
        auto wrist = heldIn(traced.player, pose, Side::Left).translation;
        highest = std::max({highest,
                            traced.onNeck(pose.place.translation + pose.place.rotation * elbow).y,
                            traced.onNeck(wrist).y});
    }

    // Under the neck's lower edge.
    std::printf("posture: elbow and wrist %.0f mm from the neck's middle\n", 1000.f * highest);
    check(highest < -traced.guitar.fretboard.halfWidthAtEnd);
};
} // namespace
