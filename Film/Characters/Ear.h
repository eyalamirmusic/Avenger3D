#pragma once

#include <EACPModels/Model/Mesh.h>

namespace Avenger::Characters
{
// A left ear, 66 mm high: it stands in the YZ plane with its front towards +X,
// and is open behind, where it goes into the head. Its vertex colours are the
// shade in its hollows, 1 being none.
EACPModels::Primitive makeEar();
} // namespace Avenger::Characters
