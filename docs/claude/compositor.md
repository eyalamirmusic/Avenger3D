# The compositor: takes to split screen

`App/Compositor.h` draws `Film::activePanels(t)`. Each continuity key has a texture and a
`TakeRenderer` or `GraphicPage` for as long as it is active. Per frame:

1. `moveTo(t)`: makes what new keys need, drops keys that are over. A jump backwards or of more
   than 0.5 s cuts every panel. True when some panel has no history yet.
2. `settle(frame, takeTime)`, optional and repeated, one GPU frame each: draws only those panels,
   off-screen, to build up their history. For offline frames.
3. `prepare(frame, timeAhead, mostDraws = 2)`, optional: see below. For live playback.
4. `render(frame)`, once: every panel into its texture, then the textures onto black, in order,
   with opacity (`App/PanelPainter.h`).

`App/FilmView.h` is the view around it for the offline modes, `App/PlayerView.h` the one that plays. `Film/Compose/PanelLayout.h` has the maths, tested.

- A panel that plays on across a shot boundary keeps its first crop and target size: a resized
  target would lose its history.
- A target pixel is a canvas pixel, up to targets of 4096 pixels.
- A panel whose take does not exist is a flat dark rectangle, or shows `--assume-take`.

## Preparing the next cut

    if (auto cut = film.nextCutAfter(t)) // the next shot start that brings a new panel
        moreToDo = compositor.prepare(frame, *cut);

Once a frame, between `moveTo(t)` and `render(frame)`, in the same GPU frame. A call makes one
panel, or draws one for the first time, or gives up to `mostDraws` panels one settling draw: n
panels take 2n + 47n / `mostDraws` calls. Raise `mostDraws` when the cut is near. Panels not ready
at the cut are used as they are. A jump throws the work away. When a cut is ready, a later one can
be next. Live playback (`RenderQuality::Live`, see `player.md`) needs 15 draws a panel, not 47,
and reuses renderers.

Making a panel takes under 1 ms (more when its stage is built or uploaded), a settling draw 0.5 ms
of CPU and about 3 ms of GPU. **A first draw blocks for 75 to 95 ms, sometimes 260**: the renderer
makes its MetalFX scaler, its shaders and its tracing targets, which only EACPModels can spread out
or share.

## Graphics: panels drawn in 2D

`Film/Graphics/Graphic.h`; `Logo.cpp` and `EndCard.cpp` are the examples. The painter gets a black canvas of
1280x720 units, as fine as the panel shows it.

    void paintCard(double filmTime, Canvas& canvas);
    std::int64_t cardStamp(double filmTime); // equal for two times only if the picture is
    AVENGER_GRAPHIC("graphic/end-card", paintCard, cardStamp)

Without a stamp it is painted for every new film time. `graphicStart(id)` is when the film first
shows it; call it in the painter, not in a static. Transparency is not kept.

## Effects: what the editor did on top of the cuts

One line per panel in `Film/Timeline/Data/Effects.cpp`, by shot number, part and take; never in
the group files, which a script writes. A wrong address or value fails `validate()`.

    film.editShot(1, 1).fadeIn(2.34, 1.14); // seconds, delay
    film.editPanel(86, 1, "vocalist/face-ecu-three-quarter-left")
        .wipe({.kind = WipeKind::Box, .time = {107.24, 108.24}, .corner = Corner::TopLeft});

- `.fade` (opacity between two levels), `.wipe` (`Blinds`, `Box`, `Diagonal`; removes, or
  `.reveals`), `.blend` (`Lighten`, `Add`, `.whiteClip`), `.mask` (`Ellipse`, `Cap`), `.multiply`
  (colour), `.opacity`. Fields: `Film/Timeline/Effects.h`.
- `.time` is start, end and easing, and may reach outside the shot. Without it, always complete.
- Wipes cover the canvas; masks are in canvas pixels from the panel's corner, as seen.
- `ActivePanel::effects` is worked out for its time. Plain panels keep the plain shader.
- A new kind: its struct and `effectsAt()` in `Effects.*`, a method of `PanelEditor`, and
  `PanelEffectProgram` in `App/PanelPainter.*`.
- `AVENGER3D_LIGHT_PANELS=1` makes panels without a take light, to see effects on them.
- Reference frame at time t: `ffmpeg -ss <t - 0.01>`. A seek past t gives the next frame.

## Commands (through `box run`, see CLAUDE.md)

    Avenger3D --still out/a.png --time 67.78
    Avenger3D --stills out/list.txt
    Avenger3D --film out/cut --from 29 --to 31 --fps 25 --assume-take placeholder/wide
    Avenger3D --film out/seq --take placeholder/wide --from 0 --to 1 --fps 12 --width 640 \
      --sheet out/sheet.jpg --columns 4

- `--stills` draws many pictures in one run: always use it for more than one. A line is a PNG and
  the options of `--still`; `#` starts a comment line. Options beside `--stills` are the lines'
  defaults. A line that fails prints why, the rest go on, and the exit code is 1.

      out/b.png --take drummer/kit-high-front --time 160.2 --crop 0.5,0.5,0.4,0.7
      out/d.png --time 160.2 --width 1280 --height 720

  Kept between lines: stages, on the GPU too, shaders, and one renderer for all `--take` and
  `--stage` lines. A composite makes a renderer a panel, afresh. On `win`, live room: the first
  picture 52 s, later takes 3 to 4 s, a later composite 23 s. Same pixels as `--still`, or as
  near as one settling draw more brings it.
- Default 1920x1080; one of `--width`, `--height` sets the other.
- `--film` numbers its files from 0 and leaves out `--to`. After a cut, new panels settle for 48
  draws; `--prepare` readies them before it.
- `--film --take` draws one take or graphic, in the film or not: settled at `--from` (`--moving`
  plays up to it), then played on. Needs `--to`; takes `--crop`.
- A picture that the graphics card did not draw (nothing in it, a take in one flat colour, a lost
  device: `App/PictureCheck.h`) is named, drawn once more, then left out: the rest go on, the exit
  code is 1. A black film frame is fine. `AVENGER3D_FAIL_PICTURES=<n>` makes the first n fail.
- `--sheet`: those frames in one PNG or JPEG, labelled in seconds; without `--film`, only that.
- `--test-panels`: turned and mirrored crops, cutting at 1 s and 2 s.

## Measured (M4 Max, 1920x1080, `placeholder/wide`, read-back included)

- 7 panels: median 21 ms a frame, p95 30 ms. Settling a cut: median 1.0 s, longest 2.0 s.
- Memory: 1 panel 2.6 GB, 7 panels 3.7 GB; no growth over 22 cuts.
- The first frame after a cut, settled or prepared in time, is identical to a still.
