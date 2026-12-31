#include "Film/Core/Take.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <utility>

namespace Avenger
{
using namespace EACPModels;

namespace
{
constexpr auto pi = std::numbers::pi;

Vector<Take>& takes()
{
    static auto registered = Vector<Take> {};
    return registered;
}

float radians(float degrees)
{
    return degrees * static_cast<float>(pi) / 180.f;
}

// The same on every platform, unlike std::hash.
std::uint32_t hashOf(std::string_view text)
{
    auto hash = std::uint32_t {2166136261u};

    for (auto character: text)
        hash = (hash ^ static_cast<unsigned char>(character)) * 16777619u;

    return hash;
}

// Smooth, within -1 to 1, and repeating only after many minutes.
float drift(double time, std::uint32_t seed)
{
    auto phase = static_cast<double>(seed % 1000u) * 0.0137 * pi;
    auto slow = std::sin(time * 1.31 + phase);
    auto middle = std::sin(time * 2.93 + phase * 1.7);
    auto quick = std::sin(time * 6.71 + phase * 2.3);
    return static_cast<float>(slow * 0.55 + middle * 0.3 + quick * 0.15);
}

CameraPose shaken(CameraPose pose, double time, std::uint32_t seed)
{
    constexpr auto metres = 0.004f;
    constexpr auto degrees = 0.33f;

    auto amount = pose.handheld;
    auto direction = pose.target - pose.eye;
    auto reach = length(direction);

    if (amount <= 0.f || reach <= 0.f)
        return pose;

    auto offset = [&](std::uint32_t salt)
    {
        return Vec3 {drift(time, seed + salt),
                     drift(time, seed + salt + 211u),
                     drift(time, seed + salt + 467u)};
    };

    auto swing = std::tan(radians(degrees)) * reach;
    auto step = offset(0u) * (metres * amount);
    pose.eye = pose.eye + step;
    pose.target = pose.target + step + offset(89u) * (swing * amount);
    pose.roll += drift(time, seed + 733u) * degrees * amount;
    return pose;
}
} // namespace

const Take* findTake(std::string_view id)
{
    for (const auto& take: takes())
        if (take.id == id)
            return &take;

    return nullptr;
}

Vector<std::string> takeIds()
{
    auto ids = Vector<std::string> {};

    for (const auto& take: takes())
        ids.add(take.id);

    std::sort(ids.begin(), ids.end());
    return ids;
}

CameraPose cameraAt(const Take& take, double filmTime)
{
    return shaken(take.camera(filmTime), filmTime, hashOf(take.id));
}

TakeRegistration::TakeRegistration(Take take)
{
    takes().add(std::move(take));
}
} // namespace Avenger
