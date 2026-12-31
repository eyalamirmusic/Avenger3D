#pragma once

#include "Film/Timeline/Film.h"

namespace Avenger
{
// Behind the hidden --test-panels: one off-centre crop of the default take in
// all four turns, plain above and mirrored below. From one second on the four
// below are cut to other crops while those above play on. From two seconds on,
// two takes side by side on one stage, each with its own blocking. From three
// seconds on, four takes on that stage, each lit its own way. From four seconds
// on, a take whose light changes halfway, beside one whose light does not.
const Film& panelTestFilm();
} // namespace Avenger
