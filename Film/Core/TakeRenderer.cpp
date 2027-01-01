#include "Film/Core/TakeRenderer.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <numbers>
#include <utility>

namespace Avenger
{
using namespace EACPModels;
using namespace EACPModels::Render;

// A stage on the GPU, uploaded the first time a take on it is shown, and kept.
// Every renderer that shows it lights it anew before it draws.
struct StageOnGpu
{
    explicit StageOnGpu(const BuiltStage& stage)
        : built(stage.getModel())
        , model(GpuModel::upload(built))
    {
    }

    void light(const StageLighting& lighting, bool tracesShadows)
    {
        auto lights = punctualLights(lighting);

        // A spot with a size looks for what shades it in only a few texels of its
        // shadow map. Where those miss, whole texels stay lit: pale blocks on an
        // arm. Without one it reads the map with the filter of softenedShadows().
        if (!tracesShadows)
            for (auto& light: lights)
                if (light.type == LightType::Spot)
                    light.size = 0.f;

        // A stage without lights of its own keeps the renderer's stand-ins.
        // The frame holds on to the buffers of the panels drawn before.
        if (!model.usesDefaultLightRig)
            replaceLights(model, lights);

        for (auto material: changedGlows)
        {
            const auto& source = built.materials[material];
            setEmissiveFactor(
                model, material, source.emissiveFactor * source.emissiveStrength);
        }

        changedGlows.clear();

        for (const auto& glow: lighting.glows)
        {
            setEmissiveFactor(model, glow.material, glow.emission);
            changedGlows.add(glow.material);
        }
    }

