#include "App/Player.h"

#include "App/Settling.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace Avenger
{
namespace
{
// The compositor's: a longer step makes it cut every panel.
constexpr auto longestStep = 0.5;

// After a stall no longer than this the picture catches up in steps that do not
// cut the panels. After a longer one, as when the window was hidden, it jumps.
constexpr auto longestCatchUp = 1.5;
constexpr auto catchUpStep = 0.4;

// Drawn at the new moment before the music plays on: most of the noise is gone.
constexpr auto seekHoldFrames = 16;

// A clock counts in samples, so it may come out just before the time it was
// sent to, on the wrong side of a cut.
constexpr auto justAfter = 0.001;

// This soon after a cut, going back means the cut before.
constexpr auto stillAtCut = 0.7;

// The share of the time left that preparing plans to take.
constexpr auto plannedShare = 0.7;

// How far ahead cuts after the next one are prepared, and the most panels that
// may wait for theirs, each of which holds a renderer's memory.
constexpr auto longestLookAhead = 4.0;
constexpr auto mostPanelsAhead = std::size_t {6};

std::set<ContinuityKey> keysAt(const Film& film, double time)
{
    auto keys = std::set<ContinuityKey> {};

    for (const auto& panel: film.activePanels(time))
        keys.insert(panel.key);

    return keys;
}

// The panels at `cut` that are not among the keys yet, which it adds.
std::vector<ActivePanel>
    addPanelsAt(const Film& film, double cut, std::set<ContinuityKey>& keys)
{
    auto added = film.activePanels(cut);
    std::erase_if(added,
                  [&keys](const ActivePanel& panel)
                  { return !keys.insert(panel.key).second; });
    return added;
}
} // namespace

std::vector<double> cutsToPrepare(const Film& film, double time)
{
    auto cuts = std::vector<double> {};
    auto keys = keysAt(film, time);
    auto panels = std::size_t {0};

    for (auto cut = film.nextCutAfter(time); cut; cut = film.nextCutAfter(*cut))
    {
        panels += addPanelsAt(film, *cut, keys).size();

        if (!cuts.empty()
            && (*cut > time + longestLookAhead || panels > mostPanelsAhead))
            break;

        cuts.push_back(*cut);
    }

    return cuts;
}

std::vector<ActivePanel>
    mostPanelsAtOnce(const Film& film,
                     const std::function<std::string(const ActivePanel&)>& groupOf)
{
    auto most = std::map<std::string, std::vector<ActivePanel>> {};

    auto countAt = [&](double time)
    {
        auto keys = std::set<ContinuityKey> {};
        auto groups = std::map<std::string, std::vector<ActivePanel>> {};
        auto moments = cutsToPrepare(film, time);
        moments.insert(moments.begin(), time);

        for (auto moment: moments)
            for (const auto& panel: addPanelsAt(film, moment, keys))
                groups[groupOf(panel)].push_back(panel);

        for (auto& [name, panels]: groups)
            if (panels.size() > most[name].size())
                most[name] = std::move(panels);
    };

    // More cuts come within reach until the next one, and more panels are on
    // screen just after it.
    for (auto time = std::optional {film.shots().front().start}; time;)
    {
        countAt(*time);
        time = film.nextCutAfter(*time);

        if (time)
            countAt(*time - justAfter);
    }

    most.erase("");
    auto result = std::vector<ActivePanel> {};

    for (const auto& [name, panels]: most)
        result.insert(result.end(), panels.begin(), panels.end());

    return result;
}

int Player::Preparation::drawsNeeded() const
{
    return panels * (liveSettlingFrames - 1);
}

int Player::Preparation::drawsLeft() const
{
    return ready ? 0 : std::max(1, drawsNeeded() - draws);
}

Player::Player(const Film& filmToPlay,
               PlaybackClock& clockToFollow,
               const PlayerOptions& optionsToUse)
    : film(filmToPlay)
    , clock(clockToFollow)
    , options(optionsToUse)
    , end(std::min(filmToPlay.duration(), clockToFollow.duration()))
{
    cuts.push_back(film.shots().front().start);

    while (auto cut = film.nextCutAfter(cuts.back()))
        cuts.push_back(*cut);

    seekTo(options.start);
}

double Player::filmPosition()
{
    return std::min(clock.position(), end);
}

PlayerFrame Player::nextFrame()
{
    if (framesToHold > 0 && --framesToHold == 0)
        clock.play();

    if (!ended && (clock.isFinished() || clock.position() >= end - 1e-4))
    {
        if (options.loop && playing)
        {
            seekTo(0.0);
        }
        else
        {
            ended = true;
            framesToHold = 0;
            clock.pause();
        }
    }

    auto frame = PlayerFrame {};
    moveTo(ended ? end : follow(filmPosition()), frame);
    prepareAhead(frame);
    return frame;
}

double Player::follow(double position)
{
    if (sought || !time)
        return position;

    auto step = position - *time;

    if (step > longestStep && step <= longestCatchUp)
        return *time + catchUpStep;

    return std::max(position, *time);
}

void Player::moveTo(double newTime, PlayerFrame& frame)
{
    auto step = time ? newTime - *time : 0.0;

    if (step < 0.0 || step > longestStep)
        ahead.clear();
    else if (!sought && step > 0.0)
        pace += 0.1 * (std::min(step, 0.1) - pace);

    while (!ahead.empty() && newTime >= ahead.front().cut)
        reportCut(frame);

    sought = false;
    time = newTime;
    frame.time = newTime;
}

// One frame may pass two cuts: it reports them together.
void Player::reportCut(PlayerFrame& frame)
{
    const auto& passed = ahead.front();
    auto report = frame.cut.value_or(CutReport {.ready = true});
    report.time = passed.cut;
    report.panels += passed.panels;
    report.ready = report.ready && passed.ready;
    report.draws += std::min(passed.draws, passed.drawsNeeded());
    report.drawsNeeded += passed.drawsNeeded();
    frame.cut = report;
    ahead.pop_front();
}

void Player::planAhead()
{
    auto keys = keysAt(film, *time);

    for (const auto& planned: ahead)
        addPanelsAt(film, planned.cut, keys);

    for (auto cut: cutsToPrepare(film, *time))
        if (ahead.empty() || cut > ahead.back().cut)
            ahead.push_back(
                {.cut = cut,
                 .panels = static_cast<int>(addPanelsAt(film, cut, keys).size())});
}

Player::Preparation* Player::firstUnready()
{
    auto found = std::ranges::find(ahead, false, &Preparation::ready);
    return found == ahead.end() ? nullptr : &*found;
}

bool Player::isReadyForCuts() const
{
    return std::ranges::all_of(ahead, &Preparation::ready);
}

void Player::prepareAhead(PlayerFrame& frame)
{
    planAhead();
    auto* next = firstUnready();

    if (next == nullptr)
        return;

    frame.cutAhead = next->cut;

    // Making a panel is quick, so they are all made at once.
    if (!next->made)
    {
        frame.prepareCalls = std::max(1, next->panels);
        next->made = true;
        return;
    }

    frame.prepareCalls = 1;

    if (next->firstDraws < next->panels)
    {
        ++next->firstDraws;
        ++next->draws;
        return;
    }

    frame.mostDraws = drawsPerFrame(next->panels);
    next->draws += frame.mostDraws;
}

int Player::drawsPerFrame(int panels) const
{
    auto most = std::max(1, panels);

    // Nothing moves, so nothing can stutter.
    if (!playing || framesToHold > 0)
        return most;

    // Enough for every cut, with all the work before it.
    auto drawsLeft = 0;
    auto needed = 1.0;

    for (const auto& planned: ahead)
    {
        auto framesLeft =
            (planned.cut - *time) / std::max(pace, 0.001) * plannedShare;
        drawsLeft += planned.drawsLeft();
        needed = std::max(needed, std::ceil(drawsLeft / std::max(1.0, framesLeft)));
    }

    return static_cast<int>(std::min(needed, static_cast<double>(most)));
}

void Player::setWorkRemains(bool workRemains)
{
    if (auto* next = firstUnready())
        next->ready = !workRemains;
}

void Player::play()
{
    if (ended)
    {
        restart();
        return;
    }

    playing = true;

    if (framesToHold == 0)
        clock.play();
}

void Player::togglePause()
{
    if (ended || !playing)
    {
        play();
        return;
    }

    playing = false;
    framesToHold = 0;
    clock.pause();
}

void Player::seekTo(double filmTime)
{
    ended = false;
    sought = true;
    clock.pause();
    clock.seek(std::clamp(filmTime, 0.0, end));
    framesToHold = playing ? seekHoldFrames : 0;
}

void Player::seekBy(double seconds)
{
    seekTo(filmPosition() + seconds);
}

void Player::nextCut()
{
    auto next = std::ranges::upper_bound(cuts, filmPosition());

    if (next != cuts.end())
        seekTo(*next + justAfter);
}

void Player::previousCut()
{
    auto position = filmPosition();
    auto current = std::ranges::upper_bound(cuts, position);

    if (current != cuts.begin())
        --current;

    if (current != cuts.begin() && position - *current < stillAtCut)
        --current;

    seekTo(*current + justAfter);
}

void Player::restart()
{
    playing = true;
    seekTo(0.0);
}
} // namespace Avenger
