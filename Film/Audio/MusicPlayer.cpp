#include "Film/Audio/MusicPlayer.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Avenger
{
namespace
{
constexpr auto microseconds = 1e6;

// How far position() runs on without a new block before it waits for one: the
// device has been lost, or has not caught up.
constexpr auto longestGapSeconds = 0.1;

// Blocks arrive unevenly but are played evenly, so their times are smoothed:
// each corrects the prediction by this much, unless it is off by a real jump.
constexpr auto timeCorrection = 0.1;
constexpr auto jumpUs = 50000.0;

float sampleAt(const MakeASound::Buffer& samples, int channel, double frame)
{
    auto last = samples.getNumSamples() - 1;
    auto first = std::floor(frame);

    if (first < 0.0 || first > last)
        return 0.f;

    auto index = static_cast<int>(first);
    auto fraction = static_cast<float>(frame - first);
    auto* source = samples.getChannelPointer(channel);
    auto next = index < last ? source[index + 1] : 0.f;

    return source[index] + fraction * (next - source[index]);
}
} // namespace

MusicPlayer::MusicPlayer(Track trackToPlay,
                         AudioOutput outputToUse,
                         SteadyClock clockToUse)
    : track(std::move(trackToPlay))
    , outputKind(outputToUse)
    , clock(std::move(clockToUse))
{
}

MusicPlayer::~MusicPlayer()
{
    if (manager)
        manager->stop();
}

MakeASound::Error MusicPlayer::start()
{
    if (!manager)
    {
        manager.emplace();

        if (outputKind == AudioOutput::Silent)
        {
            auto error = manager->setBackend(MakeASound::Backend::Null);

            // Never fall back to a device that can be heard.
            if (error != MakeASound::Error::NoError)
            {
                manager.reset();
                return error;
            }
        }
    }

    if (!manager->isRunning())
    {
        auto config = manager->getDefaultOutputConfig();
        config.sampleRate = static_cast<int>(std::lround(track.sampleRate()));

        auto error = manager->start(config,
                                    [this](MakeASound::AudioCallbackInfo& info)
                                    {
                                        auto output = info.getOutput();
                                        render(
                                            output, info.sampleRate, info.latency);
                                    });

        if (error != MakeASound::Error::NoError)
        {
            pause();
            return error;
        }
    }

    resume();
    return MakeASound::Error::NoError;
}

void MusicPlayer::stop()
{
    pause();

    if (manager)
        manager->stop();
}

void MusicPlayer::pause()
{
    updateHeard();

    if (wanted.playing)
        send(false);
}

void MusicPlayer::resume()
{
    updateHeard();

    if (wanted.playing)
        return;

    if (finished)
        seek(0.0);

    send(true);
}

void MusicPlayer::seek(double seconds)
{
    updateHeard();

    auto target = std::round(seconds * track.sampleRate());
    heard = std::clamp(target / track.sampleRate(), 0.0, duration());
    finished = false;
    send(wanted.playing != 0);
}

bool MusicPlayer::isPlaying()
{
    updateHeard();
    return wanted.playing != 0;
}

bool MusicPlayer::isFinished()
{
    updateHeard();
    return finished;
}

double MusicPlayer::position()
{
    updateHeard();

    if (finished)
        return duration();

    return std::clamp(heard + syncOffset, 0.0, duration());
}

void MusicPlayer::send(bool shouldPlay)
{
    ++wanted.id;
    wanted.frame = std::round(heard * track.sampleRate());
    wanted.playing = shouldPlay ? 1 : 0;
    commands.write(wanted);
}

void MusicPlayer::updateHeard()
{
    if (!wanted.playing)
        return;

    auto anchor = anchors.tryRead();

    // Written in nanoseconds, so this is over at once.
    while (!anchor)
        anchor = anchors.tryRead();

    // The audio thread has yet to act on the last command.
    if (anchor->commandId != wanted.id)
        return;

    auto elapsed =
        (static_cast<double>(clock()) - anchor->clockUs) / microseconds;
    auto now = anchor->seconds - anchor->latencySeconds
               + std::min(elapsed, longestGapSeconds);

    heard = std::max(heard, std::min(now, duration()));

    if (heard >= duration())
    {
        finished = true;
        send(false);
    }
}

void MusicPlayer::takeCommand()
{
    // Caught halfway through a change, it is taken one block later.
    auto command = commands.tryRead();

    if (!command || command->id == current.id)
        return;

    current = *command;
    frame = current.frame;
    nextBlockUs.reset();
}

double MusicPlayer::timeOfBlock(double blockUs)
{
    auto now = static_cast<double>(clock());
    auto time = now;

    if (nextBlockUs && std::abs(now - *nextBlockUs) < jumpUs)
        time = *nextBlockUs + (now - *nextBlockUs) * timeCorrection;

    nextBlockUs = time + blockUs;
    return time;
}

void MusicPlayer::fill(MakeASound::Buffer& output, double step) const
{
    const auto& samples = track.samples();
    auto trackChannels = samples.getNumChannels();

    // A mono output gets the whole mix, not its left side.
    if (output.getNumChannels() == 1 && trackChannels > 1)
    {
        for (auto i = 0; i < output.getNumSamples(); ++i)
        {
            auto sum = 0.f;

            for (auto channel = 0; channel < trackChannels; ++channel)
                sum += sampleAt(samples, channel, frame + i * step);

            output[0][i] = sum / static_cast<float>(trackChannels);
        }

        return;
    }

    auto channels = std::min(output.getNumChannels(), trackChannels);

    for (auto channel = 0; channel < channels; ++channel)
        for (auto i = 0; i < output.getNumSamples(); ++i)
            output[channel][i] = sampleAt(samples, channel, frame + i * step);
}

void MusicPlayer::render(MakeASound::Buffer& output,
                         int sampleRate,
                         int latencyFrames)
{
    output.clear();
    takeCommand();

    if (!current.playing || sampleRate <= 0 || output.getNumSamples() <= 0)
        return;

    auto rate = static_cast<double>(sampleRate);
    auto step = track.sampleRate() / rate;
    auto time = timeOfBlock(output.getNumSamples() * microseconds / rate);

    fill(output, step);

    anchors.write({.commandId = current.id,
                   .seconds = frame / track.sampleRate(),
                   .clockUs = time,
                   .latencySeconds = latencyFrames / rate});

    frame += output.getNumSamples() * step;
}
} // namespace Avenger
