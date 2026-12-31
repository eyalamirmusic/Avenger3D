#include "App/FilmView.h"

#include "App/Output.h"
#include "App/PictureCheck.h"
#include "App/Settling.h"

#include <eacp/Core/Utils/Format.h>

namespace Avenger
{
FilmView::FilmView(const Film& filmToShow, const std::optional<Take>& assumedTake)
    : film(filmToShow)
    , compositor(filmToShow)
{
    // The panels' renderers antialias in their own targets.
    setSampleCount(1);

    if (assumedTake)
        compositor.setAssumedTake(*assumedTake);
}

bool FilmView::settleAt(double filmTimeToSettle, bool moving)
{
    if (!compositor.moveTo(filmTimeToSettle))
        return false;

    // The frame that is kept is the last of them.
    for (int framesLeft = settlingFrames - 1; framesLeft > 0; --framesLeft)
    {
        settlingTime = settlingMoment(filmTimeToSettle, framesLeft, moving);
        renderToImage(1.f);
    }

    settlingTime.reset();
    return true;
}

eacp::Graphics::Image FilmView::drawFrame(double filmTimeToDraw)
{
    compositor.moveTo(filmTimeToDraw);
    auto picture = renderPicture(*this);

    // A black frame may be a fade, or panels that were never drawn.
    auto undrawn = compositor.findUndrawnPanel(isFlat(pixelsOf(picture)));

    if (!undrawn.empty())
        throw RenderFailure(eacp::Strings::format(
            "the panel of {} was not drawn (the graphics card may be out of "
            "memory)",
            undrawn));

    return picture;
}

eacp::Graphics::Image FilmView::drawFrameAndPrepare(double filmTimeToDraw)
{
    cutAhead = film.nextCutAfter(filmTimeToDraw);
    preparing = false;
    auto picture = drawFrame(filmTimeToDraw);
    cutAhead.reset();
    return picture;
}

void FilmView::render(eacp::GPU::Frame& frame)
{
    if (settlingTime)
    {
        compositor.settle(frame, *settlingTime);
        return;
    }

    if (cutAhead)
        preparing = compositor.prepare(frame, *cutAhead);

    compositor.render(frame);
}
} // namespace Avenger
