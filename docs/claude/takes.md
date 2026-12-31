# Fitting a take

A take is one camera setup of the original video, rebuilt on one of the three room stages. The
timeline (`Film/Timeline/`) already says which take every panel shows and how it is cropped,
turned and mirrored; a take that is not registered yet is drawn as a flat stand-in panel. This
is how to write a take and match it to the footage. Read `film-kit.md` first.

## What to read for a take

- Its row in `reference/storyboard/takes_index.csv`: `take` (the exact id to register),
  `performer`, `setup`, `uses`, `area_seconds` (how much it is seen) and its best use: the shot,
  the film time `best_time`, and the panel rectangle on the 1280x720 canvas.
- Its section `## <setup>` in `reference/storyboard/takes_<performer>.md`: the native camera
  (where it stands, height, distance, roll, lens), posture, camera motion (with keyframes for
  handheld shots), lighting, and every use. Grep for the section; do not read the file whole.
- The stage's header in `Film/Stages/`: its handles, light sets, helpers and named places.

## The file

One take per file: `Film/Takes/<Performer>/<View>.cpp`, everything in an anonymous namespace.

```cpp
namespace
{
CameraPose camera(double filmTime);              // eye, target, roll, fieldOfView (vertical,
                                                 // degrees, for the native 16:9 frame), handheld
void blocking(double filmTime, StagePose& pose)  // who and what is there, lights, glow
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    // PERFORMER: the drummer on the stool, facing the kit, sticks in both hands.
}
Look look();                                     // start from the stage's look for that light set
} // namespace
AVENGER_TAKE_BLOCKED("drummer/kit-high-front-left", liveRoomStageId, blocking, camera, look())
```

Write positions relative to what they depend on (a stage anchor, a prop's own points, a
performer's zone) rather than as bare world numbers, so a moved prop moves the camera with it.
Roll variants of one setup (`...-roll36cw`) are separate ids: share the code, vary the roll.

## Matching the footage

The take films a native 16:9 frame; each panel shows a crop of it that the timeline already
holds. So compare the panel as it appears on screen:

1. Render all the pictures of a round in one run, `Avenger3D --stills out/round.txt`, never as
   separate `--still` runs: the room is built once. The list has a picture a line:

       out/a.png --time <best_time> --width 1280 --height 720
       out/b.png --time <time of another use> --width 1280 --height 720
       out/c.png --take <id> --time <best_time>

   The first two are the film as it is on screen; `--take` shows the whole native frame, which
   helps when the crop hides where you are. Fetch what you need.
2. `.tools/take_compare.sh <take-id> out/<slot>/a.png out/<slot>/a.jpg` puts the original
   panel (left) beside yours (right), in on-screen orientation. It takes any composite still
   (a line without `--take`), so a run's composites feed it directly; for a use other than the
   best one, add its shot, panel rectangle and time (see the script's header).
3. Geometry first. Pick three or four landmarks visible in both pictures (an edge of
   furniture, a window corner, the ends of a keyboard, drum rims). Fix the camera's position
   from what overlaps what, then the target from where the landmarks sit, then the field of
   view from how far apart they are, then the roll.
4. Check a second use with a different crop if the take has one: a wrong field of view or a
   wrong native framing shows there. If the timeline's zoom or pan for a use is clearly wrong,
   say so in your report; do not edit `Film/Timeline`.
5. Then light and look: switch on the stage's light set nearest to the footage, start from the
   stage's look for it, and adjust exposure, contrast, saturation, tint and vignette until the
   panel's brightness and colour sit near the original (gritty, contrasty, slightly
   desaturated). Add or scale a light for this take if the key clearly comes from elsewhere.
6. Moving cameras: follow the keyframes in the take's section, as a smooth function of film
   time; `handheld` adds the small shake.
7. Performers: if the stage has them, place them (zone, posture, instrument, performance). If
   it does not yet, leave one `// PERFORMER:` comment in `blocking` saying who is where, in what
   posture, facing which way, playing what, as far as the footage shows.

Aim for landmarks within about 3% of the panel's size. At most six rounds and five viewed
images per take; then move on and say what is still off.

## Building

In your private copy build only the app (`cmake --build build --target Avenger3D`) and skip the
tests there: the full suite takes minutes. When bringing takes into the baseline, build
everything and run `ctest -R "Core|Timeline|Effects"`.

## Report

Per take: the file; how close it is (good, fair or poor, and what is off); the camera in words;
the light set and look; the `PERFORMER` note; anything wrong in a stage, prop or the timeline.
