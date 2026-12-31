#pragma once

#include "Film/Audio/SongMap.h"
#include "Film/Characters/Figure.h"

#include <optional>
#include <span>
#include <string_view>

// The singer: when he sings, what his mouth does then, and the rest of him
// around it. See docs/claude/performance.md.
namespace Avenger::Performance
{
using EACPModels::Vector;

// The mouth's keys are this far apart, at whole multiples of it.
inline constexpr auto mouthKeySeconds = 0.12;

struct SungPhrase
{
    double getStart() const { return firstKey * mouthKeySeconds; }
    double getEnd() const;

    int firstKey = 0;

    // One letter per key, read off the original's picture; see Vocals.cpp.
    std::string_view mouth;
};

// In order of time, with a breath or more between them.
std::span<const SungPhrase> sungPhrases();
bool isSinging(double filmTime);

// How loud he sings, 0 to 1: a smooth curve that rises just before a phrase.
float singingPower(double filmTime);

// The lips and jaw alone, closed when he is silent.
Characters::FacePose sungMouth(double filmTime, const SongMap& song);

enum class SingerGesture
{
    // The base pose's arms, and whatever they hold.
    None,

    // Hands open in front of the body, elbows bent.
    OpenHands,

    // Flung out to the sides, palms up.
    ArmsWide,

    // Both up in front of the chest.
    Fists,

    // A still open palm beside the head.
    RaisedPalm
};

// How he carries himself. Zeros are upright and neutral; degrees are added to
// the base pose, the rest runs from 0 to 1.
struct SingerManner
{
    // A point of the stage. None keeps the base pose's head and eyes.
    std::optional<Vec3> look;

    // The head: thrown back, towards his left shoulder, turned to his left. The
    // eyes stay on the point.
    float chinUp = 0.f;
    float tilt = 0.f;
    float turn = 0.f;

    // The back, to the front.
    float lean = 0.f;

    float frown = 0.f;
    float stare = 0.f;
    float smile = 0.f;
    float eyesShut = 0.f;

    // The other arm stays as it is, if a side is given.
    SingerGesture gesture = SingerGesture::None;
    std::optional<Characters::Side> gestureSide;
};

// Something the footage shows at a certain time, added to his usual manner. It
// comes and goes over `ease` seconds inside from and to.
struct SingerMoment
{
    double from = 0.0;
    double to = 0.0;
    double ease = 0.3;
    SingerManner manner;
};

struct Singing
{
    // Where the lips stay, in the stage: what the microphone was put in front
    // of. None is where the base pose has them. The body gives way for it, and
    // lets them wander about as far as mouthFreedom, in metres.
    std::optional<Vec3> mouth;
    float mouthFreedom = 0.015f;

    // How far the mouth opens and the face works; 1 is as in the original.
    float intensity = 1.f;

    // Of the head and body, 0 to about 2.
    float movement = 1.f;

    SingerManner manner;
    Vector<SingerMoment> moments;

    // Seconds between blinks, roughly; 0 is none but those at these film times.
    float blinkEvery = 3.4f;
    Vector<double> blinks;

    // Listening, whatever the song does.
    bool isWaiting = false;

    // None is theSong().
    const SongMap* song = nullptr;
};

// His pose at a film time, from the one the take put him in. Apply it with
// applyFigurePose(). Hands that hold something have to be put there again
// afterwards, for the shoulders move.
Characters::FigurePose sing(const Characters::FigureParts& player,
                            const Characters::FigurePose& base,
                            double filmTime,
                            const Singing& how = {});
} // namespace Avenger::Performance
