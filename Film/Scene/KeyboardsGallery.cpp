#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Props/Keyboards.h"

#include <cmath>

namespace Avenger
{
namespace
{
constexpr auto workstationX = 1.75f;
constexpr auto stationX = -1.75f;

// The three instruments side by side, the red one in the middle, playing a
// slow walk up the keys.
class KeyboardsGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        builder.add(
            "Ground", makeFloor(14.f, 12.f), builder.material(Materials::studioGrey(builder)));

        red = Props::addRedKeyboard(builder);
        workstation = Props::addWorkstation(builder, {}, at({workstationX, 0.f, 0.f}));
        station = Props::addSynthStation(builder, {}, at({stationX, 0.f, 0.f}));

        builder.spot({.name = "Key", .intensity = 75.f, .size = 0.5f},
                     {1.6f, 3.6f, 2.6f},
                     {0.f, 0.8f, 0.f},
                     42.f,
                     60.f);
        builder.spot(
            {.name = "Fill", .intensity = 26.f, .size = 0.6f, .castsShadows = false},
            {-3.2f, 2.8f, -2.6f},
            {0.f, 0.8f, 0.f},
            45.f,
            65.f);
        builder.setEnvironment({}, 0.45f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        play(filmTime, pose, red.keys);
        play(filmTime, pose, workstation.keys);
        play(filmTime, pose, station.synth.keys);
    }

private:
    static void play(double filmTime,
                     StagePose& pose,
                     const Props::Vector<Props::KeyboardKey>& keys)
    {
        auto beat = std::fmod(filmTime * 2.0, static_cast<double>(keys.size() - 7));
        auto first = static_cast<int>(beat);
        auto amount = static_cast<float>(std::sin((beat - first) * 3.14159265));

        for (auto step: {0, 4, 7})
            Props::pressKey(pose, keys[first + step], amount);
    }

    Props::RedKeyboardParts red;
    Props::WorkstationParts workstation;
    Props::SynthStationParts station;
};

CameraPose wide(double)
{
    return {.eye = {0.f, 2.7f, -3.5f}, .target = {0.f, 0.72f, 0.05f}, .fieldOfView = 42.f};
}

// The film's hands close-ups: over the panel, facing the player.
CameraPose redHandsView(double)
{
    return {.eye = {-0.16f, 1.44f, 0.27f},
            .target = {-0.16f, 0.9f, -0.03f},
            .roll = 11.f,
            .fieldOfView = 42.f};
}

CameraPose redEnd(double)
{
    return {.eye = {-0.84f, 1.27f, 0.02f},
            .target = {0.f, 0.86f, 0.02f},
            .roll = 0.f,
            .fieldOfView = 38.f};
}

// From his left, past the bass end.
CameraPose workstationProfile(double)
{
    return {.eye = {workstationX + 1.75f, 1.42f, 0.42f},
            .target = {workstationX + 0.1f, 0.95f, -0.1f},
            .fieldOfView = 34.f};
}

// Over his right shoulder.
CameraPose synthOverShoulder(double)
{
    return {.eye = {stationX - 0.62f, 1.55f, -1.0f},
            .target = {stationX - 0.05f, 0.94f, -0.05f},
            .fieldOfView = 36.f};
}
} // namespace

AVENGER_STAGE("props/keyboards", KeyboardsGallery)
AVENGER_TAKE("props/keyboards-wide", "props/keyboards", wide, Look {})
AVENGER_TAKE("props/keyboards-red-hands-view", "props/keyboards", redHandsView, Look {})
AVENGER_TAKE("props/keyboards-red-end", "props/keyboards", redEnd, Look {})
AVENGER_TAKE("props/keyboards-workstation-profile",
             "props/keyboards",
             workstationProfile,
             Look {})
AVENGER_TAKE("props/keyboards-synth", "props/keyboards", synthOverShoulder, Look {})
} // namespace Avenger
