#pragma once

#include <eacp/Graphics/Graphics.h>

#include <cstdint>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>

namespace Avenger
{
// A picture that the graphics card did not draw, as it does when it runs out of
// memory. Asking for the wrong thing is another kind of error.
struct RenderFailure : std::runtime_error
{
    using std::runtime_error::runtime_error;
};

// These take 4 bytes a pixel with alpha last, and stop at the first pixel that
// says no.

// True when nothing reached the picture: every pixel is transparent. All that
// draws one makes it opaque first, black film frames too.
bool isBlank(std::span<const std::uint8_t> pixels);

// True when every pixel has the same colour, whatever its alpha.
bool isFlat(std::span<const std::uint8_t> pixels);

std::span<const std::uint8_t> pixelsOf(const eacp::Graphics::Image& picture);

// Throws RenderFailure for a picture that did not read back or is blank.
void requireDrawn(const eacp::Graphics::Image& picture);

// Calls draw(false), and draw(true) to start afresh if that is a RenderFailure,
// which is printed. A second one is thrown on with the picture's name in it.
eacp::Graphics::Image
    drawTwice(const std::string& name,
              const std::function<eacp::Graphics::Image(bool again)>& draw);
} // namespace Avenger
