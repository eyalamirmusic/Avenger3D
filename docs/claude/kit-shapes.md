# Shape kit

`#include "Film/Kit/Shapes/Shapes.h"`, namespace `Avenger::Shapes`. Each call returns a mesh for
`builder.add` or `builder.mesh`. Metres and degrees. `{}` is a settings struct, all optional: see
the headers. See them all: take `kit/shapes-wide`, numbered in `Film/Scene/KitShapesGallery.cpp`.

## Builders

Centred on the origin:
- `roundedBox(size, edge, segments)`: furniture, cases. `chamferedBox(size, edge)`: 44 triangles
- `wedge(size, edge)`: high at the back (-Z)
- `frame({w, h}, border, depth, edge)`: window, picture, bezel; faces +Z
- `cushion(size, {edge, puff})`: seats, pillows; swells along Y
- `extrude(outline, thickness, {edge, edgeSegments, backEdge})`: guitar bodies, cheeks; XY, front +Z,
  concave is fine, no holes. `flatShape(outline)`: its front only
- `blob(size, {boxiness, boxinessAbove, top, bottom, lean, deform})`: one organic solid
- `sheet(w, d, height(x, z), {columns, rows, thickness, flatBack})`: cloth, dishes; faces +Y
- `torus(radius, tubeRadius, {sweepDegrees, startDegrees})`: lies flat; under 360 is a bend
- `disc(radius)`, `ring(radius, innerRadius)`: flat, one-sided, face +Y

Standing on the origin, about +Y:
- `frustum(radius, topRadius, height, {edge, open, segments})`, `cone(radius, height, {})`
- `tube(radius, wall, height, {edge})`: pipes, shells
- `capsule(radius, length, topRadius)`: limb; ends' centres at y = 0 and `length`, its joints
- `lathe({{radius, height, corner, round}, ...}, {segments, sweepDegrees, closed, edge})`: drums,
  cymbals, knobs, mics. List points up the outside, axis to axis. `smoothProfile(points)` curves it

Back at z = 0 (`tuftedPanel`: y = 0, facing +Y; `turnX(90)` stands it up):
- `pyramidFoam({w, h}, {cell, depth, base, tip, closed})`, `wedgeFoam(...)`: face +Z
- `tuftedPanel(w, d, {spacing, depth, diamonds})`: sofa back with buttons

Where their points are:
- `sweep(path, radius, {scales, smooth, closed, startCap, endCap, capEdge, around, up})`: cables,
  stands, fingers. `sweepSection(path, outline, {})`: any section. `strap(path, w, thickness, {})`
- `blend({ball(centre, radii), limb(a, b, ra, rb), block(centre, size, edge)}, {softness, cell})`:
  parts melted into one skin: heads, hands. `.soft(m)` sets a part's melting, `.carved()` cuts it out

Points: `smoothCurve`, `smoothOutline`, `bezier`, `roundedPath`, `hangingCable`, `circleOutline`,
`rectangleOutline`, `roundedOutline`.

## Operations (return a new mesh)

`transformed(mesh, at(...))`, `mirrored(mesh, Axis::X)`, `merged({a, b})`, `append(a, b)`, `flipped`,
`twoSided`, `deformed(mesh, move)`, `coloured(mesh, colour)`, `withSmoothNormals(mesh, crease)`,
`withFlatNormals`, `withTangents`, `mapPlanar(mesh, normal, metres)`, `mapBox`, `mapCylinder`,
`fitUvs` (0..1, for one picture), `scaledUvs`, `boundsOf`, `triangleCount`, `volumeOf`, `areaOf`.

## Texture coordinates

One unit is a metre; u runs right and v **up**, seen from outside, and the bitangent follows +v, as
on `makeBox`. Lathe: u around at the widest radius (so stretched near the axis; `mapPlanar` fixes a
flat face), seam at the back. Sweep: u around, v along. Flat faces, blobs: planar.

## Segments

- Round, by on-screen size: 16 small, 32 to 48 furniture, 96 to 128 a drum or cymbal close up.
- Always give edges a radius: 2 to 5 mm on furniture, 1 on small parts; 2 or 3 segments do.
- Lathe: 2 x segments triangles per profile step. Cable: `around = 8`.
- A 3 x 2.5 m wall at 5 cm: pyramids 12,000 triangles, 30,000 with `tip`, wedges 240.
- `blend`: `cell` 1/40 to 1/80 of the size; halving it is 4 x the triangles, 8 x the time.
  A head at 4 mm is 34,000 triangles.
- A 1.8 x 0.6 m `tuftedPanel` is 64,000: `cellsPerTuft = 8` for a third of it.
