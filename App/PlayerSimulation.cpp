#include "App/PlayerSimulation.h"

#include "App/Output.h"

#include <EACPModelsRender/Capture/Still.h>

#include <eacp/Core/Utils/Console.h>
#include <eacp/Core/Utils/Time.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace Avenger
{
namespace
{
constexpr auto refreshMilliseconds = 1000.0 / 60.0;

struct DrawnFrame
{
    double time = 0.0;

    // Everything, reading the picture back included, which a window does not do.
    double milliseconds = 0.0;

    // How long update() and render() kept the main thread.
    double busyMilliseconds = 0.0;

    // The longer of that and of the rest, the GPU's: a window's main thread
    // begins the next frame while the GPU draws this one.
    double windowMilliseconds() const
    {
        return std::max(busyMilliseconds, milliseconds - busyMilliseconds);
    }

    // The audio position minus the drawn time, when the frame was begun and
    // when it was done.
    double lagAtStart = 0.0;
    double lagAtEnd = 0.0;

    std::optional<CutReport> cut;
};

class TimedPlayerView final : public PlayerView
{
public:
    using PlayerView::PlayerView;

    void update(eacp::Threads::FrameTime frameTime) override
    {
        auto watch = eacp::Time::Stopwatch {};
        PlayerView::update(frameTime);
        busy = watch.elapsedMilliseconds();
    }

    void render(eacp::GPU::Frame& frame) override
    {
        auto watch = eacp::Time::Stopwatch {};
        PlayerView::render(frame);
        busy += watch.elapsedMilliseconds();
    }

    double busyMilliseconds() const { return busy; }

private:
    double busy = 0.0;
};

void printLine(const char* format, ...)
{
    char line[512];
    auto arguments = va_list {};
    va_start(arguments, format);
    std::vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    eacp::Console::print(line);
}

// 1920 pixels wide unless the request says otherwise.
void prepareFor(PlayerView& view, const FilmRequest& request)
{
    auto width = request.width;

    if (width == 0)
        width = request.height == 0 ? 1920
                                    : static_cast<int>(std::lround(
                                          request.height * nativeAspect));

    auto height = request.height;

    if (height == 0)
        height = std::max(1, static_cast<int>(std::lround(width / nativeAspect)));

    EACPModels::Render::prepareOffscreen(view, width, height);
}

void waitUntilNextRefresh(const eacp::Time::Stopwatch& watch)
{
    auto elapsed = watch.elapsedMilliseconds();
    auto next = std::ceil(elapsed / refreshMilliseconds) * refreshMilliseconds;
    eacp::Time::sleepMS(static_cast<int>(next - elapsed));
}

void load(TimedPlayerView& view)
{
    auto watch = eacp::Time::Stopwatch {};

    while (view.isLoading())
    {
        view.update({});
        view.renderToImage(1.f);
    }

    printLine("Loading took %.1f s", watch.elapsedMilliseconds() / 1000.0);
}

DrawnFrame drawFrame(TimedPlayerView& view)
{
    auto frame = DrawnFrame {};
    auto watch = eacp::Time::Stopwatch {};

    view.update({});
    frame.time = view.getCurrentFrame().time;
    frame.cut = view.getCurrentFrame().cut;
    frame.lagAtStart = view.audioPosition() - frame.time;

    if (!view.renderToImage(1.f).isValid())
        throw std::runtime_error("the frame did not read back");

    frame.milliseconds = watch.elapsedMilliseconds();
    frame.busyMilliseconds = view.busyMilliseconds();
    frame.lagAtEnd = view.audioPosition() - frame.time;
    return frame;
}

void printTimes(const char* name,
                const std::vector<DrawnFrame>& frames,
                double DrawnFrame::*value)
{
    auto samples = eacp::Time::Samples {};
    auto sum = 0.0;
    auto late = 0;

    for (const auto& frame: frames)
    {
        samples.add(frame.*value);
        sum += frame.*value;
        late += frame.*value > 2.0 * refreshMilliseconds ? 1 : 0;
    }

    printLine("%s: average %.1f ms, median %.1f, p95 %.1f, worst %.1f; "
              "%d over 33 ms",
              name,
              sum / static_cast<double>(frames.size()),
              samples.median(),
              samples.percentile(0.95),
              samples.maximum(),
              late);
}

// Where the film stuttered: runs of late frames, close ones as one, by film time.
void printLateFrames(const std::vector<DrawnFrame>& frames)
{
    constexpr auto lateMilliseconds = 40.0;
    constexpr auto sameStutter = 0.5;

    auto late = std::vector<DrawnFrame> {};
    std::ranges::copy_if(frames,
                         std::back_inserter(late),
                         [](const DrawnFrame& frame)
                         { return frame.milliseconds > lateMilliseconds; });

    auto lateInWindow = std::ranges::count_if(
        frames,
        [](const DrawnFrame& frame)
        { return frame.windowMilliseconds() > lateMilliseconds; });
    auto share = [&frames](auto count)
    {
        return 100.0 * static_cast<double>(count)
               / static_cast<double>(frames.size());
    };

    printLine("Over 40 ms: %zu of %zu frames, %.2f %%; %.2f %% if the main thread "
              "does not wait for the GPU, as in a window",
              late.size(),
              frames.size(),
              share(late.size()),
              share(lateInWindow));

    for (auto first = late.begin(); first != late.end();)
    {
        auto last = std::next(first);

        while (last != late.end()
               && last->time - std::prev(last)->time <= sameStutter)
            ++last;

        auto worst = std::max_element(first,
                                      last,
                                      [](const DrawnFrame& a, const DrawnFrame& b)
                                      { return a.milliseconds < b.milliseconds; });

        printLine("  late %7.2f to %7.2f s: %3d frames, worst %.0f ms",
                  first->time,
                  std::prev(last)->time,
                  static_cast<int>(last - first),
                  worst->milliseconds);
        first = last;
    }
}

double largest(const std::vector<DrawnFrame>& frames, double DrawnFrame::*value)
{
    auto result = 0.0;

    for (const auto& frame: frames)
        result = std::max(result, std::abs(frame.*value));

    return result * 1000.0;
}

void printCuts(const std::vector<DrawnFrame>& frames)
{
    auto count = static_cast<int>(frames.size());
    auto cuts = 0;
    auto ready = 0;

    for (int index = 0; index < count; ++index)
    {
        const auto& cut = frames[index].cut;

        if (!cut)
            continue;

        ++cuts;
        ready += cut->ready ? 1 : 0;
        auto times = std::string {};

        for (int near = std::max(0, index - 3); near < std::min(count, index + 5);
             ++near)
        {
            char text[32];
            std::snprintf(text,
                          sizeof(text),
                          near == index ? " [%.0f]" : " %.0f",
                          frames[near].milliseconds);
            times += text;
        }

        printLine("  %7.2f s  %d new  %-9s %3d of %3d draws  frames, ms:%s",
                  cut->time,
                  cut->panels,
                  cut->ready ? "ready" : "NOT READY",
                  cut->draws,
                  cut->drawsNeeded,
                  times.c_str());
    }

    printLine("Cuts played up to: %d, ready in time: %d", cuts, ready);
}

// How long the music waits for the picture after a jump, new panels and all.
void printSeek(TimedPlayerView& view, double filmTime)
{
    auto watch = eacp::Time::Stopwatch {};
    view.seekTo(filmTime);
    auto target = view.audioPosition();
    auto frames = 0;
    auto lag = 0.0;

    while (view.audioPosition() == target && watch.elapsedMilliseconds() < 10000.0)
    {
        lag = std::max(lag, std::abs(drawFrame(view).lagAtStart));
        ++frames;
        waitUntilNextRefresh(watch);
    }

    printLine("A seek to %.2f s: music plays on after %.0f ms and %d frames, at "
              "most %.1f ms from the picture",
              filmTime,
              watch.elapsedMilliseconds(),
              frames,
              lag * 1000.0);
}

void simulate(const SimulationRequest& request)
{
    auto assumed = assumedTakeFor(request.film);
    requireGpu();

    auto playback = request.playback;
    playback.output = AudioOutput::Silent;

    auto view = TimedPlayerView {filmFor(request.film), assumed, playback};
    prepareFor(view, request.film);
    load(view);

    auto frames = std::vector<DrawnFrame> {};
    auto watch = eacp::Time::Stopwatch {};

    while (watch.elapsedMilliseconds() < request.seconds * 1000.0
           && (request.playback.player.loop || !view.hasEnded()))
    {
        frames.push_back(drawFrame(view));
        waitUntilNextRefresh(watch);
    }

    if (frames.empty())
        throw std::invalid_argument("--simulate-playback needs more time");

    auto elapsed = watch.elapsedMilliseconds() / 1000.0;
    auto count = frames.size();
    printLine("%zu frames in %.2f s: %.1f a second",
              count,
              elapsed,
              static_cast<double>(count) / elapsed);
    printLine("Film time drawn: %.3f to %.3f s",
              frames.front().time,
              frames.back().time);
    printTimes("Frames, read back", frames, &DrawnFrame::milliseconds);
    printTimes("Main thread", frames, &DrawnFrame::busyMilliseconds);
    printLine("Audio position to drawn time, at most: %.1f ms when a frame is "
              "begun, %.1f ms when it is done",
              largest(frames, &DrawnFrame::lagAtStart),
              largest(frames, &DrawnFrame::lagAtEnd));
    printLateFrames(frames);
    printCuts(frames);
    printSeek(view, playback.player.start);
}
} // namespace

int simulatePlayback(const SimulationRequest& request)
{
    return exitCodeOf([&request] { simulate(request); });
}
} // namespace Avenger
