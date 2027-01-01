#pragma once

#include "Film/Performance/TracedGuitar.h"

#include <span>
#include <vector>

// The song's guitar notes as they were heard in the recording, and a way to play
// them: solveFrets() finds a string, a fret and a finger for each, guitarTrace()
// turns that into what the hands do, for GuitarPlaying::trace. The same input
// always gives the same result.
//
//   static const auto trace = guitarTrace(
//       solveFrets(songGuitarNotes(5.8, 11.9), {.hints = {{5.8, 6.f}}}));
//
// See docs/claude/performance.md.
namespace Avenger::Performance
{
struct HeardNote
{
    // Film seconds.
    double time = 0.0;
    double duration = 0.0;

    // MIDI: 60 is middle C, 40 the open low E.
    int pitch = 60;
};

// The notes that start from one film time to before another. Only where the
// recording could be read well: 5.8 to 20, 90 to 105, 110 to 115, 119 to 130 and
// 165 to 170 seconds.
std::vector<HeardNote> songGuitarNotes(double from, double to);

struct FrettedNote
{
    HeardNote note;

    // 1 is the high E, 6 the low one, as in a trace.
    int string = 1;
    int fret = 0;

    // 0 is the index finger, 3 the little one, -1 an open string.
    int finger = -1;

    // The hand's place: the fret under the index finger when it does not stretch.
    int position = 1;
};

// Where the footage has the hand from a time on, as FrettedNote::position.
struct SeenPosition
{
    double time = 0.0;
    float fret = 1.f;
};

struct FretWish
{
    // In order of time; the first also holds before it. Without any, only the
    // notes decide.
    std::vector<SeenPosition> hints;

    // How hard they pull. At 1, two frets away cost about as much as a stretch.
    float pull = 1.f;

    int frets = 22;
};

// The pitch of a string at a fret, in standard tuning.
int guitarPitch(int string, int fret);

// The easiest way through the notes, which come in order of time. Notes that
// start within 30 ms are a chord. Notes nothing can play are left out.
std::vector<FrettedNote> solveFrets(std::span<const HeardNote> notes, const FretWish& wish = {});

struct NotesHand
{
    // Of the thumb, from the hand's position.
    float thumbAhead = 0.7f;
    ThumbPlace thumb = ThumbPlace::Behind;

    // As in TracedHold and TracedPick.
    float alongNeck = 0.f;
    float towardsNeck = 0.5f;
    float open = 0.3f;
    PickGrip grip = PickGrip::LooseFist;

    // Seconds a finger is down before its note, at most: as early as this only
    // where the note before leaves the time.
    double early = 0.012;

    // Metres. All as in GuitarTrace.
    float stroke = 0.003f;
    Vec3 elbow {0.14f, -0.1f, -0.2f};
    Vec3 palmShift;
    float palmSteadiness = 0.12f;
};

// Fingers land just before their note and stay for it, the others wait over what
// they play next. The pick crosses the note's string at its start, down and up
// in turn, and down again after a rest. Needs at least one note.
GuitarTrace guitarTrace(std::span<const FrettedNote> notes, const NotesHand& hand = {});
} // namespace Avenger::Performance
