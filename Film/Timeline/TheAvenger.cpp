#include "Film/Timeline/TheAvenger.h"

#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
namespace
{
Film assemble()
{
    auto film = FilmBuilder {};

    addGroup1(film);
    addGroup2(film);
    addGroup3(film);
    addGroup4(film);
    addGroup5(film);
    addGroup6(film);
    addGroup7(film);
    addGroup8(film);
    addEffects(film);

    return film.build();
}
} // namespace

const Film& theAvenger()
{
    static const auto film = assemble();
    return film;
}
} // namespace Avenger
