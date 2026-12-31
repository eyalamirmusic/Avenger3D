#pragma once

#include "App/Player.h"
#include "Film/Audio/MusicPlayer.h"

#include <optional>

namespace Avenger
{
// The film's music as the film's clock. Without the track, or an output that can
// be opened, it keeps time silently and says so on the console.
class PlayerMusic final : public PlaybackClock
{
public:
    // The film's duration is for silence in place of a missing track. Above 0,
    // the offset runs the picture ahead of the music.
    PlayerMusic(double filmDuration,
                AudioOutput output,
                double syncOffsetMilliseconds);

    void play() override;
    void pause() override { music->pause(); }
    void seek(double filmTime) override;
    double position() override { return music->position(); }
    bool isFinished() override { return music->isFinished(); }
    double duration() const override { return music->duration(); }

private:
    void open(AudioOutput output);

    double silenceDuration = 0.0;
    double syncOffset = 0.0;
    std::optional<MusicPlayer> music;
};
} // namespace Avenger
