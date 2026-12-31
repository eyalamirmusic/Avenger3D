#pragma once

#include "Film/Kit/Canvas/Canvas.h"

#include <EACPModels/Common.h>

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Avenger
{
// Draws the picture for a film time, in seconds, and depends on nothing else.
// The canvas comes black and opaque, and its units are the 1280x720 design
// canvas whatever its pixels are.
using GraphicPainter = std::function<void(double filmTime, Canvas& canvas)>;

// A number that is the same for two film times only if the picture is.
using GraphicStamp = std::function<std::int64_t(double filmTime)>;

// A panel's picture that is drawn in 2D rather than filmed on a stage.
struct Graphic
{
    std::string id;
    GraphicPainter paint;

    // Empty paints it anew for every film time.
    GraphicStamp stamp = {};
};

// The graphic with this id, or null.
const Graphic* findGraphic(std::string_view id);

// Every registered id in alphabetical order, one registered twice listed twice.
EACPModels::Vector<std::string> graphicIds();

// The film time, in seconds, at which a panel of the film first shows the
// graphic; 0 when none does.
double graphicStart(std::string_view id);

// A graphic painted at one size, and again only when its picture changes.
class GraphicPage
{
public:
    explicit GraphicPage(const Graphic& graphicToPaint);

    // The whole design on that many pixels. True when it was painted anew.
    bool update(double filmTime, int pixelWidth, int pixelHeight);

    // Only after an update().
    const Canvas& getCanvas() const { return *canvas; }

private:
    bool isCurrent(double filmTime, int pixelWidth, int pixelHeight) const;

    Graphic graphic;
    std::optional<Canvas> canvas;
    double paintedTime = 0.0;
};

struct GraphicRegistration
{
    explicit GraphicRegistration(Graphic graphic);
};
} // namespace Avenger

#define AVENGER_JOIN_GRAPHIC_NAMES(a, b) a##b
#define AVENGER_UNIQUE_GRAPHIC_NAME(name, line)                                \
    AVENGER_JOIN_GRAPHIC_NAMES(name, line)

// At the bottom of the graphic's .cpp, inside namespace Avenger, with a
// GraphicPainter and, when the picture is not always moving, a GraphicStamp:
//   AVENGER_GRAPHIC("graphic/logo", paintLogo)
//   AVENGER_GRAPHIC("graphic/end-card", paintEndCard, endCardStamp)
#define AVENGER_GRAPHIC(id, ...)                                               \
    [[maybe_unused]] static const ::Avenger::GraphicRegistration               \
        AVENGER_UNIQUE_GRAPHIC_NAME(graphicRegistration, __LINE__) {           \
            ::Avenger::Graphic {id, __VA_ARGS__}};
