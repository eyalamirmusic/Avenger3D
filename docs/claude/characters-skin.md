# Characters: the sculpted head's skin

`SkinDetail.*`, for heads with `HeadShape::sculpted` (the singer). All other heads keep `paintAt()`
in `Head.cpp` and the kit's tiled pores.

- `skinDetailAt()` is one point: colour, roughness, occlusion, height, wetness, `through`. It works
  in metres of `x` and spot height, with noise over `skinSize`, and holds still when the face moves.
- `addDetailedSkin()` draws it into pictures on uv1: colour and relief 2048, occlusion and roughness
  1024, clearcoat (red) with light from behind (alpha) 512. About 0.1 mm a texel at nose and mouth,
  0.35 mm at the ears: finer grain than that is lost there.
- Tangents run along uv0, which has the same directions as uv1. `normalsOf()` gives each texel its
  real size, so heights are true metres: pores 0.06 mm, lid crease 0.2 mm.
- `regionsAt()` says where nose, cheeks, forehead, chin and eyes are. `oilAt()` is where he shines:
  lower roughness, broken up by the relief, with a thin coat over it. More coat looks like wax.
- `paintBlood`, `paintEyes`, `paintHollows` (under the nose, beside it, under the lip), `paintLips`,
  `creasesAt`, `addGrain`, `addHair`. `moles` are read off the footage at 53.16 s (his right cheek)
  and 105.04 s (his left).
- `beardAt()` reads `beardCover()` all round a point: its own edges are visible lines on a cheek.
  Stubs get rarer, not only paler, where the shade fades. Too many of them look like pepper.
- Ears read the paint at one point beside them, kept plain by `earShare()`.
- `through` stays under 0.1: the light from behind is not shadowed, and a red ear glows at 0.2.
- `Materials::plainSkin()` has little sheen: skin()'s amount made him look like clay.
- `restedLid()` (FacePose.h): on a sculpted head lids at 0 rest at 0.17. Low values are not added to
  it but taken up (0.12 gives 0.21, 0.3 gives 0.34); -0.2 and 1 stay as they are.
