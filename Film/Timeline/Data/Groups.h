#pragma once

#include "Film/Timeline/FilmBuilder.h"

namespace Avenger
{
// The shots of the music video, in order. Rectangles and times were measured
// from the original. The "scene cut" and "panel cut" comments are the measured
// guess only: which panels play on is worked out from the panels themselves.
void addGroup1(FilmBuilder& film); // 1 to 20
void addGroup2(FilmBuilder& film); // 21 to 36
void addGroup3(FilmBuilder& film); // 37 to 53
void addGroup4(FilmBuilder& film); // 54 to 68
void addGroup5(FilmBuilder& film); // 69 to 86
void addGroup6(FilmBuilder& film); // 87 to 99
void addGroup7(FilmBuilder& film); // 100 to 115
void addGroup8(FilmBuilder& film); // 116 to 132

// What the editor did on top of the cuts, once all groups are there. Written by
// hand, unlike the groups, which a script writes.
void addEffects(FilmBuilder& film);
} // namespace Avenger
