#pragma once

#include "Film/Kit/Materials/SurfaceTextures.h"

// What the musicians themselves are made of.
namespace Avenger::Materials
{
inline constexpr auto skinFair = Vec3 {0.6f, 0.36f, 0.25f};
inline constexpr auto skinOlive = Vec3 {0.46f, 0.26f, 0.165f};
inline constexpr auto skinTan = Vec3 {0.33f, 0.17f, 0.1f};

struct SkinSettings
{
    Vec3 tone = skinOlive;

    // Red and pale patches: 0 is a doll's, 1 weather-beaten.
    float variation = 0.5f;

    // 0 is powdered, 1 shiny, as a bald head under a lamp.
    float shine = 0.4f;

    // How much is left of the reflection where one looks along the skin. All of
    // it draws white streaks into the hollows of a hand in a bright room.
    float grazing = 1.f;
};

// Pores over 0.12 m, patches and faint veins over 0.35 m. Redden cheeks, ears and knuckles with
// the mesh's vertex colours, which multiply every material's.
Material skin(StageBuilder& builder, const SkinSettings& settings = {});

// Skin without any textures, for a head that paints all of its own.
Material plainSkin(const Vec3& tone);

// The same skin at a point, UVs in metres, for a picture that adds something of
// its own to it: use it with a recipe that is tinted, in place of skin()'s.
SurfaceTexel skinTexel(const Vec2& metres, float variation);

Material lips(StageBuilder& builder, const Vec3& colour = {0.36f, 0.12f, 0.09f});

inline constexpr auto hairDark = Vec3 {0.016f, 0.011f, 0.008f};
inline constexpr auto hairBrown = Vec3 {0.06f, 0.032f, 0.017f};
inline constexpr auto hairGrey = Vec3 {0.34f, 0.33f, 0.31f};

struct HairSettings
{
    Vec3 colour = hairDark;

    // 0 is straight, 1 tight ringlets.
    float curl = 0.f;
};

// Strands run along v, from root to tip; 0.12 m across, 0.24 m along.
Material hair(StageBuilder& builder, const HairSettings& settings = {});
} // namespace Avenger::Materials
