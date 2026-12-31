#include "Film/Core/StageBuilder.h"

#include "Film/Core/StageLighting.h"

#include <EACPModels/Scene/PunctualLights.h>
#include <EACPModels/Scene/SceneBuilding.h>

#include <eacp/Core/Utils/Format.h>

#include <cmath>
#include <numbers>
#include <utility>

namespace Avenger
{
using namespace EACPModels;

namespace
{
float radians(float degrees)
{
    return degrees * std::numbers::pi_v<float> / 180.f;
}

Light makeLight(LightType type, const LightSettings& settings)
{
    auto light = Light {};
    light.name = settings.name;
    light.type = type;
    light.colour = settings.colour;
    light.intensity = settings.intensity;
    light.range = settings.range;
    light.size = settings.size;
    return light;
}
} // namespace

TRS at(const Vec3& position, const Quat& rotation, float scale)
{
    auto placement = TRS {};
    placement.translation = position;
    placement.rotation = rotation;
    placement.scale = {scale, scale, scale};
    return placement;
}

Quat turnX(float degrees)
{
    return Quat::fromAxisAngle({1.f, 0.f, 0.f}, radians(degrees));
}

Quat turnY(float degrees)
{
    return Quat::fromAxisAngle({0.f, 1.f, 0.f}, radians(degrees));
}

Quat turnZ(float degrees)
{
    return Quat::fromAxisAngle({0.f, 0.f, 1.f}, radians(degrees));
}

Quat aimAt(const Vec3& position, const Vec3& target)
{
    auto forward = normalize(target - position);
    auto isVertical = std::abs(forward.y) > 0.999f;
    auto up = isVertical ? Vec3 {0.f, 0.f, -1.f} : Vec3 {0.f, 1.f, 0.f};
    return Quat::fromMat4(Mat4::lookAt(position, target, up).inverted());
}

NodeHandle StageBuilder::group(const std::string& name,
                               const TRS& placement,
                               NodeHandle parent)
{
    auto node = Node {};
    node.name = name;
    node.local = placement;
    return addNode(std::move(node), parent);
}

MaterialHandle StageBuilder::material(Material material)
{
    model.materials.add(std::move(material));
    return {model.materials.size() - 1};
}

MaterialHandle StageBuilder::material(const std::string& name,
                                      const Vec3& colour,
                                      float roughness,
                                      float metallic)
{
    auto plain = Material {};
    plain.name = name;
    plain.baseColourFactor = {colour.x, colour.y, colour.z, 1.f};
    plain.roughnessFactor = roughness;
    plain.metallicFactor = metallic;
    return material(std::move(plain));
}

TextureSlot StageBuilder::texture(ImageData image, bool srgb, const Sampler& sampler)
{
    model.images.add(std::move(image));
    model.samplers.add(sampler);

    auto reference = TextureRef {};
    reference.imageIndex = model.images.size() - 1;
    reference.samplerIndex = model.samplers.size() - 1;
    model.textures.add(reference);

    auto slot = TextureSlot {};
    slot.textureIndex = model.textures.size() - 1;
    slot.srgb = srgb;
    return slot;
}

MeshHandle StageBuilder::mesh(const std::string& name,
                              Primitive primitive,
                              MaterialHandle material)
{
    primitive.materialIndex = material.index;

    if (primitive.bounds.empty())
        for (const auto& vertex: primitive.vertices)
            primitive.bounds.include(vertex.position);

    auto added = Mesh {};
    added.name = name;
    added.bounds = primitive.bounds;
    added.primitives.add(std::move(primitive));
    model.meshes.add(std::move(added));
    return {model.meshes.size() - 1};
}

NodeHandle StageBuilder::add(const std::string& name,
                             MeshHandle mesh,
                             const TRS& placement,
                             NodeHandle parent)
{
    auto node = Node {};
    node.name = name;
    node.meshIndex = mesh.index;
    node.local = placement;
    return addNode(std::move(node), parent);
}

NodeHandle StageBuilder::add(const std::string& name,
                             Primitive primitive,
                             MaterialHandle material,
                             const TRS& placement,
                             NodeHandle parent)
{
    return add(name, mesh(name, std::move(primitive), material), placement, parent);
}

NodeHandle StageBuilder::sun(const LightSettings& settings,
                             const Vec3& direction,
                             NodeHandle parent)
{
    return addLight(makeLight(LightType::Directional, settings),
                    settings,
                    at({}, aimAt({}, direction)),
                    parent);
}

NodeHandle StageBuilder::point(const LightSettings& settings,
                               const Vec3& position,
                               NodeHandle parent)
{
    return addLight(
        makeLight(LightType::Point, settings), settings, at(position), parent);
}

NodeHandle StageBuilder::spot(const LightSettings& settings,
                              const Vec3& position,
                              const Vec3& target,
                              float innerAngle,
                              float outerAngle,
                              NodeHandle parent)
{
    auto light = makeLight(LightType::Spot, settings);
    light.innerConeAngle = radians(innerAngle);
    light.outerConeAngle = radians(outerAngle);
    return addLight(light, settings, at(position, aimAt(position, target)), parent);
}

NodeHandle StageBuilder::rect(const LightSettings& settings,
                              const Vec3& position,
                              const Vec3& target,
                              const Vec2& size,
                              NodeHandle parent)
{
    auto light = makeLight(LightType::Rect, settings);
    light.width = size.x;
    light.height = size.y;
    return addLight(light, settings, at(position, aimAt(position, target)), parent);
}

void StageBuilder::setEnvironment(HdrImage image, float intensity)
{
    environment = std::move(image);
    environmentIntensity = intensity;
}

Model& StageBuilder::getModel()
{
    return model;
}

const HdrImage& StageBuilder::getEnvironment() const
{
    return environment;
}

float StageBuilder::getEnvironmentIntensity() const
{
    return environmentIntensity;
}

NodeHandle StageBuilder::addNode(Node node, NodeHandle parent)
{
    auto index = model.nodes.size();
    node.parent = parent.index;
    model.nodes.add(std::move(node));

    if (parent.isValid())
        model.nodes[parent.index].children.add(index);

    return {index};
}

NodeHandle StageBuilder::addLight(const Light& light,
                                  const LightSettings& settings,
                                  const TRS& placement,
                                  NodeHandle parent)
{
    auto index = addLightNode(model, light, placement);
    auto& node = model.nodes[index];
    node.parent = parent.index;

    if (!settings.castsShadows || !settings.isOn)
        node.extras = parseExtras(eacp::Strings::format(R"({{"{}": {}, "{}": {}}})",
                                                        castsShadowsProperty,
                                                        settings.castsShadows,
                                                        startsOffProperty,
                                                        !settings.isOn));

    if (parent.isValid())
        model.nodes[parent.index].children.add(index);

    return {index};
}
} // namespace Avenger
