#include "Film/Performance/GuitarNotes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <optional>

namespace Avenger::Performance
{
namespace
{
constexpr auto chordWithin = 0.03;
constexpr auto fingerCount = 4;

// A finger stays on for this long after its note, if nothing else needs it.
constexpr auto legato = 0.04;
constexpr auto openPitches = std::array {64, 59, 55, 50, 45, 40};

struct HeardRow
{
    int start, length, pitch;
};

// Milliseconds and MIDI pitch, transcribed from the recording's guitar. Left out:
// notes shorter than 50 ms, and in unclear spots those that a second tool did not
// hear as well; the one at 7.56 is back in, as the footage shows its finger.
constexpr auto heard = std::to_array<HeardRow>({
    // clang-format off
    {5869,116,59}, {6002,120,61}, {6136,139,66}, {6286,125,71}, {6424,396,59}, {6557,283,71},
    {6852,127,59}, {6992,124,61}, {7138,128,66}, {7278,282,69}, {7560,270,59}, {7841,129,59}, {7982,268,59},
    {8262,278,59}, {8552,113,59}, {8690,118,61}, {8833,125,66}, {8973,127,69}, {9115,415,57},
    {9544,122,57}, {9684,110,61}, {9827,125,66}, {9965,124,69}, {10108,120,57}, {10248,118,61},
    {10390,127,66}, {10534,128,69}, {10668,242,73}, {10815,120,69}, {10956,274,54}, {11241,129,54},
    {11377,420,54}, {11815,117,59}, {11950,112,61}, {12082,133,66}, {12233,112,71}, {12371,199,59},
    {12502,278,71}, {12798,128,59}, {12938,116,61}, {13085,124,66}, {13225,257,69}, {13507,273,59},
    {13787,133,59}, {13927,273,59}, {14214,276,59}, {14497,117,59}, {14638,115,61}, {14778,125,66},
    {14915,130,69}, {15062,418,57}, {15491,113,57}, {15627,108,61}, {15776,121,66}, {15909,126,69},
    {16053,116,57}, {16190,124,61}, {16338,127,66}, {16480,121,69}, {16614,286,73}, {16901,219,54},
    {17179,141,54}, {17334,166,54}, {17615,145,49}, {17914,216,59}, {18057,403,47}, {18470,130,47},
    {18726,99,54}, {18899,111,57}, {19187,283,47}, {19478,132,47}, {19620,190,47},

    {90224,104,45}, {90363,102,49}, {90478,132,54}, {90627,267,57}, {90937,263,42}, {91208,702,42},
    {91918,114,47}, {92042,109,49}, {92176,129,54}, {92323,140,59}, {92475,425,47}, {92910,105,47},
    {93030,110,49}, {93165,138,54}, {93317,271,57}, {93621,269,47}, {93898,112,47}, {94024,551,47},
    {94611,109,45}, {94717,128,49}, {94867,137,54}, {95012,132,59}, {95158,432,45}, {95601,115,45},
    {95746,93,49}, {95856,131,54}, {96005,269,57}, {96311,269,42}, {96586,704,42}, {97294,112,47},
    {97424,111,49}, {97552,124,54}, {97696,140,59}, {97851,389,47}, {98285,104,47}, {98405,120,49},
    {98544,132,54}, {98695,268,57}, {98997,263,47}, {99271,129,47}, {99406,551,47}, {99991,109,45},
    {100093,134,49}, {100248,131,54}, {100393,125,59}, {100535,435,45}, {100983,103,45},
    {101109,106,49}, {101226,135,54}, {101380,288,57}, {101955,115,42}, {102255,116,50},
    {102385,118,52}, {102526,244,45}, {102815,115,50}, {102938,248,50}, {103222,105,50},
    {103352,168,52}, {103494,142,57}, {103665,234,60}, {103937,103,50}, {104046,164,50},
    {104221,149,50}, {104384,336,50},

    {110026,404,47}, {110472,248,45}, {110587,253,49}, {110734,146,54}, {110874,176,57},
    {111025,425,45}, {111460,92,45}, {111583,407,49}, {111744,136,54}, {111876,88,57},
    {111994,130,45}, {112144,132,49}, {112285,109,54}, {112414,120,57}, {112569,441,61},
    {113015,265,42}, {113292,258,42}, {113558,111,47}, {113704,266,49}, {113836,184,54},
    {113993,102,59}, {114135,355,47}, {114562,101,47}, {114984,276,57},

    {119062,238,42}, {119194,116,58}, {119341,114,61}, {119485,124,66}, {119637,127,70},
    {119785,102,73}, {119916,116,78}, {120060,120,82}, {120186,129,61}, {120337,128,66},
    {120480,131,69}, {120627,111,73}, {120767,114,76}, {120916,144,78}, {121051,269,81},
    {121330,115,61}, {121476,130,66}, {121629,108,70}, {121759,116,73}, {121904,156,75},
    {122056,134,77}, {122182,238,82}, {122479,112,63}, {122615,118,66}, {122768,104,68},
    {122903,99,71}, {123045,102,75}, {123175,145,78}, {123313,147,80}, {123455,295,83},
    {123762,109,53}, {123871,133,56}, {124024,108,61}, {124154,130,65}, {124306,118,68},
    {124444,113,73}, {124576,164,77}, {124744,256,56}, {124872,117,61}, {125014,111,64},
    {125149,126,68}, {125297,125,71}, {125446,109,73}, {125586,116,76}, {125716,154,80},
    {125869,114,56}, {126006,234,61}, {126156,116,65}, {126300,101,68}, {126422,124,70},
    {126568,115,72}, {126716,134,77}, {126856,174,80}, {126998,116,58}, {127135,110,61},
    {127268,108,63}, {127413,128,66}, {127558,118,70}, {127696,111,73}, {127846,107,75},
    {127985,155,78}, {128113,146,82}, {128259,116,57}, {128401,112,60}, {128537,143,41},
    {128674,121,69}, {128822,138,72}, {128957,125,77}, {129110,160,81}, {129262,108,60},
    {129402,114,65}, {129542,112,68}, {129686,117,72}, {129828,116,75}, {129970,140,77},

    {165210,270,49}, {165360,210,54}, {165645,415,47}, {166066,111,47}, {166194,111,49},
    {166342,158,54}, {166495,305,57}, {166790,270,47}, {167074,116,47}, {167204,416,47},
    {167629,271,45}, {167756,121,49}, {167907,128,54}, {168046,294,57}, {168185,435,45},
    {168625,165,45}, {168765,245,49}, {168896,128,54}, {169163,187,45}, {169309,1201,49},
    {169450,270,54}, {169578,972,57},
    // clang-format on
});

// One finger on one string.
struct Hold
{
    int string = 1;
    int fret = 0;
    int finger = -1;
};

// A way to play the notes that start together.
struct HandShape
{
    std::vector<Hold> holds;
    int position = 1;
    float cost = 0.f;
};

struct Chord
{
    std::vector<HeardNote> notes;

