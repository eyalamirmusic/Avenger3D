#include "Film/Audio/MusicPlayer.h"

#include <NanoTest/NanoTest.h>

#include <chrono>
#include <cmath>
#include <string>
#include <thread>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto rate = 48000;
constexpr auto blockSize = 512;
constexpr auto blockUs = blockSize * 1e6 / rate;
constexpr auto blockSeconds = blockUs * 1e-6;

// Each sample says where it is: left counts up, right counts down.
float leftAt(int frame)
{
    return static_cast<float>(frame);
}

float rightAt(int frame)
{
    return -static_cast<float>(frame);
}

Track countingTrack(int numFrames)
{
    auto samples = MakeASound::Buffer(2, numFrames);

    for (auto i = 0; i < numFrames; ++i)
    {
        samples[0][i] = leftAt(i);
        samples[1][i] = rightAt(i);
    }

    return {std::move(samples), rate};
}

// A player with a hand-turned clock in place of a device.
struct Rig
{
    explicit Rig(int numFrames, int channels = 2)
        : player(countingTrack(numFrames),
                 AudioOutput::Silent,
                 [this] { return static_cast<std::int64_t>(std::llround(nowUs)); })
        , output(channels, blockSize)
    {
    }

    void render(int deviceRate = rate, int latency = 0)
    {
        player.render(output, deviceRate, latency);
    }

    double nowUs = 5e6;
    MusicPlayer player;
    MakeASound::Buffer output;
};

bool isClose(double a, double b, double tolerance = 1e-5)
{
    return std::abs(a - b) <= tolerance;
}
} // namespace

auto rendersInOrder = test("AudioPlayer/blocksFollowEachOther") = []
{
    auto rig = Rig {rate};
    rig.player.resume();

    for (auto block = 0; block < 3; ++block)
    {
        rig.render();

        for (auto i = 0; i < blockSize; ++i)
        {
            check(rig.output[0][i] == leftAt(block * blockSize + i));
            check(rig.output[1][i] == rightAt(block * blockSize + i));
        }
    }
};

auto seeksExactly = test("AudioPlayer/seekLandsExactly") = []
{
    auto rig = Rig {rate * 2};

    rig.player.seek(1.0);
    check(rig.player.position() == 1.0);
    check(!rig.player.isPlaying());

    rig.player.resume();
    rig.render();
    check(rig.output[0][0] == leftAt(rate));

    // Backwards, while playing.
    rig.player.seek(0.25);
    check(rig.player.position() == 0.25);
    rig.render();
    check(rig.output[0][0] == leftAt(rate / 4));
    check(rig.player.position() == 0.25);

    rig.player.seek(-3.0);
    check(rig.player.position() == 0.0);
    rig.player.seek(100.0);
    check(rig.player.position() == rig.player.duration());
};

auto pauseHolds = test("AudioPlayer/pauseHoldsThePosition") = []
{
    auto rig = Rig {rate};
    rig.player.resume();
    rig.render();
    rig.nowUs += 4000.0;
    rig.player.pause();

    auto held = rig.player.position();
    check(isClose(held, 0.004));

    for (auto block = 0; block < 5; ++block)
    {
        rig.render();
        rig.nowUs += blockUs;
        check(rig.output[0][blockSize - 1] == 0.f);
        check(rig.player.position() == held);
    }

    rig.player.resume();
    check(rig.player.position() == held);
    rig.render();
    check(rig.output[0][0] == leftAt(192));
};

auto endsOnce = test("AudioPlayer/theEndIsReachedOnce") = []
{
    auto numFrames = blockSize * 4 + 100;
    auto rig = Rig {numFrames};
    rig.player.resume();

    auto ends = 0;
    auto wasFinished = false;

    for (auto block = 0; block < 20; ++block)
    {
        rig.render();

        if (block == 4)
        {
            check(rig.output[0][99] == leftAt(numFrames - 1));
            check(rig.output[0][100] == 0.f);
        }

        if (block > 4)
            check(rig.output[0][0] == 0.f);

        rig.nowUs += blockUs;

        auto isFinished = rig.player.isFinished();
        ends += isFinished && !wasFinished ? 1 : 0;
        wasFinished = isFinished;
    }

    check(ends == 1);
    check(rig.player.isFinished());
    check(!rig.player.isPlaying());
    check(rig.player.position() == rig.player.duration());

    rig.player.resume();
    check(!rig.player.isFinished());
    check(rig.player.position() == 0.0);
};

