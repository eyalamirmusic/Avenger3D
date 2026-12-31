# Kit materials

```cpp
#include "Film/Kit/Materials/Materials.h"
auto oak = builder.material(Materials::wood(builder, {.tone = Materials::WoodTone::Oak}));
```

Each takes the `StageBuilder&` (`b`) and returns a `Material`: change it if you like, then pass it
to `builder.material`. Same settings in one stage, same textures: the model is the cache.
Tints share textures; other settings make new ones (5 to 70 MB): keep to a few values.

**UVs are metres** (tile size in brackets, u x v), tangent along u, bitangent along v, as
`makeBox` has; `makeBox`'s own UVs run 0 to 1, so scale them. `scaled(material, times)` enlarges
the patterns. Vertex colours multiply every material. Colours are linear.

## Wood.h
- `floorboards(b, {tone, wear, grain})` [2.4 x 0.96] 12 cm planks
- `wood(b, {tone, grain, roughness, stain})` [1 x 0.5] tones `Maple Birch Oak Walnut RedBrown`;
  `Grain::AlongU` or `AlongV`. Maple: neck; birch: cupboards
- `lacqueredWood(b, {...})` same, under gloss: guitars, bass
- `amberLacquer(b, grain)` drum shells; `pianoBlack(b)` upright piano
- `sunburstLacquer(b, {outline, size, edgeWidth, centre, middle, edge, grain})` one picture
  centred on UV (0, 0). Project the body's UVs flat, in metres, and pass its outline as points in
  those UVs: the dark edge follows it. Sides may keep the flat UVs and come out dark.

## Room.h
- `acousticFoam(b, colour)` [0.2] `foamCharcoal`, `foamGrey`; model the pyramids
- `carpet(b, colour)` [0.5]
- `paintedWall(b, colour, unevenness, roughness)` [1.5]; doors, cupboards: 0.15, 0.45
- `studioGrey(b)` test stages

## Fabric.h
- `cottonJersey(b, colour)` [knit 0.1, fading 1] T-shirts, any colour
- `clothPrint(b, name, picture)` patch 1 mm above a shirt: picture on UV1 (0 to 1, top at v = 1),
  UV0 in metres; the picture's alpha cuts it out
- `denim(b, wash)` [0.2] 0 dark, 1 pale
- `camouflage(b, {ground, green, brown, dark})` [0.8]
- `wovenFabric(b, {colour, threadPitch, unevenness})` [128 threads] banner 0.0012, strap 0.0005
- `acousticPanel(b, colour)` [0.28]; `felt(b, colour)` [0.15]
- `leather(b, {colour, gloss, wear})` [0.2] sofa

## Body.h
- `skin(b, {tone, variation, shine})` [pores 0.12, patches 0.35] `skinFair skinOlive skinTan`;
  every tone and shine shares its textures, each `variation` makes a new one: people use 0.6;
  bald head: shine 0.7. Redden cheeks and ears with vertex colours
- `lips(b, colour)` [0.03]
- `hair(b, {colour, curl})` [0.12 x 0.24] `hairDark hairBrown hairGrey`; strands along v, root to
  tip. Give hair its shape with many locks: the texture alone does not look curly

## Hard.h
- `mattePlastic(b, colour)`, `rubber(b, colour)`, `powderCoat(b, colour)` [0.1 to 0.2]
- `glossyPlastic(b, colour)` [0.6] `keyboardRed`; pickguard: white
- `pianoKeyWhite(b)`, `pianoKeyBlack(b)` [0.6]; `softTouch(b, colour)` [0.08] headphone pads
- `drumHead(b, wear)` [0.4]
- `chrome(b)`, `nickel(b, roughness)` [0.6] stands; frets, microphone bodies
- `brushedAluminium(b, grain)` [0.2]
- `cymbalBronze(b, {uvs, diameter})` `CymbalUvs::Lathe` [0.3 x 0.1], u around, v outwards:
  prefer it. `Planar`: metres from the centre, 67 MB
- `woundString(b)` [0.0032] v along the string
- `microphoneGrille(b, colour)` [0.02] `grilleGold grilleSilver grilleBlack`
- `popFilterMesh(b)` see-through; `clearGlass(b)` spectacles; `screenGlass(b)` dark display
- `litScreen(b, name, picture, brightness)` UVs 0 to 1, picture's top at v = 1

## Limits
- No light scatters under skin: a reddish sheen stands in.
- Traced reflections show a surface's average colour, not its texture.

`kit/materials` shows them all, 6 to a step, top left to bottom right, in the order of the
`add...` functions in `KitMaterialsGallery.cpp`. New ones: `SurfaceTextures.h`, `Noise.h`.
