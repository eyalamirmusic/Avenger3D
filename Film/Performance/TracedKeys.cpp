#include "Film/Performance/TracedKeys.h"

#include "Film/Performance/Keyframes.h"

#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

namespace Avenger::Performance
{
namespace
{
using namespace Characters;
using Props::KeyboardKey;
using Props::KeyboardParts;

constexpr auto digits = std::array {
    Finger::Thumb, Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

// How the hand's place follows from its fingers'. The thumb and the little finger
// stay on their keys while the others move the hand.
constexpr auto weights = PerFinger<float> {0.2f, 1.f, 1.f, 1.f, 0.5f};

constexpr auto blackLength = 0.096f;
constexpr auto halfBlackWidth = 0.0056f;
constexpr auto tipRadius = 0.007f;
constexpr auto millimetre = 0.001f;

float smooth(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

const KeyboardKey& keyOf(const KeyboardParts& keyboard, int note)
{
    const auto* key = keyboard.findKey(note);

    if (key == nullptr)
        throw std::invalid_argument("A trace has note " + std::to_string(note)
                                    + ", which this keyboard has not");

    return *key;
}

const KeyboardKey& firstOf(const KeyboardParts& keyboard, bool isBlack)
{
    for (const auto& key: keyboard.keys)
        if (key.isBlack == isBlack)
            return key;

    throw std::invalid_argument("A trace needs white and black keys");
}

float backOf(const KeyboardKey& key)
{
    return key.fingertip.z + key.fingertipOnKey.z;
}

// Over the white keys, of what a fingertip rests on: a finger that is only partly
// over a black key is held up by it.
float surfaceUnder(const KeyboardParts& keyboard, float x, float fromBack)
{
    // From the black key's side to where the finger fits beside it.
    constexpr auto clear = 0.01f;

    auto rise = 0.f;
    auto white =firstOf(keyboard, false).fingertip.y;

    for (const auto& key: keyboard.keys)
    {
        auto beside = std::abs(key.fingertip.x - x) - halfBlackWidth;

        if (key.isBlack && beside < clear)
            rise = std::max(
                rise, (key.fingertip.y - white) * (1.f - smooth(0.f, clear, beside)));
    }

    return rise * (1.f - smooth(blackLength, blackLength + tipRadius, fromBack));
}

float heightOf(KeyTouch touch)
{
    switch (touch)
    {
        case KeyTouch::Hovering:
            return 0.003f;
        case KeyTouch::Lifted:
            return 0.015f;
        case KeyTouch::Carried:
            return 0.005f;
        case KeyTouch::Pressed:
        case KeyTouch::Resting:
            break;
    }

    return 0.f;
}

struct Press
{
    int note = 0;
    float down = 0.f;
};

Press pressBetween(const TracedKeyFinger& from, const TracedKeyFinger& to, float share)
{
    auto leaves = from.touch == KeyTouch::Pressed;
    auto arrives = to.touch == KeyTouch::Pressed;
    auto isSame = from.note == to.note;

    if (leaves && arrives && isSame)
        return {from.note, 1.f};

    // To or from another key only while the finger is still beside this one.
    auto part = isSame ? 1.f : 0.25f;
    auto old = leaves ? 1.f - smooth(0.f, part, share) : 0.f;
    auto next = arrives ? smooth(1.f - part, 1.f, share) : 0.f;
    return old > next ? Press {from.note, old} : Press {to.note, next};
}
} // namespace

TracedKeysPose tracedAt(const KeysTrace& trace, const KeyboardParts& keyboard, double time)
{
    if (trace.empty())
        throw std::invalid_argument("A trace without frames");

    auto result = TracedKeysPose {};
    auto [from, to, share] = framesAround(trace, time);
    const auto& white = firstOf(keyboard, false);
    auto blackTop = firstOf(keyboard, true).fingertip.y;

    for (std::size_t i = 0; i < digits.size(); ++i)
    {
        auto x = valueBetween(trace,
                              time,
                              [&](const TracedHand& hand)
                              {
                                  const auto& finger = hand.fingers[i];
                                  return keyOf(keyboard, finger.note).fingertip.x
                                         - millimetre * finger.aside;
                              });
        auto fromBack = valueBetween(trace,
                                     time,
                                     [i](const TracedHand& hand)
                                     { return millimetre * hand.fingers[i].fromPanel; });
        auto above = valueBetween(
            trace, time, [i](const TracedHand& hand) { return heightOf(hand.fingers[i].touch); });

        auto press = pressBetween(trace[from].fingers[i], trace[to].fingers[i], share);
        auto carried =
            valueBetween(trace,
                         time,
                         [i](const TracedHand& hand)
                         { return hand.fingers[i].touch == KeyTouch::Carried ? 1.f : 0.f; });
        auto surface =
            std::lerp(surfaceUnder(keyboard, x, fromBack), blackTop - white.fingertip.y, carried);
        auto height = surface + above;

        if (press.down > 0.f)
        {
            const auto& key = keyOf(keyboard, press.note);
            auto travel = key.travel * fromBack / key.fingertipOnKey.z;
            auto bottom = key.fingertip.y - white.fingertip.y - travel;
            height = std::lerp(height, bottom, press.down);
        }

        result.tips[i] = {.contact = {x, white.fingertip.y + height, backOf(white) - fromBack},
                          .down = press.down,
                          .note = press.note};
    }

    result.wristHeight = valueBetween(
        trace, time, [](const TracedHand& hand) { return millimetre * hand.wristHeight; });
    result.turn = valueBetween(trace, time, [](const TracedHand& hand) { return hand.turn; });
    result.curl = valueBetween(trace, time, [](const TracedHand& hand) { return hand.curl; });
    result.drawnBack = valueBetween(
        trace, time, [](const TracedHand& hand) { return millimetre * hand.drawnBack; });
    return result;
}

void placeTracedHand(const FigureParts& figure,
                     const KeyboardParts& keyboard,
                     const TRS& keyboardPlace,
                     Side side,
                     const TracedKeysPose& traced,
                     const ArmOptions& arm,
                     FigurePose& pose)
{
    // Where the knuckles stay when the wrist goes up or down, and how far they
    // are from it.
    constexpr auto knuckleHeight = 0.04f;
    constexpr auto palmLength = 0.088f;

    const auto& skeleton = figure.hand(side).skeleton;
    auto open = blended(flatHand(), keyboardHand(skeleton), traced.curl);

    // The last joints of long fingers stay straight, however much the others bend.
    for (auto& finger: open.fingers)
        finger.curl[2] -= 14.f * (1.f - traced.curl);

    // Treble is at -X.
    auto yaw = -traced.turn * std::numbers::pi_v<float> / 180.f;
    auto slope = std::clamp((traced.wristHeight - knuckleHeight) / palmLength, -0.4f, 0.4f);
    auto forwards = Vec3 {std::sin(yaw), 0.f, std::cos(yaw)};
    auto up = Vec3 {0.f, 1.f, 0.f};
    auto turn = handTurn(forwards - up * slope, up * -1.f - forwards * slope);

    auto wrist = Vec3 {};
    auto sum = 0.f;

    for (auto finger: digits)
    {
        auto i = static_cast<std::size_t>(finger);
        auto tip = fingertip(skeleton, open, finger);
        wrist = wrist + (traced.tips[i].contact - turn * tip.centre) * weights[i];
        sum += weights[i];
    }

    wrist = wrist * (1.f / sum) - forwards * traced.drawnBack;
    wrist.y = firstOf(keyboard, false).fingertip.y + traced.wristHeight;

    // A finger that is too short for its place pulls the hand along; the others
    // bend for it.
    for (auto round = 0; round < 8; ++round)
    {
        auto pull = Vec3 {};
        auto missing = 0.f;

        for (auto finger: digits)
        {
            const auto& contact = traced.tips[static_cast<std::size_t>(finger)].contact;
            auto target = turn.conjugate() * (contact - wrist);
            auto normal = turn.conjugate() * up;
            auto reached = reachWith(skeleton, open, finger, target, normal);
            auto tip = fingertip(skeleton, reached.pose, finger);
            auto off = contact - wrist - turn * (tip.centre - normal * tip.radius);
            off.y = 0.f;

            // About as far as the one that needs it most: with their sum the others
            // would bend more than they have to.
            pull = pull + off * length(off);
            missing += length(off);
        }

        if (missing > 0.f)
            wrist = wrist + pull * (1.f / missing);
    }

    auto place = keyboardPlace;
    place.translation = keyboardPlace.translation + keyboardPlace.rotation * wrist;
    place.rotation = keyboardPlace.rotation * turn;

    pose.hand(side) = open;
    holdAt(figure, pose, side, place, {}, arm);

    for (auto finger: digits)
    {
        const auto& contact = traced.tips[static_cast<std::size_t>(finger)].contact;
        bendFingerTo(figure,
                     pose,
                     side,
                     finger,
                     keyboardPlace.translation + keyboardPlace.rotation * contact,
                     keyboardPlace.rotation * up);
    }
}
} // namespace Avenger::Performance