auto followsClock = test("AudioPlayer/positionFollowsTheClock") = []
{
    constexpr auto latency = 960;
    constexpr auto callUs = 1e6 / 120.0;

    auto rig = Rig {rate * 10};
    auto startUs = rig.nowUs;
    rig.player.resume();

    auto nextBlockUs = startUs;
    auto block = 0;
    auto previous = 0.0;

    for (auto call = 0; call < 600; ++call)
    {
        auto callTime = startUs + call * callUs;

        // Each block comes up to 3 ms late.
        while (nextBlockUs + (block * 7 % 4) * 1000.0 <= callTime)
        {
            rig.nowUs = nextBlockUs + (block * 7 % 4) * 1000.0;
            rig.render(rate, latency);
            nextBlockUs += blockUs;
            ++block;
        }

        rig.nowUs = callTime;

        auto position = rig.player.position();
        auto truth = std::max(0.0, call * callUs * 1e-6 - 0.02);

        check(position >= previous);
        check(isClose(position, truth, blockSeconds));

        // Settled, every call moves it by about the time that passed.
        if (call > 120)
            check(isClose(position - previous, callUs * 1e-6, 0.001));

        previous = position;
    }
};

auto waitsForLostDevice = test("AudioPlayer/positionWaitsForALostDevice") = []
{
    auto rig = Rig {rate * 10};
    rig.player.resume();
    rig.render();
    rig.nowUs += 3e6;

    auto stuck = rig.player.position();
    check(stuck < 0.2);

    // Back again, it plays on from where it was.
    rig.render();
    check(rig.output[0][0] == leftAt(blockSize));
    check(rig.player.position() >= stuck);
};

auto otherRates = test("AudioPlayer/otherDeviceRatesKeepTheSpeed") = []
{
    auto rig = Rig {rate * 2};
    rig.player.resume();
    rig.render(rate / 2);
    check(rig.output[0][10] == leftAt(20));
    rig.render(rate / 2);
    check(rig.output[0][0] == leftAt(blockSize * 2));

    rig.player.seek(0.0);
    rig.render(rate * 2);
    check(isClose(rig.output[0][11], 5.5));
};

auto otherLayouts = test("AudioPlayer/otherChannelCounts") = []
{
    // Left and right cancel out in this track.
    auto mono = Rig {rate, 1};
    mono.player.resume();
    mono.render();
    check(mono.output[0][100] == 0.f);

    auto quad = Rig {rate, 4};
    quad.player.resume();
    quad.render();
    check(quad.output[1][100] == rightAt(100));
    check(quad.output[2][100] == 0.f);
};

auto offsetShifts = test("AudioPlayer/syncOffsetShiftsThePosition") = []
{
    auto rig = Rig {rate * 2};
    rig.player.seek(1.0);
    rig.player.setSyncOffset(40.0);
    check(isClose(rig.player.position(), 1.04));
    rig.player.setSyncOffset(-40.0);
    check(isClose(rig.player.position(), 0.96));

    // Only what position() says moves, not the music.
    rig.player.resume();
    rig.render();
    check(rig.output[0][0] == leftAt(rate));
};

auto loadsTheTrack = test("AudioPlayer/theFilmsTrackLoads") = []
{
    auto track = Track::loadFile({AVENGER3D_ASSETS_DIR "/Audio/track.wav"});
    check(track.has_value());

    if (!track)
        return;

    check(track->sampleRate() == 48000.0);
    check(track->samples().getNumChannels() == 2);
    check(isClose(track->duration(), 196.77, 0.02));

    auto loudest = [&](int first, int count)
    {
        auto peak = 0.f;

        for (auto i = first; i < first + count; ++i)
            peak = std::max(peak, std::abs(track->samples()[0][i]));

        return peak;
    };

    // Nothing but faint noise at first, on purpose.
    check(loudest(0, rate / 3) < 0.01f);
    check(loudest(rate * 60, rate) > 0.05f);

    check(!Track::loadFile({AVENGER3D_ASSETS_DIR "/Audio/missing.wav"}));
};

// Only ever the silent output here: the build box has loudspeakers.
auto playsSilently = test("AudioPlayer/playsOnTheSilentDevice") = []
{
    auto player = MusicPlayer {countingTrack(rate * 5), AudioOutput::Silent};
    check(player.start() == MakeASound::Error::NoError);
    check(player.isPlaying());

    auto previous = 0.0;

    for (auto i = 0; i < 100; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

        auto position = player.position();
        check(position >= previous);
        previous = position;
    }

    // Wide, for a busy machine.
    check(previous > 0.5);
    check(previous < 2.0);

    player.stop();
    check(!player.isPlaying());

    auto held = player.position();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    check(player.position() == held);

    check(player.start() == MakeASound::Error::NoError);
    check(player.isPlaying());
};
