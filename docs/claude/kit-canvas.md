# Canvas: drawing pictures in code

`Film/Kit/Canvas/Canvas.h` draws 2D pictures, `CanvasSurface.h` puts them on a stage. Examples:
`CanvasSamples.cpp`; seen in take `kit/canvas-wide`.

```cpp
auto canvas = Canvas {2048, 1152, 1.6f}; // pixels; 1.6 pixels per unit: a 1280x720 design
canvas.clear(hex(0x101418));
canvas.fillRoundedRect({40, 40, 300, 90}, 16, Paint::linear({0, 40}, {0, 130}, hex(0x4a8cff), hex(0x1c49b8)));
canvas.drawText("Record", {190, 85}, 32, hex(0xffffff),
                {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});

builder.add("Poster", makePanel(0.8f, 0.45f), printMaterial(builder, "Poster", canvas), at({0, 1.5f, 0.01f}));
builder.add("Screen", makePanel(0.24f, 0.135f), screenMaterial(builder, toScreenImage(canvas, "App", 1.5f)));
```

- Origin top left, y down; angles in degrees, clockwise. Colours are sRGB (`hex(rgb, alpha)`,
  `Rgba`), not the linear ones of `StageBuilder`. Boxes are `Box2 {x, y, width, height}`.
- **Shapes**: `fill`/`stroke` + `Rect`, `RoundedRect`, `Circle`, `Ellipse`; `fillPolygon`,
  `fillCurve` (smooth, closed), `drawLine`, `drawPolyline`, `drawCurve`.
- **Paint** (shapes and text): a colour, `Paint::linear`, `radial`, `checkerboard`, `stripes`.
- **Pictures**: `drawCanvas(other, box, {.rotation, .tint})`.
- **Effects**: `drawBoxShadow`; `drawShadow(layer, colour, blur, offset)` of a `makeLayer()` (a
  glow when bright; then `drawCanvas(layer, canvas.getBounds())`); `blur`; `addGrain` last.
- **Text**: `size` is the em, capitals are 0.716 of it. `TextOptions`: `align`, `anchor`
  (`Baseline`, `Top`, `Middle` of the capitals), `bold`, `italic`, `letterSpacing` and
  `lineHeight` (in sizes), `rotation`, `outline`, `outlineColour`, `hollow`. `\n` breaks lines.
  `measureText`, `textSizeForWidth`.
- **On a surface**: `printMaterial` (opaque), `decalMaterial` (transparent parts left out; lay it
  1 mm in front, and `clear` to the print's colour with alpha 0), `screenMaterial` (glows),
  `canvasTexture` for a slot of your own. Your own mesh needs uv (0, 0) at the picture's top left.
- To change a screen's picture, add one panel per picture and hide the others with scale 0.
- **Check without rendering**: `savePng(canvas, path)`; `env AVENGER3D_CANVAS_DUMP=out
  build/Tests/Avenger3DTests` writes the samples.

## The typeface

Built in: `Glyphs.cpp` draws a plain grotesque from strokes, so text is the same on every
platform. eacp's 2D `Context` needs a native view and is missing on Linux; its windowless
`GlyphRasterizer` needs the `eacp-text` library, which the film does not link. Nothing outside
`CanvasText.cpp` knows glyphs, so that can change.

A-Z, a-z, 0-9, ASCII punctuation, curly quotes, dashes and … • · ° × © € £ ← →. No accents, no
Hebrew: a missing character is an empty box.
