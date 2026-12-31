#include "Film/Characters/Cast.h"
#include "Film/Performance/Drums.h"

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
constexpr auto sides = std::array {Side::Left, Side::Right};
constexpr auto frame = 0.02;

const SongMap& track()
{
    static const auto song =
        SongMap {MakeASound::FilePath {AVENGER3D_ASSETS_DIR "/Audio/track.wav"}};
    return song;
}

DrumsPlaying withTrack()
{
    auto how = DrumsPlaying {};
    how.song = &track();
    return how;
}

// Away from the stage's middle and turned, as in the live room.
const TRS kitPlace = at({1.5f, 0.02f, -0.7f}, turnY(-90.f));

struct DrummerOnStage
{
    DrummerOnStage()
        : kit(Props::addDrumKit(builder, {.placement = kitPlace}))
        , drummer(addFigure(builder, castFigure(CastMember::Drummer)))
        , sticks(Props::addDrumSticks(builder))
        , seated(seatAtDrums(drummer, kit, kitPlace))
    {
    }

    StagePose rest() const { return StagePose {builder.getModel()}; }

    FigurePose play(double t, const DrumsPlaying& how, StagePose& stage) const
    {
        return playDrums(drummer, kit, kitPlace, seated, t, how, stage);
    }

    FigurePose play(double t, const DrumsPlaying& how) const
    {
        auto stage = rest();
        return play(t, how, stage);
    }

    Vec3 tipOf(const FigurePose& played, Side side) const
    {
        auto stick = drumStickIn(drummer, played, side);
        return stick.translation + stick.rotation * Vec3 {0.f, 0.f, sticks.right.reach};
    }

    mutable StageBuilder builder;
    Props::DrumKitParts kit;
    FigureParts drummer;
    Props::DrumStickPair sticks;
    FigurePose seated;
};

const DrummerOnStage& scene()
{
    static const auto made = DrummerOnStage {};
    return made;
}

float angleBetween(const Quat& a, const Quat& b)
{
    auto same = std::abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return 2.f * std::acos(std::min(same, 1.f)) * 180.f / 3.14159265f;
}

double nearestIn(const std::vector<SongOnset>& onsets, double t)
{
    auto nearest = 1e9;

    for (const auto& onset: onsets)
        nearest = std::min(nearest, std::abs(onset.time - t));

    return nearest;
}

auto tTips = test("DrumsPerformance/sticksLandOnTheirTargets") = []
{
    auto how = withTrack();
    auto score = drumScore(how);
    auto stage = scene().rest();
    check(score.right.size() > 300);
    check(score.left.size() > 150);

    for (auto side: sides)
    {
        auto worst = std::array<float, 11> {};

        for (const auto& stroke: score.hand(side))
        {
            auto target = strokePoint(
                scene().kit, kitPlace, scene().seated, side, stroke, how, stage);
            auto off = length(scene().tipOf(scene().play(stroke.time, how), side) - target);
            auto& most = worst[static_cast<std::size_t>(stroke.voice)];
            most = std::max(most, off);
        }

        for (std::size_t i = 0; i < worst.size(); ++i)
        {
            std::printf("%s hand, voice %zu: %.1f mm\n",
                        side == Side::Left ? "left" : "right",
                        i,
                        1000.f * worst[i]);
            check(worst[i] < 0.006f);
        }
    }
};

auto tKicks = test("DrumsPerformance/beatersLandOnEveryKick") = []
{
    auto how = withTrack();
    auto score = drumScore(how);
    const auto& kicks = track().onsets(SongBand::Kick);
    check(score.rightKicks.size() + score.leftKicks.size() == kicks.size());
    check(!score.leftKicks.empty());
    check(std::abs(score.rightKicks.front().time - 11.811) < 0.005);

    auto swing = [&](const Props::KickPedalParts& pedal, double t)
    {
        auto stage = scene().rest();
        scene().play(t, how, stage);
        return angleBetween(stage.rest(pedal.axle).rotation,
                            stage.getPose().locals[pedal.axle.index].rotation);
    };

    for (const auto& kick: score.rightKicks)
        check(swing(scene().kit.rightPedal, kick.time) > 51.9f);

    for (const auto& kick: score.leftKicks)
        check(swing(scene().kit.leftPedal, kick.time) > 51.9f);

    check(swing(scene().kit.rightPedal, 11.6) < 0.1f);
    check(swing(scene().kit.rightPedal, 12.1) < 0.1f);
};

auto tFeet = test("DrumsPerformance/feetStayOnTheBoards") = []
{
    auto how = withTrack();

    for (auto t = 11.7; t < 13.7; t += frame)
    {
        auto stage = scene().rest();
        auto played = scene().play(t, how, stage);
        auto evaluated =
            EACPModels::evaluatePose(scene().builder.getModel(), stage.getPose());
        auto soles = pointsOf(scene().drummer, played).soles;
        auto board = evaluated.worldMatrixOf(scene().kit.rightFoot.node.index).decompose();
        check(length(soles[1].translation - board.translation) < 0.004f);
        auto hat =
            evaluated.worldMatrixOf(scene().kit.leftFootOnHiHat.node.index).decompose();
        check(length(soles[0].translation - hat.translation) < 0.004f);
    }
};

