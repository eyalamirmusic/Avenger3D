#include "Film/Props/KeyboardWorkshop.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <map>
#include <tuple>

namespace Avenger::Props
{
using namespace Shapes;

namespace
{
constexpr auto pitch = 0.0235f;
constexpr auto gap = 0.0010f;
constexpr auto whiteLength = 0.148f;
constexpr auto whiteHeight = 0.0185f;
constexpr auto blackLength = 0.096f;
constexpr auto blackWidth = 0.0112f;
constexpr auto blackRise = 0.0120f;
constexpr auto blackDepth = 0.007f;

// Half of what the white keys leave free for a black one.
constexpr auto halfSlot = 0.0068f;

// The keys end this far in front of the origin, so nothing touches the felt.
constexpr auto backClearance = 0.002f;

// The black key above each white one, C to B: how far its middle is from the
// line between the two white keys. None after E and B.
struct BlackAbove
{
    bool exists = false;
    float offset = 0.f;
};

BlackAbove blackAbove(int whiteStep)
{
    switch (whiteStep)
    {
        case 0:
            return {true, -0.0022f};
        case 1:
            return {true, 0.0022f};
        case 3:
            return {true, -0.0033f};
        case 4:
            return {true, 0.f};
        case 5:
            return {true, 0.0033f};
        default:
            return {};
    }
}

bool isBlackNote(int note)
{
    auto step = note % 12;
    return step == 1 || step == 3 || step == 6 || step == 8 || step == 10;
}

int whiteStepOf(int note)
{
    constexpr int steps[] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
    return steps[note % 12];
}

// How much of each side of a white key's back is cut away.
struct Notches
{
    float left = 0.f;
    float right = 0.f;
};

Notches notchesOf(int note, const KeyBedOptions& options)
{
    auto step = whiteStepOf(note);
    auto notches = Notches {};
    auto after = blackAbove(step);
    auto before = blackAbove((step + 6) % 7);

    if (after.exists && note < options.highestNote)
        notches.right = halfSlot - after.offset - gap * 0.5f;

    if (before.exists && note > options.lowestNote)
        notches.left = halfSlot + before.offset - gap * 0.5f;

    return notches;
}

// A slab of a white key's shape seen from above, its back at z = 0 and its top
// at y = 0.
Primitive whiteSlab(const Notches& notches,
                    float inset,
                    float frontInset,
                    float thickness,
                    const ExtrudeSettings& settings)
{
    auto half = (pitch - gap) * 0.5f - inset;
    auto front = -(whiteLength - frontInset);
    auto shoulder = -(blackLength + 0.0015f + inset);
    auto outline = Vector<Vec2> {{-half, front}, {half, front}};

    if (notches.right > 0.f)
    {
        outline.add({half, shoulder});
        outline.add({half - notches.right, shoulder});
        outline.add({half - notches.right, 0.f});
    }
    else
        outline.add({half, 0.f});

    if (notches.left > 0.f)
    {
        outline.add({-half + notches.left, 0.f});
        outline.add({-half + notches.left, shoulder});
        outline.add({-half, shoulder});
    }
    else
        outline.add({-half, 0.f});

    return transformed(extrude(outline, thickness, settings),
                       at({0.f, -0.5f * thickness, 0.f}, turnX(-90.f)));
}

// A cap that hangs a little over the body below it.
Primitive whiteKey(const Notches& notches)
{
    constexpr auto capHeight = 0.0042f;
    auto cap =
        whiteSlab(notches, 0.f, 0.f, capHeight, {.edge = 0.0009f, .edgeSegments = 3});
    auto body = whiteSlab(notches,
                          0.0005f,
                          0.0014f,
                          whiteHeight - capHeight + 0.001f,
                          {.edge = 0.0004f, .edgeSegments = 1});
    append(cap, transformed(std::move(body), at({0.f, -capHeight + 0.001f, 0.f})));
    return cap;
}

// Narrower at the top, with a sloping front and a slightly hollow back for the
// finger. Its back at z = 0, the white keys' tops at y = 0.
Primitive blackKey()
{
    constexpr auto height = blackRise + blackDepth;
    auto box = roundedBox({blackWidth, height, blackLength}, 0.0023f, 3);
    return deformed(std::move(box),
                    [](const Vec3& point)
                    {
                        auto y = point.y + height * 0.5f - blackDepth;
                        auto z = point.z + blackLength * 0.5f;
                        auto rise = std::clamp(y / blackRise, 0.f, 1.f);
                        auto along = z / blackLength;
                        return Vec3 {point.x * (1.f - 0.15f * rise),
                                     y - 0.0011f * rise * along,
                                     z - 0.0085f * rise * along};
                    });
}

using KeyShape = std::tuple<bool, float, float>;
} // namespace

KeyBedParts addKeyBed(StageBuilder& builder,
                      const KeyBedOptions& options,
                      const TRS& placement,
                      NodeHandle parent)
{
    auto parts = KeyBedParts {};
    parts.root = builder.group("KeyBed", placement, parent);
    parts.depth = whiteLength + backClearance;

    auto whites = 0;

    for (int note = options.lowestNote; note <= options.highestNote; ++note)
        whites += isBlackNote(note) ? 0 : 1;

    parts.width = pitch * static_cast<float>(whites);

    auto white = builder.material(Materials::pianoKeyWhite(builder));
    auto black = Materials::pianoKeyBlack(builder);
    black.clearcoat =
        EACPModels::ClearcoatLayer {.factor = 1.f, .roughnessFactor = 0.07f};
    auto blackHandle = builder.material(std::move(black));

    auto shapes = std::map<KeyShape, MeshHandle> {};
    auto meshOf = [&](bool isBlack, const Notches& notches)
    {
        auto shape = KeyShape {isBlack, notches.left, notches.right};
        auto found = shapes.find(shape);

        if (found == shapes.end())
        {
            auto mesh = isBlack
                            ? builder.mesh("BlackKey", blackKey(), blackHandle)
                            : builder.mesh("WhiteKey", whiteKey(notches), white);
            found = shapes.emplace(shape, mesh).first;
        }

        return found->second;
    };

    auto whiteIndex = 0;

    for (int note = options.lowestNote; note <= options.highestNote; ++note)
    {
        auto key = KeyboardKey {};
        key.note = note;
        key.isBlack = isBlackNote(note);

        auto line = -0.5f * parts.width + pitch * static_cast<float>(whiteIndex);
        auto x = line + 0.5f * pitch;
        auto notches = Notches {};

        if (key.isBlack)
            x = line + blackAbove(whiteStepOf(note)).offset;
        else
        {
            notches = notchesOf(note, options);
            ++whiteIndex;
        }

        auto pivot = Vec3 {x, 0.f, backClearance};
        key.node = builder.add("Key " + std::to_string(note),
                               meshOf(key.isBlack, notches),
                               at(pivot),
                               parts.root);
        key.fingertipOnKey = key.isBlack ? Vec3 {0.f, blackRise - 0.0007f, 0.064f}
                                         : Vec3 {0.f, 0.f, 0.118f};
        key.fingertip = pivot + key.fingertipOnKey;
        key.pressedDegrees = key.isBlack ? 4.9f : 3.8f;
        auto pressed = Mat4::fromTRS({}, turnX(key.pressedDegrees), {1.f, 1.f, 1.f});
        key.travel =
            key.fingertipOnKey.y - transformPoint(pressed, key.fingertipOnKey).y;
        parts.keys.add(key);
    }

    auto felt = builder.material(Materials::felt(builder, options.feltColour));
    builder.add("Felt",
                roundedBox({parts.width, 0.014f, 0.003f}, 0.0012f, 2),
                felt,
                at({0.f, 0.001f, -0.0018f}),
                parts.root);

    auto tray = builder.material(Materials::mattePlastic(builder));
    builder.add("KeyTray",
                chamferedBox({parts.width, 0.003f, parts.depth + 0.001f}, 0.0005f),
                tray,
                at({0.f, -0.0315f, 0.5f * parts.depth}),
                parts.root);
    return parts;
}
} // namespace Avenger::Props
