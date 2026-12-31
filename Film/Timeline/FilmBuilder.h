#pragma once

#include "Film/Timeline/Film.h"

namespace Avenger
{
// The optional parts of a Panel, which says what they mean. Name them in this
// order.
struct PanelOptions
{
    int quarterTurns = 0;
    bool mirror = false;
    float zoom = 1.f;
    float panX = 0.f;
    float panY = 0.f;
    float opacity = 1.f;
};

// Fills in one shot. Use it within the statement that FilmBuilder::shot starts.
class ShotBuilder
{
public:
    explicit ShotBuilder(Shot& shotToFill)
        : shot(shotToFill)
    {
    }

    // Later panels are drawn on top of earlier ones.
    ShotBuilder&
        panel(PanelRect rect, std::string take, PanelOptions options = {});

    // For a shot written as several, see Shot. Fades belong to each part.
    ShotBuilder& part(int index);
    ShotBuilder& fadeIn(double seconds, double delay = 0.0);
    ShotBuilder& fadeOut(double seconds, double overrun = 0.0);

private:
    Shot& shot;
};

// Gives a panel its effects, see Effects.h. Each kind but fade is there once: a
// second call replaces the first. Use it like ShotBuilder.
class PanelEditor
{
public:
    explicit PanelEditor(Panel& panelToEdit)
        : panel(panelToEdit)
    {
    }

    // Replaces the panel's own, which fades then multiply.
    PanelEditor& opacity(float level);

    // Every call adds one.
    PanelEditor& fade(const Fade& fade);
    PanelEditor& wipe(const Wipe& wipe);
    PanelEditor& blend(const Blend& blend);
    PanelEditor& mask(const Mask& mask);
    PanelEditor& multiply(const Multiply& multiply);

private:
    Panel& panel;
};

// Writes a film down one shot per statement:
//
//   film.shot(37, 44.56, 45.80)
//       .panel({12, 8, 620, 704}, "vocalist/face-cu")
//       .panel({640, 8, 628, 344}, "drummer/overhead", {.quarterTurns = 1});
class FilmBuilder
{
public:
    ShotBuilder shot(int number, double start, double end);

    // Change what is already there. When nothing has that address, or two panels
    // of the shot show the take, the change goes nowhere and the film's
    // validate() says so.
    ShotBuilder editShot(int number, int part);
    PanelEditor editPanel(int number, int part, const std::string& take);

    Film build() const { return Film {shots, problems}; }

private:
    Shot* findShot(int number, int part);

    std::vector<Shot> shots;
    std::vector<std::string> problems;

    // Take the changes that go nowhere.
    Shot strayShot;
    Panel strayPanel;
};
} // namespace Avenger
