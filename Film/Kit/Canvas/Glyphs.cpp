#include "Film/Kit/Canvas/Glyphs.h"

#include <algorithm>
#include <string>
#include <string_view>

namespace Avenger
{
namespace
{
constexpr auto cap = GlyphMetrics::capHeight;
constexpr auto small = GlyphMetrics::xHeight;
constexpr auto ascender = 0.74f;
constexpr auto descender = -0.2f;

// Round letters stand out by this much, or they would look smaller.
constexpr auto overshoot = 0.011f;

constexpr auto level = GlyphCut::Level;
constexpr auto uprightCut = GlyphCut::Upright;
constexpr auto square = GlyphCut::Square;

// Draws one glyph with its ink starting at x = 0.
class GlyphMaker
{
public:
    explicit GlyphMaker(const GlyphStyle& style)
        : bold(style.bold)
        , strength(std::max(style.bold ? 1.f : 0.f, style.reinforcement))
        , capital {pick(0.048f, 0.075f), pick(0.042f, 0.062f)}
        , lower {pick(0.045f, 0.07f), pick(0.039f, 0.056f)}
    {
    }

    Glyph make(char32_t character)
    {
        if (!letter(character) && !lowerCase(character) && !digit(character)
            && !punctuation(character) && !symbol(character))
        {
            g.rectangle({0.f, 0.f, 0.5f, 0.05f});
            g.rectangle({0.f, cap - 0.05f, 0.5f, cap});
            g.rectangle({0.f, 0.f, 0.05f, cap});
            g.rectangle({0.45f, 0.f, 0.5f, cap});
            finish(0.5f, 0.05f, 0.05f);
            known = false;
        }

        auto glyph = Glyph {};
        auto placed = GlyphDrawing {};
        placed.add(g, 1.f, {before, 0.f});
        glyph.outlines = placed.getOutlines();
        glyph.advance = advance;
        return glyph;
    }

    bool isKnown() const { return known; }

private:
    float pick(float regular, float heavy) const
    {
        return regular + (heavy - regular) * strength;
    }

    // Widths follow the weight only, never the reinforcement.
    float wide(float regular, float heavy) const { return bold ? heavy : regular; }

    bool finish(float width, float left, float right)
    {
        before = left;
        advance = left + width + right;
        return true;
    }

    // Room beside an upright, a round and a slanting side.
    float straightSide() const { return wide(0.078f, 0.066f); }
    float roundSide() const { return wide(0.046f, 0.038f); }
    float slantSide() const { return wide(0.014f, 0.01f); }

    float smallStraight() const { return wide(0.068f, 0.056f); }
    float smallRound() const { return wide(0.041f, 0.034f); }

    static GlyphBox outer(float width, float bottom, float top)
    {
        return {0.f, bottom - overshoot, width, top + overshoot};
    }

    // An S filling a height from the baseline.
    void drawS(const GlyphPen& pen, float width, float height)
    {
        auto l = pen.upright;
        auto r = width - pen.upright;
        auto b = pen.level - overshoot;
        auto t = height + overshoot - pen.level;
        auto middle = (b + t) * 0.5f + 0.012f * height;
        auto in = 0.022f * width;
        auto upper = GlyphBox {l + in, middle, r - in, t};
        auto lowerBowl = GlyphBox {l, b, r, middle};
        auto from = (middle + t) * 0.5f;
        auto to = (middle + b) * 0.5f;
        auto bend = (from - to) * 0.86f;

        auto path = GlyphPath::arc(upper, 0.36f, 2.f);
        path.cubic({l + in, from - bend}, {r, to + bend}, {r, to})
            .along(lowerBowl, 4.f, 2.34f);
        g.stroke(pen, path);
    }

    void drawBowlLetter(float width, float top, float bottom, bool stemOnLeft)
    {
        auto p = lower;
        auto stem = stemOnLeft ? p.upright : width - p.upright;
        g.upright(p, stem, bottom, top);

        auto bowl = outer(width, 0.f, small).inset(p);
        auto start = stemOnLeft ? 2.f : 0.f;
        g.stroke(p, GlyphPath::arc(bowl, start, start + 4.f), {joint(), joint()});
    }

    // How thin a round stroke gets where it joins an upright.
    float joint() const { return pick(0.78f, 0.62f); }

    // From an upright's foot at `x` over an arch back to the upright at `from`.
    void drawArch(float from, float x)
    {
        auto p = lower;
        auto top = small + overshoot - p.level;
        auto spring = small - std::min(0.21f, (x - from) * 0.62f);
        auto path = GlyphPath {x, 0.f};
        path.line(x, spring)
            .uprightToLevel((from + x) * 0.5f + 0.012f, top)
            .levelToUpright(from, spring - 0.03f);
        g.stroke(p, path, {1.f, joint()});
    }

    void drawArms(const GlyphPen& p, float width, float height, float knee)
    {
        auto x = p.upright;
        auto armTop = Vec2 {width - 0.012f, height};
        auto top = levelWidth(p, {x, knee}, armTop);
        armTop.x -= top * 0.5f;
        g.slanted(p, {x, knee}, armTop, uprightCut, level);

        auto share = 0.3f;
        auto hip = Vec2 {x + (armTop.x - x) * share, knee + (height - knee) * share};
        auto foot = Vec2 {width, 0.f};
        foot.x -= levelWidth(p, hip, foot) * 0.5f;
        g.slanted(p, hip, foot, square, level);
    }

