#include "Film/Compose/MaskRows.h"
#include "Film/Timeline/FilmBuilder.h"
#include "Film/Timeline/TheAvenger.h"

#include <NanoTest/NanoTest.h>

#include <cmath>
#include <string>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto somewhere = PanelRect {100, 50, 400, 300};

bool isNear(double a, double b)
{
    return std::abs(a - b) < 1e-3;
}

// Shot 1 from 0 to 4 s with takes "a" and "b", then shot 2 with "a" again.
FilmBuilder smallFilm()
{
    auto film = FilmBuilder {};
    film.shot(1, 0.0, 4.0)
        .panel(somewhere, "a")
        .panel({600, 50, 400, 300}, "b", {.opacity = 0.5f});
    film.shot(2, 4.0, 5.0).panel(somewhere, "a");
    return film;
}

ActivePanel firstPanel(const FilmBuilder& film, double time)
{
    return film.build().activePanels(time)[0];
}

bool reportsOnly(const Film& film, const std::string& text)
{
    auto problems = film.validate();
    return problems.size() == 1 && problems[0].find(text) != std::string::npos;
}

ActivePanel realPanel(double time, const std::string& take)
{
    for (const auto& panel: theAvenger().activePanels(time))
        if (panel.take == take)
            return panel;

    return {};
}

float lengthIn(const MaskRows& rows, float x, float y)
{
    return std::hypot(rows.x[0] * x + rows.x[1] * y + rows.x[2],
                      rows.y[0] * x + rows.y[1] * y + rows.y[2]);
}
} // namespace

auto tProgress = test("Effects/progress runs from the start to the end") = []
{
    auto time = EffectTime {1.0, 3.0};
    check(time.progressAt(0.0) == 0.f);
    check(time.progressAt(1.0) == 0.f);
    check(isNear(time.progressAt(2.0), 0.5));
    check(time.progressAt(3.0) == 1.f);
    check(time.progressAt(9.0) == 1.f);
    check(EffectTime {}.progressAt(0.0) == 1.f);

    time.easing = Easing::EaseIn;
    check(isNear(time.progressAt(2.0), 0.25));
    time.easing = Easing::EaseOut;
    check(isNear(time.progressAt(2.0), 0.75));
    time.easing = Easing::EaseInOut;
    check(isNear(time.progressAt(1.5), 0.15625));
    check(isNear(time.progressAt(2.0), 0.5));
};

auto tFade = test("Effects/fades multiply the panel's opacity") = []
{
    auto film = smallFilm();
    film.editPanel(1, 1, "a")
        .opacity(0.8f)
        .fade({.time = {0.0, 1.0}, .from = 0.f, .to = 1.f})
        .fade({.time = {2.0, 3.0}, .from = 1.f, .to = 0.5f});

    check(firstPanel(film, 0.0).opacity == 0.f);
    check(isNear(firstPanel(film, 0.5).opacity, 0.4));
    check(isNear(firstPanel(film, 1.5).opacity, 0.8));
    check(isNear(firstPanel(film, 2.5).opacity, 0.6));
    check(isNear(firstPanel(film, 3.5).opacity, 0.4));
    check(firstPanel(film, 2.5).effects.isPlain());
    check(film.build().validate().empty());
};

auto tShotFade = test("Effects/a shot's fades can wait and overrun") = []
{
    auto film = smallFilm();
    film.editShot(1, 1).fadeIn(1.0, 0.5).fadeOut(1.0, 0.25);

    check(firstPanel(film, 0.5).opacity == 0.f);
    check(isNear(firstPanel(film, 1.0).opacity, 0.5));
    check(isNear(firstPanel(film, 1.5).opacity, 1.0));
    check(isNear(firstPanel(film, 3.25).opacity, 1.0));
    check(isNear(firstPanel(film, 3.75).opacity, 0.5));
    check(isNear(firstPanel(film, 4.0 - 1e-5).opacity, 0.25));
};

auto tWipe = test("Effects/a wipe is there from its start") = []
{
    auto film = smallFilm();
    film.editPanel(1, 1, "a").wipe({.kind = WipeKind::Box, .time = {1.0, 3.0}});
    check(firstPanel(film, 1.0).effects.isPlain());
    check(isNear(firstPanel(film, 2.0).effects.wipe->progress, 0.5));
    check(firstPanel(film, 3.0).effects.wipe->progress == 1.f);

    // One that reveals its panel hides it before.
    film.editPanel(1, 1, "a").wipe({.time = {1.0, 3.0}, .reveals = true});
    check(firstPanel(film, 0.5).effects.wipe->progress == 0.f);
};

