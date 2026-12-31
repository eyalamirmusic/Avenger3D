#include "App/PlayerMusic.h"

#include <eacp/Core/Utils/Console.h>

#include <cmath>
#include <string>

namespace Avenger
{
namespace
{
constexpr auto silenceRate = 8000.0;

Track loadMusic(double silenceDuration)
{
    if (auto track = Track::loadBundled())
        return std::move(*track);

    eacp::Console::printError(
        "Avenger3D: the music is missing from the app, playing without it");
    auto frames = static_cast<int>(std::ceil(silenceDuration * silenceRate));
    return {MakeASound::Buffer {1, frames}, silenceRate};
}
} // namespace

PlayerMusic::PlayerMusic(double filmDuration,
                         AudioOutput output,
                         double syncOffsetMilliseconds)
    : silenceDuration(filmDuration)
    , syncOffset(syncOffsetMilliseconds)
{
    open(output);
}

void PlayerMusic::open(AudioOutput output)
{
    music.emplace(loadMusic(silenceDuration), output);
    music->setSyncOffset(syncOffset);
}

void PlayerMusic::seek(double filmTime)
{
    music->seek(filmTime - syncOffset * 0.001);
}

void PlayerMusic::play()
{
    auto error = music->start();

    if (error == MakeASound::Error::NoError)
        return;

    eacp::Console::printError("Avenger3D: no sound: "
                              + std::string {MakeASound::getErrorMessage(error)});

    auto position = music->position();
    open(AudioOutput::Silent);
    seek(position);
    music->start();
}
} // namespace Avenger
