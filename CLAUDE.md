# Avenger3D

A coded 3D remake of the user's own music video: a pre-choreographed film, drawn by EACPModels
and played by MakeASound, both on eacp. Sets and characters are built procedurally in C++.

## Hard rules

- All code is C++ on EACPModels and MakeASound. No Python or Blender assets.
- Never build, test or render on the MacBook: use the build box `studio` or `win`, through
  `box run`.
- New sources under `Film/`, `App/` and `Tests/`, and files under `Assets/`, are picked up by
  themselves: add files, do not edit CMake.
- `reference/` holds the original video's frames and is read-only reference.
- Dependencies are pinned to commits in `CMake/`; do not move them back to branches.
- `std::format` with floating-point arguments does not compile for our macOS deployment target:
  use `std::to_string`, streams or `snprintf`.
- Everything file-local goes in an anonymous namespace, test registrations included
  (`auto name = test(...)`): all sources link into one program, and two files with the same
  global name fail the link.

## Docs

- Read `docs/claude/film-kit.md` when adding stages, takes, sets, characters or props.
- Read `docs/claude/modelling.md` when modelling a prop, set or character.
- Read `docs/claude/kit-shapes.md` when modelling anything (mesh builders, UV and winding rules).
- Read `docs/claude/kit-materials.md` when choosing or adding materials and textures.
- Read `docs/claude/kit-canvas.md` when drawing prints, screens, labels or other 2D pictures.
- Read `docs/claude/characters.md` (and `characters-body.md`, `-hands.md`, `-heads.md`) when
  placing, posing or animating a person.
- Read `docs/claude/characters-skin.md` when changing the singer's skin, moles, shine or lids at rest.
- Read `docs/claude/takes.md` when writing a take or matching one to the footage.
- Read `docs/claude/song-map.md` when animating a performance in time with the music.
- Read `docs/claude/compositor.md` when working on panels, stills or the film sequence.
- Read `docs/claude/player.md` when working on playback, its keys, or sync with the music.
- Read `docs/claude/windows.md` when building, testing or rendering on the Windows box `win`.
- Read `docs/claude/linux.md` when building, testing or rendering on the Linux box `linux`.
- `reference/storyboard/bible.md` describes the rooms, performers and props to build;
  `takes_<performer>.md` and `takes_index.csv` describe every camera setup.

## Building, when several agents work at once

There are two shared baselines, `studio:Code/Avenger3D` and `win:C:/Code/Avenger3D`. Bring
finished work into the baseline of the box you built on; the orchestrator carries it across to the
other one. The steps below are for studio; for win, follow `docs/claude/windows.md`.

`studio:Code/Avenger3D` is the shared baseline: never write to it. Work in a copy of your own,
`Code/Avenger3D-<task>`.

1. Once: `ssh studio 'rsync -a --exclude build --exclude out Code/Avenger3D/ Code/Avenger3D-<task>/ && mkdir -p Code/Avenger3D-<task>/out'`
2. Before each build, from the MacBook's repo root, push only the paths you own:
   - each directory: `rsync -a --delete <dir>/ studio:Code/Avenger3D-<task>/<dir>/`
   - each single file: `rsync -a <file> studio:Code/Avenger3D-<task>/<file>`

   Never `rsync -aR --delete`: it also deletes the siblings of what you list.
3. Run every step through the machine lock (exit 75/76 is busy: add `--wait 600`):
   `ssh studio 'cd Code/Avenger3D-<task> && box run --label avenger3d:film --note "Building the Avenger3D app, a coded 3D remake of a music video, and rendering test frames to compare with the original" -- <cmd>'`
4. When done: `ssh studio 'rm -rf Code/Avenger3D-<task>'`, and check it is gone.

Bringing finished work into the baseline, only when your brief asks for it, one agent at a time:

1. Take the lock: `ssh studio 'mkdir Code/.avenger3d-baseline.lock'`. If that fails, someone else
   is updating: wait 30 s and try again, for up to 10 minutes, then report.
2. Push your own paths into `studio:Code/Avenger3D/` with the same per-path rsync commands,
   then `touch` every file you pushed there: `rsync -a` keeps old file times, so ninja would
   otherwise skip files that are older than the baseline's objects and test a stale build.
3. Build and run ctest there, through `box run`. A failure in someone else's files is not yours
   to fix: report it.
4. Release the lock, also after a failure: `ssh studio 'rmdir Code/.avenger3d-baseline.lock'`.

`<cmd>` is

- configure (once):
  `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_OBJCXX_COMPILER_LAUNCHER=ccache -DCPM_SOURCE_CACHE=$HOME/.cache/CPM`
- build: `cmake --build build`, followed by `> out/build.log 2>&1; grep -E "error|FAILED" out/build.log; tail -n 3 out/build.log`
- test: `ctest --test-dir build --output-on-failure`
- the app, `build/App/Avenger3D.app/Contents/MacOS/Avenger3D`, with
  - `--list`: every stage and take
  - `--still out/<name>.png --take <id> --time <seconds>`: a take, with no window
  - `--still out/<name>.png --stage <id> --eye x,y,z --target x,y,z --fov <degrees>`: a free camera
  - `--crop cx,cy,w,h`, `--width`, `--height`, `--moving`: see the film kit

Fetch stills with `scp` into `out/`, and look at a 960 px JPEG copy, not the PNG.

## Layout

- `Film/`: the object library `avenger-film`, included as `"Film/..."`, namespace `Avenger`.
  An object library because stages and takes register themselves: link it directly, never through
  another library.
  - `Film/Core/`: `Stage`, `StageBuilder`, `Shapes`, `Take`, `Look`, `Crop` and `TakeRenderer`,
    which draws one take (one per panel).
  - `Film/Scene/`: the placeholder stage and its takes, two of them with a blocking; galleries.
  - `Film/Timeline/`: which takes are on screen when.
- `App/`: the `Avenger3D` executable. `Main.cpp` is the command line, `Preview` what it asks to
  see, `Still` is `--still`, `SceneView` the view.
- `Assets/`: bundled into the app; the tests read it at `AVENGER3D_ASSETS_DIR`.
- `Tests/`: `Avenger3DTests` (NanoTest).
- `CMake/`: the pinned dependencies.
