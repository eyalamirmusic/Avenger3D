#include "App/Player.h"
#include "App/Settling.h"

#include "Film/Timeline/FilmBuilder.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto frameStep = 1.0 / 60.0;

struct FakeClock final : PlaybackClock
{
    void play() override { running = true; }
    void pause() override { running = false; }
    void seek(double filmTime) override { now = filmTime; }
    double position() override { return now; }
    bool isFinished() override { return now >= length; }
    double duration() const override { return length; }

    void advance(double seconds)
    {
        if (running)
            now = std::min(length, now + seconds);
    }

    double now = 0.0;
    double length = 20.0;
    bool running = false;
};

// Cuts at 0, 4, 10 and 10.3 s, the last two to three panels. The panel on the
// left plays on at 2 s, where a second shot starts.
Film makeFilm()
{
    constexpr auto left = PanelRect {0, 0, 400, 700};
    constexpr auto middle = PanelRect {420, 0, 400, 700};
    constexpr auto right = PanelRect {840, 0, 400, 700};

    auto film = FilmBuilder {};
    film.shot(1, 0.0, 2.0).panel(left, "a");
    film.shot(2, 2.0, 4.0).panel(left, "a");
    film.shot(3, 4.0, 10.0).panel(left, "b");
    film.shot(4, 10.0, 10.3).panel(left, "c").panel(middle, "d").panel(right, "e");
    film.shot(5, 10.3, 20.0).panel(left, "f").panel(middle, "g").panel(right, "h");
    return film.build();
}

struct Rig
{
    explicit Rig(const PlayerOptions& options = {})
        : player(film, clock, options)
    {
    }

    PlayerFrame draw(double seconds = frameStep)
    {
        clock.advance(seconds);
        frames.push_back(player.nextFrame());

        if (frames.back().cutAhead)
            player.setWorkRemains(workRemains);

        return frames.back();
    }

    void drawFor(double seconds)
    {
        for (int left = static_cast<int>(std::lround(seconds / frameStep)); left > 0;
             --left)
            draw();
    }

    void waitForMusic()
    {
        for (int left = 60; left > 0 && !clock.running; --left)
            draw();
    }

    Film film = makeFilm();
    FakeClock clock;
    Player player;
    bool workRemains = true;
    std::vector<PlayerFrame> frames;
};

bool near(double a, double b, double tolerance = 1e-6)
{
    return std::abs(a - b) < tolerance;
}

auto startsPaused = test("Player/waitsAtTheStartUntilPlayed") = []
{
    auto rig = Rig {{.start = 3.0}};
    rig.drawFor(0.5);
    check(rig.frames.back().time == 3.0);
    check(!rig.player.isPlaying());

    rig.player.play();
    rig.drawFor(0.5);
    check(near(rig.frames.back().time, 3.5));
    check(rig.player.isPlaying());
};

auto followsClock = test("Player/drawsWhatIsHeard") = []
{
    auto rig = Rig {};
    rig.player.play();

    for (auto step: {0.01, 0.05, 0.2, 0.016})
        check(rig.draw(step).time == rig.clock.now);
};

auto pauses = test("Player/pauseHoldsThePicture") = []
{
    auto rig = Rig {};
    rig.player.play();
    rig.drawFor(1.0);
    rig.player.togglePause();
    check(!rig.clock.running);
    check(!rig.player.isPlaying());

    auto held = rig.draw().time;
    rig.drawFor(1.0);
    check(rig.frames.back().time == held);

    rig.player.togglePause();
    check(rig.clock.running);
    check(near(rig.draw().time, held + frameStep));
};

auto seeksForwards = test("Player/seekWaitsForThePicture") = []
{
    auto rig = Rig {};
    rig.player.play();
    rig.drawFor(1.0);
    rig.player.seekBy(5.0);
    check(!rig.clock.running);
    check(rig.player.isPlaying());

    auto target = rig.draw().time;
    check(near(target, 6.0));

    for (int frame = 0; frame < 10; ++frame)
        check(rig.draw().time == target);

    rig.waitForMusic();
    check(rig.clock.running);
    check(rig.draw().time > target);
};

auto seeksBackwards = test("Player/seekBackwardsStopsAtTheTop") = []
{
    auto rig = Rig {{.start = 7.0}};
    rig.player.play();
    rig.player.seekBy(-5.0);
    check(near(rig.draw().time, 2.0));
    rig.player.seekBy(-5.0);
    check(rig.draw().time == 0.0);
};

