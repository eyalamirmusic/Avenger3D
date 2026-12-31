#include "Film/Core/Crop.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger
{
using namespace EACPModels;

namespace
{
float radians(float degrees)
{
    return degrees * std::numbers::pi_v<float> / 180.f;
}

// How far the crop's middle is from the frame's, in half frames: right and up.
Vec2 offCentre(const CropWindow& crop)
{
    return {crop.centreX * 2.f - 1.f, 1.f - crop.centreY * 2.f};
}

// The crop grown about the frame's middle until it is centred there.
Vec2 centredSize(const CropWindow& crop)
{
    auto middle = offCentre(crop);
    return {crop.width + std::abs(middle.x), crop.height + std::abs(middle.y)};
}

// The top of the picture for a camera that looks along `forward`. Straight up or
// down it is the stage's back.
Vec3 upFor(const Vec3& forward, float roll)
{
    auto isVertical = std::abs(forward.y) > 0.999f;
    auto level = isVertical ? Vec3 {0.f, 0.f, -1.f} : Vec3 {0.f, 1.f, 0.f};
    return Quat::fromAxisAngle(forward, radians(roll)) * level;
}

SceneCamera makeCamera(const CameraPose& pose,
                       const Vec3& forward,
                       const Vec3& up,
                       float halfHeight)
{
    auto camera = SceneCamera {};
    camera.view = Mat4::lookAt(pose.eye, pose.eye + forward, up);
    camera.eye = pose.eye;
    camera.verticalFov = 2.f * std::atan(halfHeight);
    camera.nearPlane = pose.nearPlane;
    camera.farPlane = pose.farPlane;
    return camera;
}
} // namespace

float aspectOf(const CropWindow& crop)
{
    return nativeAspect * crop.width / crop.height;
}

CropWindow centredCrop(float aspect)
{
    auto crop = CropWindow {};
    crop.width = std::min(1.f, aspect / nativeAspect);
    crop.height = std::min(1.f, nativeAspect / aspect);
    return crop;
}

CropTarget cropTargetFor(const CropWindow& crop, CropMethod method)
{
    if (method == CropMethod::Reaimed)
        return {};

    auto drawn = centredSize(crop);
    auto left = crop.centreX - (1.f - drawn.x) * 0.5f;
    auto top = crop.centreY - (1.f - drawn.y) * 0.5f;

    auto target = CropTarget {};
    target.scale = {drawn.x / crop.width, drawn.y / crop.height};
    target.window = {.centreX = left / drawn.x,
                     .centreY = top / drawn.y,
                     .width = crop.width / drawn.x,
                     .height = crop.height / drawn.y};
    return target;
}

SceneCamera cameraForCrop(const CameraPose& native,
                          const CropWindow& crop,
                          CropMethod method)
{
    auto forward = normalize(native.target - native.eye);
    auto up = upFor(forward, native.roll);
    auto halfHeight = std::tan(radians(native.fieldOfView) * 0.5f);

    if (method == CropMethod::Exact)
        return makeCamera(native, forward, up, halfHeight * centredSize(crop).y);

    auto right = normalize(cross(forward, up));
    auto trueUp = cross(right, forward);
    auto middle = offCentre(crop);
    auto towards = forward + right * (middle.x * halfHeight * nativeAspect)
                   + trueUp * (middle.y * halfHeight);

    // The window's middle is further from the eye than the frame's, so the same
    // height there takes a narrower lens.
    return makeCamera(native,
                      normalize(towards),
                      trueUp,
                      halfHeight * crop.height / length(towards));
}
} // namespace Avenger
