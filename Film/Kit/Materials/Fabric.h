#pragma once

#include "Film/Kit/Materials/SurfaceTextures.h"

// Cloth and leather. Colours are linear and what the cloth is on average.
namespace Avenger::Materials
{
// T-shirt cotton: 1.25 mm knitted ribs along v, over 1 m of faint fading.
// All colours share their textures.
Material cottonJersey(StageBuilder& builder,
                      const Vec3& colour = {0.03f, 0.035f, 0.06f});

// A picture printed on cloth, transparent where the picture is. It reads UV 1,
// 0 to 1 over the print with the picture's top at v = 1, and the knit reads UV
// 0 in metres. Lay it a millimetre above the shirt.
Material clothPrint(StageBuilder& builder, const std::string& name, ImageData picture);

// Twill in indigo warp and white weft, its ribs diagonal, 0.2 m. `wash` runs
// from 0, dark and new, to 1, pale and worn.
Material denim(StageBuilder& builder, float wash = 0.35f);

struct CamouflageSettings
{
    // From the ground colour to the thinnest marks.
    Vec3 ground {0.108f, 0.082f, 0.053f};
    Vec3 green {0.049f, 0.041f, 0.025f};
    Vec3 brown {0.052f, 0.036f, 0.023f};
    Vec3 dark {0.012f, 0.0115f, 0.009f};
};

// Blotches of 0.05 to 0.2 m, repeating after 0.8 m.
Material camouflage(StageBuilder& builder, const CamouflageSettings& settings = {});

struct WovenSettings
{
    Vec3 colour {0.3f, 0.3f, 0.3f};

    // Metres from thread to thread: 0.0005 for a strap or fine canvas, 0.0012
    // for a banner, 0.0025 for sacking. The texture covers 128 threads.
    float threadPitch = 0.0012f;

    // How much threads differ in brightness, 0 to 1.
    float unevenness = 0.3f;
};

Material wovenFabric(StageBuilder& builder, const WovenSettings& settings = {});

// The coarse heathered cloth over the bright room's panels, 0.28 m.
Material acousticPanel(StageBuilder& builder,
                       const Vec3& colour = {0.16f, 0.2f, 0.25f});

// Pressed wool, 0.15 m.
Material felt(StageBuilder& builder, const Vec3& colour = {0.05f, 0.05f, 0.055f});

struct LeatherSettings
{
    Vec3 colour {0.014f, 0.013f, 0.013f};

    // 0 is dry and dull, 1 polished.
    float gloss = 0.55f;

    // 0 is new, 1 creased and rubbed.
    float wear = 0.4f;
};

// 0.2 m of grain.
Material leather(StageBuilder& builder, const LeatherSettings& settings = {});
} // namespace Avenger::Materials
