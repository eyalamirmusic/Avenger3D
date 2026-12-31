#include "Film/Core/Stage.h"

#include <EACPModels/Lighting/NeutralEnvironment.h>
#include <EACPModels/Scene/SceneBuilding.h>
#include <EACPModels/Scene/SceneTraversal.h>

#include <algorithm>
#include <map>
#include <utility>

namespace Avenger
{
using namespace EACPModels;

namespace
{
struct StageEntry
{
    std::string id;
    std::function<std::unique_ptr<Stage>()> make;
};

// Inside a function, so that it is there for the first registration, whichever
// file that comes from.
Vector<StageEntry>& stageEntries()
{
    static auto entries = Vector<StageEntry> {};
    return entries;
}

// Where hidden nodes are: a speck far below the floor. Not of size zero, for
// a matrix without an inverse has no normals and need not trace everywhere.
Mat4 hiddenPlace()
{
    return Mat4::translation({0.f, -1000.f, 0.f}) * Mat4::scale(1e-3f);
}

void moveOutOfSight(const Model& model, int node, Vector<Mat4>& worlds)
{
    worlds[node] = hiddenPlace();

    for (auto child: model.nodes[node].children)
        moveOutOfSight(model, child, worlds);
}

template <typename Change>
void changeLights(const Model& model, int node, Change&& change)
{
    if (builtLightOf(model, node))
        change(node);

    for (auto child: model.nodes[node].children)
        changeLights(model, child, change);
}
} // namespace

StagePose::StagePose(const Model& modelToPose)
    : model(modelToPose)
    , pose(restPose(modelToPose))
{
}

const TRS& StagePose::rest(NodeHandle node) const
{
    return model.nodes[node.index].local;
}

void StagePose::place(NodeHandle node, const TRS& placement)
{
    pose.locals[node.index] = placement;
}

void StagePose::turn(NodeHandle node, const Quat& rotation)
{
    pose.locals[node.index].rotation = rest(node).rotation * rotation;
}

void StagePose::shift(NodeHandle node, const Vec3& offset)
{
    pose.locals[node.index].translation = rest(node).translation + offset;
}

void StagePose::setMorphWeight(NodeHandle node, int target, float weight)
{
    auto& weights = pose.weights[node.index];

    if (weights.size() <= target)
        weights.resize(target + 1, 0.f);

    weights[target] = weight;
}

void StagePose::hide(NodeHandle node)
{
    hidden.insert(node.index);
}

void StagePose::show(NodeHandle node)
{
    hidden.erase(node.index);
}

void StagePose::switchOn(NodeHandle lights)
{
    changeLights(
        model, lights.index, [this](int node) { lightChanges[node].isOn = true; });
}

void StagePose::switchOff(NodeHandle lights)
{
    changeLights(
        model, lights.index, [this](int node) { lightChanges[node].isOn = false; });
}

void StagePose::scaleLight(NodeHandle lights, float factor)
{
    changeLights(model,
                 lights.index,
                 [this, factor](int node) { lightChanges[node].scale = factor; });
}

void StagePose::setLightColour(NodeHandle lights, const Vec3& colour)
{
    changeLights(model,
                 lights.index,
                 [this, &colour](int node) { lightChanges[node].colour = colour; });
}

void StagePose::setGlow(MaterialHandle material, const Vec3& colour, float strength)
{
    glows[material.index] = colour * strength;
}

void StagePose::scaleGlow(MaterialHandle material, float factor)
{
    const auto& built = model.materials[material.index];
    setGlow(material, built.emissiveFactor, built.emissiveStrength * factor);
}

void StagePose::lightingCue(int number)
{
    cue = number;
}

bool StagePose::isHidden(int node) const
{
    if (hidden.empty())
        return false;

    for (; node >= 0; node = model.nodes[node].parent)
        if (hidden.contains(node))
            return true;

    return false;
}

// As gatherSceneLights() places a light, with this pose's changes.
std::optional<PunctualLight> StagePose::lightAt(int node, const Mat4& world) const
{
    auto source = builtLightOf(model, node);

    if (!source || isHidden(node))
        return {};

    const auto& extras = model.nodes[node].extras;
    auto found = lightChanges.find(node);
    auto change = found != lightChanges.end() ? found->second : LightChange {};
    auto startsOn = !extras.getBool(startsOffProperty).value_or(false);

    if (!change.isOn.value_or(startsOn) || change.scale <= 0.f)
        return {};

    if (auto radius = extras.getNumber(shadowRadiusProperty);
        radius && *radius > 0.0)
        source->size = 2.f * static_cast<float>(*radius);

    source->colour = change.colour.value_or(source->colour);
    source->intensity *= change.scale;

    auto light = placeLight(*source, world);
    light.castsShadows =
        light.castsShadows && extras.getBool(castsShadowsProperty).value_or(true);
    return light;
}

StageLighting StagePose::lighting(const EvaluatedPose& evaluated) const
{
    auto result = StageLighting {};
    result.cue = cue;

    // In gatherSceneLights()'s order, by which the renderer deals out shadows.
    visitSceneNodes(model,
                    [&](int node, const Mat4&)
                    {
                        auto world = evaluated.worldMatrixOf(node);

                        if (auto light = lightAt(node, world))
                            result.lights.add(PosedLight {node, *light});
                    });

    for (const auto& [material, emission]: glows)
        result.glows.add(PosedGlow {material, emission});

    return result;
}

const Pose& StagePose::getPose() const
{
    return pose;
}

EvaluatedPose StagePose::evaluate() const
{
    auto evaluated = evaluatePose(model, pose);

    // On the world matrices, so that it is out of sight wherever its parents
    // are and however they are turned.
    for (auto node: hidden)
        moveOutOfSight(model, node, evaluated.worldMatrices);

    return evaluated;
}

void Stage::pose(double, StagePose&) const {}

BuiltStage::BuiltStage(std::string idToUse, std::unique_ptr<Stage> stageToBuild)
    : id(std::move(idToUse))
    , stage(std::move(stageToBuild))
{
    auto builder = StageBuilder {};
    stage->build(builder);

    environment = builder.getEnvironment();
    environmentIntensity = builder.getEnvironmentIntensity();
    model = std::move(builder.getModel());
    model.bounds = sceneBounds(model);

    if (!environment.isValid())
        environment = makeNeutralEnvironment();
}

const std::string& BuiltStage::getId() const
{
    return id;
}

const Model& BuiltStage::getModel() const
{
    return model;
}

const HdrImage& BuiltStage::getEnvironment() const
{
    return environment;
}

float BuiltStage::getEnvironmentIntensity() const
{
    return environmentIntensity;
}

StagePose BuiltStage::posedAt(double filmTime, const Blocking& blocking) const
{
    auto posed = StagePose {model};
    stage->pose(filmTime, posed);

    if (blocking)
        blocking(filmTime, posed);

    return posed;
}

EvaluatedPose BuiltStage::poseAt(double filmTime, const Blocking& blocking) const
{
    return posedAt(filmTime, blocking).evaluate();
}

StageFrame BuiltStage::frameAt(double filmTime, const Blocking& blocking) const
{
    auto posed = posedAt(filmTime, blocking);
    auto frame = StageFrame {};
    frame.pose = posed.evaluate();
    frame.lighting = posed.lighting(frame.pose);
    return frame;
}

const BuiltStage* findStage(std::string_view id)
{
    static auto built =
        std::map<std::string, std::unique_ptr<BuiltStage>, std::less<>> {};

    if (auto found = built.find(id); found != built.end())
        return found->second.get();

    for (const auto& entry: stageEntries())
        if (entry.id == id)
        {
            auto stage = std::make_unique<BuiltStage>(entry.id, entry.make());
            return built.emplace(entry.id, std::move(stage)).first->second.get();
        }

    return nullptr;
}

Vector<std::string> stageIds()
{
    auto ids = Vector<std::string> {};

    for (const auto& entry: stageEntries())
        ids.add(entry.id);

    std::sort(ids.begin(), ids.end());
    return ids;
}

StageRegistration::StageRegistration(const std::string& id,
                                     std::function<std::unique_ptr<Stage>()> make)
{
    stageEntries().add(StageEntry {id, std::move(make)});
}
} // namespace Avenger
