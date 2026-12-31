#include "Film/Timeline/FilmBuilder.h"

#include <algorithm>
#include <utility>

namespace Avenger
{
namespace
{
std::string addressOf(int number, int part)
{
    return "shot " + std::to_string(number) + " part " + std::to_string(part);
}
} // namespace

ShotBuilder&
    ShotBuilder::panel(PanelRect rect, std::string take, PanelOptions options)
{
    shot.panels.push_back({.rect = rect,
                           .take = std::move(take),
                           .quarterTurns = options.quarterTurns,
                           .mirror = options.mirror,
                           .zoom = options.zoom,
                           .panX = options.panX,
                           .panY = options.panY,
                           .opacity = options.opacity});
    return *this;
}

ShotBuilder& ShotBuilder::part(int index)
{
    shot.part = index;
    return *this;
}

ShotBuilder& ShotBuilder::fadeIn(double seconds, double delay)
{
    shot.fadeIn = seconds;
    shot.fadeInDelay = delay;
    return *this;
}

ShotBuilder& ShotBuilder::fadeOut(double seconds, double overrun)
{
    shot.fadeOut = seconds;
    shot.fadeOutOverrun = overrun;
    return *this;
}

PanelEditor& PanelEditor::opacity(float level)
{
    panel.opacity = level;
    return *this;
}

PanelEditor& PanelEditor::fade(const Fade& fade)
{
    panel.effects.fades.push_back(fade);
    return *this;
}

PanelEditor& PanelEditor::wipe(const Wipe& wipe)
{
    panel.effects.wipe = wipe;
    return *this;
}

PanelEditor& PanelEditor::blend(const Blend& blend)
{
    panel.effects.blend = blend;
    return *this;
}

PanelEditor& PanelEditor::mask(const Mask& mask)
{
    panel.effects.mask = mask;
    return *this;
}

PanelEditor& PanelEditor::multiply(const Multiply& multiply)
{
    panel.effects.multiply = multiply;
    return *this;
}

Shot* FilmBuilder::findShot(int number, int part)
{
    auto isIt = [=](const Shot& shot)
    { return shot.number == number && shot.part == part; };

    auto found = std::ranges::find_if(shots, isIt);
    return found == shots.end() ? nullptr : &*found;
}

ShotBuilder FilmBuilder::editShot(int number, int part)
{
    if (auto* found = findShot(number, part))
        return ShotBuilder {*found};

    problems.push_back("edit of " + addressOf(number, part)
                       + ": there is no such shot");
    return ShotBuilder {strayShot};
}

PanelEditor
    FilmBuilder::editPanel(int number, int part, const std::string& take)
{
    auto shows = [&take](const Panel& panel) { return panel.take == take; };
    auto address = "edit of " + addressOf(number, part) + ", " + take;
    auto* shot = findShot(number, part);
    auto count = shot == nullptr ? 0 : std::ranges::count_if(shot->panels, shows);

    if (count == 1)
        return PanelEditor {*std::ranges::find_if(shot->panels, shows)};

    if (shot == nullptr)
        problems.push_back(address + ": there is no such shot");
    else if (count == 0)
        problems.push_back(address + ": no panel shows this take");
    else
        problems.push_back(address + ": more than one panel shows this take");

    return PanelEditor {strayPanel};
}

ShotBuilder FilmBuilder::shot(int number, double start, double end)
{
    auto& added = shots.emplace_back();
    added.number = number;
    added.start = start;
    added.end = end;

    return ShotBuilder {added};
}
} // namespace Avenger