    bool letter(char32_t c)
    {
        const auto p = capital;
        const auto h = p.upright;
        const auto v = p.level;
        const auto s = straightSide();
        const auto r = roundSide();
        const auto d = slantSide();

        switch (c)
        {
            case U'A':
            {
                auto w = wide(0.665f, 0.72f);
                auto flat = h * 2.05f;
                g.vee(p, 0.f, w, 0.f, cap, flat);
                auto y = cap * 0.265f;
                auto in = (w - flat) * 0.5f * y / cap + h * 0.8f;
                g.level(p, y, in, w - in);
                return finish(w, d, d);
            }
            case U'B':
            {
                auto w = wide(0.575f, 0.63f);
                auto middle = cap * 0.53f;
                auto waist = w - 0.03f;
                auto upper = (cap - v - middle) * 0.5f;
                auto under = (middle - v) * 0.5f;
                g.upright(p, h, 0.f, cap);
                auto top = GlyphPath {h, cap - v};
                top.line(waist - h - upper * 1.1f, cap - v)
                    .levelToUpright(waist - h, middle + upper)
                    .uprightToLevel(waist - h - upper * 1.1f, middle)
                    .line(h, middle);
                g.stroke(p, top);
                auto bottom = GlyphPath {h, middle};
                bottom.line(w - h - under * 1.1f, middle)
                    .levelToUpright(w - h, v + under)
                    .uprightToLevel(w - h - under * 1.1f, v)
                    .line(h, v);
                g.stroke(p, bottom);
                return finish(w, s, r);
            }
            case U'C':
            {
                auto w = wide(0.655f, 0.69f);
                g.stroke(p, GlyphPath::arc(outer(w, 0.f, cap).inset(p), 0.4f, 3.6f));
                return finish(w - 0.01f, r, r * 0.8f);
            }
            case U'D':
            {
                auto w = wide(0.635f, 0.675f);
                auto path = GlyphPath {h, cap - v};
                path.line(w * 0.42f, cap - v)
                    .levelToUpright(w - h, cap * 0.5f)
                    .uprightToLevel(w * 0.42f, v)
                    .line(h, v);
                g.upright(p, h, 0.f, cap);
                g.stroke(p, path);
                return finish(w, s, r);
            }
            case U'E':
            case U'F':
            {
                auto w = c == U'E' ? wide(0.51f, 0.55f) : wide(0.485f, 0.525f);
                g.upright(p, h, 0.f, cap);
                g.level(p, cap - v, 0.f, w);
                g.level(p, cap * 0.52f, 0.f, w * 0.92f);

                if (c == U'E')
                    g.level(p, v, 0.f, w);

                return finish(w, s, r * 0.8f);
            }
            case U'G':
            {
                auto w = wide(0.685f, 0.725f);
                auto oval = outer(w, 0.f, cap).inset(p);
                auto centre = (oval.top + oval.bottom) * 0.5f;
                auto path = GlyphPath::arc(oval, 0.42f, 3.f);
                path.levelToUpright(oval.right, centre - 2.f * v)
                    .line(oval.right, centre);
                g.stroke(p, path);
                g.level(p, centre - v, w * 0.55f, w);
                return finish(w, r, s * 0.85f);
            }
            case U'H':
            {
                auto w = wide(0.6f, 0.64f);
                g.upright(p, h, 0.f, cap);
                g.upright(p, w - h, 0.f, cap);
                g.level(p, cap * 0.52f, h, w - h);
                return finish(w, s, s);
            }
            case U'I':
                g.upright(p, h, 0.f, cap);
                return finish(2.f * h, s, s);
            case U'J':
            {
                auto w = wide(0.45f, 0.5f);
                auto oval = GlyphBox {h, v - overshoot, w - h, 0.38f};
                auto path = GlyphPath {w - h, cap};
                path.line(w - h, (oval.top + oval.bottom) * 0.5f).along(oval, 4.f, 2.12f);
                g.stroke(p, path);
                return finish(w, d * 2.f, s);
            }
            case U'K':
            {
                auto w = wide(0.62f, 0.68f);
                g.upright(p, h, 0.f, cap);
                drawArms(p, w, cap, cap * 0.34f);
                return finish(w, s, d);
            }
            case U'L':
            {
                auto w = wide(0.475f, 0.515f);
                g.upright(p, h, 0.f, cap);
                g.level(p, v, 0.f, w);
                return finish(w, s, d * 1.5f);
            }
            case U'M':
            {
                auto w = wide(0.74f, 0.82f);
                g.upright(p, h, 0.f, cap);
                g.upright(p, w - h, 0.f, cap);
                g.vee(p.times(0.94f), 0.f, w, cap, 0.f, h * 1.9f);
                return finish(w, s, s);
            }
            case U'N':
            {
                auto w = wide(0.605f, 0.65f);
                auto half = levelWidth(p, {h, cap}, {w - h, 0.f}) * 0.5f;
                g.upright(p, h, 0.f, cap);
                g.upright(p, w - h, 0.f, cap);
                g.slanted(p, {half, cap}, {w - half, 0.f}, level, level);
                return finish(w, s, s);
            }
            case U'O':
            case U'Q':
            {
                auto w = wide(0.725f, 0.755f);
                g.ring(p, outer(w, 0.f, cap));

                if (c == U'Q')
                    g.slanted(
                        p, {w * 0.58f, 0.19f}, {w - 0.045f, -0.02f}, square, square);

                return finish(w, r, r);
            }
            case U'P':
            case U'R':
            {
                auto w = c == U'P' ? wide(0.56f, 0.61f) : wide(0.585f, 0.645f);
                auto edge = c == U'P' ? w : w - 0.025f;
                auto bottom = cap * (c == U'P' ? 0.45f : 0.47f);
                auto half = (cap - v - bottom) * 0.5f;
                auto path = GlyphPath {h, cap - v};
                path.line(edge - h - half * 1.08f, cap - v)
                    .levelToUpright(edge - h, bottom + half)
                    .uprightToLevel(edge - h - half * 1.08f, bottom)
                    .line(h, bottom);
                g.upright(p, h, 0.f, cap);
                g.stroke(p, path);

                if (c == U'P')
                    return finish(w, s, r * 0.7f);

                auto hip = Vec2 {w * 0.5f, bottom};
                auto foot = Vec2 {w, 0.f};
                foot.x -= levelWidth(p, hip, foot) * 0.5f;
                g.slanted(p, hip, foot, level, level);
                return finish(w, s, d * 1.5f);
            }
            case U'S':
            {
                auto w = wide(0.57f, 0.62f);
                drawS(p, w, cap);
                return finish(w, r * 0.9f, r * 0.9f);
            }
            case U'T':
            {
                auto w = wide(0.575f, 0.62f);
                g.upright(p, w * 0.5f, 0.f, cap);
                g.level(p, cap - v, 0.f, w);
                return finish(w, d * 1.4f, d * 1.4f);
            }
            case U'U':
            {
                auto w = wide(0.6f, 0.64f);
                auto path = GlyphPath {h, cap};
                path.line(h, 0.25f)
                    .uprightToLevel(w * 0.5f, v - overshoot)
                    .levelToUpright(w - h, 0.25f)
                    .line(w - h, cap);
                g.stroke(p, path);
                return finish(w, s * 0.94f, s * 0.94f);
            }
            case U'V':
            {
                auto w = wide(0.64f, 0.7f);
                g.vee(p, 0.f, w, cap, 0.f, h * 2.05f);
                return finish(w, d, d);
            }
            case U'W':
            {
                auto w = wide(0.93f, 1.f);
                drawDoubleVee(p, w, cap);
                return finish(w, d, d);
            }
            case U'X':
            {
                auto w = wide(0.63f, 0.69f);
                drawCross(p, w, cap);
                return finish(w, d, d);
            }
            case U'Y':
            {
                auto w = wide(0.63f, 0.68f);
                auto joinY = cap * 0.38f;
                auto half = levelWidth(p, {0.f, cap}, {w * 0.5f - h, joinY});
                auto crotch = cap
                              - (w * 0.5f - half) / (w * 0.5f - h) * (cap - joinY);
                g.polygon({{0.f, cap},
                           {half, cap},
                           {w * 0.5f, crotch},
                           {w - half, cap},
                           {w, cap},
                           {w * 0.5f + h, joinY},
                           {w * 0.5f + h, 0.f},
                           {w * 0.5f - h, 0.f},
                           {w * 0.5f - h, joinY}});
                return finish(w, d * 0.7f, d * 0.7f);
            }
            case U'Z':
            {
                auto w = wide(0.575f, 0.62f);
                drawZ(p, w, cap);
                return finish(w, r * 0.7f, r * 0.7f);
            }
            default:
                return false;
        }
    }

