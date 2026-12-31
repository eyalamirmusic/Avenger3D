#include "Film/Characters/Cast.h"
#include "Film/Performance/Guitar.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using namespace Avenger::Performance;

namespace
{
const SongMap& track()
{
    static const auto song =
        SongMap {MakeASound::FilePath {AVENGER3D_ASSETS_DIR "/Audio/track.wav"}};
    return song;
}

struct Band
{
    Band()
        : player(addFigure(builder, castFigure(CastMember::Guitarist)))
        , second(addFigure(builder, castFigure(CastMember::SecondMan)))
        , red(Props::addRedBrownGuitar(builder))
        , sunburst(Props::addSunburstGuitar(builder))
        , pick(Props::addGuitarPick(builder))
    {
    }

    StageBuilder builder;
    FigureParts player, second;
    GuitarParts red, sunburst;
    NodeHandle pick;
};

Band& band()
{
    static auto made = Band {};
    return made;
}

struct Setup
{
    const char* name;
    const GuitarParts* guitar;
    FigurePose base;
    GuitarHold hold;
    GuitarPlaying how;
};

Vector<Setup> setups()
{
    const auto& player = band().player;
    auto seated = seatAt(player, {.seat = {0.4f, 0.45f, 0.2f}, .facing = 25.f, .lean = 13.f});
    auto standing = standAt(player, {.position = {-0.3f, 0.f, 0.1f}, .facing = -15.f});
    auto lying = poseAt({}, 0.f, lieBack(player.body.skeleton, {.recline = 42.f}));
    auto with = [](GuitarStyle style, float fret, float fill = 0.f)
    {
        auto how = GuitarPlaying {.part = {.style = style, .fret = fret, .fill = fill},
                                  .pick = band().pick,
                                  .song = &track()};
        how.footTap = 8.f;
        return how;
    };

    auto seatedHold = GuitarHold {.rise = 14.f, .forward = 24.f, .faceUp = 12.f};
    auto strapHold = GuitarHold {.posture = GuitarPosture::Standing,
                                 .rise = 40.f,
                                 .forward = 16.f,
                                 .faceUp = 6.f,
                                 .height = 0.05f};
    auto lyingHold = GuitarHold {.posture = GuitarPosture::LyingBack,
                                 .rise = 22.f,
                                 .forward = 6.f,
                                 .faceUp = 0.f,
                                 .height = 0.05f};
    return {{"seated-chords", &band().red, seated, seatedHold, with(GuitarStyle::Chords, 3.f)},
            {"seated-lead",
             &band().red,
             seated,
             seatedHold,
             with(GuitarStyle::SingleNotes, 14.f, 1.f)},
            {"standing-chords",
             &band().sunburst,
             standing,
             strapHold,
             with(GuitarStyle::Chords, 5.f)},
            {"standing-muted",
             &band().sunburst,
             standing,
             strapHold,
             with(GuitarStyle::Muted, 2.f)},
            {"lying-chords", &band().red, lying, lyingHold, with(GuitarStyle::Chords, 3.f)}};
}

struct Played
{
    TRS place;
    FigurePose pose;
    GuitarFit fit;
};

StagePose newStage()
{
    return StagePose {band().builder.getModel()};
}

Played play(const Setup& setup, double time)
{
    const auto& player = band().player;
    auto stage = newStage();
    auto place = holdGuitar(player, *setup.guitar, setup.base, time, setup.how, setup.hold);
    auto pose = playGuitar(player, *setup.guitar, place, setup.base, time, setup.how, stage);
    return {place, pose, measureGuitar(player, *setup.guitar, place, pose, time, setup.how)};
}

float degreesBetween(const Quat& a, const Quat& b)
{
    // By the sine, which is exact for small angles.
    auto turn = (a.conjugate() * b).xyz();
    auto sine = std::min(std::sqrt(eacp::Maths::dot(turn, turn)), 1.f);
    return 2.f * std::asin(sine) * 57.2958f;
}

float lengthOf(const Vec3& v)
{
    return std::sqrt(eacp::Maths::dot(v, v));
}

struct Difference
{
    float degrees = 0.f;
    int joint = 0;
};

Difference between(const FigurePose& a, const FigurePose& b)
{
    auto largest = Difference {};

    for (std::size_t i = 0; i < a.body.turns.size(); ++i)
        if (auto degrees = degreesBetween(a.body.turns[i], b.body.turns[i]);
            degrees > largest.degrees)
            largest = {degrees, static_cast<int>(i)};

    return largest;
}

auto guitarIsPure = test("GuitarPerformance/sameTimeSamePose") = []
{
    for (const auto& setup: setups())
    {
        auto once = play(setup, 21.37);
        play(setup, 90.0);
        auto again = play(setup, 21.37);
        check(between(once.pose, again.pose).degrees < 0.05f);
        check(once.fit.pickingMiss == again.fit.pickingMiss);
        check(once.place.translation == again.place.translation);
    }
};

auto guitarIsSmooth = test("GuitarPerformance/movesSmoothly") = []
{
    for (const auto& setup: setups())
    {
        auto worst = Difference {};
        auto worstTime = 0.0;
        auto fastest = 0.f;

        for (auto start: {4.5, 20.0, 74.0, 125.0})
        {
            auto before = play(setup, start).pose;

            for (int i = 1; i < 200; ++i)
            {
                auto time = start + 0.02 * i;
                auto now = play(setup, time).pose;

                if (auto step = between(before, now); step.degrees > worst.degrees)
                {
                    worst = step;
                    worstTime = time;
                }

                for (auto finger: {Finger::Index, Finger::Ring})
                    fastest = std::max(
                        fastest,
                        lengthOf(fingertipOf(band().player, now, Side::Left, finger).centre
                                 - fingertipOf(band().player, before, Side::Left, finger)
                                       .centre));

                before = now;
            }
        }

        std::printf("PG smooth %s: joint %d by %.1f deg at %.2f s, fingertip %.0f mm\n",
                    setup.name,
                    worst.joint,
                    worst.degrees,
                    worstTime,
                    1000.f * fastest);
        check(worst.degrees < 16.f);
        check(fastest < 0.045f);
    }
};

auto guitarHandsLand = test("GuitarPerformance/handsAreOnTheStringsAtTheStrokes") = []
{
    for (const auto& setup: setups())
    {
        auto worst = GuitarFit {.body = 1.f, .lap = 1.f};
        auto late = 0.0;
        auto farthest = 0.f;
        auto times = Vector<double> {};

        for (auto start: {20.0, 74.0, 125.0})
            for (auto time: guitarStrokes(start, start + 4.0, setup.how))
                times.add(time);

        for (auto time: times)
        {
            auto fit = play(setup, time).fit;

            if (fit.frettingMiss > worst.frettingMiss)
                late = time;

            worst.frettingMiss = std::max(worst.frettingMiss, fit.frettingMiss);
            worst.pickingMiss = std::max(worst.pickingMiss, fit.pickingMiss);
            worst.body = std::min(worst.body, fit.body);
            worst.lap = std::min(worst.lap, fit.lap);
            farthest = std::max(farthest, fit.forearm);
        }

        std::printf("PG fit %s: %d strokes, fret %.1f mm at %.2f s, pick %.1f mm, body %.1f, "
                    "lap %.1f, forearm %.0f mm\n",
                    setup.name,
                    static_cast<int>(times.size()),
                    1000.f * worst.frettingMiss,
                    late,
                    1000.f * worst.pickingMiss,
                    1000.f * worst.body,
                    1000.f * worst.lap,
                    1000.f * farthest);
        check(times.size() > 20);
        check(worst.frettingMiss < 0.005f);
        check(worst.pickingMiss < 0.003f);
        check(worst.body > -0.002f);
        check(farthest < 0.12f);
    }
};

auto guitarFollowsOnsets = test("GuitarPerformance/strokesAreTheMusicsOnsets") = []
{
    auto how = GuitarPlaying {.song = &track()};
    auto heard = 0;
    auto all = 0;

    for (const auto& onset: track().onsets(SongBand::Guitar))
    {
        auto near = guitarStrokes(onset.time - 0.0201, onset.time + 0.0201, how);
        ++all;
        heard += near.empty() ? 0 : 1;
    }

    std::printf("PG onsets %d of %d\n", heard, all);
    check(heard > 0.8 * all);
};

auto guitarRests = test("GuitarPerformance/restsWithoutMusic") = []
{
    auto setup = setups()[0];
    const auto& player = band().player;
    auto end = track().getDuration();
    check(guitarStrokes(-5.0, 0.0, setup.how).empty());
    check(guitarStrokes(end, end + 10.0, setup.how).empty());

    auto silence = SongMap {};

    for (auto [song, time]: {std::pair {&track(), -8.0},
                             std::pair {&track(), end + 3.0},
                             std::pair {static_cast<const SongMap*>(&silence), 30.0}})
    {
        // A breath apart, so that only what is played could differ.
        setup.how.song = song;
        auto one = play(setup, time);
        auto other = play(setup, time + 4.1);
        check(between(one.pose, other.pose).degrees < 0.1f);

        auto stage = newStage();
        playGuitar(player, *setup.guitar, one.place, setup.base, time, setup.how, stage);

        for (auto string: setup.guitar->strings)
            check(degreesBetween(stage.getPose().locals[string.index].rotation,
                                 newStage().getPose().locals[string.index].rotation)
                  < 0.01f);
    }
};

auto guitarFits = test("GuitarPerformance/thePlayerComesToAGuitar") = []
{
    const auto& player = band().player;

    for (const auto& setup: setups())
    {
        auto held = play(setup, -8.0).place;
        held.translation += Vec3 {0.31f, 0.02f, -0.17f};
        auto base = guitaristAt(player, *setup.guitar, held, setup.hold);
        auto stage = newStage();
        auto pose = playGuitar(player, *setup.guitar, held, base, 21.4, setup.how, stage);
        auto fit = measureGuitar(player, *setup.guitar, held, pose, 21.4, setup.how);
        std::printf("PG brought %s: body %.1f, lap %.1f, fret %.1f, pick %.1f mm\n",
                    setup.name,
                    1000.f * fit.body,
                    1000.f * fit.lap,
                    1000.f * fit.frettingMiss,
                    1000.f * fit.pickingMiss);
        check(std::abs(fit.body) < 0.025f);
        check(fit.frettingMiss < 0.005f);
        check(fit.pickingMiss < 0.003f);

        if (setup.hold.posture == GuitarPosture::Seated)
            check(std::abs(fit.lap) < 0.01f);
    }
};

auto guitarIsShared = test("GuitarPerformance/twoMenShareOneGuitar") = []
{
    const auto& player = band().player;
    const auto& second = band().second;
    auto setup = setups()[0];
    setup.base = seatAt(player, {.seat = {-0.35f, 0.45f, 0.f}, .lean = 13.f});
    setup.hold.rise = 42.f;
    setup.hold.forward = 4.f;
    auto place = holdGuitar(player, *setup.guitar, setup.base, -8.0, setup.how, setup.hold);
    auto friendBase = seatAt(second, {.seat = {0.35f, 0.45f, 0.f}, .lean = -4.f});
    auto picking = setup.how;
    picking.isFretting = false;
    auto fretting = setup.how;
    fretting.isPicking = false;
    fretting.frettingSide = Side::Right;
    auto worst = 0.f;

    for (auto time: guitarStrokes(150.3, 152.7, setup.how))
    {
        auto stage = newStage();
        auto picks = playGuitar(player, *setup.guitar, place, setup.base, time, picking, stage);
        auto frets =
            playGuitar(second, *setup.guitar, place, friendBase, time, fretting, stage);
        auto elbow = Joint::LeftForearm;
        check(degreesBetween(picks.body[elbow], setup.base.body[elbow]) < 0.01f);
        check(degreesBetween(frets.body[elbow], friendBase.body[elbow]) < 0.01f);
        check(measureGuitar(player, *setup.guitar, place, picks, time, picking).pickingMiss
              < 0.003f);
        worst = std::max(
            worst,
            measureGuitar(second, *setup.guitar, place, frets, time, fretting).frettingMiss);
    }

    std::printf("PG shared: fret %.1f mm\n", 1000.f * worst);
    check(worst < 0.01f);
};
} // namespace
