#include "App/PanelTestFilm.h"

#include "App/Preview.h"
#include "Film/Timeline/FilmBuilder.h"

namespace Avenger
{
namespace
{
void addRow(ShotBuilder& shot, float top, PanelOptions options)
{
    for (int turns = 0; turns < 4; ++turns)
    {
        // Turned on its side, so that every panel shows the same crop.
        auto isOdd = turns % 2 != 0;
        auto width = isOdd ? 200.f : 300.f;
        auto height = isOdd ? 300.f : 200.f;
        auto left = 10.f + 315.f * static_cast<float>(turns);

        options.quarterTurns = turns;
        shot.panel({left, top, width, height}, defaultTake, options);
    }
}

Film makePanelTestFilm()
{
    constexpr auto offCentre =
        PanelOptions {.zoom = 1.6f, .panX = -0.12f, .panY = 0.1f};

    auto mirrored = offCentre;
    mirrored.mirror = true;

    auto other = mirrored;
    other.panX = 0.18f;

    auto film = FilmBuilder {};
    auto first = film.shot(1, 0.0, 1.0);
    addRow(first, 30.f, offCentre);
    addRow(first, 380.f, mirrored);

    auto second = film.shot(2, 1.0, 2.0);
    addRow(second, 30.f, offCentre);
    addRow(second, 380.f, other);

    film.shot(3, 2.0, 3.0)
        .panel({10, 185, 620, 349}, "placeholder/totem-alone")
        .panel({650, 185, 620, 349}, "placeholder/lamp-alone");

    film.shot(4, 3.0, 4.0)
        .panel({10, 10, 620, 349}, "placeholder/sun-lit")
        .panel({650, 10, 620, 349}, "placeholder/side-lit")
        .panel({10, 365, 620, 349}, "placeholder/lamp-lit")
        .panel({650, 365, 620, 349}, "placeholder/wide");

    film.shot(5, 4.0, 5.0)
        .panel({10, 185, 620, 349}, "placeholder/light-change")
        .panel({650, 185, 620, 349}, "placeholder/sun-lit");
    return film.build();
}
} // namespace

const Film& panelTestFilm()
{
    static const auto film = makePanelTestFilm();
    return film;
}
} // namespace Avenger
