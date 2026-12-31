#pragma once

#include "App/Preview.h"
#include "Film/Core/Take.h"
#include "Film/Timeline/Film.h"

#include <eacp/Core/Utils/FilePath.h>
#include <eacp/Graphics/Graphics.h>

#include <optional>
#include <string>

namespace Avenger
{
// How to draw the split screen.
struct FilmRequest
{
    // Shown by panels whose own take does not exist yet; empty for flat
    // rectangles.
    std::string assumedTake;

    // The panel test film instead of the music video.
    bool testPanels = false;

    // In pixels; 0 follows from the other side, or is 1920 by 1080.
    int width = 0;
    int height = 0;
};

// The frame times of a sequence: film time in seconds, the end not included.
struct FrameTimes
{
    double at(int index) const { return from + index / framesPerSecond; }

    double from = 0.0;

    // 0 is the end of the film.
    double to = 0.0;
    double framesPerSecond = 25.0;
};

struct FilmFramesRequest
{
    // Made when it is not there.
    eacp::FilePath directory;
    FilmRequest film;
    FrameTimes times;

    // Prepares for each cut during the frames before it, as live playback does.
    // Panels that are not ready by then still settle at the cut.
    bool prepare = false;
};

// Frames of one take or graphic alone, on screen in the film or not.
struct TakeFramesRequest
{
    PreviewRequest preview;

    // The end has to be given.
    FrameTimes times;

    // Settles the first frame by playing up to it, not by standing still.
    bool moving = false;

    // Where the numbered frames go, and one picture of them all, a PNG or a
    // JPEG. Either may be empty.
    eacp::FilePath directory;
    eacp::FilePath sheet;
    int columns = 4;
};

const Film& filmFor(const FilmRequest& request);

// Throws std::invalid_argument for an id that does not exist.
std::optional<Take> assumedTakeFor(const FilmRequest& request);

// The split screen at a film time in seconds, settled: standing still at it, or
// when moving, by playing up to it. Opens no window; throws std::exception.
eacp::Graphics::Image
    drawFilmStill(const FilmRequest& request, double time, bool moving);

// These open no window and return the exit code.

// Writes frame_00000.png and on, counted from the first frame drawn, and prints
// how long the frames took.
int saveFilmFrames(const FilmFramesRequest& request);

// The same for one take, which settles once, before its first frame.
int saveTakeFrames(const TakeFramesRequest& request);
} // namespace Avenger
