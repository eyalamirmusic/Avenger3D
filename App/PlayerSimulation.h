#pragma once

#include "App/FilmFrames.h"
#include "App/PlayerView.h"

namespace Avenger
{
struct SimulationRequest
{
    FilmRequest film;
    PlaybackRequest playback;

    // Real time.
    double seconds = 0.0;
};

// Plays the film as the window does, into a picture that nobody sees and without
// sound, and prints how smoothly that went. Returns the exit code.
int simulatePlayback(const SimulationRequest& request);
} // namespace Avenger
