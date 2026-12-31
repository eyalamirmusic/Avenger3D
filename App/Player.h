#pragma once

#include "Film/Timeline/Film.h"

#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace Avenger
{
// Says which film time is being heard.
struct PlaybackClock
{
    virtual ~PlaybackClock() = default;

    virtual void play() = 0;
    virtual void pause() = 0;
    virtual void seek(double filmTime) = 0;

    // While paused, exactly the same every time.
    virtual double position() = 0;
    virtual bool isFinished() = 0;
    virtual double duration() const = 0;
};

// How the panels of a cut had been prepared when it came on screen.
struct CutReport
{
    double time = 0.0;
    int panels = 0;
    bool ready = false;

    // Settling draws asked for, and those that all panels need.
    int draws = 0;
    int drawsNeeded = 0;
};

// What to do in one frame: draw the film at `time`, after calling
// Compositor::prepare() for `cutAhead`, when there is one, `prepareCalls` times.
struct PlayerFrame
{
    double time = 0.0;
    std::optional<double> cutAhead;
    int prepareCalls = 0;
    int mostDraws = 1;

    // Set in the first frame after a cut that was played up to.
    std::optional<CutReport> cut;
};

struct PlayerOptions
{
    // Film time, in seconds.
    double start = 0.0;

    // Plays on from the top after the end, instead of holding the last frame.
    bool loop = false;
};

// The next cut that brings a new panel, however far, and those that follow within
// a few seconds from now: where the film cuts fast, one cut leaves no time to
// prepare the next.
std::vector<double> cutsToPrepare(const Film& film, double time);

// Of every group of panels, as groupOf names them, those that are on screen or
// prepared for at the moment when these are most. An empty name is no group.
std::vector<ActivePanel>
    mostPanelsAtOnce(const Film& film,
                     const std::function<std::string(const ActivePanel&)>& groupOf);

// Decides which moment of the film each frame shows, and how much of the next
// cuts it prepares. Knows neither window nor GPU.
class Player
{
public:
    // Both have to outlive it. It waits, paused, at the start.
    Player(const Film& filmToPlay,
           PlaybackClock& clockToFollow,
           const PlayerOptions& optionsToUse = {});

    // Once for every frame that is drawn.
    PlayerFrame nextFrame();

    // What the frame's last call of prepare() returned.
    void setWorkRemains(bool workRemains);

    // Nothing is left to prepare for the cuts ahead.
    bool isReadyForCuts() const;

    void play();

    // After the end, plays from the top.
    void togglePause();

    // While playing, the music waits for the picture to settle.
    void seekTo(double filmTime);
    void seekBy(double seconds);

    // To the next cut that brings a new panel, and to the start of the current
    // one or, just after it, of the one before.
    void nextCut();
    void previousCut();
    void restart();

    // Also while the music waits after a seek.
    bool isPlaying() const { return playing && !ended; }
    bool hasEnded() const { return ended; }
    double getEnd() const { return end; }

private:
    // The work for one cut, counted as Compositor::prepare() does it: all panels
    // are made, then each is drawn once, then several a frame are drawn again.
    struct Preparation
    {
        double cut = 0.0;
        int panels = 0;
        bool made = false;
        int firstDraws = 0;
        int draws = 0;
        bool ready = false;

        int drawsNeeded() const;
        int drawsLeft() const;
    };

    double filmPosition();
    double follow(double position);
    void moveTo(double newTime, PlayerFrame& frame);
    void reportCut(PlayerFrame& frame);
    void planAhead();
    void prepareAhead(PlayerFrame& frame);
    Preparation* firstUnready();
    int drawsPerFrame(int panels) const;

    const Film& film;
    PlaybackClock& clock;
    PlayerOptions options;
    double end = 0.0;
    std::vector<double> cuts;

    bool playing = false;
    bool ended = false;

    // Frames until the music plays on after a seek.
    int framesToHold = 0;

    std::optional<double> time;
    bool sought = true;

    // Film seconds from one frame to the next, smoothed.
    double pace = 1.0 / 60.0;

    // In the order of their cuts, which is the order they are worked on.
    std::deque<Preparation> ahead;
};
} // namespace Avenger
