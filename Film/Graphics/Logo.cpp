#include "Film/Graphics/Logo.h"

#include "Film/Graphics/EndCard.h"
#include "Film/Graphics/Graphic.h"
#include "Film/Graphics/Outline.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
struct Pose
{
    double time = 0.0;
    float x = 0.f;
    float y = 0.f;
    float scale = 0.f;

    // Counter-clockwise, in degrees.
    float turn = 0.f;
};

// Measured frame by frame: the film's frames matched with the still logo, also
// where motion blur hides its outline.
constexpr Pose poses[] = {
    {170.92, 660.5f, 341.5f, 0.58f, 0.f},   {170.96, 660.5f, 341.5f, 0.65f, 0.f},
    {171.00, 660.5f, 341.5f, 0.71f, 0.f},   {171.04, 660.5f, 341.5f, 0.79f, 0.f},
    {171.08, 660.5f, 341.5f, 0.85f, 0.f},   {171.12, 660.5f, 341.5f, 0.915f, 0.f},
    {171.16, 660.5f, 341.5f, 0.963f, 0.f},  {171.20, 660.5f, 341.5f, 1.f, 0.f},
    {171.24, 660.5f, 341.5f, 1.016f, 0.f},  {171.28, 660.5f, 341.5f, 1.027f, 0.f},
    {171.32, 660.5f, 341.5f, 1.037f, 0.f},  {171.40, 660.5f, 341.5f, 1.027f, 0.f},
    {171.48, 660.5f, 341.5f, 1.011f, 0.f},  {171.56, 660.5f, 341.5f, 1.f, 0.f},
    {171.64, 660.5f, 341.5f, 0.997f, 0.f},  {171.72, 660.5f, 341.5f, 0.997f, 0.f},
    {171.88, 660.5f, 341.5f, 1.003f, 0.f},  {172.04, 660.5f, 341.5f, 1.013f, 0.f},
    {172.12, 660.5f, 341.5f, 1.016f, 0.f},  {172.16, 660.5f, 341.5f, 1.016f, 0.f},
    {172.20, 660.5f, 341.5f, 0.986f, 0.f},  {172.24, 660.5f, 341.5f, 0.902f, 0.f},
    {172.28, 660.5f, 341.5f, 0.782f, 0.5f}, {172.32, 660.f, 330.f, 0.648f, 1.5f},
    {172.36, 657.f, 298.f, 0.518f, 2.5f},   {172.40, 636.f, 256.f, 0.412f, 3.3f},
    {172.44, 589.5f, 219.f, 0.345f, 4.5f},  {172.48, 524.f, 198.f, 0.33f, 5.6f},
    {172.52, 452.f, 190.f, 0.346f, 6.6f},   {172.56, 384.f, 188.5f, 0.375f, 7.4f},
    {172.60, 323.f, 191.f, 0.39f, 7.9f},    {172.64, 277.f, 195.f, 0.392f, 7.9f},
    {172.68, 244.8f, 198.8f, 0.391f, 7.9f}, {logoLandsAt, 231.5f, 200.5f, 0.391f, 7.9f},
};

Keys keysOf(float Pose::* part)
{
    auto keys = Keys {};

    for (const auto& pose: poses)
        keys.push_back({pose.time, pose.*part});

    return keys;
}

float opacityAt(double filmTime)
{
    static const auto keys = Keys {
        {170.90, 0.f},   {170.92, 0.07f}, {170.96, 0.24f}, {171.00, 0.47f},
        {171.04, 0.69f}, {171.08, 0.87f}, {171.12, 1.f},   {172.28, 1.f},
        {172.32, 0.9f},  {172.36, 0.75f}, {172.40, 0.63f}, {172.44, 0.43f},
        {172.48, 0.3f},  {172.52, 0.2f},  {172.56, 0.66f}, {172.60, 0.97f},
        {172.64, 1.f}};
    return linearAt(keys, filmTime);
}

// How long each frame is exposed. The frames are drawn when it is half over.
constexpr auto shutter = 0.024;

float distance(const LogoPlacement& from, const LogoPlacement& to)
{
    constexpr auto reach = 400.f;
    return std::hypot(to.centre.x - from.centre.x, to.centre.y - from.centre.y)
           + std::abs(to.scale - from.scale) * reach;
}

void paintLogo(double filmTime, Canvas& canvas)
{
    paintCardOpening(filmTime, canvas);
}
} // namespace

LogoPlacement logoPlacementAt(double filmTime)
{
    static const auto x = keysOf(&Pose::x);
    static const auto y = keysOf(&Pose::y);
    static const auto scale = keysOf(&Pose::scale);
    static const auto turn = keysOf(&Pose::turn);

    return {.centre = {smoothAt(x, filmTime), smoothAt(y, filmTime)},
            .scale = smoothAt(scale, filmTime),
            .rotation = -smoothAt(turn, filmTime),
            .opacity = opacityAt(filmTime)};
}

void drawMovingLogo(double filmTime, Canvas& canvas)
{
    auto from = logoPlacementAt(filmTime - shutter * 0.5);
    auto to = logoPlacementAt(filmTime + shutter * 0.5);
    auto pixels = distance(from, to) * canvas.getPixelsPerUnit();
    auto count = std::clamp(static_cast<int>(pixels / 1.5f), 1, 20);

    // Slower than this the blur is hardly wider than a soft edge.
    if (count < 3)
    {
        drawLogoMark(canvas, logoPlacementAt(filmTime));
        return;
    }

    auto exposures = std::vector<LogoPlacement> {};

    for (int i = 0; i < count; ++i)
        exposures.push_back(logoPlacementAt(
            filmTime + shutter * ((static_cast<double>(i) + 0.5) / count - 0.5)));

    drawLogoMark(canvas, exposures);
}

// Without a stamp: even at rest it breathes.
AVENGER_GRAPHIC("graphic/logo", paintLogo)
} // namespace Avenger
