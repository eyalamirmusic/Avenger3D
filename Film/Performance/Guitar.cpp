#include "Film/Performance/Guitar.h"

#include "Film/Performance/TracedGuitar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace Avenger::Performance
{
using namespace Characters;

namespace
{
constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto toDegrees = 180.f / pi;

// From where thumb and finger hold the pick to its tip.
constexpr auto pickLength = 0.018f;

// From the pick's tip back to the wrist, along the hand.
constexpr auto handLength = 0.115f;

constexpr auto forearmRadius = 0.045f;
constexpr auto guitarBack = -0.022f;
constexpr auto hoverHeight = 0.009f;

float smooth(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float smoothTime(double from, double to, double value)
{
    return smooth(0.f, 1.f, static_cast<float>((value - from) / std::max(to - from, 1e-6)));
}

Vec3 mix(const Vec3& a, const Vec3& b, float amount)
{
    return a + (b - a) * amount;
}

TRS mix(const TRS& a, const TRS& b, float amount)
{
    return at(mix(a.translation, b.translation, amount),
              eacp::Maths::slerp(a.rotation, b.rotation, amount));
}

Vec3 pointIn(const TRS& place, const Vec3& point)
{
    return place.translation + place.rotation * point;
}

Vec3 pointOutOf(const TRS& place, const Vec3& point)
{
    return place.rotation.conjugate() * (point - place.translation);
}

float length(const Vec3& v)
{
    return std::sqrt(eacp::Maths::dot(v, v));
}

Vec3 unit(const Vec3& v)
{
    return v / std::max(length(v), 1e-6f);
}

// The same number for the same place in the song, 0 to 1.
float chance(int n, unsigned salt)
{
    auto x = static_cast<std::uint32_t>(n) * 0x9e3779b1u + salt * 0x85ebca6bu + 0x165667b1u;
    x = (x ^ (x >> 15)) * 0x2c1b3c6du;
    x = (x ^ (x >> 12)) * 0x297a2d39u;
    return static_cast<float>((x ^ (x >> 15)) & 0xffffffu) / static_cast<float>(0x1000000u);
}

int wrapped(int n, int size)
{
    return ((n % size) + size) % size;
}

int floorDivide(int n, int size)
{
    return (n - wrapped(n, size)) / size;
}

// ---------------------------------------------------------------------------
// The sixteenths, each moved onto the onset beside it: what is heard is when the
// pick is on the string.
class Clock
{
public:
    explicit Clock(const SongMap* given)
        : song(given ? *given : theSong())
        , step(song.getSixteenthDuration())
    {
        const auto& onsets = song.onsets(SongBand::Guitar);

        if (step <= 0.0 || onsets.empty())
            return;

        hasMusic = true;
        firstTime = onsets.front().time;
        lastTime = onsets.back().time;
        first = nearest(firstTime);
        last = nearest(lastTime);
    }

    float strengthOf(int n) const
    {
        auto onset = onsetOf(n);
        return onset ? std::max(onset->strength, 0.02f) : 0.f;
    }

    double timeOf(int n) const
    {
        constexpr auto farthest = 0.03;
        auto onset = onsetOf(n);
        auto usual = song.timeOfSixteenth(n);
        return onset && std::abs(onset->time - usual) < farthest ? onset->time : usual;
    }

    // Whole at every stroke. It stands still before the first and after the last.
    double phaseAt(double time) const
    {
        if (!hasMusic)
            return 0.0;

        auto n = static_cast<int>(std::floor((time - song.timeOfSixteenth(0.0)) / step));

        if (n < first - 1)
            return first - 1;

        if (n > last + 2)
            return last + 2;

        if (time < timeOf(n))
            --n;
        else if (time >= timeOf(n + 1))
            ++n;

        auto start = timeOf(n);
        auto phase = n + (time - start) / (timeOf(n + 1) - start);
        return std::clamp(phase, first - 1.0, last + 2.0);
    }

    // 0 where there is no music, 1 within it.
    float presenceAt(double time) const
    {
        if (!hasMusic)
            return 0.f;

        return smoothTime(firstTime - 0.6, firstTime + 0.4, time)
               * (1.f - smoothTime(lastTime, lastTime + 1.2, time));
    }

private:
    int nearest(double time) const
    {
        return static_cast<int>(std::lround((time - song.timeOfSixteenth(0.0)) / step));
    }

    // The strongest that is nearer to this sixteenth than to the others.
    std::optional<SongOnset> onsetOf(int n) const
    {
        if (!hasMusic || n < first || n > last)
            return {};

        auto usual = song.timeOfSixteenth(n);
        auto strongest = std::optional<SongOnset> {};
        auto next = song.nextOnset(SongBand::Guitar, usual - 0.5 * step);

        while (next && next->time <= usual + 0.5 * step)
        {
            if (!strongest || next->strength > strongest->strength)
                strongest = next;

            next = song.nextOnset(SongBand::Guitar, next->time);
        }

        return strongest;
    }

    const SongMap& song;
    double step = 0.0;
    double firstTime = 0.0, lastTime = 0.0;
    int first = 0, last = 0;
    bool hasMusic = false;
};

int strideOf(const GuitarPart& part)
{
    return std::max(part.stroke, 1);
}

int strokeAtOrBefore(const GuitarPart& part, int n)
{
    return floorDivide(n, strideOf(part)) * strideOf(part);
}

// How hard a stroke is played, 0 when it is left out.
float driveOf(const Clock& clock, const GuitarPart& part, int n)
{
    if (part.style == GuitarStyle::Resting || wrapped(n, strideOf(part)) != 0)
        return 0.f;

    auto strength = clock.strengthOf(n);

    if (strength > 0.f)
        return 0.35f + 0.65f * strength;

    return chance(n, 11u + part.variation) < part.fill ? 0.4f : 0.f;
}

// How much is being played about here, 0 to 1, without steps.
float busyAt(const Clock& clock, const GuitarPart& part, double phase)
{
    constexpr auto reach = 7;
    auto sum = 0.f;
    auto weights = 0.f;
    auto middle = static_cast<int>(std::floor(phase));

    for (int n = middle - reach; n <= middle + reach + 1; ++n)
    {
        auto away = static_cast<float>(std::abs(n - phase)) / static_cast<float>(reach + 1);
        auto weight = away < 1.f ? 0.5f + 0.5f * std::cos(pi * away) : 0.f;
        weights += weight;
        sum += driveOf(clock, part, n) > 0.f ? weight : 0.f;
    }

    return smooth(0.04f, 0.16f, sum / weights);
}

// ---------------------------------------------------------------------------
// The part the fretting hand plays, which nobody can hear out of the mix: made
// up from shapes that exist.

// Where one finger is. Without press it waits above the string.
struct Spot
{
    float string = 2.5f;
    float fret = 1.f;
    float press = 0.f;
};

// Index to little finger.
struct Grip
{
    std::array<Spot, 4> spots;
    float barre = 0.f;

    // The string a single note is on.
    int string = 2;
};

struct Shape
{
    std::array<int, 4> strings;
    std::array<int, 4> frets;
    bool isBarre = false;
};

// With real fret numbers: E minor, G, C, D, A minor, A.
constexpr auto openShapes = std::array {
    Shape {{-1, 1, 2, -1}, {0, 2, 2, 0}},
    Shape {{1, 0, 5, -1}, {2, 3, 3, 0}},
    Shape {{4, 2, 1, -1}, {1, 2, 3, 0}},
    Shape {{3, 5, 4, -1}, {2, 2, 3, 0}},
    Shape {{4, 2, 3, -1}, {1, 2, 2, 0}},
};

// From the index finger's fret: fifths on the sixth and fifth string, the two
// barre chords, a triad on the thin strings and an octave.
constexpr auto fifths = std::array {
    Shape {{0, -1, 1, 2}, {0, 0, 2, 2}},
    Shape {{1, -1, 2, 3}, {0, 0, 2, 2}},
};
constexpr auto movingShapes = std::array {
    Shape {{0, 3, 1, 2}, {0, 1, 2, 2}, true},
    Shape {{0, -1, 1, 2}, {0, 0, 2, 2}},
    Shape {{0, 4, 2, 3}, {0, 1, 2, 2}, true},
    Shape {{5, 4, 3, -1}, {0, 1, 2, 0}},
    Shape {{1, -1, 2, 3}, {0, 0, 2, 2}},
};

Grip gripOf(const Shape& shape, int base)
{
    auto grip = Grip {.barre = shape.isBarre ? 1.f : 0.f};

    for (std::size_t i = 0; i < 4; ++i)
    {
        auto isDown = shape.strings[i] >= 0;
        auto string = isDown ? static_cast<float>(shape.strings[i]) : 3.f;
        auto fret = base + (isDown ? shape.frets[i] : static_cast<int>(i));
        grip.spots[i] = {string, static_cast<float>(fret), isDown ? 1.f : 0.f};
    }

    return grip;
}

// The strongest stroke about the start of bar `k`, where its chord comes.
int changeOf(const Clock& clock, const GuitarPart& part, int k)
{
    auto size = std::max(part.change, 4);
    auto reach = size / 5;
    auto best = k * size;
    auto bestStrength = 0.f;

    for (int n = k * size - reach; n <= k * size + reach; ++n)
        if (auto strength = clock.strengthOf(n); strength > bestStrength)
        {
            best = n;
            bestStrength = strength;
        }

    return best;
}

Grip chordOf(const GuitarPart& part, int k)
{
    auto salt = 101u + 7u * part.variation;
    auto base = part.fret + part.wander * (2.f * chance(k, salt) - 1.f);
    auto fret = std::max(static_cast<int>(std::lround(base)), 1);
    auto pick = [&](const auto& shapes)
    {
        // Never the same one twice running.
        auto size = static_cast<int>(shapes.size());
        auto start = static_cast<int>(chance(floorDivide(k, 64), salt + 1u) * 97.f);
        auto step = size > 2 && chance(0, salt + 2u) < 0.5f ? 2 : 1;
        return shapes[static_cast<std::size_t>(wrapped(start + k * step, size))];
    };

    if (part.style == GuitarStyle::Muted)
        return gripOf(pick(fifths), fret);

    if (part.fret <= 4.f && chance(k, salt + 3u) < 0.62f)
        return gripOf(pick(openShapes), 0);

    return gripOf(pick(movingShapes), fret);
}

Grip mix(const Grip& a, const Grip& b, float amount)
{
    auto grip = amount < 0.5f ? a : b;
    grip.barre = std::lerp(a.barre, b.barre, amount);

    for (std::size_t i = 0; i < 4; ++i)
        grip.spots[i] = {std::lerp(a.spots[i].string, b.spots[i].string, amount),
                         std::lerp(a.spots[i].fret, b.spots[i].fret, amount),
                         std::lerp(a.spots[i].press, b.spots[i].press, amount)};

    return grip;
}

Grip chordAt(const Clock& clock, const GuitarPart& part, int n)
{
    auto k = floorDivide(n, std::max(part.change, 4));

    if (n < changeOf(clock, part, k))
        --k;
    else if (n >= changeOf(clock, part, k + 1))
        ++k;

    auto grip = chordOf(part, k);

    // The hand lets go and is on its way one sixteenth before.
    if (n + 1 == changeOf(clock, part, k + 1))
    {
        grip = mix(grip, chordOf(part, k + 1), 0.5f);
        grip.barre = 0.f;

        for (auto& spot: grip.spots)
            spot.press = 0.f;
    }

    return grip;
}

int leadLength(const GuitarPart& part)
{
    return std::max(part.change, 6);
}

// The lead hand's position; it moves in the last three strokes before the next.
int leadBase(const GuitarPart& part, int n)
{
    auto size = leadLength(part);
    auto group = floorDivide(n, size);
    auto baseOf = [&](int g)
    {
        return part.fret
               + part.wander * (2.f * chance(g, 211u + 7u * part.variation) - 1.f);
    };
    auto way = static_cast<float>(wrapped(n, size) - (size - 3)) / 3.f;
    auto base = std::lerp(baseOf(group), baseOf(group + 1), std::max(way, 0.f));
    return std::max(static_cast<int>(std::lround(base)), 1);
}

struct Note
{
    int finger = 0;
    int string = 2;
};

// Three notes to a string, up or down the strings.
Note leadNote(const GuitarPart& part, int n)
{
    constexpr auto patterns = std::array {
        std::array {0, 1, 3}, std::array {0, 2, 3}, std::array {0, 1, 2}, std::array {0, 1, 3}};
    auto size = leadLength(part);
    auto group = floorDivide(n, size);
    auto step = floorDivide(wrapped(n, size), strideOf(part));
    auto salt = 307u + 7u * part.variation;
    auto isRising = chance(group, salt) < 0.5f;
    auto start = isRising ? 1 + static_cast<int>(chance(group, salt + 1u) * 3.f)
                          : 5 - static_cast<int>(chance(group, salt + 1u) * 3.f);

    // Back again from the last string.
    auto walk = wrapped(start - 1 + (isRising ? 1 : -1) * (step / 3), 8);
    auto string = 1 + (walk > 4 ? 8 - walk : walk);
    auto pattern = patterns[static_cast<std::size_t>(chance(group, salt + 2u) * 3.99f)];
    auto place = static_cast<std::size_t>(isRising ? step % 3 : 2 - step % 3);
    return {pattern[place], string};
}

// The last stroke that was played: its note rings on.
int soundingStroke(const Clock& clock, const GuitarPart& part, int n)
{
    n = strokeAtOrBefore(part, n);

    for (int back = 0; back < 16; ++back)
        if (auto m = n - back * strideOf(part); driveOf(clock, part, m) > 0.f)
            return m;

    return n - wrapped(n, 16 * strideOf(part));
}

Grip leadAt(const Clock& clock, const GuitarPart& part, int n)
{
    auto sounding = soundingStroke(clock, part, n);
    auto note = leadNote(part, sounding);
    auto base = leadBase(part, n);
    auto grip = Grip {.string = note.string};

    for (int i = 0; i < 4; ++i)
    {
        // Above the string it has next.
        auto string = note.string;

        for (int ahead = 4; ahead > 0; --ahead)
            if (auto next = leadNote(part, sounding + ahead * strideOf(part)); next.finger == i)
                string = next.string;

        auto isDown = i == note.finger;
        grip.spots[static_cast<std::size_t>(i)] = {
            static_cast<float>(isDown ? note.string : string),
            static_cast<float>(base + i),
            isDown ? 1.f : 0.f};
    }

    return grip;
}

Grip gripAt(const Clock& clock, const GuitarPart& part, int n)
{
    if (part.style == GuitarStyle::SingleNotes)
        return leadAt(clock, part, n);

    if (part.style != GuitarStyle::Resting)
        return chordAt(clock, part, n);

    // Lying on the strings.
    auto grip = gripOf(movingShapes[1], std::max(static_cast<int>(part.fret), 1));

    for (auto& spot: grip.spots)
        spot.press = 0.55f;

    return grip;
}

// ---------------------------------------------------------------------------
// Both hands in the guitar's space, so that two parts can be blended.
struct HandsOnGuitar
{
    // As neckInHand() has it.
    TRS neck;
    std::array<Vec3, 4> tips;
    std::array<Vec3, 4> normals;
    std::array<float, 4> press {};
    float barre = 0.f;
    float fret = 1.f;

    // The pick's tip, how much of the stroke comes from the elbow, and how far
    // the hand is from its place by the pickups, towards the bridge.
    Vec3 pick;
    float fromElbow = 0.f;
    float towardsBridge = 0.f;
};

HandsOnGuitar mix(const HandsOnGuitar& a, const HandsOnGuitar& b, float amount)
{
    auto hands = a;
    hands.neck = mix(a.neck, b.neck, amount);

    for (std::size_t i = 0; i < 4; ++i)
    {
        hands.tips[i] = mix(a.tips[i], b.tips[i], amount);
        hands.normals[i] = unit(mix(a.normals[i], b.normals[i], amount));
        hands.press[i] = std::lerp(a.press[i], b.press[i], amount);
    }

    hands.barre = std::lerp(a.barre, b.barre, amount);
    hands.fret = std::lerp(a.fret, b.fret, amount);
    hands.pick = mix(a.pick, b.pick, amount);
    hands.fromElbow = std::lerp(a.fromElbow, b.fromElbow, amount);
    hands.towardsBridge = std::lerp(a.towardsBridge, b.towardsBridge, amount);
    return hands;
}

// Between two strings and two frets as well.
struct Contact
{
    Vec3 point, normal;
};

Contact contactOf(const Props::Fretboard& neck, const Spot& spot)
{
    auto string = std::clamp(spot.string, 0.f, 5.f);
    auto low = std::min(static_cast<int>(string), 4);
    auto share = string - static_cast<float>(low);
    auto fret = std::clamp(spot.fret, 1.f, static_cast<float>(neck.frets));
    auto point = mix(neck.fretPoint(low, fret), neck.fretPoint(low + 1, fret), share);
    auto normal = unit(mix(neck.normalAt(low, fret), neck.normalAt(low + 1, fret), share));
    return {point + normal * (hoverHeight * (1.f - spot.press)), normal};
}

std::size_t spotOfFinger(Side side, std::size_t finger)
{
    // A right hand that comes from below has its index finger near the body.
    return side == Side::Left ? finger : 3 - finger;
}

constexpr auto fingers =
    std::array {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

HandsOnGuitar handOn(const GuitarParts& guitar,
                     const HandSkeleton& skeleton,
                     const Grip& grip,
                     const GuitarPlaying& how)
{
    const auto& neck = guitar.fretboard;
    auto side = how.frettingSide;
    auto towardsNut = side == Side::Left ? 1.f : -1.f;
    auto hands = HandsOnGuitar {.barre = side == Side::Left ? grip.barre : 0.f,
                                .fret = grip.spots[0].fret};
    auto along = 0.f;
    auto across = 0.f;
    auto weights = 0.f;

    for (std::size_t i = 0; i < 4; ++i)
    {
        const auto& spot = grip.spots[spotOfFinger(side, i)];
        auto contact = contactOf(neck, spot);
        auto weight = 0.15f + spot.press;
        hands.tips[i] = contact.point;
        hands.normals[i] = contact.normal;
        hands.press[i] = spot.press;
        along += weight * (contact.point.x - towardsNut * frettingReach(skeleton, fingers[i]));
        across += weight * (contact.point.y - neck.origin.y);
        weights += weight;
    }

    // High up the hand has to come round the body's horn.
    auto high = smooth(13.f, 20.f, hands.fret);
    auto below = Vec3 {0.f, -towardsNut, 0.f};
    auto turn = turnZ(how.slant) * turnX(-22.f * high) * handTurn(below, {0.f, 0.f, -1.f});
    hands.neck = at({along / weights,
                     neck.origin.y + 0.35f * across / weights,
                     neck.origin.z + neck.top},
                    turn);
    return hands;
}

// A stroke of the pick: where it crosses, how far it swings, how deep it goes.
struct Stroke
{
    float string = 2.5f;
    float swing = 0.f;
    float depth = 0.f;
};

Stroke strokeOf(const Clock& clock, const GuitarPart& part, int n)
{
    auto drive = driveOf(clock, part, n);
    auto played = drive > 0.f ? 1.f : 0.f;

    if (part.style == GuitarStyle::SingleNotes)
    {
        auto note = leadNote(part, soundingStroke(clock, part, n));
        return {static_cast<float>(note.string),
                part.energy * (0.0015f + 0.0065f * drive),
                0.4f + 0.6f * played};
    }

    if (part.style == GuitarStyle::Muted)
        return {1.f, part.energy * (0.003f + 0.016f * drive), 0.3f + 0.7f * played};

    // The arm keeps swinging through the strokes that are left out, off the
    // strings.
    return {2.5f,
            part.energy * (drive > 0.f ? 0.022f + 0.014f * drive : 0.014f),
            played};
}

void addPicking(HandsOnGuitar& hands,
                const Clock& clock,
                const GuitarParts& guitar,
                const GuitarPart& part,
                double phase)
{
    auto stride = strideOf(part);
    auto n = strokeAtOrBefore(part, static_cast<int>(std::floor(phase)));
    auto share = static_cast<float>((phase - n) / stride);
    auto eased = smooth(0.f, 1.f, share);
    auto before = strokeOf(clock, part, n);
    auto after = strokeOf(clock, part, n + stride);
    auto busy = busyAt(clock, part, phase);

    auto string = std::lerp(std::lerp(before.string, after.string, eased), 3.f, 1.f - busy);
    auto swing = busy * std::lerp(before.swing, after.swing, eased);
    auto depth = std::lerp(before.depth, after.depth, eased);
    auto isStrum = part.style == GuitarStyle::Chords;
    auto isMuted = part.style == GuitarStyle::Muted || part.style == GuitarStyle::Resting;

    // Down on the even strokes, up on the others.
    auto way = wrapped(floorDivide(n, stride), 2) == 0 ? -1.f : 1.f;
    auto turnaround = std::sin(pi * share);
    auto low = std::min(static_cast<int>(string), 4);
    auto on = mix(guitar.pickPoints[static_cast<std::size_t>(low)],
                  guitar.pickPoints[static_cast<std::size_t>(low + 1)],
                  string - static_cast<float>(low));

    auto off = std::lerp(0.007f, -0.0012f, depth);
    off = std::lerp(0.004f, off, busy);
    hands.pick = on + Vec3 {0.f, way * swing * turnaround, off};
    hands.pick.z += (isStrum ? 0.1f : 0.f) * swing * turnaround * turnaround;
    hands.fromElbow = isStrum ? 0.8f : isMuted ? 0.25f : 0.f;
    hands.towardsBridge = std::lerp(0.03f, isMuted ? 0.034f : 0.f, busy);
}

HandsOnGuitar playedAt(const Clock& clock,
                       const FigureParts& player,
                       const GuitarParts& guitar,
                       const GuitarPlaying& how,
                       const GuitarPart& part,
                       double phase)
{
    const auto& skeleton = player.hand(how.frettingSide).skeleton;
    auto n = static_cast<int>(std::floor(phase));
    auto share = static_cast<float>(phase - n);
    auto from = handOn(guitar, skeleton, gripAt(clock, part, n), how);
    auto to = handOn(guitar, skeleton, gripAt(clock, part, n + 1), how);

    // The arm takes all the time there is, a finger waits and lands early.
    auto hands = mix(from, to, smooth(0.f, 0.96f, share));
    auto late = smooth(0.3f, 0.94f, share);

    for (std::size_t i = 0; i < 4; ++i)
    {
        auto travel = to.tips[i] - from.tips[i];
        travel.z = 0.f;
        auto arch = std::min(0.35f * length(travel), 0.008f) * std::sin(pi * late);
        hands.tips[i] = mix(from.tips[i], to.tips[i], late) + hands.normals[i] * arch;
        hands.press[i] = std::lerp(from.press[i], to.press[i], late);
    }

    addPicking(hands, clock, guitar, part, phase);
    return hands;
}

float weightOf(const GuitarMoment& moment, double time)
{
    return smoothTime(moment.from, moment.from + moment.ease, time)
           * (1.f - smoothTime(moment.to - moment.ease, moment.to, time));
}

// The one that is heard, when two are being blended.
const GuitarPart& partAt(const GuitarPlaying& how, double time)
{
    const auto* part = &how.part;

    for (const auto& moment: how.moments)
        if (weightOf(moment, time) > 0.5f)
            part = &moment.part;

    return *part;
}

HandsOnGuitar handsAt(const Clock& clock,
                      const FigureParts& player,
                      const GuitarParts& guitar,
                      const GuitarPlaying& how,
                      double time)
{
    auto phase = clock.phaseAt(time);
    auto hands = playedAt(clock, player, guitar, how, how.part, phase);

    for (const auto& moment: how.moments)
        if (auto weight = weightOf(moment, time); weight > 0.f)
            hands = mix(hands, playedAt(clock, player, guitar, how, moment.part, phase), weight);

    return hands;
}

// ---------------------------------------------------------------------------
// The hands on the arms.
float fretHand(const FigureParts& player,
               FigurePose& pose,
               const GuitarParts& guitar,
               const TRS& place,
               const HandsOnGuitar& hands,
               Side side)
{
    const auto& skeleton = player.hand(side).skeleton;
    const auto& neck = guitar.fretboard;
    auto shape = NeckShape {.width = 2.f * neck.halfWidth(hands.fret)};
    auto along = [&](std::size_t i)
    {
        auto x = pointOutOf(hands.neck, hands.tips[i]).x;
        return x - frettingReach(skeleton, fingers[i]);
    };
    auto stringOf = [&](std::size_t i)
    {
        auto distance = hands.tips[i].x - neck.origin.x;
        auto spread = 2.f * neck.stringYAt(0, distance);
        return 3.5f + 5.f * (hands.tips[i].y - neck.origin.y) / spread;
    };
    auto asked = std::array<FrettingFinger, 4> {};

    for (std::size_t i = 0; i < 4; ++i)
        asked[i] = {stringOf(i), along(i), 0.f};

    auto open = frettingHand(skeleton, asked, shape);
    pose.hand(side) = open;

    if (hands.barre > 0.f)
        pose.hand(side) =
            blended(open, barreHand(skeleton, {asked[1], asked[2], asked[3]}, shape), hands.barre);

    auto hand = pose.hand(side);
    auto neckPlace = combined(place, hands.neck);
    auto miss = 0.f;

    // Where a finger is too short for its string the whole hand helps out.
    for (int pass = 0; pass < 3; ++pass)
    {
        pose.hand(side) = hand;
        miss = holdAt(player, pose, side, neckPlace, neckInHand(skeleton, shape));

        for (std::size_t i = 0; i < 4; ++i)
        {
            auto point = pointIn(place, hands.tips[i]);
            auto normal = place.rotation * hands.normals[i];
            bendFingerTo(player, pose, side, fingers[i], point, normal);

            auto share = hands.press[i] * (i == 0 ? 1.f - hands.barre : 1.f);
            auto tip = fingertipOf(player, pose, side, fingers[i]);
            neckPlace.translation += (point + normal * tip.radius - tip.centre) * (0.6f * share);
        }
    }

    if (hands.barre > 0.f)
        pose.hand(side).finger(Finger::Index) =
            blended(pose.hand(side), hand, hands.barre).finger(Finger::Index);

    auto thumb = neck.thumbPoint(std::max(hands.fret + 0.6f, 1.f));
    bendFingerTo(player,
                 pose,
                 side,
                 Finger::Thumb,
                 pointIn(place, thumb),
                 place.rotation * Vec3 {0.f, 0.f, -1.f});
    return miss;
}

struct PickInSpace
{
    // As pickInHand() has it, in the guitar's space.
    TRS frame;
    Vec3 wrist;
};

PickInSpace pickOn(const GuitarParts& guitar, const HandsOnGuitar& hands)
{
    const auto& rest = guitar.forearmRest;
    auto middle = (guitar.pickPoints[2] + guitar.pickPoints[3]) * 0.5f;
    middle.x -= hands.towardsBridge;

    // The hand is straighter to the strings than the forearm.
    auto lean = 0.9f * std::atan2(middle.y - rest.y, middle.x - rest.x);
    auto along = Vec3 {std::cos(lean), std::sin(lean), 0.f};

    // The pick swings about the wrist, or about where the forearm lies.
    auto pivot = mix(middle - along * handLength, rest, hands.fromElbow);
    auto arm = middle - pivot;
    auto size = std::hypot(arm.x, arm.y);
    auto up = std::clamp((hands.pick.y - pivot.y) / size, -0.95f, 0.95f);
    auto swing = std::asin(up) - std::atan2(arm.y, arm.x);
    auto tip = Vec3 {pivot.x + size * std::cos(std::asin(up)), hands.pick.y, hands.pick.z};

    along = turnZ(swing * toDegrees) * along;
    auto down = unit(Vec3 {0.f, 0.f, -1.f} + along * 0.12f);
    auto frame = at(tip - down * pickLength, handTurn(down, along * -1.f));
    return {frame, tip - along * handLength + Vec3 {0.f, 0.f, 0.04f}};
}

float pickHandOn(const FigureParts& player,
                 FigurePose& pose,
                 const GuitarParts& guitar,
                 const TRS& place,
                 const HandsOnGuitar& hands)
{
    const auto& skeleton = player.right.skeleton;
    auto pick = pickOn(guitar, hands);
    auto lying = guitar.forearmRest + guitar.forearmNormal * forearmRadius;
    auto hint = pick.wrist + (lying - pick.wrist) * 2.6f;
    pose.right = pickHand(skeleton);
    return holdAt(player,
                  pose,
                  Side::Right,
                  combined(place, pick.frame),
                  pickInHand(skeleton),
                  {.elbowHint = pointIn(place, hint)});
}

// ---------------------------------------------------------------------------
// The body.
TRS jointOf(const FigureParts& player, const FigurePose& pose, Joint joint)
{
    auto placements = placementsOf(player.body.skeleton, pose.body);
    return combined(pose.place, placements[Characters::indexOf(joint)]);
}

bool isOnItsFeet(const FigureParts& player, const FigurePose& pose)
{
    const auto& skeleton = player.body.skeleton;
    return pose.body.pelvis.y > 0.8f * (skeleton.thigh + skeleton.shin + skeleton.ankleHeight);
}

// Puts a foot back where the base pose has it, with the heel up a little.
void keepFoot(const FigureParts& player,
              FigurePose& pose,
              const FigurePose& base,
              Side side,
              float heelUp)
{
    const auto& skeleton = player.body.skeleton;
    auto foot = placementsOf(skeleton, base.body)[Characters::indexOf(
        on(side, Joint::LeftFoot))];
    auto sole = Vec3 {0.f, -skeleton.ankleHeight, 0.f};
    auto ball = Vec3 {0.f, -skeleton.ankleHeight, 0.125f * skeleton.scale};
    auto turn = foot.rotation * turnX(heelUp);
    auto position = pointIn(foot, ball) + turn * (sole - ball);
    placeFoot(skeleton, pose.body, side, {.position = position, .rotation = turn});
}

FigurePose alive(const FigureParts& player,
                 const FigurePose& base,
                 const Clock& clock,
                 const GuitarPlaying& how,
                 double time)
{
    auto pose = base;
    auto beat = static_cast<float>((clock.phaseAt(time) - how.beatOffset) / 4.0);
    auto rock = how.rock * clock.presenceAt(time);
    auto breath = std::sin(2.f * pi * static_cast<float>(std::fmod(time, 4.1) / 4.1));

    // Down on the beat, over two beats sideways, over eight round.
    auto bob = 0.5f - 0.5f * std::cos(2.f * pi * beat);
    leanTorso(pose.body,
              how.bow + 0.35f * breath - 1.3f * rock * bob,
              0.9f * rock * std::sin(0.5f * pi * beat),
              1.1f * rock * std::sin(0.25f * pi * beat));

    auto isStanding = isOnItsFeet(player, base);

    if (isStanding)
    {
        pose.body.pelvis.x += 0.011f * rock * std::sin(0.5f * pi * beat);
        pose.body.pelvis.y -= 0.006f * rock * (1.f - bob);
        keepFoot(player, pose, base, Side::Left, 0.f);
    }

    if (isStanding || how.footTap > 0.f)
        keepFoot(player, pose, base, Side::Right, how.footTap * rock * bob);

    return pose;
}

// Lids, once in about four seconds.
float blinkOf(double time)
{
    constexpr auto usual = 3.9;
    auto slot = static_cast<int>(std::floor(time / usual));
    auto start = usual * (slot + 0.1 + 0.7 * chance(slot, 401u));
    return blinkAt(time - start);
}

struct Gaze
{
    Vec3 direction;
    FacePose face;
};

Gaze gazeAt(const Clock& clock,
            const FigureParts& player,
            const FigurePose& pose,
            const GuitarParts& guitar,
            const TRS& place,
            const GuitarPlaying& how,
            double time)
{
    auto points = pointsOf(player, pose);
    auto eyes = (points.eyes[0] + points.eyes[1]) * 0.5f;
    auto directionTo = [&](GuitarLook look, const Vec3& point)
    {
        if (look == GuitarLook::Ahead)
            return pose.place.rotation * Vec3 {0.f, 0.f, 1.f};

        if (look == GuitarLook::Point)
            return unit(point - eyes);

        if (look == GuitarLook::PickingHand)
            return unit(pointIn(place, guitar.pickPoints[2]) - eyes);

        // The eyes do not run after every finger.
        auto sum = Vec3 {};
        auto weights = 0.f;

        for (int i = -4; i <= 4; ++i)
        {
            auto weight = 0.5f + 0.5f * std::cos(pi * static_cast<float>(i) / 5.f);
            auto when = time + 0.16 * i;
            auto hand = how.trace
                            ? tracedTouch(*how.trace, guitar, when, 1).point
                            : handsAt(clock, player, guitar, how, when).neck.translation;
            sum += hand * weight;
            weights += weight;
        }

        return unit(pointIn(place, sum / weights) - eyes);
    };

    auto gaze = Gaze {directionTo(how.look, how.lookPoint), pose.face};

    for (const auto& glance: how.glances)
    {
        auto amount = smoothTime(glance.from, glance.from + glance.ease, time)
                      * (1.f - smoothTime(glance.to - glance.ease, glance.to, time));

        if (amount <= 0.f)
            continue;

        gaze.direction =
            unit(mix(gaze.direction, directionTo(glance.at, glance.point), amount));

        if (glance.face)
            gaze.face = blend(gaze.face, *glance.face, amount);
    }

    return gaze;
}

void lookAndNod(const Clock& clock,
                const FigureParts& player,
                FigurePose& pose,
                const GuitarParts& guitar,
                const TRS& place,
                const GuitarPlaying& how,
                double time)
{
    auto gaze = gazeAt(clock, player, pose, guitar, place, how, time);
    auto points = pointsOf(player, pose);
    auto eyes = (points.eyes[0] + points.eyes[1]) * 0.5f;
    pose.face = gaze.face;
    lookAt(player, pose, eyes + gaze.direction * 0.7f, {.chest = 0.f, .head = 0.85f});

    auto lids = FacePose {};
    lids.lids[0] = lids.lids[1] = blinkOf(time);
    pose.face = added(pose.face, lids);

    auto beat = static_cast<float>((clock.phaseAt(time) - how.beatOffset) / 4.0);
    auto busy = busyAt(clock, partAt(how, time), clock.phaseAt(time));
    auto nod = 2.6f * how.rock * clock.presenceAt(time) * (0.4f + 0.6f * busy);
    pose.body[Joint::Head] = pose.body[Joint::Head] * turnX(nod * std::cos(2.f * pi * beat));
}

// ---------------------------------------------------------------------------
// The guitar on the body.

// The shirt as flat ovals on the spine's joints.
struct TorsoPart
{
    Joint joint;
    float from, to;
    float halfWidth, halfDepth;
};

constexpr auto torso = std::array {TorsoPart {Joint::SpineLow, -0.1f, 0.11f, 0.175f, 0.127f},
                                   TorsoPart {Joint::SpineMid, 0.f, 0.12f, 0.165f, 0.115f},
                                   TorsoPart {Joint::Chest, 0.f, 0.12f, 0.174f, 0.12f}};

// From the guitar's back to the shirt along the body's front, the least of it.
float bodyGap(const FigureParts& player, const FigurePose& pose, const TRS& place)
{
    const auto& skeleton = player.body.skeleton;
    auto joints = placementsOf(skeleton, pose.body);
    auto wide = 1.f + 0.11f * skeleton.shape.build;
    auto belly = std::max(skeleton.shape.build, 0.f);
    auto least = 0.2f;

    for (const auto& part: torso)
    {
        auto joint = combined(pose.place, joints[Characters::indexOf(part.joint)]);
        auto halfWidth = part.halfWidth * wide * skeleton.scale;
        auto swell = part.joint == Joint::Chest ? 0.01f : 0.05f;
        auto halfDepth = (part.halfDepth * wide + swell * belly) * skeleton.scale;

        for (int i = 0; i <= 10; ++i)
            for (int j = 0; j <= 5; ++j)
            {
                auto x = -0.22f + 0.05f * static_cast<float>(i);
                auto y = -0.02f + 0.05f * static_cast<float>(j);
                auto local = pointOutOf(joint, pointIn(place, {x, y, guitarBack}));
                auto side = local.x / halfWidth;

                if (local.y < part.from || local.y > part.to || std::abs(side) >= 1.f)
                    continue;

                least = std::min(least, local.z - halfDepth * std::sqrt(1.f - side * side));
            }
    }

    return least;
}

struct ThighTop
{
    Vec3 start, along, up;
};

ThighTop rightThigh(const FigureParts& player, const FigurePose& pose)
{
    auto hip = jointOf(player, pose, Joint::RightThigh);
    auto knee = jointOf(player, pose, Joint::RightShin).translation;
    auto along = knee - hip.translation;
    auto up = hip.rotation * Vec3 {0.f, 0.f, 1.f};
    auto thickness = 0.078f * player.body.skeleton.girth;
    return {hip.translation + up * thickness, along, up};
}

Quat bodyTurn(const FigureParts& player, const FigurePose& pose, GuitarPosture posture)
{
    return posture == GuitarPosture::LyingBack
               ? jointOf(player, pose, Joint::SpineMid).rotation
               : pose.place.rotation;
}

// Where the guitar's origin has to be for this turn of it.
Vec3 againstBody(const FigureParts& player,
                 const FigurePose& pose,
                 const Quat& turn,
                 const GuitarHold& hold)
{
    constexpr auto clearance = 0.004f;
    auto body = bodyTurn(player, pose, hold.posture);

    if (hold.posture == GuitarPosture::Seated)
    {
        auto thigh = rightThigh(player, pose);
        auto ahead = body * Vec3 {0.f, 0.f, 1.f};
        auto perStep = std::max(eacp::Maths::dot(thigh.along, ahead), 0.15f);
        auto share = 0.4f;

        for (int i = 0; i < 5; ++i)
        {
            auto gap = bodyGap(player, pose, at(thigh.start + thigh.along * share, turn));
            share = std::clamp(share + (clearance - gap) / perStep, 0.1f, 0.9f);
        }

        return thigh.start + thigh.along * share;
    }

    auto hips = jointOf(player, pose, Joint::Pelvis).translation;
    auto forwards = 0.2f;
    auto position = [&]
    { return hips + body * Vec3 {hold.across, hold.height, forwards}; };

    for (int i = 0; i < 5; ++i)
        forwards += clearance - bodyGap(player, pose, at(position(), turn));

    return position();
}

FigurePose settledAt(const FigureParts& player,
                     const Vec3& position,
                     float facing,
                     const GuitarHold& hold)
{
    if (hold.posture == GuitarPosture::Seated)
        return seatAt(player,
                      {.seat = position,
                       .facing = facing,
                       .lean = hold.lean.value_or(14.f),
                       .floorHeight = hold.floorHeight});

    if (hold.posture == GuitarPosture::Standing)
        return standAt(player,
                       {.position = {position.x, hold.floorHeight, position.z},
                        .facing = facing,
                        .options = {.stance = 0.27f},
                        .lean = hold.lean.value_or(3.f)});

    auto lying = lieBack(player.body.skeleton,
                         {.recline = hold.recline, .seatHeight = position.y - hold.floorHeight});
    return poseAt({position.x, hold.floorHeight, position.z}, facing, lying);
}

// How far string `s` is out, `since` seconds after a stroke.
float ringingAt(int s, float since, float dyingIn)
{
    return std::exp(-since / dyingIn)
           * std::sin(2.f * pi * (19.f + 2.3f * static_cast<float>(s)) * since);
}

void shakeStrings(const Clock& clock,
                  const GuitarParts& guitar,
                  const GuitarPart& part,
                  const GuitarTrace* trace,
                  double time,
                  StagePose& stage)
{
    // Whether the pick's path has it on this string at the time of a stroke.
    auto isTracedOn = [&](double strokeTime, int s)
    {
        auto tip = tracedPickTip(*trace, guitar, strokeTime);
        auto gap = guitar.pickPoints[0].y - guitar.pickPoints[1].y;
        return std::abs(tip.y - guitar.pickPoints[static_cast<std::size_t>(s)].y) < 0.5f * gap;
    };

    if (trace && !trace->strokes.empty())
    {
        auto swings = std::array<float, Props::guitarStringCount> {};

        for (const auto& stroke: trace->strokes)
        {
            auto since = static_cast<float>(time - stroke.time);

            for (int s = 0; s < Props::guitarStringCount; ++s)
                if (since >= 0.f && since < 1.f && isTracedOn(stroke.time, s))
                    swings[static_cast<std::size_t>(s)] =
                        std::min(part.energy, 1.f) * ringingAt(s, since, 0.24f);
        }

        for (std::size_t s = 0; s < swings.size(); ++s)
            stage.turn(guitar.strings[s], turnZ(0.2f * swings[s]));

        return;
    }

    auto last = strokeAtOrBefore(part, static_cast<int>(std::floor(clock.phaseAt(time))));

    for (int s = 0; s < Props::guitarStringCount; ++s)
    {
        auto swing = 0.f;

        for (int back = 0; back < 4; ++back)
        {
            auto n = last - back * strideOf(part);
            auto drive = driveOf(clock, part, n);
            auto since = static_cast<float>(time - clock.timeOf(n));

            if (drive <= 0.f || since < 0.f)
                continue;

            auto isHit = trace ? isTracedOn(clock.timeOf(n), s)
                         : part.style == GuitarStyle::SingleNotes
                             ? leadNote(part, n).string == s
                             : part.style != GuitarStyle::Muted || s < 3;
            auto ringing = part.style == GuitarStyle::Muted ? 0.05f : 0.24f;

            if (isHit)
                swing += drive * ringingAt(s, since, ringing);
        }

        stage.turn(guitar.strings[static_cast<std::size_t>(s)], turnZ(0.2f * swing));
    }
}

// The pick's own axes in pickInHand()'s frame.
Quat pickTurn()
{
    return handTurn({1.f, 0.f, 0.f}, {0.f, 0.f, 1.f});
}

// -1 to 1 through the strokes of a traced hand: down on the even sixteenths, up
// on the others, over the string at each.
float tracedStrokeAt(const Clock& clock, const GuitarPart& part, double time)
{
    auto phase = clock.phaseAt(time);
    return busyAt(clock, part, phase) * -std::sin(pi * static_cast<float>(std::fmod(phase, 2.0)));
}

// Both hands of playGuitar(), after a trace.
void playTraced(const FigureParts& player,
                FigurePose& pose,
                const GuitarParts& guitar,
                const TRS& place,
                const GuitarPlaying& how,
                const Clock& clock,
                double time,
                StagePose& stage)
{
    const auto& trace = *how.trace;

    if (how.isFretting)
        fretTraced(player, pose, guitar, place, trace, time);

    if (!how.isPicking)
        return;

    auto stroke = trace.strokes.empty() ? tracedStrokeAt(clock, how.part, time)
                                        : tracedStroke(trace, time);
    auto held = pickTraced(player, pose, guitar, place, trace, time, stroke);
    shakeStrings(clock, guitar, how.part, &trace, time, stage);

    // Most of the pick is inside the fist, so it is drawn smaller about its tip.
    constexpr auto size = 0.65f;

    if (how.pick.isValid())
        stage.place(how.pick,
                    combined(held, at({0.f, 0.f, pickLength * (1.f - size)}, pickTurn(), size)));
}

// The most a pressed fingertip is off its place, in metres.
float tracedMiss(const FigureParts& player,
                 const FigurePose& played,
                 const GuitarParts& guitar,
                 const TRS& place,
                 const GuitarTrace& trace,
                 double time)
{
    auto worst = 0.f;

    for (std::size_t i = 0; i < fingers.size(); ++i)
    {
        auto touch = tracedTouch(trace, guitar, time, i);

        if (touch.press < 0.99f)
            continue;

        auto tip = fingertipOf(player, played, Side::Left, fingers[i]);
        auto wanted = pointIn(place, touch.point + touch.normal * tip.radius);
        worst = std::max(worst, length(tip.centre - wanted));
    }

    return worst;
}
} // namespace

TRS holdGuitar(const FigureParts& player,
               const GuitarParts&,
               const FigurePose& base,
               double filmTime,
               const GuitarPlaying& how,
               const GuitarHold& hold)
{
    auto pose = alive(player, base, Clock {how.song}, how, filmTime);
    auto turn = bodyTurn(player, pose, hold.posture) * turnY(-hold.forward)
                * turnZ(hold.rise) * turnX(-hold.faceUp);
    return at(againstBody(player, pose, turn, hold), turn);
}

FigurePose guitaristAt(const FigureParts& player,
                       const GuitarParts&,
                       const TRS& guitarPlace,
                       const GuitarHold& hold)
{
    auto neck = guitarPlace.rotation * Vec3 {1.f, 0.f, 0.f};
    auto facing =
        hold.facing.value_or(std::atan2(-neck.z, neck.x) * toDegrees + hold.forward);
    auto fitted = hold;
    auto seat = guitarPlace.translation;
    seat.y = hold.seatHeight.value_or(guitarPlace.translation.y - 0.16f);

    for (int i = 0; i < 12; ++i)
    {
        auto base = settledAt(player, seat, facing, fitted);

        if (hold.posture == GuitarPosture::Standing)
            fitted.height = guitarPlace.translation.y
                            - jointOf(player, base, Joint::Pelvis).translation.y;

        auto off = guitarPlace.translation
                   - againstBody(player, base, guitarPlace.rotation, fitted);

        if (hold.seatHeight || hold.posture == GuitarPosture::Standing)
            off.y = 0.f;

        seat += off;
    }

    return settledAt(player, seat, facing, fitted);
}

FigurePose playGuitar(const FigureParts& player,
                      const GuitarParts& guitar,
                      const TRS& guitarPlace,
                      const FigurePose& base,
                      double filmTime,
                      const GuitarPlaying& how,
                      StagePose& stage)
{
    auto clock = Clock {how.song};
    auto pose = alive(player, base, clock, how, filmTime);
    lookAndNod(clock, player, pose, guitar, guitarPlace, how, filmTime);

    if (how.trace)
    {
        playTraced(player, pose, guitar, guitarPlace, how, clock, filmTime, stage);
        return pose;
    }

    auto hands = handsAt(clock, player, guitar, how, filmTime);

    if (how.isFretting)
        fretHand(player, pose, guitar, guitarPlace, hands, how.frettingSide);

    if (how.isPicking)
    {
        pickHandOn(player, pose, guitar, guitarPlace, hands);
        shakeStrings(clock, guitar, partAt(how, filmTime), nullptr, filmTime, stage);

        if (how.pick.isValid())
        {
            auto held = heldIn(player, pose, Side::Right, pickInHand(player.right.skeleton));
            stage.place(how.pick, combined(held, at({}, pickTurn())));
        }
    }

    return pose;
}

NodeHandle addWornStrap(StageBuilder& builder,
                        const FigureParts& player,
                        const FigurePose& pose,
                        const GuitarParts& guitar,
                        const TRS& guitarPlace,
                        const Props::StrapOptions& options)
{
    const auto& skeleton = player.body.skeleton;
    auto size = skeleton.scale;
    auto wide = 1.f + 0.11f * skeleton.shape.build;
    auto shoulder = pointsOf(player, pose).shoulderTops[0];
    auto chest = jointOf(player, pose, Joint::Chest);

    // How far the shirt is from the spine there, folds and all; it is boxier
    // than an oval.
    auto depthOf = [&](const TorsoPart& part, float side)
    {
        auto round = std::pow(1.f - std::pow(std::min(std::abs(side), 1.f), 2.35f), 0.4255f);
        return (part.halfDepth * wide * round + 0.018f) * size;
    };

    // `side` is -1 to 1 across the back.
    auto onBack = [&](const TorsoPart& part, float side, float y)
    {
        // The cloth hangs from the shoulder blades, clear of the spine.
        auto depth = depthOf(part, side) + 0.02f * size;
        auto local = Vec3 {side * part.halfWidth * wide * size, y, -depth};
        return pointIn(jointOf(player, pose, part.joint), local);
    };

    // Straight from the horn to the shoulder, but outside the shirt.
    auto horn = pointIn(guitarPlace, guitar.hornButton);
    auto onFront = [&](float share)
    {
        auto local = pointOutOf(chest, mix(horn, shoulder, share));
        auto depth = depthOf(torso[2], local.x / (torso[2].halfWidth * wide * size));
        local.z = std::max(local.z, depth * smooth(1.05f, 0.7f, share));
        return pointIn(chest, local);
    };

    auto up = chest.rotation * Vec3 {0.f, 1.f, 0.f};
    auto top = shoulder + up * 0.004f;
    auto blade = onBack(torso[2], 0.42f, 0.09f);

    // Points close to the top on both sides, or the curve arches off it.
    auto path = Vector<Vec3> {onFront(0.35f),
                              onFront(0.65f),
                              onFront(0.88f),
                              top,
                              mix(top, blade, 0.35f) + up * 0.008f,
                              blade,
                              onBack(torso[1], 0.f, 0.06f),
                              onBack(torso[0], -0.6f, 0.05f),
                              onBack(torso[0], -0.97f, 0.f)};
    auto worn = options;
    worn.path = {};

    for (const auto& point: path)
        worn.path.add(pointOutOf(guitarPlace, point));

    return Props::addGuitarStrap(
        builder, guitar, pointOutOf(guitarPlace, shoulder), worn);
}

GuitarFit measureGuitar(const FigureParts& player,
                        const GuitarParts& guitar,
                        const TRS& guitarPlace,
                        const FigurePose& played,
                        double filmTime,
                        const GuitarPlaying& how)
{
    auto fit = GuitarFit {.body = bodyGap(player, played, guitarPlace)};
    auto thigh = rightThigh(player, played);
    fit.lap = eacp::Maths::dot(guitarPlace.translation - thigh.start, thigh.up);

    if (how.trace)
    {
        fit.frettingMiss =
            tracedMiss(player, played, guitar, guitarPlace, *how.trace, filmTime);
        return fit;
    }

    auto hands = handsAt(Clock {how.song}, player, guitar, how, filmTime);

    for (std::size_t i = 0; how.isFretting && i < 4; ++i)
    {
        if (hands.press[i] < 0.99f || (i == 0 && hands.barre > 0.f))
            continue;

        auto tip = fingertipOf(player, played, how.frettingSide, fingers[i]);
        auto wanted = pointIn(guitarPlace, hands.tips[i] + hands.normals[i] * tip.radius);
        fit.frettingMiss = std::max(fit.frettingMiss, length(tip.centre - wanted));
    }

    if (how.isPicking)
    {
        auto held = heldIn(player, played, Side::Right, pickInHand(player.right.skeleton));
        auto wanted = pointIn(combined(guitarPlace, pickOn(guitar, hands).frame),
                              {0.f, 0.f, pickLength});
        fit.pickingMiss = length(pointIn(held, {0.f, 0.f, pickLength}) - wanted);

        auto elbow = jointOf(player, played, Joint::RightForearm).translation;
        auto wrist = jointOf(player, played, Joint::RightHand).translation;
        auto rest = pointIn(guitarPlace, guitar.forearmRest);
        auto along = wrist - elbow;
        auto share = std::clamp(eacp::Maths::dot(rest - elbow, along)
                                    / eacp::Maths::dot(along, along),
                                0.f,
                                1.f);
        fit.forearm = length(elbow + along * share - rest);
    }

    return fit;
}

Vector<double> guitarStrokes(double from, double to, const GuitarPlaying& how)
{
    auto clock = Clock {how.song};
    auto times = Vector<double> {};

    if (how.trace && !how.trace->strokes.empty())
    {
        for (const auto& stroke: how.trace->strokes)
            if (stroke.time >= from && stroke.time < to)
                times.add(stroke.time);

        return times;
    }

    auto last = static_cast<int>(std::ceil(clock.phaseAt(to)));

    for (int n = static_cast<int>(std::floor(clock.phaseAt(from))); n <= last; ++n)
    {
        auto time = clock.timeOf(n);

        if (time >= from && time < to && driveOf(clock, partAt(how, time), n) > 0.f)
            times.add(time);
    }

    return times;
}
} // namespace Avenger::Performance
