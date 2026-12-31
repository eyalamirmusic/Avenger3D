#pragma once

#include "Film/Audio/Track.h"

#include <MakeASound/Common/Clock.h>
#include <MakeASound/Devices/DeviceManager.h>

#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>

namespace Avenger
{
// Hands the latest value from one writing thread to one reading thread. The
// writer never waits; a reader that catches it halfway gets nothing.
template <typename Value>
class LatestValue
{
public:
    void write(const Value& value) noexcept
    {
        auto source = std::bit_cast<Words>(value);
        auto start = version.load(std::memory_order_relaxed);

        version.store(start + 1, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);

        for (std::size_t i = 0; i < source.size(); ++i)
            words[i].store(source[i], std::memory_order_relaxed);

        version.store(start + 2, std::memory_order_release);
    }

    std::optional<Value> tryRead() const noexcept
    {
        auto start = version.load(std::memory_order_acquire);
        auto copy = Words {};

        for (std::size_t i = 0; i < copy.size(); ++i)
            copy[i] = words[i].load(std::memory_order_relaxed);

        std::atomic_thread_fence(std::memory_order_acquire);

        if (start % 2 != 0 || version.load(std::memory_order_relaxed) != start)
            return std::nullopt;

        return std::bit_cast<Value>(copy);
    }

private:
    using Words = std::array<std::uint64_t, sizeof(Value) / sizeof(std::uint64_t)>;

    std::atomic<std::uint64_t> version {0};
    std::array<std::atomic<std::uint64_t>, std::tuple_size_v<Words>> words {};
};

enum class AudioOutput
{
    Speakers,

    // Keeps time like a device, and is never heard.
    Silent
};

// Microseconds that only go up. Called on the audio thread.
using SteadyClock = std::function<std::int64_t()>;

// Plays a track once and says which moment of it is being heard: the film's
// clock. Everything but render() belongs to one thread, the one that draws.
class MusicPlayer
{
public:
    explicit MusicPlayer(Track trackToPlay,
                         AudioOutput outputToUse = AudioOutput::Speakers,
                         SteadyClock clockToUse = MakeASound::steadyNowUs);
    ~MusicPlayer();

    MusicPlayer(const MusicPlayer&) = delete;
    MusicPlayer& operator=(const MusicPlayer&) = delete;

    // Opens the output and plays on from the current position. After an error
    // (MakeASound::getErrorMessage) the player is paused.
    MakeASound::Error start();

    // Pauses and closes the output.
    void stop();

    // The output stays open, silent while paused. resume() after the end
    // begins again from the top.
    void pause();
    void resume();

    // Clamped to the track; plays on from there if it was playing.
    void seek(double seconds);

    bool isPlaying();

    // The end was reached, and nothing was sought or resumed since.
    bool isFinished();

    // The film time being heard, in seconds.
    double position();
    double duration() const { return track.duration(); }

    // Added to position(): above 0 the picture runs ahead of the music.
    void setSyncOffset(double milliseconds) { syncOffset = milliseconds * 0.001; }
    double getSyncOffset() const { return syncOffset * 1000.0; }

    // Fills the next block and moves on, at any sample rate. The audio thread
    // calls it; without start() anyone may, in place of a device.
    void render(MakeASound::Buffer& output, int sampleRate, int latencyFrames = 0);

private:
    // What the drawing thread wants. A new id makes the audio thread jump.
    struct Command
    {
        std::int64_t id = 0;
        double frame = 0.0;
        std::int64_t playing = 0;
    };

    // Which moment left the renderer when, and how long until it is heard.
    struct Anchor
    {
        std::int64_t commandId = 0;
        double seconds = 0.0;
        double clockUs = 0.0;
        double latencySeconds = 0.0;
    };

    void send(bool shouldPlay);
    void updateHeard();
    void takeCommand();
    double timeOfBlock(double blockUs);
    void fill(MakeASound::Buffer& output, double step) const;

    Track track;
    AudioOutput outputKind;
    SteadyClock clock;

    // The drawing thread's.
    Command wanted;
    double heard = 0.0;
    double syncOffset = 0.0;
    bool finished = false;

    // The audio thread's.
    Command current;
    double frame = 0.0;
    std::optional<double> nextBlockUs;

    LatestValue<Command> commands;
    LatestValue<Anchor> anchors;

    // Last, so that it is gone before anything its callback uses.
    std::optional<MakeASound::DeviceManager> manager;
};
} // namespace Avenger