    void drawDoubleVee(const GlyphPen& p, float w, float height)
    {
        auto pen = p.times(0.95f);
        auto flat = p.upright * 1.9f;
        auto half = levelWidth(pen, {0.f, height}, {w * 0.25f, 0.f}) * 0.5f;
        g.vee(pen, 0.f, w * 0.5f + half, height, 0.f, flat);
        g.vee(pen, w * 0.5f - half, w, height, 0.f, flat);
    }

    void drawCross(const GlyphPen& p, float w, float height)
    {
        auto in = 0.012f;
        auto top = levelWidth(p, {in, height}, {w, 0.f}) * 0.5f;
        g.slanted(p, {in + top, height}, {w - top, 0.f}, level, level);
        g.slanted(p, {w - in - top, height}, {top, 0.f}, level, level);
    }

    void drawZ(const GlyphPen& p, float w, float height)
    {
        auto half = levelWidth(p, {0.f, 0.f}, {w, height}) * 0.5f;
        g.level(p, height - p.level, 0.012f, w);
        g.level(p, p.level, 0.f, w);
        g.slanted(p, {half, 0.f}, {w - half, height}, level, level);
    }

    bool lowerCase(char32_t c)
    {
        const auto p = lower;
        const auto h = p.upright;
        const auto v = p.level;
        const auto s = smallStraight();
        const auto r = smallRound();
        const auto d = slantSide();
        const auto bottom = v - overshoot;
        const auto top = small + overshoot - v;

        switch (c)
        {
            case U'a':
            {
                auto w = wide(0.455f, 0.5f);
                auto stem = w - h;
                auto arch = GlyphBox {h + 0.012f, top - 0.3f, stem, top};
                auto path = GlyphPath {stem, 0.f};
                path.line(stem, top - 0.15f).along(arch, 0.f, 1.7f);
                g.stroke(p, path);

                auto lid = 0.3f;
                auto bowl = GlyphPath {stem, lid};
                bowl.line(h + 0.15f, lid)
                    .levelToUpright(h, (lid + bottom) * 0.5f)
                    .uprightToLevel(h + 0.135f, bottom)
                    .levelToUpright(stem, 0.19f);
                g.stroke(p, bowl, {1.f, joint()});
                return finish(w, r, s * 0.95f);
            }
            case U'b':
            case U'p':
                drawBowlLetter(smallWidth(),
                               c == U'b' ? ascender : small,
                               c == U'b' ? 0.f : descender,
                               true);
                return finish(smallWidth(), s, r);
            case U'd':
            case U'q':
                drawBowlLetter(smallWidth(),
                               c == U'd' ? ascender : small,
                               c == U'd' ? 0.f : descender,
                               false);
                return finish(smallWidth(), r, s);
            case U'c':
            {
                auto w = wide(0.475f, 0.51f);
                g.stroke(p, GlyphPath::arc(outer(w, 0.f, small).inset(p), 0.4f, 3.6f));
                return finish(w - 0.01f, r, r * 0.6f);
            }
            case U'e':
            {
                auto w = wide(0.495f, 0.53f);
                auto oval = outer(w, 0.f, small).inset(p);
                auto centre = (oval.top + oval.bottom) * 0.5f;
                auto bar = p.times(0.92f);
                auto path = GlyphPath {oval.right, centre - bar.level};
                path.line(oval.right, centre).along(oval, 0.f, 3.62f);
                g.stroke(p, path);
                g.level(bar, centre, h, oval.right);
                return finish(w, r, r);
            }
            case U'f':
            {
                auto w = wide(0.305f, 0.35f);
                auto stem = 0.075f + h;
                auto path = GlyphPath {stem, 0.f};
                path.line(stem, ascender - v - 0.13f)
                    .uprightToLevel(stem + 0.125f, ascender - v)
                    .line(w, ascender - v);
                g.stroke(p, path);
                g.level(p, small - v, 0.f, w - 0.01f);
                return finish(w, d, d * 0.5f);
            }
            case U'g':
            {
                auto w = smallWidth();
                auto oval = GlyphBox {h + 0.01f, descender + v - 0.005f, w - h, 0.13f};
                drawBowlLetter(w, small, 0.05f, false);
                auto path = GlyphPath {w - h, small};
                path.line(w - h, (oval.top + oval.bottom) * 0.5f).along(oval, 4.f, 2.45f);
                g.stroke(p, path);
                return finish(w, r, s);
            }
            case U'h':
            case U'n':
            {
                auto w = wide(0.468f, 0.51f);
                g.upright(p, h, 0.f, c == U'h' ? ascender : small);
                drawArch(h, w - h);
                return finish(w, s, s * 0.95f);
            }
            case U'i':
                g.upright(p, h, 0.f, small);
                g.upright(p.times(1.08f), h, cap - 2.2f * h, cap);
                return finish(2.f * h, s, s);
            case U'j':
            {
                auto stem = 0.1f + h;
                auto path = GlyphPath {stem, small};
                path.line(stem, descender + v + 0.11f)
                    .uprightToLevel(stem - 0.1f, descender + v)
                    .line(0.f, descender + v);
                g.stroke(p, path);
                g.upright(p.times(1.08f), stem, cap - 2.2f * h, cap);
                return finish(stem + h, 0.f, s);
            }
            case U'k':
            {
                auto w = wide(0.475f, 0.535f);
                g.upright(p, h, 0.f, ascender);
                drawArms(p, w, small, small * 0.33f);
                return finish(w, s, d);
            }
            case U'l':
                g.upright(p, h, 0.f, ascender);
                return finish(2.f * h, s, s);
            case U'm':
            {
                auto w = wide(0.755f, 0.825f);
                g.upright(p, h, 0.f, small);
                drawArch(h, w * 0.5f);
                drawArch(w * 0.5f, w - h);
                return finish(w, s, s * 0.95f);
            }
            case U'o':
            {
                auto w = wide(0.525f, 0.56f);
                g.ring(p, outer(w, 0.f, small));
                return finish(w, r, r);
            }
            case U'r':
            {
                auto w = wide(0.29f, 0.34f);
                g.upright(p, h, 0.f, small);
                auto path = GlyphPath {w, top};
                path.line(w - 0.03f, top).levelToUpright(h, small - 0.22f);
                g.stroke(p, path, {1.f, joint()});
                return finish(w, s, d * 0.5f);
            }
            case U's':
            {
                auto w = wide(0.435f, 0.485f);
                drawS(p, w, small);
                return finish(w, r * 0.85f, r * 0.85f);
            }
            case U't':
            {
                auto w = wide(0.305f, 0.35f);
                auto stem = 0.08f + h;
                auto path = GlyphPath {stem, 0.665f};
                path.line(stem, bottom + 0.12f)
                    .uprightToLevel(stem + 0.115f, bottom + 0.008f)
                    .line(w, bottom + 0.008f);
                g.stroke(p, path);
                g.level(p, small - v, 0.f, w - 0.005f);
                return finish(w, d, d * 1.5f);
            }
            case U'u':
            {
                auto w = wide(0.468f, 0.51f);
                g.upright(p, h, 0.f, small);
                drawArch(h, w - h);
                g.turnOver(w, small);
                return finish(w, s * 0.95f, s);
            }
            case U'v':
            {
                auto w = wide(0.485f, 0.54f);
                g.vee(p, 0.f, w, small, 0.f, h * 2.05f);
                return finish(w, d, d);
            }
            case U'w':
            {
                auto w = wide(0.725f, 0.8f);
                drawDoubleVee(p, w, small);
                return finish(w, d, d);
            }
            case U'x':
            {
                auto w = wide(0.48f, 0.535f);
                drawCross(p, w, small);
                return finish(w, d, d);
            }
            case U'y':
            {
                auto w = wide(0.485f, 0.54f);
                auto flat = h * 2.05f;
                g.vee(p, 0.f, w, small, 0.f, flat);
                auto outerTop = Vec2 {w, small};
                auto outerFoot = Vec2 {(w + flat) * 0.5f, 0.f};
                auto half = levelWidth(p, outerTop, outerFoot) * 0.5f;
                auto lean = (outerTop.x - outerFoot.x) / small;
                g.slanted(p,
                          {outerTop.x - half, small},
                          {outerFoot.x - half + lean * descender, descender},
                          level,
                          level);
                return finish(w, d, d);
            }
            case U'z':
            {
                auto w = wide(0.445f, 0.49f);
                drawZ(p, w, small);
                return finish(w, r * 0.7f, r * 0.7f);
            }
            default:
                return false;
        }
    }

