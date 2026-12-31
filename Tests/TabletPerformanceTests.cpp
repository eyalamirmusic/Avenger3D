#include "Film/Characters/Cast.h"
#include "Film/Performance/Tablet.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using namespace Avenger::Performance;
using namespace Avenger::Props;

namespace
{
constexpr auto passages = std::array {TabletPassage::StartScreen,
                                      TabletPassage::TouchKeys,
                                      TabletPassage::LapFront,
                                      TabletPassage::LapSide,
                                      TabletPassage::CloseUp,
                                      TabletPassage::Synth,
                                      TabletPassage::Desk,
                                      TabletPassage::DeskLap,
                                      TabletPassage::Floor,
                                      TabletPassage::EndCard};

const SongMap& track()
{
    static const auto song = SongMap {MakeASound::FilePath {AVENGER3D_ASSETS_DIR "/Audio/track.wav"}};
    return song;
}

struct Room
{
    Room()
        : player(addFigure(builder, castFigure(CastMember::Jordan)))
        , tablet(addIPad(builder))
    {
    }

    StageBuilder builder;
    FigureParts player;
    IPadParts tablet;

    // Turned, tilted and away from the stage's middle.
    TRS place = at({0.7f, 0.66f, -0.4f}, turnY(130.f) * turnX(12.f));
};

Room& room()
{
    static auto made = Room {};
    return made;
}

TabletPlaying playing(TabletPassage passage)
{
    auto how = tabletPassage(passage);
    how.song = &track();
    return how;
}

FigurePose played(const TabletPlaying& how, double time)
{
    auto stage = StagePose {room().builder.getModel()};
    auto base = behindTablet(room().player, room().place);
    return playTablet(room().player, room().tablet, room().place, base, time, how, stage);
}

// How far that touch's fingertip is from resting on its point.
float missOf(const TabletTouchPlayed& touch, const FigurePose& pose, double time)
{
    const auto& place = room().place;
    auto tip = fingertipOf(room().player, pose, touch.hand, touch.finger);
    auto up = place.rotation * Vec3 {0.f, 1.f, 0.f};
    auto point = combined(place, at(ipadPoint(pointOf(touch, time)))).translation;
    return length(tip.centre - up * tip.radius - point);
}

float degreesBetween(const Quat& a, const Quat& b)
{
    auto turn = a.conjugate() * b;
    return 2.f * std::atan2(length(turn.xyz()), std::abs(turn.w)) * 57.2958f;
}

struct Jump
{
    float body = 0.f;
    float fingers = 0.f;
};

Jump jumpBetween(const FigurePose& a, const FigurePose& b)
{
    auto jump = Jump {};

    for (std::size_t i = 0; i < a.body.turns.size(); ++i)
        jump.body = std::max(jump.body, degreesBetween(a.body.turns[i], b.body.turns[i]));

    for (auto side: {Side::Left, Side::Right})
        for (std::size_t f = 0; f < 4; ++f)
            for (std::size_t j = 0; j < 3; ++j)
                jump.fingers = std::max(jump.fingers,
                                        std::abs(a.hand(side).fingers[f].curl[j] - b.hand(side).fingers[f].curl[j]));

    return jump;
}
} // namespace

auto tabletSeenTouches = test("TabletPerformance/seenTouchesLandOnTheirKeys") = []
{
    for (auto passage: passages)
    {
        auto how = playing(passage);
        auto seen = 0;
        auto good = 0;
        auto worst = 0.f;

        for (const auto& touch: tabletTouches(room().player, how))
        {
            if (!touch.isSeen)
                continue;

            ++seen;
            auto miss = std::max(missOf(touch, played(how, touch.start), touch.start),
                                 missOf(touch, played(how, touch.release), touch.release));
            worst = std::max(worst, miss);
            good += miss < 0.004f ? 1 : 0;

            if (miss >= 0.004f)
                std::printf("  passage %d: %.2f s, finger %d of hand %d misses by %.1f mm\n",
                            static_cast<int>(passage), touch.start, static_cast<int>(touch.finger),
                            static_cast<int>(touch.hand), miss * 1000.f);
        }

        std::printf("passage %d: %d of %d seen touches, worst %.2f mm\n", static_cast<int>(passage), good, seen, worst * 1000.f);
        check(seen == static_cast<int>(how.touches.size()));
        check(good == seen);
    }
};

