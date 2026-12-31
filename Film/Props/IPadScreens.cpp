#include "Film/Props/IPadScreens.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>

namespace Avenger::Props
{
namespace
{
constexpr auto keysTop = 301.f;
constexpr auto blackKeysBottom = 559.f;
constexpr auto screenWidth = ipadScreenUnits.x;
constexpr auto screenHeight = ipadScreenUnits.y;
constexpr auto pi = std::numbers::pi_v<float>;

struct Palette
{
    Rgba frame;
    Rgba glow;
    Rgba backdrop;
    Rgba wave;
    Rgba haze;
    Rgba hotSpot;
};

Palette paletteOf(IPadScreen screen)
{
    if (screen == IPadScreen::LeadMagenta)
        return {hex(0xd8265e), hex(0xe01450), hex(0x1c0a16), hex(0xb03a86), hex(0xf6b8dc), hex(0xffffff)};

    if (screen == IPadScreen::LeadViolet)
        return {hex(0x9a45ee), hex(0x7a22e0), hex(0x120a24), hex(0x5a34d8), hex(0xc9b0ff), hex(0xffffff)};

    return {hex(0x2552da), hex(0x1238d0), hex(0x161b32), hex(0x2a54e0), hex(0x8fb4ff), hex(0xe4eeff)};
}

// The same numbers on every platform, from 0 to 1.
float noise(std::uint32_t seed, std::uint32_t index)
{
    auto value = seed * 0x9e3779b9u + index * 0x85ebca6bu + 0x1b873593u;
    value = (value ^ (value >> 15)) * 0x2c1b3c6du;
    value = (value ^ (value >> 12)) * 0x297a2d39u;
    value ^= value >> 15;
    return static_cast<float>(value & 0xffffffu) / 16777215.f;
}

float smoothNoise(std::uint32_t seed, float position)
{
    auto cell = std::floor(position);
    auto share = position - cell;
    auto index = static_cast<std::uint32_t>(cell);
    share = share * share * (3.f - 2.f * share);
    return std::lerp(noise(seed, index), noise(seed, index + 1), share);
}

float curveAt(const std::vector<Vec2>& points, float x)
{
    for (std::size_t i = 1; i < points.size(); ++i)
        if (x <= points[i].x)
        {
            auto share = (x - points[i - 1].x) / (points[i].x - points[i - 1].x);
            return std::lerp(points[i - 1].y, points[i].y, std::clamp(share, 0.f, 1.f));
        }

    return points.back().y;
}

// Spikes up and down from a middle line, on a solid core.
struct Waveform
{
    std::vector<Vec2> above;
    std::vector<Vec2> below;
    float roughness = 0.35f;
    std::uint32_t seed = 1;
};

void drawWaveform(Canvas& canvas, const Box2& box, const Waveform& wave, const Rgba& colour)
{
    constexpr auto step = 1.5f;
    auto middle = box.y + box.height * 0.5f;
    auto count = static_cast<int>(box.width / step);
    auto deep = mix(colour, hex(0x000000), 0.28f);

    for (int i = 0; i < count; ++i)
    {
        auto index = static_cast<std::uint32_t>(i);
        auto x = static_cast<float>(i) * step;
        auto share = x / box.width;

        auto reach = [&](const std::vector<Vec2>& envelope, std::uint32_t seed)
        {
            auto spike = std::pow(noise(seed, index), 2.f);
            auto swell = smoothNoise(seed + 7, x / 9.f);
            auto height = curveAt(envelope, share) * box.height * 0.5f;
            auto peak = std::pow(noise(seed + 13, index), 7.f);
            auto fullness = 1.f - wave.roughness * (0.85f - 0.6f * swell - 0.6f * spike - 1.5f * peak);
            return std::min(height * fullness, box.height * 0.49f);
        };

        auto up = reach(wave.above, wave.seed);
        auto down = reach(wave.below, wave.seed + 31);
        canvas.fillRect({box.x + x, middle - up, step, up + down}, deep);
        canvas.fillRect({box.x + x, middle - up * 0.8f, step, (up + down) * 0.8f},
                        mix(deep, colour, 0.4f + 0.6f * noise(wave.seed + 3, index)));
    }
}

void drawWaveLines(Canvas& canvas, const Box2& box)
{
    for (int i = 0; i <= 24; ++i)
    {
        auto y = box.y + box.height * static_cast<float>(i) / 24.f;
        canvas.fillRect({box.x, y - 0.75f, box.width, 1.5f}, hex(0xd4daf0, 0.82f));
    }
}

class AppPainter
{
public:
    explicit AppPainter(IPadScreen screenToDraw)
        : screen(screenToDraw)
        , palette(paletteOf(screenToDraw))
        , canvas(2048, 1536, 2.f)
        , frames(canvas.makeLayer())
    {
    }

    Canvas draw()
    {
        drawBackdrop();
        drawTopRow();
        drawFileRow();

        if (screen == IPadScreen::KeysBlue)
            drawScaleRow();
        else
            drawOverviewRow();

        if (hasKeys(screen))
            drawKeyboard();
        else
            drawEditor();

        // Last, so that the frames shine over what lies next to them.
        canvas.drawShadow(frames, palette.glow.withAlpha(0.95f), 11.f);
        canvas.drawCanvas(frames, canvas.getBounds());
        drawStartButton();
        return canvas;
    }

private:
    static constexpr auto white = Rgba {0.94f, 0.95f, 1.f, 1.f};

    void drawBackdrop()
    {
        canvas.clear(palette.backdrop);

        for (int i = 0; i < 26; ++i)
        {
            auto index = static_cast<std::uint32_t>(i);
            auto centre = Vec2 {noise(5, index) * screenWidth, noise(6, index) * screenHeight};
            auto radius = 70.f + 110.f * noise(7, index);
            auto light = mix(palette.backdrop, hex(0x5a6488), 0.8f);
            canvas.fillCircle(centre, radius, Paint::radial(centre, radius, light.withAlpha(0.5f), light.withAlpha(0.f)));
        }

        constexpr auto pitch = 21.3f;

        for (int row = 0; row < 37; ++row)
            for (int column = 0; column < 49; ++column)
            {
                auto centre = Vec2 {(static_cast<float>(column) + 0.5f) * pitch,
                                    (static_cast<float>(row) + 0.5f) * pitch};
                canvas.fillCircle(centre, 9.6f, hex(0x04050a, 0.86f));
            }
    }

