#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
namespace
{
// The singer's layers share a dark, nearly colourless surround and a warm grade.
Mask spotlight(float x, float y, float radiusX, float radiusY, float degrees)
{
    return {.shape = MaskShape::Ellipse,
            .centreX = x,
            .centreY = y,
            .radiusX = radiusX,
            .radiusY = radiusY,
            .degrees = degrees,
            .feather = 0.15f,
            .level = 0.22f,
            .saturation = 0.15f};
}

constexpr auto amber = Multiply {.red = 1.f, .green = 0.96f, .blue = 0.88f};
constexpr auto brightAmber =
    Multiply {.red = 1.f, .green = 0.92f, .blue = 0.8f};

constexpr auto spotlitSinger = "vocalist/face-three-quarter-left-spotlit";

void addFades(FilmBuilder& film)
{
    film.editShot(1, 1).fadeIn(2.34, 1.14);
    film.editShot(130, 1).fadeOut(0.4, 0.1);
}

// Measured edge by edge in the original's frames.
void addWipes(FilmBuilder& film)
{
    film.editPanel(43, 1, "vocalist/face-three-quarter-right-tablet")
        .wipe({.kind = WipeKind::Blinds,
               .time = {52.88, 53.84},
               .slats = 16,
               .stagger = 1.f,
               .drift = 8.f});

    film.editPanel(86, 1, "vocalist/face-ecu-three-quarter-left")
        .wipe({.kind = WipeKind::Box,
               .time = {107.24, 108.24},
               .corner = Corner::TopLeft});

    // On its way since before the shot: it reaches the panel at 148.80.
    film.editPanel(116, 1, "jordan/ipad-closeup-handheld")
        .wipe({.kind = WipeKind::Box,
               .time = {147.44, 149.44},
               .corner = Corner::TopRight});
}

void addMasks(FilmBuilder& film)
{
    for (auto shot: {49, 50, 51, 52})
        film.editPanel(shot, 1, spotlitSinger)
            .mask(spotlight(370.f, 404.f, 428.f, 365.f, 47.f))
            .multiply(amber);

    film.editPanel(54, 1, spotlitSinger)
        .mask(spotlight(377.f, 435.f, 414.f, 261.f, 44.f))
        .multiply(amber);

    for (auto shot: {56, 57})
        film.editPanel(shot, 1, spotlitSinger)
            .mask(spotlight(230.f, 140.f, 113.f, 161.f, -53.f))
            .multiply(amber);

    film.editPanel(58, 1, spotlitSinger)
        .mask(spotlight(175.f, 266.f, 250.f, 267.f, 0.f))
        .multiply(brightAmber);
}
} // namespace

void addEffects(FilmBuilder& film)
{
    addFades(film);
    addWipes(film);
    addMasks(film);

    // The inset is a plain mix: the original's flat 217 whites over black, and
    // its share of the chrome below, both come to this.
    film.editPanel(8, 1, "guitarist/right-side-high-canted").opacity(0.84f);
}
} // namespace Avenger
