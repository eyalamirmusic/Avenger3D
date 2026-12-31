#pragma once

#include "App/PanelPainter.h"
#include "Film/Core/TakeRenderer.h"
#include "Film/Graphics/Graphic.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Avenger
{
// Draws a film's split screen. For every frame: moveTo(), settle() as often as
// wanted when that says so, then render(), once.
class Compositor
{
public:
    // The film has to outlive it. For live playback the takes are drawn faster
    // and settle in fewer draws, and the renderers of panels that are over are
    // used again: a new one's first draw takes up to half a second.
    explicit Compositor(const Film& filmToDraw,
                        RenderQuality qualityToUse = RenderQuality::Final);

    // For live playback, before it starts: makes a spare renderer for one of
    // these panels a call, until it returns false.
    void reserve(std::vector<ActivePanel> panelsToReserve);
    bool makeReserve(eacp::GPU::Frame& frame);

    // Shown by every panel whose own take does not exist. Without one they are
    // flat, dark rectangles.
    void setAssumedTake(const Take& take);

    // Chooses the panels to draw. Those that play on keep their history; a jump
    // of more than half a second, or backwards, cuts them all. True when some
    // panel was cut to and has not been rendered yet, so that its first frame
    // would be noisy.
    bool moveTo(double filmTime);

    // Draws those panels alone, off-screen, with their takes at a time of their
    // own, to build up the history of their first frame.
    void settle(eacp::GPU::Frame& frame, double takeTime);

    // Does a little of the work for the panels that a film time ahead will have
    // and the current one has not, so that their first frame there is a settled
    // one. Call it once a frame, before render(), with the same time until no
    // work remains, which it returns, such as Film::nextCutAfter(); then a later
    // time can be next.
    //
    // A call makes one panel, or draws one for the first time, or draws up to
    // `mostDraws` of them once more; nothing of it shows. So n panels of takes
    // need 2 n + 47 n / mostDraws calls. moveTo() uses what is there when it
    // reaches the time; a jump elsewhere throws it away.
    bool prepare(eacp::GPU::Frame& frame, double timeAhead, int mostDraws = 2);

    // Fills the frame, or the texture it is redirected to.
    void render(eacp::GPU::Frame& frame);

    // After the frame that render() filled is over: the first panel that the
    // graphics card failed to draw, by its take's id, or empty. Reads back each
    // take the first time it is shown, or all of them when asked, which waits
    // for the GPU: for offline frames.
    std::string findUndrawnPanel(bool readAll);

private:
    // What one continuity key shows for as long as it lives: a take, a graphic,
    // or neither.
    struct Screen
    {
        bool needsSettling() const { return hasTake && !rendered; }

        std::unique_ptr<TakeRenderer> renderer;
        bool hasTake = false;

        // The film time it is prepared for.
        double neededAt = 0.0;

        // Has a history: was shown, or prepared to the end.
        bool rendered = false;
        int preparingDraws = 0;

        // findUndrawnPanel() has seen a picture in it.
        bool wasSeen = false;

        std::optional<GraphicPage> page;

        // As they were at first: they may be a pixel or two off after a shot
        // boundary, and a target of another size would lose the history.
        CropWindow crop;
        PanelTarget target;
        PixelRect canvas;
        std::optional<eacp::GPU::Texture> texture;
    };

    using Screens = std::map<ContinuityKey, std::unique_ptr<Screen>>;

    // A renderer whose panel is over, with its shaders, and with targets that fit
    // another panel of the same size.
    struct Spare
    {
        PixelSize size;
        std::unique_ptr<TakeRenderer> renderer;
    };

    const Take* takeFor(const ActivePanel& panel) const;
    PanelTarget targetFor(const ActivePanel& panel, const PixelRect& canvas) const;
    std::unique_ptr<TakeRenderer> rendererFor(const Take& take,
                                              const PixelSize& size);
    std::unique_ptr<Screen> makeScreen(const ActivePanel& panel,
                                       const PixelRect& canvas);
    std::unique_ptr<Screen> takeUpcoming(ContinuityKey key);
    void retire(Screen& screen);

    template <typename IsOver>
    void retireFrom(Screens& from, IsOver isOver);

    int settlingDraws() const;
    void drawAhead(eacp::GPU::Frame& frame, const ActivePanel& panel);
    void paint(eacp::GPU::Frame& frame,
               const ActivePanel& panel,
               Screen& screen,
               double takeTime);
    void draw(eacp::GPU::Frame& frame,
              const ActivePanel& panel,
              Screen& screen,
              double takeTime);

    const Film& film;
    RenderQuality quality;
    std::optional<Take> assumedTake;
    std::vector<ActivePanel> panels;
    Screens screens;

    // Prepared for later, by the keys they will have.
    Screens upcoming;

    std::vector<Spare> spares;
    std::vector<ActivePanel> toReserve;

    // Of the last frame drawn.
    PixelRect lastCanvas;
    std::optional<double> time;
    PanelPainter painter;
};
} // namespace Avenger
