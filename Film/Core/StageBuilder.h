#pragma once

#include <EACPModels/Lighting/HdrImage.h>
#include <EACPModels/Model/Model.h>

#include <optional>
#include <string>

namespace Avenger
{
using EACPModels::Mat4;
using EACPModels::Quat;
using EACPModels::TRS;
using EACPModels::Vec2;
using EACPModels::Vec3;
using EACPModels::Vec4;

// What StageBuilder hands back for each thing it adds. A default-made one is
// no thing at all: as a parent, the stage itself.
struct NodeHandle
{
    bool isValid() const { return index >= 0; }

    int index = -1;
};

struct MeshHandle
{
    int index = -1;
};

struct MaterialHandle
{
    int index = -1;
};

// What every kind of light has. Intensity is in lux for a sun and in candela
// for the others.
struct LightSettings
{
    std::string name = "Light";
    Vec3 colour {1.f, 1.f, 1.f};
    float intensity = 1.f;

    // Where the light has faded to nothing, in metres; none is unlimited.
    std::optional<float> range;

    // The emitter's diameter in metres, which softens shadows (for a sun, its
    // angular diameter in radians).
    float size = 0.f;

    // Few lights get a shadow (see docs/claude/film-kit.md): turn it off for
    // fills, so the key light has one.
    bool castsShadows = true;

    // Off is for alternative lights: off, and out of the way of the others'
    // shadows, until a take switches it on (StagePose::switchOn).
    bool isOn = true;
};

// A placement from a position, a rotation and a scale, each optional.
TRS at(const Vec3& position, const Quat& rotation = {}, float scale = 1.f);

// Rotations in degrees, counter-clockwise seen from the axis's positive end.
Quat turnX(float degrees);
Quat turnY(float degrees);
Quat turnZ(float degrees);

// The rotation that points a node's -Z at `target` from `position`, which is
// how lights shine, with its +X level.
Quat aimAt(const Vec3& position, const Vec3& target);

// Collects one stage's nodes, meshes, materials and lights into a Model. Every
// placement is relative to the parent node.
class StageBuilder
{
public:
    // An empty node, to hang other nodes from and to move them together.
    NodeHandle group(const std::string& name,
                     const TRS& placement = {},
                     NodeHandle parent = {});

    MaterialHandle material(EACPModels::Material material);

    // A plain material: linear colour, and nothing else out of the ordinary.
    MaterialHandle material(const std::string& name,
                            const Vec3& colour,
                            float roughness,
                            float metallic = 0.f);

    // A picture for a slot of a Material. srgb for colours, not for normals,
    // roughness and other data.
    EACPModels::TextureSlot texture(EACPModels::ImageData image,
                                    bool srgb,
                                    const EACPModels::Sampler& sampler = {});

    // A mesh to add() many times over, uploaded once.
    MeshHandle mesh(const std::string& name,
                    EACPModels::Primitive primitive,
                    MaterialHandle material);

    NodeHandle add(const std::string& name,
                   MeshHandle mesh,
                   const TRS& placement = {},
                   NodeHandle parent = {});

    NodeHandle add(const std::string& name,
                   EACPModels::Primitive primitive,
                   MaterialHandle material,
                   const TRS& placement = {},
                   NodeHandle parent = {});

    // The four kinds of light. Each is a node: keep its handle, or that of a
    // group it is in, to move it and to change it per take (StagePose).

    // Light that travels along `direction`, from everywhere.
    NodeHandle sun(const LightSettings& settings,
                   const Vec3& direction,
                   NodeHandle parent = {});

    NodeHandle point(const LightSettings& settings,
                     const Vec3& position,
                     NodeHandle parent = {});

    // Cone angles in degrees, from the axis to the edge: full light inside the
    // inner one, none outside the outer one.
    NodeHandle spot(const LightSettings& settings,
                    const Vec3& position,
                    const Vec3& target,
                    float innerAngle,
                    float outerAngle,
                    NodeHandle parent = {});

    // A one-sided glowing rectangle, a soft box: size is width by height. It is
    // not visible itself; add an emissive quad where the camera may see it.
    NodeHandle rect(const LightSettings& settings,
                    const Vec3& position,
                    const Vec3& target,
                    const Vec2& size,
                    NodeHandle parent = {});

    // The light around the stage, and what metal reflects where it sees no
    // surface. A dim neutral studio unless set.
    void setEnvironment(EACPModels::HdrImage image, float intensity = 1.f);

    // Everything so far, for what has no function here (skins, morph targets,
    // instances). Node, mesh and material handles are indices into it.
    EACPModels::Model& getModel();

    const EACPModels::HdrImage& getEnvironment() const;
    float getEnvironmentIntensity() const;

private:
    NodeHandle addNode(EACPModels::Node node, NodeHandle parent);
    NodeHandle addLight(const EACPModels::Light& light,
                        const LightSettings& settings,
                        const TRS& placement,
                        NodeHandle parent);

    EACPModels::Model model;
    EACPModels::HdrImage environment;
    float environmentIntensity = 0.3f;
};
} // namespace Avenger