    // A frame of light with a few breaks, each button's its own.
    void drawFrame(const Box2& box, bool lit = true)
    {
        constexpr auto radius = 11.f;
        constexpr auto spacing = 1.5f;
        auto inner = box.inset(3.f);
        auto fill = Paint::linear({box.x, box.y},
                                  {box.x + box.width * 0.4f, box.y + box.height},
                                  mix(palette.backdrop, hex(0x3a4468), 0.35f).withAlpha(0.75f),
                                  hex(0x020308, 0.82f));
        canvas.fillRoundedRect(inner, radius, fill);

        auto colour = lit ? palette.frame : palette.frame.withAlpha(0.2f);
        auto seed = static_cast<std::uint32_t>(box.x * 13.f + box.y * 7.f);
        auto outline = roundedPath(inner, radius, spacing);
        auto count = static_cast<int>(outline.size());

        // One break near a corner of each side.
        auto isBroken = [&](Vec2 point)
        {
            auto alongX = (point.x - inner.x) / inner.width;
            auto alongY = (point.y - inner.y) / inner.height;
            auto gapX = std::min(0.09f, 9.f / inner.width);
            auto gapY = std::min(0.09f, 9.f / inner.height);
            auto near = [](float value, float place, float gap)
            { return std::abs(value - place) < gap; };

            if (alongY < 0.02f)
                return near(alongX, 0.2f + 0.12f * noise(seed, 1), gapX)
                       || near(alongX, 0.72f + 0.12f * noise(seed, 2), gapX);

            if (alongY > 0.98f)
                return near(alongX, 0.18f + 0.12f * noise(seed, 3), gapX)
                       || near(alongX, 0.74f + 0.1f * noise(seed, 4), gapX);

            if (alongX < 0.02f)
                return near(alongY, 0.4f + 0.2f * noise(seed, 5), gapY);

            return alongX > 0.98f && near(alongY, 0.4f + 0.2f * noise(seed, 6), gapY);
        };

        auto start = 0;

        while (start < count && !isBroken(outline[static_cast<std::size_t>(start)]))
            ++start;

        auto run = Points {};

        auto flush = [&]
        {
            if (run.size() > 1)
                frames.drawPolyline(run, 4.6f, colour);

            run.clear();
        };

        for (int i = 0; i <= count; ++i)
        {
            auto point = outline[static_cast<std::size_t>((start + i) % count)];

            if (isBroken(point))
                flush();
            else
                run.push_back(point);
        }

        flush();

        if (lit)
            frames.fillCircle({inner.x + inner.width * noise(seed, 9), inner.y}, 3.6f, mix(palette.frame, white, 0.25f));
    }

    static Points roundedPath(const Box2& box, float radius, float spacing)
    {
        auto points = Points {};

        auto side = [&](Vec2 from, Vec2 to)
        {
            auto length = std::hypot(to.x - from.x, to.y - from.y);
            auto steps = std::max(1, static_cast<int>(length / spacing));

            for (int i = 0; i < steps; ++i)
            {
                auto share = static_cast<float>(i) / static_cast<float>(steps);
                points.push_back({std::lerp(from.x, to.x, share), std::lerp(from.y, to.y, share)});
            }
        };

        auto corner = [&](Vec2 centre, float startDegrees)
        {
            for (int i = 0; i < 10; ++i)
            {
                auto angle = (startDegrees + 9.f * static_cast<float>(i)) * pi / 180.f;
                points.push_back({centre.x + radius * std::cos(angle), centre.y + radius * std::sin(angle)});
            }
        };

        auto right = box.x + box.width;
        auto bottom = box.y + box.height;
        side({box.x + radius, box.y}, {right - radius, box.y});
        corner({right - radius, box.y + radius}, -90.f);
        side({right, box.y + radius}, {right, bottom - radius});
        corner({right - radius, bottom - radius}, 0.f);
        side({right - radius, bottom}, {box.x + radius, bottom});
        corner({box.x + radius, bottom - radius}, 90.f);
        side({box.x, bottom - radius}, {box.x, box.y + radius});
        corner({box.x + radius, box.y + radius}, 180.f);
        return points;
    }

