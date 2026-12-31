#include "App/PreviewPictures.h"

#include "App/Output.h"
#include "App/PictureCheck.h"
#include "App/Settling.h"

#include <EACPModelsRender/Capture/Still.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Avenger
{
using eacp::Graphics::Image;

namespace
{
int scaled(int pixels, float scale)
{
    return static_cast<int>(std::lround(static_cast<float>(pixels) * scale));
}

// The part of the picture inside the window, width by height pixels.
Image cutOut(const Image& picture, const CropWindow& window, int width, int height)
{
    auto left = scaled(picture.width(), window.centreX - window.width * 0.5f);
    auto top = scaled(picture.height(), window.centreY - window.height * 0.5f);
    auto part = Image {width, height};

    if (!picture.isValid())
        return {};

    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            part.set(x, y, picture.at(left + x, top + y));

    return part;
}

Image imageOf(const Canvas& canvas)
{
    auto bytes = canvas.toBytes();
    auto pixels = eacp::Graphics::ImageData {};
    pixels.resize(static_cast<int>(bytes.size()));
    std::copy(bytes.begin(), bytes.end(), pixels.begin());
    return {canvas.getPixelWidth(), canvas.getPixelHeight(), std::move(pixels)};
}
} // namespace

PreviewPictures::PreviewPictures(const Preview& previewToDraw)
{
    show(previewToDraw);
}

void PreviewPictures::show(const Preview& previewToDraw)
{
    preview = previewToDraw;
    window.reset();
    page.reset();

    if (preview.graphic != nullptr)
    {
        // Like a take, cropped about its middle to a picture of another shape.
        auto aspect =
            static_cast<float>(preview.width) / static_cast<float>(preview.height);
        window = preview.crop.value_or(centredCrop(aspect));
        page.emplace(*preview.graphic);
        return;
    }

    requireGpu();

    if (!view)
        view.emplace();

    view->setTake(preview.take);
    view->setCrop({});
    auto scale = EACPModels::Vec2 {1.f, 1.f};

    if (preview.crop)
    {
        auto target = cropTargetFor(*preview.crop, preview.method);
        view->setCrop(*preview.crop, preview.method);
        window = target.window;
        scale = target.scale;
    }

    EACPModels::Render::prepareOffscreen(*view,
                                         scaled(preview.width, scale.x),
                                         scaled(preview.height, scale.y));
}

void PreviewPictures::settleAt(double filmTime, bool moving)
{
    if (preview.graphic != nullptr)
        return;

    // The picture that is kept is the last of them.
    for (int framesLeft = settlingFrames - 1; framesLeft > 0; --framesLeft)
    {
        view->setFilmTime(settlingMoment(filmTime, framesLeft, moving));
        view->renderToImage(1.f);
    }
}

Image PreviewPictures::draw(double filmTime)
{
    auto picture = page ? drawGraphic(filmTime) : drawTarget(filmTime);

    if (!window)
        return picture;

    return cutOut(picture, *window, preview.width, preview.height);
}

Image PreviewPictures::drawTarget(double filmTime)
{
    view->setFilmTime(filmTime);
    auto picture = renderPicture(*view);

    // Without memory for its own targets the renderer still fills the picture.
    if (isFlat(pixelsOf(picture)))
        throw RenderFailure("the take came out in one flat colour (the graphics "
                            "card may be out of memory)");

    return picture;
}

Image PreviewPictures::drawGraphic(double filmTime)
{
    auto width = static_cast<float>(preview.width) / window->width;
    page->update(filmTime,
                 static_cast<int>(std::lround(width)),
                 static_cast<int>(std::lround(width / nativeAspect)));
    return imageOf(page->getCanvas());
}
} // namespace Avenger
