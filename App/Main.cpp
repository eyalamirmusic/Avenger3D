#include "App/FilmFrames.h"
#include "App/Output.h"
#include "App/PlayerSimulation.h"
#include "App/PlayerView.h"
#include "App/Still.h"
#include "App/StillList.h"

#include <eacp/Core/App/Args.h>
#include <eacp/Core/Utils/Console.h>

#include <functional>

namespace
{
constexpr auto description =
    "A music video, remade in 3D. Without --list, --still, --stills, "
    "--film or --simulate-playback it plays in a window. Keys: space pauses; left "
    "and right seek 5 seconds; up and down go to the next and previous cut; R "
    "starts again; F is full screen; Escape or Q quits.";

int playInWindow(const Avenger::FilmRequest& request,
                 const Avenger::PlaybackRequest& playback)
{
    auto options = eacp::Graphics::WindowOptions {.title = "Avenger 3D",
                                                  .width = 1280,
                                                  .height = 720,
                                                  .minWidth = 480,
                                                  .minHeight = 270,
                                                  .backgroundColor =
                                                      eacp::Graphics::Color::black()};
    auto assumed = std::optional<Avenger::Take> {};

    if (auto code = Avenger::exitCodeOf([&]
                                        { assumed = assumedTakeFor(request); }))
        return code;

    return eacp::Graphics::runWindowedApp<Avenger::PlayerView>(
        options, std::cref(filmFor(request)), assumed, playback);
}
} // namespace

int main(int argc, char** argv)
{
    auto still = Avenger::StillRequest {};
    auto& preview = still.preview;
    auto stillList = eacp::FilePath {};
    auto frames = Avenger::FilmFramesRequest {};
    auto& film = frames.film;
    auto takeFrames = Avenger::TakeFramesRequest {};
    auto simulation = Avenger::SimulationRequest {};
    auto& playback = simulation.playback;
    auto mute = false;
    auto list = false;

    auto cli = eacp::Args::Parser {"Avenger3D", description};
    cli.flag("--mute", mute, "play the film without sound");
    cli.option("--start", playback.player.start, "film time to play from, in seconds")
        .atLeast(0.0);
    cli.option("--sync-offset",
               playback.syncOffset,
               "milliseconds that the picture runs ahead of the music; negative "
               "when it should run behind");
    cli.flag("--loop",
             playback.player.loop,
             "start again at the end, instead of holding the last frame");
    cli.flag("--fullscreen", playback.fullScreen, "start in full screen");
    cli.option("--simulate-playback",
               simulation.seconds,
               "for testing: play this many seconds from --start with no window "
               "and no sound, print how smoothly it went, and exit")
        .atLeast(0.1);
    cli.flag("--list", list, "print every stage, take and graphic, and exit");
    cli.option("--still",
               still.output,
               "draw one frame into this PNG, with no window, and exit: the "
               "film's split screen, or what --take or --stage names");
    cli.option("--stills",
               stillList,
               "draw many stills in one run, sharing what they need, and exit: a "
               "text file with one a line, its PNG and then the options that "
               "--still would take");
    cli.option("--film",
               frames.directory,
               "draw the split screen, or what --take names alone, into numbered "
               "PNGs in this folder, and exit");
    cli.option("--from", frames.times.from, "film time of the first --film frame")
        .atLeast(0.0);
    cli.option("--to",
               frames.times.to,
               "film time to stop before, for --film (0 is the film's end; a "
               "--take needs it)")
        .atLeast(0.0);
    cli.option("--fps", frames.times.framesPerSecond, "frames a second, for --film")
        .atLeast(0.01);
    cli.option("--sheet",
               takeFrames.sheet,
               "draw the frames of --film with --take into this one PNG or JPEG, "
               "labelled with their times; without --film, only that");
    cli.option("--columns", takeFrames.columns, "frames in a row of the --sheet")
        .atLeast(1)
        .atMost(40);
    cli.flag("--prepare",
             frames.prepare,
             "prepare for each cut during the --film frames before it, as live "
             "playback does, not at the cut");
    Avenger::addStillOptions(cli, still);

    if (auto code = cli.exitCodeFor(cli.parse(argc, argv)))
        return *code;

    if (list)
    {
        eacp::Console::print(Avenger::describeRegistry());
        return 0;
    }

    if (!stillList.empty())
        return Avenger::saveStills(stillList, still);

    film = still.film;
    film.width = preview.width;
    film.height = preview.height;

    auto isFilm = !frames.directory.empty();

    if (!takeFrames.sheet.empty() || (isFilm && !preview.take.empty()))
    {
        takeFrames.preview = preview;
        takeFrames.times = frames.times;
        takeFrames.moving = still.moving;
        takeFrames.directory = frames.directory;
        return Avenger::saveTakeFrames(takeFrames);
    }

    if (isFilm)
        return Avenger::saveFilmFrames(frames);

    if (!still.output.empty())
        return Avenger::saveStill(still);

    if (simulation.seconds > 0.0)
    {
        simulation.film = film;
        return Avenger::simulatePlayback(simulation);
    }

    if (mute)
        playback.output = Avenger::AudioOutput::Silent;

    return playInWindow(film, playback);
}
