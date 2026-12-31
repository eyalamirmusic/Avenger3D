#pragma once

#include <EACPModels/Model/Model.h>
#include <EACPModels/Scene/PunctualLights.h>

#include <optional>

namespace Avenger
{
// The node property, true, of a light that is off until a take switches it on.
inline constexpr auto startsOffProperty = "startsOff";

// A light as it shines at one moment.
struct PosedLight
{
    int node = -1;
    EACPModels::PunctualLight light;
};

// What a material gives off at one moment, its strength multiplied in.
struct PosedGlow
{
    int material = -1;
    EACPModels::Vec3 emission;
};

// How a stage is lit at one moment, for one renderer.
struct StageLighting
{
    // The lights that are on, in the order the renderer deals out shadows.
    EACPModels::Vector<PosedLight> lights;

    // The materials that glow differently from how they were built.
    EACPModels::Vector<PosedGlow> glows;

    // The take's own mark: another number is another lighting.
    int cue = 0;
};

// The light that a node carries, as it was built; none for most nodes.
std::optional<EACPModels::Light> builtLightOf(const EACPModels::Model& model,
                                              int node);

// The light of `lighting`, for the renderer.
EACPModels::Vector<EACPModels::PunctualLight>
    punctualLights(const StageLighting& lighting);

// Whether going from one to the other within a shot changes too much for the
// average of the frames before to be of use: another cue, or a third of the
// light in the room going, coming, changing colour or jumping elsewhere. With
// traced shadows any light going on or off is, for they are kept by number.
bool isLightingCut(const StageLighting& before,
                   const StageLighting& after,
                   bool tracedShadows);
} // namespace Avenger
