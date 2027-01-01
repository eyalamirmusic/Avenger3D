#include "Film/Performance/Guitar.h"
#include "Film/Performance/GuitarNotes.h"
#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Guitarist/FretboardCloseNeckSideTrace.h"
#include "Film/Takes/Guitarist/SeatedBodyFrontPhrase.h"
#include "Film/Takes/Guitarist/SeatedFrontHighRiff.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;
using namespace Avenger::Performance;

namespace
{
struct Passage
{
    double from, to;
};

constexpr auto passages = std::array {Passage {5.8, 20.0},
                                      Passage {90.0, 105.0},
                                      Passage {110.0, 115.0},
                                      Passage {119.0, 130.0},
                                      Passage {165.0, 170.0}};

// As the take at 5.8 seconds has it.
std::vector<FrettedNote> riffNotes()
{
    return solveFrets(songGuitarNotes(5.8, 11.9), {.hints = {{5.8, 6.f}}});
}

void print(const char* name, const std::vector<FrettedNote>& notes)
{
    std::printf("%s:", name);

    for (const auto& note: notes)
        std::printf(" %.2f/%d:s%df%d.%d@%d",
                    note.note.time,
                    note.note.pitch,
                    note.string,
                    note.fret,
                    note.finger + 1,
                    note.position);

    std::printf("\n");
}

// The share of the notes that a finger in the footage is on, within a tenth of a
// second: the same string and the same fret.
float shareAsSeen(const std::vector<FrettedNote>& notes)
{
    auto rows = NeckSideTrace::frets();
    auto matches = [&](const FrettedNote& note)
    {
        return std::ranges::any_of(
            rows,
            [&](const TracedFrets& row)
            {
                if (std::abs(row.time - note.note.time) > 0.1)
                    return false;

                return std::ranges::any_of(
                    row.fingers,
                    [&](const TracedFinger& finger)
                    {
                        return finger.touch != FingerTouch::Lifted
                               && std::abs(finger.string - static_cast<float>(note.string)) < 0.51f
                               && std::abs(finger.fret - static_cast<float>(note.fret)) < 0.51f;
                    });
            });
    };
    return static_cast<float>(std::ranges::count_if(notes, matches))
           / static_cast<float>(notes.size());
}

auto fretsSound = test("GuitarNotes/fretsSoundTheirNotes") = []
{
    for (const auto& passage: passages)
    {
        auto notes = songGuitarNotes(passage.from, passage.to);
        auto fretted = solveFrets(notes);
        check(notes.size() > 20);
        check(fretted.size() == notes.size());

        for (std::size_t i = 0; i < fretted.size(); ++i)
        {
            check(fretted[i].note.time == notes[i].time);
            check(guitarPitch(fretted[i].string, fretted[i].fret) == notes[i].pitch);
            check(fretted[i].string >= 1 && fretted[i].string <= 6);
            check(fretted[i].fret >= 0 && fretted[i].fret <= 22);
        }
    }
};

auto shapesFitAHand = test("GuitarNotes/everyShapeIsWithinAHandsReach") = []
{
    for (const auto& passage: passages)
    {
        auto fretted = solveFrets(songGuitarNotes(passage.from, passage.to));

        for (std::size_t i = 0; i < fretted.size(); ++i)
        {
            const auto& note = fretted[i];

            if (note.finger < 0)
            {
                check(note.fret == 0);
                continue;
            }

            auto above = note.fret - note.position;
            check(above >= note.finger - 1 && above <= note.finger + 1);

            if (i == 0 || fretted[i - 1].finger < 0)
                continue;

            // Natural finger order while the hand stays.
            const auto& last = fretted[i - 1];

            if (last.position == note.position && last.finger < note.finger)
                check(last.fret <= note.fret);
        }
    }
};

auto chordsWork = test("GuitarNotes/chordsUseAStringForEachNote") = []
{
    // An A major barre chord at the fifth fret, two of its fingers on neighbours.
    auto chord = std::vector<HeardNote> {};

    for (auto pitch: {45, 52, 57, 61})
        chord.push_back({1.0, 0.5, pitch});

    auto fretted = solveFrets(chord, {.hints = {{0.0, 5.f}}});
    print("chord", fretted);
    check(fretted.size() == 4);
    auto strings = std::array<int, 7> {};

    for (const auto& note: fretted)
    {
        ++strings[static_cast<std::size_t>(note.string)];
        check(guitarPitch(note.string, note.fret) == note.note.pitch);
        check(std::abs(note.fret - 6) <= 2);
    }

    check(std::ranges::max(strings) == 1);
    check(guitarTrace(fretted).strokes.size() == 1);
};

auto solverAgrees = test("GuitarNotes/agreesWithTheFootage") = []
{
    auto notes = songGuitarNotes(123.6, 128.0);
    auto alone = solveFrets(notes);

    // One place for each of the four passes.
    auto hinted = solveFrets(
        notes, {.hints = {{123.6, 8.f}, {124.66, 12.f}, {125.82, 13.f}, {126.95, 14.f}}});
    print("alone", alone);
    print("hinted", hinted);
    std::printf("as seen: alone %.3f, hinted %.3f\n", shareAsSeen(alone), shareAsSeen(hinted));
    check(shareAsSeen(hinted) > 0.35f);
};

auto riffAsSeen = test("GuitarNotes/theRiffIsWhereTheFootageHasIt") = []
{
    auto notes = riffNotes();
    print("riff", notes);

    for (const auto& note: notes)
        check(note.fret >= 4 && note.fret <= 10);

    // The index finger reaches back for the high A.
    auto high = std::ranges::find_if(notes, [](const FrettedNote& note)
                                     { return note.note.pitch == 69; });
    check(high->string == 1 && high->fret == 5 && high->finger == 0);
};

// Read off the frames of shot 094, whose fretboard was measured from its frets.
// The first note of the first and of the third sweep cannot be told.
auto phraseAsSeen = test("GuitarNotes/theSweepsAreWhereTheFootageHasThem") = []
{
    struct Seen
    {
        double time;
        int string, fret;
    };

    constexpr auto seen = std::array {
        Seen {119.34, 5, 16}, Seen {119.49, 4, 16}, Seen {119.64, 3, 15}, Seen {119.79, 2, 14},
        Seen {119.92, 1, 14}, Seen {120.19, 6, 21}, Seen {120.34, 5, 21}, Seen {120.48, 4, 19},
        Seen {120.63, 3, 18}, Seen {120.77, 2, 17}, Seen {120.92, 2, 19}, Seen {121.05, 1, 17},
        Seen {121.48, 5, 21}, Seen {121.63, 4, 20}, Seen {121.76, 3, 18}, Seen {121.90, 3, 20},
        Seen {122.06, 2, 18}, Seen {122.18, 1, 18}, Seen {122.48, 5, 18}, Seen {122.61, 5, 21},
        Seen {122.77, 4, 18}, Seen {122.90, 4, 21}, Seen {123.05, 3, 20}, Seen {123.18, 2, 19},
        Seen {123.31, 2, 21}, Seen {123.46, 1, 19}};
    auto notes = SeatedBodyFront::phrase();
    print("sweeps", notes);
    auto agreed = std::ranges::count_if(
        seen,
        [&](const Seen& one)
        {
            return std::ranges::any_of(notes,
                                       [&](const FrettedNote& note)
                                       {
                                           return std::abs(note.note.time - one.time) < 0.03
                                                  && note.string == one.string
                                                  && note.fret == one.fret;
                                       });
        });
    std::printf("sweeps: %d of %d as seen\n",
                static_cast<int>(agreed),
                static_cast<int>(seen.size()));
    check(agreed >= 23);
};

auto strokesOnNotes = test("GuitarNotes/strokesFallOnTheNotes") = []
{
    auto fretted = riffNotes();
    auto trace = guitarTrace(fretted);
    auto strokes = guitarStrokes(5.8, 11.9, {.trace = &trace});
    const auto& guitar = liveRoomStage().held.guitar;
    check(static_cast<std::size_t>(strokes.size()) == fretted.size());

    for (std::size_t i = 0; i < fretted.size(); ++i)
    {
        auto time = fretted[i].note.time;
        check(trace.strokes[i].time == time);
        check(std::abs(tracedStroke(trace, time)) < 0.001f);

        // Through the string in the stroke's direction, and it is that string.
        auto moved = tracedStroke(trace, time + 0.01) - tracedStroke(trace, time - 0.01);
        check(trace.strokes[i].isDown ? moved < -0.1f : moved > 0.1f);
        auto string = static_cast<std::size_t>(6 - fretted[i].string);
        check(std::abs(tracedPickTip(trace, guitar, time).y - guitar.pickPoints[string].y)
              < 0.0005f);

        // The finger is down.
        auto finger = static_cast<std::size_t>(fretted[i].finger);
        auto touch = tracedTouch(trace, guitar, time, finger);
        auto wanted = guitar.fretboard.fretPoint(6 - fretted[i].string,
                                                 static_cast<float>(fretted[i].fret));
        check(touch.press > 0.8f);
        check(eacp::Maths::length(touch.point - wanted) < 0.002f);
    }
};

auto notesAreStable = test("GuitarNotes/theSameNotesGiveTheSameHands") = []
{
    auto once = guitarTrace(riffNotes());
    auto again = guitarTrace(riffNotes());
    check(once.frets.size() == again.frets.size());

    for (std::size_t i = 0; i < once.frets.size(); ++i)
    {
        check(once.frets[i].time == again.frets[i].time);
        check(i == 0 || once.frets[i].time > once.frets[i - 1].time);

        for (std::size_t f = 0; f < 4; ++f)
        {
            check(once.frets[i].fingers[f].string == again.frets[i].fingers[f].string);
            check(once.frets[i].fingers[f].fret == again.frets[i].fingers[f].fret);
            check(once.frets[i].fingers[f].touch == again.frets[i].fingers[f].touch);
        }
    }
};

void checkReach(std::string_view stageId,
                const FigureParts& player,
                const Props::GuitarParts& guitar,
                const SeatedGuitarist& seated,
                const GuitarTrace& trace,
                Passage passage)
{
    auto how =
        GuitarPlaying {.part = {.style = GuitarStyle::SingleNotes}, .trace = &trace};
    auto stage = StagePose {findStage(stageId)->getModel()};
    auto worst = 0.f;
    auto fastest = 0.f;
    auto last = std::array<Vec3, 4> {};
    constexpr auto four =
        std::array {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

    for (int i = 0; passage.from + 0.01 * i < passage.to; ++i)
    {
        auto time = passage.from + 0.01 * i;
        auto pose = playGuitar(player, guitar, seated.guitar, seated.base, time, how, stage);
        auto fit = measureGuitar(player, guitar, seated.guitar, pose, time, how);
        worst = std::max(worst, fit.frettingMiss);

        for (std::size_t f = 0; f < 4; ++f)
        {
            auto tip = fingertipOf(player, pose, Side::Left, four[f]).centre;

            auto speed = i > 0 ? eacp::Maths::length(tip - last[f]) / 0.01f : 0.f;

            if (speed > 2.2f)
                std::printf("%.2f s, finger %d: %.2f m/s\n", time, static_cast<int>(f), speed);

            fastest = std::max(fastest, speed);

            last[f] = tip;
        }
    }

    std::printf("miss %.4f m, fastest fingertip %.2f m/s\n", worst, fastest);
    check(worst < 0.005f);
    check(fastest < 2.2f);
}

auto handReachesRiff = test("GuitarNotes/theHandReachesEveryNoteOfTheRiff") = []
{
    const auto& room = liveRoomStage();
    checkReach(liveRoomStageId,
               room.performers.guitarist,
               room.held.guitar,
               SeatedFrontHigh::seated(),
               SeatedFrontHigh::riff(),
               {5.85, 11.45});
};

auto handReachesSweeps = test("GuitarNotes/theHandReachesEveryNoteOfTheSweeps") = []
{
    const auto& room = controlRoomStage();
    checkReach(controlRoomStageId,
               room.performers.guitarist,
               room.redBrownGuitar,
               SeatedBodyFront::seated(),
               SeatedBodyFront::trace(),
               {119.12, 123.6});
};
} // namespace
