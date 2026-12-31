#include "Film/Takes/IPad/TabletCamera.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace Avenger
{
namespace
{
using namespace Props;

constexpr auto degreesPerRadian = 180.f / std::numbers::pi_v<float>;

Vec3 levelUp(const Vec3& forward)
{
    auto right = normalize(cross(forward, Vec3 {0.f, 1.f, 0.f}));
    return cross(right, forward);
}

TabletView blend(const TabletView& a, float shareA, const TabletView& b, float shareB)
{
    return {.eye = a.eye * shareA + b.eye * shareB,
            .aim = a.aim * shareA + b.aim * shareB,
            .roll = a.roll * shareA + b.roll * shareB};
}

// How the view changes per second at a key: the slope between its neighbours.
TabletView slopeAt(const std::vector<TabletViewKey>& keys, std::size_t i)
{
    const auto& before = keys[i > 0 ? i - 1 : 0];
    const auto& after = keys[std::min(i + 1, keys.size() - 1)];
    auto perSecond = static_cast<float>(1.0 / (after.time - before.time));
    return blend(after.view, perSecond, before.view, -perSecond);
}

// How far outside the box, in the screen's units; 0 inside.
float distanceTo(const Box2& box, const Vec2& point)
{
    auto x = std::max({box.x - point.x, 0.f, point.x - box.x - box.width});
    auto y = std::max({box.y - point.y, 0.f, point.y - box.y - box.height});
    return std::sqrt(x * x + y * y);
}

int keyUnder(IPadScreen screen, const Vec2& point)
{
    auto range = ipadKeys(screen);
    auto best = range.first;
    auto nearest = std::numeric_limits<float>::max();

    for (auto key = range.first; key <= range.last; ++key)
    {
        // The black keys lie on the white ones, and win where both are hit.
        auto distance = distanceTo(ipadKeyBox(screen, key), point) + (isBlackKey(key) ? 0.f : 0.5f);

        if (distance < nearest)
        {
            nearest = distance;
            best = key;
        }
    }

    return best;
}
} // namespace

TabletView tabletViewAt(const std::vector<TabletViewKey>& keys, double filmTime)
{
    if (filmTime <= keys.front().time)
        return keys.front().view;

    if (filmTime >= keys.back().time)
        return keys.back().view;

    auto after = std::upper_bound(keys.begin(),
                                  keys.end(),
                                  filmTime,
                                  [](double time, const TabletViewKey& key) { return time < key.time; });
    auto i = static_cast<std::size_t>(after - keys.begin()) - 1;
    auto span = static_cast<float>(keys[i + 1].time - keys[i].time);
    auto s = static_cast<float>(filmTime - keys[i].time) / span;
    auto s2 = s * s;
    auto s3 = s2 * s;

    auto along = blend(keys[i].view, 2.f * s3 - 3.f * s2 + 1.f, keys[i + 1].view, 3.f * s2 - 2.f * s3);
    auto bend = blend(slopeAt(keys, i), (s3 - 2.f * s2 + s) * span, slopeAt(keys, i + 1), (s3 - s2) * span);
    return blend(along, 1.f, bend, 1.f);
}

TRS offsetTablet(const JordanStudioStage& stage, JordanTabletPlace place, const TabletOffset& offset)
{
    auto tablet = stage.placeOf(place);
    auto angle = length(offset.turn);
    tablet.translation = tablet.translation + offset.shift;

    if (angle > 0.f)
        tablet.rotation = tablet.rotation
                          * Quat::fromAxisAngle(offset.turn * (1.f / angle), angle / degreesPerRadian);

    return tablet;
}

CameraPose tabletCamera(const TRS& tablet, const TabletView& view, float fieldOfView)
{
    auto aim = Vec3 {view.aim.x, ipadGlassHeight, view.aim.y};
    auto lineOfSight = normalize(aim - view.eye);
    auto up = Quat::fromAxisAngle(lineOfSight, view.roll / degreesPerRadian) * levelUp(lineOfSight);

    auto forward = tablet.rotation * lineOfSight;
    auto stageUp = tablet.rotation * up;
    auto level = levelUp(forward);
    auto roll = std::atan2(dot(cross(level, stageUp), forward), dot(level, stageUp));

    return {.eye = tablet.translation + tablet.rotation * view.eye,
            .target = tablet.translation + tablet.rotation * aim,
            .roll = roll * degreesPerRadian,
            .fieldOfView = fieldOfView};
}

void moveLamp(StagePose& pose, NodeHandle lamp, const Vec3& from, const Vec3& target)
{
    pose.place(lamp, at(from, aimAt(from, target)));
}

float levelAt(const std::vector<LevelKey>& keys, double filmTime)
{
    if (filmTime <= keys.front().time)
        return keys.front().level;

    for (std::size_t i = 1; i < keys.size(); ++i)
        if (filmTime < keys[i].time)
        {
            auto share = (filmTime - keys[i - 1].time) / (keys[i].time - keys[i - 1].time);
            return std::lerp(keys[i - 1].level, keys[i].level, static_cast<float>(share));
        }

    return keys.back().level;
}

void touchScreen(StagePose& pose,
                 const JordanStudioStage& stage,
                 IPadScreen screen,
                 const std::vector<TabletTouch>& touches,
                 double filmTime)
{
    auto finger = 0;

    for (const auto& touch: touches)
    {
        if (filmTime < touch.start || filmTime >= touch.end || finger == ipadFingers)
            continue;

        auto key = keyUnder(screen, touch.at);
        auto box = ipadKeyBox(screen, key);
        auto along = std::clamp((touch.at.y - box.y) / box.height, 0.f, 1.f);
        touchIPadKey(pose, stage.tablet, finger++, screen, key, along);
    }
}
} // namespace Avenger
