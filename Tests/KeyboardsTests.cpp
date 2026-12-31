#include "Film/Props/Keyboards.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <iostream>
#include <set>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Props;

namespace
{
Mat4 matrixOf(const TRS& placement)
{
    return Mat4::fromTRS(placement.translation, placement.rotation, placement.scale);
}

struct Extent
{
    void include(const Vec3& point)
    {
        low = {std::min(low.x, point.x), std::min(low.y, point.y), std::min(low.z, point.z)};
        high = {std::max(high.x, point.x),
                std::max(high.y, point.y),
                std::max(high.z, point.z)};
    }

    Vec3 size() const { return high - low; }

    Vec3 low {1e6f, 1e6f, 1e6f};
    Vec3 high {-1e6f, -1e6f, -1e6f};
    int triangles = 0;
};

// Of everything below a node, in the stage's space.
Extent extentOf(const EACPModels::Model& model, int top)
{
    auto extent = Extent {};

    for (int i = 0; i < model.nodes.size(); ++i)
    {
        auto matrix = Mat4 {};
        auto isBelow = false;

        for (int up = i; up >= 0; up = model.nodes[up].parent)
        {
            matrix = matrixOf(model.nodes[up].local) * matrix;
            isBelow = isBelow || up == top;
        }

        if (!isBelow || model.nodes[i].meshIndex < 0)
            continue;

        for (const auto& primitive: model.meshes[model.nodes[i].meshIndex].primitives)
        {
            extent.triangles += primitive.indices.size() / 3;

            for (const auto& vertex: primitive.vertices)
                extent.include(transformPoint(matrix, vertex.position));
        }
    }

    return extent;
}

bool isNear(float value, float expected, float tolerance)
{
    return std::abs(value - expected) <= tolerance;
}

bool isNear(const Vec3& value, const Vec3& expected, float tolerance)
{
    return length(value - expected) <= tolerance;
}

void checkKeyboard(const KeyboardParts& keyboard, int lowest, int highest, float height)
{
    check(keyboard.root.isValid());
    check(keyboard.instrument.isValid());
    check(keyboard.keys.size() == highest - lowest + 1);
    check(isNear(keyboard.keyTopHeight, height, 1e-4f));
    check(isNear(keyboard.keyboardCentre.y, height, 1e-4f));
    check(keyboard.playerPosition.z < keyboard.keyboardCentre.z);

    for (int i = 0; i < keyboard.keys.size(); ++i)
    {
        const auto& key = keyboard.keys[i];
        check(key.node.isValid());
        check(key.note == lowest + i);
        check(key.travel > 0.004f && key.travel < 0.012f);
        check(isNear(key.fingertip.y, height + (key.isBlack ? 0.0113f : 0.f), 1e-3f));

        // The player's left hand, and so the bass, is at +X.
        if (i > 0)
            check(key.fingertip.x < keyboard.keys[i - 1].fingertip.x);
    }

    auto names = std::set<std::string> {};

    for (const auto& control: keyboard.controls)
    {
        check(control.node.isValid());
        check(names.insert(control.name).second);
        check(std::abs(control.touch.x) < 0.5f * keyboard.size.x);
    }

    check(keyboard.findKey(60) != nullptr && keyboard.findKey(60)->note == 60);
    check(keyboard.findKey(lowest - 1) == nullptr);
    check(keyboard.findControl("no-such-control") == nullptr);
}

void report(const std::string& name, const Extent& extent, double seconds)
{
    std::cout << name << ": " << extent.triangles << " triangles, " << extent.size().x
              << " x " << extent.size().y << " x " << extent.size().z << ", y "
              << extent.low.y << " to " << extent.high.y << ", " << seconds << " s\n";
}

double timed(const std::function<void()>& work)
{
    auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start)
        .count();
}
} // namespace

