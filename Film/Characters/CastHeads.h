#pragma once

#include "Film/Characters/Head.h"

// The heads of the people in the film, stylised from the storyboard's bible.
namespace Avenger::Characters
{
enum class CastMember
{
    Jordan,
    Vocalist,
    Keys,
    Drummer,
    Guitarist,
    Bassist,
    SecondMan
};

inline constexpr CastMember castMembers[] = {CastMember::Jordan,
                                             CastMember::Vocalist,
                                             CastMember::Keys,
                                             CastMember::Drummer,
                                             CastMember::Guitarist,
                                             CastMember::Bassist,
                                             CastMember::SecondMan};

enum class HeadVariant
{
    // As in most of the person's takes: headphones on for Jordan (workstation),
    // the vocalist and the drummer; none for the others.
    Usual,

    // Jordan with the tablet, the guitarist outside the live room.
    NoHeadphones,

    // The guitarist in the live room.
    Headphones,

    // Jordan in 120.1, in black frames.
    Glasses,

    // The bassist in 068, and with the cable round his head in 053.3.
    Sunglasses,
    SunglassesAndCable
};

HeadOptions castHead(CastMember member, HeadVariant variant = HeadVariant::Usual);
const char* castName(CastMember member);
} // namespace Avenger::Characters
