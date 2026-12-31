#pragma once

#include "Film/Core/StageBuilder.h"
#include "Film/Core/StageLighting.h"

#include <EACPModels/Animation/PoseEvaluation.h>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace Avenger
{
// Where a stage's nodes are at one moment. It starts at the placements the
// stage was built with, so pose() only touches what moves.
class StagePose
{
public:
    explicit StagePose(const EACPModels::Model& modelToPose);

    // The placement the node was built with, relative to its parent.
    const TRS& rest(NodeHandle node) const;

    // Puts the node there instead, relative to its parent.
    void place(NodeHandle node, const TRS& placement);

    // Turns the node about its own origin from its rest placement: a joint.
    void turn(NodeHandle node, const Quat& rotation);

    // Moves the node from its rest placement, along its parent's axes.
    void shift(NodeHandle node, const Vec3& offset);

    // For a mesh that was given morph targets.
    void setMorphWeight(NodeHandle node, int target, float weight);

    // Takes the node and all that hangs from it out of the picture, for the
    // camera and for shadows, reflections and bounced light alike. Placing or
    // turning it does not bring it back; show() does, unless a node above it
    // is hidden. Its lights are off for as long.
    void hide(NodeHandle node);
    void show(NodeHandle node);

    // Lights are nodes: they shine from wherever theirs is posed. These four
    // work on the light of the node and on every light below it, so a group
    // is a set of lights.
    void switchOn(NodeHandle lights);
    void switchOff(NodeHandle lights);

    // Times the intensity it was built with; 0 is off.
    void scaleLight(NodeHandle lights, float factor);

    // Instead of the colour it was built with, linear.
    void setLightColour(NodeHandle lights, const Vec3& colour);

    // What a material gives off, instead of what it was built with: a linear
    // colour times a strength, and times its emissive picture if it has one.
    // Everything of that material glows alike.
    void setGlow(MaterialHandle material, const Vec3& colour, float strength = 1.f);

    // Times what it was built with; 0 is dark.
    void scaleGlow(MaterialHandle material, float factor);

    // Marks the lighting with a number of the take's choosing. When it changes
    // within a shot, the traced light starts afresh rather than fade over (see
    // docs/claude/film-kit.md). Needed for sudden changes of glow alone.
    void lightingCue(int number);

    const EACPModels::Pose& getPose() const;

    // Every node's world matrix, for the renderer.
    EACPModels::EvaluatedPose evaluate() const;

    // The lights and glows that go with it; `evaluated` is evaluate()'s.
    StageLighting lighting(const EACPModels::EvaluatedPose& evaluated) const;

private:
    struct LightChange
    {
        std::optional<bool> isOn;
        std::optional<Vec3> colour;
        float scale = 1.f;
    };

    bool isHidden(int node) const;
    std::optional<EACPModels::PunctualLight> lightAt(int node,
                                                     const Mat4& world) const;

    const EACPModels::Model& model;
    EACPModels::Pose pose;
    std::set<int> hidden;
    std::map<int, LightChange> lightChanges;
    std::map<int, Vec3> glows;
    int cue = 0;
};

// What a take changes about its stage after the stage's own pose(): who is
// there, where and how, and how it is lit. Of film time and of nothing else,
// like pose().
using Blocking = std::function<void(double filmTime, StagePose& pose)>;

// All that differs from one moment, and one take, of a stage to another.
struct StageFrame
{
    EACPModels::EvaluatedPose pose;
    StageLighting lighting;
};

// One room with its performer, instrument, props and lights.
class Stage
{
public:
    virtual ~Stage() = default;

    // Called once. Keep the handles of what moves as members.
    virtual void build(StageBuilder& builder) = 0;

    // Film time in seconds. Must depend on nothing else: frames are drawn out
    // of order, and by several cameras at once.
    virtual void pose(double filmTime, StagePose& pose) const;
};

// A stage after build(): ready to draw, nothing of it on the GPU yet.
class BuiltStage
{
public:
    BuiltStage(std::string idToUse, std::unique_ptr<Stage> stageToBuild);

    const std::string& getId() const;
    const EACPModels::Model& getModel() const;
    const EACPModels::HdrImage& getEnvironment() const;
    float getEnvironmentIntensity() const;

    // Every node's world matrix at a film time, for the renderer. Changes
    // nothing here, so each caller can have a blocking of its own.
    EACPModels::EvaluatedPose poseAt(double filmTime,
                                     const Blocking& blocking = {}) const;

    // The same with the lights and glows.
    StageFrame frameAt(double filmTime, const Blocking& blocking = {}) const;

private:
    StagePose posedAt(double filmTime, const Blocking& blocking) const;

    std::string id;
    std::unique_ptr<Stage> stage;
    EACPModels::Model model;
    EACPModels::HdrImage environment;
    float environmentIntensity = 1.f;
};

// The stage with this id, built the first time it is asked for and kept, or
// null when there is none. For the main thread.
const BuiltStage* findStage(std::string_view id);

// Every registered id in alphabetical order, one registered twice listed twice.
EACPModels::Vector<std::string> stageIds();

struct StageRegistration
{
    StageRegistration(const std::string& id,
                      std::function<std::unique_ptr<Stage>()> make);
};
} // namespace Avenger

#define AVENGER_JOIN_NAMES(a, b) a##b
#define AVENGER_UNIQUE_NAME(name, line) AVENGER_JOIN_NAMES(name, line)

// At the bottom of the stage's .cpp, inside namespace Avenger:
//   AVENGER_STAGE("drum-booth/drummer", DrumBooth)
#define AVENGER_STAGE(id, StageType)                                                \
    [[maybe_unused]] static const ::Avenger::StageRegistration AVENGER_UNIQUE_NAME( \
        stageRegistration, __LINE__) {                                              \
        id,                                                                         \
        []() -> std::unique_ptr<::Avenger::Stage>                                   \
        { return std::make_unique<StageType>(); }};