    float smallWidth() const { return wide(0.51f, 0.55f); }

    // Digits all take the same room, so columns of them line up.
    float digitRoom() const { return wide(0.568f, 0.61f); }

    bool finishDigit(float width)
    {
        auto side = (digitRoom() - width) * 0.5f;
        return finish(width, side, side);
    }

    bool digit(char32_t c)
    {
        const auto p = capital.times(0.97f);
        const auto h = p.upright;
        const auto v = p.level;
        const auto w = wide(0.5f, 0.55f);
        const auto bottom = v - overshoot;
        const auto top = cap + overshoot - v;

        switch (c)
        {
            case U'0':
                g.ring(p, outer(w, 0.f, cap));
                return finishDigit(w);
            case U'1':
            {
                auto stem = 0.19f + h;
                auto width = stem + h;
                auto flag = levelWidth(p, {0.f, 0.f}, {0.18f, 0.12f});
                g.upright(p, stem, 0.f, cap);
                g.polygon({{0.f, cap - 0.165f},
                           {stem - h * 0.4f, cap},
                           {stem, cap},
                           {stem, cap - flag * 0.6f},
                           {0.f, cap - 0.165f - 2.2f * v}});
                return finish(width, 0.09f, digitRoom() - 0.09f - width);
            }
            case U'2':
            {
                auto oval = GlyphBox {h + 0.01f, top - 0.38f, w - h - 0.012f, top};
                auto path = GlyphPath::arc(oval, 1.88f, 0.f);
                path.cubic({oval.right, top - 0.36f},
                           {h, 2.f * v + 0.14f},
                           {h, 2.f * v})
                    .line(h, 0.f);
                g.stroke(p, path);
                g.level(p, v, 0.f, w);
                return finishDigit(w);
            }
            case U'3':
            {
                auto middle = cap * 0.525f;
                auto upper = GlyphBox {h + 0.018f, middle, w - h - 0.024f, top};
                auto under = GlyphBox {h, bottom, w - h, middle};
                g.stroke(p, GlyphPath::arc(upper, 1.75f, -1.f).line(w * 0.36f, middle));
                auto path = GlyphPath {w * 0.36f, middle};
                path.line(w * 0.5f, middle).along(under, 1.f, -1.78f);
                g.stroke(p, path);
                return finishDigit(w);
            }
            case U'4':
            {
                auto width = w + 0.03f;
                auto stem = width - 0.09f - h;
                auto bar = cap * 0.235f;
                auto foot = Vec2 {0.f, bar + v * 0.98f};
                auto head = Vec2 {stem - h * 0.9f, cap};
                auto half = levelWidth(p, foot, head) * 0.5f;
                g.upright(p, stem, 0.f, cap);
                g.level(p, bar, 0.f, width);

                // Down into the bar, so that no seam shows.
                g.polygon({{0.f, bar},
                           foot,
                           {stem + h - 2.f * half, cap},
                           {stem + h, cap},
                           {2.f * half, foot.y},
                           {2.f * half, bar}});
                return finishDigit(width);
            }
            case U'5':
            {
                auto left = 0.05f;
                auto under = GlyphBox {h, bottom, w - h, 0.455f};
                g.level(p, cap - v, left + h, w - 0.03f);
                g.slanted(p, {left + h, cap}, {left + h - 0.022f, 0.3f}, level, square);
                g.stroke(p, GlyphPath::arc(under, 1.78f, -1.75f), {0.8f, 1.f});
                return finishDigit(w);
            }
            case U'6':
            case U'9':
            {
                auto ringTop = 0.465f;
                auto oval = GlyphBox {h, 0.f, w - h + 0.012f, top};
                auto west = ringTop * 0.5f;
                g.ring(p, {0.f, -overshoot, w, ringTop});
                oval.bottom = 2.f * 0.36f - top;
                auto path = GlyphPath::arc(oval, 0.52f, 2.f);
                path.line(h, west);
                g.stroke(p, path);

                if (c == U'9')
                    g.turnOver(w, cap);

                return finishDigit(w);
            }
            case U'7':
            {
                auto half = levelWidth(p, {w * 0.2f, 0.f}, {w, cap}) * 0.5f;
                g.level(p, cap - v, 0.f, w);
                g.slanted(p, {w * 0.14f + half, 0.f}, {w - half, cap}, level, level);
                return finishDigit(w);
            }
            case U'8':
            {
                auto middle = cap * 0.525f;
                g.ring(p, {0.024f, middle - v, w - 0.024f, cap + overshoot});
                g.ring(p, {0.f, -overshoot, w, middle + v});
                return finishDigit(w);
            }
            default:
                return false;
        }
    }