auto pausedSeek = test("Player/seekWhilePausedStaysPaused") = []
{
    auto rig = Rig {};
    rig.player.seekBy(5.0);
    rig.drawFor(1.0);
    check(rig.frames.back().time == 5.0);
    check(!rig.clock.running);

    // Another seek before a frame is drawn starts from the last one.
    rig.player.seekBy(1.0);
    rig.player.seekBy(1.0);
    check(rig.draw().time == 7.0);
};

auto jumpsToCuts = test("Player/cutKeysFindTheCuts") = []
{
    auto rig = Rig {{.start = 1.0}};
    auto isAt = [&rig](double cut) { return near(rig.draw().time, cut, 0.002); };

    // Not at 2 s, where the only panel plays on.
    for (auto cut: {4.0, 10.0, 10.3, 10.3})
    {
        rig.player.nextCut();
        check(isAt(cut));
    }

    for (auto cut: {10.0, 4.0, 0.0, 0.0})
    {
        rig.player.previousCut();
        check(isAt(cut));
    }

    // Well into a shot, back is its own start.
    rig.player.seekTo(7.0);
    rig.player.previousCut();
    check(isAt(4.0));
};

auto holdsEnd = test("Player/holdsTheLastFrame") = []
{
    auto rig = Rig {{.start = 19.5}};
    rig.player.play();
    rig.drawFor(1.0);
    check(rig.player.hasEnded());
    check(!rig.player.isPlaying());
    check(!rig.clock.running);
    check(rig.frames.back().time == 20.0);

    rig.player.seekBy(-5.0);
    rig.waitForMusic();
    check(rig.player.isPlaying());
    check(near(rig.frames.back().time, 15.0));
};

auto playsAgain = test("Player/playsAgainAfterTheEnd") = []
{
    auto rig = Rig {{.start = 19.9}};
    rig.player.play();
    rig.drawFor(0.5);
    check(rig.player.hasEnded());

    rig.player.togglePause();
    check(rig.draw().time == 0.0);
    rig.waitForMusic();
    check(rig.clock.running);
};

auto shortMusic = test("Player/endsWithTheShorterOfFilmAndMusic") = []
{
    auto film = makeFilm();
    auto clock = FakeClock {};
    clock.length = 12.0;
    check(Player {film, clock}.getEnd() == 12.0);
    clock.length = 30.0;
    check(Player {film, clock}.getEnd() == 20.0);
};

auto loops = test("Player/loopStartsAgain") = []
{
    auto rig = Rig {{.start = 19.5, .loop = true}};
    rig.player.play();
    rig.drawFor(1.5);
    check(!rig.player.hasEnded());
    check(rig.clock.running);
    check(rig.frames.back().time > 0.0);
    check(rig.frames.back().time < 1.5);
};

auto restarts = test("Player/restartPlaysFromTheTop") = []
{
    auto rig = Rig {{.start = 5.0}};
    rig.player.restart();
    check(rig.draw().time == 0.0);
    rig.waitForMusic();
    check(rig.clock.running);
};

auto catchesUp = test("Player/catchesUpAfterAStallWithoutAJump") = []
{
    auto rig = Rig {};
    rig.player.play();
    auto last = rig.draw().time;
    rig.clock.advance(0.9);

    for (int frame = 0; frame < 4; ++frame)
    {
        auto time = rig.draw().time;
        check(time - last <= 0.5);
        last = time;
    }

    check(last == rig.clock.now);

    // The window was hidden.
    check(rig.draw(8.0).time == rig.clock.now);
};

auto makesFirst = test("Player/makesThePanelsThenDrawsEachOnce") = []
{
    auto rig = Rig {{.start = 5.0}};
    rig.player.play();

    auto making = rig.draw();
    check(making.cutAhead == 10.0);
    check(making.prepareCalls == 3);

    for (int frame = 0; frame < 20; ++frame)
        check(rig.draw().prepareCalls == 1);
};

auto budgetGrows = test("Player/budgetGrowsAsTheCutComesNear") = []
{
    // 45 draws: slow with 5 s to go, all three panels a frame with 0.5 s.
    auto early = Rig {{.start = 5.0}};
    early.player.play();
    early.drawFor(0.2);
    check(early.frames.back().mostDraws == 1);

    auto late = Rig {{.start = 9.5}};
    late.player.play();
    late.drawFor(0.2);
    check(late.frames.back().mostDraws == 3);
};

