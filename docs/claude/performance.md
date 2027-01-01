# Performance animation

How the musicians are made to play. Read `characters.md` (figures, poses, the reach and hold
helpers), `song-map.md` (what can be heard, and when) and `film-kit.md` first.

## The idea

A performance is a pure function of film time. Nothing is stored between frames: for a time
`t` it looks at what the music does around `t` (the next and previous onsets of a band, the
energy, the sixteenth grid) and returns the pose of a figure and of the instrument's moving
parts. Any frame can then be drawn alone, panels can show the same player from two cameras in
step, and a seek costs nothing.

Motion needs anticipation. A stick must start rising before the hit and a finger must travel to
a key before it sounds, so always look ahead with `nextOnset(band, t)` and shape the move
around the onset: prepare, strike, rebound, settle. Never snap on the onset frame.

The stereo mix cannot say who plays what. `Kick` and `Snare` onsets are reliable and should
drive the drummer's feet and backbeat exactly. For everyone else the music gives activity and
accents, not notes: move the hands at the rate and strength the band shows, on the sixteenth
grid (`sixteenthAt`), over a plausible part of the instrument, and let a take override the
details where the footage shows something specific.

## What to deliver

- `Film/Performance/<Instrument>.{h,cpp}`, namespace `Avenger::Performance`, everything
  file-local in an anonymous namespace.
