#pragma once

#include "Film/Characters/Outfit.h"

// The pictures on the cast's shirts: our own drawings and words, of the same
// kind, size and colours as what the footage shows. Each comes with its size and
// place on the shirt.
namespace Avenger::Characters::CastPrints
{
// The drummer: white stencil letters on an arc over a row of symbols.
ShirtPrint slogan();

// The keyboard player: arched letters over two by two faces on colours.
ShirtPrint fourFaces();

// Jordan: dark twigs from the left shoulder across the chest, with a small red
// mark; and dark handwriting on the back.
ShirtPrint twigs();
ShirtPrint handwriting();

// The guitarist: a wide lens of fine lines with swollen letters.
ShirtPrint lensEmblem();

// The bassist: a green rectangle, an inked face and a burst.
ShirtPrint inkedFace();

// The second man: an outlined pennant over wide outlined letters.
ShirtPrint pennant();

// The singer: a comic's cover under a checkered strip; four glasses of beer
// under a headline; and a mark of three centimetres.
ShirtPrint comicCover();
ShirtPrint fourGlasses();
ShirtPrint smallMark();
} // namespace Avenger::Characters::CastPrints
