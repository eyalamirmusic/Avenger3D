#pragma once

#include "Film/Characters/Head.h"

namespace Avenger::Characters
{
// Both eyes, into parts.eyes, and what lies round them on the face.
//
// An eye is three meshes that turn together: the white, which ends at the
// cornea's edge; the iris, a shallow dish behind it; and the clear cornea over
// it, whose highlight is the eye's glint. It sits outside the white by up to
// `corneaBulge`, and stays under the lids whichever way the eye looks.
//
// The rest follows the lids: a shade over the eye, for light that the lids and
// lashes keep out; a wet line along the lower lid; and the pink flesh in the
// inner corner.
void addEyes(StageBuilder& builder,
             const HeadSurface& surface,
             const HeadOptions& options,
             HeadParts& parts);

inline constexpr auto corneaBulge = 0.0007f;
} // namespace Avenger::Characters