    // The side of the square that dots are.
    float dotSize() const { return capital.upright * 2.15f; }

    void drawDot(float left, float bottom)
    {
        g.rectangle({left, bottom, left + dotSize(), bottom + dotSize()});
    }

    GlyphDrawing makeComma() const
    {
        auto dot = dotSize();
        auto comma = GlyphDrawing {};
        comma.polygon({{0.f, dot},
                       {dot, dot},
                       {dot, dot * 0.12f},
                       {dot * 0.62f, -dot * 0.85f},
                       {dot * 0.1f, -dot * 0.85f},
                       {dot * 0.42f, 0.f},
                       {0.f, 0.f}});
        return comma;
    }

    bool drawQuotes(int count, bool opening)
    {
        auto comma = makeComma();
        auto dot = dotSize();

        if (opening)
            comma.turnOver(dot, dot * 0.15f);

        for (int i = 0; i < count; ++i)
            g.add(comma, 0.92f, {static_cast<float>(i) * dot * 1.5f, cap - dot * 0.92f});

        auto width = dot * (0.92f + 1.5f * static_cast<float>(count - 1));
        return finish(width, 0.05f, 0.05f);
    }

    bool punctuation(char32_t c)
    {
        const auto p = capital;
        const auto h = p.upright;
        const auto v = p.level;
        const auto dot = dotSize();
        const auto side = wide(0.075f, 0.065f);
        const auto high = 0.75f;
        const auto low = -0.17f;

        switch (c)
        {
            case U' ':
            case U'\u00a0':
                return finish(wide(0.25f, 0.24f), 0.f, 0.f);
            case U'.':
                drawDot(0.f, 0.f);
                return finish(dot, side, side);
            case U',':
                g.add(makeComma(), 1.f, {});
                return finish(dot, side, side);
            case U':':
                drawDot(0.f, 0.f);
                drawDot(0.f, small - dot);
                return finish(dot, side, side);
            case U';':
                g.add(makeComma(), 1.f, {});
                drawDot(0.f, small - dot);
                return finish(dot, side, side);
            case U'\u2026':
                for (int i = 0; i < 3; ++i)
                    drawDot(static_cast<float>(i) * 0.3f, 0.f);

                return finish(0.6f + dot, side, side);
            case U'\u00b7':
                drawDot(0.f, 0.3f);
                return finish(dot, side, side);
            case U'\u2022':
                g.disc({0.f, 0.22f, 0.27f, 0.49f});
                return finish(0.27f, side, side);
            case U'!':
                g.polygon({{0.f, cap},
                           {dot, cap},
                           {dot * 0.82f, 0.2f},
                           {dot * 0.18f, 0.2f}});
                drawDot(0.f, 0.f);
                return finish(dot, side * 1.1f, side * 1.1f);
            case U'?':
            {
                auto w = wide(0.475f, 0.53f);
                auto oval = GlyphBox {h, cap + overshoot - v - 0.36f, w - h, cap + overshoot - v};
                auto stem = w * 0.47f;
                auto path = GlyphPath::arc(oval, 1.85f, 0.f);
                auto bend = (oval.top + oval.bottom) * 0.5f;
                path.cubic({oval.right, bend - 0.15f},
                           {stem, bend - 0.12f},
                           {stem, 0.225f})
                    .line(stem, 0.195f);
                g.stroke(p, path);
                drawDot(stem - dot * 0.5f, 0.f);
                return finish(w, 0.04f, 0.04f);
            }
            case U'\'':
            case U'"':
            {
                auto count = c == U'"' ? 2 : 1;

                for (int i = 0; i < count; ++i)
                {
                    auto x = static_cast<float>(i) * dot * 1.5f;
                    g.polygon({{x, cap},
                               {x + dot * 0.94f, cap},
                               {x + dot * 0.76f, cap - 0.25f},
                               {x + dot * 0.18f, cap - 0.25f}});
                }

                return finish(dot * (count == 2 ? 2.44f : 0.94f), 0.06f, 0.06f);
            }
            case U'\u2018':
                return drawQuotes(1, true);
            case U'\u2019':
                return drawQuotes(1, false);
            case U'\u201c':
                return drawQuotes(2, true);
            case U'\u201d':
                return drawQuotes(2, false);
            case U'-':
                g.level(p, 0.275f, 0.f, 0.26f);
                return finish(0.26f, 0.05f, 0.05f);
            case U'\u2013':
                g.level(p.times(0.95f), 0.275f, 0.f, 0.5f);
                return finish(0.5f, 0.03f, 0.03f);
            case U'\u2014':
                g.level(p.times(0.95f), 0.275f, 0.f, 0.9f);
                return finish(0.9f, 0.03f, 0.03f);
            case U'_':
                g.level(p.times(0.8f), -0.12f, 0.f, 0.5f);
                return finish(0.5f, 0.f, 0.f);
            case U'/':
            case U'\\':
            {
                auto w = wide(0.33f, 0.37f);
                auto half = levelWidth(p.times(0.9f), {0.f, 0.f}, {w, cap}) * 0.5f;
                auto foot = c == U'/' ? half : w - half;
                g.slanted(p.times(0.9f), {foot, -0.05f}, {w - foot, high}, level, level);
                return finish(w, 0.01f, 0.01f);
            }
            case U'|':
                g.upright(p.times(0.8f), h * 0.8f, low, high);
                return finish(h * 1.6f, 0.09f, 0.09f);
            case U'(':
            case U')':
            {
                auto w = wide(0.215f, 0.25f);
                auto path = GlyphPath {w - h * 0.95f, high};
                path.cubic({h * 0.72f, 0.55f}, {h * 0.72f, 0.03f}, {w - h * 0.95f, low});
                g.stroke(p.times(0.93f), path);

                if (c == U')')
                    g.turnOver(w, high + low);

                return c == U'(' ? finish(w, 0.05f, 0.03f) : finish(w, 0.03f, 0.05f);
            }
            case U'[':
            case U']':
            {
                auto w = wide(0.2f, 0.24f);
                g.upright(p, h, low, high);
                g.level(p, high - v, 0.f, w);
                g.level(p, low + v, 0.f, w);

                if (c == U']')
                    g.turnOver(w, high + low);

                return c == U'[' ? finish(w, 0.075f, 0.03f) : finish(w, 0.03f, 0.075f);
            }
            case U'{':
            case U'}':
            {
                auto w = wide(0.28f, 0.33f);
                auto x = 0.09f + h;
                auto middle = (high + low) * 0.5f;
                auto pen = p.times(0.93f);
                auto upper = GlyphPath {w, high - v};
                upper.line(w - 0.03f, high - v)
                    .levelToUpright(x, high - v - 0.11f)
                    .line(x, middle + 0.11f)
                    .uprightToLevel(0.f, middle);
                auto under = GlyphPath {w, low + v};
                under.line(w - 0.03f, low + v)
                    .levelToUpright(x, low + v + 0.11f)
                    .line(x, middle - 0.11f)
                    .uprightToLevel(0.f, middle);
                g.stroke(pen, upper);
                g.stroke(pen, under);

                if (c == U'}')
                    g.turnOver(w, high + low);

                return finish(w, 0.03f, 0.03f);
            }
            default:
                return false;
        }
    }