- One entry point per instrument, of this shape:

  ```cpp
  struct KeysPlaying { /* where: which keys or region, which hand; how: energy, style */ };
  FigurePose playKeys(const FigureParts& player, const KeyboardParts& keyboard,
                      const TRS& keyboardPlace, const FigurePose& seated,
                      double filmTime, const KeysPlaying& how, StagePose& pose);
  ```

  It starts from the base pose the take gives (seated or standing at the instrument), returns
  the figure's pose for `filmTime`, and sets the instrument's own moving parts on `pose` (keys
  going down, pedals, a hi-hat, strings, a tablet's touch glows). The caller applies the
  returned pose with `applyFigurePose`, so a take can still adjust it.
- The options struct must let a take say what the footage shows: which part of the instrument
  each hand is on, how busy and how hard, special moments by film time (a fill, a held chord, a
  fist in the air, a look at the camera), and what to leave still because it is out of frame.
- Body life on top of the hands: breathing, a head nod on the beat, weight shifts, shoulders
  that follow the arms, eyes that look where the hands go and blink (`blinkAt`). A player whose
  hands move on a frozen body looks like a machine.
- Things held in the hands (sticks, a pick, a tablet) are placed with `heldIn`; things worn
  (a strap) follow the shoulders.
- A gallery stage `performance/<instrument>` with one cast figure and the instrument on a plain
  floor, and takes from the angles the film uses for that instrument (wide, hands close,
  overhead).
- Tests: the pose is the same when asked twice for the same time; it changes smoothly (no
  joint jumps more than a small angle between frames 1/50 s apart, except at marked special
  moments); fingertips, stick tips or feet are on their targets at onsets within a few
  millimetres; nothing is driven before the music starts or after it ends.
- A section in this file's list below: the entry point, its options, and what drives what.

## Checking it

Motion cannot be judged from one still. Render short runs of one take as a contact sheet:
`--film <dir> --take <id> --from A --to B --fps 25 --width 640 --height 360 --sheet
<out.jpg> --columns 4` (see `compositor.md`; without `--take` it renders the film's own
panels), eight or twelve consecutive frames at two or three passages: one busy, one sparse,
one with a strong accent. Put the same film times from the original video beside
them (the reference frames and `.tools/take_compare.sh` are described in `takes.md`) and ask:
does he hit when the original hits, is he still when the original is still, does it look like
a person playing? Look at no more than ten sheets.

## The instruments

(Each performance adds its entry here.)

### Keys (`Film/Performance/Keys.h`, stages `performance/keys` and `performance/keys-workstation`)

```cpp
auto place = shot.keyboard();                       // of keyboard.root, facing the player
place.translation.y += keyTopHeight - keyboard.keyTopHeight; // only if the keys were lifted
auto how = KeysPlaying {.left = {.keys = {16.f, 21.f}, .part = KeysPart::HeldChords},
                        .right = {.keys = {24.f, 29.f}}};
applyFigurePose(stage, player, playKeys(player, keyboard, place, base, filmTime, how, stage));
```

- `left`, `right`: `keys` are white keys from the lowest one as 0, as in the takes' notes. `part`:
  `Auto`, `Chords`, `HeldChords`, `BrokenChords`, `Runs`, `Still`. `strikes`: exact times, for what
  the footage shows. `leapTo`, `leapEvery`: to and fro to another range. `passages` give either hand
  another part between two film times.
- Hands cross when the left's range is higher than the right's; `over` is the one on top. Keep the
  ranges' middles 4 white keys apart crossed and 6 uncrossed, or the hands touch.
- `handMoments`: `Lift`, `Flourish`, `Fist`, `Lap`, `Control` (a named one, which it turns).
  `bodyMoments`: `look` (the lens; `chest` 0.4 for over the shoulder), `face`, `bend`, `sideways`,
  `shake`.
- `posture`, `bend`, `headbang`, `bodyMotion`, `density` (more accents), `force` (higher strokes),
  `glances`, `tapFoot` (none for kneeling or pedals), `variation`. Kneel him 0.68 m from the middle
  of the keyboard, sit or stand him at 0.45 to 0.55; he leans in by himself for far keys.
- Standing, he keeps the height of the base pose: he leans at most 6 degrees by himself to reach the
  keys, and his legs make up for it. Set the height with the base pose. `headBow` is how far the head
  bows from the chest (degrees; 16 standing, else no limit); the eyes look down for the rest.
- `strikesOf(keyboard, how, from, to)` lists what is played.
- What drives what: chords fall on local peaks of `Full`, `Wide` and `Guitar` onsets, snapped to
  them within 40 ms of a sixteenth; runs and figures go in sixteenths. `Auto` picks the part per 16
  sixteenths from the activity of `Wide` and `Guitar`. Below 0.05 of `Full`'s energy nothing is
  struck and the hands float up. Strong `Full` hits drop the wrists, torso and head; every fourth
  sixteenth nods and taps. The notes are invented: C minor, no octaves (the hands are too small).

### Guitar (`Film/Performance/Guitar.h`, stage `performance/guitar`)

```cpp
// The guitar follows the player (wide shots). Both calls get the same time and `how`.
auto place = holdGuitar(player, guitar, base, filmTime, how, {.rise = 14.f, .forward = 24.f});
// Or he comes to a guitar the take has placed; it stays exactly there.
auto base = guitaristAt(player, guitar, place, {.posture = GuitarPosture::Seated});

stage.place(guitar.root, place);
applyFigurePose(stage, player, playGuitar(player, guitar, place, base, filmTime, how, stage));
```

- `GuitarHold`: `posture` (`Seated`, `Standing`, `LyingBack`), `rise`, `forward`, `faceUp` of the
  neck, `height`, `across`. For `guitaristAt` also `facing`, `seatHeight`, `lean`, `recline`.
  `measureGuitar` gives the gaps to belly and thigh and how far fingers and pick are off.
- `GuitarPlaying::part`: `style` (`Chords`, `SingleNotes`, `Muted`, `Resting`), `fret` (index
  finger) and `wander`, `energy` (size of strokes), `fill` (1 plays every sixteenth), `stroke` and
  `change` in sixteenths, `variation` for another part of the kind. `moments` are other parts for
  a while; `glances` other things to look at, with a face.
- `look`, `bow`, `rock`, `footTap`; `slant` is how far the fretting forearm comes from the nut's side.
- Two men on one guitar: two calls, `isFretting = false` for one, `isPicking = false` for the other,
  who takes the neck with `frettingSide = Side::Right`. The idle hand stays as in the base pose.
- `addWornStrap(builder, player, pose, guitar, place)` at build time: stiff, one for each posture.
- What drives what: each sixteenth is moved onto the `Guitar` onset within 30 ms of it. The pick
  goes down on even strokes and up on odd ones, and is on the string at the stroke; its size follows
  the onset's strength, and the hand settles by the bridge when nothing is heard. Chords swing from
  the elbow, single notes from the wrist. Chords change on the strongest stroke near each
  `change`; the shapes and lines are invented. Head and back go with every fourth sixteenth
  (`beatOffset` sets which); eyes follow the fretting hand's average.
- `trace` (`TracedGuitar.h`): both hands follow keyframes instead of `part`. A `GuitarTrace` has the
  string, fret and touch of each finger (`frets`), the thumb and how the hand lies (`holds`), the
  pick's string and place (`picks`) and optionally the `strokes`; without those it strokes every
  sixteenth. Keep it in a `static const`: only its address is held. For a left hand on the neck.

**The song's own notes** (`GuitarNotes.h`; example: `guitarist/seated-front-high`):

```cpp
static const auto trace = guitarTrace(
    solveFrets(songGuitarNotes(5.8, 11.9), {.hints = {{5.8, 6.f}}}),
    {.thumb = ThumbPlace::OverTheTop, .alongNeck = 0.15f});
```

- Notes exist for 5.8 to 20, 90 to 105, 110 to 115, 119 to 130 and 165 to 170 s. They were
  transcribed from the recording: check them against the footage, as another take may show another
  part or another moment of the song.
- `hints` say from when the footage has the index finger at which fret. Give them whenever the frets
  can be counted (dots at 3, 5, 7, 9 and 12): the same notes can be played in several places.
- How the hand holds itself is worked out (`FrettingPosture.h`): the constants at the top of its
  `.cpp` say how far it may go from its usual place and from easy curls. Floating fingers follow the
  pressing ones, so a trace's floating places are only wishes.
- `NotesHand` fits the hand to the footage: `elbow` turns the forearm (default behind the neck and
  below it; negative x brings it towards the body). It cannot come from below while the shoulder is
  too high over the neck: lower him with `SeatedGuitarShot::sunk` and `aside`, as
  `SeatedFrontHighRiff.h` does. `palmShift` moves the palm, `palmSteadiness`
  (seconds) keeps it in place while the fingers reach.
- `grip = PickGrip::LevelHand` is a picking hand seen from the front, its knuckles in a row;
  `early` lets the fingers land well before a note that follows a longer one. Example of both:
  `SeatedBodyFrontPhrase.h`.
- Ask for notes a little past the shot's end, so that the hands already go to the next one.

### Keys read off the footage

`KeysPlaying::leftTrace` and `rightTrace` (`TracedKeys.h`) give a hand its fingers' keys and touches
at film times; a hand with a trace plays nothing of its own, but hand moments still take it away.
Example: `Film/Takes/Keys/HandsTopDownTrace.h`.

### Bass

`Film/Performance/Bass.h`; gallery stage `performance/bass`, where the takes `-011`, `-103` and
`-097` repeat those shots with the fitted cameras. The bass must have no placed parent.

```cpp
// The take has placed the bass: bring him to it. The gaps in `fit` say how well it suits him.
auto fit = playerBehind(player, place, {.seatHeight = 0.5f, .lean = 20.f});
auto pose = playBass(player, bass, place, fit.pose, filmTime, {.frets = {1.f, 4.f}}, stage);
applyFigurePose(stage, player, pose);

// Or he has a pose: bring the bass to him. On a strap, playBass() places it as he sways.
auto base = walkWithBass(player, {.path = {{128.6, from, 34.f}, {131.1, to, 56.f}}}, filmTime);
auto place = holdBass(player, base, {.posture = BassPosture::Standing, .rise = 34.f});
auto pose = playBass(player, bass, place, base, filmTime, {.isOnStrap = true}, stage);
```

- `BassPlaying`: `frets` (region), `lowestString`, `highestString`; `pluckAt` (0 bridge pickup, 1
  neck pickup, 1.45 the ramp), `thumb`, `slant` (1: fingers hang back to the bridge), `elbowRaise`;
  `busy` (0 to 1 of the notes, up to 2 fills in the sixteenths), `energy`; `nod`, `sway`, `beat`
  (the nod's phase), `look`; `isFretting`, `isPlucking` off for what is out of frame.
- `moments` by film time: `Still`, `Frets` (another region), `LookAt`, `Bow`, `Smile`.
- `bassTouchAt(t, how)`: the string points under both hands, in the bass's space.
- A strap is one stiff mesh: `bassStrapFor(player, pose, place, style)` gives the options that fit
  an upright posture, at build time; `bassStrapOver()` also follows a leaning chest. Each posture
  needs a strap of its own: `FittedBassStrap` in `Film/Stages/ControlRoomCast.h`, hidden until a
  take shows it.

What drives what: plucks are the `Bass` onsets that are not kicks, and where those are missing the
sixteenth grid at the band's activity; index and middle take turns, and strike and string meet
on the note. The left hand is invented: a root held, now and then its fifth, seventh or octave,
a new position on strong accents. The nod is every fourth sixteenth, scaled by `Full`'s energy;
sway, glances and blinks are slow and free of the music.

### Tablet

`Film/Performance/Tablet.h`; gallery stage `performance/tablet` (its takes pick the passage from
the film time). What the film's own shots play is ready made, with every touch read from the
footage (`TabletPassages.cpp`):

```cpp
auto how = tabletPassage(TabletPassage::EndCard); // a copy, to change what the take needs
how.screen = endCardScreen(filmTime);             // the caller shows the screen itself
auto figure = playTablet(jordan, stage.tablet, tabletPlace, base, filmTime, how, pose);
applyFigurePose(pose, jordan, figure);
```

`tabletPlace` is where the take put `tablet.root`. `base` is him seated there; for hands alone use
`behindTablet(jordan, tabletPlace)`. Do not call `touchScreen` as well: `playTablet` lights the keys.

- `touches`: `{start, end, at, hand, finger, slide}`, in screen units, played as given; hand and
  finger may be left out. `touchOnKey(...)` makes one from a key number.
- Between them (`fillsIn`, `from`, `to`) the `Wide` and `Full` onsets are played, and sixteenths
  where both are silent: `busy` is the share taken, `slides` the share of long notes that glide.
  Name the shot's `from` and `to`: all of it is planned anew for each frame.
- `left`, `right`: `role` (`Plays`, `Holds` the edge, `Rests` beside it, `Lifted`, `Away`), the
  part of the screen (`fromX`, `toX`), the fingers' `angle`, `away`. `moments` change a hand's role
  for a while; a seen touch brings an absent hand in and lets it go again by itself.
- `style`: `Lead` (one or two fingers, the others half curled), `Chords` (all long), `Pointing`.
- `body`: 0 leaves body and head as in `base`. `looks`: a point to look at for a while.
- What drives what: the foot (`Kick`) nods the head and rocks the chest; the hands' slow average
  place leans him and leads his eyes; breath, sway and blinks run by themselves.
- `tabletTouches(player, how)` lists what will be played, for tests and for other effects.

### Drums (`Film/Performance/Drums.h`, stage `performance/drums`)

```cpp
auto seated = seatAtDrums(drummer, kit, kitPlace);   // kitPlace: the kit's root in the stage
auto played = playDrums(drummer, kit, kitPlace, seated, filmTime, {}, stage);
applyFigurePose(stage, drummer, played);
placeDrumSticks(stage, drummer, played, sticks);     // sticks without a parent
```
Sticks under nodes of the stage's (`held.rightStickHold` in the live room): place those nodes at
`drumStickIn(drummer, played, side)` instead.

- **What he plays** is a `DrumScore`, worked out from the song and the options at each call. With
  `{}` it is `filmDrumming()`: what each shot shows, by film time, so takes that see him at the
  same moment agree. Outside of those passages he grooves on the hi-hat.
- **Feet**: every `Kick` onset. The right foot plays them; in runs of four and more sixteenths the
  left one comes over from the hi-hat's pedal and takes every other one. Otherwise it closes the
  hi-hat on the accents whenever the right hand is elsewhere, and at `hatSnaps`.
- **Hands**, per `DrumPassage` (`from`, `to`, `hardness`): `Groove` (left: `Snare` onsets; right:
  `Cymbals` onsets `spacing` apart on `timekeeper`; bursts of snare onsets are shared, round the
  toms from five on; `leftRests`, `rightJoinsSnare`), `Roll` (every sixteenth, hands in turn, the
  right one first, over the drums of `round`), `Taps`, `Rest`.
- **Moments**: `hits` (one stroke of one hand), `raises` (a stick held up), `looks`, `faces`.
- **A cymbal of its own**: `loneCymbal` is the placement the take gives the ride. He may stand;
  the feet stay as posed. `hands`, `feet` = false leave that part alone.
- Each stroke lands at its onset on the kit's strike anchor. Around it: rise, strike, rebound,
  hover. The wrist starts down before the tip, part of the lift is the fingers' (`rock`, which
  `drumStickIn` reads back from the ring finger), hits swing the cymbals, and a target that has
  swung is hit where it is. The torso leans and turns to what is played, more when out of reach:
  `reachLean` (0 to 1) limits that where his head would come into the picture.

### Vocals (`Vocals.h`)

`sing(player, base, filmTime, how)` gives the singer's whole pose; apply it with `applyFigurePose`,
and put hands that hold something back afterwards. Also `isSinging(t)`, `sungPhrases()`,
`singingPower(t)`, `sungMouth(t, song)`. Gallery `performance/vocals`, takes `-front -profile -mouth
-below -wide`.

- **The score.** The mouth is not guessed from the mix: `phrases` in `Vocals.cpp` holds one letter
  for the original's mouth every 0.12 s (every third frame), read off the picture in every shot he
  is in. The legend is above it. To correct a mouth, change its letter: key = time / 0.12. `?` is
  sung but unseen, made from the `Voice` band's onsets and energy. Outside the table he is silent.
- `Voice` energy only varies how far a sung mouth opens; `Snare` onsets give the nods. The slower
  things (brows, lids, chin, chest, breath) follow `singingPower`, the score averaged over 0.2 s.
- **Strain.** The letters `X`, `G` and `A` put `Expression::Strain` on the face, by `screamOf`. A
  scream that lasts (136.6 to 144.6 s) also trembles: `tremorAt` shakes head and jaw at 5 to 9 Hz,
  surges slowly and drops the jaw past 1. Do not raise `X` itself: from shut lips it would jump. Short shouts do not. `intensity` scales the face's part, `movement` the head's.
- **Mouth place.** `how.mouth` is where the lips stay, `mouthFreedom` how far they stray (metres).
  The trunk leans and the pelvis shifts for it, the feet stay. Stand him so that the base pose's
  mouth is within about 5 cm of it: `pointsOf(player, base).mouth`.
- `how.manner`: `look` (a stage point: the camera's eye for a stare into the lens), `chinUp tilt turn
  lean` in degrees, `frown stare smile eyesShut`, `gesture` (`OpenHands ArmsWide Fists RaisedPalm`,
  one side or both). `how.moments` add another manner between two film times.
- `intensity` scales mouth and face, `movement` head and body. `blinkEvery = 0` and `blinks` for a
  stare with one blink. `isWaiting` for a panel that shows him listening while another one sings.