auto tBlend = test("Effects/a blend applies from its start on") = []
{
    auto film = smallFilm();
    film.editPanel(1, 1, "a").blend(
        {.kind = BlendKind::Lighten, .time = {1.0, 1.0}, .whiteClip = 0.8f});

    check(firstPanel(film, 0.5).effects.isPlain());
    check(firstPanel(film, 1.0).effects.blend == BlendKind::Lighten);
    check(firstPanel(film, 3.9).effects.whiteClip == 0.8f);
};

auto tMaskFades = test("Effects/masks and colours grow to their full strength") = []
{
    auto film = smallFilm();
    film.editPanel(1, 1, "a")
        .mask({.time = {1.0, 3.0},
               .radiusX = 100.f,
               .radiusY = 50.f,
               .level = 0.2f,
               .saturation = 0.f})
        .multiply({.time = {1.0, 3.0}, .blue = 0.5f});

    check(firstPanel(film, 1.0).effects.isPlain());

    auto middle = firstPanel(film, 2.0).effects;
    check(isNear(middle.mask->level, 0.6));
    check(isNear(middle.mask->saturation, 0.5));
    check(isNear(middle.blue, 0.75));

    auto end = firstPanel(film, 3.0).effects;
    check(end.mask->level == 0.2f);
    check(end.blue == 0.5f && end.red == 1.f);
};

auto tMaskRows = test("Effects/a mask's outline is at length 1") = []
{
    auto ellipse = Mask {.centreX = 200.f,
                         .centreY = 100.f,
                         .radiusX = 80.f,
                         .radiusY = 40.f,
                         .degrees = 90.f};
    auto rows = maskRows(ellipse, somewhere);
    check(isNear(lengthIn(rows, 200.f, 100.f), 0.0));
    check(isNear(lengthIn(rows, 200.f, 180.f), 1.0));
    check(isNear(lengthIn(rows, 240.f, 100.f), 1.0));

    // Clockwise: the long axis points down to the right.
    ellipse.degrees = 45.f;
    auto along = 80.f / std::sqrt(2.f);
    check(isNear(
        lengthIn(maskRows(ellipse, somewhere), 200.f + along, 100.f + along), 1.0));

    auto cap = Mask {.shape = MaskShape::Cap, .depth = 50.f};
    check(isNear(lengthIn(maskRows(cap, somewhere), 10.f, 50.f), 1.0));
    cap.edge = PanelEdge::Bottom;
    check(isNear(lengthIn(maskRows(cap, somewhere), 10.f, 250.f), 1.0));
    cap.edge = PanelEdge::Left;
    check(isNear(lengthIn(maskRows(cap, somewhere), 50.f, 10.f), 1.0));
    cap.edge = PanelEdge::Right;
    check(isNear(lengthIn(maskRows(cap, somewhere), 350.f, 10.f), 1.0));
};

auto tAddresses = test("Effects/an address that matches nothing is reported") = []
{
    auto missingShot = smallFilm();
    missingShot.editShot(7, 1).fadeIn(1.0);
    check(reportsOnly(missingShot.build(), "shot 7 part 1: there is no such shot"));

    auto missingPart = smallFilm();
    missingPart.editPanel(1, 2, "a").opacity(0.f);
    check(reportsOnly(missingPart.build(), "no such shot"));

    auto missingTake = smallFilm();
    missingTake.editPanel(1, 1, "c").opacity(0.f);
    check(reportsOnly(missingTake.build(), "c: no panel shows this take"));
    check(firstPanel(missingTake, 1.0).opacity == 1.f);

    auto twice = FilmBuilder {};
    twice.shot(1, 0.0, 1.0).panel(somewhere, "a").panel(somewhere, "a");
    twice.editPanel(1, 1, "a").opacity(0.f);
    check(reportsOnly(twice.build(), "more than one panel"));
};

