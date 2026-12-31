#include "Film/Kit/Canvas/CanvasText.h"

#include "Film/Kit/Canvas/Glyphs.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace Avenger
{
namespace
{
// How far an italic leans per unit of height.
constexpr auto italicLean = 0.2f;

// Uprights thinner than this many pixels fade away, so small text is drawn
// with thicker strokes.
constexpr auto thinnestUpright = 1.15f;
constexpr auto regularUpright = 0.09f;
constexpr auto boldUpright = 0.14f;

using Line = std::u32string;

// A malformed byte becomes a character the typeface does not have.
std::vector<Line> linesOf(std::string_view text)
{
    auto lines = std::vector<Line>(1);

    for (auto i = std::size_t {0}; i < text.size();)
    {
        auto lead = static_cast<unsigned char>(text[i]);
        auto length = lead < 0x80   ? std::size_t {1}
                      : lead < 0xc0 ? std::size_t {0}
                      : lead < 0xe0 ? std::size_t {2}
                      : lead < 0xf0 ? std::size_t {3}
                                    : std::size_t {4};

        if (length == 0 || i + length > text.size())
        {
            lines.back() += U'\ufffd';
            ++i;
            continue;
        }

        auto character =
            length == 1 ? char32_t {lead} : char32_t {lead & (0x7fu >> length)};

        for (auto k = std::size_t {1}; k < length; ++k)
            character = (character << 6)
                        | (static_cast<unsigned char>(text[i + k]) & 0x3fu);

        if (character == U'\n')
            lines.emplace_back();
        else
            lines.back() += character;

        i += length;
    }

    return lines;
}

// The glyphs of one text, each made once.
class GlyphSet
{
public:
    explicit GlyphSet(const GlyphStyle& styleToUse)
        : style(styleToUse)
    {
    }

    const Glyph& get(char32_t character)
    {
        auto found = glyphs.find(character);

        if (found == glyphs.end())
            found = glyphs.emplace(character, makeGlyph(character, style)).first;

        return found->second;
    }

private:
    GlyphStyle style;
    std::map<char32_t, Glyph> glyphs;
};

// Calls use(glyph, x) for each glyph and returns the line's width, in ems.
template <typename Use>
float walkLine(const Line& line, GlyphSet& glyphs, float letterSpacing, Use&& use)
{
    auto x = 0.f;

    for (auto i = std::size_t {0}; i < line.size(); ++i)
    {
        if (i > 0)
            x += letterSpacing + kerning(line[i - 1], line[i]);

        const auto& glyph = glyphs.get(line[i]);
        use(glyph, x);
        x += glyph.advance;
    }

    return x;
}

float italicRoom(const TextOptions& options)
{
    return options.italic ? italicLean * (GlyphMetrics::ascent + GlyphMetrics::descent)
                          : 0.f;
}

float lineWidth(const Line& line, GlyphSet& glyphs, const TextOptions& options)
{
    if (line.empty())
        return 0.f;

    return walkLine(line, glyphs, options.letterSpacing, [](const Glyph&, float) {})
           + italicRoom(options);
}
} // namespace

TextSize measureText(std::string_view text, float size, const TextOptions& options)
{
    auto glyphs = GlyphSet {{.bold = options.bold}};
    auto lines = linesOf(text);
    auto width = 0.f;

    for (const auto& line: lines)
        width = std::max(width, lineWidth(line, glyphs, options));

    auto height = GlyphMetrics::ascent + GlyphMetrics::descent
                  + options.lineHeight * static_cast<float>(lines.size() - 1);
    return {width * size, height * size};
}

float textSizeForWidth(std::string_view text, float width, const TextOptions& options)
{
    auto measured = measureText(text, 1.f, options).width;
    return measured > 0.f ? width / measured : 0.f;
}

Outlines layOutText(std::string_view text,
                    Vec2 position,
                    float size,
                    const TextOptions& options,
                    float pixelsPerUnit)
{
    auto pixels = size * pixelsPerUnit;
    auto result = Outlines {};

    if (pixels <= 0.f)
        return result;

    auto style = GlyphStyle {.bold = options.bold};
    style.reinforcement =
        std::clamp((thinnestUpright / pixels - regularUpright)
                       / (boldUpright - regularUpright),
                   0.f,
                   0.7f);

    auto glyphs = GlyphSet {style};
    auto lines = linesOf(text);
    auto lastLine = options.lineHeight * static_cast<float>(lines.size() - 1);

    // The first baseline below the position, in ems.
    auto baseline = 0.f;

    if (options.anchor == TextAnchor::Top)
        baseline = GlyphMetrics::ascent;
    else if (options.anchor == TextAnchor::Middle)
        baseline = (GlyphMetrics::capHeight - lastLine) * 0.5f;

    auto angle = options.rotation * std::numbers::pi_v<float> / 180.f;
    auto cosine = options.rotation == 0.f ? 1.f : std::cos(angle);
    auto sine = options.rotation == 0.f ? 0.f : std::sin(angle);

    for (const auto& line: lines)
    {
        auto start = 0.f;

        if (options.align == TextAlign::Centre)
            start = -0.5f * lineWidth(line, glyphs, options);
        else if (options.align == TextAlign::Right)
            start = -lineWidth(line, glyphs, options);

        auto place = [&](const Glyph& glyph, float x)
        {
            for (auto outline: glyph.outlines)
            {
                for (auto& point: outline)
                {
                    auto lean = options.italic
                                    ? italicLean * (point.y + GlyphMetrics::descent)
                                    : 0.f;
                    auto right = (start + x + point.x + lean) * pixels;
                    auto down = (baseline - point.y) * pixels;
                    point = {position.x * pixelsPerUnit + right * cosine - down * sine,
                             position.y * pixelsPerUnit + right * sine + down * cosine};
                }

                result.push_back(std::move(outline));
            }
        };

        walkLine(line, glyphs, options.letterSpacing, place);
        baseline += options.lineHeight;
    }

    return result;
}
} // namespace Avenger
