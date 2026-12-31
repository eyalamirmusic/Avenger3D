#pragma once

#include <eacp/Graphics/Graphics.h>

#include <string_view>

namespace Avenger
{
// Many small pictures in one, in reading order, each with a label in its top
// left corner. At most 1920 pixels wide; pictures are never enlarged.
class ContactSheet
{
public:
    // For that many pictures, all of the same size.
    ContactSheet(int pictureCount,
                 int columnCount,
                 eacp::Graphics::ImageSize pictureSize);

    // Throws std::runtime_error for a picture that is not valid.
    void add(const eacp::Graphics::Image& picture, std::string_view label);

    const eacp::Graphics::Image& getImage() const { return sheet; }

private:
    int columns = 1;
    int added = 0;
    eacp::Graphics::ImageSize cell;
    eacp::Graphics::Image sheet;
};
} // namespace Avenger