    double time() const { return notes.front().time; }

    double end() const
    {
        auto end = 0.0;

        for (const auto& note: notes)
            end = std::max(end, note.time + note.duration);

        return end;
    }
};

std::vector<Chord> chordsOf(std::span<const HeardNote> notes)
{
    auto chords = std::vector<Chord> {};

    for (const auto& note: notes)
    {
        if (chords.empty() || note.time - chords.back().time() > chordWithin)
            chords.push_back({});

        chords.back().notes.push_back(note);
    }

    return chords;
}

// What it costs a finger to be this many frets above the hand's position: free at
// one finger a fret, none where it cannot be.
std::optional<float> stretchOf(int finger, int above)
{
    constexpr auto never = -1.f;

    // From one fret below the position to four above it.
    constexpr auto costs = std::array {std::array {0.6f, 0.f, 1.3f, never, never, never},
                                       std::array {never, 1.4f, 0.f, 0.5f, never, never},
                                       std::array {never, never, 1.4f, 0.f, 0.3f, never},
                                       std::array {never, never, never, 1.2f, 0.35f, 0.9f}};

    if (above < -1 || above > 4)
        return {};

    auto cost = costs[static_cast<std::size_t>(finger)][static_cast<std::size_t>(above + 1)];
    return cost < 0.f ? std::nullopt : std::optional {cost};
}

float hintAt(const FretWish& wish, double time)
{
    auto fret = wish.hints.front().fret;

    for (const auto& hint: wish.hints)
        if (hint.time <= time)
            fret = hint.fret;

    return fret;
}

float placeCost(const FretWish& wish, int position, double time)
{
    if (wish.hints.empty())
        return 0.02f * static_cast<float>(position);

    return 0.45f * wish.pull * std::abs(static_cast<float>(position) - hintAt(wish, time));
}

// What one more finger adds to a chord, if it fits with those that are down.
std::optional<float> togetherCost(const std::vector<Hold>& holds, const Hold& added)
{
    auto cost = 0.f;
    auto nearest = 6;

    for (const auto& hold: holds)
    {
        if (hold.string == added.string)
            return {};

        nearest = std::min(nearest, std::abs(hold.string - added.string));

        if (hold.finger < 0 || added.finger < 0)
            continue;

        if (hold.finger == added.finger)
        {
            // The index finger lies across the strings.
            if (hold.finger != 0 || hold.fret != added.fret)
                return {};

            cost += 0.3f;
        }
        else if ((hold.finger < added.finger) != (hold.fret < added.fret)
                 && hold.fret != added.fret)
            return {};
    }

    return holds.empty() ? 0.f : cost + 0.4f * static_cast<float>(nearest - 1);
}

void addShapes(std::vector<HandShape>& shapes, const HandShape& begun, const Chord& chord, int frets)
{
    if (begun.holds.size() == chord.notes.size())
    {
        shapes.push_back(begun);
        return;
    }

    auto pitch = chord.notes[begun.holds.size()].pitch;

    for (int string = 1; string <= 6; ++string)
    {
        auto fret = pitch - guitarPitch(string, 0);

        if (fret < 0 || fret > frets)
            continue;

        for (int finger = fret == 0 ? -1 : 0; finger < (fret == 0 ? 0 : fingerCount); ++finger)
        {
            auto stretch = finger < 0 ? 0.8f : stretchOf(finger, fret - begun.position);
            auto hold = Hold {string, fret, finger};
            auto together = togetherCost(begun.holds, hold);

            if (!stretch || !together)
                continue;

            auto next = begun;
            next.holds.push_back(hold);
            next.cost += *stretch + *together;
            addShapes(shapes, next, chord, frets);
        }
    }
}

std::vector<HandShape> shapesFor(const Chord& chord, const FretWish& wish)
{
    auto shapes = std::vector<HandShape> {};

    for (int position = 1; position <= wish.frets; ++position)
        addShapes(shapes,
                  {.position = position, .cost = placeCost(wish, position, chord.time())},
                  chord,
                  wish.frets);

    return shapes;
}

// From one shape to the next. `hurry` is above 1 for less time than a sixteenth
// of the song.
float changeCost(const HandShape& from, const HandShape& to, float hurry, bool isHeld)
{
    auto shift = std::abs(to.position - from.position);
    auto cost = shift == 0 ? 0.f : (0.7f + 0.45f * static_cast<float>(shift)) * hurry;
    auto nearest = 6;

    for (const auto& next: to.holds)
        for (const auto& last: from.holds)
        {
            auto strings = std::abs(next.string - last.string);
            auto moved = std::abs(next.fret - last.fret);
            nearest = std::min(nearest, strings);

            // A string that should still sound.
            if (strings == 0 && isHeld)
                cost += 0.6f;

            // The same note again stays with its finger.
            if (strings == 0 && moved == 0)
            {
                cost += next.finger == last.finger ? 0.f : 0.8f;
                continue;
            }

            if (next.finger < 0 || next.finger != last.finger)
                continue;

            if (strings == 0)
                cost += 1.f * hurry;
            else if (moved == 0)
                cost += (strings == 1 ? 0.5f : 0.8f) * hurry;
            else
                cost += 1.1f * hurry;

            cost += isHeld ? 0.6f : 0.f;
        }

    return cost + 0.12f * static_cast<float>(std::max(nearest - 1, 0));
}

// The seconds the hand takes from one note to the next.
double travelBetween(const FrettedNote& from, const FrettedNote& to)
{
    auto shift = std::abs(to.position - from.position);
    return std::min(0.065 + 0.012 * shift, 0.55 * (to.note.time - from.note.time));
}

struct Moment
{
    double time = 0.0;

