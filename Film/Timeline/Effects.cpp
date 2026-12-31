#include "Film/Timeline/Effects.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
float eased(Easing easing, float progress)
{
    auto rest = 1.f - progress;

    switch (easing)
    {
        case Easing::EaseIn:
            return progress * progress;
        case Easing::EaseOut:
            return 1.f - rest * rest;
        case Easing::EaseInOut:
            return progress * progress * (3.f - 2.f * progress);
        case Easing::Linear:
            break;
    }

    return progress;
}

// Exactly `to` at the end.
float between(float from, float to, float progress)
{
    return from * (1.f - progress) + to * progress;
}

// False for a NaN too.
bool isShare(float value)
{
    return value >= 0.f && value <= 1.f;
}

bool isSound(const Wipe& wipe)
{
    return wipe.slats >= 1 && isShare(wipe.stagger) && std::isfinite(wipe.drift);
}

bool isSound(const Mask& mask)
{
    auto hasSize = mask.shape == MaskShape::Ellipse
                       ? mask.radiusX > 0.f && mask.radiusY > 0.f
                       : mask.depth > 0.f;

    return hasSize && mask.feather >= 0.f && isShare(mask.level)
           && isShare(mask.saturation) && std::isfinite(mask.centreX)
           && std::isfinite(mask.centreY) && std::isfinite(mask.degrees);
}
} // namespace

float EffectTime::progressAt(double time) const
{
    if (time >= end)
        return 1.f;

    if (time <= start)
        return 0.f;

    return eased(easing, static_cast<float>((time - start) / (end - start)));
}

bool ActiveEffects::isPlain() const
{
    return !wipe && !mask && blend == BlendKind::Normal && whiteClip == 1.f
           && red == 1.f && green == 1.f && blue == 1.f;
}

float fadeAt(const PanelEffects& effects, double time)
{
    auto level = 1.f;

    for (const auto& fade: effects.fades)
        level *= between(fade.from, fade.to, fade.time.progressAt(time));

    return level;
}

ActiveEffects effectsAt(const PanelEffects& effects, double time)
{
    auto active = ActiveEffects {};

    if (const auto& wipe = effects.wipe)
    {
        auto progress = wipe->time.progressAt(time);

        if (progress > 0.f || wipe->reveals)
            active.wipe = ActiveWipe {.wipe = *wipe, .progress = progress};
    }

    if (const auto& blend = effects.blend; blend && time >= blend->time.start)
    {
        active.blend = blend->kind;
        active.whiteClip = blend->whiteClip;
    }

    if (const auto& mask = effects.mask)
        if (auto progress = mask->time.progressAt(time); progress > 0.f)
        {
            active.mask = *mask;
            active.mask->level = between(1.f, mask->level, progress);
            active.mask->saturation = between(1.f, mask->saturation, progress);
        }

    if (const auto& multiply = effects.multiply)
    {
        auto progress = multiply->time.progressAt(time);
        active.red = between(1.f, multiply->red, progress);
        active.green = between(1.f, multiply->green, progress);
        active.blue = between(1.f, multiply->blue, progress);
    }

    return active;
}

std::vector<std::string>
    problemsWith(const PanelEffects& effects, double start, double end)
{
    auto problems = std::vector<std::string> {};

    auto check = [&](const std::string& name, const EffectTime& time, bool sound)
    {
        auto isAlways = time.start == 0.0 && time.end == 0.0;

        if (!sound)
            problems.push_back(name + " has a value out of range");

        if (!(time.end >= time.start))
            problems.push_back(name + " ends before it starts");
        else if (!isAlways && !(time.start < end && time.end > start))
            problems.push_back(name + " is not while the panel is on screen");
    };

    for (const auto& fade: effects.fades)
        check("fade", fade.time, isShare(fade.from) && isShare(fade.to));

    if (const auto& wipe = effects.wipe)
        check("wipe", wipe->time, isSound(*wipe));

    if (const auto& blend = effects.blend)
        check("blend", blend->time, isShare(blend->whiteClip));

    if (const auto& mask = effects.mask)
        check("mask", mask->time, isSound(*mask));

    if (const auto& multiply = effects.multiply)
        check("multiply",
              multiply->time,
              multiply->red >= 0.f && multiply->green >= 0.f
                  && multiply->blue >= 0.f);

    return problems;
}
} // namespace Avenger
