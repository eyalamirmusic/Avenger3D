#include "Film/Performance/Tablet.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>

namespace Avenger::Performance
{
namespace
{
using namespace Characters;
using namespace Props;

constexpr auto sides = std::array {Side::Left, Side::Right};
constexpr auto fingers = std::array {
    Finger::Thumb, Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

// Between two touches of one finger, and a finger's time to come down or go up.
constexpr auto quickestLift = 0.07;
constexpr auto travelTime = 0.17;

// How far a hand lets its fingers do the reaching before it moves itself.
constexpr auto handSlack = 0.008f;

constexpr auto smallestGap = 0.02;

float eased(float share)
{
    share = std::clamp(share, 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float eased(double time, double from, double to)
{
    return eased(static_cast<float>((time - from) / (to - from)));
}

Vec3 between(const Vec3& a, const Vec3& b, float share)
{
    return a + (b - a) * share;
}

float mixed(float a, float b, float share)
{
    return a + (b - a) * share;
}

// 0 to 1, always the same for the same seed.
float chance(std::uint32_t seed, std::uint32_t salt)
{
    auto x = seed * 0x9e3779b9u + salt * 0x85ebca6bu + 0x27d4eb2fu;
    x = (x ^ (x >> 15)) * 0x2c1b3c6du;
    x = (x ^ (x >> 12)) * 0x297a2d39u;
    x ^= x >> 15;
    return static_cast<float>(x >> 8) / 16777216.f;
}

std::uint32_t seedOf(double time)
{
    return static_cast<std::uint32_t>(std::llround(std::max(time, 0.0) * 1000.0));
}

std::size_t indexOf(Side side)
{
    return side == Side::Left ? 0 : 1;
}

// ---------------------------------------------------------------------------
// The hand over the glass, in the tablet's space.

struct HandForm
{
    HandForm(const HandParts& hand, const TabletHand& options, TabletStyle style)
        : skeleton(hand.skeleton)
        , turn(turnY(180.f - options.angle) * turnX(style == TabletStyle::Chords ? 11.f : 15.f))
    {
        auto flat = flatHand();

        for (auto& finger: flat.fingers)
            finger.curl = {19.f, 20.f, 10.f};

        // Tucked in to play, out of the way to rest.
        flat.thumb = {.opposition = 42.f, .spread = 12.f, .curl = {4.f, 12.f, 12.f}};
        reaching = flat;
        flat.thumb = {.opposition = 26.f, .spread = 34.f, .curl = {0.f, 8.f, 10.f}};

        auto lead = blended(relaxedHand(), flat, 0.35f);
        lead.fingers[0].curl = {4.f, 30.f, 16.f};
        lead.fingers[1].curl = {9.f, 38.f, 22.f};
        lead.fingers[2].curl = {14.f, 43.f, 25.f};
        lead.fingers[3].curl = {15.f, 42.f, 25.f};

        if (style == TabletStyle::Chords)
            resting = flat;
        else
            resting = blended(lead, pointingHand(), style == TabletStyle::Pointing ? 1.f : 0.25f);

        // The thumbs of two hands side by side need their room.
        if (style == TabletStyle::Chords)
            resting.thumb.spread = 20.f;

        if (style == TabletStyle::Pointing)
        {
            resting = fistHand();
            resting.fingers[0].curl = {8.f, 20.f, 10.f};
            resting.thumb = {.opposition = 38.f, .spread = 30.f, .curl = {6.f, 34.f, 40.f}};
        }

        auto middle = fingertip(skeleton, flat, Finger::Middle);
        reference = turn * middle.centre;
        radius = middle.radius;

        for (auto finger: fingers)
        {
            auto offset = turn * fingertip(skeleton, reaching, finger).centre - reference;
            offsets[size_t(finger)] = {offset.x, 0.f, offset.z};
        }
    }

    // Where the wrist is when the middle finger's natural place is `anchor`.
    TRS wristOver(const Vec3& anchor, float height) const
    {
        return at(anchor + Vec3 {0.f, radius + height, 0.f} - reference, turn);
    }

    HandSkeleton skeleton;
    Quat turn;
    HandPose reaching;
    HandPose resting;
    Vec3 reference;
    float radius = 0.f;

    // Each fingertip's natural place on the glass from the middle one's.
    PerFinger<Vec3> offsets {};
};

// ---------------------------------------------------------------------------
// Roles.

struct RoleWeights
{
    float& operator[](TabletRole role) { return values[size_t(role)]; }
    float operator[](TabletRole role) const { return values[size_t(role)]; }

    // Always 1 together.
    void mix(TabletRole role, float share)
    {
        for (auto& value: values)
            value *= 1.f - share;

        (*this)[role] += share;
    }

    std::array<float, 5> values {};
};

RoleWeights givenRoles(const TabletPlaying& how, Side side, double time)
{
    auto weights = RoleWeights {};
    weights[handOf(how, side).role] = 1.f;

    for (const auto& moment: how.moments)
    {
        if (moment.hand != side)
            continue;

        auto half = std::max(0.5 * moment.ease, 0.02);
        auto share = eased(time, moment.from - half, moment.from + half)
                     * (1.f - eased(time, moment.to - half, moment.to + half));
        weights.mix(moment.role, share);
    }

    return weights;
}

// ---------------------------------------------------------------------------
// What is played.

struct Planned : TabletTouchPlayed
{
    // Nobody could tell which one the footage shows, or the music asked for it.
    bool choosesFinger = true;
};

using Touches = std::vector<Planned>;

Side handFor(const TabletTouchSeen& touch, const TabletPlaying& how)
{
    if (touch.hand)
        return *touch.hand;

    auto leftPlays = givenRoles(how, Side::Left, touch.start)[TabletRole::Plays] > 0.5f;
    auto rightPlays = givenRoles(how, Side::Right, touch.start)[TabletRole::Plays] > 0.5f;

    if (leftPlays != rightPlays)
        return leftPlays ? Side::Left : Side::Right;

    return touch.at.x < 0.5f * (how.left.toX + how.right.fromX) ? Side::Left : Side::Right;
}

struct Beat
{
    double time = 0.0;
    float strength = 0.f;
};

// The side parts' onsets, those of the whole mix between them, and sixteenths
// where both leave a hole.
std::vector<Beat> beatsOf(const SongMap& song, double from, double to)
{
    auto beats = std::vector<Beat> {};

    for (auto band: {SongBand::Wide, SongBand::Full})
        for (const auto& onset: song.onsets(band))
            if (onset.time >= from && onset.time <= to)
                beats.push_back({onset.time, onset.strength});

    auto step = song.getSixteenthDuration();

    if (step > 0.0)
    {
        auto origin = song.timeOfSixteenth(0.0);
        auto first = std::ceil((std::max(from, 0.0) - origin) / step);
        auto last = std::floor((std::min(to, song.getDuration()) - origin) / step);

        for (auto n = first; n <= last; n += 1.0)
        {
            auto time = song.timeOfSixteenth(n);

            if (song.energy(SongBand::Full, time) > 0.02f)
                beats.push_back({time, -1.f});
        }
    }

    // Onsets first where they meet a sixteenth.
    std::sort(beats.begin(),
              beats.end(),
              [](const Beat& a, const Beat& b) { return a.time < b.time; });

    auto kept = std::vector<Beat> {};

    for (std::size_t i = 0; i < beats.size(); ++i)
    {
        const auto& beat = beats[i];

        if (beat.strength < 0.f)
        {
            auto isNear = [&](const Beat& other)
            { return other.strength >= 0.f && std::abs(other.time - beat.time) < 0.2; };
            auto first = i > 6 ? i - 6 : 0;
            auto last = std::min(i + 7, beats.size());

            if (std::any_of(beats.begin() + static_cast<std::ptrdiff_t>(first),
                            beats.begin() + static_cast<std::ptrdiff_t>(last),
                            isNear))
                continue;

            kept.push_back({beat.time, 0.3f});
            continue;
        }

        if (!kept.empty() && beat.time - kept.back().time < 0.08)
        {
            kept.back().strength = std::max(kept.back().strength, beat.strength);
            continue;
        }

        kept.push_back(beat);
    }

    return kept;
}

// The keys of a minor pentatonic in the hand's part of the screen, low to high.
std::vector<int> scaleFor(const TabletPlaying& how, Side side)
{
    constexpr auto isInScale = std::array {
        false, true, false, false, true, false, true, false, true, false, false, true};
    const auto& hand = handOf(how, side);
    auto range = ipadKeys(how.screen);
    auto keys = std::vector<int> {};

    for (auto key = range.first; key <= range.last; ++key)
    {
        auto box = ipadKeyBox(how.screen, key);
        auto x = box.centre().x;

        if (isInScale[size_t(key % 12)] && box.width > 25.f && x >= hand.fromX && x <= hand.toX)
            keys.push_back(key);
    }

    return keys;
}

Vec2 pointOnKey(IPadScreen screen, int key, float share)
{
    auto box = ipadKeyBox(screen, key);
    auto down = isBlackKey(key) ? mixed(0.6f, 0.85f, share) : mixed(0.2f, 0.55f, share);
    return {box.centre().x, box.y + down * box.height};
}

bool isTaken(const Touches& seen, double time)
{
    // Between seen touches close together the footage shows no others.
    auto before = -std::numeric_limits<double>::max();
    auto after = std::numeric_limits<double>::max();

    for (const auto& touch: seen)
    {
        if (time > touch.start - 0.25 && time < touch.dark + 0.2)
            return true;

        if (touch.dark < time)
            before = std::max(before, touch.dark);

        if (touch.start > time)
            after = std::min(after, touch.start);
    }

    return after - before < 0.7;
}

// A line over one hand's keys, that wanders by a step or two of the scale.
struct Line
{
    int next(std::uint32_t seed)
    {
        constexpr auto steps = std::array {-2, -1, -1, 1, 1, 1, 2, 3};
        auto last = static_cast<int>(keys.size()) - 1;
        place += steps[static_cast<std::size_t>(chance(seed, 3) * 7.99f)];

        if (place > last)
            place = 2 * last - place;

        if (place < 0)
            place = -place;

        place = std::clamp(place, 0, last);
        return keys[static_cast<std::size_t>(place)];
    }

    std::vector<int> keys;
    int place = 0;
};

void addFill(Touches& touches, const TabletPlaying& how)
{
    const auto& song = how.song != nullptr ? *how.song : theSong();

    if (!how.fillsIn || song.isEmpty() || !hasKeys(how.screen))
        return;

    const auto seen = touches;
    auto lines = std::array {Line {scaleFor(how, Side::Left)}, Line {scaleFor(how, Side::Right)}};

    for (auto& line: lines)
        line.place = static_cast<int>(line.keys.size()) / 2;

    auto last = std::array {-1, -1};

    auto play = [&](Side side, const Beat& beat)
    {
        auto& line = lines[indexOf(side)];
        auto& previous = last[indexOf(side)];
        auto seed = seedOf(beat.time) + (side == Side::Left ? 7u : 0u);

        if (line.keys.empty())
            return;

        if (previous >= 0)
        {
            auto& before = touches[static_cast<std::size_t>(previous)];

            if (beat.time - before.start < 0.12)
                return;

            before.release = std::min(before.release, beat.time - 0.05);
            before.dark = std::min(before.release + 0.09, beat.time);
        }

        auto key = line.next(seed);
        auto touch = Planned {};
        touch.start = beat.time;
        touch.hand = side;
        touch.at = pointOnKey(how.screen, key, chance(seed, 5));

        // Until the next one, or quickly off again.
        auto length = chance(seed, 6) < 0.3f ? 0.1 : 0.2 + 0.4 * chance(seed, 7);
        touch.release = beat.time + length;
        touch.dark = touch.release + 0.09;

        if (length > 0.25 && chance(seed, 8) < how.slides)
        {
            // Up the key, or over to its neighbour.
            auto to = Vec2 {touch.at.x, touch.at.y - 70.f - 70.f * chance(seed, 9)};

            if (chance(seed, 10) < 0.35f)
                to = pointOnKey(how.screen, line.next(seed + 1u), 0.5f);

            touch.slide = {{beat.time + 0.3 * length, touch.at}, {touch.release, to}};
        }

        previous = static_cast<int>(touches.size());
        touches.push_back(touch);
    };

    for (const auto& beat: beatsOf(song, how.from, how.to))
    {
        auto seed = seedOf(beat.time);

        if (isTaken(seen, beat.time) || chance(seed, 1) > how.busy * (0.65f + 0.6f * beat.strength))
            continue;

        auto canPlay = [&](Side side)
        {
            return std::min(givenRoles(how, side, beat.time - 0.12)[TabletRole::Plays],
                            givenRoles(how, side, beat.time + 0.25)[TabletRole::Plays])
                   > 0.98f;
        };
        auto left = canPlay(Side::Left);
        auto right = canPlay(Side::Right);

        // The hands take turns every second or so, and meet on accents.
        auto isLeftsTurn = chance(static_cast<std::uint32_t>(beat.time / 1.13), 2) < 0.4f;

        if (left && right && beat.strength < 0.7f)
        {
            auto isAnswer = chance(seed, 4) < 0.25f;
            (isLeftsTurn != isAnswer ? right : left) = false;
        }

        if (left)
            play(Side::Left, beat);

        if (right)
            play(Side::Right, beat);
    }
}

Vec3 glassPoint(const TabletTouchPlayed& touch, double time)
{
    return ipadPoint(pointOf(touch, std::clamp(time, touch.start, touch.release)));
}

// From one touch to the next the hand moves only as far as its fingers need.
struct Station
{
    double start = 0.0;

    // When the hand begins to leave the one before for this one.
    double departure = 0.0;
    std::vector<std::size_t> touches;
    Vec3 slack;
};

class HandTrack
{
public:
    HandTrack(const HandForm& formToUse, Side side, const TabletHand& options, Touches played)
        : form(formToUse)
        , touches(std::move(played))
        , sign(side == Side::Right ? 1.f : -1.f)
        , idle(ipadPoint({0.5f * (options.fromX + options.toX), 590.f}))
    {
        sortTouches();

        for (std::size_t i = 0; i < touches.size(); ++i)
            arrive(i);
    }

    const Touches& getTouches() const { return touches; }

    // The middle finger's natural place on the glass.
    Vec3 anchorAt(double time) const
    {
        if (stations.empty())
            return idle;

        auto anchor = stationAnchor(0, time);

        for (std::size_t i = 1; i < stations.size() && stations[i].departure < time; ++i)
        {
            auto share = eased(time, stations[i].departure, stations[i].start - 0.01);
            anchor = share < 1.f ? between(anchor, stationAnchor(i, time), share)
                                 : stationAnchor(i, time);
        }

        return anchor;
    }

    // Off the glass while it travels far, and a little while it waits.
    float heightAt(double time) const
    {
        auto height = 0.f;

        for (std::size_t i = 1; i < stations.size(); ++i)
        {
            auto from = stations[i].departure;
            auto to = stations[i].start;

            if (time <= from || time >= to)
                continue;

            auto distance = length(stationAnchor(i, to) - stationAnchor(i - 1, from));
            auto share = static_cast<float>((time - from) / (to - from));
            auto arc = 4.f * share * (1.f - share);
            height += std::min(0.18f * distance, 0.014f) * arc * arc;
        }

        auto before = -10.0;
        auto after = 1.0e6;

        for (const auto& touch: touches)
        {
            if (touch.start <= time)
                before = std::max(before, touch.release);
            else
                after = std::min(after, touch.start);
        }

        return height + 0.007f * eased(time, before, before + 0.4) * (1.f - eased(time, after - 0.3, after));
    }

    struct Contact
    {
        // 0 is the finger's rest, 1 that it is at `point`, `height` above it.
        float share = 0.f;
        float height = 0.f;
        Vec3 point;
    };

    Contact contactOf(Finger finger, double time) const
    {
        const TabletTouchPlayed* before = nullptr;
        const TabletTouchPlayed* after = nullptr;

        // Sorted by time, so the last that began and the first that will.
        for (const auto& touch: touches)
        {
            if (touch.finger != finger)
                continue;

            if (touch.start <= time)
                before = &touch;
            else if (after == nullptr)
                after = &touch;
        }

        if (before != nullptr && time <= before->release)
            return {1.f, 0.f, glassPoint(*before, time)};

        constexpr auto lift = 0.013f;

        if (before != nullptr && after != nullptr
            && after->start - before->release < 2.0 * travelTime)
        {
            auto gap = after->start - before->release;
            auto share = static_cast<float>((time - before->release) / gap);
            auto arc = 4.f * share * (1.f - share);
            return {1.f,
                    std::min(lift, 0.07f * static_cast<float>(gap)) * arc,
                    between(glassPoint(*before, time), glassPoint(*after, time), eased(share))};
        }

        if (after != nullptr && time > after->start - travelTime)
        {
            auto left = static_cast<float>((after->start - time) / travelTime);
            return {1.f - eased((left - 0.12f) / 0.88f),
                    lift * eased(1.7f * left),
                    glassPoint(*after, time)};
        }

        if (before != nullptr && time < before->release + travelTime)
        {
            auto gone = static_cast<float>((time - before->release) / travelTime);
            return {1.f - eased(gone), lift * eased(1.5f * gone), glassPoint(*before, time)};
        }

        return {};
    }

    // How far a seen touch has brought the hand to the keys.
    float presenceAt(double time) const
    {
        auto absence = 1.f;

        for (const auto& touch: touches)
            if (touch.isSeen)
                absence *= 1.f
                           - eased(time, touch.start - 0.56, touch.start - 0.1)
                                 * (1.f - eased(time, touch.release, touch.release + 0.5));

        return 1.f - absence;
    }

private:
    void sortTouches()
    {
        // Those that start together from the thumb outwards.
        std::stable_sort(touches.begin(),
                         touches.end(),
                         [&](const TabletTouchPlayed& a, const TabletTouchPlayed& b)
                         {
                             if (std::abs(a.start - b.start) > 1.0e-6)
                                 return a.start < b.start;

                             return a.at.x * sign < b.at.x * sign;
                         });
    }

    Vec3 naturalOf(const TabletTouchPlayed& touch, double time) const
    {
        return glassPoint(touch, time) - form.offsets[size_t(touch.finger)];
    }

    Vec3 stationAnchor(std::size_t index, double time) const
    {
        const auto& station = stations[index];
        auto sum = Vec3 {};

        for (auto touch: station.touches)
            sum = sum + naturalOf(touches[touch], time);

        return sum * (1.f / static_cast<float>(station.touches.size())) + station.slack;
    }

    bool isHeld(const TabletTouchPlayed& touch, double time) const
    {
        return touch.release > time + smallestGap;
    }

    void chooseFinger(std::size_t index)
    {
        auto& touch = touches[index];

        if (!touch.choosesFinger)
            return;

        constexpr auto candidates =
            std::array {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};
        constexpr auto cost = std::array {0.f, 0.008f, 0.035f, 0.12f};
        auto anchor = anchorAt(touch.start);
        auto best = Finger::Index;
        auto lowest = std::numeric_limits<float>::max();

        for (std::size_t i = 0; i < candidates.size(); ++i)
        {
            auto finger = candidates[i];
            touch.finger = finger;
            auto total = cost[i] + length(naturalOf(touch, touch.start) - anchor);

            for (std::size_t j = index > 6 ? index - 6 : 0; j < index; ++j)
            {
                const auto& other = touches[j];
                auto steps = static_cast<float>(static_cast<int>(finger) - static_cast<int>(other.finger));

                if (isHeld(other, touch.start) && (touch.at.x - other.at.x) * sign * steps <= 0.f)
                    total += 1.f;
                else if (steps == 0.f && touch.start - other.release < 0.12)
                    total += 0.012f;
            }

            if (total < lowest)
            {
                lowest = total;
                best = finger;
            }
        }

        touch.finger = best;
    }

    void arrive(std::size_t index)
    {
        chooseFinger(index);
        const auto start = touches[index].start;

        // The same finger has to come off first.
        for (std::size_t j = 0; j < index; ++j)
            if (touches[j].finger == touches[index].finger)
                touches[j].release =
                    std::min(touches[j].release, std::max(start - quickestLift, touches[j].start + 0.03));

        if (!stations.empty() && start - stations.back().start < smallestGap)
        {
            stations.back().touches.push_back(index);
            settle(stations.size() - 1);
            return;
        }

        auto station = Station {.start = start};

        for (std::size_t j = 0; j < index; ++j)
            if (isHeld(touches[j], start) && isWithReach(j, index))
                station.touches.push_back(j);

        station.touches.push_back(index);
        stations.push_back(station);
        settle(stations.size() - 1);
    }

    // Whether one hand can have both down.
    bool isWithReach(std::size_t a, std::size_t b) const
    {
        auto time = touches[b].start;
        return length(naturalOf(touches[a], time) - naturalOf(touches[b], time)) < 0.045f;
    }

    void settle(std::size_t index)
    {
        auto& station = stations[index];
        station.slack = {};

        if (index == 0)
        {
            station.departure = station.start - 0.3;
            return;
        }

        const auto& last = stations[index - 1];
        auto from = stationAnchor(index - 1, station.start);
        auto way = stationAnchor(index, station.start) - from;
        auto distance = length(way);
        auto slack = station.touches.size() == 1 ? std::min(handSlack, distance) : 0.f;

        if (distance > 0.f)
            station.slack = way * (-slack / distance);

        distance -= slack;
        auto available = station.start - last.start;
        auto needed = std::min(0.1 + 1.6 * static_cast<double>(distance), 0.62 * available);
        station.departure = station.start - std::max(needed, std::min(0.09, 0.62 * available));

        // Fingers cannot stay behind when the hand goes far.
        if (distance > 0.012f)
            for (auto touch: last.touches)
                if (std::find(station.touches.begin(), station.touches.end(), touch) == station.touches.end())
                    touches[touch].release =
                        std::min(touches[touch].release,
                                 std::max(station.departure + 0.02, touches[touch].start + 0.03));
    }

    const HandForm& form;
    Touches touches;
    std::vector<Station> stations;
    float sign = 1.f;
    Vec3 idle;
};

struct Score
{
    Score(const FigureParts& player, const TabletPlaying& how)
        : forms {HandForm {player.hand(Side::Left), how.left, how.style},
                 HandForm {player.hand(Side::Right), how.right, how.style}}
        , tracks {trackFor(Side::Left, how), trackFor(Side::Right, how)}
    {
    }

    HandTrack trackFor(Side side, const TabletPlaying& how) const
    {
        auto own = Touches {};

        for (const auto& touch: allTouches(how))
            if (touch.hand == side)
                own.push_back(touch);

        return {forms[indexOf(side)], side, handOf(how, side), own};
    }

    static Touches allTouches(const TabletPlaying& how)
    {
        auto all = Touches {};

        for (const auto& seen: how.touches)
        {
            auto touch = Planned {};
            touch.start = seen.start;
            touch.release = seen.end;
            touch.dark = seen.end;
            touch.at = seen.at;
            touch.slide = seen.slide;
            touch.hand = handFor(seen, how);
            touch.isSeen = true;
            touch.finger = seen.finger.value_or(Finger::Index);
            touch.choosesFinger = !seen.finger.has_value();
            all.push_back(touch);
        }

        addFill(all, how);
        return all;
    }

    std::array<HandForm, 2> forms;
    std::array<HandTrack, 2> tracks;
};

// ---------------------------------------------------------------------------
// The player.

struct HandPlace
{
    // The hand's root, bent wrist and all.
    TRS root;
    HandPose pose;
};

void mixIn(HandPlace& sum, float& total, const HandPlace& part, float weight)
{
    if (weight <= 0.f)
        return;

    total += weight;
    auto share = weight / total;
    sum.root = at(between(sum.root.translation, part.root.translation, share),
                  slerp(sum.root.rotation, part.root.rotation, share));
    sum.pose = blended(sum.pose, part.pose, share);
}

// The middle of the tablet's short edge on that side, a little nearer the
// player, as tabletInHand() has it.
TRS edgeFor(Side side)
{
    auto out = side == Side::Left ? -1.f : 1.f;
    return at({out * (0.5f * ipadSize.x - tabletGripDepth), 0.f, 0.03f}, turnY(-90.f * out));
}

TRS inTabletSpace(const TRS& tabletPlace, const TRS& placement)
{
    auto back = tabletPlace.rotation.conjugate();
    return at(back * (placement.translation - tabletPlace.translation), back * placement.rotation);
}

void mixFinger(HandPose& pose, const HandPose& from, Finger finger, float share)
{
    auto all = blended(pose, from, share);

    if (finger == Finger::Thumb)
        pose.thumb = all.thumb;
    else
        pose.finger(finger) = all.finger(finger);
}

void playHand(const FigureParts& player,
              const TRS& tabletPlace,
              const FigurePose& base,
              double time,
              const TabletPlaying& how,
              Side side,
              const HandForm& form,
              const HandTrack& track,
              FigurePose& pose)
{
    const auto& options = handOf(how, side);
    auto weights = givenRoles(how, side, time);
    weights.mix(TabletRole::Plays, track.presenceAt(time));

    // A hand is never quite still.
    auto t = static_cast<float>(time);
    auto phase = side == Side::Left ? 0.f : 2.1f;
    auto drift = Vec3 {0.0016f * std::sin(1.7f * t + phase), 0.f, 0.002f * std::sin(1.13f * t + phase)};
    auto anchor = track.anchorAt(time) + drift;
    auto playing = HandPlace {form.wristOver(anchor, track.heightAt(time)), form.resting};

    auto sum = playing;
    auto total = 0.f;
    mixIn(sum, total, playing, weights[TabletRole::Plays]);

    if (weights[TabletRole::Holds] > 0.f)
        mixIn(sum,
              total,
              {wristHolding(edgeFor(side), tabletInHand(form.skeleton)),
               tabletHand(form.skeleton, ipadSize.y)},
              weights[TabletRole::Holds]);

    if (weights[TabletRole::Rests] > 0.f)
    {
        auto corner = ipadPoint({side == Side::Left ? -95.f : 1119.f, 730.f}) + drift;
        mixIn(sum, total, {form.wristOver(corner, 0.004f), relaxedHand()}, weights[TabletRole::Rests]);
    }

    if (weights[TabletRole::Lifted] > 0.f)
    {
        auto lifted = playing;
        lifted.root.translation = lifted.root.translation + Vec3 {0.f, options.lift, 0.5f * options.lift};
        lifted.root.rotation = lifted.root.rotation * turnX(-14.f);
        lifted.pose = blended(relaxedHand(), fistHand(), 0.45f);
        mixIn(sum, total, lifted, weights[TabletRole::Lifted]);
    }

    if (weights[TabletRole::Away] > 0.f)
    {
        auto away = playing;

        if (options.away)
            away.root.translation = away.root.translation + *options.away;
        else
            away = {inTabletSpace(tabletPlace, heldIn(player, base, side)), base.hand(side)};

        mixIn(sum, total, away, weights[TabletRole::Away]);
    }

    auto up = tabletPlace.rotation * Vec3 {0.f, 1.f, 0.f};
    auto plays = weights[TabletRole::Plays];
    auto rests = how.style == TabletStyle::Chords ? plays : 0.f;
    const auto armless = pose;

    // The fingers go where they have to from wherever the arm got the hand, and
    // the hand gives way by what they cannot reach.
    constexpr auto passes = 5;
    auto shift = Vec3 {};

    for (int pass = 0; pass < passes; ++pass)
    {
        pose = armless;
        pose.hand(side) = sum.pose;
        auto root = combined(tabletPlace, sum.root);
        root.translation = root.translation + shift;
        holdAt(player, pose, side, root, {}, {.elbowRaise = 8.f});

        auto reached = pose.hand(side);
        auto missing = Vec3 {};
        auto touching = 0.f;

        auto bend = [&](Finger finger, const Vec3& point, float share)
        {
            auto trial = pose;
            mixFinger(trial.hand(side), form.reaching, finger, 1.f);
            auto target = combined(tabletPlace, at(point)).translation;
            bendFingerTo(player, trial, side, finger, target, up);
            mixFinger(reached, trial.hand(side), finger, share);

            auto tip = fingertipOf(player, trial, side, finger);
            return target + up * tip.radius - tip.centre;
        };

        for (auto finger: fingers)
        {
            auto contact = track.contactOf(finger, time);

            // Long fingers wait just over the glass between chords.
            if (finger != Finger::Thumb && rests > 0.f)
                bend(finger, anchor + form.offsets[size_t(finger)] + Vec3 {0.f, 0.004f, 0.f}, rests);

            if (auto share = contact.share * plays; share > 0.f)
            {
                auto miss = bend(finger, contact.point + Vec3 {0.f, contact.height, 0.f}, share);
                auto weight = share * share * share;
                missing = missing + miss * weight;
                touching += weight;
            }
        }

        pose.hand(side) = reached;
        shift = shift + missing * (1.f / std::max(touching, 1.f));
    }
}

// 0 to 1: down on each beat of the foot, starting a little before it.
float nodAt(const SongMap& song, double time)
{
    auto still = 1.f;
    const auto& onsets = song.onsets(SongBand::Kick);
    auto first = std::lower_bound(onsets.begin(),
                                  onsets.end(),
                                  time - 0.5,
                                  [](const SongOnset& onset, double t) { return onset.time < t; });

    for (; first != onsets.end() && first->time < time + 0.13; ++first)
    {
        auto since = time - first->time;
        auto bump = eased(since, -0.13, 0.02) * (1.f - eased(since, 0.02, 0.48));
        still *= 1.f - 0.85f * bump * eased((first->strength - 0.15f) / 0.5f);
    }

    return 1.f - still;
}

void moveBody(const FigureParts& player,
              const TRS& tabletPlace,
              double time,
              const TabletPlaying& how,
              const Score& score,
              FigurePose& pose)
{
    const auto& song = how.song != nullptr ? *how.song : theSong();
    auto t = static_cast<float>(time);
    auto amount = how.body;
    auto nod = nodAt(song, time) * amount;

    // Where the hands have been and will be: slower than either.
    auto middle = Vec3 {};
    constexpr auto samples = 9;

    for (int i = 0; i < samples; ++i)
        for (auto side: sides)
        {
            auto offset = 0.12 * (i - samples / 2) + 0.06;
            auto plays = givenRoles(how, side, time)[TabletRole::Plays];
            auto resting = ipadPoint({512.f, 560.f});
            middle = middle
                     + between(resting, score.tracks[indexOf(side)].anchorAt(time + offset), plays);
        }

    middle = middle * (1.f / (2.f * samples));

    auto breath = std::sin(2.f * std::numbers::pi_v<float> * 0.27f * t);
    auto sway = std::sin(0.83f * t) + 0.6f * std::sin(1.31f * t + 1.f);

    // His right is the picture's right.
    leanTorso(pose.body,
              (0.5f * breath + 1.3f * nod) * amount,
              (0.7f * sway - 18.f * middle.x) * amount,
              -14.f * middle.x * amount);

    auto target = combined(tabletPlace, at(middle)).translation;

    for (const auto& look: how.looks)
        target = between(target,
                         look.point,
                         eased(time, look.from - 0.2, look.from + 0.2)
                             * (1.f - eased(time, look.to - 0.2, look.to + 0.2)));

    lookAt(player, pose, target);
    pose.body[Joint::Head] = pose.body[Joint::Head] * turnX(6.f * nod);
    pose.body[Joint::Neck] = pose.body[Joint::Neck] * turnX(3.f * nod);

    // Every four seconds or so.
    constexpr auto cell = 3.7;
    auto n = std::floor(time / cell);
    auto start = (n + 0.1 + 0.7 * chance(static_cast<std::uint32_t>(std::max(n, 0.0)), 21)) * cell;
    auto lids = time >= start ? blinkAt(time - start) : 0.f;

    for (auto& lid: pose.face.lids)
        lid = std::max(lid, lids);
}

void lightKeys(const IPadParts& tablet,
               double time,
               const TabletPlaying& how,
               const Score& score,
               StagePose& pose)
{
    for (auto side: sides)
        for (const auto& touch: score.tracks[indexOf(side)].getTouches())
        {
            if (time < touch.start || time >= touch.dark)
                continue;

            auto point = pointOf(touch, std::min(time, touch.release));
            auto key = tabletKeyAt(how.screen, point);

            if (!key)
                continue;

            // A white key begins with its neck, between the black ones.
            auto box = ipadKeyBox(how.screen, *key);
            auto top = isBlackKey(*key) ? box.y : ipadKeyNeck(how.screen, *key).y;
            auto along = std::clamp((point.y - top) / (box.y + box.height - top), 0.f, 1.f);
            touchIPadKey(pose,
                         tablet,
                         static_cast<int>(5 * indexOf(side)) + static_cast<int>(touch.finger),
                         how.screen,
                         *key,
                         along);
        }
}
} // namespace

const TabletHand& handOf(const TabletPlaying& how, Side side)
{
    return side == Side::Left ? how.left : how.right;
}

TabletTouchSeen touchOnKey(double start,
                           double end,
                           IPadScreen screen,
                           int key,
                           std::optional<Side> hand,
                           std::optional<Finger> finger,
                           std::optional<float> along)
{
    auto point = ipadKeyPosition(screen, key, along) - ipadPoint({0.f, 0.f});
    auto across = ipadPoint(ipadScreenUnits) - ipadPoint({0.f, 0.f});
    return {.start = start,
            .end = end,
            .at = {point.x / across.x * ipadScreenUnits.x, point.z / across.z * ipadScreenUnits.y},
            .hand = hand,
            .finger = finger};
}

Vec2 pointOf(const TabletTouchPlayed& touch, double filmTime)
{
    auto from = TabletSlide {touch.start, touch.at};

    for (const auto& to: touch.slide)
    {
        if (filmTime < to.time)
        {
            auto share = static_cast<float>((filmTime - from.time) / (to.time - from.time));
            share = std::clamp(share, 0.f, 1.f);
            return {mixed(from.at.x, to.at.x, share), mixed(from.at.y, to.at.y, share)};
        }

        from = to;
    }

    return from.at;
}

std::optional<int> tabletKeyAt(IPadScreen screen, Vec2 point)
{
    auto range = ipadKeys(screen);
    auto best = std::optional<int> {};
    auto nearest = std::numeric_limits<float>::max();
    auto top = ipadScreenUnits.y;

    for (auto key = range.first; key <= range.last; ++key)
    {
        auto box = ipadKeyBox(screen, key);
        top = std::min(top, box.y);
        auto x = std::max({box.x - point.x, 0.f, point.x - box.x - box.width});
        auto y = std::max({box.y - point.y, 0.f, point.y - box.y - box.height});

        // The black keys lie on the white ones, and win where both are hit.
        auto distance = std::sqrt(x * x + y * y) + (isBlackKey(key) ? 0.f : 0.5f);

        if (distance < nearest)
        {
            nearest = distance;
            best = key;
        }
    }

    return point.y < top ? std::optional<int> {} : best;
}

std::vector<TabletTouchPlayed> tabletTouches(const FigureParts& player, const TabletPlaying& how)
{
    auto score = Score {player, how};
    auto all = std::vector<TabletTouchPlayed> {};

    for (const auto& track: score.tracks)
        all.insert(all.end(), track.getTouches().begin(), track.getTouches().end());

    std::stable_sort(all.begin(),
                     all.end(),
                     [](const TabletTouchPlayed& a, const TabletTouchPlayed& b)
                     { return a.start < b.start; });
    return all;
}

FigurePose playTablet(const FigureParts& player,
                      const IPadParts& tablet,
                      const TRS& tabletPlace,
                      const FigurePose& base,
                      double filmTime,
                      const TabletPlaying& how,
                      StagePose& pose)
{
    auto score = Score {player, how};
    auto played = base;

    if (how.body > 0.f)
        moveBody(player, tabletPlace, filmTime, how, score, played);

    for (auto side: sides)
        playHand(player,
                 tabletPlace,
                 base,
                 filmTime,
                 how,
                 side,
                 score.forms[indexOf(side)],
                 score.tracks[indexOf(side)],
                 played);

    lightKeys(tablet, filmTime, how, score, pose);
    return played;
}

FigurePose behindTablet(const FigureParts& player, const TRS& tabletPlace, float floorHeight)
{
    auto ahead = tabletPlace.rotation * Vec3 {0.f, 0.f, -1.f};
    ahead.y = 0.f;
    ahead = normalize(ahead);
    auto seat = tabletPlace.translation - ahead * 0.35f - Vec3 {0.f, 0.19f, 0.f};
    auto facing = std::atan2(ahead.x, ahead.z) * 180.f / std::numbers::pi_v<float>;
    return seatAt(player, {.seat = seat, .facing = facing, .lean = 16.f, .floorHeight = floorHeight});
}
} // namespace Avenger::Performance
