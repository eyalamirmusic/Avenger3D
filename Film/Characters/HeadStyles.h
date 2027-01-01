#pragma once

#include "Film/Characters/Head.h"
#include "Film/Kit/Shapes/Shapes.h"

// What people wear on their heads, natural or bought. addHead calls these; the
// styles themselves are listed in Head.h.
namespace Avenger::Characters
{
// 0 to 1: how thickly hair of this style grows out of the skin there. Used to
// darken the skin under it, so no bald patch shows between locks.
float scalpCover(HairStyle style, const SkinSpot& spot);
float browCover(float distanceFromMiddle, float height, float weight, float low = 0.f);
float beardCover(FacialHair style, const HeadSurface& surface, float x, float height);

// One flat, tapering lock through the points, wide across `out`.
Primitive makeLock(const Vector<Vec3>& path,
                   float width,
                   float thickness,
                   const Vec3& out,
                   float shade = 1.f,
                   float seed = 0.f);

void addHair(StageBuilder& builder,
             const HeadSurface& surface,
             const HeadOptions& options,
             NodeHandle root);

void addFacialHair(StageBuilder& builder,
                   const HeadSurface& surface,
                   const HeadOptions& options,
                   HeadParts& parts);

void addBrowsAndLashes(StageBuilder& builder,
                       const HeadSurface& surface,
                       const HeadOptions& options,
                       HeadParts& parts);

NodeHandle addGlasses(StageBuilder& builder,
                      const HeadSurface& surface,
                      GlassesStyle style,
                      NodeHandle root);

void addHeadphones(StageBuilder& builder,
                   const HeadOptions& options,
                   HeadParts& parts);

NodeHandle addCableRoundHead(StageBuilder& builder,
                             const HeadSurface& surface,
                             NodeHandle root);
} // namespace Avenger::Characters
