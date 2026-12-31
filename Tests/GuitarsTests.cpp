#include "Film/Core/Stage.h"
#include "Film/Props/Guitars.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Props;

namespace
{
struct Built
{
    StageBuilder builder;
    GuitarParts parts;
};

using AddGuitar = GuitarParts (*)(StageBuilder&, const GuitarOptions&);

Built build(AddGuitar add)
{
    auto built = Built {};
    built.parts = add(built.builder, {.hasPlug = false});
    return built;
}

int countTriangles(const EACPModels::Model& model)
{
    auto count = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                count += primitive.indices.size() / 3;

    return count;
}

struct Box
{
    Vec3 low {1e9f, 1e9f, 1e9f};
    Vec3 high {-1e9f, -1e9f, -1e9f};
};

Box boundsOfModel(const EACPModels::Model& model)
{
    auto evaluated = EACPModels::evaluatePose(model, EACPModels::restPose(model));
    auto box = Box {};

    for (int i = 0; i < model.nodes.size(); ++i)
        if (model.nodes[i].meshIndex >= 0)
            for (const auto& primitive: model.meshes[model.nodes[i].meshIndex].primitives)
                for (const auto& vertex: primitive.vertices)
                {
                    auto point =
                        transformPoint(evaluated.worldMatrixOf(i), vertex.position);
                    box.low = min(box.low, point);
                    box.high = max(box.high, point);
                }

    return box;
}

bool isBetween(float value, float low, float high)
{
    return value >= low && value <= high;
}

void checkGuitar(AddGuitar add, int knobs, int triangleBudget)
{
    auto built = build(add);
    const auto& parts = built.parts;
    const auto& neck = parts.fretboard;

    check(parts.root.isValid());
    check(parts.selector.isValid());
    check(parts.knobs.size() == knobs);

    for (std::size_t s = 0; s < guitarStringCount; ++s)
    {
        check(parts.strings[s].isValid());
        check(parts.tuners[s].isValid());
        check(std::abs(length(parts.nut[s] - parts.saddle[s]) - 0.648f) < 0.001f);
    }

    auto box = boundsOfModel(built.builder.getModel());
    auto triangles = countTriangles(built.builder.getModel());
    std::cout << "guitar: " << triangles << " triangles, x " << box.low.x << " to "
              << box.high.x << ", y " << box.low.y << " to " << box.high.y << ", z "
              << box.low.z << " to " << box.high.z << "\n";

    check(isBetween(box.low.x, -0.28f, -0.24f));
    check(isBetween(box.high.x, 0.73f, 0.79f));
    check(isBetween(box.low.y, -0.06f, -0.03f));
    check(isBetween(box.high.y, 0.26f, 0.3f));
    check(isBetween(box.high.z - box.low.z, 0.05f, 0.11f));
    check(triangles < triangleBudget);

    // The octave is halfway, and low strings lie above high ones.
    check(std::abs(neck.fretDistance(12.f) - 0.324f) < 1e-5f);
    check(neck.fretPoint(0, 5.f).y > neck.fretPoint(5, 5.f).y);

    for (int s = 0; s < guitarStringCount; ++s)
        for (int fret = 1; fret <= neck.frets; ++fret)
        {
            auto number = static_cast<float>(fret);
            auto pressed = neck.fretPoint(s, number);
            auto fromSaddle = pressed.x - neck.origin.x;

            check(fromSaddle > neck.fretDistance(number));
            check(fromSaddle < neck.fretDistance(number - 1.f));
            check(neck.openPoint(s, number).z > pressed.z);
            check(neck.normalAt(s, number).z > 0.95f);
            check(std::abs(pressed.y - neck.origin.y) < neck.halfWidth(number));
            check(neck.thumbPoint(number).z < pressed.z - 0.015f);
        }
}
} // namespace

auto sunburst = test("Guitars/sunburstHasItsPartsAndSize") = []
{
    checkGuitar(addSunburstGuitar, 2, 150000);
    auto built = build(addSunburstGuitar);
    check(built.parts.vibratoArm.isValid());
    check(built.parts.armTip.has_value());
    check(built.parts.fretboard.frets == 22);
};

auto redBrown = test("Guitars/redBrownHasItsPartsAndSize") = []
{
    checkGuitar(addRedBrownGuitar, 3, 150000);
    auto built = build(addRedBrownGuitar);
    check(!built.parts.vibratoArm.isValid());
    check(built.parts.fretboard.frets == 24);
};

auto strapAndPick = test("Guitars/strapPassesOverTheShoulder") = []
{
    auto built = build(addSunburstGuitar);
    auto shoulder = Vec3 {0.1f, 0.5f, -0.1f};
    check(addGuitarStrap(built.builder, built.parts, shoulder).isValid());
    check(addGuitarPick(built.builder).isValid());

    auto box = boundsOfModel(built.builder.getModel());
    check(box.high.y > shoulder.y - 0.01f);
    check(box.low.z < shoulder.z - 0.1f);
};
