#include "Film/Timeline/Film.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <sstream>
#include <utility>

namespace Avenger
{
namespace
{
constexpr auto continuityPixels = 3.f;

// Lets a time computed as frame * 0.04 land on the shot that starts there.
constexpr auto timeTolerance = 1e-6;

using ShotKeys = std::vector<ContinuityKey>;

// Built from where the run starts, so editing one shot leaves the keys of
// unrelated runs alone.
ContinuityKey freshKey(std::size_t shotIndex, std::size_t panelIndex)
{
    return (static_cast<ContinuityKey>(shotIndex + 1) << 16) | (panelIndex + 1);
}

// Any change in how the take is shown is a cut, not only a change of take.
bool playsOn(const Panel& before, const Panel& after)
{
    return before.take == after.take && before.quarterTurns == after.quarterTurns
           && before.mirror == after.mirror && before.zoom == after.zoom
           && before.panX == after.panX && before.panY == after.panY
           && before.rect.isCloseTo(after.rect, continuityPixels);
}

ShotKeys freshKeys(const Shot& shot, std::size_t shotIndex)
{
    auto keys = ShotKeys {};

    for (std::size_t panel = 0; panel < shot.panels.size(); ++panel)
        keys.push_back(freshKey(shotIndex, panel));

    return keys;
}

// Each earlier panel hands its key to one later panel at most.
void inheritKeys(ShotKeys& keys,
                 const Shot& shot,
                 const Shot& previous,
                 const ShotKeys& previousKeys)
{
    auto taken = std::vector<bool>(previous.panels.size(), false);

    for (std::size_t panel = 0; panel < shot.panels.size(); ++panel)
        for (std::size_t before = 0; before < previous.panels.size(); ++before)
            if (!taken[before]
                && playsOn(previous.panels[before], shot.panels[panel]))
            {
                keys[panel] = previousKeys[before];
                taken[before] = true;
                break;
            }
}

std::vector<ShotKeys> continuityKeys(const std::vector<Shot>& shots)
{
    auto keys = std::vector<ShotKeys> {};

    for (std::size_t index = 0; index < shots.size(); ++index)
    {
        auto current = freshKeys(shots[index], index);

        if (index > 0)
            inheritKeys(
                current, shots[index], shots[index - 1], keys[index - 1]);

        keys.push_back(std::move(current));
    }

    return keys;
}

using Problems = std::vector<std::string>;

// std::format cannot print floats on the oldest macOS we build for.
template <typename... Parts>
std::string text(const Parts&... parts)
{
    auto stream = std::ostringstream {};
    (stream << ... << parts);
    return stream.str();
}

// The conditions here are written so that a NaN fails too.
void checkPanel(const Panel& panel, const std::string& name, Problems& problems)
{
    const auto& rect = panel.rect;
    auto size = text(rect.w, "x", rect.h);
    auto hasSize = rect.w > 0.f && rect.h > 0.f;
    auto hasZoom = panel.zoom >= 1.f;

    if (!hasSize)
        problems.push_back(text(name, ": size ", size, " is not positive"));
    else if (!rect.isInsideCanvas())
        problems.push_back(text(name,
                                ": rectangle ",
                                size,
                                " at ",
                                rect.x,
                                ",",
                                rect.y,
                                " is outside the canvas"));

    if (panel.take.empty())
        problems.push_back(text(name, ": no take"));

    if (panel.quarterTurns < 0 || panel.quarterTurns > 3)
        problems.push_back(
            text(name, ": quarterTurns ", panel.quarterTurns, " is not 0 to 3"));

    if (!hasZoom)
        problems.push_back(text(name, ": zoom ", panel.zoom, " is less than 1"));

    if (hasSize && hasZoom && !cropWindow(panel).isInsideFrame())
        problems.push_back(text("warning: ",
                                name,
                                ": pan ",
                                panel.panX,
                                ",",
                                panel.panY,
                                " at zoom ",
                                panel.zoom,
                                " leaves the take's native frame"));

    if (!(panel.opacity >= 0.f && panel.opacity <= 1.f))
        problems.push_back(
            text(name, ": opacity ", panel.opacity, " is not 0 to 1"));
}

std::string nameOf(const Shot& shot)
{
    auto name = text("shot ", shot.number);
    return shot.part == 1 ? name : text(name, " part ", shot.part);
}

void checkShot(const Shot& shot, Problems& problems)
{
    auto name = nameOf(shot);

    if (!(shot.end > shot.start))
        problems.push_back(
            text(name, ": ends at ", shot.end, " but starts at ", shot.start));

    if (!(shot.fadeIn >= 0.0 && shot.fadeOut >= 0.0 && shot.fadeInDelay >= 0.0
          && shot.fadeOutOverrun >= 0.0))
        problems.push_back(text(name, ": negative fade"));

    if (shot.panels.empty())
        problems.push_back(text(name, ": no panels"));

    for (std::size_t index = 0; index < shot.panels.size(); ++index)
    {
        const auto& panel = shot.panels[index];
        auto panelName = text(name, " panel ", index + 1);
        checkPanel(panel, panelName, problems);

        for (const auto& problem: problemsWith(panel.effects, shot.start, shot.end))
            problems.push_back(text(panelName, ": ", problem));
    }
}

void checkFirstPart(const Shot& shot, Problems& problems)
{
    if (shot.part != 1)
        problems.push_back(text(nameOf(shot), ": has no part 1 before it"));
}

// Numbers never decrease, and the parts of one number follow each other.
void checkNumbers(const Shot& previous, const Shot& shot, Problems& problems)
{
    auto name = nameOf(shot);

    if (shot.number < previous.number)
        problems.push_back(text(name, ": comes after ", nameOf(previous)));
    else if (shot.number > previous.number)
        checkFirstPart(shot, problems);
    else if (shot.part == previous.part)
        problems.push_back(text(name, ": duplicate number and part"));
    else if (shot.part != previous.part + 1)
        problems.push_back(
            text(name, ": out of order after part ", previous.part));
}

void checkTimes(const Shot& previous, const Shot& shot, Problems& problems)
{
    auto name = nameOf(shot);
    auto gap = shot.start - previous.end;

    if (std::abs(gap) > timeTolerance)
        problems.push_back(text(name,
                                gap > 0.0 ? ": gap of " : ": overlap of ",
                                std::abs(gap),
                                " s after ",
                                nameOf(previous)));
}
} // namespace

Film::Film(std::vector<Shot> shotsToUse,
           std::vector<std::string> buildProblemsToReport)
    : allShots(std::move(shotsToUse))
    , buildProblems(std::move(buildProblemsToReport))
    , keys(continuityKeys(allShots))
{
}

double Film::duration() const
{
    return allShots.empty() ? 0.0 : allShots.back().end;
}

std::size_t Film::shotIndexAt(double time) const
{
    assert(!allShots.empty());

    auto startsAfter = [](double value, const Shot& shot)
    { return value < shot.start; };

    auto next = std::upper_bound(
        allShots.begin(), allShots.end(), time + timeTolerance, startsAfter);

    if (next == allShots.begin())
        return 0;

    return static_cast<std::size_t>(next - allShots.begin()) - 1;
}

const Shot& Film::shotAt(double time) const
{
    return allShots[shotIndexAt(time)];
}

std::vector<ActivePanel> Film::activePanels(double time) const
{
    auto active = std::vector<ActivePanel> {};

    if (allShots.empty())
        return active;

    auto index = shotIndexAt(time);
    const auto& shot = allShots[index];
    auto fade = shot.fadeAt(time);

    for (std::size_t panel = 0; panel < shot.panels.size(); ++panel)
    {
        const auto& source = shot.panels[panel];

        active.push_back({.rect = source.rect.normalised(),
                          .take = source.take,
                          .quarterTurns = source.quarterTurns,
                          .mirror = source.mirror,
                          .zoom = source.zoom,
                          .panX = source.panX,
                          .panY = source.panY,
                          .crop = cropWindow(source),
                          .opacity =
                              source.opacity * fade * fadeAt(source.effects, time),
                          .effects = effectsAt(source.effects, time),
                          .key = keys[index][panel]});
    }

    return active;
}

std::optional<double> Film::nextCutAfter(double time) const
{
    if (allShots.empty())
        return {};

    for (auto index = shotIndexAt(time) + 1; index < allShots.size(); ++index)
    {
        const auto& before = keys[index - 1];
        auto isNew = [&before](ContinuityKey key)
        { return std::ranges::find(before, key) == before.end(); };

        if (std::ranges::any_of(keys[index], isNew))
            return allShots[index].start;
    }

    return {};
}

std::vector<std::string> Film::validate() const
{
    auto problems = buildProblems;

    if (allShots.empty())
        problems.push_back("the film has no shots");
    else if (std::abs(allShots.front().start) > timeTolerance)
        problems.push_back(
            text("the film starts at ", allShots.front().start, " s, not 0"));

    for (std::size_t index = 0; index < allShots.size(); ++index)
    {
        checkShot(allShots[index], problems);

        if (index == 0)
        {
            checkFirstPart(allShots[index], problems);
            continue;
        }

        checkNumbers(allShots[index - 1], allShots[index], problems);
        checkTimes(allShots[index - 1], allShots[index], problems);
    }

    return problems;
}
} // namespace Avenger
