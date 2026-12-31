#include "Film/Core/Stage.h"
#include "Film/Core/TakeRenderer.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>

using namespace nano;
using namespace Avenger;

namespace
{
bool isNear(float a, float b)
{
    return std::abs(a - b) < 1e-3f;
}

CameraPose levelCamera()
{
    return {.eye = {0.f, 1.f, 5.f}, .target = {0.f, 1.f, 0.f}, .fieldOfView = 40.f};
}

// Where a point is in the camera's picture, from its top left corner, 0 to 1.
Vec2 seenAt(const EACPModels::SceneCamera& camera, float aspect, const Vec3& point)
{
    auto clip =
        camera.viewProjection(aspect) * Vec4 {point.x, point.y, point.z, 1.f};
    return {0.5f + 0.5f * clip.x / clip.w, 0.5f - 0.5f * clip.y / clip.w};
}

Vec2 withinWindow(const Vec2& position, const CropWindow& window)
{
    return {(position.x - window.centreX) / window.width + 0.5f,
            (position.y - window.centreY) / window.height + 0.5f};
}
} // namespace

// These three run over every take there is, new ones included.
auto takesAreUnique = test("CoreTake/idsAreUnique") = []
{
    auto ids = takeIds();

    for (int i = 1; i < ids.size(); ++i)
        check(ids[i] != ids[i - 1]);
};

auto takesHaveStages = test("CoreTake/everyTakeHasAStageAndACamera") = []
{
    for (const auto& id: takeIds())
    {
        const auto* take = findTake(id);
        check(findStage(take->stage) != nullptr);

        for (auto time: {0.0, 60.5, 196.0})
        {
            auto camera = cameraAt(*take, time);
            check(length(camera.target - camera.eye) > 0.01f);
            check(camera.fieldOfView > 1.f && camera.fieldOfView < 170.f);
        }
    }
};

auto blockingsArePure = test("CoreTake/blockingDependsOnFilmTimeAlone") = []
{
    for (const auto& id: takeIds())
    {
        const auto* take = findTake(id);

        if (!take->blocking)
            continue;

        const auto* stage = findStage(take->stage);
        auto first = stage->poseAt(12.25, take->blocking);
        stage->poseAt(151.5, take->blocking);
        auto again = stage->poseAt(12.25, take->blocking);

        for (int i = 0; i < first.getNodeCount(); ++i)
            check(first.worldMatrixOf(i) == again.worldMatrixOf(i));
    }
};

auto unknownTake = test("CoreTake/unknownIdFindsNothing") = []
{ check(findTake("no/such/take") == nullptr); };

// Wherever a point is in the native frame, the crop shows it at the same place.
auto exactCrops = test("CoreCrop/exactCropsMatchTheNativeFrame") = []
{
    auto pose = levelCamera();
    pose.target = {0.7f, 0.2f, 0.f};
    pose.roll = 12.f;
    auto native = cameraForCrop(pose, {});

    auto crops = EACPModels::Vector<CropWindow> {};
    crops.add({});
    crops.add({0.5f, 0.5f, 0.3f, 1.f});
    crops.add({0.8f, 0.3f, 0.3f, 0.5f});
    crops.add({0.2f, 0.9f, 0.6f, 0.15f});

    for (const auto& crop: crops)
    {
        auto target = cropTargetFor(crop);
        auto camera = cameraForCrop(pose, crop);
        auto targetAspect = aspectOf(crop) * target.scale.x / target.scale.y;

        for (auto point:
             {Vec3 {0.f, 0.f, 0.f}, Vec3 {1.f, 2.f, -3.f}, Vec3 {-2.f, 1.f, 1.f}})
        {
            auto wanted =
                withinWindow(seenAt(native, nativeAspect, point), crop);
            auto shown =
                withinWindow(seenAt(camera, targetAspect, point), target.window);
            check(isNear(shown.x, wanted.x));
            check(isNear(shown.y, wanted.y));
        }
    }
};

auto centredCropsCostNothing = test("CoreCrop/centredCropsNeedNoLargerTarget") = []
{
    for (auto aspect: {0.3f, 1.f, nativeAspect, 4.f})
    {
        auto crop = centredCrop(aspect);
        check(isNear(aspectOf(crop), aspect));
        check(isNear(std::max(crop.width, crop.height), 1.f));
        check(isNear(cropTargetFor(crop).scale.x, 1.f));
        check(isNear(cropTargetFor(crop).scale.y, 1.f));
    }
};

auto reaimedCrops = test("CoreCrop/reaimedCropsAgreeInTheMiddle") = []
{
    auto pose = levelCamera();
    auto crop = CropWindow {0.8f, 0.3f, 0.3f, 0.5f};

    // On the plane through the target, at the window's middle.
    auto halfHeight = std::tan(20.f * 3.14159265f / 180.f) * 5.f;
    auto middle = Vec3 {0.6f * halfHeight * nativeAspect, 1.f + 0.4f * halfHeight, 0.f};

    auto shown = seenAt(
        cameraForCrop(pose, crop, CropMethod::Reaimed), aspectOf(crop), middle);
    check(isNear(shown.x, 0.5f));
    check(isNear(shown.y, 0.5f));
    check(isNear(cropTargetFor(crop, CropMethod::Reaimed).scale.x, 1.f));
};

auto rollLeans = test("CoreTake/rollTurnsTheCameraClockwise") = []
{
    auto pose = levelCamera();
    pose.roll = 90.f;

    // The camera's top now points to its right, +X, so what is on the right of
    // the stage is at the top of the picture.
    auto seen = transformPoint(cameraForCrop(pose, {}).view, {1.f, 1.f, 0.f});
    check(isNear(seen.x, 0.f));
    check(isNear(seen.y, 1.f));
};

auto tripodIsStill = test("CoreTake/onlyHandheldCamerasShake") = []
{
    auto take = Take {.id = "test",
                      .stage = "placeholder",
                      .camera = [](double) { return levelCamera(); },
                      .look = {}};
    check(length(cameraAt(take, 3.0).eye - levelCamera().eye) == 0.f);

    take.camera = [](double)
    {
        auto pose = levelCamera();
        pose.handheld = 1.f;
        return pose;
    };

    auto moved = length(cameraAt(take, 3.0).eye - levelCamera().eye);
    check(moved > 0.f && moved < 0.01f);
    check(length(cameraAt(take, 3.0).eye - cameraAt(take, 3.0).eye) == 0.f);
};

auto lookChoosesLighting = test("CoreTake/lookBecomesRenderOptions") = []
{
    auto look = Look {};
    look.lighting = Lighting::ShadowMaps;
    look.focus.aperture = 2.f;

    auto pose = levelCamera();
    auto half = CropWindow {0.5f, 0.5f, 0.5f, 0.5f};
    auto whole = renderOptionsFor(look, pose, cameraForCrop(pose, {}), 0.5f, 1080, 1.0);
    auto cropped =
        renderOptionsFor(look, pose, cameraForCrop(pose, half), 0.5f, 540, 1.0);

    check(!whole.anyRayTracing());
    check(whole.screenOcclusion.enabled);
    check(whole.shadows.enabled);
    check(isNear(whole.environmentIntensity, 0.5f));
    check(whole.depthOfField.enabled);
    check(isNear(whole.depthOfField.focusDistance, 5.f));

    // The middle half at half the size is blurred by as many pixels.
    using EACPModels::Blocks::circleOfConfusionScale;
    check(isNear(circleOfConfusionScale(whole.depthOfField, 1080),
                 circleOfConfusionScale(cropped.depthOfField, 540)));
};
