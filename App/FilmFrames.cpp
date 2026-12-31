#include "App/FilmFrames.h"

#include "App/ContactSheet.h"
#include "App/FilmView.h"
#include "App/Output.h"
#include "App/PanelTestFilm.h"
#include "App/PictureCheck.h"
#include "App/PreviewPictures.h"
#include "Film/Timeline/TheAvenger.h"

#include <EACPModelsRender/Capture/Still.h>

#include <eacp/Core/Utils/Console.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/Format.h>
#include <eacp/Core/Utils/Time.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <stdexcept>

namespace Avenger
{
namespace
{
PixelSize pictureSize(const FilmRequest& request)
{
    auto size = PixelSize {request.width, request.height};

    if (size.width == 0 && size.height == 0)
        size.width = 1920;

    if (size.width == 0)
        size.width = static_cast<int>(
            std::lround(static_cast<float>(size.height) * nativeAspect));

    if (size.height == 0)
        size.height = std::max(1,
                               static_cast<int>(std::lround(
                                   static_cast<float>(size.width) / nativeAspect)));

    return size;
}

void prepare(FilmView& view, const FilmRequest& request)
{
    auto size = pictureSize(request);
    EACPModels::Render::prepareOffscreen(view, size.width, size.height);
}

std::string frameName(int index)
{
    char name[32];
    std::snprintf(name, sizeof(name), "frame_%05d.png", index);
    return name;
}

int countFrames(const FrameTimes& times, double end)
{
    // Forgives an end that is a whole number of frames away but for rounding.
    auto count = static_cast<int>(
        std::ceil((end - times.from) * times.framesPerSecond - 1e-6));

    if (count <= 0)
        throw std::invalid_argument("--to has to be after --from");

    return count;
}

void makeDirectory(const eacp::FilePath& directory)
{
    if (!eacp::Files::createDirectories(directory))
        throw std::runtime_error(eacp::Strings::format(
            "could not make the folder {}", directory.str()));
}

std::string timeLabel(double seconds)
{
    char label[32];
    std::snprintf(label, sizeof(label), "%.3f", seconds);
    return label;
}

// Draws and keeps the frames one after another, going on after one that fails
// twice, unless no other can be drawn either. Throws at the end if any did.
// `name` tells a frame in what is printed.
void drawAll(int count,
             const std::function<std::string(int index)>& name,
             const std::function<eacp::Graphics::Image(int index, bool again)>& draw,
             const std::function<void(int index, const eacp::Graphics::Image&)>& keep)
{
    auto failed = 0;

    for (int index = 0; index < count; ++index)
    {
        auto picture = eacp::Graphics::Image {};

        try
        {
            picture = drawTwice(
                name(index), [&](bool again) { return draw(index, again); });
        }
        catch (const RenderFailure& failure)
        {
            ++failed;
            eacp::Console::printError(
                eacp::Strings::format("Avenger3D: {}", failure.what()));

            if (wasDeviceLost())
                throw std::runtime_error(eacp::Strings::format(
                    "stopped at frame {} of {}", index, count));

            continue;
        }

        keep(index, picture);
    }

    if (failed > 0)
        throw std::runtime_error(
            eacp::Strings::format("{} of {} frames failed", failed, count));
}

void drawTakeFrames(const TakeFramesRequest& request)
{
    auto keepsFrames = !request.directory.empty();
    auto makesSheet = !request.sheet.empty();

    if (request.preview.take.empty())
        throw std::invalid_argument("--sheet needs --take");

    if (request.times.to <= 0.0)
        throw std::invalid_argument("frames of a --take need --to");

    if (makesSheet && !request.sheet.hasExtension("png;jpg;jpeg"))
        throw std::invalid_argument("--sheet has to be a .png or a .jpg");

    auto count = countFrames(request.times, request.times.to);
    auto preview = choosePreview(request.preview);

    if (keepsFrames)
        makeDirectory(request.directory);

    auto sheet = std::optional<ContactSheet> {};

    if (makesSheet)
        sheet.emplace(count,
                      request.columns,
                      eacp::Graphics::ImageSize {preview.width, preview.height});

    auto watch = eacp::Time::Stopwatch {};
    auto pictures = std::optional<PreviewPictures> {preview};
    pictures->settleAt(request.times.from, request.moving);
    auto settlingTime = watch.elapsedMilliseconds();
    auto drawTimes = eacp::Time::Samples {};

    auto name = [&](int index)
    {
        return keepsFrames ? (request.directory / frameName(index)).str()
                           : "the frame at " + timeLabel(request.times.at(index));
    };

    auto draw = [&](int index, bool again)
    {
        auto time = request.times.at(index);

        // A frame that fails must not leave an old one to be taken for it.
        if (keepsFrames)
            eacp::Files::removeFile(request.directory / frameName(index));

        if (again)
        {
            pictures.reset();
            pictures.emplace(preview);
            pictures->settleAt(time, request.moving);
        }

        watch.restart();
        auto picture = pictures->draw(time);
        drawTimes.add(watch.elapsedMilliseconds());
        return picture;
    };

    // Throws when a frame is missing, so there is never a sheet with a gap.
    drawAll(count,
            name,
            draw,
            [&](int index, const eacp::Graphics::Image& picture)
            {
                if (keepsFrames)
                    savePicture(picture, request.directory / frameName(index));

                if (sheet)
                    sheet->add(picture, timeLabel(request.times.at(index)));
            });

    if (sheet)
        savePicture(sheet->getImage(), request.sheet);

    eacp::Console::print(eacp::Strings::format(
        "Avenger3D: frames: {}\nAvenger3D: building and settling: {} ms",
        drawTimes.describe(),
        std::lround(settlingTime)));
}

void drawFrames(const FilmFramesRequest& request)
{
    const auto& film = filmFor(request.film);
    auto assumed = assumedTakeFor(request.film);
    auto end = request.times.to > 0.0 ? request.times.to : film.duration();
    auto count = countFrames(request.times, end);
    makeDirectory(request.directory);
    auto view = std::optional<FilmView> {};
    auto drawTimes = eacp::Time::Samples {};
    auto preparingTimes = eacp::Time::Samples {};
    auto settlingTimes = eacp::Time::Samples {};

    auto path = [&](int index) { return request.directory / frameName(index); };
    auto draw = [&](int index, bool again)
    {
        auto time = request.times.at(index);
        eacp::Files::removeFile(path(index));

        // Also gives back the memory of the panels that failed.
        if (again)
            view.reset();

        if (!view)
        {
            requireGpu();
            view.emplace(film, assumed);
            prepare(*view, request.film);
        }

        auto watch = eacp::Time::Stopwatch {};

        if (view->settleAt(time))
            settlingTimes.add(watch.elapsedMilliseconds());

        watch.restart();
        auto picture = request.prepare ? view->drawFrameAndPrepare(time)
                                       : view->drawFrame(time);
        (view->isPreparing() ? preparingTimes : drawTimes)
            .add(watch.elapsedMilliseconds());
        return picture;
    };

    drawAll(count,
            [&](int index) { return path(index).str(); },
            draw,
            [&](int index, const eacp::Graphics::Image& picture)
            { savePicture(picture, path(index)); });

    eacp::Console::print(
        eacp::Strings::format("Avenger3D: frames: {}\nAvenger3D: settling cuts: {}",
                              drawTimes.describe(),
                              settlingTimes.describe()));

    if (request.prepare)
        eacp::Console::print(eacp::Strings::format(
            "Avenger3D: frames that also prepared: {}", preparingTimes.describe()));
}
} // namespace

const Film& filmFor(const FilmRequest& request)
{
    return request.testPanels ? panelTestFilm() : theAvenger();
}

std::optional<Take> assumedTakeFor(const FilmRequest& request)
{
    if (request.assumedTake.empty())
        return {};

    return registeredTake(request.assumedTake);
}

eacp::Graphics::Image
    drawFilmStill(const FilmRequest& request, double time, bool moving)
{
    auto assumed = assumedTakeFor(request);
    requireGpu();
    auto view = FilmView {filmFor(request), assumed};
    prepare(view, request);
    view.settleAt(time, moving);
    return view.drawFrame(time);
}

int saveFilmFrames(const FilmFramesRequest& request)
{
    return exitCodeOf([&request] { drawFrames(request); });
}

int saveTakeFrames(const TakeFramesRequest& request)
{
    // An old sheet must not be there to be taken for the new one.
    if (!request.sheet.empty())
        eacp::Files::removeFile(request.sheet);

    return exitCodeOf([&request] { drawTakeFrames(request); });
}
} // namespace Avenger
