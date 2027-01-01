#pragma once

#include "Film/Characters/FacePose.h"

#include <algorithm>
#include <initializer_list>

// Brings what Performance::sing() makes of the score to what one camera saw. His
// sculpted jaw turns by 15 degrees at 1, not 23, and the score follows only one of
// the panels of a shot.
namespace Avenger::MouthFit
{
struct Manner
{
    // How much further than the score the jaw opens, and how far at least.
    float open = 1.5f;
    float least = 0.f;

    // The lips forward at least this much.
    float round = 0.f;

    // Of the score's: the corners apart, and the lips off the teeth.
    float wide = 1.f;
    float lips = 1.f;

    // Added to both.
    float lids = 0.f;
    float brows = 0.f;
};

// The mouth and lids that the picture shows from one film time to another, in the
// place of the score's. `lids` adds to the lids there are.
struct Moment
{
    double from = 0.0;
    double to = 0.0;
    Characters::FacePose mouth;
    float lids = 0.f;
};

// Both rows of teeth, shut or nearly.
inline Characters::FacePose bared(float amount)
{
    return {.jawOpen = 0.07f,
            .mouthRound = 0.15f,
            .lowerLipDrop = 0.45f,
            .teethBared = amount};
}

// An open shout with the upper teeth showing.
inline Characters::FacePose shout(float jaw, float wide = 0.3f)
{
    return {.jawOpen = jaw, .mouthWide = wide, .upperLipRaise = 0.45f};
}

inline void fit(Characters::FacePose& face,
                double filmTime,
                const Manner& manner,
                std::initializer_list<Moment> moments = {})
{
    face.jawOpen = std::clamp(face.jawOpen * manner.open, manner.least, 1.35f);
    face.mouthRound = std::max(face.mouthRound, manner.round);
    face.mouthWide *= manner.wide;
    face.strain *= manner.wide;
    face.upperLipRaise *= manner.lips;
    face.lowerLipDrop *= manner.lips;

    auto lids = manner.lids;

    for (const auto& moment: moments)
    {
        constexpr auto ease = 0.12;
        auto share = static_cast<float>(
            std::clamp(std::min(filmTime - moment.from, moment.to - filmTime) / ease + 1.0,
                       0.0,
                       1.0));
        auto wanted = moment.mouth;
        wanted.gaze = face.gaze;

        for (auto i: {0, 1})
        {
            wanted.brows[i] = face.brows[i];
            wanted.lids[i] = face.lids[i];
        }

        face = Characters::blend(face, wanted, share);
        lids += moment.lids * share;
    }

    // Lips drawn together shut without some jaw, and "oo" has a small hole.
    face.jawOpen = std::max(face.jawOpen, 0.31f * face.mouthRound);

    for (auto i: {0, 1})
    {
        face.lids[i] = std::min(face.lids[i] + lids, 1.f);
        face.brows[i] += manner.brows;
    }
}
} // namespace Avenger::MouthFit
