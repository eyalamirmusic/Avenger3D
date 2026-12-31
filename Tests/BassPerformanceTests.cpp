#include "Film/Characters/Cast.h"
#include "Film/Performance/Bass.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using namespace Avenger::Performance;

namespace
{
constexpr auto frame = 1.0 / 50.0;

struct BassistOnStage
{
    BassistOnStage()
        : player(addFigure(builder, castFigure(CastMember::Bassist)))
        , bass(Props::addBass(builder))
    {
    }

    mutable StageBuilder builder;
    FigureParts player;
    Props::BassParts bass;
};

const BassistOnStage& onStage()
{
    static const auto made = BassistOnStage {};
    return made;
}

const BassPart& part()
{
    static const auto song =
        SongMap {MakeASound::FilePath {AVENGER3D_ASSETS_DIR "/Audio/track.wav"}};
    static const auto made = BassPart {song};
    return made;
}

Vec3 pointIn(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * point;
}

// A player, his bass, and what he is told to do.
struct Scene
{
    FigurePose playedAt(double time) const
    {
        auto stage = StagePose {onStage().builder.getModel()};
        return playBass(onStage().player, onStage().bass, place(time), base(time), time, how, stage);
    }

    TRS bassAt(double time) const
    {
        return playedBassPlace(onStage().player, place(time), base(time), time, how);
    }

