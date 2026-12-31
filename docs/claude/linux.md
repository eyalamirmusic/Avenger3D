# Building and rendering on `linux`

The Linux version of the parallel build protocol in `CLAUDE.md`. `linux:Code/Avenger3D` (build tree
`build` inside it) is the Linux baseline: never write to it outside "Into the baseline". The box is
an M1 Max running Fedora Asahi, with gcc 16 and the Honeykrisp Vulkan driver; it is shared with
other projects. Below, `<task>` is your own short name.

**One render or test run at a time on this box**, and only with 20 GB free (`free -g`): graphics
memory is main memory here. On 2026-12-30 parallel renders used all 62 GB, and the kernel killed the
desktop and other projects' programs. A killed render can keep its memory.

## Your own copy

All from the MacBook's repo root.

1. Once: `ssh linux 'rsync -a --exclude build --exclude out Code/Avenger3D/ Code/Avenger3D-<task>/ && mkdir -p Code/Avenger3D-<task>/out'`
2. Before each build, push only the paths you own. `scp` gives files the current time, so ninja
   sees them; after `rsync -a`, `touch` them on the box.

       scp -q Film/Sets/Room.cpp linux:Code/Avenger3D-<task>/Film/Sets/Room.cpp

3. Put this in a script outside the repo, `chmod +x`, and call it `x`. Use your brief's note.

       #!/bin/bash
       # x <log name> "<command>"
       n=$1; shift
       ssh linux "cd Code/Avenger3D-<task> && box run --wait 600 --label avenger3d:<task> --note '<note>' -- $* > out/$n.log 2>&1; echo exit \$?; grep -E ' error|FAILED|tests passed|\(Failed\)|\*\*\*' out/$n.log | head -30; tail -n 3 out/$n.log | cut -c1-200"

4. Configure once, then build, test and render:

       x conf "cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCPM_SOURCE_CACHE=/home/eyalamir/.cache/CPM"
       x build "cmake --build build"
       x test "ctest --test-dir build --output-on-failure -j 4"
       x still "build/App/Avenger3D --still out/a.png --take stages/live-room-wide-a"
       scp -q linux:Code/Avenger3D-<task>/out/a.png out/

5. When done: `ssh linux 'rm -rf Code/Avenger3D-<task>'`, and check it is gone.

## Into the baseline

Only when your brief asks for it, one agent at a time: the four steps in `CLAUDE.md`, with `linux`
for `studio` (lock folder `linux:Code/.avenger3d-baseline.lock`).

## What its pictures can be trusted for

Four wide 1080p stills against `studio`: average colour within 0.5/255, no camera shift.

- **Fitting cameras**: yes.
- **Fitting light and look**: yes.
- **Final frames**: yes, but draw a whole shot on one box. Edges, sparkle on the foam and some
  record spines in Jordan's studio differ (`scatter()` magnifies rounding in `sin`), so mixed
  frames could flicker.

## Differences from the other boxes

- The app is the plain file `build/App/Avenger3D`; `--still` needs no display.
- "Vulkan: ray queries off" is expected: this driver has none, and eacp traces in compute shaders
  instead. Reflections, shadows and bounced light are all there.
- gcc finds mistakes that the other compilers hide. Two kinds have bitten us here:
  - Pointers into a dead temporary: `auto eyes = f().eyes` when `eyes` is a C array, or a loop over
    a member of a temporary. Use `std::array`, or keep the whole result in a variable.
  - Two random draws in one call's arguments: each compiler picks its own order, so the hair
    differed. Draw into named variables first; `{}` lists are safe.
- When only Linux fails, configure a private copy with `-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined`
  and `-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined`, and run the one test: it names the line.
- Simplified meshes differ by a few triangles, so test limits need room for rounding.
- Times: all 396 tests took 10.5 minutes on a busy box. A 1080p still took 28 to 55 s alone on a
  busy box, 10 to 28 s in one `--stills` list on a quieter one; `studio` took 2 to 9 s for the same
  list. A full build is 40 minutes of compiler time: 4 to 5 minutes if all 10 cores were free
  (worked out, not timed). Linking the app takes 35 s.
