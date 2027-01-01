#include "Film/Performance/Keys.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <stdexcept>

namespace Avenger::Performance
{
namespace
{
using namespace Characters;
using Props::KeyboardControl;
using Props::KeyboardKey;
using Props::KeyboardParts;

constexpr auto sides = std::array {Side::Left, Side::Right};
constexpr auto digits = std::array {
    Finger::Thumb, Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

// Between white keys, in metres.
constexpr auto pitch = 0.0235f;

// Where the music has no grid of its own.
constexpr auto usualSixteenth = 0.14151;

// Sixteenths that share a kind of part, and that share a chord.
constexpr auto phraseLength = 16;
constexpr auto chordLength = 8;

// A finger reaches the bottom of a key in the first, and is off it again in the
// second.
constexpr auto strikeSeconds = 0.08;
constexpr auto releaseSeconds = 0.075;

constexpr auto longestHold = 4.0;
constexpr auto noNote = -1;

float smooth(double from, double to, double value)
{
    auto share = static_cast<float>(std::clamp((value - from) / (to - from), 0.0, 1.0));
    return share * share * (3.f - 2.f * share);
}

float lerp(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

Vec3 lerp(const Vec3& from, const Vec3& to, float amount)
{
    return from + (to - from) * amount;
}

// 0 to 1, always the same for the same numbers.
float chance(int number, int purpose)
{
    auto h = static_cast<std::uint32_t>(number) * 0x9e3779b1u
             ^ static_cast<std::uint32_t>(purpose) * 0x85ebca6bu;
    h = (h ^ (h >> 15)) * 0x2c1b3c6du;
    h = (h ^ (h >> 12)) * 0x297a2d39u;
    h ^= h >> 15;
    return static_cast<float>(h & 0xffffffu) / 16777216.f;
}

int floorDivide(int number, int by)
{
    return number >= 0 ? number / by : -((by - 1 - number) / by);
}

int positiveRest(int number, int by)
{
    return number - by * floorDivide(number, by);
}

float wave(double time, double period, double phase = 0.0)
{
    return static_cast<float>(
        std::sin(2.0 * std::numbers::pi * (time / period + phase)));
}

TRS inverseOf(const TRS& placement)
{
    auto back = placement.rotation.conjugate();
    return at(back * (placement.translation * -1.f), back);
}

Vec3 pointIn(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * point;
}

// ---------------------------------------------------------------------------
// The music.

struct Accent
{
    double time = 0.0;
    float strength = 0.f;
};

// The song on an endless grid of sixteenths.
class Beat
{
public:
    explicit Beat(const SongMap& songToUse)
        : song(songToUse)
    {
        if (song.getSixteenthDuration() > 0.0)
        {
            step = song.getSixteenthDuration();
            origin = song.timeOfSixteenth(0.0);
        }
    }

    double timeOf(int sixteenth) const { return origin + sixteenth * step; }
    double positionAt(double time) const { return (time - origin) / step; }
    int sixteenthBefore(double time) const
    {
        return static_cast<int>(std::floor(positionAt(time)));
    }

    // What a keyboard could be striking on this sixteenth, at the time it is
    // really heard.
    Accent accentOn(int sixteenth) const
    {
        constexpr auto reach = 0.04;
        auto time = timeOf(sixteenth);
        auto best = Accent {time, 0.f};

        for (auto [band, weight]: {std::pair {SongBand::Full, 1.f},
                                   std::pair {SongBand::Wide, 0.95f},
                                   std::pair {SongBand::Guitar, 0.9f}})
            for (auto from = time - reach;;)
            {
                auto onset = song.nextOnset(band, from);

                if (!onset || onset->time > time + reach)
                    break;

                if (onset->strength * weight > best.strength)
                    best = {onset->time, onset->strength * weight};

                from = onset->time;
            }

        return best;
    }

    bool isSounding(int sixteenth) const
    {
        auto time = timeOf(sixteenth);
        return song.energy(SongBand::Full, time + 0.05) > 0.05f
               || song.energy(SongBand::Full, time + 0.12) > 0.05f;
    }

    // Onsets per second of what may be keys.
    float activity(double time, double window) const
    {
        return 0.5f
               * (song.activity(SongBand::Wide, time, window)
                  + song.activity(SongBand::Guitar, time, window));
    }

    // Steady loudness for the body.
    float level(double time) const
    {
        auto sum = 0.f;

        for (auto offset = -4; offset <= 4; ++offset)
            sum += song.energy(SongBand::Full, time + 0.15 * offset);

        return std::clamp(sum / 9.f * 1.6f, 0.f, 1.f);
    }

    // Comes up into every strong hit and dies away after it.
    float weight(double time) const
    {
        auto sum = 0.f;

        for (auto from = time - 0.5;;)
        {
            auto onset = song.nextOnset(SongBand::Full, from, 0.45f);

            if (!onset || onset->time > time + 0.16)
                break;

            auto since = time - onset->time;
            sum += onset->strength * smooth(-0.15, 0.0, since)
                   * (1.f - smooth(0.02, 0.45, since));
            from = onset->time;
        }

        return sum / (1.f + 0.6f * sum);
    }

    const SongMap& song;

private:
    double step = usualSixteenth;
    double origin = 0.0;
};

// ---------------------------------------------------------------------------
// The keys, by white key.

class KeyMap
{
public:
    explicit KeyMap(const KeyboardParts& keyboardToUse)
        : keyboard(keyboardToUse)
    {
        for (const auto& key: keyboard.keys)
            if (!key.isBlack)
                ++count;
            else if (!black)
                black = &key;

        for (const auto& key: keyboard.keys)
            if (!key.isBlack)
            {
                white = &key;
                break;
            }
    }

    // Playable ones; the outer keys stay in reach of a whole hand.
    int last() const { return count - 1; }

    // Across the keyboard's root space, where the treble is at -X.
    float xOf(float whiteKey) const { return white->fingertip.x - pitch * whiteKey; }

    int noteOf(int whiteKey) const
    {
        constexpr auto steps = std::array {0, 2, 4, 5, 7, 9, 11};
        auto first = white->note;
        auto degree = 0;

        while (degree < 6 && steps[static_cast<std::size_t>(degree)] < first % 12)
            ++degree;

        auto all = degree + whiteKey;
        return first - first % 12 + 12 * floorDivide(all, 7)
               + steps[static_cast<std::size_t>(positiveRest(all, 7))];
    }

    const KeyboardParts& keyboard;
    const KeyboardKey* white = nullptr;
    const KeyboardKey* black = nullptr;

private:
    int count = 0;
};

// The part is in C minor, so that the long fingers often have a black key: E, A
// and B are flat. Some chords have the B of the major chord on G.
int alteredNote(int note, float colour)
{
    auto pitchClass = note % 12;

    if (pitchClass == 4 || pitchClass == 9 || (pitchClass == 11 && colour < 0.8f))
        return note - 1;

    return note;
}

bool isBlackNote(int note)
{
    constexpr auto black = std::array {
        false, true, false, true, false, false, true, false, true, false, true, false};
    return black[static_cast<std::size_t>(positiveRest(note, 12))];
}

// ---------------------------------------------------------------------------
// What one hand plays.

// All five fingers over their keys, and those that go down.
struct Grasp
{
    // In white keys, thumb first.
    PerFinger<float> over {};
    PerFinger<int> notes {noNote, noNote, noNote, noNote, noNote};

    // Of a sixth: the thumb then needs the hand near, and deep in the keys.
    float stretch() const
    {
        return std::clamp(std::abs(over[4] - over[0]) - 4.f, 0.f, 1.f);
    }
};

struct Stroke
{
    double time = 0.0;
    float strength = 0.f;
    bool isShort = false;
    Grasp grasp;
    PerFinger<double> release {};
};

// Of the five fingers of a right hand, from the thumb: over which white keys, and
// which of them play the chord.
struct ChordShape
{
    PerFinger<float> over;
    PerFinger<bool> plays;

    int span() const { return static_cast<int>(over[4]); }
};

constexpr auto triad =
    ChordShape {{0.f, 1.f, 2.f, 3.f, 4.f}, {true, false, true, false, true}};
constexpr auto openTriad =
    ChordShape {{0.f, 1.7f, 3.f, 4.f, 5.f}, {true, false, true, false, true}};
constexpr auto firstInversion =
    ChordShape {{0.f, 2.f, 3.f, 4.f, 5.f}, {true, true, false, false, true}};
constexpr auto fourNotes =
    ChordShape {{0.f, 2.f, 3.f, 4.f, 5.f}, {true, true, false, true, true}};

constexpr auto crossedChord =
    ChordShape {{0.f, 1.f, 2.f, 3.f, 4.f}, {false, true, true, false, true}};

class HandScore
{
public:
    HandScore(const KeyMap& keysToUse,
              const Beat& beatToUse,
              const KeysPlaying& howToUse,
              Side sideToUse)
        : keys(keysToUse)
        , beat(beatToUse)
        , how(howToUse)
        , side(sideToUse)
    {
    }

    // At least the last few before the time and all in the next two seconds, with
    // their releases.
    std::vector<Stroke> strokesAround(double time) const
    {
        return strokesBetween(time, time + 2.0, 5);
    }

    std::vector<Stroke> strokesBetween(double from, double to, int before) const
    {
        auto strokes = std::vector<Stroke> {};
        auto first = beat.sixteenthBefore(from) + 1;
        auto start = beat.sixteenthBefore(0.0);

        for (auto n = first; n >= start && before > 0; --n)
            if (auto stroke = strokeOn(n))
            {
                before -= stroke->time <= from ? 1 : 0;
                strokes.push_back(*stroke);
            }

        std::reverse(strokes.begin(), strokes.end());

        for (auto n = first + 1; n <= beat.sixteenthBefore(to) + 1; ++n)
            if (auto stroke = strokeOn(n))
                strokes.push_back(*stroke);

        for (std::size_t i = 0; i < strokes.size(); ++i)
            setReleases(strokes[i],
                        i + 1 < strokes.size() ? &strokes[i + 1] : nullptr);

        return strokes;
    }

    // Before anything is played.
    Grasp home() const { return chord(0, partAt(0.0).keys, false); }

    // In white keys, where the middle finger is when the hand lies relaxed.
    float centreOf(const Grasp& grasp) const
    {
        auto sum = 0.f;
        auto weights = 0.f;

        for (auto finger: digits)
        {
            auto i = static_cast<std::size_t>(finger);
            auto weight = finger == Finger::Thumb ? 0.5f + 3.5f * grasp.stretch() : 1.f;
            sum += weight * (grasp.over[i] - placeInHand(i));
            weights += weight;
        }

        return sum / weights;
    }

    // Of a finger of the relaxed hand, in white keys from the middle one.
    float placeInHand(std::size_t finger) const
    {
        return upwards() * (static_cast<float>(finger) - 2.f);
    }

private:
    // White keys from finger to finger: a right thumb is on the lowest.
    float upwards() const { return side == Side::Right ? 1.f : -1.f; }

    const HandPart& partAt(double time) const { return partOf(side, time); }

    const HandPart& partOf(Side which, double time) const
    {
        const auto* part = which == Side::Left ? &how.left : &how.right;

        for (const auto& passage: how.passages)
        {
            const auto& other = which == Side::Left ? passage.left : passage.right;

            if (other && time >= passage.from && time < passage.to)
                part = &*other;
        }

        return *part;
    }

    bool isAway(double time) const
    {
        for (const auto& moment: how.handMoments)
            if (moment.side == side && time > moment.from - 0.02
                && time < moment.to - 0.02)
                return true;

        return false;
    }

    int seed(int purpose) const
    {
        return purpose + 100 * how.variation + (side == Side::Left ? 50 : 0);
    }

    KeysPart kindOf(int phrase, const HandPart& part) const
    {
        if (part.part != KeysPart::Auto)
            return part.part;

        auto middle = beat.timeOf(phrase * phraseLength + phraseLength / 2);
        auto busy = beat.activity(middle, 2.2) * how.density;
        auto luck = chance(phrase, seed(1));

        if (side == Side::Left)
            return busy > 4.2f && luck < 0.35f ? KeysPart::BrokenChords
                                               : KeysPart::Chords;

        if (busy > 4.2f)
            return luck < 0.55f ? KeysPart::Runs : KeysPart::BrokenChords;

        return busy > 3.f && luck < 0.6f ? KeysPart::BrokenChords : KeysPart::Chords;
    }

    KeyRange rangeOn(int n, const HandPart& part) const
    {
        if (part.leapTo && positiveRest(floorDivide(n, std::max(part.leapEvery, 1)), 2) == 1)
            return *part.leapTo;

        return part.keys;
    }

    std::optional<Stroke> strokeOn(int n) const
    {
        auto time = beat.timeOf(n);
        const auto& part = partAt(time);

        if (!part.strikes.empty())
            return strokeAsTold(n, part);

        if (isAway(time) || !beat.isSounding(n))
            return {};

        auto range = rangeOn(n, part);
        auto accent = beat.accentOn(n);

        switch (kindOf(floorDivide(n, phraseLength), part))
        {
            case KeysPart::Still:
                if (positiveRest(n, phraseLength) != 0)
                    return {};

                return Stroke {.time = time, .grasp = chord(n, range, false)};

            case KeysPart::Runs:
                if (positiveRest(n, 2) == 1 && beat.activity(time, 0.8) * how.density < 2.4f)
                    return {};

                return Stroke {.time = accent.time,
                               .strength = 0.3f + 0.4f * accent.strength,
                               .grasp = run(n, range)};

            case KeysPart::BrokenChords:
                if (positiveRest(n, 2) == 1 && accent.strength * how.density < 0.2f)
                    return {};

                return Stroke {.time = accent.time,
                               .strength = 0.35f + 0.45f * accent.strength,
                               .grasp = brokenChord(n, range)};

            default:
                break;
        }

        auto isHeld = part.part == KeysPart::HeldChords;

        if (!isChordStruck(n, accent, isHeld))
            return {};

        return Stroke {.time = accent.time,
                       .strength = 0.45f + 0.55f * accent.strength,
                       .isShort = !isHeld && accent.strength > 0.6f
                                  && chance(n, seed(2)) < 0.3f,
                       .grasp = chord(n, range, true)};
    }

    std::optional<Stroke> strokeAsTold(int n, const HandPart& part) const
    {
        for (auto time: part.strikes)
            if (beat.sixteenthBefore(time + 0.5 * (beat.timeOf(1) - beat.timeOf(0))) == n)
                return Stroke {.time = time,
                               .strength = 0.8f,
                               .grasp = chord(n, rangeOn(n, part), true)};

        return {};
    }

    // The strongest among its neighbours, so that a hand has the time to rise.
    bool isChordStruck(int n, const Accent& accent, bool isHeld) const
    {
        auto isNew = positiveRest(n, isHeld ? phraseLength : chordLength) == 0;
        auto least = (isHeld ? 0.9f : 0.42f) / std::max(how.density, 0.1f);

        if (!isNew && accent.strength < least)
            return false;

        // Off in good time for a leap.
        const auto& part = partAt(beat.timeOf(n));

        if (rangeOn(n, part).first != rangeOn(n + 1, part).first)
            return false;

        auto worth = [&](int sixteenth, float strength)
        {
            auto onPulse = positiveRest(sixteenth, chordLength) == 0   ? 0.35f
                           : positiveRest(sixteenth, 4) == 0 ? 0.12f
                                                                       : 0.f;
            return strength + onPulse;
        };

        auto own = worth(n, accent.strength);
        return own > worth(n - 1, beat.accentOn(n - 1).strength)
               && own >= worth(n + 1, beat.accentOn(n + 1).strength);
    }

    // Beyond the other hand, turned so far that the thumb is off the keys.
    bool isCrossed(int n, const KeyRange& range) const
    {
        auto otherSide = side == Side::Left ? Side::Right : Side::Left;
        auto other = rangeOn(n, partOf(otherSide, beat.timeOf(n)));
        auto beyond = range.first + range.last - other.first - other.last;
        return beyond * upwards() < -4.f;
    }

    // The lowest white key, moved until the thumb is not on a black one.
    int withThumbOnWhite(int lowest, int span, float colour) const
    {
        auto toThumb = side == Side::Right ? 0 : span;
        auto step = lowest > 1 ? -1 : 1;

        while (isBlackNote(alteredNote(keys.noteOf(lowest + toThumb), colour)))
            lowest += step;

        return lowest;
    }

    Grasp chord(int n, const KeyRange& range, bool plays) const
    {
        auto change = floorDivide(n, chordLength);
        auto width = range.last - range.first;
        auto luck = chance(change, seed(3));
        auto shape = triad;

        // No octaves: the hands of the figures are too small for them.
        if (width > 4.5f && luck > 0.25f)
            shape = luck < 0.5f ? openTriad : luck < 0.75f ? firstInversion : fourNotes;

        if (isCrossed(n, range))
            shape = crossedChord;

        auto slack = width - static_cast<float>(shape.span());
        auto first = slack > 0.f ? range.first + slack * chance(change, seed(4))
                                 : range.first + 0.5f * slack;
        auto lowest = std::clamp(
            static_cast<int>(std::lround(first)), 0, keys.last() - shape.span());
        auto colour = chance(change, 5 + 100 * how.variation);
        lowest = withThumbOnWhite(lowest, shape.span(), colour);

        auto grasp = Grasp {};

        for (auto finger: digits)
        {
            auto i = static_cast<std::size_t>(finger);
            auto from = static_cast<float>(lowest);
            grasp.over[i] = side == Side::Right
                                ? from + shape.over[i]
                                : from + static_cast<float>(shape.span()) - shape.over[i];

            if (plays && shape.plays[i])
                grasp.notes[i] = alteredNote(
                    keys.noteOf(static_cast<int>(std::lround(grasp.over[i]))), colour);
        }

        return grasp;
    }

    Grasp brokenChord(int n, const KeyRange& range) const
    {
        // Bits from the thumb up, among the fingers that hold a key.
        constexpr auto figures = std::array<std::array<int, 8>, 5> {
            {{1, 4, 2, 4, 1, 4, 2, 4},
             {1, 2, 4, 2, 1, 2, 4, 2},
             {4, 2, 1, 2, 4, 2, 1, 2},
             {1, 6, 1, 6, 1, 2, 4, 2},
             {5, 2, 4, 2, 5, 2, 1, 2}}};
        auto phrase = floorDivide(n, phraseLength);
        auto which = static_cast<std::size_t>(chance(phrase, seed(6)) * 4.999f);
        auto now = figures[which][static_cast<std::size_t>(positiveRest(n, 8))];
        auto grasp = chord(n, range, true);
        auto held = 0;

        for (auto finger: digits)
        {
            auto i = static_cast<std::size_t>(finger);

            if (grasp.notes[i] == noNote)
                continue;

            // A fourth note goes with the third.
            auto bit = 1 << std::min(held++, 2);

            if ((now & bit) == 0)
                grasp.notes[i] = noNote;
        }

        return grasp;
    }

    // Of the scale's fingering, 0 is the thumb.
    int scaleFinger(int whiteKey) const
    {
        // From C to B flat, as in E flat major.
        constexpr auto right = std::array {0, 1, 2, 0, 1, 2, 3};
        constexpr auto left = std::array {1, 0, 2, 1, 0, 3, 2};
        constexpr auto steps = std::array {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 6, 6};
        auto note = positiveRest(keys.noteOf(whiteKey), 12);
        auto degree = static_cast<std::size_t>(steps[static_cast<std::size_t>(note)]);
        return side == Side::Right ? right[degree] : left[degree];
    }

    struct RunStep
    {
        int whiteKey = 0;
        int finger = 0;
    };

    RunStep runStep(int n, const KeyRange& range) const
    {
        auto lowest = std::max(static_cast<int>(std::lround(range.first)), 0);
        auto highest = std::min(static_cast<int>(std::lround(range.last)), keys.last());

        if (highest - lowest < 5)
        {
            // Five fingers on five keys.
            constexpr auto figures = std::array<std::array<int, 8>, 3> {
                {{0, 1, 2, 3, 4, 3, 2, 1}, {0, 2, 1, 3, 2, 4, 3, 1}, {4, 2, 3, 1, 2, 0, 1, 3}}};
            auto phrase = floorDivide(n, phraseLength);
            auto which = static_cast<std::size_t>(chance(phrase, seed(7)) * 2.999f);
            auto step = figures[which][static_cast<std::size_t>(positiveRest(n, 8))];
            lowest = withThumbOnWhite(
                std::clamp((lowest + highest - 4) / 2, 0, keys.last() - 4), 4, 0.f);
            return {lowest + step, side == Side::Right ? step : 4 - step};
        }

        auto width = highest - lowest;
        auto along = positiveRest(n, 2 * width);
        auto step = along <= width ? along : 2 * width - along;
        auto key = lowest + step;
        auto finger = scaleFinger(key);

        // No thumb under for the note the run turns on.
        auto isOuterEnd = side == Side::Right ? step == width : step == 0;

        if (isOuterEnd && finger == 0)
            finger = scaleFinger(key - static_cast<int>(upwards())) + 1;

        return {key, finger};
    }

    Grasp run(int n, const KeyRange& range) const
    {
        auto now = runStep(n, range);
        auto next = runStep(n + 1, range);
        auto grasp = Grasp {};

        for (auto finger: digits)
        {
            auto i = static_cast<std::size_t>(finger);
            grasp.over[i] = static_cast<float>(now.whiteKey)
                            + upwards() * static_cast<float>(int(i) - now.finger);
        }

        // On its way under the hand while the others still play.
        auto isUnderNext = next.finger == 0 && now.finger > 0
                           && static_cast<float>(next.whiteKey - now.whiteKey) * upwards()
                                  > 0.f;

        if (isUnderNext)
            grasp.over[0] = static_cast<float>(now.whiteKey) + 0.2f * upwards();

        grasp.notes[static_cast<std::size_t>(now.finger)] =
            alteredNote(keys.noteOf(now.whiteKey), 0.f);
        return grasp;
    }

    void setReleases(Stroke& stroke, const Stroke* next) const
    {
        auto end = stroke.time + (stroke.isShort ? 0.16 : longestHold);
        auto untilNext = next ? next->time - stroke.time : longestHold;

        for (auto n = beat.sixteenthBefore(stroke.time) + 2;
             beat.timeOf(n) < stroke.time + std::min(untilNext, longestHold);
             ++n)
            if (!beat.isSounding(n))
            {
                end = std::min(end, beat.timeOf(n));
                break;
            }

        for (const auto& moment: how.handMoments)
            if (moment.side == side && moment.from > stroke.time - 0.02)
                end = std::min(end, moment.from);

        for (auto finger: digits)
        {
            auto i = static_cast<std::size_t>(finger);
            stroke.release[i] = end;

            if (!next)
                continue;

            auto isNeeded = next->grasp.notes[i] != noNote;
            auto far = pitch * std::abs(next->grasp.over[i] - stroke.grasp.over[i]);
            auto early = isNeeded || far > 0.08f
                             ? std::min(0.1 + 0.7 * far, 0.55 * untilNext)
                             : 0.012;
            stroke.release[i] = std::min(end, next->time - early);
        }

        for (auto& release: stroke.release)
            release = std::max(release, stroke.time + 0.03);
    }

    const KeyMap& keys;
    const Beat& beat;
    const KeysPlaying& how;
    Side side;
};

// ---------------------------------------------------------------------------
// How it moves.

struct FingerState
{
    // Across the keyboard's root space, and 1 over a black key.
    float x = 0.f;
    float black = 0.f;

    // 1 for a finger that has a key to play, 0 for one that only goes along.
    float plays = 0.f;

    // Over its key, in metres, when it is not going down.
    float height = 0.f;

    // Of the way to the key's bottom.
    float down = 0.f;
    int note = noNote;
};

struct HandState
{
    PerFinger<FingerState> fingers;

    // Where the middle finger lies in a relaxed hand.
    float x = 0.f;
    float black = 0.f;
    float stretch = 0.f;
    float lift = 0.f;

    // 1 is long off the keys.
    float rest = 0.f;

    // How the wrist stands over the fingers, in degrees.
    float wrist = 0.f;
    float hold = 0.f;
};

const KeysTrace& traceOf(const KeysPlaying& how, Side side)
{
    return side == Side::Left ? how.leftTrace : how.rightTrace;
}

HandState stateOf(const TracedKeysPose& traced)
{
    auto state = HandState {};
    state.x = traced.tips[static_cast<std::size_t>(Finger::Middle)].contact.x;

    for (std::size_t i = 0; i < traced.tips.size(); ++i)
    {
        const auto& tip = traced.tips[i];
        state.fingers[i] = {.x = tip.contact.x, .down = tip.down, .note = tip.note};
        state.hold = std::max(state.hold, tip.down);
    }

    return state;
}

double secondsFor(float metres)
{
    return 0.13 + 0.9 * metres;
}

HandState stateOf(const HandScore& score,
                  const KeyMap& keys,
                  const KeysPlaying& how,
                  double time)
{
    auto strokes = score.strokesAround(time);
    auto state = HandState {};
    auto grasp = strokes.empty() ? score.home() : strokes.front().grasp;
    auto isFromHome = !strokes.empty() && strokes.front().time > time;

    if (isFromHome)
        grasp = score.home();

    auto blacknessOf = [](const Grasp& of)
    {
        auto sum = 0.f;

        for (auto note: of.notes)
            sum += note != noNote && isBlackNote(note) ? 0.4f : 0.f;

        return std::min(sum, 1.f);
    };

    auto xOf = [&](const Grasp& of, std::size_t i)
    {
        const auto* key = of.notes[i] != noNote ? keys.keyboard.findKey(of.notes[i]) : nullptr;
        return key ? key->fingertip.x : keys.xOf(of.over[i]);
    };

    for (std::size_t i = 0; i < 5; ++i)
    {
        state.fingers[i].x = xOf(grasp, i);
        state.fingers[i].black =
            grasp.notes[i] != noNote && isBlackNote(grasp.notes[i]) ? 1.f : 0.f;
        state.fingers[i].plays = grasp.notes[i] != noNote ? 1.f : 0.f;
    }

    state.x = keys.xOf(score.centreOf(grasp));
    state.black = blacknessOf(grasp);
    state.stretch = grasp.stretch();

    auto arc = 0.f;
    auto rise = 0.f;
    auto wristDrop = 0.f;
    auto lastRelease = -1000.0;
    auto nextStroke = time + 1000.0;

    for (std::size_t k = 0; k < strokes.size(); ++k)
    {
        const auto& stroke = strokes[k];
        const auto* before = k > 0 ? &strokes[k - 1] : nullptr;
        auto gap = before ? stroke.time - before->time : 1000.0;
        auto isMoving = k > 0 || isFromHome;

        // The whole hand.
        if (isMoving)
        {
            const auto& from = before ? before->grasp : grasp;
            auto oldX = keys.xOf(score.centreOf(from));
            auto newX = keys.xOf(score.centreOf(stroke.grasp));
            auto far = std::abs(newX - oldX);
            auto arrive = stroke.time - 0.03;
            auto leave = arrive - secondsFor(far) - 0.05;

            if (before)
            {
                auto free = *std::max_element(before->release.begin(), before->release.end());
                leave = std::max(leave,
                                 far > 0.08f ? free : before->time + 0.25 * gap);
                leave = std::min(leave, arrive - 0.07);
            }

            auto share = smooth(leave, arrive, time);
            state.x = lerp(state.x, newX, share);
            state.black = lerp(state.black, blacknessOf(stroke.grasp), share);
            state.stretch = lerp(state.stretch, stroke.grasp.stretch(), share);
            arc += 4.f * share * (1.f - share)
                   * (0.012f * std::min(far / 0.06f, 1.f) + 0.14f * far);
        }

        auto softness = std::min(1.f, static_cast<float>(gap / 0.27));

        for (std::size_t i = 0; i < 5; ++i)
        {
            auto& finger = state.fingers[i];
            auto strikes = stroke.grasp.notes[i] != noNote;
            auto newX = xOf(stroke.grasp, i);

            if (isMoving)
            {
                auto oldX = before ? xOf(before->grasp, i) : finger.x;
                auto free = before ? before->time + 0.02 : -1000.0;

                if (before && before->grasp.notes[i] != noNote)
                    free = before->release[i] + 0.02;

                auto arrive = strikes ? stroke.time - (gap > 0.2 ? 0.06 : 0.035)
                                      : std::max(stroke.time + 0.03, free + 0.09);
                auto leave = std::max(free, arrive - secondsFor(std::abs(newX - oldX)));
                leave = std::min(leave, arrive - 0.05);
                auto share = smooth(leave, arrive, time);
                finger.x = lerp(finger.x, newX, share);
                finger.plays = lerp(finger.plays, strikes ? 1.f : 0.f, share);
                finger.black = lerp(
                    finger.black,
                    strikes && isBlackNote(stroke.grasp.notes[i]) ? 1.f : 0.f,
                    share);
            }

            if (!strikes)
                continue;

            auto since = time - stroke.time;
            auto down = smooth(-strikeSeconds, 0.0, since)
                        * (1.f - smooth(0.0, releaseSeconds, time - stroke.release[i]));

            if (down > finger.down)
            {
                finger.down = down;
                finger.note = stroke.grasp.notes[i];
            }

            finger.height += (0.002f + 0.008f * stroke.strength * softness) * how.force
                             * smooth(-0.21, -0.08, since) * (1.f - smooth(0.0, 0.14, since));
        }

        auto plays = std::ranges::any_of(stroke.grasp.notes,
                                         [](int note) { return note != noNote; });

        if (!plays)
            continue;

        auto since = time - stroke.time;
        auto power = stroke.strength * softness * how.force;
        rise += 0.026f * power * softness * smooth(-0.24, -0.08, since)
                * (1.f - smooth(-0.07, 0.0, since));
        wristDrop += power * smooth(-0.05, 0.03, since) * (1.f - smooth(0.03, 0.3, since));

        if (stroke.time <= time)
            lastRelease =
                *std::max_element(stroke.release.begin(), stroke.release.end());
        else
            nextStroke = std::min(nextStroke, stroke.time);
    }

    for (auto& finger: state.fingers)
        state.hold = std::max(state.hold, finger.down);

    // No finger is left behind, or runs ahead, while the hand jumps.
    for (std::size_t i = 0; i < 5; ++i)
    {
        auto& finger = state.fingers[i];
        auto middle = state.x - pitch * score.placeInHand(i);
        auto off = finger.x - middle;
        auto beyond = std::max(std::abs(off) - 0.038f, 0.f);

        if (i == 0)
            beyond = std::max(std::abs(off) - 0.055f, 0.f);

        auto held = beyond - 0.012f * (1.f - std::exp(-beyond / 0.012f));
        finger.x -= std::copysign(held, off) * (1.f - finger.down);
    }

    state.rest = smooth(0.12, 0.7, time - lastRelease) * smooth(0.12, 0.6, nextStroke - time);
    auto free = 1.f - state.hold;
    state.lift = free * (arc + rise + 0.035f * state.rest) - 0.003f * std::min(wristDrop, 1.f);

    // Resting fingers breathe with the hand, each a little on its own.
    for (std::size_t i = 0; i < 5; ++i)
        state.fingers[i].height +=
            0.0045f + std::max(state.lift, 0.f)
            + 0.0015f * wave(time, 1.7 + 0.23 * static_cast<double>(i), 0.2 * static_cast<double>(i));

    state.wrist = 5.f + 4.f * wave(time, 2.27)
                  + 11.f * (1.f - std::exp(-30.f * std::max(state.lift, 0.f)))
                  - 6.f * std::min(wristDrop, 1.2f);
    return state;
}

// ---------------------------------------------------------------------------
// The figure.

float amountOf(double from, double to, double ease, double time)
{
    ease = std::max(std::min(ease, 0.5 * (to - from)), 0.001);
    return smooth(from, from + ease, time) * (1.f - smooth(to - ease, to, time));
}

struct ArmPose
{
    TRS wrist;
    HandPose hand;
    float elbowRaise = 0.f;
};

class Player
{
public:
    Player(const FigureParts& figureToUse,
           const KeyMap& keysToUse,
           const TRS& keyboardPlaceToUse,
           const KeysPlaying& howToUse,
           const Beat& beatToUse,
           double timeToUse,
           StagePose& stageToUse)
        : figure(figureToUse)
        , keys(keysToUse)
        , keyboardPlace(keyboardPlaceToUse)
        , how(howToUse)
        , beat(beatToUse)
        , time(timeToUse)
        , stage(stageToUse)
        , level(beatToUse.level(timeToUse))
        , weight(beatToUse.weight(timeToUse))
    {
        for (auto side: sides)
        {
            auto i = static_cast<std::size_t>(side);

            if (const auto& trace = traceOf(how, side); !trace.empty())
            {
                traces[i] = tracedAt(trace, keys.keyboard, time);
                states[i] = stateOf(*traces[i]);
            }
            else
                states[i] = stateOf({keys, beat, how, side}, keys, how, time);
        }
    }

    FigurePose play(const FigurePose& base)
    {
        auto pose = base;
        moveHips(pose);
        auto upright = moveTorso(pose);
        auto lowered = upright - moveHead(pose);

        if (how.posture == KeysPosture::Standing)
            standTall(pose, base, std::max(lowered, 0.f));

        moveFace(pose);

        auto free = pose;

        for (auto side: sides)
            playWith(side, free, pose);

        moveFoot(pose);
        return pose;
    }

private:
    const HandState& state(Side side) const
    {
        return states[static_cast<std::size_t>(side)];
    }

    // The hips sway over the feet, up and down round the height of the base pose.
    // standTall() then puts the feet back.
    void moveHips(FigurePose& pose) const
    {
        if (how.posture != KeysPosture::Standing || how.bodyMotion <= 0.f)
            return;

        auto quarter = beat.positionAt(time) / 4.0;
        auto much = how.bodyMotion * (0.25f + 0.75f * level);
        pose.body.pelvis = pose.body.pelvis
                           + Vec3 {0.022f * wave(quarter, 4.0),
                                   0.003f - 0.006f * weight
                                       - 0.004f * wave(quarter, 1.0, 0.25),
                                   0.01f * wave(quarter, 2.0, 0.1)}
                                 * much;
    }

    float eyeHeight(const FigurePose& pose) const
    {
        auto points = pointsOf(figure, pose);
        return 0.5f * (points.eyes[0].y + points.eyes[1].y);
    }

    // Lifts the hips, and puts the feet back where they are in `base`. Where the
    // legs are too short for it he stands on the balls of his feet.
    void standTall(FigurePose& pose, const FigurePose& base, float lift) const
    {
        const auto& skeleton = figure.body.skeleton;
        pose.body.pelvis.y += lift;

        auto joints = placementsOf(skeleton, pose.body);
        auto stood = placementsOf(skeleton, base.body);
        auto ball = Vec3 {0.f, 0.f, 0.12f * skeleton.scale};

        for (auto side: sides)
        {
            const auto& foot = stood[indexOf(on(side, Joint::LeftFoot))];
            const auto& hip = joints[indexOf(on(side, Joint::LeftThigh))];
            auto tooFar = length(hip.translation - foot.translation)
                          - 0.998f * (skeleton.thigh + skeleton.shin);
            auto rise = std::asin(std::clamp(tooFar / ball.z, 0.f, 0.6f));
            auto turn = foot.rotation * turnX(rise * 57.2958f);
            auto sole =
                foot.translation - foot.rotation * Vec3 {0.f, skeleton.ankleHeight, 0.f};
            placeFoot(skeleton,
                      pose.body,
                      side,
                      {.position = sole + foot.rotation * ball - turn * ball,
                       .rotation = turn});
        }
    }

    // Gives the height the eyes have without the rocking and the arms' reach, the
    // head as in the base pose.
    float moveTorso(FigurePose& pose) const
    {
        auto quarter = beat.positionAt(time) / 4.0;
        auto much = how.bodyMotion * (0.2f + 0.8f * level);
        auto rock = 1.f + 1.6f * how.headbang;
        auto middle = 0.5f * (state(Side::Left).x + state(Side::Right).x);

        auto rocking = 0.6f * wave(time, 3.9) * how.bodyMotion
                       + much * rock * (2.6f * weight + 1.3f * wave(quarter, 2.0, 0.25));
        auto forward = how.bend + rocking;
        auto left = std::clamp(middle * 16.f, -7.f, 7.f)
                    + much * rock * 1.7f * wave(quarter, 4.0, 0.1);
        auto twist = std::clamp(middle * 22.f, -10.f, 10.f)
                     + much * rock * 1.6f * wave(quarter, 8.0);

        for (const auto& moment: how.bodyMoments)
        {
            auto amount = amountOf(moment.from, moment.to, moment.ease, time);
            forward += moment.bend * amount;
            left += (moment.sideways + 6.f * moment.shake * wave(time, 0.9)) * amount;
        }

        auto steady = pose;
        leanTorso(steady.body, forward - rocking, left, twist);
        leanTorso(pose.body, forward, left, twist);

        // Bends as far as the arms need to be bent themselves.
        constexpr auto comfortable = 0.44f;
        auto toKeys = inverseOf(keyboardPlace);
        auto points = pointsOf(figure, pose);
        auto farthest = 0.f;

        for (auto side: sides)
        {
            auto shoulder =
                pointIn(toKeys, points.shoulderTops[static_cast<std::size_t>(side)]);
            auto to = Vec3 {state(side).x, keys.white->fingertip.y, keys.white->fingertip.z}
                      - shoulder;

            // Of the wrist, which stays behind the fingertips.
            to.z -= 0.12f;
            to.y += 0.05f;
            auto beyond = length(to) - comfortable;
            farthest += 0.5f * (beyond + std::sqrt(beyond * beyond + 0.0004f));
        }

        // On his knees the keys are too high to bend to. On his feet he is near
        // enough, and more would take him down to them.
        auto most = how.posture == KeysPosture::Seated ? 22.f : 6.f;
        leanTorso(pose.body, most * std::tanh(100.f * farthest / most));
        return eyeHeight(steady);
    }

    // On the hand that moves, but always near the middle of both.
    Vec3 handsInSight() const
    {
        const auto& left = state(Side::Left);
        const auto& right = state(Side::Right);
        auto share = 0.5f + 0.2f * wave(time, 5.3, 0.3);
        auto x = lerp(left.x, right.x, share);
        return pointIn(keyboardPlace,
                       {x, keys.white->fingertip.y + 0.03f, keys.white->fingertip.z});
    }

    // What the head may not bow, the eyes look down instead.
    void limitBow(FigurePose& pose) const
    {
        auto isStanding = how.posture == KeysPosture::Standing;

        if (!how.headBow && !isStanding)
            return;

        auto ahead = pose.body[Joint::Neck] * pose.body[Joint::Head] * Vec3 {0.f, 0.f, 1.f};
        auto bow = std::asin(std::clamp(-ahead.y, -1.f, 1.f)) * 57.2958f;
        auto beyond = bow - how.headBow.value_or(16.f);
        auto back = 0.5f * (beyond + std::sqrt(beyond * beyond + 4.f));
        pose.body[Joint::Neck] = pose.body[Joint::Neck] * turnX(-0.4f * back);
        pose.body[Joint::Head] = pose.body[Joint::Head] * turnX(-0.6f * back);
        pose.face.gaze.y = std::clamp(pose.face.gaze.y - back, -20.f, 20.f);
    }

    // Gives the height the eyes have before the nod.
    float moveHead(FigurePose& pose) const
    {
        auto point = handsInSight();
        auto chest = 0.12f;
        auto shake = 0.f;

        // Up now and then, over the panel, for about a second.
        constexpr auto window = 3.7;
        auto turn = static_cast<int>(std::floor(time / window));

        if (chance(turn, 11 + 100 * how.variation) < 0.38f * how.glances)
        {
            auto start = window * (turn + 0.1 + 0.4 * chance(turn, 12));
            auto away = pointIn(keyboardPlace,
                                {2.f * chance(turn, 13) - 1.f, 1.35f, 2.2f});
            point = lerp(point, away, 0.8f * amountOf(start, start + 1.15, 0.35, time));
        }

        for (const auto& moment: how.bodyMoments)
        {
            auto amount = amountOf(moment.from, moment.to, moment.ease, time);
            shake += moment.shake * amount;

            if (moment.look)
            {
                point = lerp(point, *moment.look, amount);
                chest = lerp(chest, moment.chest, amount);
            }
        }

        lookAt(figure, pose, point, {.chest = chest});
        limitBow(pose);
        auto height = eyeHeight(pose);

        auto quarter = beat.positionAt(time) / 4.0;
        auto much = how.bodyMotion * level;
        auto beatNod = 0.5f - 0.5f * wave(quarter, 1.0, 0.25);
        auto nod = much
                   * (7.f * weight * (1.f + 0.6f * how.headbang)
                      - (3.f + 20.f * how.headbang) * beatNod);
        auto roll = much * (1.5f + 5.f * how.headbang) * wave(quarter, 2.0, 0.2);
        auto yaw = 26.f * shake * wave(time, 0.45);
        auto extra = turnY(yaw) * turnZ(roll) * turnX(nod);
        pose.body[Joint::Neck] = pose.body[Joint::Neck] * slerp(Quat {}, extra, 0.4f);
        pose.body[Joint::Head] = pose.body[Joint::Head] * slerp(Quat {}, extra, 0.6f);
        pose.face.gaze.y = std::clamp(pose.face.gaze.y + 0.4f * nod, -20.f, 20.f);
        return height;
    }

    void moveFace(FigurePose& pose) const
    {
        auto gaze = pose.face.gaze;
        auto face = blend(pose.face, expression(how.face), how.faceAmount);
        face.brows[0] += 0.25f * weight * level;
        face.brows[1] += 0.25f * weight * level;

        for (const auto& moment: how.bodyMoments)
            if (moment.face)
                face = blend(face,
                             expression(*moment.face),
                             amountOf(moment.from, moment.to, moment.ease, time));

        constexpr auto window = 3.1;
        auto turn = static_cast<int>(std::floor(time / window));
        auto blink = blinkAt(time - window * (turn + 0.7 * chance(turn, 14 + how.variation)));

        for (auto& lid: face.lids)
            lid = std::max(lid, blink);

        face.gaze = gaze;
        pose.face = face;
    }

    void moveFoot(FigurePose& pose) const
    {
        if (!how.tapFoot || how.posture == KeysPosture::Kneeling)
            return;

        const auto& skeleton = figure.body.skeleton;
        auto foot = placementsOf(skeleton, pose.body)[indexOf(on(*how.tapFoot, Joint::LeftFoot))];
        auto phase = beat.positionAt(time) / 4.0;
        auto part = phase - std::floor(phase);

        // Up slowly, down at once on the quarter.
        auto up = smooth(0.25, 0.75, part) * (1.f - smooth(0.84, 1.0, part));
        auto degrees = 13.f * up * smooth(0.1, 0.35, level) * std::min(how.bodyMotion, 1.f);
        auto turn = foot.rotation * turnX(-degrees);
        auto heel = Vec3 {0.f, 0.f, -0.055f * skeleton.scale};
        auto sole = foot.translation - foot.rotation * Vec3 {0.f, skeleton.ankleHeight, 0.f};

        // Turned about the heel, which stays.
        placeFoot(skeleton,
                  pose.body,
                  *how.tapFoot,
                  {.position = sole + foot.rotation * heel - turn * heel, .rotation = turn});
    }

    // How much the hands are in each other's way: next to each other or crossed.
    float crowding() const
    {
        auto apart = state(Side::Left).x - state(Side::Right).x;
        return 1.f - smooth(0.085, 0.15, apart);
    }

    // Low and on the elbow's own side, also when the hand is on the other. By the
    // body for a traced hand, so that its forearm comes in along the keys.
    Vec3 elbowHint(Side side, const FigurePose& pose) const
    {
        auto outwards = traces[static_cast<std::size_t>(side)] ? 0.f : 0.13f;
        return pointsOf(figure, pose).shoulderTops[static_cast<std::size_t>(side)]
               + keyboardPlace.rotation * Vec3 {outwards * signOf(side), -0.5f, -0.12f};
    }

    // The hand on the keys, moving the arm of `pose`.
    ArmPose onKeys(Side side, FigurePose& pose) const
    {
        const auto& hand = state(side);
        const auto& skeleton = figure.hand(side).skeleton;
        auto neutral = keyboardHand(skeleton);
        auto isOver = side == how.over;
        auto crowd = crowding();
        auto toKeys = inverseOf(keyboardPlace);
        auto shoulder = pointIn(
            toKeys,
            pointsOf(figure, pose).shoulderTops[static_cast<std::size_t>(side)]);

        // From the back of the keys towards the player.
        auto back = keys.white->fingertip.z + keys.white->fingertipOnKey.z;
        auto top = keys.white->fingertip.y;
        auto blackRise = keys.black->fingertip.y - top;
        auto depth = 0.077f - 0.012f * hand.black - 0.012f * hand.stretch
                     + (isOver ? -0.008f : 0.012f) * crowd;

        // The forearm comes from the elbow, the hand follows it most of the way.
        auto elbow = shoulder.x + signOf(side) * 0.06f;
        auto yaw = 0.75f
                   * std::tanh(0.95f
                               * std::atan2(hand.x - elbow,
                                            std::max(back - depth - shoulder.z, 0.25f)));

        // A turned hand has its thumb nearer to the player: deeper in, so that
        // the thumb is still on the keys.
        auto thumb = fingertip(skeleton, neutral, Finger::Thumb).centre
                     - fingertip(skeleton, neutral, Finger::Middle).centre;
        auto thumbAlong = depth - thumb.z * std::cos(yaw) + thumb.x * std::sin(yaw);
        auto outside = thumbAlong - 0.126f;
        depth -= 0.5f * (outside + std::sqrt(outside * outside + 0.0001f));

        auto forwards = Vec3 {std::sin(yaw), 0.f, std::cos(yaw)};
        auto sideways = Vec3 {std::cos(yaw), 0.f, -std::sin(yaw)};
        auto wrist = std::min(hand.wrist + (isOver ? 14.f : -4.f) * crowd, 24.f);
        auto tilt = wrist * std::numbers::pi_v<float> / 180.f;
        auto roll = signOf(side) * 0.05f * wave(time, 1.9, side == Side::Left ? 0.3 : 0.0);
        auto palm = normalize(Vec3 {0.f, -std::cos(tilt), 0.f} - forwards * std::sin(tilt)
                              + sideways * roll);

        // Elbows out where the keys are as high as the shoulders.
        auto high = 1.f - smooth(0.08, 0.25, shoulder.y - top);
        auto elbowRaise = 6.f + 5.f * weight + 24.f * high + 60.f * std::max(hand.lift, 0.f)
                          + (isOver ? 12.f : 0.f) * crowd;
        auto middle = Vec3 {hand.x,
                            top + 0.35f * blackRise * hand.black + hand.lift
                                + (isOver ? 0.03f : 0.f) * crowd * (1.f - hand.hold),
                            back - depth};

        pose.hand(side) = neutral;
        touchWith(figure,
                  pose,
                  side,
                  Finger::Middle,
                  pointIn(keyboardPlace, middle),
                  keyboardPlace.rotation * palm,
                  {.fingers = keyboardPlace.rotation * forwards,
                   .elbowRaise = elbowRaise,
                   .elbowHint = elbowHint(side, pose)});

        auto middleTip = fingertip(skeleton, neutral, Finger::Middle).centre;

        for (auto finger: digits)
        {
            auto i = static_cast<std::size_t>(finger);
            const auto& of = hand.fingers[i];
            auto offset = fingertip(skeleton, neutral, finger).centre - middleTip;
            auto natural = depth - offset.z * std::cos(yaw) + offset.x * std::sin(yaw);

            // On a white key also between the black ones, as far as a fingertip
            // fits there, or on a black one's flat top. A finger that does not
            // play is over them all.
            auto onWhite = std::clamp(natural, lerp(0.05f, 0.074f, of.plays), 0.139f);
            auto along = lerp(onWhite, std::clamp(natural, 0.04f, 0.084f), of.black);
            auto between = 1.f - smooth(0.099, 0.115, along);
            auto surface =
                top + blackRise * std::max(of.black, between * (1.f - of.plays));
            const auto& kind = of.black > 0.5f ? *keys.black : *keys.white;
            auto travel = kind.travel * along / kind.fingertipOnKey.z;
            auto extra = (isOver ? 0.02f : 0.f) * crowd * (1.f - hand.hold);
            auto height = lerp(of.height + extra, -travel, of.down);

            // A finger is lifted at its knuckle, so its tip goes out as well.
            auto raised = surface + height - middle.y;
            along -= 0.8f * std::max(raised, 0.f) * (1.f - of.down);
            bendFingerTo(figure,
                         pose,
                         side,
                         finger,
                         pointIn(keyboardPlace, {of.x, surface + height, back - along}),
                         keyboardPlace.rotation * Vec3 {0.f, 1.f, 0.f});
        }

        return {heldIn(figure, pose, side), pose.hand(side), elbowRaise};
    }

    ArmPose onTracedKeys(Side side, const TracedKeysPose& traced, FigurePose& pose) const
    {
        constexpr auto elbowRaise = 0.f;
        placeTracedHand(figure,
                        keys.keyboard,
                        keyboardPlace,
                        side,
                        traced,
                        {.elbowRaise = elbowRaise, .elbowHint = elbowHint(side, pose)},
                        pose);
        return {heldIn(figure, pose, side), pose.hand(side), elbowRaise};
    }

    void pressKeys(Side side) const
    {
        for (const auto& finger: state(side).fingers)
        {
            if (finger.note == noNote || finger.down <= 0.f)
                continue;

            const auto* key = keys.keyboard.findKey(finger.note);

            if (key == nullptr)
                continue;

            // As far as the finger is under the key's top.
            auto amount = 0.f;

            for (const auto& hand: states)
                for (const auto& same: hand.fingers)
                    if (same.note == finger.note)
                        amount = std::max(amount, pressOf(same, *key));

            Props::pressKey(stage, *key, amount);
        }
    }

    static float pressOf(const FingerState& finger, const KeyboardKey& key)
    {
        auto height = lerp(finger.height, -key.travel, finger.down);
        return std::clamp(-height / key.travel, 0.f, 1.f);
    }

    const KeyboardControl& controlOf(const HandMoment& moment) const
    {
        const auto* control = keys.keyboard.findControl(moment.control);

        if (control == nullptr)
            throw std::invalid_argument("playKeys: no control named \"" + moment.control
                                        + "\" on this keyboard");

        return *control;
    }

    ArmPose onControl(const HandMoment& moment,
                      Side side,
                      const FigurePose& free,
                      float amount) const
    {
        const auto& control = controlOf(moment);
        auto pose = free;
        auto touch = control.touch;
        auto turning = amount * wave(time - moment.from, 2.3);

        if (control.kind == Props::ControlKind::Knob)
            stage.turn(control.node, turnY(40.f * turning));
        else if (control.kind == Props::ControlKind::Wheel)
            stage.turn(control.node, turnX(12.f * turning));
        else if (control.kind == Props::ControlKind::Slider)
        {
            stage.shift(control.node, {0.f, 0.f, 0.012f * turning});
            // The panel's own Z is towards the player, the root's away from him.
            touch.z -= 0.012f * turning;
        }
        else
        {
            auto push = std::max(turning, 0.f);
            stage.shift(control.node, {0.f, -0.002f * push, 0.f});
            touch.y -= 0.002f * push;
        }

        auto palm = normalize(Vec3 {0.f, -0.9f, -0.42f});
        auto shoulder =
            pointIn(inverseOf(keyboardPlace),
                    pointsOf(figure, pose).shoulderTops[static_cast<std::size_t>(side)]);
        auto forwards = normalize(Vec3 {touch.x - shoulder.x, 0.f, touch.z - shoulder.z});
        pose.hand(side) = blended(pointingHand(0.7f), relaxedHand(), 0.45f);
        touchWith(figure,
                  pose,
                  side,
                  Finger::Index,
                  pointIn(keyboardPlace, touch),
                  keyboardPlace.rotation * palm,
                  {.fingers = keyboardPlace.rotation * forwards, .elbowRaise = 8.f});

        if (control.kind == Props::ControlKind::Knob)
        {
            // The thumb on the knob's side.
            auto beside = Vec3 {signOf(side) * -0.012f, -0.006f, -0.004f};
            bendFingerTo(figure,
                         pose,
                         side,
                         Finger::Thumb,
                         pointIn(keyboardPlace, touch + beside),
                         keyboardPlace.rotation * Vec3 {signOf(side) * -1.f, 0.f, 0.f});
        }

        return {heldIn(figure, pose, side), pose.hand(side), 8.f};
    }

    ArmPose during(const HandMoment& moment,
                   Side side,
                   const FigurePose& free,
                   const ArmPose& playing,
                   float amount) const
    {
        auto sign = signOf(side);
        auto facing = free.place.rotation;
        auto points = pointsOf(figure, free);

        switch (moment.action)
        {
            case HandAction::Control:
                return onControl(moment, side, free, amount);

            case HandAction::Fist:
            {
                auto shaking = 0.02f * weight * level;
                auto turn = handTurn({-0.25f * sign, 0.95f, 0.1f}, {-0.75f * sign, 0.f, -0.65f});
                return {at(points.mouth.translation
                               + facing * Vec3 {0.25f * sign, -0.12f - shaking, 0.17f},
                           facing * turn),
                        fistHand(),
                        12.f};
            }

            case HandAction::Lap:
            {
                auto out = points.lap.rotation * Vec3 {0.11f * sign, 0.045f, -0.04f};
                return {at(points.lap.translation + out,
                           points.lap.rotation * turnY(-24.f * sign) * turnX(14.f)),
                        blended(relaxedHand(), flatHand(), 0.35f),
                        6.f};
            }

            case HandAction::OverLap:
            {
                constexpr auto keyLength = 0.148f;
                const auto& white = *keys.white;
                auto front = white.fingertip.z + white.fingertipOnKey.z - keyLength;
                auto wrist = Vec3 {state(side).x + 0.01f * sign,
                                   white.fingertip.y + 0.02f,
                                   front - 0.15f};
                auto turn = turnY(20.f * sign) * turnX(12.f);
                return {at(pointIn(keyboardPlace, wrist), keyboardPlace.rotation * turn),
                        blended(relaxedHand(), fistHand(), 0.55f),
                        6.f};
            }

            case HandAction::Flourish:
                return {at(playing.wrist.translation
                               + facing * Vec3 {0.15f * sign, 0.3f, -0.06f},
                           facing * turnZ(-18.f * sign) * turnX(-30.f)),
                        openHand(0.4f),
                        26.f};

            case HandAction::Lift:
                break;
        }

        return {at(playing.wrist.translation + facing * Vec3 {0.02f * sign, 0.13f, -0.05f},
                   playing.wrist.rotation * turnX(12.f)),
                relaxedHand(),
                12.f};
    }

    void playWith(Side side, const FigurePose& free, FigurePose& pose) const
    {
        pressKeys(side);

        const HandMoment* now = nullptr;

        for (const auto& moment: how.handMoments)
            if (moment.side == side && time > moment.from && time < moment.to)
                now = &moment;

        auto playing = free;
        const auto& traced = traces[static_cast<std::size_t>(side)];
        auto from = traced ? onTracedKeys(side, *traced, playing) : onKeys(side, playing);
        auto keep = &playing;
        auto moved = free;

        if (now != nullptr)
        {
            auto amount = amountOf(now->from, now->to, now->ease, time);
            auto there = during(*now, side, free, from, amount);

            // To the lap first back over the edge of the keys, then down.
            auto isLap =
                now->action == HandAction::Lap || now->action == HandAction::OverLap;
            auto across = isLap ? smooth(0.0, 0.7, amount) : amount;
            auto down = isLap ? smooth(0.3, 1.0, amount) : amount;
            auto position = lerp(from.wrist.translation, there.wrist.translation, across);
            position.y = lerp(from.wrist.translation.y, there.wrist.translation.y, down)
                         + 0.05f * 4.f * amount * (1.f - amount);
            moved.hand(side) = blended(from.hand, there.hand, amount);
            holdAt(figure,
                   moved,
                   side,
                   at(position, slerp(from.wrist.rotation, there.wrist.rotation, amount)),
                   {},
                   {.elbowRaise = lerp(from.elbowRaise, there.elbowRaise, amount),
                    .elbowHint = elbowHint(side, free)});
            keep = &moved;
        }

        for (auto joint: {Joint::LeftCollar,
                          Joint::LeftUpperArm,
                          Joint::LeftForearm,
                          Joint::LeftForearmTwist,
                          Joint::LeftHand})
            pose.body[on(side, joint)] = keep->body[on(side, joint)];

        pose.hand(side) = keep->hand(side);
    }

    const FigureParts& figure;
    const KeyMap& keys;
    const TRS& keyboardPlace;
    const KeysPlaying& how;
    const Beat& beat;
    double time;
    StagePose& stage;
    float level = 0.f;
    float weight = 0.f;
    std::array<HandState, 2> states;
    std::array<std::optional<TracedKeysPose>, 2> traces;
};

// Of a trace, the frames that press a key the finger was not holding already.
void addTracedStrikes(const KeysTrace& trace,
                      Side side,
                      double from,
                      double to,
                      std::vector<KeyStrike>& strikes)
{
    for (auto finger: digits)
    {
        auto fingerIn = [finger](const TracedHand& hand)
        { return hand.fingers[static_cast<std::size_t>(finger)]; };

        auto holds = [&](std::size_t frame, int note)
        {
            auto now = fingerIn(trace[frame]);
            return now.touch == KeyTouch::Pressed && now.note == note;
        };

        for (std::size_t i = 0; i < trace.size(); ++i)
        {
            auto note = fingerIn(trace[i]).note;

            if (!holds(i, note) || (i > 0 && holds(i - 1, note)) || trace[i].time < from
                || trace[i].time >= to)
                continue;

            auto last = i;

            while (last + 1 < trace.size() && holds(last + 1, note))
                ++last;

            strikes.push_back({.time = trace[i].time,
                               .release = trace[last].time,
                               .side = side,
                               .finger = finger,
                               .note = note,
                               .strength = 1.f});
        }
    }
}
} // namespace

FigurePose playKeys(const FigureParts& player,
                    const KeyboardParts& keyboard,
                    const TRS& keyboardPlace,
                    const FigurePose& base,
                    double filmTime,
                    const KeysPlaying& how,
                    StagePose& pose)
{
    auto beat = Beat {how.song ? *how.song : theSong()};
    auto keys = KeyMap {keyboard};
    return Player {player, keys, keyboardPlace, how, beat, filmTime, pose}.play(base);
}

std::vector<KeyStrike> strikesOf(const KeyboardParts& keyboard,
                                 const KeysPlaying& how,
                                 double from,
                                 double to)
{
    auto beat = Beat {how.song ? *how.song : theSong()};
    auto keys = KeyMap {keyboard};
    auto strikes = std::vector<KeyStrike> {};

    for (auto side: sides)
    {
        if (const auto& trace = traceOf(how, side); !trace.empty())
        {
            addTracedStrikes(trace, side, from, to, strikes);
            continue;
        }

        for (const auto& stroke:
             HandScore {keys, beat, how, side}.strokesBetween(from, to + 2.0, 1))
            for (auto finger: digits)
            {
                auto i = static_cast<std::size_t>(finger);

                if (stroke.grasp.notes[i] != noNote && stroke.time >= from
                    && stroke.time < to)
                    strikes.push_back({.time = stroke.time,
                                       .release = stroke.release[i],
                                       .side = side,
                                       .finger = finger,
                                       .note = stroke.grasp.notes[i],
                                       .strength = stroke.strength});
            }
    }

    std::ranges::stable_sort(strikes, {}, &KeyStrike::time);
    return strikes;
}
} // namespace Avenger::Performance