    // The latest of the notes that are on by then.
    std::size_t current = 0;
};

// A finger down on a note.
bool isDown(std::span<const FrettedNote> notes, std::size_t index, const Moment& moment)
{
    const auto& held = notes[index];

    if (held.finger < 0 || index > moment.current)
        return false;

    const auto& now = notes[moment.current];

    if (now.note.time - held.note.time <= chordWithin)
        return moment.time < held.note.time + held.note.duration + legato;

    // Notes heard as one line overlap by a moment.
    if (moment.time > held.note.time + held.note.duration || now.position != held.position)
        return false;

    // Nor does it hold on while another one has to reach far.
    for (auto i = index + 1; i <= moment.current; ++i)
        if (notes[i].string == held.string || notes[i].finger == held.finger
            || std::abs(notes[i].string - held.string) > 2
            || std::abs(notes[i].fret - held.fret) > 3)
            return false;

    return true;
}

TracedFinger fingerAt(std::span<const FrettedNote> notes, int finger, const Moment& moment)
{
    constexpr auto lookAhead = 0.8;
    constexpr auto lookBack = 0.8;
    const auto& now = notes[moment.current];

    for (auto i = moment.current + 1; i-- > 0;)
    {
        if (notes[i].finger != finger)
            continue;

        if (isDown(notes, i, moment))
            return {static_cast<float>(notes[i].string),
                    static_cast<float>(notes[i].fret),
                    FingerTouch::Pressed};

        break;
    }

    // Loose over the strings, no further from the finger that plays than a hand
    // does without effort.
    constexpr auto fan = std::array {0.f, 1.f, 2.2f, 3.2f};
    auto rest = static_cast<float>(now.position) + fan[static_cast<std::size_t>(finger)];
    auto over = [&](const FrettedNote& note, float strings)
    {
        auto string = static_cast<float>(now.string);
        return TracedFinger {
            std::clamp(static_cast<float>(note.string), string - strings, string + strings),
            std::clamp(static_cast<float>(note.fret), rest - 1.f, rest + 1.f),
            FingerTouch::Hovering};
    };

    for (auto i = moment.current + 1; i < notes.size(); ++i)
    {
        if (notes[i].note.time > moment.time + lookAhead)
            break;

        if (notes[i].finger == finger)
            return over(notes[i], 3.f);
    }

    for (auto i = moment.current; i-- > 0;)
    {
        if (notes[i].note.time < moment.time - lookBack)
            break;

        if (notes[i].finger == finger)
            return over(notes[i], 1.5f);
    }

    return {static_cast<float>(now.string), rest, FingerTouch::Hovering};
}
} // namespace

int guitarPitch(int string, int fret)
{
    return openPitches[static_cast<std::size_t>(string - 1)] + fret;
}

std::vector<HeardNote> songGuitarNotes(double from, double to)
{
    auto notes = std::vector<HeardNote> {};

    for (const auto& row: heard)
        if (auto time = 0.001 * row.start; time >= from && time < to)
            notes.push_back({time, 0.001 * row.length, row.pitch});

    return notes;
}

std::vector<FrettedNote> solveFrets(std::span<const HeardNote> notes, const FretWish& wish)
{
    struct Step
    {
        Chord chord;
        std::vector<HandShape> shapes;
        std::vector<std::size_t> cameFrom;
    };

    auto steps = std::vector<Step> {};
    auto costs = std::vector<float> {};

    for (auto& chord: chordsOf(notes))
    {
        auto shapes = shapesFor(chord, wish);

        while (shapes.empty() && chord.notes.size() > 1)
        {
            chord.notes.pop_back();
            shapes = shapesFor(chord, wish);
        }

        if (shapes.empty())
            continue;

        auto step = Step {std::move(chord), std::move(shapes), {}};
        auto reached = std::vector<float> {};

        for (const auto& shape: step.shapes)
        {
            auto best = steps.empty() ? 0.f : std::numeric_limits<float>::max();
            auto from = std::size_t {0};

            if (!steps.empty())
            {
                const auto& last = steps.back();
                auto gap = static_cast<float>(step.chord.time() - last.chord.time());
                auto hurry = std::clamp(0.15f / gap, 0.35f, 1.6f);
                auto isHeld = last.chord.end() > step.chord.time() + 0.05;

                for (std::size_t i = 0; i < last.shapes.size(); ++i)
                {
                    auto cost = costs[i] + changeCost(last.shapes[i], shape, hurry, isHeld);

                    if (cost < best)
                    {
                        best = cost;
                        from = i;
                    }
                }
            }

            reached.push_back(best + shape.cost);
            step.cameFrom.push_back(from);
        }

        costs = std::move(reached);
        steps.push_back(std::move(step));
    }

    auto played = std::vector<FrettedNote> {};

    if (steps.empty())
        return played;

    auto chosen = static_cast<std::size_t>(std::ranges::min_element(costs) - costs.begin());

    for (auto step = steps.rbegin(); step != steps.rend(); ++step)
    {
        const auto& shape = step->shapes[chosen];

        for (auto i = shape.holds.size(); i-- > 0;)
            played.push_back({step->chord.notes[i],
                              shape.holds[i].string,
                              shape.holds[i].fret,
                              shape.holds[i].finger,
                              shape.position});

        chosen = step->cameFrom[chosen];
    }

    std::ranges::reverse(played);
    return played;
}

GuitarTrace guitarTrace(std::span<const FrettedNote> notes, const NotesHand& hand)
{
    // A finger is down at least this long before the pick, and the note before
    // gets this long whatever comes.
    constexpr auto latest = 0.012;
    constexpr auto sixteenth = 0.15;
    constexpr auto afterRest = 0.32;
    auto downAt = [&](std::size_t index)
    {
        auto time = notes[index].note.time;
        auto spare = index > 0 ? time - notes[index - 1].note.time - sixteenth : 0.0;
        return time - std::clamp(spare, latest, std::max(hand.early, latest));
    };
    auto trace = GuitarTrace {
        .grip = hand.grip,
        .stroke = hand.stroke,
        .elbow = hand.elbow,
        .palmShift = hand.palmShift,
        .palmSteadiness = hand.palmSteadiness};

    auto addRow = [&](const Moment& moment)
    {
        if (!trace.frets.empty() && moment.time < trace.frets.back().time + 0.004)
            return;

        auto row = TracedFrets {.time = moment.time};

        for (int finger = 0; finger < fingerCount; ++finger)
            row.fingers[static_cast<std::size_t>(finger)] = fingerAt(notes, finger, moment);

        trace.frets.push_back(row);
        trace.holds.push_back(
            {moment.time,
             static_cast<float>(notes[moment.current].position) + hand.thumbAhead,
             hand.thumb,
             hand.alongNeck});
    };

    for (std::size_t first = 0; first < notes.size();)
    {
        auto last = first;

        while (last + 1 < notes.size()
               && notes[last + 1].note.time - notes[first].note.time <= chordWithin)
            ++last;

        auto time = notes[first].note.time;
        addRow({downAt(first), last});

        // Then nothing goes to the next note before it has to, but a finger whose
        // note is over comes off.
        auto end = time + notes[last].note.duration;
        auto leave = last + 1 < notes.size()
                         ? downAt(last + 1) - travelBetween(notes[last], notes[last + 1])
                         : end + 0.1;

        if (end + legato < leave)
            addRow({end, last});

        addRow({leave, last});

        // A chord is one stroke; the path is at its middle.
        auto string = 0.5f * static_cast<float>(notes[first].string + notes[last].string);
        auto isDown = trace.strokes.empty() || time - trace.strokes.back().time > afterRest
                      || !trace.strokes.back().isDown;
        trace.picks.push_back({time, string, hand.towardsNeck, hand.open});
        trace.strokes.push_back({time, isDown});
        first = last + 1;
    }

    return trace;
}
} // namespace Avenger::Performance
