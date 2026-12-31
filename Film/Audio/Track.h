#pragma once

#include <EACPModels/Common.h>
#include <MakeASound/Files/AudioFileLoading.h>

#include <cstdint>
#include <optional>

namespace Avenger
{
// A piece of music, decoded and held in memory.
class Track
{
public:
    Track(MakeASound::Buffer samplesToUse, double sampleRateToUse);

    // The film's own music, which the app carries inside itself. Empty in a
    // program that bundles no assets, such as the tests.
    static std::optional<Track> loadBundled();

    // Empty when there is no audio to decode.
    static std::optional<Track> loadFile(const MakeASound::FilePath& path);

    const MakeASound::Buffer& samples() const { return audio; }
    double sampleRate() const { return rate; }
    std::int64_t numFrames() const { return audio.getNumSamples(); }

    // Seconds.
    double duration() const;

private:
    MakeASound::Buffer audio;
    double rate = 0.0;
};
} // namespace Avenger