    bool symbol(char32_t c)
    {
        const auto p = capital.times(0.93f);
        const auto h = p.upright;
        const auto v = p.level;

        // Signs of arithmetic stand on this line, as wide as this.
        const auto axis = 0.315f;
        const auto w = 0.5f;
        const auto side = 0.045f;

        switch (c)
        {
            case U'+':
                g.level(p, axis, 0.f, w);
                g.upright(p.times(v / h * 1.05f), w * 0.5f, axis - w * 0.5f, axis + w * 0.5f);
                return finish(w, side, side);
            case U'=':
                g.level(p, axis + 0.095f, 0.f, w);
                g.level(p, axis - 0.095f, 0.f, w);
                return finish(w, side, side);
            case U'\u00d7':
            {
                auto reach = 0.17f;
                g.slanted(p, {0.21f - reach, axis - reach}, {0.21f + reach, axis + reach}, square, square);
                g.slanted(p, {0.21f - reach, axis + reach}, {0.21f + reach, axis - reach}, square, square);
                return finish(0.42f, side, side);
            }
            case U'<':
            case U'>':
            {
                auto tip = Vec2 {0.02f, axis};
                g.slanted(p, tip, {w - 0.01f, axis + 0.215f}, uprightCut, uprightCut);
                g.slanted(p, tip, {w - 0.01f, axis - 0.215f}, uprightCut, uprightCut);

                if (c == U'>')
                    g.turnOver(w, axis * 2.f);

                return finish(w, side, side);
            }
            case U'~':
            {
                auto path = GlyphPath {h, axis - 0.055f};
                path.cubic({h + 0.08f, axis + 0.19f},
                           {w - h - 0.08f, axis - 0.19f},
                           {w - h, axis + 0.055f});
                g.stroke(p, path);
                return finish(w, side, side);
            }
            case U'^':
                g.vee(p, 0.f, 0.42f, 0.4f, cap, h * 2.05f);
                return finish(0.42f, side, side);
            case U'*':
            {
                auto centre = Vec2 {0.17f, cap - 0.16f};
                auto pen = p.times(0.8f);
                g.upright(pen, centre.x, centre.y - 0.16f, centre.y + 0.16f);

                for (auto lean: {-1.f, 1.f})
                    g.slanted(pen,
                              {centre.x - 0.139f, centre.y - 0.08f * lean},
                              {centre.x + 0.139f, centre.y + 0.08f * lean},
                              square,
                              square);

                return finish(0.34f, side, side);
            }
            case U'%':
            {
                auto width = wide(0.8f, 0.88f);
                auto ringWidth = wide(0.34f, 0.385f);
                auto pen = p.times(0.86f);
                g.ring(pen, {0.f, cap - 0.36f, ringWidth, cap + overshoot});
                g.ring(pen, {width - ringWidth, -overshoot, width, 0.36f});
                g.slanted(pen, {width * 0.27f, 0.f}, {width * 0.73f, cap}, level, level);
                return finish(width, side, side);
            }
            case U'#':
            {
                auto pen = p.times(0.86f);
                auto width = 0.56f;

                for (auto x: {0.13f, 0.34f})
                    g.slanted(pen, {x, 0.f}, {x + 0.1f, cap}, level, level);

                g.level(pen, cap * 0.33f, 0.f, width - 0.035f);
                g.level(pen, cap * 0.67f, 0.035f, width);
                return finish(width, side * 0.6f, side * 0.6f);
            }
            case U'$':
            {
                auto width = wide(0.54f, 0.59f);
                drawS(p, width, cap);
                g.upright(p.times(0.75f), width * 0.5f, cap - 0.07f, cap + 0.044f);
                g.upright(p.times(0.75f), width * 0.5f, -0.085f, 0.07f);
                return finish(width, side, side);
            }
            case U'&':
                return drawAmpersand();
            case U'@':
                return drawAt();
            case U'\u00a9':
            {
                auto pen = p.times(0.62f);
                auto width = 0.78f;
                g.ring(pen, {0.f, -0.032f, width, cap + 0.032f});
                g.stroke(pen.times(1.15f),
                         GlyphPath::arc({0.24f, 0.19f, 0.54f, cap - 0.19f}, 0.45f, 3.55f));
                return finish(width, side, side);
            }
            case U'\u00b0':
                g.ring(p.times(0.8f), {0.f, cap - 0.25f, 0.26f, cap + overshoot});
                return finish(0.26f, side, side);
            case U'\u20ac':
            {
                auto width = wide(0.6f, 0.65f);
                auto in = 0.07f;
                auto oval = GlyphBox {in, -overshoot, width + 0.02f, cap + overshoot};
                g.stroke(p, GlyphPath::arc(oval.inset(p), 0.5f, 3.5f));
                g.level(p.times(0.85f), cap * 0.6f, 0.f, width * 0.68f);
                g.level(p.times(0.85f), cap * 0.4f, 0.f, width * 0.64f);
                return finish(width, 0.01f, 0.02f);
            }
            case U'\u00a3':
            {
                auto width = wide(0.52f, 0.57f);
                auto stem = 0.1f + h;
                auto top = cap + overshoot - v;
                auto path = GlyphPath::arc({stem, top - 0.36f, width - h, top}, 0.25f, 2.f);
                path.line(stem, 0.f);
                g.stroke(p, path);
                g.level(p, v, 0.f, width);
                g.level(p, cap * 0.46f, 0.f, width * 0.76f);
                return finish(width, 0.02f, 0.02f);
            }
            case U'\u2192':
            case U'\u2190':
            {
                auto width = 0.72f;
                auto tip = Vec2 {width - 0.05f, axis};
                g.level(p, axis, 0.f, width - 0.07f);
                g.slanted(p, tip, {width - 0.27f, axis + 0.2f}, uprightCut, square);
                g.slanted(p, tip, {width - 0.27f, axis - 0.2f}, uprightCut, square);

                if (c == U'\u2190')
                    g.turnOver(width, axis * 2.f);

                return finish(width, side, side);
            }
            default:
                return false;
        }
    }

