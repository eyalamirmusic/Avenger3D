#pragma once

#include "App/Preview.h"
#include "App/SceneView.h"

#include <optional>

namespace Avenger
{
// Draws a preview off-screen, a picture for each film time it is asked for.
class PreviewPictures
{
public:
    PreviewPictures() = default;
    explicit PreviewPictures(const Preview& previewToDraw);

    // Another preview, or the same afresh: nothing of the pictures before is in
    // the next. Its takes share one renderer, whose first frame is slow. Throws
    // std::runtime_error when it takes a GPU and there is none.
    void show(const Preview& previewToDraw);

    // Readies a take for its first picture at that time, standing still at it,
    // or when moving, playing up to it at 60 frames a second.
    void settleAt(double filmTime, bool moving = false);

    // Follows on from the picture before, as in playback. A take that has not
    // settled is noisy. Throws RenderFailure when the graphics card did not draw
    // it, which for a take is also a picture of one flat colour.
    eacp::Graphics::Image draw(double filmTime);

private:
    eacp::Graphics::Image drawTarget(double filmTime);
    eacp::Graphics::Image drawGraphic(double filmTime);

    Preview preview;

    // For takes, kept from one to the next, and for the graphic if it is one.
    std::optional<SceneView> view;
    std::optional<GraphicPage> page;

    // The part of what is drawn that the picture shows; empty for all of it.
    std::optional<CropWindow> window;
};
} // namespace Avenger
