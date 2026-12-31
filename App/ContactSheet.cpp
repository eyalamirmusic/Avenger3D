#include "App/ContactSheet.h"

#include "Film/Kit/Canvas/Canvas.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Avenger
{
using eacp::Graphics::Color;
using eacp::Graphics::Image;
using eacp::Graphics::ImageSize;

namespace
{
constexpr auto widestSheet = 1920;
constexpr auto gap = 4;

ImageSize cellSizeFor(int columns, ImageSize picture)
{
    auto room = (widestSheet - gap * (columns - 1)) / columns;
    auto width = std::clamp(room, 1, picture.width);
    auto height = std::lround(static_cast<double>(picture.height) * width
                              / picture.width);
    return {width, std::max(1, static_cast<int>(height))};
}

// The pixels of a side that a smaller side's pixel covers.
struct Span
{
    Span(int index, int smallSide, int side)
        : first(static_cast<int>(static_cast<long long>(index) * side / smallSide))
        , end(std::max(first + 1,
                       static_cast<int>(static_cast<long long>(index + 1) * side
                                        / smallSide)))
    {
    }

    int first;
    int end;
};

Color average(const Image& picture, const Span& columns, const Span& rows)
{
    const auto& pixels = picture.pixels();
    int sums[3] = {};

    for (int y = rows.first; y < rows.end; ++y)
        for (int x = columns.first; x < columns.end; ++x)
            for (int channel = 0; channel < 3; ++channel)
                sums[channel] += pixels[(y * picture.width() + x) * 4 + channel];

    auto scale = 1.f
                 / static_cast<float>(255 * (rows.end - rows.first)
                                      * (columns.end - columns.first));
    return {static_cast<float>(sums[0]) * scale,
            static_cast<float>(sums[1]) * scale,
            static_cast<float>(sums[2]) * scale,
            1.f};
}

// White on a dark plate, readable at every cell size.
Canvas drawLabel(std::string_view text, int cellHeight)
{
    auto size = std::clamp(static_cast<float>(cellHeight) * 0.075f, 11.f, 20.f);
    auto width = measureText(text, size, {.bold = true}).width + size * 0.8f;
    auto label = Canvas {static_cast<int>(std::ceil(width)),
                         static_cast<int>(std::ceil(size * 1.4f))};
    label.clear(hex(0x000000, 0.65f));
    label.drawText(text,
                   label.getBounds().centre(),
                   size,
                   hex(0xffffff),
                   {.align = TextAlign::Centre,
                    .anchor = TextAnchor::Middle,
                    .bold = true});
    return label;
}

float blend(float below, float above, float alpha)
{
    return below + (above - below) * alpha;
}
} // namespace

ContactSheet::ContactSheet(int pictureCount, int columnCount, ImageSize pictureSize)
    : columns(std::clamp(columnCount, 1, std::max(1, pictureCount)))
    , cell(cellSizeFor(columns, pictureSize))
{
    auto rows = (std::max(1, pictureCount) + columns - 1) / columns;
    sheet = Image {columns * (cell.width + gap) - gap,
                   rows * (cell.height + gap) - gap};

    for (int y = 0; y < sheet.height(); ++y)
        for (int x = 0; x < sheet.width(); ++x)
            sheet.set(x, y, Color {0.f, 0.f, 0.f, 1.f});
}

void ContactSheet::add(const Image& picture, std::string_view text)
{
    if (!picture.isValid())
        throw std::runtime_error("the frame did not read back");

    auto left = added % columns * (cell.width + gap);
    auto top = added / columns * (cell.height + gap);
    auto label = drawLabel(text, cell.height);
    ++added;

    for (int y = 0; y < cell.height; ++y)
    {
        auto rows = Span {y, cell.height, picture.height()};

        for (int x = 0; x < cell.width; ++x)
        {
            auto colour =
                average(picture, Span {x, cell.width, picture.width()}, rows);

            // Transparent outside the label.
            auto over = label.getPixel(x, y);
            sheet.set(left + x,
                      top + y,
                      Color {blend(colour.r, over.r, over.a),
                             blend(colour.g, over.g, over.a),
                             blend(colour.b, over.b, over.a),
                             1.f});
        }
    }
}
} // namespace Avenger
