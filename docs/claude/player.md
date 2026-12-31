# The player: the film in time with its music

- `App/Player.h`: which film time each frame draws, pause, seek, end, loop, and how much of the next
  cut to prepare. No window, no GPU: `Tests/PlayerTests.cpp` runs it on a fake clock
  (`Tests/PlayerSources.cpp` compiles it into the tests, which do not link the app).
- `App/PlayerMusic.h`: `MusicPlayer` as the player's clock. Silent when the track or a device is
  missing.
- `App/PlayerView.h`: the window's view, also drawn off-screen by `App/PlayerSimulation.h`. It loads
  one step a frame behind "Loading": track, song map, every stage, the first picture settled, the
  first cut prepared. Then the music starts.
- `App/FilmView.h` is only for the offline modes.

## Behaviour

- The drawn time is the audio position. After a stall of 0.5 to 1.5 s it catches up in 0.4 s steps,
  because a longer step makes the compositor cut every panel.
- After a seek the music waits for 16 frames at the new moment.
- Preparing: the next cut, then those of the next 4 s while no more than 6 panels wait
  (`cutsToPrepare`). For each, all panels are made in one frame, each is drawn once in a frame of
  its own, then `mostDraws` spreads the rest over 70% of the time left, at the measured pace.
- Live only (`RenderQuality::Live`, nothing else uses it): one bounced ray with half the clamp, the
  `Balanced` tracing tier, temporal antialiasing instead of MetalFX (50 ms to make per panel
  size), 16 settling draws instead of 48 (`liveSettlingFrames`).
- Renderers are kept when their panel is over and used again on the same stage. "Loading" makes
  as many as the busiest moment needs (`mostPanelsAtOnce`): a new one's first draw takes 400 ms.
- The film is drawn at 1920x1080 at most and enlarged to a bigger window, at 60 frames a second.
  `canvasIn()` letterboxes it.

## Checking it

    Avenger3D --simulate-playback 6 --start 64 --assume-take placeholder/wide

Real time, no window, always silent. "Frames" include reading the picture back, which a window does
not do, and wait for the GPU; "Main thread" is what blocks a window. "As in a window" takes the
longer of the main thread's time and the rest: an estimate, no window was measured. It stops at the
film's end. Never start the app without this, `--still`, `--film`
or `--list` on a build box: it opens a window and plays sound.

## Measured (studio, M4 Max, simulated, 2026-12-31)

| | whole film, 1280x720 | 131 to 161 s, 1920x1080 |
|---|---|---|
| Frames over 40 ms, before | 23 % | 100 % |
| now, waiting for the GPU | 6.0 % | 50 % |
| now, as in a window (estimate) | 0.18 % | 1.2 % |
| Longest frame, before / now | 1770 / 168 ms | 1565 / 73 ms |
| Cuts ready, before / now | 3 of 129 / 130 of 134 | 1 of 23 / 25 of 26 |

- "Before" at 720p counts some 100 s of the held last frame, so it flatters: without them about
  twice that share.
- Not ready: 66.00, 105.84, 106.48 and 168.40 s. The 168 ms frame is between 167.7 and 169.6 s,
  cause unknown.
- Memory, at its peak at 720p: 20.7 GB for the film; 14.5 GB before, in 40 s from 131 s.
- A frame costs by the number of panels drawn, about 4 ms of CPU and 5 ms of GPU each, hardly by
  its pixels: a lower resolution does not help, fewer settling draws do.
