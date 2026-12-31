#pragma once

#include "Film/Core/Look.h"
#include "Film/Core/Stage.h"

#include <EACPModels/Common.h>

#include <functional>
#include <string>
#include <string_view>

namespace Avenger
{
// A camera at one moment, in the stage's space.
struct CameraPose
{
    EACPModels::Vec3 eye;
    EACPModels::Vec3 target;

    // Degrees the camera is turned about its view, clockwise seen from behind
    // it: the picture leans the other way, to the left. 0 is level.
    float roll = 0.f;

    // Degrees from the top to the bottom of the take's native 16:9 frame,
    // whatever shape the panels are: they show windows of it (Crop.h).
    float fieldOfView = 40.f;

    // How unsteady the hands are: 0 is a tripod, 1 a calm operator (a few
    // millimetres and a third of a degree), 3 a restless one.
    float handheld = 0.f;

    float nearPlane = 0.05f;
    float farPlane = 100.f;
};

using CameraFunction = std::function<CameraPose(double filmTime)>;

// One camera setup on a stage. The camera is a function of film time in
// seconds and of nothing else.
struct Take
{
    std::string id;
    std::string stage;
    CameraFunction camera;
    Look look;

    // Who stands where, for this take alone. Empty leaves the stage as its
    // own pose() has it.
    Blocking blocking = {};
};

// The take with this id, or null.
const Take* findTake(std::string_view id);

// Every registered id in alphabetical order, one registered twice listed twice.
EACPModels::Vector<std::string> takeIds();

// The take's camera at a film time, unsteady hands included. Every take shakes
// in its own way, the same each time it is drawn.
CameraPose cameraAt(const Take& take, double filmTime);

struct TakeRegistration
{
    explicit TakeRegistration(Take take);
};
} // namespace Avenger

#define AVENGER_JOIN_TAKE_NAMES(a, b) a##b
#define AVENGER_UNIQUE_TAKE_NAME(name, line) AVENGER_JOIN_TAKE_NAMES(name, line)

// At the bottom of the take's .cpp, inside namespace Avenger, `camera` a
// function from film time to CameraPose and the last argument a Look:
//   AVENGER_TAKE("drummer/overhead", "drum-booth/drummer", camera, makeLook())
#define AVENGER_TAKE(id, stageId, camera, ...)                                 \
    [[maybe_unused]] static const ::Avenger::TakeRegistration                  \
        AVENGER_UNIQUE_TAKE_NAME(takeRegistration, __LINE__) {                 \
            ::Avenger::Take {id, stageId, camera, __VA_ARGS__}};

// The same with a Blocking, a function void(double filmTime, StagePose& pose):
//   AVENGER_TAKE_BLOCKED(
//       "drummer/overhead", "live-room", blocking, camera, makeLook())
#define AVENGER_TAKE_BLOCKED(id, stageId, blocking, camera, ...)               \
    [[maybe_unused]] static const ::Avenger::TakeRegistration                  \
        AVENGER_UNIQUE_TAKE_NAME(takeRegistration, __LINE__) {                 \
            ::Avenger::Take {id, stageId, camera, __VA_ARGS__, blocking}};
