#pragma once

#include "App/Compositor.h"

#include <eacp/GPU/GPU.h>
#include <eacp/Graphics/Graphics.h>

#include <optional>

namespace Avenger
{
// The film's split screen off-screen, drawing the frames it is asked for.
// PlayerView is the one that plays.
class FilmView final : public eacp::GPU::GPUView
{
public:
    // The film has to outlive the view.
    explicit FilmView(const Film& filmToShow,
                      const std::optional<Take>& assumedTake = {});

    // Off-screen, for a view sized with prepareOffscreen: readies the panels that
    // are cut to at that time, standing still at it, or when moving, playing up
    // to it at 60 frames a second. False when there were none.
    bool settleAt(double filmTimeToSettle, bool moving = false);

    // The frame at that time, which is noisy where panels have not settled.
    // Throws RenderFailure when the graphics card did not draw it or a panel.
    eacp::Graphics::Image drawFrame(double filmTimeToDraw);

    // The same, and in the same GPU frame some work ahead for the next cut.
    // isPreparing() then says whether any of that is left.
    eacp::Graphics::Image drawFrameAndPrepare(double filmTimeToDraw);
    bool isPreparing() const { return preparing; }

    void render(eacp::GPU::Frame& frame) override;

private:
    const Film& film;
    Compositor compositor;

    // Set while settling: the time that the new panels' takes are at.
    std::optional<double> settlingTime;

    // Set while drawing a frame that also prepares for this cut.
    std::optional<double> cutAhead;
    bool preparing = false;
};
} // namespace Avenger
