#pragma once

// Every material of the kit. Each function returns a Material for
// StageBuilder::material, its textures already in the stage; asking again with
// the same settings reuses them. See docs/claude/kit-materials.md.
#include "Film/Kit/Materials/Body.h"
#include "Film/Kit/Materials/Fabric.h"
#include "Film/Kit/Materials/Hard.h"
#include "Film/Kit/Materials/Room.h"
#include "Film/Kit/Materials/Wood.h"

namespace Avenger::Materials
{
// The same material with its patterns `times` larger; for UVs that are not in
// metres, or to break up a repeat.
Material scaled(Material material, float times);
} // namespace Avenger::Materials
