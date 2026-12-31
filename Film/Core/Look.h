#pragma once

#include <EACPModels/Common.h>

namespace Avenger
{
// A thin lens on a 24 mm tall sensor, its focal length following from the
// camera's field of view.
struct Focus
{
    // Metres from the eye, along the view; 0 focuses on the camera's target.
    float distance = 0.f;

    // The f-number: 1.4 blurs a lot, 8 hardly at all. 0 keeps everything sharp.
    float aperture = 0.f;
};

// On the finished picture, after the tone curve.
struct Grade
{
    // 1 leaves each as it is; above it is harder and more vivid.
    float contrast = 1.f;
    float saturation = 1.f;

    // Multiplies the picture's red, green and blue.
    EACPModels::Vec3 tint {1.f, 1.f, 1.f};

    // Added to the blacks and fading towards the whites: about 0.03 for a
    // faded film's milky shadows.
    EACPModels::Vec3 lift {0.f, 0.f, 0.f};
};

enum class Lighting
{
    // Traced shadows, reflections, occlusion and one bounce of light. Follows
    // nodes that move, but sees skinned and morphed meshes only as they were
    // built.
    RayTraced,

    // Shadow maps and screen-space occlusion, no bounce of light: follows
    // skinned and morphed meshes too, and draws faster.
    ShadowMaps
};

struct Look
{
    // Scales the light before the tone curve; 2 is one stop brighter.
    float exposure = 1.f;

    Focus focus;
    Grade grade;

    // Scales the stage's own environment intensity.
    float environmentIntensity = 1.f;

    // Off keeps colours as they are up to the highlights; on is the
    // ACES curve, harder and with deeper blacks.
    bool filmicTone = false;

    // The glow around bright things, darker corners (0.5 is strong) and film
    // grain (0.03 shows); 0 is none.
    float bloom = 0.05f;
    float vignette = 0.f;
    float grain = 0.f;

    Lighting lighting = Lighting::RayTraced;

    // Parts of Lighting::RayTraced. Traced shadows are softest and the only ones
    // rect lights have, but trail behind what moves (they average 32 frames);
    // off, shadow maps, which do not trail, take their place.
    bool tracedShadows = false;
    bool reflections = true;
    bool bouncedLight = true;

    // How far, in metres, surfaces darken each other where they meet.
    float occlusionRadius = 0.6f;
};
} // namespace Avenger
