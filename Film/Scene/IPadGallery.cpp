#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/IPad.h"

#include <algorithm>
#include <vector>

namespace Avenger
{
namespace
{
using namespace Props;

// Four tablets a metre apart on a dark table, one for each take.
constexpr auto startX = 0.f;
constexpr auto blueX = 1.f;
constexpr auto magentaX = 2.f;
constexpr auto bodyX = 3.f;
constexpr auto backX = 4.2f;

class IPadGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto wood = Materials::wood(builder, {.tone = Materials::WoodTone::Walnut});
        wood.baseColourFactor = {0.3f, 0.3f, 0.32f, 1.f};
        builder.add("Table", Shapes::roundedBox({9.f, 0.04f, 5.f}, 0.004f, 2), builder.material(wood), at({1.5f, -0.02f, 0.f}));

        start = addIPad(builder, {.screens = {IPadScreen::Start, IPadScreen::Recording}}, at({startX, 0.f, 0.f}));
        blue = addIPad(builder, {.screens = {IPadScreen::KeysBlue}}, at({blueX, 0.f, 0.f}));
        magenta = addIPad(builder, {.screens = {IPadScreen::LeadMagenta}, .spillColour = {1.f, 0.55f, 0.75f}}, at({magentaX, 0.f, 0.f}));
        body = addIPad(builder, {.screens = {IPadScreen::LeadBlue}, .dockCable = true, .audioCable = true}, at({bodyX, 0.f, 0.f}));

        // One more, stood on its long edge to show the back.
        addIPad(builder, {.screens = {}, .spill = 0.f}, at({backX, 0.5f * ipadSize.z, 0.f}, turnX(-90.f)));
        addFingers(builder);

        builder.spot({.name = "BackKey", .colour = {1.f, 0.9f, 0.78f}, .intensity = 4.f, .size = 0.3f},
                     {backX - 0.7f, 0.9f, 1.f},
                     {backX, 0.08f, 0.f},
                     14.f,
                     26.f);
        builder.spot({.name = "Key", .colour = {1.f, 0.9f, 0.78f}, .intensity = 5.f, .size = 0.3f},
                     {bodyX - 0.9f, 1.1f, 0.5f},
                     {bodyX, 0.f, 0.f},
                     18.f,
                     34.f);
        builder.setEnvironment({}, 0.14f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        poseStartScreen(filmTime, pose);

        for (int i = 0; i < 3; ++i)
        {
            touchIPadKey(pose, blue, i, IPadScreen::KeysBlue, blueKeys[i]);
            touchIPadKey(pose, magenta, i, IPadScreen::LeadMagenta, magentaKeys[i]);
        }
    }

private:
    // What the app does in shots 001 and 002.
    void poseStartScreen(double filmTime, StagePose& pose) const
    {
        if (filmTime >= 4.6 && filmTime < 7.9)
        {
            showIPadScreen(pose, start, IPadScreen::Recording);
            showLiveWaveform(pose, start, filmTime);
            return;
        }

        auto drag = std::clamp((filmTime - 8.8) / 2.0, 0.0, 1.0);
        showSampleEnd(pose, start, 1.f - 0.7f * static_cast<float>(drag));
    }

    // Stand-ins for fingers, to see where they land and how the screen lights
    // them.
    void addFingers(StageBuilder& builder) const
    {
        auto skin = builder.material(Materials::skin(builder));
        auto finger = builder.mesh("Finger", Shapes::capsule(0.0068f, 0.09f, 0.0088f), skin);

        auto add = [&](const IPadParts& tablet, IPadScreen screen, int key)
        {
            auto tip = ipadKeyPosition(screen, key) + Vec3 {0.f, 0.0072f, 0.004f};
            builder.add("Finger", finger, at(tip, turnX(62.f)), tablet.root);
        };

        for (auto key: blueKeys)
            add(blue, IPadScreen::KeysBlue, key);

        for (auto key: magentaKeys)
            add(magenta, IPadScreen::LeadMagenta, key);
    }

    static constexpr int blueKeys[] = {61, 64, 66};
    static constexpr int magentaKeys[] = {60, 64, 68};

    IPadParts start;
    IPadParts blue;
    IPadParts magenta;
    IPadParts body;
};

// Fitted to shot 001: its picture leans by 24 degrees off the vertical.
CameraPose startCamera(double)
{
    return {.eye = {startX + 0.0282f, ipadGlassHeight + 0.2487f, -0.0745f},
            .target = {startX + 0.0019f, ipadGlassHeight, -0.0122f},
            .roll = 156.8f,
            .fieldOfView = 29.6f};
}

CameraPose blueCamera(double)
{
    return {.eye = {blueX, 0.34f, -0.075f}, .target = {blueX - 0.004f, 0.f, 0.01f}, .roll = 180.f, .fieldOfView = 30.f};
}

// The end card's view over the player's shoulder.
CameraPose magentaCamera(double)
{
    return {.eye = {magentaX - 0.2f, 0.42f, 0.02f}, .target = {magentaX, 0.f, 0.02f}, .roll = -32.f, .fieldOfView = 36.f};
}

CameraPose bodyCamera(double)
{
    return {.eye = {bodyX - 0.3f, 0.2f, 0.3f}, .target = {bodyX - 0.015f, 0.005f, 0.f}, .fieldOfView = 34.f};
}

CameraPose backCamera(double)
{
    return {.eye = {backX - 0.22f, 0.2f, 0.42f}, .target = {backX, 0.09f, 0.f}, .fieldOfView = 34.f};
}

Look dimLook(float aperture)
{
    auto look = Look {};
    look.focus.aperture = aperture;
    look.bloom = 0.08f;
    return look;
}
} // namespace

AVENGER_STAGE("props/ipad", IPadGallery)
AVENGER_TAKE("props/ipad-start-fullframe", "props/ipad", startCamera, dimLook(0.f))
AVENGER_TAKE("props/ipad-keys-blue", "props/ipad", blueCamera, dimLook(0.f))
AVENGER_TAKE("props/ipad-keys-magenta", "props/ipad", magentaCamera, dimLook(0.f))
AVENGER_TAKE("props/ipad-angle", "props/ipad", bodyCamera, dimLook(8.f))
AVENGER_TAKE("props/ipad-back", "props/ipad", backCamera, dimLook(0.f))
} // namespace Avenger