auto redKeyboard = test("Keyboards/redKeyboard") = []
{
    auto builder = StageBuilder {};
    auto red = RedKeyboardParts {};
    auto seconds =
        timed([&] { red = addRedKeyboard(builder, {.keyTopHeight = 0.85f}); });

    checkKeyboard(red, 28, 100, 0.85f);
    check(red.stand.isValid() && red.display.isValid());
    check(red.findControl("pitch-stick") != nullptr);
    check(red.findControl("filter-dial") != nullptr);

    // From the bass: rotor, organ, piano, programs, synthesiser, effects. The
    // bass is at +X.
    auto edge = 0.5f * red.size.x;

    for (const auto* name: {"rotary-fast",
                            "drawbar-up-1",
                            "drawbar-up-9",
                            "piano-model",
                            "program-1",
                            "shift",
                            "filter-dial",
                            "waveform-dial",
                            "parameter",
                            "part-button-1",
                            "effect-on-3"})
    {
        const auto* control = red.findControl(name);
        check(control != nullptr && control->touch.x < edge);
        edge = control != nullptr ? control->touch.x : edge;
    }

    // The leads hang from the instrument, so its size is checked without them.
    auto whole = extentOf(builder.getModel(), red.root.index);
    report("Red keyboard", whole, seconds);
    check(whole.triangles < 150000);
    check(isNear(whole.low.y, 0.f, 0.004f));

    auto bare = StageBuilder {};
    auto alone = addRedKeyboard(bare, {.stand = false});
    auto size = extentOf(bare.getModel(), alone.root.index).size();
    check(!alone.stand.isValid());
    check(isNear(size, alone.size, 0.02f));
};

auto workstation = test("Keyboards/workstation") = []
{
    auto builder = StageBuilder {};
    auto parts = WorkstationParts {};
    auto seconds = timed([&] { parts = addWorkstation(builder); });

    checkKeyboard(parts, 21, 108, 0.95f);
    check(parts.stand.isValid() && parts.display.isValid() && parts.tablet.isValid());
    check(parts.findControl("joystick") != nullptr);
    check(parts.findControl("data-wheel") != nullptr);

    auto whole = extentOf(builder.getModel(), parts.root.index);
    report("Workstation", whole, seconds);
    check(whole.triangles < 150000);
    check(isNear(whole.low.y, 0.f, 0.004f));

    auto bare = StageBuilder {};
    auto alone = addWorkstation(bare, {.stand = false, .tablet = false});
    auto size = extentOf(bare.getModel(), alone.root.index).size();
    check(!alone.tablet.isValid());
    check(isNear(size, alone.size, 0.02f));
};

auto synthStation = test("Keyboards/synthStation") = []
{
    auto builder = StageBuilder {};
    auto parts = SynthStationParts {};
    auto seconds = timed([&] { parts = addSynthStation(builder); });

    checkKeyboard(parts.synth, 41, 84, 1.05f);
    checkKeyboard(parts.lower, 28, 100, 0.75f);
    check(parts.desk.isValid() && parts.tablet.isValid());
    check(parts.tabletCentre.y > 0.75f && parts.tabletCentre.y < 0.8f);

    const auto& model = builder.getModel();
    auto whole = extentOf(model, parts.root.index);
    report("Synth station", whole, seconds);
    check(whole.triangles < 150000);
    check(isNear(whole.low.y, 0.f, 0.004f));

    auto synth = extentOf(model, parts.synth.instrument.index).size();
    check(isNear(synth, parts.synth.size, 0.02f));
};

auto keysArePressed = test("Keyboards/keysGoDownWithTheFingertip") = []
{
    auto builder = StageBuilder {};
    auto bed = addKeyBed(builder, {.lowestNote = 60, .highestNote = 71});
    auto pose = StagePose {builder.getModel()};
    check(bed.keys.size() == 12);
    check(isNear(bed.width, 7.f * 0.0235f, 1e-4f));

    for (const auto& key: bed.keys)
    {
        // As pressKey() turns it.
        pressKey(pose, key, 1.f);
        auto turned = pose.rest(key.node);
        turned.rotation = turned.rotation * turnX(key.pressedDegrees);
        auto tip = transformPoint(matrixOf(turned), key.fingertipOnKey);
        check(isNear(key.fingertip.y - tip.y, key.travel, 1e-4f));
    }
};
