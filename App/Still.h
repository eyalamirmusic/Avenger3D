#pragma once

#include "App/FilmFrames.h"
#include "App/Preview.h"
#include "App/PreviewPictures.h"

#include <eacp/Core/App/Args.h>
#include <eacp/Core/Utils/FilePath.h>

#include <optional>

namespace Avenger
{
struct StillRequest
{
    eacp::FilePath output;

    // When this asks for no take or stage, the picture is the film's split
    // screen, in this one's size.
    PreviewRequest preview;
    FilmRequest film;

    // Film time, in seconds.
    double time = 0.0;

    // Plays the frames up to that moment at 60 a second, so that the picture
    // has the trails and noise the film would; otherwise the moment stands
    // still until it is clean.
    bool moving = false;
};

// Everything a still's command line may say but its output.
void addStillOptions(eacp::Args::Parser& cli, StillRequest& request);

// Draws stills one after another, opening no window. Each is the picture it
// would be alone, but what the ones before have built is not built again.
class StillPictures
{
public:
    // Writes a PNG. Throws std::exception, saying what is wrong; an older file
    // of that name is gone in either case. What the graphics card fails to draw
    // is drawn once more, with renderers of its own.
    void save(const StillRequest& request);

private:
    eacp::Graphics::Image draw(const StillRequest& request);
    eacp::Graphics::Image drawPreview(const StillRequest& request);

    std::optional<PreviewPictures> previews;
};

// Draws one frame into a PNG and returns the exit code.
int saveStill(const StillRequest& request);
} // namespace Avenger