    bool drawAmpersand()
    {
        const auto p = capital.times(0.95f);
        const auto h = p.upright;
        const auto w = wide(0.655f, 0.73f);
        const auto bottom = p.level - overshoot;
        const auto top = cap + overshoot - p.level;

        // Up from the foot, round the loop, and down round the bowl to the arm.
        auto left = 0.075f + h;
        auto right = left + wide(0.215f, 0.2f);
        auto loop = 0.56f;
        auto foot = Vec2 {w - levelWidth(p, {w, 0.f}, {left, loop - 0.06f}) * 0.5f, 0.f};
        auto turn = Vec2 {left + 0.05f, loop - 0.09f};
        auto run = Vec2 {turn.x - foot.x, turn.y - foot.y};
        auto step = 0.16f;

        // The straight part is drawn by both, so that no seam shows.
        g.slanted(p, foot, {foot.x + run.x * 0.7f, foot.y + run.y * 0.7f}, level, square);
        auto path = GlyphPath {foot.x + run.x * 0.3f, foot.y + run.y * 0.3f};
        path.line(turn.x, turn.y).cubic({turn.x + run.x * step * 0.7f, turn.y + run.y * step * 0.7f},
                   {left, loop - 0.03f},
                   {left, loop + 0.02f})
            .uprightToLevel((left + right) * 0.5f, top)
            .levelToUpright(right, loop + 0.01f)
            .cubic({right, loop - 0.1f},
                   {left + 0.09f, 0.41f},
                   {left - 0.01f, 0.345f})
            .cubic({left - 0.075f, 0.303f}, {h, 0.26f}, {h, 0.185f})
            .uprightToLevel(w * 0.37f, bottom)
            .cubic({w * 0.6f, bottom},
                   {w - h - 0.05f, 0.12f},
                   {w - h - 0.03f, 0.36f});
        g.stroke(p, path);
        return finish(w, 0.03f, 0.01f);
    }

