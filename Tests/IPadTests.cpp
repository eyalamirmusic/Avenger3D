#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Shapes/MeshOps.h"
#include "Film/Props/IPad.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Props;

namespace
{
struct Built
{
    explicit Built(const IPadOptions& options = {})
        : parts(addIPad(builder, options))
    {
    }

    StageBuilder builder;
    IPadParts parts;
};

int trianglesIn(const EACPModels::Model& model)
{
    auto count = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                count += Shapes::triangleCount(primitive);

    return count;
}

struct Extent
{
    Vec3 low {1.f, 1.f, 1.f};
    Vec3 high {-1.f, -1.f, -1.f};
};

Extent extentOf(const EACPModels::Model& model)
{
    auto pose = StagePose {model};
    auto world = EACPModels::evaluatePose(model, pose.getPose());
    auto extent = Extent {};

    for (int i = 0; i < model.nodes.size(); ++i)
    {
        auto mesh = model.nodes[i].meshIndex;

        if (mesh < 0)
            continue;

        for (const auto& primitive: model.meshes[mesh].primitives)
            for (const auto& vertex: primitive.vertices)
            {
                auto point = transformPoint(world.worldMatrixOf(i), vertex.position);
                extent.low = {std::min(extent.low.x, point.x), std::min(extent.low.y, point.y), std::min(extent.low.z, point.z)};
                extent.high = {std::max(extent.high.x, point.x), std::max(extent.high.y, point.y), std::max(extent.high.z, point.z)};
            }
    }

    return extent;
}

bool isHidden(const StagePose& pose, NodeHandle node)
{
    return pose.getPose().locals[node.index].scale.x == 0.f;
}
} // namespace

auto ipadBuilds = test("IPad/hasItsSizeAndStaysInBudget") = []
{
    auto started = std::chrono::steady_clock::now();
    auto built = Built {};
    auto taken = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started);
    const auto& model = built.builder.getModel();
    auto triangles = trianglesIn(model);
    std::cout << "iPad: " << triangles << " triangles, built in " << taken.count() << " ms\n";
    check(triangles > 1000);
    check(triangles < 150000);

    // The buttons stand out by half a millimetre.
    auto extent = extentOf(model);
    auto size = extent.high - extent.low;
    check(std::abs(size.x - ipadSize.x) < 0.0015f);
    check(std::abs(size.y - ipadSize.y) < 0.0005f);
    check(std::abs(size.z - ipadSize.z) < 0.0015f);
    check(std::abs(extent.low.y) < 1e-4f);
};

auto ipadHandles = test("IPad/givesEveryHandle") = []
{
    auto built = Built {};
    const auto& parts = built.parts;
    check(parts.root.isValid());
    check(parts.leftGrip.isValid() && parts.rightGrip.isValid());
    check(parts.endMarker.isValid() && parts.endLine.isValid());
    check(parts.screens.size() == allIPadScreens().size());

    for (const auto& entry: parts.screens)
        check(entry.node.isValid());

    for (const auto& touch: parts.touches)
        check(touch.key.isValid() && touch.neck.isValid() && touch.light.isValid());

    for (auto node: parts.liveWaveforms)
        check(node.isValid());
};

auto ipadPoses = test("IPad/showsOneScreenAndTheTouchedKeys") = []
{
    auto built = Built {{.screens = {IPadScreen::KeysBlue, IPadScreen::LeadMagenta}}};
    const auto& parts = built.parts;
    check(!parts.endMarker.isValid());

    auto pose = StagePose {built.builder.getModel()};
    check(!isHidden(pose, parts.screens[0].node));
    check(isHidden(pose, parts.screens[1].node));
    check(isHidden(pose, parts.touches[3].light));

    showIPadScreen(pose, parts, IPadScreen::LeadMagenta);
    check(isHidden(pose, parts.screens[0].node));
    check(!isHidden(pose, parts.screens[1].node));

    // One that was not built changes nothing.
    showIPadScreen(pose, parts, IPadScreen::Start);
    check(!isHidden(pose, parts.screens[1].node));

    touchIPadKey(pose, parts, 3, IPadScreen::LeadMagenta, 64);
    check(!isHidden(pose, parts.hotTouches[3].light));
    check(isHidden(pose, parts.hotTouches[4].light));
    check(isHidden(pose, parts.touches[3].light));

    auto light = pose.getPose().locals[parts.hotTouches[3].light.index].translation;
    auto finger = ipadKeyPosition(IPadScreen::LeadMagenta, 64);
    check(std::abs(light.x - finger.x) < 1e-5f);
    check(std::abs(light.z - finger.z) < 1e-5f);
};

auto ipadKeysLieInOrder = test("IPad/keysLieOnTheScreenInOrder") = []
{
    for (auto screen: allIPadScreens())
    {
        auto range = ipadKeys(screen);
        check((range.first <= range.last) == hasKeys(screen));

        auto lastX = -1.f;

        for (int key = range.first; key <= range.last; ++key)
        {
            auto position = ipadKeyPosition(screen, key);
            check(position.x > lastX);
            check(std::abs(position.x) < 0.5f * ipadDisplaySize.x);
            check(std::abs(position.z) < 0.5f * ipadDisplaySize.y);
            check(ipadKeyBox(screen, key).width > 5.f);
            check(isBlackKey(key) || ipadKeyNeck(screen, key).width > 5.f);
            lastX = position.x;
        }
    }

    // The start button is right at the top, a little left of the middle.
    auto start = ipadButtonPosition(IPadButton::Start);
    check(start.x < 0.f && start.x > -0.005f);
    check(start.z < -0.05f);
};

// With AVENGER3D_CANVAS_DUMP set to a folder, writes the screens there.
auto ipadScreensDraw = test("IPad/screensDraw") = []
{
    const auto* folder = std::getenv("AVENGER3D_CANVAS_DUMP");
    auto index = 0;

    for (auto screen: allIPadScreens())
    {
        auto canvas = drawIPadScreen(screen);
        check(canvas.getPixelWidth() == 2048 && canvas.getPixelHeight() == 1536);
        check(canvas.getPixel(1024, 1000).a > 0.99f);

        if (folder != nullptr)
            savePng(canvas, std::string {folder} + "/ipad-" + std::to_string(index) + ".png");

        ++index;
    }
};
