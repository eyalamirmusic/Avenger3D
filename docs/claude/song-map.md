# Song map

`Film/Audio/SongMap.h`: what can be heard in the stereo mix, by film time. `theSong()` is the
bundled track, analysed on first use (about 0.5 s on `studio`, so ask before the film starts).
It is empty in the tests, which build a `SongMap` from a path, a buffer or file bytes.

## Queries

All take `(SongBand, seconds)`, and are silent or empty outside the track.

- `nextOnset`, `previousOnset(band, t, minimumStrength = 0)`: the hit after `t`, the hit at or
  before it. Raise a stick towards the next one, recoil from the previous one.
- `onsets(band)`: all of them, as `{time, strength}`. `time` is the start of the attack.
- `energy`, `onsetStrength`: 0 to 1.
- `pulse(band, t, decay)`: 1 at a hit, 0 after `decay` seconds, whatever its strength.
- `activity(band, t, window)`: onsets per second.
- `sixteenthAt(t)`, `timeOfSixteenth(n)`, `getSixteenthDuration()`: the grid below.

## Bands on this track

"On grid" is the share of onsets within 20 ms of a sixteenth. Chance is 28%.

| Band | Onsets | On grid | Use it for |
|---|---|---|---|
| `Kick` | 410 | 95% | The foot. Reliable. Energy also hears the bass. |
| `Snare` | 342 | 91% | The stick. Good; toms land here too, and some kicks. |
| `Cymbals` | 679 | 82% | Hats and crashes, not told apart. Also hears the snare. |
| `Bass` | 746 | 94% | Plucks. Many are kicks; energy is steadier. |
| `Guitar` | 774 | 82% | Hand activity. Everything in the midrange. |
| `Wide` | 728 | 73% | Activity of the side parts, guitars or keys. |
| `Voice` | 707 | 72% | Energy only, inside known sung phrases. |
| `Full` | 757 | 85% | Flashes, camera bumps, sway. |

No band is one instrument, and none can tell the two keyboard players apart. `Voice` does not
know singing from a centred solo: it averages 0.23 in the instrumental at 17 to 28 s and
0.36 once the singer is in at 36.6 s. Decide from the picture who plays or sings, and take the
timing from here.

## Tempo

Steady 106.0 BPM: a sixteenth is 0.14151 s, and one grid holds from 5 to 175 s, which is where
`sixteenthAt` has a value (after it only a one second pulse is left, off the grid). Which sixteenth is a beat or a bar
line is not known: the accents move, so the metre changes. Four sixteenths are a quarter note,
but its phase must be set by hand for each passage.
