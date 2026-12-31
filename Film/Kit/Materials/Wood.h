#pragma once

#include "Film/Kit/Materials/SurfaceTextures.h"

namespace Avenger::Materials
{
enum class WoodTone
{
    Maple,
    Birch,
    Oak,
    Walnut,
    RedBrown
};

// The way the grain or the brushing runs in UV space.
enum class Grain
{
    AlongU,
    AlongV
};

struct FloorboardSettings
{
    WoodTone tone = WoodTone::Oak;

    // 0 is newly varnished, 1 scuffed dull.
    float wear = 0.4f;

    // Planks are 12 cm wide, their length along this.
    Grain grain = Grain::AlongU;
};

// 2.4 x 0.96 m of UV.
Material floorboards(StageBuilder& builder, const FloorboardSettings& settings = {});

struct WoodSettings
{
    WoodTone tone = WoodTone::Oak;
    Grain grain = Grain::AlongU;

    // 0.35 is a satin varnish, 0.6 bare wood.
    float roughness = 0.45f;

    // Multiplies the tone's colours: a stain.
    Vec3 stain {1.f, 1.f, 1.f};
};

// 1 m along the grain, 0.5 m across.
Material wood(StageBuilder& builder, const WoodSettings& settings = {});

// The same under a thick, glossy, clear coat.
Material lacqueredWood(StageBuilder& builder, const WoodSettings& settings = {});

// The orange-brown lacquer of the drum shells.
Material amberLacquer(StageBuilder& builder, Grain grain = Grain::AlongU);

// Polished black polyester, for the upright piano.
Material pianoBlack(StageBuilder& builder);

struct SunburstSettings
{
    // The body's outline in the UVs the face uses: planar, in metres, around
    // the texture's centre at UV (0, 0). The burst follows it. Without one it
    // is an ellipse that fills `size`.
    EACPModels::Vector<Vec2> outline;

    // What the texture covers, in metres; at least the outline's width and
    // height. Beyond it, and outside the outline, is the edge's colour, so the
    // body's sides may use the same planar UVs.
    Vec2 size {0.36f, 0.48f};

    // How far the dark edge reaches in, in metres.
    float edgeWidth = 0.07f;

    Vec3 centre {0.72f, 0.3f, 0.055f};
    Vec3 middle {0.36f, 0.06f, 0.01f};
    Vec3 edge {0.018f, 0.008f, 0.006f};
    Grain grain = Grain::AlongV;
};

Material sunburstLacquer(StageBuilder& builder,
                         const SunburstSettings& settings = {});
} // namespace Avenger::Materials