auto budgetIsEnough = test("Player/budgetFinishesInTime") = []
{
    for (auto start: {4.5, 6.5, 8.0, 8.8})
    {
        auto rig = Rig {{.start = start}};
        rig.player.play();

        // As the compositor works: a call never draws a panel twice.
        auto draws = 0;
        auto finished = 0.0;
        auto most = 0;

        while (finished == 0.0 && rig.clock.now < 9.95)
        {
            auto frame = rig.draw();
            draws += frame.prepareCalls == 1 ? frame.mostDraws : 0;
            most = std::max(most, frame.mostDraws);

            if (draws >= 3 * (liveSettlingFrames - 1))
                finished = frame.time;
        }

        check(finished > start);
        check(most <= 3);
    }
};

auto budgetSlowFrames = test("Player/budgetAllowsForSlowFrames") = []
{
    auto rig = Rig {{.start = 5.0}};
    rig.player.play();

    // 10 a second leaves 53 frames for the 90 draws of both cuts.
    for (int frame = 0; frame < 25; ++frame)
        rig.draw(0.1);

    check(rig.frames.back().mostDraws > 1);
};

auto pausedBudget = test("Player/preparesAtFullSpeedWhilePaused") = []
{
    auto rig = Rig {{.start = 5.0}};
    rig.drawFor(0.2);
    check(rig.frames.back().mostDraws == 3);
};

auto stopsWhenReady = test("Player/stopsPreparingWhenReady") = []
{
    auto rig = Rig {{.start = 9.0}};
    rig.player.play();
    check(rig.draw().cutAhead == 10.0);
    check(!rig.player.isReadyForCuts());
    rig.workRemains = false;
    check(rig.draw().cutAhead == 10.0);
    check(!rig.player.isReadyForCuts());

    // The next cut is close behind, so it is prepared before this one is here.
    auto second = rig.draw();
    check(second.cutAhead == 10.3);
    check(second.prepareCalls == 3);
    check(rig.player.isReadyForCuts());
    check(!rig.draw().cutAhead);

    auto isCut = [](const PlayerFrame& frame) { return frame.cut.has_value(); };
    rig.drawFor(1.1);
    auto first = std::ranges::find_if(rig.frames, isCut);
    check(first != rig.frames.end());
    check(first->cut->ready);
    check(first->cut->time == 10.0);
    check(first->cut->panels == 3);
};

auto reportsUnready = test("Player/reportsACutThatCameTooSoon") = []
{
    auto rig = Rig {{.start = 9.9}};
    rig.player.play();
    rig.drawFor(0.2);

    auto cutFrame = std::ranges::find_if(
        rig.frames, [](const PlayerFrame& frame) { return frame.cut.has_value(); });
    check(cutFrame != rig.frames.end());
    check(!cutFrame->cut->ready);
    check(cutFrame->cut->draws < cutFrame->cut->drawsNeeded);

    // Both at once, after a slow frame.
    auto slow = Rig {{.start = 9.9}};
    slow.player.play();
    slow.draw();
    auto cut = slow.draw(0.45).cut;
    check(cut && cut->time == 10.3 && cut->panels == 6);
};

auto looksAhead = test("Player/preparesTheCutsOfTheNextSeconds") = []
{
    auto film = makeFilm();
    check(cutsToPrepare(film, 0.0) == std::vector {4.0});
    check(cutsToPrepare(film, 5.0) == std::vector {10.0});
    check(cutsToPrepare(film, 7.0) == std::vector {10.0, 10.3});
    check(cutsToPrepare(film, 15.0).empty());
};

auto countsPanels = test("Player/findsTheMostPanelsAtOnce") = []
{
    // Just before 10 s "b" is on screen and both cuts, of three panels each, are
    // prepared; "g" does not count.
    auto groupOf = [](const ActivePanel& panel)
    { return panel.take == "g" ? std::string {} : std::string {"stage"}; };
    check(mostPanelsAtOnce(makeFilm(), groupOf).size() == 6);
};

auto seekStartsOver = test("Player/aSeekThrowsAwayWhatWasPrepared") = []
{
    auto rig = Rig {{.start = 9.0}};
    rig.workRemains = false;
    rig.draw();
    rig.draw();
    check(!rig.draw().cutAhead);

    rig.workRemains = true;
    rig.player.seekTo(5.0);
    auto frame = rig.draw();
    check(frame.cutAhead == 10.0);
    check(frame.prepareCalls == 3);
    check(!frame.cut);
};

auto nothingAhead = test("Player/preparesNothingAfterTheLastCut") = []
{
    auto rig = Rig {{.start = 15.0}};
    check(!rig.draw().cutAhead);
    check(rig.player.isReadyForCuts());
};
} // namespace
