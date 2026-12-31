#pragma once

#include "Film/Kit/Canvas/Canvas.h"

#include <string_view>
#include <vector>

namespace Avenger
{
enum class SerifSize
{
    // Capitals 30 units tall.
    Text,

    // Capitals 76 units tall, and a fifth wider than they are in a text.
    Title
};

struct SerifLine
{
    // Without its spaces.
    std::string_view letters;

    // Where each letter's leftmost point is.
    std::vector<float> lefts;
    float baseline = 0.f;
    SerifSize size = SerifSize::Text;
};

// The end card's old-style serif. It has only the letters the card needs, and
// leaves out others.
void drawSerif(Canvas& canvas, const SerifLine& line, const Paint& paint);

bool hasSerif(char letter);
} // namespace Avenger