    const Model& built;
    GpuModel model;

private:
    // By whichever renderer was the last to light it.
    Vector<int> changedGlows;
};

namespace
{
StageOnGpu& stageOnGpu(const BuiltStage& stage)
{
    static auto uploaded =
        std::map<const BuiltStage*, std::unique_ptr<StageOnGpu>> {};

    auto& found = uploaded[&stage];

    if (found == nullptr)
        found = std::make_unique<StageOnGpu>(stage);

    return *found;
}

// The native frame's lens, over the part of its sensor that the camera draws, so
// a crop is as blurred as the same part of the whole picture.
Blocks::DepthOfFieldSettings lensFor(const Focus& focus,
                                     const CameraPose& native,
                                     const SceneCamera& camera,
                                     int height)
{
    // The widest blur the gather reaches, as a share of the native height.
    constexpr auto widestBlur = 0.015f;

    auto lens = Blocks::DepthOfFieldSettings {};
    lens.enabled = focus.aperture > 0.f;

    if (!lens.enabled)
        return lens;

    auto halfAngle = native.fieldOfView * std::numbers::pi_v<float> / 360.f;
    auto share = std::tan(camera.verticalFov * 0.5f) / std::tan(halfAngle);

    lens.focusDistance =
        focus.distance > 0.f ? focus.distance : length(native.target - native.eye);
    lens.focalLength = lens.sensorHeight * 0.5f / std::tan(halfAngle);
    lens.sensorHeight *= share;
    lens.fNumber = focus.aperture;
    lens.maxRadiusPixels = widestBlur * static_cast<float>(height) / share;
    return lens;
}

// The widest filter whose nine samples still overlap: a spot 1.5 m away gets an
// edge some 2 cm soft. It needs more room above the surface, or the joints of a
// finger shade themselves: the finer map keeps that room near a centimetre.
ShadowSettings softenedShadows()
{
    auto shadows = ShadowSettings {};
    shadows.enabled = true;
    shadows.spotMapSize = 2048;
    shadows.filterStep = 2.f;
    shadows.normalOffset = 4.f;
    return shadows;
}

// A bounced ray that finds a spot close to a lamp is far brighter than the rest.
// Where something moves, a pixel has no earlier frames to average it with, and it
// stays a white dot: on playing hands, and on the keys beside them.
void keepBouncedLightFromSpeckling(RenderOptions& options)
{
    // With one ray, a limit low enough to hide the dots would darken the room.
    constexpr auto raysPerPixel = 4;

    // As the picture shows it, so that a take exposed for a dark room is as clean.
    constexpr auto brightestRay = 5.f;

    auto& rays = options.rayTracingTier.globalIlluminationRaysPerPixel;
    rays = std::max(rays, raysPerPixel);
    options.rtGlobalIlluminationClamp =
        brightestRay / std::max(options.exposure, 0.01f);
}

void lightenForLivePlayback(RenderOptions& options)
{
    // Antialiases as the upscaler does at full size, but the platform's upscaler
    // takes some 50 ms to make for every new size of a panel.
    options.upscaling.enabled = false;
    options.temporalAntialiasing.enabled = true;

    // One ray speckles more than four, so its limit is stricter.
    constexpr auto clampShare = 0.5f;

    options.rayTracingTier =
        Blocks::makeRayTracingTier(Blocks::RayTracingProfile::Balanced);
    options.rayTracingTier.globalIlluminationRaysPerPixel = 1;
    options.rtGlobalIlluminationClamp *= clampShare;
}
} // namespace

RenderOptions renderOptionsFor(const Look& look,
                               const CameraPose& native,
                               const SceneCamera& camera,
                               float stageEnvironment,
                               int height,
                               double filmTime)
{
    auto options = RenderOptions {};
    options.timeSeconds = static_cast<float>(filmTime);
    options.exposure = look.exposure;
    options.environmentIntensity = look.environmentIntensity * stageEnvironment;
    options.tonemapper =
        look.filmicTone ? Tonemapper::AcesHill : Tonemapper::KhronosPbrNeutral;
    options.multiscatterSpecular = true;
    options.shadows = softenedShadows();

    options.bloom.enabled = look.bloom > 0.f;
    options.bloom.intensity = look.bloom;

    options.lens.enabled = look.vignette > 0.f || look.grain > 0.f;
    options.lens.vignette = look.vignette;
    options.lens.grain = look.grain;

    options.colourGrading.enabled = true;
    options.colourGrading.contrast = look.grade.contrast;
    options.colourGrading.saturation = look.grade.saturation;
    options.colourGrading.gain = look.grade.tint;
    options.colourGrading.lift = look.grade.lift;

    options.depthOfField = lensFor(look.focus, native, camera, height);

    // The traced light is one jittered ray set a pixel, which only a temporal
    // resolve smooths; the upscaler is one at full size too.
    options.upscaling.enabled = true;
    options.sampleCount = 1;

    if (look.lighting == Lighting::RayTraced)
    {
        enableRayTracedLighting(options,
                                qualityForThisDevice(),
                                look.occlusionRadius,
                                look.bouncedLight);
        options.rtShadows = options.rtShadows && look.tracedShadows;
        options.rtReflections = options.rtReflections && look.reflections;
        keepBouncedLightFromSpeckling(options);
    }
    else
    {
        options.screenOcclusion.enabled = true;
        options.screenOcclusion.radius = look.occlusionRadius;
    }

    return options;
}

bool TakeRenderer::setTake(const Take& takeToShow)
{
    const auto* found = findStage(takeToShow.stage);

    if (found == nullptr)
        return false;

    take = takeToShow;

    if (found != stage)
    {
        stage = found;
        gpuStage = &stageOnGpu(*stage);
        renderer.setEnvironment(
            EnvironmentLighting::fromHdr(stage->getEnvironment()));
    }

    cut();
    return true;
}

void TakeRenderer::cut()
{
    renderer.resetTemporalHistory();
    lastLighting.reset();
}

void TakeRenderer::render(eacp::GPU::Frame& frame,
                          double filmTime,
                          const CropWindow& crop,
                          CropMethod method)
{
    if (stage == nullptr)
        return;

    auto native = cameraAt(take, filmTime);
    auto camera = cameraForCrop(native, crop, method);
    auto options = renderOptionsFor(take.look,
                                    native,
                                    camera,
                                    stage->getEnvironmentIntensity(),
                                    static_cast<int>(frame.pixelSize().y),
                                    filmTime);

    if (quality == RenderQuality::Live)
        lightenForLivePlayback(options);

    if (drawsUnseen)
        options.frustumCulling = false;

    auto now = stage->frameAt(filmTime, take.blocking);

    if (lastLighting
        && isLightingCut(*lastLighting, now.lighting, options.rtShadows))
        cut();

    gpuStage->light(now.lighting, options.rtShadows);
    lastLighting = std::move(now.lighting);

    pose.update(std::move(now.pose));
    renderer.render(frame, gpuStage->model, camera, options, pose.deformation());
}

void TakeRenderer::warmUp(eacp::GPU::Frame& frame,
                          double filmTime,
                          const CropWindow& crop)
{
    drawsUnseen = true;
    render(frame, filmTime, crop);
    drawsUnseen = false;
    cut();
}

void TakeRenderer::render(eacp::GPU::Frame& frame, double filmTime)
{
    auto size = frame.pixelSize();

    if (size.x >= 1.f && size.y >= 1.f)
        render(frame, filmTime, centredCrop(size.x / size.y));
}
} // namespace Avenger
