#include "Film/Graphics/Graphic.h"

#include "Film/Timeline/Shot.h"
#include "Film/Timeline/TheAvenger.h"

#include <algorithm>
#include <utility>

namespace Avenger
{
using EACPModels::Vector;

namespace
{
Vector<Graphic>& graphics()
{
    static auto registered = Vector<Graphic> {};
    return registered;
}
} // namespace

const Graphic* findGraphic(std::string_view id)
{
    for (const auto& graphic: graphics())
        if (graphic.id == id)
            return &graphic;

    return nullptr;
}

Vector<std::string> graphicIds()
{
    auto ids = Vector<std::string> {};

    for (const auto& graphic: graphics())
        ids.add(graphic.id);

    std::sort(ids.begin(), ids.end());
    return ids;
}

double graphicStart(std::string_view id)
{
    for (const auto& shot: theAvenger().shots())
        for (const auto& panel: shot.panels)
            if (panel.take == id)
                return shot.start;

    return 0.0;
}

GraphicPage::GraphicPage(const Graphic& graphicToPaint)
    : graphic(graphicToPaint)
{
}

bool GraphicPage::isCurrent(double filmTime, int pixelWidth, int pixelHeight) const
{
    if (!canvas || canvas->getPixelWidth() != pixelWidth
        || canvas->getPixelHeight() != pixelHeight)
        return false;

    return filmTime == paintedTime
           || (graphic.stamp
               && graphic.stamp(filmTime) == graphic.stamp(paintedTime));
}

bool GraphicPage::update(double filmTime, int pixelWidth, int pixelHeight)
{
    if (isCurrent(filmTime, pixelWidth, pixelHeight))
        return false;

    canvas.emplace(
        pixelWidth, pixelHeight, static_cast<float>(pixelWidth) / canvasWidth);
    canvas->clear({0.f, 0.f, 0.f, 1.f});
    graphic.paint(filmTime, *canvas);
    paintedTime = filmTime;
    return true;
}

GraphicRegistration::GraphicRegistration(Graphic graphic)
{
    graphics().add(std::move(graphic));
}
} // namespace Avenger