auto tValues = test("Effects/values that cannot be drawn are reported") = []
{
    auto wrong = [](auto change, const std::string& text)
    {
        auto film = smallFilm();
        change(film.editPanel(1, 1, "a"));
        return reportsOnly(film.build(), text);
    };

    check(wrong([](PanelEditor panel) { panel.fade({.to = 2.f}); }, "fade"));
    check(wrong([](PanelEditor panel) { panel.wipe({.slats = 0}); }, "wipe"));
    check(wrong([](PanelEditor panel) { panel.blend({.whiteClip = -1.f}); },
                "blend"));
    check(wrong([](PanelEditor panel) { panel.mask({}); }, "mask"));
    check(
        wrong([](PanelEditor panel) { panel.multiply({.red = -1.f}); }, "multiply"));
    check(wrong([](PanelEditor panel) { panel.wipe({.time = {3.0, 2.0}}); },
                "ends before it starts"));
    check(wrong([](PanelEditor panel) { panel.wipe({.time = {4.0, 5.0}}); },
                "not while the panel is on screen"));
};

auto tKeys = test("Effects/continuity does not depend on effects") = []
{
    auto plain = smallFilm();
    auto edited = smallFilm();
    edited.editPanel(1, 1, "a")
        .opacity(0.3f)
        .fade({.time = {2.0, 3.0}})
        .wipe({.time = {2.0, 3.0}})
        .blend({.kind = BlendKind::Add})
        .mask({.radiusX = 10.f, .radiusY = 10.f})
        .multiply({.blue = 0.5f});

    check(firstPanel(plain, 1.0).key == firstPanel(edited, 1.0).key);
    check(firstPanel(edited, 1.0).key == firstPanel(edited, 4.5).key);
};

auto tPlain = test("Effects/panels without effects stay plain") = []
{
    const auto& film = theAvenger();
    auto withEffects = 0;

    for (const auto& shot: film.shots())
        for (const auto& panel: film.activePanels((shot.start + shot.end) * 0.5))
            if (!panel.effects.isPlain())
                ++withEffects;

    // Eight masks, in 049 to 052, 054 and 056 to 058, and the wipes that have
    // begun by the middle of their shots: those of 043 and 116.
    check(withEffects == 10);
};

auto tRealWipes = test("Effects/the film's wipes are where they were measured") = []
{
    constexpr auto blinds = "vocalist/face-three-quarter-right-tablet";
    check(realPanel(52.80, blinds).effects.isPlain());

    // At 53.36 there is a gap from x 1040 to 1055: a slat starts at 1040, and
    // is open by 3/16 of its 80 pixels.
    auto wipe = *realPanel(53.36, blinds).effects.wipe;
    auto open = wipe.progress * (1.f + wipe.wipe.stagger)
                - wipe.wipe.stagger * 1040.f / canvasWidth;
    check(wipe.wipe.slats == 16);
    check(isNear(wipe.progress * wipe.wipe.drift, 4.0));
    check(isNear(open, 3.0 / 16.0));

    // The box's corner is at x 460, y 259 at 107.60.
    auto box = *realPanel(107.60, "vocalist/face-ecu-three-quarter-left").effects.wipe;
    check(std::abs(box.progress * canvasWidth - 460.8f) < 0.1f);
    check(std::abs(box.progress * canvasHeight - 259.2f) < 0.1f);

    // Its bottom edge is at y 634 at 149.20.
    auto corner = *realPanel(149.20, "jordan/ipad-closeup-handheld").effects.wipe;
    check(corner.wipe.corner == Corner::TopRight);
    check(std::abs(corner.progress * canvasHeight - 634.f) < 1.f);
};

auto tRealFades = test("Effects/the film's fades are as measured") = []
{
    constexpr auto opening = "ipad/start-screen";
    check(realPanel(1.12, opening).opacity == 0.f);
    check(std::abs(realPanel(1.60, opening).opacity - 0.197f) < 0.02f);
    check(std::abs(realPanel(2.40, opening).opacity - 0.546f) < 0.02f);
    check(realPanel(3.52, opening).opacity == 1.f);

    constexpr auto closing = "keys/sofa-front-standing";
    check(realPanel(170.60, closing).opacity == 1.f);
    check(std::abs(realPanel(170.80, closing).opacity - 0.575f) < 0.05f);
    check(std::abs(realPanel(170.88, closing).opacity - 0.312f) < 0.05f);
};
