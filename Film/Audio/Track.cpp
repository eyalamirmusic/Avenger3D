#include "Film/Audio/Track.h"

#include <EACPModels/Files/BundledAssets.h>

#include <utility>

namespace Avenger
{
namespace
{
std::optional<Track>
    makeTrack(std::optional<MakeASound::Files::LoadedAudio> loaded)
{
    if (!loaded || loaded->sampleRate <= 0.0)
        return std::nullopt;

    return Track {std::move(loaded->audio), loaded->sampleRate};
}
} // namespace

Track::Track(MakeASound::Buffer samplesToUse, double sampleRateToUse)
    : audio(std::move(samplesToUse))
    , rate(sampleRateToUse)
{
}

std::optional<Track> Track::loadBundled()
{
    auto bytes = EACPModels::bundledAssetBytes("track.wav");

    if (!bytes)
        return std::nullopt;

    return makeTrack(MakeASound::Files::loadAudioFile(*bytes));
}

std::optional<Track> Track::loadFile(const MakeASound::FilePath& path)
{
    return makeTrack(MakeASound::Files::loadAudioFile(path));
}

double Track::duration() const
{
    return static_cast<double>(numFrames()) / rate;
}
} // namespace Avenger
