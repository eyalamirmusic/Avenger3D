#include "App/PictureCheck.h"

#include <eacp/Core/Utils/Console.h>
#include <eacp/Core/Utils/Format.h>

namespace Avenger
{
using eacp::Graphics::Image;

bool isBlank(std::span<const std::uint8_t> pixels)
{
    for (std::size_t index = 3; index < pixels.size(); index += 4)
        if (pixels[index] != 0)
            return false;

    return true;
}

bool isFlat(std::span<const std::uint8_t> pixels)
{
    for (std::size_t index = 4; index + 3 < pixels.size(); index += 4)
        if (pixels[index] != pixels[0] || pixels[index + 1] != pixels[1]
            || pixels[index + 2] != pixels[2])
            return false;

    return true;
}

std::span<const std::uint8_t> pixelsOf(const Image& picture)
{
    const auto& pixels = picture.pixels();
    return {pixels.data(), static_cast<std::size_t>(pixels.size())};
}

void requireDrawn(const Image& picture)
{
    if (!picture.isValid())
        throw RenderFailure("the frame did not read back");

    if (isBlank(pixelsOf(picture)))
        throw RenderFailure(
            "the graphics card drew nothing (it may be out of memory)");
}

Image drawTwice(const std::string& name, const std::function<Image(bool)>& draw)
{
    try
    {
        return draw(false);
    }
    catch (const RenderFailure& failure)
    {
        eacp::Console::printError(eacp::Strings::format(
            "Avenger3D: {}: {}; trying once more", name, failure.what()));
    }

    try
    {
        return draw(true);
    }
    catch (const RenderFailure& failure)
    {
        throw RenderFailure(eacp::Strings::format(
            "{} was not written: {}", name, failure.what()));
    }
}
} // namespace Avenger
