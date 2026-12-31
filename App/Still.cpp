#include "App/Still.h"

#include "App/Output.h"
#include "App/PictureCheck.h"

#include <eacp/Core/Utils/Files.h>

namespace Avenger
{
void addStillOptions(eacp::Args::Parser& cli, StillRequest& request)
{
    auto& preview = request.preview;

    cli.option("--time", request.time, "the still's film time in seconds")
        .atLeast(0.0);
    cli.flag("--moving",
             request.moving,
             "play up to --time, or to --from with --take, instead of standing "
             "still at it, trails and all");
    cli.option("--assume-take",
               request.film.assumedTake,
               "the take that split screen panels show while theirs is missing");
    cli.flag("--test-panels",
             request.film.testPanels,
             "show a 2 s chart of turned, mirrored and cropped panels, not the film");
    cli.option("--take", preview.take, "the take or graphic to show alone");
    cli.option("--stage",
               preview.stage,
               "the stage the still shows, through a free camera");
    cli.option("--eye", preview.eye, "where the free camera is, in metres")
        .hint("<x,y,z>");
    cli.option("--target", preview.target, "what the free camera looks at")
        .hint("<x,y,z>");
    cli.option("--fov",
               preview.fieldOfView,
               "the free camera's vertical field of view over 16:9, in degrees")
        .atLeast(1.f)
        .atMost(150.f);
    cli.option("--crop",
               preview.crop,
               "a window of the 16:9 frame, 0 to 1 from its top left corner")
        .hint("<cx,cy,w,h>");
    cli.flag("--reaim",
             preview.reaim,
             "draw --crop by turning the camera, which is only close to it");
    cli.option("--width",
               preview.width,
               "the picture's width (1920; a crop's longer side is 1080)")
        .atLeast(1);
    cli.option("--height", preview.height, "the picture's height").atLeast(1);
}

void StillPictures::save(const StillRequest& request)
{
    // Gone even when the request turns out to be wrong.
    eacp::Files::removeFile(request.output);

    auto picture = drawTwice(request.output.str(),
                             [&](bool again)
                             {
                                 // Gives back the memory of the renderer, too.
                                 if (again)
                                     previews.reset();

                                 return draw(request);
                             });
    savePicture(picture, request.output);
}

eacp::Graphics::Image StillPictures::draw(const StillRequest& request)
{
    if (!request.preview.isEmpty())
        return drawPreview(request);

    auto film = request.film;
    film.width = request.preview.width;
    film.height = request.preview.height;
    return drawFilmStill(film, request.time, request.moving);
}

eacp::Graphics::Image StillPictures::drawPreview(const StillRequest& request)
{
    if (!previews)
        previews.emplace();

    previews->show(choosePreview(request.preview));
    previews->settleAt(request.time, request.moving);
    return previews->draw(request.time);
}

int saveStill(const StillRequest& request)
{
    return exitCodeOf([&request] { StillPictures {}.save(request); });
}
} // namespace Avenger
