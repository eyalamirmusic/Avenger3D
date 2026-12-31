#include "App/SceneView.h"

#include "App/Preview.h"

namespace Avenger
{
SceneView::SceneView()
{
    // The renderer antialiases in its own target.
    setSampleCount(1);

    if (const auto* take = findTake(defaultTake))
        setTake(*take);
}

bool SceneView::setTake(const Take& take)
{
    return renderer.setTake(take);
}

void SceneView::setFilmTime(double seconds)
{
    filmTime = seconds;
}

void SceneView::setCrop(const std::optional<CropWindow>& window, CropMethod method)
{
    crop = window;
    cropMethod = method;
}

void SceneView::render(eacp::GPU::Frame& frame)
{
    if (crop)
        renderer.render(frame, filmTime, *crop, cropMethod);
    else
        renderer.render(frame, filmTime);
}
} // namespace Avenger
