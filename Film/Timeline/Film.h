#pragma once

#include "Film/Timeline/CropWindow.h"
#include "Film/Timeline/Shot.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Avenger
{
// Identifies one uninterrupted on-screen run of a panel.
using ContinuityKey = std::uint64_t;

struct ActivePanel
{
    NormalisedRect rect;
    std::string take;

    // As authored, see Panel. crop is what zoom and pan come to.
    int quarterTurns = 0;
    bool mirror = false;
    float zoom = 1.f;
    float panX = 0.f;
    float panY = 0.f;
    CropWindow crop;

    // The panel's own opacity times its fades and the shot's.
    float opacity = 1.f;

    // The panel's other effects at this time.
    ActiveEffects effects {};

    // The same as in the previous shot when the panel plays on across the
    // boundary, new when it was cut to.
    ContinuityKey key = 0;
};

// The ordered shots of a film, and what is on screen at any time in it.
class Film
{
public:
    Film() = default;

    // validate() reports what went wrong while the shots were put together too.
    explicit Film(std::vector<Shot> shotsToUse,
                  std::vector<std::string> buildProblemsToReport = {});

    const std::vector<Shot>& shots() const { return allShots; }
    double duration() const;

    // Times outside the film give its first or last shot. The film must have one.
    const Shot& shotAt(double time) const;

    // In drawing order: later ones on top.
    std::vector<ActivePanel> activePanels(double time) const;

    // When the first shot after the one on screen starts that has a panel with a
    // new key; none when there is no such shot.
    std::optional<double> nextCutAfter(double time) const;

    // Human-readable problems, empty when the film is sound. Those that start
    // with "warning: " can still be drawn.
    std::vector<std::string> validate() const;

private:
    std::size_t shotIndexAt(double time) const;

    std::vector<Shot> allShots;
    std::vector<std::string> buildProblems;

    // One key per panel, in the order of allShots and their panels.
    std::vector<std::vector<ContinuityKey>> keys;
};
} // namespace Avenger
