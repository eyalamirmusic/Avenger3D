# Building and rendering on `win`

The Windows version of the parallel build protocol in `CLAUDE.md`. `win:C:/Code/Avenger3D` is the
shared Windows baseline (build tree `C:/Build/Avenger3D`): never write to it outside "Into the
baseline". Below, `<task>` is your own short name.

Use **`ssh win`** for everything here: build, tests and `--still` all work there, on the real
graphics card (RTX 5070 Ti). `ssh win-desktop` is only for opening the app's window; with the box
busy it can take over a minute to answer, which is not a hang.

## Your own copy

All from the MacBook's repo root, in zsh.

1. Once, copy the sources (robocopy's exit code 1 means success):

       ssh win 'robocopy C:\Code\Avenger3D C:\Code\Avenger3D-<task> /MIR /XD out /MT /NFL /NDL /NJH /NP; mkdir C:/Code/Avenger3D-<task>/out'

2. Push only the paths you own, before each build. `scp` gives files the current time, so ninja
   sees them. `-r` adds and overwrites but never deletes: remove deleted files on the box too.

       scp -q Film/Sets/Room.cpp win:C:/Code/Avenger3D-<task>/Film/Sets/Room.cpp
       scp -qr Film/Sets win:C:/Code/Avenger3D-<task>/Film/

3. Put this in a script outside the repo, `chmod +x`, and call it `w`. It runs a step through
   `rjob` (which loads MSVC, and survives a dropped connection) and the machine lock, waits, and
   shows errors and the tail. Use the label and note of your brief.

       #!/bin/bash
       # w <job name> <command...>
       job=avenger3d-<task>-$1; shift
       ssh win "rjob rm $job 2>&1 | Out-Null; rjob start $job -Dir C:/Code/Avenger3D-<task> -VsDev -- box run --label avenger3d:<task> --wait 600 --note \"<note>\" -- $* | Out-Null; rjob wait $job | select -last 1; sls C:/Jobs/$job/out.log -Pattern 'error [A-Z]+\d+|: error|FAILED|CMake Error|tests passed' | % Line | select -first 30; gc C:/Jobs/$job/out.log -Tail 4"

4. Configure once, then build and test (`-j 4`: the tests share the graphics card):

       w conf cmake -S . -B C:/Build/Avenger3D-<task> -G Ninja -DCMAKE_BUILD_TYPE=Fast -DEACP_PRECOMPILE_SHADERS=OFF -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache "'-DCPM_SOURCE_CACHE=C:/Build/CPM' '-DCMAKE_CXX_FLAGS_FAST=/O2 /Ob2 /DNDEBUG' '-DCMAKE_C_FLAGS_FAST=/O2 /Ob2 /DNDEBUG'"
       w build cmake --build C:/Build/Avenger3D-<task>
       w test ctest --test-dir C:/Build/Avenger3D-<task> --output-on-failure -j 4

   `Fast` is Release without link-time optimisation: relinking takes seconds, not a minute.
   Shaders are then compiled as a still needs them, which saves 7 minutes of build and costs
   about 7 seconds a still. To run some tests, add `-R Hands/`; to see every compile error at
   once, end the build command with `-- -k 0`.

5. Render and fetch. No `rjob` needed:

       ssh win 'cd C:/Code/Avenger3D-<task>; box run --label avenger3d:<task> --wait 600 --note "<note>" -- C:/Build/Avenger3D-<task>/App/Avenger3D.exe --still out/a.png --take sets/control-room-wide-a 2>&1 | select -last 3'
       scp -q win:C:/Code/Avenger3D-<task>/out/a.png out/

6. When done, remove both folders and check:

       ssh win 'rm -Recurse -Force C:/Code/Avenger3D-<task>,C:/Build/Avenger3D-<task>; Test-Path C:/Code/Avenger3D-<task>,C:/Build/Avenger3D-<task>'

## Into the baseline

Only when your brief asks for it, one agent at a time.

1. Lock: `ssh win 'mkdir C:/Code/.avenger3d-baseline.lock'`. An error means someone else has it:
   wait 30 s and retry, for up to 10 minutes, then report.
2. `scp` your own paths into `C:/Code/Avenger3D`. If you copy another way (`tar`, `robocopy`),
   set the copied files' `LastWriteTime` to now: old times make ninja skip them.
3. In a second `w` with `-Dir C:/Code/Avenger3D`: `cmake --build C:/Build/Avenger3D`, then `ctest`
   on that tree. It is a full Release build, already configured: do not reconfigure it.
4. Unlock, also after a failure: `ssh win 'rmdir C:/Code/.avenger3d-baseline.lock'`.

## Quoting

- Quote every `-D` option with a `:` or `.` in its value for PowerShell, as in step 4. Bare
  `-DX=C:/Y` becomes two arguments, `-DX=C:` and `/Y`: CMake reports no error, downloads the
  libraries into the source folder, and the next configure fails on `CPMDeclarePackage`.
- Single-quote whole remote commands, and write paths with `/` (robocopy's `/XD` paths need `\`).
- A running `Avenger3D.exe` or test cannot be overwritten: let it end before you build.

## Differences from the Mac

- The app is `App/Avenger3D.exe` in the build tree, with its assets inside the file.
- The picture is the same: same geometry, traced reflections, shadows and bounced light, average
  colour within 1/255. Only edge pixels and sparkle on fine bumps (the acoustic foam) differ, so
  do not compare Mac and Windows stills pixel by pixel.
- "Precompiled shader ... not used" and "DirectComposition device creation failed" are harmless.
- Warnings that MSVC adds (C4459, C4996 for `getenv`) are not errors.
- Simplified meshes differ by hundredths of a millimetre and a few vertices, so a test limit
  needs that much room: one with 0.01 mm to spare passed on the Mac and failed here.
- `AudioPlayer/playsOnTheSilentDevice` failed once in a full run on the busy box, and passed 40
  times in a row alone. It has a time limit, so rerun it alone before looking for a fault.
- Measured on a busy box: private configure and build 3 minutes, a one-file rebuild 8 s, all 325
  tests 3 minutes, a 1080p still 11 to 28 s; the baseline rebuilt 100 changed files in 80 s.