    std::function<FigurePose(double)> base;
    std::function<TRS(double)> place;
    BassPlaying how;
};

BassPlaying playing(const FretRegion& frets = {})
{
    return {.frets = frets, .part = &part()};
}

Scene seated()
{
    auto base = seatAt(onStage().player, {.seat = {0.3f, 0.5f, -0.2f}, .facing = 25.f, .lean = 9.f});
    auto place = holdBass(onStage().player, base);
    return {.base = [base](double) { return base; }, .place = [place](double) { return place; }, .how = playing()};
}

Scene standing()
{
    auto base = standAt(onStage().player, {.position = {-0.5f, 0.f, 0.3f}, .facing = -30.f});
    auto place = holdBass(onStage().player, base, {.posture = BassPosture::Standing, .rise = 34.f});
    auto scene = Scene {.base = [base](double) { return base; },
                        .place = [place](double) { return place; },
                        .how = playing({4.f, 9.f})};
    scene.how.isOnStrap = true;
    return scene;
}

Scene onFloor()
{
    auto base = poseAt({}, 15.f, sitCrossLegged(onStage().player.body.skeleton, {.lean = 10.f}));
    auto place = holdBass(onStage().player, base, {.posture = BassPosture::CrossLegged, .rise = 28.f});
    return {.base = [base](double) { return base; }, .place = [place](double) { return place; }, .how = playing({7.f, 12.f})};
}

BassWalk walk()
{
    return {.path = {{128.0, {-0.4f, 0.f, 0.f}, 35.f},
                     {129.8, {0.f, 0.f, 0.02f}, 38.f},
                     {131.1, {0.4f, 0.f, 0.05f}, 56.f},
                     {132.2, {1.2f, 0.f, 0.05f}, 90.f}}};
}

Scene walking()
{
    auto base = [](double time) { return walkWithBass(onStage().player, walk(), time); };
    auto scene = Scene {.base = base,
                        .place =
                            [base](double time)
                        {
                            return holdBass(onStage().player,
                                            base(time),
                                            {.posture = BassPosture::Standing, .rise = 34.f});
                        },
                        .how = playing({4.f, 9.f})};
    scene.how.isOnStrap = true;
    return scene;
}

struct Fitted
{
    const char* name = "";
    Vec3 bass;
    float yaw = 0.f, lean = 0.f, rise = 0.f;
    FretRegion frets;
    BassPosture posture = BassPosture::Seated;
};

// The basses of Film/Takes/Bassist, from the spot on the floor.
constexpr Fitted fittedTakes[] = {
    {"low-from-bridge", {-0.0935f, 0.7267f, 0.0701f}, 73.9f, -15.7f, 19.6f, {1.f, 4.f}},
    {"pickups-ecu-piano", {0.0261f, 0.7259f, -0.1283f}, 83.8f, -17.3f, 18.3f, {1.f, 4.f}},
    {"overhead", {0.0567f, 0.7048f, -0.1146f}, 78.4f, -40.7f, 19.4f, {2.f, 6.f}},
    {"from-headstock", {-0.0366f, 0.6921f, 0.1926f}, -131.5f, -8.4f, 25.6f, {1.f, 5.f}},
    {"plucking-ecu", {0.3f, 0.72f, 0.2f}, 90.f, -15.f, 12.f, {3.f, 7.f}},
    {"on-piano-stool", {-0.0548f, 0.6889f, 0.2103f}, -119.9f, -11.9f, 18.8f, {5.f, 11.f}}};

TRS placeOf(const Fitted& take)
{
    return at(take.bass, turnY(take.yaw) * turnX(take.lean) * turnZ(take.rise));
}

Scene behind(const Fitted& take)
{
    auto place = placeOf(take);
    auto fit = playerBehind(onStage().player, place);
    auto base = fit.pose;
    return {.base = [base](double) { return base; }, .place = [place](double) { return place; }, .how = playing(take.frets)};
}

float angleBetween(const Quat& a, const Quat& b)
{
    auto alike = std::abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return 2.f * std::acos(std::min(alike, 1.f)) * 57.2958f;
}

struct Jump
{
    float degrees = 0.f;
    int joint = -1;
    double time = 0.0;
};

Jump largestJump(const Scene& scene, double from, double to)
{
    auto jump = Jump {};
    auto curl = 0.f;
    auto before = scene.playedAt(from);

    for (auto time = from + frame; time < to; time += frame)
    {
        auto now = scene.playedAt(time);

        for (int joint = 0; joint < jointCount; ++joint)
        {
            auto i = static_cast<std::size_t>(joint);
            auto degrees = angleBetween(before.body.turns[i], now.body.turns[i]);

            if (degrees > jump.degrees)
                jump = {degrees, joint, time};
        }

        // A pluck is fast, but no finger may flip over.
        for (std::size_t i = 0; i < 4; ++i)
            for (std::size_t part = 0; part < 3; ++part)
                for (auto side: {Side::Left, Side::Right})
                    curl = std::max(curl,
                                    std::abs(now.hand(side).fingers[i].curl[part]
                                             - before.hand(side).fingers[i].curl[part]));

        before = now;
    }

    std::printf("fingers at most %.0f degrees a frame\n", curl);
    check(curl < 60.f);

    std::printf("largest jump %.1f degrees, joint %d at %.2f s\n", jump.degrees, jump.joint, jump.time);
    return jump;
}

struct Misses
{
    float plucking = 0.f;
    float pressing = 0.f;
    int notes = 0;
};

// How far the fingertips are from the strings when notes start, at the 90th
// percentile and at worst.
Misses missesOf(const Scene& scene, double from, double to)
{
    const auto& player = onStage().player;
    auto plucks = std::vector<float> {};
    auto presses = std::vector<float> {};
    auto thumb = 0.f;

    for (const auto& note: part().getNotes())
        if (note.time >= from && note.time < to && note.spare < scene.how.busy)
        {
            auto touch = bassTouchAt(note.time, scene.how);
            auto pose = scene.playedAt(note.time);
            auto place = scene.bassAt(note.time);

            auto missOf = [&](Side side, Finger finger, const Vec3& point)
            {
                auto tip = fingertipOf(player, pose, side, finger);
                return std::abs(length(tip.centre - pointIn(place, point)) - tip.radius);
            };

            plucks.push_back(missOf(Side::Right, touch->plucking, touch->plucked));
            presses.push_back(missOf(Side::Left, touch->pressing, touch->pressed));
            thumb = std::max(thumb, missOf(Side::Right, Finger::Thumb, touch->thumb));

            if (plucks.back() > 0.003f)
                std::printf("pluck at %.2f, string %d, %s: %.1f mm\n",
                            note.time,
                            note.string,
                            note.isMiddle ? "middle" : "index",
                            1000.f * plucks.back());
        }

    std::sort(plucks.begin(), plucks.end());
    std::sort(presses.begin(), presses.end());
    std::printf("%zu notes, thumb %.1f mm, plucks: half within %.1f mm, all %.1f; presses: %.1f, %.1f\n",
                plucks.size(),
                1000.f * thumb,
                1000.f * plucks[plucks.size() / 2],
                1000.f * plucks.back(),
                1000.f * presses[presses.size() / 2],
                1000.f * presses.back());
    check(thumb < 0.005f);
    return {plucks.back(), presses.back(), static_cast<int>(plucks.size())};
}

auto makesAPart = test("BassPerformance/partFollowsTheTrack") = []
{
    const auto& notes = part().getNotes();
    auto closest = 10.0;

    for (std::size_t i = 1; i < notes.size(); ++i)
        closest = std::min(closest, notes[i].time - notes[i - 1].time);

    std::printf("%zu notes, closest %.3f s, first %.2f, last %.2f\n",
                notes.size(),
                closest,
                notes.front().time,
                notes.back().time);
    auto own = std::count_if(notes.begin(), notes.end(), [](const BassNote& note) { return note.spare < 1.f; });
    std::printf("%d of them without the sixteenths between\n", static_cast<int>(own));
    check(own > 500 && own < 1100);
    check(closest >= 0.099);
};

auto isPure = test("BassPerformance/sameTimeSamePose") = []
{
    auto scene = standing();
    auto first = scene.playedAt(74.3);
    scene.playedAt(20.0);
    auto again = scene.playedAt(74.3);

    for (std::size_t i = 0; i < first.body.turns.size(); ++i)
        check(angleBetween(first.body.turns[i], again.body.turns[i]) < 0.2f);

    check(first.left.finger(Finger::Index).curl == again.left.finger(Finger::Index).curl);
    check(first.right.finger(Finger::Middle).curl == again.right.finger(Finger::Middle).curl);
};

auto movesSmoothly = test("BassPerformance/movesWithoutJumps") = []
{
    check(largestJump(seated(), 17.0, 25.0).degrees < 14.f);
    check(largestJump(standing(), 100.0, 106.0).degrees < 14.f);
    check(largestJump(walking(), 127.8, 132.4).degrees < 14.f);
};

auto touches = test("BassPerformance/fingersAreOnTheStrings") = []
{
    auto slanted = seated();
    slanted.how.slant = 1.f;
    slanted.how.busy = 2.f;

    for (const auto& scene: {seated(), standing(), onFloor(), slanted})
    {
        auto misses = missesOf(scene, 60.0, 72.0);
        check(misses.notes > 20);
        check(misses.plucking < 0.004f);
        check(misses.pressing < 0.005f);
    }
};

auto fitsPlacedBasses = test("BassPerformance/reachesTheBassesOfTheTakes") = []
{
    for (const auto& take: fittedTakes)
    {
        auto fit = playerBehind(onStage().player, placeOf(take));
        std::printf("%s: seat %.3f %.3f %.3f, thigh gap %.0f mm, belly %.0f mm\n  ",
                    take.name,
                    fit.seat.x,
                    fit.seat.y,
                    fit.seat.z,
                    1000.f * fit.thighGap,
                    1000.f * fit.bellyGap);
        auto misses = missesOf(behind(take), 60.0, 66.0);
        auto strap = bassStrapFor(onStage().player, fit.pose, placeOf(take), Props::BassStrapStyle::RedStitched);
        std::printf("  strap: shoulder %.3f %.3f %.3f, back %.3f %.3f %.3f\n",
                    strap.shoulder.x,
                    strap.shoulder.y,
                    strap.shoulder.z,
                    strap.middleOfBack.x,
                    strap.middleOfBack.y,
                    strap.middleOfBack.z);
        check(misses.plucking < 0.005f);
        check(misses.pressing < 0.006f);
        check(std::abs(fit.thighGap) < 0.06f);
    }
};

auto staysStill = test("BassPerformance/isStillOutsideTheMusic") = []
{
    auto scene = seated();

    for (auto from: {-3.0, 400.0})
    {
        auto first = scene.playedAt(from);
        auto later = scene.playedAt(from + 0.4);
        check(!bassTouchAt(-3.0, scene.how).has_value());

        // Breath and slow sway only.
        for (int joint = 0; joint < jointCount; ++joint)
        {
            auto degrees = angleBetween(first.body.turns[static_cast<std::size_t>(joint)],
                                        later.body.turns[static_cast<std::size_t>(joint)]);

            if (degrees > 2.f)
                std::printf("at %.1f s joint %d turns %.1f degrees\n", from, joint, degrees);

            check(degrees < 3.f);
        }
    }

    auto stage = StagePose {onStage().builder.getModel()};
    auto base = scene.base(0.0);
    playBass(onStage().player, onStage().bass, scene.place(0.0), base, -3.0, scene.how, stage);

    for (auto string: onStage().bass.stringsAtNut)
        check(angleBetween(stage.getPose().locals[string.index].rotation, stage.rest(string).rotation) < 0.1f);
};

auto feetStayPut = test("BassPerformance/walkingFeetDoNotSlide") = []
{
    const auto& player = onStage().player;
    auto previous = pointsOf(player, walkWithBass(player, walk(), 127.9));
    auto planted = 0;
    auto lowest = 1.f;

    for (auto time = 127.9 + frame; time < 132.4; time += frame)
    {
        auto now = pointsOf(player, walkWithBass(player, walk(), time));
        auto isPlanted = false;

        for (int side = 0; side < 2; ++side)
        {
            auto moved = length(now.soles[side].translation - previous.soles[side].translation);
            isPlanted = isPlanted || moved < 0.002f;
            lowest = std::min(lowest, now.soles[side].translation.y);
        }

        planted += isPlanted ? 0 : 1;
        previous = now;
    }

    std::printf("%d frames without a planted foot, lowest sole %.1f mm\n", planted, 1000.f * lowest);
    check(planted == 0);
    check(lowest > -0.004f);
};
} // namespace