auto tabletFilledTouches = test("TabletPerformance/filledTouchesLandOnOnsets") = []
{
    for (auto passage: passages)
    {
        auto how = playing(passage);
        auto filled = 0;
        auto worst = 0.f;

        for (const auto& touch: tabletTouches(room().player, how))
        {
            if (touch.isSeen)
                continue;

            ++filled;
            check(touch.start >= how.from && touch.start <= how.to);
            check(touch.release > touch.start);
            check(touch.dark >= touch.release);
            worst = std::max(worst, missOf(touch, played(how, touch.start), touch.start));
        }

        std::printf("passage %d: %d filled touches, worst %.2f mm\n", static_cast<int>(passage), filled, worst * 1000.f);
        check(filled > 3 || !how.fillsIn || passage == TabletPassage::CloseUp);
        check(worst < 0.004f);
    }
};

auto tabletSmooth = test("TabletPerformance/movesSmoothly") = []
{
    for (auto passage: passages)
    {
        auto how = playing(passage);
        auto from = how.from > 0.0 ? how.from : how.touches.front().start - 1.0;
        auto to = how.to < 900.0 ? how.to : how.touches.back().end + 1.0;
        auto largest = Jump {};
        auto bodyAt = 0.0;
        auto fingersAt = 0.0;
        auto last = played(how, from);

        for (auto time = from + 0.02; time < to; time += 0.02)
        {
            auto next = played(how, time);
            auto jump = jumpBetween(last, next);

            if (jump.body > largest.body)
                bodyAt = time;

            if (jump.fingers > largest.fingers)
                fingersAt = time;

            largest = {std::max(largest.body, jump.body), std::max(largest.fingers, jump.fingers)};
            last = next;
        }

        std::printf("passage %d: body %.1f degrees at %.2f s, fingers %.1f at %.2f s\n",
                    static_cast<int>(passage), largest.body, bodyAt, largest.fingers, fingersAt);

        // The sweep over the whole screen at 148 s is the fastest thing there is.
        auto isSweep = passage == TabletPassage::CloseUp;
        check(largest.body < (isSweep ? 30.f : 20.f));
        check(largest.fingers < 34.f);
    }
};

auto tabletPure = test("TabletPerformance/isAFunctionOfTime") = []
{
    auto how = playing(TabletPassage::EndCard);
    auto first = played(how, 190.33);
    played(how, 176.1);
    auto again = played(how, 190.33);
    auto jump = jumpBetween(first, again);
    check(jump.body < 0.001f);
    check(jump.fingers < 0.001f);
};

auto tabletInsideTheMusic = test("TabletPerformance/restsOutsideTheMusic") = []
{
    auto how = TabletPlaying {};
    how.song = &track();
    auto touches = tabletTouches(room().player, how);
    check(touches.size() > 300);

    for (const auto& touch: touches)
        check(touch.start >= 0.0 && touch.start < track().getDuration());

    // Nothing to hear, nothing to play.
    auto silence = SongMap {};
    how.song = &silence;
    check(tabletTouches(room().player, how).empty());
};

auto tabletGlow = test("TabletPerformance/lightsTheKeyUnderTheFinger") = []
{
    auto how = playing(TabletPassage::CloseUp);
    auto place = TRS {};
    auto stage = StagePose {room().builder.getModel()};
    auto base = behindTablet(room().player, place);
    playTablet(room().player, room().tablet, place, base, 144.9, how, stage);

    auto key = tabletKeyAt(how.screen, {912.f, 480.f});
    check(key.has_value());
    auto centre = ipadPoint(ipadKeyBox(how.screen, *key).centre());
    auto evaluated = EACPModels::evaluatePose(room().builder.getModel(), stage.getPose());
    auto isLit = false;

    for (const auto& touch: room().tablet.touches)
    {
        auto at = evaluated.worldMatrixOf(touch.key.index).decompose().translation;
        isLit = isLit || std::hypot(at.x - centre.x, at.z - centre.z) < 0.001f;
    }

    check(isLit);
    check(!tabletKeyAt(how.screen, {486.f, 171.f}).has_value());
    check(!tabletKeyAt(IPadScreen::Start, {486.f, 600.f}).has_value());
};
