#pragma once

#include "Film/Kit/Materials/SurfaceTextures.h"
#include "Film/Kit/Materials/Wood.h"

// Plastics, metals and glass. Colours are linear.
namespace Avenger::Materials
{
// A moulded case with a fine spark-eroded grain, 0.1 m.
Material mattePlastic(StageBuilder& builder,
                      const Vec3& colour = {0.018f, 0.018f, 0.019f});

// Smooth and shiny, with faint smudges, 0.6 m: a keyboard's case, a pickguard.
Material glossyPlastic(StageBuilder& builder,
                       const Vec3& colour = {0.012f, 0.012f, 0.013f});

inline constexpr auto keyboardRed = Vec3 {0.5f, 0.012f, 0.012f};

Material pianoKeyWhite(StageBuilder& builder);
Material pianoKeyBlack(StageBuilder& builder);

// Cables, feet and tyres of stands, pedals' treads.
Material rubber(StageBuilder& builder, const Vec3& colour = {0.016f, 0.016f, 0.016f});

// Soft imitation leather: headphone pads.
Material softTouch(StageBuilder& builder,
                   const Vec3& colour = {0.018f, 0.018f, 0.02f});

// A coated head: a fine rough white film, scuffed by sticks as `wear` goes to
// 1. 0.4 m of UV.
Material drumHead(StageBuilder& builder, float wear = 0.4f);

Material chrome(StageBuilder& builder);

// Brushed along u, or along v; 0.2 m.
Material brushedAluminium(StageBuilder& builder, Grain brushing = Grain::AlongU);

// Baked black paint on steel: stands and racks. 0.05 m.
Material powderCoat(StageBuilder& builder,
                    const Vec3& colour = {0.014f, 0.014f, 0.015f});

enum class CymbalUvs
{
    // u runs around and v from the centre outwards, both in metres, as on a
    // lathed mesh; the tangent runs around. 0.1 m of v, 0.3 m of u.
    Lathe,

    // u and v are metres across the cymbal, (0, 0) its centre, and the tangent
    // runs along u.
    Planar
};

struct CymbalSettings
{
    CymbalUvs uvs = CymbalUvs::Lathe;

    // For planar UVs, in metres.
    float diameter = 0.46f;
};

Material cymbalBronze(StageBuilder& builder, const CymbalSettings& settings = {});

// Frets, plain strings, screws, satin microphone bodies.
Material nickel(StageBuilder& builder, float roughness = 0.24f);

// A wound string: its windings are 0.4 mm along v.
Material woundString(StageBuilder& builder);

inline constexpr auto grilleGold = Vec3 {0.78f, 0.55f, 0.27f};
inline constexpr auto grilleSilver = Vec3 {0.66f, 0.66f, 0.65f};
inline constexpr auto grilleBlack = Vec3 {0.03f, 0.03f, 0.032f};

// Woven wire with dark gaps, 2 mm from wire to wire, 0.02 m.
Material microphoneGrille(StageBuilder& builder, const Vec3& colour = grilleGold);

// See-through black gauze. Needs no backing, and is drawn from both sides.
Material popFilterMesh(StageBuilder& builder);

// Thin and clear: spectacles, a window, a lamp's cover.
Material clearGlass(StageBuilder& builder);

// A dark display that is off.
Material screenGlass(StageBuilder& builder);

// A lit display showing a picture. The mesh's UVs run 0 to 1 over the screen,
// the picture's top at v = 1, as on makeBox. `name` tells pictures apart.
Material litScreen(StageBuilder& builder,
                   const std::string& name,
                   ImageData picture,
                   float brightness = 2.f);
} // namespace Avenger::Materials