auto tOnsets = test("DrumsPerformance/snareStrokesAreOnTheOnsets") = []
{
    // Outside the film's rolls, which fill the grid up.
    auto how = withTrack();
    how.passages = {{0.0, 200.0}};
    auto score = drumScore(how);

    for (const auto& stroke: score.left)
        check(nearestIn(track().onsets(SongBand::Snare), stroke.time) < 1e-6);

    // Every strong snare has a stroke of one hand or the other.
    auto missed = 0;
    auto all = 0;

    for (const auto& onset: track().onsets(SongBand::Snare))
        if (onset.time > 12.0 && onset.time < 174.0 && onset.strength > 0.66f)
        {
            auto isPlayed = false;

            for (auto side: sides)
                for (const auto& stroke: score.hand(side))
                    isPlayed = isPlayed || std::abs(stroke.time - onset.time) < 1e-6;

            ++all;
            missed += isPlayed ? 0 : 1;
        }

    std::printf("missed %d of %d strong snares\n", missed, all);
    check(missed * 50 <= all);
};

auto tPure = test("DrumsPerformance/sameTimeSamePose") = []
{
    auto how = withTrack();

    for (auto t: {12.3, 57.01, 107.2, 157.77})
    {
        auto a = scene().play(t, how);
        scene().play(t + 3.0, how);
        auto b = scene().play(t, how);

        for (int i = 0; i < jointCount; ++i)
            check(a.body.turns[static_cast<std::size_t>(i)]
                  == b.body.turns[static_cast<std::size_t>(i)]);
    }
};

auto tSmooth = test("DrumsPerformance/nothingJumps") = []
{
    auto how = withTrack();
    auto most = 0.f;
    auto mostStick = 0.f;
    auto when = 0.0;
    auto whenStick = 0.0;
    auto which = 0;

    for (auto [from, to]:
         {std::pair {10.0, 32.0}, std::pair {81.0, 100.0}, std::pair {144.0, 176.0}})
    {
        auto last = scene().play(from, how);

        for (auto t = from + frame; t < to; t += frame)
        {
            auto now = scene().play(t, how);

            for (int i = 0; i < jointCount; ++i)
            {
                auto index = static_cast<std::size_t>(i);
                auto angle = angleBetween(last.body.turns[index], now.body.turns[index]);

                if (angle > most)
                {
                    most = angle;
                    when = t;
                    which = i;
                }
            }

            for (auto side: sides)
            {
                auto moved = length(scene().tipOf(now, side) - scene().tipOf(last, side));

                if (moved > mostStick)
                {
                    mostStick = moved;
                    whenStick = t;
                }
            }

            last = now;
        }
    }

    std::printf("joint %d turns %.1f degrees in a frame at %.2f, a tip moves %.3f m at %.2f\n",
                which,
                most,
                when,
                mostStick,
                whenStick);
    check(most < 32.f);
    check(mostStick < 0.3f);
};

auto tStill = test("DrumsPerformance/stillWithoutMusic") = []
{
    auto how = withTrack();
    auto score = drumScore(how);
    auto end = track().getDuration();

    for (auto side: sides)
    {
        check(score.hand(side).front().time > 11.7);
        check(score.hand(side).back().time < end);
    }

    for (auto t: {3.0, 8.0, end + 8.0})
    {
        auto a = scene().play(t, how);
        auto b = scene().play(t + 0.1, how);

        for (auto side: sides)
            check(length(scene().tipOf(a, side) - scene().tipOf(b, side)) < 0.004f);
    }

    // No song at all, as in the other tests.
    auto silence = SongMap {};
    how.song = &silence;
    check(drumScore(how).right.empty());
    auto pose = scene().play(20.0, how);
    check(std::isfinite(scene().tipOf(pose, Side::Right).x));
};

auto tOptions = test("DrumsPerformance/takesCanAskForMore") = []
{
    auto how = withTrack();
    how.passages = {{134.0, 137.0, DrumStyle::Roll, DrumVoice::HiHat, {DrumVoice::FloorTom}},
                    {40.0, 42.0, DrumStyle::Rest}};
    how.hits = {{60.0, Side::Left, DrumVoice::Splash}};
    how.raises = {{22.9, 23.3, Side::Right}};
    auto score = drumScore(how);
    auto splashes = 0;

    for (auto side: sides)
        for (const auto& stroke: score.hand(side))
        {
            if (stroke.time > 134.1 && stroke.time < 136.9)
                check(stroke.voice == DrumVoice::FloorTom);

            check(stroke.time < 40.0 || stroke.time > 42.0);
            splashes += stroke.voice == DrumVoice::Splash && stroke.time < 100.0 ? 1 : 0;
        }

    check(splashes == 1);

    auto played = scene().play(23.1, how);
    auto stick = drumStickIn(scene().drummer, played, Side::Right);
    check((stick.rotation * Vec3 {0.f, 0.f, 1.f}).y > 0.8f);
};

auto tLone = test("DrumsPerformance/tapsACymbalOfItsOwn") = []
{
    auto how = withTrack();
    how.passages = {{32.0,
                     36.2,
                     DrumStyle::Taps,
                     DrumVoice::Ride,
                     {},
                     0.45f}};
    // Half a metre ahead of someone who stands.
    how.loneCymbal = at({0.05f, 1.f, 0.78f}, turnX(10.f));
    const auto& drummer = scene().drummer;
    auto standing = standAt(drummer,
                            {.position = kitPlace.translation - Vec3 {0.f, 0.02f, 0.f},
                             .facing = -90.f});
    auto score = drumScore(how);
    auto count = 0;

    for (auto side: sides)
        for (const auto& stroke: score.hand(side))
            if (stroke.time > 32.4 && stroke.time < 36.0)
            {
                auto stage = scene().rest();
                auto played = playDrums(
                    drummer, scene().kit, kitPlace, standing, stroke.time, how, stage);
                auto target = strokePoint(
                    scene().kit, kitPlace, standing, side, stroke, how, stage);
                check(length(scene().tipOf(played, side) - target) < 0.006f);
                ++count;
            }

    check(count > 8);
};
} // namespace
