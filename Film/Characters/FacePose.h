#pragma once

#include "Film/Characters/Head.h"
#include "Film/Core/Stage.h"

// What a face does, apart from how the head is held (turn HeadParts::root for
// that). Everything is 0 at rest and 1 at full strength. Side 0 is the head's
// left (+X), 1 its right.
namespace Avenger::Characters
{
struct FacePose
{
    // 1 is a scream, and 1.35 as far as it goes; speech stays under 0.35.
    float jawOpen = 0.f;

    // The corners apart, or pursed forward for "oo". Not both at once.
    float mouthWide = 0.f;
    float mouthRound = 0.f;
    float smile = 0.f;

    // A snarl: the upper teeth show.
    float upperLipRaise = 0.f;

    // Parts the lips and shows the lower teeth, the jaw still.
    float lowerLipDrop = 0.f;

    // Both rows of teeth shown, with the jaw at most a little open. Only a
    // sculpted face can.
    float teethBared = 0.f;

    // The effort of a shout, whatever the mouth does: furrows between the brows,
    // cheeks up under the eyes, corners back.
    float strain = 0.f;

    // Up to 1, or down to -1 for a frown.
    float brows[2] = {0.f, 0.f};

    // 0 is open, 1 shut; -0.3 is a wide stare.
    float lids[2] = {0.f, 0.f};

    // Degrees, to the head's left and up. Up to 30 and 20.
    Vec2 gaze;
};

FacePose blend(const FacePose& from, const FacePose& to, float amount);

// `extra` on top of `base`: a blink or raised brows while singing.
FacePose added(const FacePose& base, const FacePose& extra, float amount = 1.f);

void applyFacePose(StagePose& pose, const HeadParts& head, const FacePose& face);

// What applyFacePose makes of FacePose::lids on a sculpted head: 0 is a lid at
// rest, a little lower than it was modelled; -0.2 and 1 are what they say.
float restedLid(float asked);

enum class Expression
{
    Neutral,

    // Sung sounds, at full voice.
    OpenVowel, // "ah"
    MidVowel, // "eh"
    ClosedVowel, // "ee"
    RoundVowel, // "oh"
    PursedVowel, // "oo"
    LipConsonant, // "m", "b", "p"
    TeethConsonant, // "s", "t", "f"

    Scream,
    Snarl,
    Smile,
    Laugh,
    Concentration,
    EyesClosed,
    Stare,

    // Without a mouth of its own: put it on a sung one with added().
    Strain
};

FacePose expression(Expression name);

// A sung sound at a loudness from 0 (lips just apart) to 1. Drive it with the
// voice's level, blending from one sound to the next over 0.05 to 0.1 s.
FacePose singing(Expression sound, float loudness);

// Lids for blend or added: how shut a blink that starts at 0 s is.
float blinkAt(double secondsSinceStart);
} // namespace Avenger::Characters