    bool drawAt()
    {
        const auto p = capital.times(0.72f);
        const auto h = p.upright;
        const auto w = wide(0.9f, 0.95f);
        const auto rim = GlyphBox {0.f, -0.17f, w, 0.73f}.inset(p);
        const auto middle = (rim.top + rim.bottom) * 0.5f;
        const auto stem = w * 0.68f;

        g.ring(p, {w * 0.24f, 0.07f, stem + h, 0.5f});
        auto tail = GlyphBox {stem, 0.07f + p.level, rim.right, 2.f * middle - 0.07f - p.level};
        auto path = GlyphPath {stem, 0.5f};
        path.line(stem, middle).along(tail, 2.f, 4.f).along(rim, 0.f, 3.4f);
        g.stroke(p, path);
        return finish(w, 0.04f, 0.04f);
    }

    using Vec2 = EACPModels::Vec2;

    bool bold = false;
    float strength = 0.f;
    GlyphPen capital;
    GlyphPen lower;

    GlyphDrawing g;
    float before = 0.f;
    float advance = 0.f;
    bool known = true;
};

struct KerningPairs
{
    std::u32string_view left;
    std::u32string_view right;
    float amount;
};

constexpr KerningPairs kerningPairs[] = {
    {U"A", U"VWY", -0.065f},
    {U"A", U"T", -0.065f},
    {U"A", U"vwy", -0.022f},
    {U"A", U"COGQU", -0.018f},
    {U"VWY", U"A", -0.065f},
    {U"T", U"A", -0.065f},
    {U"T", U"aceosdgq", -0.075f},
    {U"T", U"rnmupvwyxz", -0.055f},
    {U"TVWYPF", U".,", -0.085f},
    {U"T", U"-", -0.06f},
    {U"Y", U"aceosdgq", -0.065f},
    {U"Y", U"unmrpvxz", -0.04f},
    {U"VW", U"aceosdgq", -0.032f},
    {U"VW", U"unmr", -0.018f},
    {U"L", U"TVWY", -0.075f},
    {U"L", U"vwy", -0.035f},
    {U"L", U"OCGQ", -0.02f},
    {U"P", U"A", -0.06f},
    {U"F", U"A", -0.05f},
    {U"FP", U"aeo", -0.02f},
    {U"R", U"TVWY", -0.014f},
    {U"OD", U"AVWYXT", -0.016f},
    {U"K", U"OCGQ", -0.03f},
    {U"K", U"eoyvw", -0.02f},
    {U"X", U"OCGQ", -0.022f},
    {U"J", U"A", -0.012f},
    {U"r", U".,", -0.06f},
    {U"r", U"aceodgq", -0.012f},
    {U"vwy", U".,", -0.055f},
    {U"vwy", U"aceodgq", -0.01f},
    {U"aceo", U"vwyx", -0.008f},
    {U"k", U"ceo", -0.016f},
    {U"f", U".,", -0.03f},
    {U"7", U".,", -0.06f},
    {U"\u2019'", U"s", -0.02f},
};
} // namespace

Glyph makeGlyph(char32_t character, const GlyphStyle& style)
{
    return GlyphMaker {style}.make(character);
}

bool hasGlyph(char32_t character)
{
    return glyphCharacters().find(character) != std::u32string::npos;
}

float kerning(char32_t left, char32_t right)
{
    for (const auto& pairs: kerningPairs)
        if (pairs.left.find(left) != std::u32string_view::npos
            && pairs.right.find(right) != std::u32string_view::npos)
            return pairs.amount;

    return 0.f;
}

const std::u32string& glyphCharacters()
{
    static const auto characters = []
    {
        auto found = std::u32string {};

        for (char32_t c = 0x20; c < 0x2200; ++c)
        {
            auto maker = GlyphMaker {GlyphStyle {}};
            maker.make(c);

            if (maker.isKnown())
                found += c;
        }

        return found;
    }();

    return characters;
}
} // namespace Avenger