    void drawLabel(std::string_view text, Vec2 centre, float size, const Rgba& colour = white)
    {
        canvas.drawText(text, centre, size, colour, {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    }

    // The grey pane behind the choice that is on.
    void drawChoice(const Box2& box)
    {
        canvas.fillRoundedRect(box, 4.f, Paint::linear({0.f, box.y}, {0.f, box.y + box.height}, hex(0x9298ae, 0.9f), hex(0x6d738a, 0.9f)));
    }

    void drawNote(Vec2 head, float size, bool flag)
    {
        canvas.fillEllipse({head.x - 0.2f * size, head.y - 0.15f * size, 0.4f * size, 0.3f * size}, white);
        auto stem = head.x + 0.17f * size;
        canvas.drawLine({stem, head.y}, {stem, head.y - 0.82f * size}, 3.f, white);

        if (flag)
            canvas.drawCurve({{stem, head.y - 0.82f * size},
                              {stem + 0.1f * size, head.y - 0.6f * size},
                              {stem + 0.27f * size, head.y - 0.42f * size},
                              {stem + 0.17f * size, head.y - 0.16f * size}},
                             4.f,
                             white);
    }

    void drawFlat(Vec2 centre, float size, const Rgba& colour, float line)
    {
        auto x = centre.x - 0.18f * size;
        auto bottom = centre.y + 0.42f * size;
        canvas.drawLine({x, centre.y - 0.55f * size}, {x, bottom}, line, colour);
        canvas.drawCurve({{x, centre.y + 0.04f * size},
                          {x + 0.25f * size, centre.y - 0.08f * size},
                          {x + 0.32f * size, centre.y + 0.12f * size},
                          {x, bottom}},
                         line,
                         colour);
    }

    void drawSharp(Vec2 centre, float size, const Rgba& colour, float line)
    {
        for (auto side: {-1.f, 1.f})
        {
            auto x = centre.x + side * 0.13f * size;
            auto y = centre.y + side * 0.16f * size;
            canvas.drawLine({x, centre.y - 0.46f * size}, {x, centre.y + 0.46f * size}, line, colour);
            canvas.drawLine({centre.x - 0.3f * size, y + 0.05f * size}, {centre.x + 0.3f * size, y - 0.05f * size}, line * 1.3f, colour);
        }
    }

    void drawPianoIcon(const Box2& box, const Rgba& colour, int whites = 7)
    {
        auto width = box.width / static_cast<float>(whites);

        for (int i = 0; i < whites; ++i)
        {
            auto x = box.x + static_cast<float>(i) * width;
            canvas.fillRect({x + 0.6f, box.y, width - 1.2f, box.height}, colour);
        }

        for (int i = 1; i < whites; ++i)
            if (i % 7 != 3 && i % 7 != 0)
                canvas.fillRect({box.x + static_cast<float>(i) * width - 0.3f * width, box.y, 0.6f * width, box.height * 0.6f},
                                hex(0x0a0c16));
    }

    void drawWaveIcon(Vec2 centre, float size)
    {
        // A burst of sound: a few sharp spikes on a thin line.
        constexpr auto heights = std::array {0.03f, 0.05f, 0.07f, 0.14f, 0.1f, 0.34f, 0.2f, 0.62f, 0.3f, 1.f, 0.34f, 0.72f, 0.2f, 0.42f, 0.12f, 0.2f, 0.07f, 0.05f, 0.03f};
        constexpr auto last = static_cast<int>(heights.size()) - 1;
        auto points = Points {};

        auto add = [&](int i, float reach)
        {
            points.push_back({centre.x + (static_cast<float>(i) / static_cast<float>(last) - 0.5f) * size,
                              centre.y + heights[static_cast<std::size_t>(i)] * size * reach});
        };

        for (int i = 0; i <= last; ++i)
            add(i, -0.44f);

        for (int i = last; i >= 0; --i)
            add(i, 0.4f);

        canvas.fillPolygon(points, white);
    }

    void drawTopRow()
    {
        auto usesScale = screen == IPadScreen::KeysBlue;

        auto tools = ipadButtonBox(IPadButton::Tools);
        drawFrame(tools);
        drawChoice(usesScale ? Box2 {tools.x + 71.f, 12.f, 34.f, 71.f} : Box2 {tools.x + 8.f, 12.f, 28.f, 71.f});
        canvas.drawLine({15.f, 37.f}, {31.f, 37.f}, 3.f, white);
        canvas.drawLine({23.f, 29.f}, {23.f, 45.f}, 3.f, white);
        canvas.drawLine({15.f, 63.f}, {31.f, 63.f}, 3.f, white);
        drawNote({54.f, 65.f}, 44.f, false);
        drawSharp({91.f, 33.f}, 25.f, white, 2.6f);
        drawFlat({93.f, 63.f}, 26.f, white, 3.f);

        for (int i = 0; i < 5; ++i)
        {
            auto x = 112.f + 6.5f * static_cast<float>(i);
            constexpr auto heights = std::array {40.f, 27.f, 19.f, 13.f, 17.f};
            auto height = heights[static_cast<std::size_t>(i)];
            canvas.fillRect({x, 71.f - height, 3.f, height}, white);
        }

        for (auto y: {34.f, 62.f})
        {
            canvas.strokeCircle({158.f, y}, 8.6f, 2.8f, white);
            auto side = y < 50.f ? 0.f : 6.f;
            canvas.drawLine({158.f, y}, {158.f + side, y - 7.f}, 2.6f, white);
        }

        drawFrame(ipadButtonBox(IPadButton::Lock));
        auto isOpen = !usesScale;
        auto shackle = isOpen ? 222.f : 238.f;
        canvas.drawPolyline({{shackle - 8.f, 50.f}, {shackle - 8.f, 38.f}, {shackle - 4.f, 31.f}, {shackle + 4.f, 31.f}, {shackle + 8.f, 38.f}, {shackle + 8.f, isOpen ? 52.f : 50.f}},
                            4.f,
                            white);
        canvas.fillRoundedRect({isOpen ? 227.f : 226.f, 49.f, 25.f, 21.f}, 2.f, white);
        drawNote({267.f, 66.f}, 42.f, true);

        drawFrame(ipadButtonBox(IPadButton::Save));
        canvas.drawLine({375.f, 18.f}, {375.f, 45.f}, 3.6f, white);
        canvas.drawPolyline({{362.f, 33.f}, {375.f, 46.f}, {388.f, 33.f}}, 3.6f, white);
        drawChoice({361.f, 53.f, 29.f, 29.f});

        drawFrame(ipadButtonBox(IPadButton::Classic));
        drawLabel("classic", {663.f, 32.f}, 28.f);
        drawChoice({602.f, 53.f, 36.f, 29.f});

        drawFrame(ipadButtonBox(IPadButton::View));
        drawChoice(hasKeys(screen) ? Box2 {750.f, 13.f, 64.f, 69.f} : Box2 {813.f, 13.f, 64.f, 69.f});
        drawPianoIcon({756.f, 31.f, 51.f, 35.f}, white);
        drawWaveIcon({845.f, 48.f}, 50.f);

        auto layoutLit = hasKeys(screen);
        auto faint = layoutLit ? white : hex(0x8a90a4, 0.6f);
        drawFrame(ipadButtonBox(IPadButton::Layout), layoutLit);
        canvas.fillRoundedRect({906.f, 13.f, 52.f, 69.f}, 4.f, hex(0x737a94, layoutLit ? 0.75f : 0.16f));
        drawPianoIcon({911.f, 34.f, 42.f, 28.f}, faint);
        drawPianoIcon({963.f, 21.f, 45.f, 23.f}, faint);
        drawPianoIcon({963.f, 50.f, 45.f, 23.f}, faint);
    }

    void drawStartButton()
    {
        auto recording = screen == IPadScreen::Recording;
        auto box = ipadButtonBox(IPadButton::Start);
        auto centre = box.centre();
        auto radius = box.width * 0.5f;

        if (recording)
        {
            auto halo = canvas.makeLayer();
            halo.fillCircle(centre, radius + 9.f, hex(0xff2a18));
            canvas.drawShadow(halo, hex(0xff1c10, 0.95f), 26.f);
        }

        canvas.fillCircle(centre, radius, Paint::radial(centre, radius, {{0.f, hex(0xe8584a)}, {0.35f, hex(0xe0301e)}, {0.92f, hex(0xf02a1a)}, {1.f, hex(0xc01e12)}}));

        // Sparks from the middle, as in the glass of a lens.
        for (int i = 0; i < 90; ++i)
        {
            auto index = static_cast<std::uint32_t>(i);
            auto angle = 2.f * pi * noise(41, index);
            auto from = radius * (0.35f + 0.3f * noise(42, index));
            auto to = std::min(radius * 0.96f, from + radius * (0.1f + 0.3f * noise(43, index)));
            auto way = Vec2 {std::cos(angle), std::sin(angle)};
            canvas.drawLine({centre.x + way.x * from, centre.y + way.y * from},
                            {centre.x + way.x * to, centre.y + way.y * to},
                            1.f,
                            hex(recording ? 0xffb0a0 : 0xff8a70, 0.35f));
        }

        auto label = recording ? "stop" : "start";
        auto options = TextOptions {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true};
        canvas.drawText(label, {centre.x + 1.f, centre.y + 2.f}, 38.f, hex(0x500a06, 0.8f), options);
        canvas.drawText(label, centre, 38.f, white, options);
    }

    void drawDial(const Box2& box, std::string_view name, std::string_view value, float level)
    {
        drawFrame(box, false);
        canvas.fillRoundedRect({box.x + 8.f, box.y + 34.f, box.width * level, 38.f}, 3.f, hex(0x5c637c, 0.42f));
        auto dim = hex(0x7f869c);
        drawLabel(name, {box.centre().x, box.y + 18.f}, 23.f, dim);
        drawLabel(value, {box.centre().x + 2.f, box.y + 56.f}, 32.f, dim);
    }

    void drawArrow(Vec2 centre, float direction, Vec2 half)
    {
        canvas.fillPolygon({{centre.x + direction * half.x, centre.y},
                            {centre.x - direction * half.x, centre.y - half.y},
                            {centre.x - direction * half.x, centre.y + half.y}},
                           white);
    }

    void drawFileRow()
    {
        auto isKeys = screen == IPadScreen::KeysBlue;
        auto isLead = hasKeys(screen) && !isKeys;
        drawDial(ipadButtonBox(IPadButton::GrainSize), "grain size", isKeys ? "70ms" : isLead ? "37ms" : "14ms", isKeys ? 0.5f : isLead ? 0.3f : 0.1f);
        drawDial(ipadButtonBox(IPadButton::Speed), "speed", isKeys ? "1.00x" : isLead ? "0.70x" : "0.66x", isKeys ? 0.5f : 0.36f);

        auto microphone = ipadButtonBox(IPadButton::Microphone);
        drawFrame(microphone);

        if (isLead)
            drawLoopIcon(microphone.centre());
        else
            drawMicrophoneIcon(microphone.centre());

        auto file = Box2 {596.f, 115.f, 319.f, 82.f};
        drawFrame(file);
        drawArrow({631.f, 156.f}, -1.f, {16.f, 18.f});
        drawArrow({881.f, 156.f}, 1.f, {16.f, 18.f});
        drawLabel(isKeys ? "EP.wav" : isLead ? "JR Lead" : "The Avenger", {754.f, 156.f}, 26.f);

        auto help = ipadButtonBox(IPadButton::Help);
        drawFrame(help);
        drawLabel("?", help.centre(), 60.f);
    }

    void drawMicrophoneIcon(Vec2 centre)
    {
        auto top = centre.y - 23.f;
        canvas.fillRoundedRect({centre.x - 8.5f, top, 17.f, 30.f}, 8.5f, white);

        for (int i = 0; i < 3; ++i)
            canvas.fillRect({centre.x - 6.f, top + 9.f + 5.f * static_cast<float>(i), 12.f, 1.2f}, hex(0x3a4058));

        canvas.drawCurve({{centre.x - 13.f, centre.y - 4.f}, {centre.x - 11.f, centre.y + 9.f}, {centre.x, centre.y + 14.f}, {centre.x + 11.f, centre.y + 9.f}, {centre.x + 13.f, centre.y - 4.f}},
                         2.8f,
                         white);
        canvas.drawLine({centre.x, centre.y + 14.f}, {centre.x, centre.y + 22.f}, 3.f, white);
        canvas.drawLine({centre.x - 8.f, centre.y + 22.f}, {centre.x + 8.f, centre.y + 22.f}, 3.f, white);
    }

    void drawLoopIcon(Vec2 centre)
    {
        auto x = centre.x;
        auto y = centre.y;
        canvas.drawCurve({{x + 20.f, y - 18.f}, {x - 8.f, y - 20.f}, {x - 21.f, y - 8.f}, {x - 20.f, y + 12.f}, {x - 6.f, y + 21.f}, {x + 12.f, y + 18.f}, {x + 20.f, y + 6.f}, {x + 10.f, y - 3.f}, {x - 6.f, y - 2.f}},
                         4.4f,
                         white);
        canvas.drawPolyline({{x + 1.f, y - 10.f}, {x - 8.f, y - 2.f}, {x + 1.f, y + 7.f}}, 4.4f, white);
    }

    void drawOverviewRow()
    {
        auto isLead = hasKeys(screen);
        auto transpose = Box2 {6.f, 222.f, 149.f, 64.f};
        drawFrame(transpose);
        drawArrow({36.f, 254.f}, -1.f, {14.f, 15.f});
        drawArrow({124.f, 254.f}, 1.f, {14.f, 15.f});
        drawLabel(isLead ? "-1" : "+0", {80.f, 254.f}, 36.f);

        auto piano = ipadButtonBox(IPadButton::Overview);
        canvas.fillRect(piano.inset(-1.f), hex(0x9aa0b8));
        canvas.fillRect(piano, hex(0x05060c));
        constexpr auto whites = 56;
        auto width = piano.width / static_cast<float>(whites);

        for (int i = 0; i < whites; ++i)
            canvas.fillRect({piano.x + static_cast<float>(i) * width + 0.8f, piano.y, width - 1.6f, piano.height}, hex(0xf2f4ff));

        for (int i = 0; i < whites; ++i)
            if (auto step = i % 7; step != 2 && step != 6)
                canvas.fillRect({piano.x + (static_cast<float>(i) + 0.68f) * width, piano.y, 0.64f * width, piano.height * 0.62f}, hex(0x05060c));

        auto section = Box2 {475.f, 218.f, 176.f, 72.f};
        auto edge = section.inset(3.f);

        for (auto x: {section.x - 4.f, section.x + section.width - 3.f})
            canvas.fillRect({x, piano.y, 7.f, piano.height}, hex(0x05060c, 0.9f));

        frames.strokeRoundedRect(edge, 10.f, 4.6f, palette.frame);

        auto span = ipadButtonBox(IPadButton::Span);
        drawFrame(span);
        drawChoice({982.f, 227.f, 33.f, 54.f});
        drawLabel("1", {911.f, 254.f}, 26.f);
        drawLabel("1.5", {952.f, 254.f}, 26.f);
        drawLabel("2", {998.f, 254.f}, 26.f);
    }

    void drawScaleRow()
    {
        drawFrame({4.f, 224.f, 138.f, 62.f});
        canvas.fillRoundedRect({10.f, 230.f, 62.f, 50.f}, 4.f, hex(0x6d738a, 0.7f));
        drawPianoIcon({17.f, 238.f, 48.f, 34.f}, white);
        canvas.strokeEllipse({80.f, 246.f, 24.f, 19.f}, 5.f, hex(0xd02a34));
        canvas.strokeEllipse({107.f, 246.f, 24.f, 19.f}, 5.f, hex(0x2a4ee0));

        auto strip = Box2 {161.f, 222.f, 606.f, 72.f};
        auto width = strip.width / 7.f;

        for (int i = 0; i < 7; ++i)
            canvas.fillRect({strip.x + static_cast<float>(i) * width + 1.f, strip.y, width - 2.f, strip.height}, hex(0xf2f4ff));

        for (int i = 0; i < 7; ++i)
            if (i != 2 && i != 6)
            {
                auto lean = i == 0 || i == 3 ? -7.f : i == 4 ? 0.f : 7.f;
                canvas.fillRect({strip.x + static_cast<float>(i + 1) * width - 24.f + lean, strip.y - 1.f, 48.f, 44.f}, hex(0x05060e));
            }

        frames.strokeRoundedRect({strip.x - 5.f, strip.y - 4.f, 112.f, 80.f}, 10.f, 4.8f, palette.frame);

        auto scale = Box2 {786.f, 226.f, 235.f, 66.f};
        drawFrame(scale);
        drawLabel("C chromatic", scale.centre(), 24.f);
    }

    void drawKeyboard()
    {
        auto isLead = screen != IPadScreen::KeysBlue;
        auto range = ipadKeys(screen);
        auto keys = Box2 {0.f, keysTop, screenWidth, screenHeight - keysTop};
        canvas.fillRect(keys, hex(0x04050c));

        if (isLead)
            drawLeadGlow(keys);
        else
            drawSampleShape();

        auto line = hex(0xe8ecff, 0.95f);
        auto width = isLead ? 1.7f : 2.4f;

        for (int key = range.first; key <= range.last; ++key)
        {
            if (isBlackKey(key))
                continue;

            auto box = ipadKeyBox(screen, key);
            auto isCovered = isBlackKey(key + 1) && key < range.last;
            auto top = isCovered ? blackKeysBottom : keysTop;
            auto right = box.x + box.width;

            if (right < screenWidth - 2.f)
                canvas.drawLine({right, top}, {right, screenHeight}, width, line);
        }

        for (int key = range.first; key <= range.last; ++key)
        {
            if (!isBlackKey(key))
                continue;

            auto box = ipadKeyBox(screen, key);

            if (isLead)
            {
                auto top = palette.frame.b > palette.frame.r ? hex(0xa03c34, 0.75f) : hex(0xd02a48, 0.75f);
                canvas.fillRect(box, Paint::linear({0.f, box.y}, {0.f, box.y + box.height}, {{0.f, top}, {0.12f, top.withAlpha(0.6f)}, {0.34f, hex(0x7f8fc8, 0.34f)}, {1.f, hex(0x8898d4, 0.26f)}}));
            }
            else
                canvas.fillRect(box, hex(0x20283e, 0.72f));

            canvas.strokeRect(box, width, line);
        }

        canvas.fillRect({0.f, keysTop - 1.5f, screenWidth, 3.f}, line);
        canvas.fillRect({0.f, screenHeight - 2.5f, screenWidth, 2.5f}, line);

        if (isLead)
            canvas.drawText("build 163", {screenWidth - 8.f, screenHeight - 9.f}, 17.f, white, {.align = TextAlign::Right, .bold = true});
    }

    // The sample behind the wide keys: a solid shape that fades out slowly.
    void drawSampleShape()
    {
        auto points = Points {};

        for (int i = 0; i <= 140; ++i)
        {
            auto share = static_cast<float>(i) / 140.f;
            auto wobble = 5.f * noise(61, static_cast<std::uint32_t>(i));
            points.push_back({44.f + 980.f * share, 318.f + 92.f * std::pow(share, 0.8f) + wobble});
        }

        for (int i = 140; i >= 0; --i)
        {
            auto share = static_cast<float>(i) / 140.f;
            auto wobble = 5.f * noise(62, static_cast<std::uint32_t>(i));
            points.push_back({44.f + 980.f * share, 738.f - 62.f * share - wobble});
        }

        auto high = hex(0x1238cc);
        auto low = hex(0x0a24a8);
        canvas.fillPolygon(points, Paint::linear({0.f, 320.f}, {0.f, 740.f}, {{0.f, low}, {0.5f, high}, {1.f, low}}));

        // The columns of the sampled sound.
        for (int i = 0; i < 160; ++i)
        {
            auto index = static_cast<std::uint32_t>(i);
            auto x = 46.f + 6.1f * static_cast<float>(i);
            auto share = (x - 44.f) / 980.f;
            auto top = 326.f + 92.f * std::pow(share, 0.8f);
            canvas.fillRect({x, top, 2.4f, 728.f - 62.f * share - top}, hex(0x2c5cff, 0.05f + 0.13f * noise(63, index)));
        }
    }

    // The sound that plays: a rough waveform, and light that spreads from its
    // middle.
    void drawLeadGlow(const Box2& keys)
    {
        auto wave = Waveform {.above = {{0.f, 0.34f}, {0.1f, 0.42f}, {0.2f, 0.58f}, {0.5f, 0.7f}, {0.85f, 0.6f}, {1.f, 0.4f}},
                              .below = {{0.f, 0.3f}, {0.1f, 0.4f}, {0.2f, 0.62f}, {0.5f, 0.74f}, {0.85f, 0.6f}, {1.f, 0.4f}},
                              .roughness = 0.45f,
                              .seed = 77};
        drawWaveform(canvas, keys, wave, palette.wave);

        auto haze = canvas.makeLayer();
        haze.fillEllipse({190.f, 410.f, 690.f, 250.f}, palette.haze);
        canvas.drawShadow(haze, palette.haze.withAlpha(0.85f), 80.f);

        auto spot = canvas.makeLayer();
        auto isHot = screen != IPadScreen::LeadBlue;
        spot.fillEllipse(isHot ? Box2 {230.f, 400.f, 600.f, 270.f} : Box2 {330.f, 445.f, 400.f, 180.f}, palette.hotSpot);
        canvas.drawShadow(spot, palette.hotSpot.withAlpha(isHot ? 1.f : 0.8f), 70.f);
    }

    void drawEditor()
    {
        auto recording = screen == IPadScreen::Recording;
        drawFrame({18.f, 320.f, 779.f, 440.f});
        canvas.fillRect(ipadWaveBox, hex(0x03040a));

        if (recording)
            canvas.drawCanvas(drawIPadLiveWaveform(0), ipadWaveBox);
        else
        {
            // As heard in the film's sample, above and below the middle.
            auto wave = Waveform {
                .above = {{0.f, 0.4f}, {0.02f, 0.5f}, {0.07f, 0.68f}, {0.14f, 0.5f}, {0.25f, 0.52f}, {0.3f, 0.62f}, {0.325f, 0.6f}, {0.335f, 0.24f}, {0.42f, 0.2f}, {0.44f, 0.5f}, {0.5f, 0.62f}, {0.54f, 0.3f}, {0.6f, 0.55f}, {0.63f, 0.5f}, {0.65f, 0.18f}, {0.69f, 0.16f}, {0.71f, 0.45f}, {0.75f, 0.72f}, {0.78f, 0.3f}, {0.82f, 0.2f}, {0.84f, 0.5f}, {0.88f, 0.3f}, {0.9f, 0.5f}, {0.945f, 0.62f}, {0.96f, 0.3f}, {1.f, 0.16f}},
                .below = {{0.f, 0.4f}, {0.05f, 0.42f}, {0.09f, 0.76f}, {0.15f, 0.66f}, {0.2f, 0.4f}, {0.25f, 0.62f}, {0.28f, 0.34f}, {0.32f, 0.7f}, {0.335f, 0.3f}, {0.42f, 0.18f}, {0.45f, 0.62f}, {0.52f, 0.74f}, {0.55f, 0.34f}, {0.6f, 0.56f}, {0.65f, 0.24f}, {0.7f, 0.2f}, {0.72f, 0.5f}, {0.76f, 0.86f}, {0.79f, 0.36f}, {0.83f, 0.5f}, {0.87f, 0.56f}, {0.92f, 0.94f}, {0.95f, 0.6f}, {0.97f, 0.24f}, {1.f, 0.2f}},
                .roughness = 0.34f,
                .seed = 12};
            drawWaveform(canvas, ipadWaveBox, wave, hex(0x3560e0));
            drawWaveLines(canvas, ipadWaveBox);
            canvas.strokeRect(ipadWaveBox, 1.8f, hex(0xdde3f8));
        }

        drawNoteNames();
        canvas.fillPolygon({{ipadWaveBox.x, 692.f}, {ipadWaveBox.x - ipadMarkerSize.x, 754.f}, {ipadWaveBox.x, 754.f}}, hex(0x2f66f0));
        drawEditorButtons(recording);
    }

    void drawNoteNames()
    {
        constexpr auto letters = std::array {'C', 'A', 'F', 'E', 'C', 'A', 'F', 'E', 'C'};

        for (int i = 0; i < 9; ++i)
        {
            auto letter = letters[static_cast<std::size_t>(i)];
            auto y = ipadWaveBox.y + ipadWaveBox.height * static_cast<float>(i) / 8.f + 4.f;
            auto isPlain = letter == 'C' || letter == 'A';
            drawLabel(std::string {letter}, {isPlain ? 50.f : 42.f, y}, 24.f);

            if (letter == 'F')
                drawSharp({60.f, y}, 19.f, white, 1.6f);

            if (letter == 'E')
                drawFlat({60.f, y}, 19.f, white, 1.8f);
        }
    }

    void drawEditorButtons(bool recording)
    {
        auto end = ipadButtonBox(IPadButton::ToEnd);
        drawFrame(end);
        auto centre = end.centre();
        canvas.drawLine({centre.x - 27.f, centre.y}, {centre.x + 19.f, centre.y}, 4.f, white);
        canvas.drawPolyline({{centre.x + 4.f, centre.y - 14.f}, {centre.x + 19.f, centre.y}, {centre.x + 4.f, centre.y + 14.f}}, 4.f, white);
        canvas.drawLine({centre.x + 26.f, centre.y - 17.f}, {centre.x + 26.f, centre.y + 17.f}, 4.f, white);

        auto forward = ipadButtonBox(IPadButton::Forward);
        drawFrame(forward);
        centre = forward.centre();

        for (auto x: {-20.f, 4.f})
            canvas.drawPolyline({{centre.x + x, centre.y - 17.f}, {centre.x + x + 18.f, centre.y}, {centre.x + x, centre.y + 17.f}}, 4.4f, white);

        drawMagnifier(ipadButtonBox(IPadButton::ZoomIn), true, !recording);
        drawScissors(ipadButtonBox(IPadButton::Cut), !recording);
        drawMagnifier(ipadButtonBox(IPadButton::ZoomOut), false, false);

        auto fade = ipadButtonBox(IPadButton::Crossfade);
        drawFrame(fade);
        drawChoice(fade.inset(9.f));
        centre = fade.centre();
        canvas.fillRect({centre.x - 29.f, centre.y - 24.f, 58.f, 50.f}, hex(0x0a0c14));

        for (auto side: {-1.f, 1.f})
            canvas.drawPolyline({{centre.x + side * 28.f, centre.y - 21.f}, {centre.x + side * 16.f, centre.y - 21.f}, {centre.x + side * 9.f, centre.y - 15.f}, {centre.x, centre.y + 2.f}, {centre.x - side * 9.f, centre.y + 19.f}, {centre.x - side * 15.f, centre.y + 24.f}},
                             5.f,
                             white);

        // The row that the film's frame cuts off: a wide switch.
        auto shape = Box2 {828.f, 680.f, 194.f, 84.f};
        drawFrame(shape);
        drawChoice({837.f, 689.f, 86.f, 66.f});
        drawWaveIcon({880.f, 722.f}, 50.f);
        canvas.drawCurve({{942.f, 744.f}, {958.f, 732.f}, {974.f, 703.f}, {990.f, 732.f}, {1006.f, 744.f}}, 4.f, white);
    }

    void drawMagnifier(const Box2& box, bool plus, bool lit)
    {
        drawFrame(box, lit);
        auto colour = lit ? white : hex(0x8a90a4, 0.55f);
        auto lens = Vec2 {box.centre().x + 6.f, box.centre().y - 9.f};
        canvas.drawLine({lens.x - 11.f, lens.y + 14.f}, {lens.x - 26.f, lens.y + 38.f}, 4.6f, colour);
        canvas.strokeCircle(lens, 16.f, 4.f, colour);
        canvas.drawLine({lens.x - 7.f, lens.y}, {lens.x + 7.f, lens.y}, 4.f, colour);

        if (plus)
            canvas.drawLine({lens.x, lens.y - 7.f}, {lens.x, lens.y + 7.f}, 4.f, colour);
    }

    void drawScissors(const Box2& box, bool lit)
    {
        drawFrame(box, lit);
        auto colour = lit ? white : hex(0x8a90a4, 0.55f);
        auto centre = box.centre();

        for (auto side: {-1.f, 1.f})
        {
            canvas.strokeCircle({centre.x + side * 12.f, centre.y - 22.f}, 7.4f, 4.f, colour);
            canvas.fillPolygon({{centre.x + side * 9.f, centre.y - 15.f},
                                {centre.x + side * 4.f, centre.y - 13.f},
                                {centre.x - side * 9.f, centre.y + 31.f},
                                {centre.x - side * 1.f, centre.y + 22.f}},
                               colour);
        }
    }

    IPadScreen screen;
    Palette palette;
    Canvas canvas;
    Canvas frames;
};

struct Keyboard
{
    IPadKeyRange range;
    float whiteWidth = 0.f;

    // Left edge of the C below middle C.
    float originX = 0.f;
    float blackWidth = 0.f;
};

Keyboard keyboardOf(IPadScreen screen)
{
    // One octave from B to B, half a black key showing before it.
    if (screen == IPadScreen::KeysBlue)
        return {{58, 71}, 128.f, -6.f * 128.f, 78.f};

    // From a G that is cut off to the E two octaves on.
    constexpr auto width = screenWidth / 12.6f;
    return {{55, 76}, width, -4.4f * width, 50.f};
}

// White keys left of this key's left edge, from the C below middle C.
int whitesBefore(int key)
{
    constexpr auto steps = std::array {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
    auto fromC = key - 48;
    return 7 * (fromC / 12) + steps[static_cast<std::size_t>(fromC % 12)];
}

Box2 blackBox(const Keyboard& keyboard, int key)
{
    constexpr auto leans = std::array {0.f, -0.04f, 0.f, 0.09f, 0.f, 0.f, -0.05f, 0.f, 0.f, 0.f, 0.05f, 0.f};
    auto lean = leans[static_cast<std::size_t>(key % 12)];
    auto middle = keyboard.originX + (static_cast<float>(whitesBefore(key)) + lean) * keyboard.whiteWidth;
    return {middle - keyboard.blackWidth * 0.5f, keysTop, keyboard.blackWidth, blackKeysBottom - keysTop};
}

Box2 clipped(const Box2& box)
{
    auto left = std::max(box.x, 0.f);
    auto right = std::min(box.x + box.width, screenWidth);
    return {left, box.y, right - left, box.height};
}
} // namespace

std::vector<IPadScreen> allIPadScreens()
{
    return {IPadScreen::Start, IPadScreen::Recording, IPadScreen::KeysBlue, IPadScreen::LeadBlue, IPadScreen::LeadViolet, IPadScreen::LeadMagenta};
}

bool hasKeys(IPadScreen screen)
{
    return screen != IPadScreen::Start && screen != IPadScreen::Recording;
}

Box2 ipadButtonBox(IPadButton button)
{
    switch (button)
    {
        case IPadButton::Tools: return {4.f, 7.f, 179.f, 81.f};
        case IPadButton::Lock: return {207.f, 7.f, 97.f, 81.f};
        case IPadButton::Save: return {324.f, 7.f, 101.f, 81.f};
        case IPadButton::Start: return {459.f, 5.f, 100.f, 100.f};
        case IPadButton::Classic: return {593.f, 7.f, 137.f, 81.f};
        case IPadButton::View: return {741.f, 7.f, 144.f, 81.f};
        case IPadButton::Layout: return {899.f, 7.f, 122.f, 81.f};
        case IPadButton::GrainSize: return {10.f, 113.f, 184.f, 84.f};
        case IPadButton::Speed: return {214.f, 113.f, 212.f, 84.f};
        case IPadButton::Microphone: return {466.f, 121.f, 89.f, 76.f};
        case IPadButton::PreviousFile: return {600.f, 119.f, 62.f, 74.f};
        case IPadButton::NextFile: return {850.f, 119.f, 62.f, 74.f};
        case IPadButton::Help: return {927.f, 115.f, 94.f, 82.f};
        case IPadButton::TransposeDown: return {10.f, 226.f, 46.f, 56.f};
        case IPadButton::TransposeUp: return {104.f, 226.f, 46.f, 56.f};
        case IPadButton::Overview: return {178.f, 223.f, 698.f, 61.f};
        case IPadButton::Span: return {890.f, 221.f, 131.f, 65.f};
        case IPadButton::ToEnd: return {828.f, 311.f, 91.f, 93.f};
        case IPadButton::Forward: return {931.f, 311.f, 91.f, 93.f};
        case IPadButton::ZoomIn: return {828.f, 433.f, 91.f, 92.f};
        case IPadButton::Cut: return {931.f, 433.f, 91.f, 92.f};
        case IPadButton::ZoomOut: return {828.f, 557.f, 91.f, 91.f};
        case IPadButton::Crossfade: return {933.f, 557.f, 89.f, 91.f};
    }

    return {};
}

IPadKeyRange ipadKeys(IPadScreen screen)
{
    return hasKeys(screen) ? keyboardOf(screen).range : IPadKeyRange {0, -1};
}

bool isBlackKey(int key)
{
    constexpr auto black = std::array {false, true, false, true, false, false, true, false, true, false, true, false};
    return black[static_cast<std::size_t>(key % 12)];
}

Box2 ipadKeyBox(IPadScreen screen, int key)
{
    auto keyboard = keyboardOf(screen);

    if (isBlackKey(key))
        return clipped(blackBox(keyboard, key));

    auto left = keyboard.originX + static_cast<float>(whitesBefore(key)) * keyboard.whiteWidth;
    return clipped({left, blackKeysBottom, keyboard.whiteWidth, screenHeight - blackKeysBottom});
}

Box2 ipadKeyNeck(IPadScreen screen, int key)
{
    if (isBlackKey(key))
        return {};

    auto keyboard = keyboardOf(screen);
    auto box = ipadKeyBox(screen, key);
    auto left = box.x;
    auto right = box.x + box.width;

    if (isBlackKey(key - 1))
    {
        auto black = blackBox(keyboard, key - 1);
        left = std::max(left, black.x + black.width);
    }

    if (isBlackKey(key + 1) && key < keyboard.range.last)
        right = std::min(right, blackBox(keyboard, key + 1).x);

    return {left, keysTop, right - left, blackKeysBottom - keysTop};
}

Canvas drawIPadScreen(IPadScreen screen)
{
    return AppPainter {screen}.draw();
}

Canvas drawIPadLiveWaveform(int frame)
{
    auto canvas = Canvas {1360, 702, 2.f};
    auto seed = 200u + static_cast<std::uint32_t>(frame) * 17u;
    auto wave = Waveform {.roughness = 0.62f, .seed = seed};

    for (int i = 0; i <= 40; ++i)
    {
        auto x = static_cast<float>(i) / 40.f;
        auto index = static_cast<float>(i);
        wave.above.push_back({x, 0.34f + 0.3f * smoothNoise(seed + 1, index / 2.f)});
        wave.below.push_back({x, 0.38f + 0.36f * smoothNoise(seed + 2, index / 2.f)});
    }

    canvas.clear(hex(0x03040a));
    drawWaveform(canvas, canvas.getBounds(), wave, hex(0x3560e0));
    drawWaveLines(canvas, canvas.getBounds());
    return canvas;
}

Canvas drawIPadEndMarker()
{
    auto canvas = Canvas {90, 186, 3.f};
    canvas.clear(hex(0x2f66f0, 0.f));
    canvas.fillPolygon({{0.f, 0.f}, {ipadMarkerSize.x, ipadMarkerSize.y}, {0.f, ipadMarkerSize.y}}, hex(0x2f66f0));
    return canvas;
}

bool hasHotTouches(IPadScreen screen)
{
    return screen == IPadScreen::LeadViolet || screen == IPadScreen::LeadMagenta;
}

Canvas drawIPadKeyLight(bool hot)
{
    auto canvas = Canvas {64, 256};
    canvas.fillRect(canvas.getBounds(), hot ? hex(0xfff2fb, 0.88f) : hex(0xb7bffa, 0.86f));
    return canvas;
}

Canvas drawIPadTouchLight(bool hot)
{
    auto canvas = Canvas {256, 256};
    auto centre = Vec2 {128.f, 128.f};
    auto rim = hot ? hex(0xff8ac8) : hex(0x5f8cff);
    auto middle = mix(rim, hex(0xffffff), 0.8f);
    canvas.clear(rim.withAlpha(0.f));
    canvas.fillCircle(centre, 127.f, Paint::radial(centre, 127.f, {{0.f, hex(0xffffff)}, {0.22f, middle.withAlpha(0.85f)}, {0.5f, mix(rim, middle, 0.25f).withAlpha(0.42f)}, {0.8f, rim.withAlpha(0.1f)}, {1.f, rim.withAlpha(0.f)}}));
    return canvas;
}
} // namespace Avenger::Props
