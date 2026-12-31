#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

namespace Avenger::Characters
{
// The mesh with no more triangles than its form needs: towards `share` (0 to 1)
// of them, but never further than `farthest` metres from where it was. Flat parts
// lose most, folds and small details little. The points that stay keep their
// normals and colours, so it is shaded as before, and open edges stay as they are.
EACPModels::Primitive lightened(EACPModels::Primitive mesh,
                                float share,
                                float farthest = 0.0003f);
} // namespace Avenger::Characters
