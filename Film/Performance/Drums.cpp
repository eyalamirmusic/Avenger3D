#include "Film/Performance/Drums.h"

#include "Film/Characters/BodyIK.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace Avenger::Performance
{
namespace
{
using namespace Characters;
using Props::Cymbal;
using Props::Drum;
using Props::DrumKitParts;

constexpr auto sides = std::array {Side::Left, Side::Right};
constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto up = Vec3 {0.f, 1.f, 0.f};

// From the grip to the tip, as addDrumSticks() makes them, and half the tip's
// thickness.
constexpr auto stickReach = 0.278f;
constexpr auto tipRadius = 0.005f;

// DrumKit.cpp's: how far the hi-hat opens.
constexpr auto hatTravel = 0.034f;

float smooth(float value)
{
    auto x = std::clamp(value, 0.f, 1.f);
    return x * x * (3.f - 2.f * x);
}

float mixed(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

Vec3 mixed(const Vec3& from, const Vec3& to, float amount)
{
    return from + (to - from) * amount;
}

TRS mixed(const TRS& from, const TRS& to, float amount)
{
    return at(mixed(from.translation, to.translation, amount),
              slerp(from.rotation, to.rotation, amount));
}

float radians(float degrees)
{
    return degrees * pi / 180.f;
}

float between(double from, double to)
{
    return static_cast<float>(to - from);
}

Vec3 pointIn(const TRS& place, const Vec3& point)
{
    return place.translation + place.rotation * point;
}

Vec3 localIn(const TRS& place, const Vec3& point)
{
    return place.rotation.conjugate() * (point - place.translation);
}

// 1 from `from` to `to`, with `fade` seconds of slope outside of them.
float during(double from, double to, double t, float fade)
{
    return smooth(1.f - between(t, from) / fade) * smooth(1.f - between(to, t) / fade);
}

// ------------------------------------------------------------------ the score

struct Slot
{
    const SongOnset* snare = nullptr;
    const SongOnset* cymbal = nullptr;
    const SongOnset* kick = nullptr;
};

constexpr auto voicesOfAFill = std::array {
    DrumVoice::Snare, DrumVoice::RackTom1, DrumVoice::RackTom2, DrumVoice::FloorTom};

// What the picture shows and the song map does not tell, on the onsets of other
// bands: crashes, and the figure of shot 121, splash and snare.
const std::vector<DrumHit>& filmHits()
{
    constexpr auto left = Side::Left;
    constexpr auto right = Side::Right;
    static const auto hits =
        std::vector<DrumHit> {{91.622, right, DrumVoice::FloorTom, 0.8f},
                              {98.130, left, DrumVoice::Crash1, 0.8f},
                              {145.535, right, DrumVoice::Crash1, 1.f},
                              {156.292, left, DrumVoice::Splash, 0.9f},
                              {156.434, right, DrumVoice::Snare, 0.9f},
                              {157.143, left, DrumVoice::Splash, 0.9f},
                              {157.283, right, DrumVoice::Snare, 0.9f},
                              {157.992, left, DrumVoice::Splash, 0.9f},
                              {158.135, right, DrumVoice::Snare, 0.9f},
                              {158.839, left, DrumVoice::Splash, 0.9f},
                              {158.984, right, DrumVoice::Snare, 0.9f},
                              {164.078, right, DrumVoice::Crash1, 1.f}};
    return hits;
}

// Singing along, or shouting.
const std::vector<DrumFace>& filmFaces()
{
    static const auto faces =
        std::vector<DrumFace> {{22.45, 22.85, Expression::OpenVowel, 0.6f},
                               {157.15, 157.45, Expression::OpenVowel, 0.6f},
                               {157.75, 158.40, Expression::MidVowel, 0.7f}};
    return faces;
}

bool holds(const DrumPassage& passage, double t)
{
    return t >= passage.from && t < passage.to;
}

class Composer
{
public:
    explicit Composer(const DrumsPlaying& howToPlay)
        : how(howToPlay)
        , song(how.song != nullptr ? *how.song : theSong())
    {
        const auto& kicks = song.onsets(SongBand::Kick);

        if (kicks.empty())
            return;

        first = kicks.front().time - 0.01;
        playFeet(kicks);
        readSlots();
        playHands();
        addSpecials();

        for (auto side: sides)
            tidy(hand(side));

        findAccents();
        playHat();
    }

    DrumScore score;
    std::vector<double> accents;

private:
    std::vector<DrumStroke>& hand(Side side)
    {
        return side == Side::Left ? score.left : score.right;
    }

    const DrumPassage& passageAt(double t) const
    {
        static const auto usual = DrumPassage {};

        for (const auto* list: {&how.passages, &filmDrumming()})
            for (const auto& passage: *list)
                if (holds(passage, t))
                    return passage;

        return usual;
    }

    // One foot plays all but the runs that are too long for it.
    void playFeet(const std::vector<SongOnset>& kicks)
    {
        for (std::size_t i = 0; i < kicks.size();)
        {
            auto end = i + 1;

            while (end < kicks.size() && kicks[end].time - kicks[end - 1].time < 0.2)
                ++end;

            for (auto k = i; k < end; ++k)
                if (end - i >= 4 && (k - i) % 2 == 1)
                    score.leftKicks.push_back(kicks[k]);
                else
                    score.rightKicks.push_back(kicks[k]);

            i = end;
        }
    }

    void readSlots()
    {
        auto fill = [&](SongBand band, const SongOnset* Slot::* place)
        {
            for (const auto& onset: song.onsets(band))
                if (auto position = song.sixteenthAt(onset.time);
                    position && onset.time >= first)
                {
                    auto index = static_cast<std::size_t>(std::lround(*position));

                    if (index >= slots.size())
                        slots.resize(index + 1);

                    auto& entry = slots[index].*place;

                    if (entry == nullptr || entry->strength < onset.strength)
                        entry = &onset;
                }
        };
        fill(SongBand::Kick, &Slot::kick);
        fill(SongBand::Snare, &Slot::snare);
        fill(SongBand::Cymbals, &Slot::cymbal);

        // A kick's click reaches into the snare's range.
        for (auto& slot: slots)
            if (slot.snare != nullptr && slot.kick != nullptr
                && slot.snare->strength < 0.66f && slot.kick->strength > 0.3f)
                slot.snare = nullptr;
    }

    bool hasSnare(std::size_t slot) const
    {
        return slot < slots.size() && slots[slot].snare != nullptr;
    }

    double timeOf(std::size_t slot) const
    {
        return song.timeOfSixteenth(static_cast<double>(slot));
    }

    void strike(Side side, double time, DrumVoice voice, float strength, float hardness)
    {
        hand(side).push_back({time, voice, strength, hardness});
    }

    void playHands()
    {
        for (std::size_t i = 0; i < slots.size(); ++i)
        {
            auto time = timeOf(i);

            if (time < first)
                continue;

            const auto& passage = passageAt(time);

            if (passage.style == DrumStyle::Groove)
                groove(i, passage);
            else if (passage.style == DrumStyle::Roll)
                roll(i, passage);
            else if (passage.style == DrumStyle::Taps)
                tap(i, passage);
        }
    }

    void groove(std::size_t i, const DrumPassage& passage)
    {
        const auto& slot = slots[i];

        if (slot.snare != nullptr && !passage.leftRests)
        {
            auto start = i;

            while (start > 0 && hasSnare(start - 1)
                   && holds(passage, timeOf(start - 1)))
                --start;

            auto end = i + 1;

            while (hasSnare(end))
                ++end;

            auto place = i - start;
            auto isBurst = end - start >= 3;
            auto voice = DrumVoice::Snare;

            if (end - start >= 5)
                voice = voicesOfAFill[std::min<std::size_t>(
                    place * voicesOfAFill.size() / (end - start), 3)];

            auto strength = 0.45f + 0.55f * slot.snare->strength;
            auto side = isBurst && place % 2 == 0 ? Side::Right : Side::Left;
            strike(side, slot.snare->time, voice, strength, passage.hardness);

            if (isBurst)
            {
                lastRight = i;
                return;
            }

            if (passage.rightJoinsSnare && slot.snare->strength > 0.33f)
            {
                strike(Side::Right, slot.snare->time, voice, strength, passage.hardness);
                lastRight = i;
                return;
            }
        }

        keepTime(i, passage);
    }

    // On the cymbal onsets, at least `spacing` apart, and softly on the grid
    // where one is missing in between.
    void keepTime(std::size_t i, const DrumPassage& passage)
    {
        const auto& slot = slots[i];
        auto spacing = static_cast<std::size_t>(std::max(passage.spacing, 1));

        if (i < lastRight + spacing)
            return;

        auto isCrash = slot.cymbal != nullptr && slot.kick != nullptr
                       && slot.cymbal->strength > 0.93f && slot.kick->strength > 0.6f
                       && slot.cymbal->time > lastCrash + 2.2;

        if (isCrash)
        {
            auto voice = passage.timekeeper == DrumVoice::HiHat ? DrumVoice::Crash1
                                                                : DrumVoice::Crash3;
            strike(Side::Right, slot.cymbal->time, voice, 1.f, passage.hardness);
            lastCrash = slot.cymbal->time;
            lastRight = i + 1;
        }
        else if (slot.cymbal != nullptr)
        {
            strike(Side::Right,
                   slot.cymbal->time,
                   passage.timekeeper,
                   0.3f + 0.4f * slot.cymbal->strength,
                   passage.hardness);
            lastRight = i;
        }
        else if (goesOn(i))
        {
            strike(Side::Right, timeOf(i), passage.timekeeper, 0.3f, passage.hardness);
            lastRight = i;
        }
    }

    bool goesOn(std::size_t i) const
    {
        if (i + 1 < slots.size() && slots[i + 1].cymbal != nullptr)
            return false;

        for (auto next = i + 2; next < std::min(i + 5, slots.size()); ++next)
            if (slots[next].cymbal != nullptr)
                return true;

        return false;
    }

    void roll(std::size_t i, const DrumPassage& passage)
    {
        const auto& slot = slots[i];
        auto along = (timeOf(i) - passage.from) / (passage.to - passage.from);
        auto count = passage.round.size();
        auto index = static_cast<std::size_t>(std::max(along, 0.0)
                                              * static_cast<double>(count));
        auto voice =
            count == 0 ? DrumVoice::Snare : passage.round[std::min(index, count - 1)];
        auto time = slot.snare != nullptr ? slot.snare->time : timeOf(i);
        auto strength =
            slot.snare != nullptr ? 0.55f + 0.45f * slot.snare->strength : 0.5f;

        // The right hand leads.
        auto start = song.sixteenthAt(passage.from).value_or(0.0);
        auto lead = static_cast<std::size_t>(std::ceil(std::max(start, 0.0)));
        strike((i - lead) % 2 == 0 ? Side::Right : Side::Left,
               time,
               voice,
               strength,
               passage.hardness);
        lastRight = i;
    }

    void tap(std::size_t i, const DrumPassage& passage)
    {
        auto spacing = static_cast<std::size_t>(std::max(passage.spacing, 1));

        if (i % spacing != 0)
            return;

        const auto& slot = slots[i];
        strike(i / spacing % 2 == 0 ? Side::Right : Side::Left,
               slot.cymbal != nullptr ? slot.cymbal->time : timeOf(i),
               passage.timekeeper,
               slot.cymbal != nullptr ? 0.3f + 0.3f * slot.cymbal->strength : 0.3f,
               passage.hardness);
        lastRight = i;
    }

    void addSpecials()
    {
        auto clear = [&](Side side, double from, double to)
        {
            std::erase_if(hand(side),
                          [&](const DrumStroke& stroke)
                          { return stroke.time > from && stroke.time < to; });
        };
        auto add = [&](const DrumHit& hit)
        {
            clear(hit.side, hit.time - 0.24, hit.time + 0.24);
            hand(hit.side).push_back({hit.time, hit.voice, hit.strength, 1.f});
        };

        for (const auto& hit: filmHits())
            if (hit.time >= first && hit.time < song.getDuration()
                && std::none_of(how.passages.begin(),
                                how.passages.end(),
                                [&](const DrumPassage& passage)
                                { return holds(passage, hit.time); }))
                add(hit);

        for (const auto& hit: how.hits)
            add(hit);

        for (const auto& raise: how.raises)
            clear(raise.side, raise.from - 0.12, raise.to + 0.12);
    }

    static void tidy(std::vector<DrumStroke>& strokes)
    {
        std::stable_sort(strokes.begin(),
                         strokes.end(),
                         [](const DrumStroke& a, const DrumStroke& b)
                         { return a.time < b.time; });
        auto kept = std::vector<DrumStroke> {};

        for (const auto& stroke: strokes)
            if (kept.empty() || stroke.time - kept.back().time > 0.09)
                kept.push_back(stroke);
            else if (stroke.strength > kept.back().strength)
                kept.back() = stroke;

        strokes = std::move(kept);
    }

    // What he nods to: the strong hits, half a second or more apart.
    void findAccents()
    {
        auto all = std::vector<double> {};

        for (const auto* kicks: {&score.rightKicks, &score.leftKicks})
            for (const auto& kick: *kicks)
                if (kick.strength > 0.5f)
                    all.push_back(kick.time);

        for (const auto* strokes: {&score.right, &score.left})
            for (const auto& stroke: *strokes)
                if (stroke.voice != DrumVoice::HiHat && stroke.strength > 0.75f)
                    all.push_back(stroke.time);

        std::sort(all.begin(), all.end());

        for (auto time: all)
            if (accents.empty() || time - accents.back() > 0.5)
                accents.push_back(time);
    }

    void playHat()
    {
        auto isNear = [](const auto& list, double time, double range, auto timeOfItem)
        {
            return std::any_of(list.begin(),
                               list.end(),
                               [&](const auto& item)
                               { return std::abs(timeOfItem(item) - time) < range; });
        };

        for (auto time: accents)
        {
            const auto& passage = passageAt(time);

            if (passage.style == DrumStyle::Groove
                && passage.timekeeper == DrumVoice::HiHat)
                continue;

            if (isNear(score.leftKicks,
                       time,
                       0.7,
                       [](const SongOnset& kick) { return kick.time; })
                || isNear(how.hatSnaps, time, 0.55, [](double snap) { return snap; }))
                continue;

            score.hatChicks.push_back(time);
        }
    }

    const DrumsPlaying& how;
    const SongMap& song;
    std::vector<Slot> slots;
    double first = 0.0;
    double lastCrash = -10.0;
    std::size_t lastRight = 0;
};

// ----------------------------------------------------------------- the cymbals

std::optional<Cymbal> cymbalOf(DrumVoice voice)
{
    switch (voice)
    {
        case DrumVoice::Ride:
            return Cymbal::Ride;
        case DrumVoice::Splash:
            return Cymbal::Splash;
        case DrumVoice::Crash1:
            return Cymbal::Crash1;
        case DrumVoice::SmallCrash:
            return Cymbal::SmallCrash;
        case DrumVoice::Effects:
            return Cymbal::Effects;
        case DrumVoice::Crash3:
            return Cymbal::Crash3;
        case DrumVoice::Snare:
        case DrumVoice::RackTom1:
        case DrumVoice::RackTom2:
        case DrumVoice::FloorTom:
        case DrumVoice::HiHat:
            break;
    }

    return {};
}

Drum drumOf(DrumVoice voice)
{
    if (voice == DrumVoice::RackTom1)
        return Drum::RackTom1;

    if (voice == DrumVoice::RackTom2)
        return Drum::RackTom2;

    return voice == DrumVoice::FloorTom ? Drum::FloorTom : Drum::Snare;
}

// How a cymbal goes on after a hit: degrees at full strength, turns a second,
// and how fast it settles.
struct Swinging
{
    float most = 0.f;
    float rate = 0.f;
    float damping = 0.f;
};

Swinging swingingOf(Cymbal cymbal)
{
    if (cymbal == Cymbal::Ride)
        return {3.f, 1.5f, 1.8f};

    if (cymbal == Cymbal::Crash1 || cymbal == Cymbal::Crash3)
        return {19.f, 1.25f, 1.0f};

    return {15.f, 2.1f, 1.7f};
}

// Everything of a call that stays the same in it.
class Playing
{
public:
    Playing(const DrumKitParts& kitToPlay,
            const TRS& kitPlaceToUse,
            const FigurePose& seatedPose,
            const DrumsPlaying& howToPlay,
            const DrumScore& scoreToPlay,
            const StagePose& stagePose)
        : kit(kitToPlay)
        , kitPlace(kitPlaceToUse)
        , seated(seatedPose)
        , how(howToPlay)
        , score(scoreToPlay)
        , stage(stagePose)
    {
    }

    struct Target
    {
        // In the stage.
        Vec3 point;
        Vec3 normal;
    };

    TRS restOf(Cymbal cymbal) const
    {
        if (how.loneCymbal)
            return *how.loneCymbal;

        return stage.rest(kit[cymbal].cymbal);
    }

    Vec3 hitOn(Cymbal cymbal, Side side) const
    {
        const auto& parts = kit[cymbal];
        auto built = stage.rest(parts.cymbal);
        auto edge = localIn(built, parts.edge.point);

        if (how.loneCymbal)
        {
            auto player = localIn(kitPlace, seated.place.translation);
            auto out = localIn(*how.loneCymbal, player);
            out.y = 0.f;
            auto turn = turnY(signOf(side) * 11.f);
            return turn * normalize(out) * (0.95f * parts.radius) + Vec3 {0.f, edge.y, 0.f};
        }

        auto bow = localIn(built, parts.bow.point);
        return mixed(edge, bow, cymbal == Cymbal::Ride ? 0.8f : 0.08f);
    }

    bool isOnTheEdge(DrumVoice voice) const
    {
        return !how.loneCymbal && voice != DrumVoice::Ride && cymbalOf(voice);
    }

    // About the cymbal's own hole.
    Quat swingOf(Cymbal cymbal, double t) const
    {
        auto swinging = swingingOf(cymbal);
        auto turn = Vec3 {};

        for (auto side: sides)
            for (const auto& stroke: score.hand(side))
            {
                auto since = between(stroke.time, t);

                if (since <= 0.f || since > 7.f
                    || (!how.loneCymbal && cymbalOf(stroke.voice) != cymbal))
                    continue;

                auto axis = normalize(cross(up, hitOn(cymbal, side)));
                turn += axis
                        * (swinging.most * stroke.strength * stroke.hardness
                           * std::exp(-swinging.damping * since)
                           * std::sin(2.f * pi * swinging.rate * since));
            }

        auto angle = length(turn);

        if (angle < 1e-4f)
            return {};

        auto most = 1.35f * swinging.most;
        return Quat::fromAxisAngle(turn / angle,
                                   radians(most * std::tanh(angle / most)));
    }

    // 0 closed, 1 as far as it goes.
    float hatOpenAt(double t) const
    {
        auto opening = [&](double shut, float early, float most)
        {
            auto left = between(t, shut);
            return most * smooth((early - left) / (0.6f * early)) * smooth(left / 0.07f);
        };
        auto open = 0.f;

        for (auto shut: how.hatSnaps)
            open = std::max(open, opening(shut, 0.15f, 0.55f));

        for (auto shut: score.hatChicks)
            open = std::max(open, opening(shut, 0.3f, 0.35f));

        return open;
    }

    Target targetOf(Side side, const DrumStroke& stroke) const
    {
        auto target = Target {};

        if (auto cymbal = how.loneCymbal ? Cymbal::Ride : cymbalOf(stroke.voice))
        {
            auto place = restOf(*cymbal);
            place.rotation = place.rotation * swingOf(*cymbal, stroke.time);
            target.point = pointIn(place, hitOn(*cymbal, side));
            target.normal = place.rotation * up;
        }
        else if (stroke.voice == DrumVoice::HiHat)
        {
            target.point = mixed(kit.hiHat.edge.point, kit.hiHat.bow.point, 0.7f)
                           + up * (hatTravel * hatOpenAt(stroke.time));
            target.normal = kit.hiHat.bow.normal;
        }
        else
        {
            // The two sticks side by side, a little before the middle.
            const auto& head = kit[drumOf(stroke.voice)].head;
            auto aside = Vec3 {signOf(side) * 0.034f, 0.f, -0.018f};
            target.normal = head.normal;
            target.point = head.point + aside - head.normal * dot(aside, head.normal);
        }

        target.point = pointIn(kitPlace, target.point);
        target.normal = normalize(kitPlace.rotation * target.normal);
        return target;
    }

    // The stick at the moment it lands: +Z along it, +Y the back of the hand.
    TRS contactOf(Side side, const DrumStroke& stroke) const
    {
        auto target = targetOf(side, stroke);
        auto isCymbal =
            stroke.voice == DrumVoice::HiHat || cymbalOf(stroke.voice).has_value();
        auto hand =
            pointIn(seated.place, Vec3 {signOf(side) * (isCymbal ? 0.2f : 0.27f), 0.f, 0.f});
        auto pitch = radians(isCymbal ? 12.f : 9.f);

        // From the side, over the left arm, which is at the snare.
        if (stroke.voice == DrumVoice::HiHat && side == Side::Right)
        {
            pitch = radians(19.f);
            hand = pointIn(seated.place, {-0.42f, 0.f, 0.08f});
        }

        auto along = target.point - hand;
        along = along - target.normal * dot(along, target.normal);
        along = normalize(along) * std::cos(pitch) - target.normal * std::sin(pitch);

        // The edge of a high cymbal is struck from below, the stick pointing up.
        if (isOnTheEdge(stroke.voice))
        {
            auto height = localIn(kitPlace, target.point).y;
            auto rise = radians(std::clamp(110.f * (height - 0.9f), 0.f, 40.f));
            auto level = target.point - hand;
            level = normalize(level - up * dot(level, up));
            along = level * std::cos(rise) + up * std::sin(rise);
        }

        auto tip = target.point + target.normal * tipRadius;
        return at(tip - along * stickReach, gripTurn(side, along, isCymbal ? 38.f : 16.f));
    }

    TRS restOf(Side side) const
    {
        auto lower = Vec3 {0.f, -0.045f, 0.f};
        const auto& hand = side == Side::Left ? kit.leftHand : kit.rightHand;
        auto grip = hand.point + lower;
        auto to = kit[Drum::Snare].head.point - grip;
        auto along = normalize(Vec3 {to.x, 0.02f, to.z});

        if (how.loneCymbal)
        {
            auto ahead = pointIn(restOf(Cymbal::Ride), hitOn(Cymbal::Ride, side));
            auto player = localIn(kitPlace, seated.place.translation);
            along = normalize(Vec3 {ahead.x - player.x, 0.f, ahead.z - player.z});
            grip = ahead - along * (stickReach + 0.06f) - Vec3 {0.f, 0.06f, 0.f};
        }

        return at(pointIn(kitPlace, grip),
                  gripTurn(side, kitPlace.rotation * along, 25.f));
    }

    TRS raisedOf(Side side) const
    {
        auto grip = pointIn(seated.place, Vec3 {signOf(side) * 0.27f, 1.12f, 0.36f});
        auto along = seated.place.rotation
                     * normalize(Vec3 {-0.2f * signOf(side), 1.f, 0.25f});
        auto palm = seated.place.rotation * Vec3 {0.f, 0.f, 1.f};
        return at(grip, handTurn(along, palm));
    }

    // The hand turned so that the thumb comes up by `roll` degrees.
    static Quat gripTurn(Side side, const Vec3& along, float roll)
    {
        auto level = normalize(up - along * dot(up, along));
        auto outwards = cross(level, along) * signOf(side);
        auto back =
            level * std::cos(radians(roll)) + outwards * std::sin(radians(roll));
        return handTurn(along, back * -1.f);
    }

    const DrumKitParts& kit;
    const TRS& kitPlace;
    const FigurePose& seated;
    const DrumsPlaying& how;
    const DrumScore& score;
    const StagePose& stage;
};

// -------------------------------------------------------------------- the arms

// Around a moment: the stroke at or before it, and the one after.
template <typename T, typename TimeOf>
std::pair<const T*, const T*>
    neighbours(const std::vector<T>& list, double t, TimeOf timeOf)
{
    auto next = std::partition_point(
        list.begin(), list.end(), [&](const T& item) { return timeOf(item) <= t; });
    return {next == list.begin() ? nullptr : &*(next - 1),
            next == list.end() ? nullptr : &*next};
}

struct Lift
{
    // Degrees the tip is up, and metres the hand is.
    float tip = 0.f;
    float hand = 0.f;
};

// How far a stroke is wound up for, when the hand has `gap` seconds.
Lift windUp(const DrumStroke& stroke, float gap)
{
    auto room = std::pow(std::clamp(gap / 0.36f, 0.f, 1.f), 0.7f);
    auto tip = (26.f + 56.f * stroke.strength) * stroke.hardness * room;
    auto hand = (0.01f + 0.11f * stroke.strength * stroke.strength) * stroke.hardness * room;
    return {82.f * std::tanh(tip / 82.f), hand};
}

Lift hover(const DrumStroke& next, float gap)
{
    auto most = windUp(next, gap);
    auto far = smooth((gap - 0.3f) / 0.5f);
    return {mixed(0.62f * most.tip, 17.f, far), mixed(0.5f * most.hand, 0.025f, far)};
}

// Off the drum after a stroke: `since` seconds of the first `length`.
Lift rebound(const Lift& to, float since, float length)
{
    auto x = std::clamp(since / length, 0.f, 1.f);
    auto bounce = std::sin(pi * x);
    return {to.tip * std::sin(0.5f * pi * x) * (1.f + 0.45f * bounce * bounce),
            to.hand * smooth(x)};
}

// Up and down onto the drum: `left` seconds of the last `length`. The hand is
// on its way down before the tip is.
Lift strikeDown(const Lift& from, const Lift& most, float left, float length)
{
    constexpr auto turning = 0.5f;
    auto x = 1.f - std::clamp(left / length, 0.f, 1.f);
    auto fall = [&](float start, float power)
    {
        auto y = std::clamp((x - start) / (1.f - start), 0.f, 1.f);
        return std::cos(0.5f * pi * std::pow(y, power));
    };
    auto rise = smooth(x / turning);
    auto handRise = smooth(x / (turning - 0.08f));
    return {mixed(from.tip, most.tip, rise) * fall(turning, 1.25f),
            mixed(from.hand, most.hand, handRise) * fall(turning - 0.08f, 1.f)};
}

struct HeldStick
{
    TRS place;

    // Degrees of its lift that are the fingers', not the wrist's.
    float rock = 0.f;

    // 0 on the drum, 1 when it is well off it.
    float freedom = 0.f;
};

// 1 while the right hand reaches across to the hi-hat.
float rightAcross(const Playing& playing, double t)
{
    auto [last, next] = neighbours(playing.score.right,
                                   t,
                                   [](const DrumStroke& stroke) { return stroke.time; });

    if (last == nullptr || next == nullptr || playing.how.loneCymbal)
        return 0.f;

    auto isAcross = [](const DrumStroke& stroke)
    { return stroke.voice == DrumVoice::HiHat ? 1.f : 0.f; };
    auto way = between(last->time, t) / between(last->time, next->time);
    return mixed(isAcross(*last), isAcross(*next), smooth(way));
}

HeldStick stickAt(const Playing& playing, Side side, double t)
{
    auto [last, next] = neighbours(playing.score.hand(side),
                                   t,
                                   [](const DrumStroke& stroke) { return stroke.time; });
    auto resting = playing.restOf(side);
    auto since = last != nullptr ? between(last->time, t) : 100.f;
    auto left = next != nullptr ? between(t, next->time) : 100.f;
    auto gap = since + left;
    auto from = last != nullptr ? playing.contactOf(side, *last) : resting;
    auto to = next != nullptr ? playing.contactOf(side, *next) : from;

    if (last == nullptr)
        from = to;

    // On the way from one drum to the other once the stick is off the first,
    // and there before it comes down.
    auto shortGap = std::min(gap, 1.f);
    auto starts = std::max(0.06f * shortGap, gap - 0.62f);
    auto ends = gap - 0.2f * std::min(gap, 0.55f);
    auto way = smooth((since - starts) / (ends - starts));
    auto place = mixed(from, to, way);
    auto distance = length(to.translation - from.translation);

    auto lift = Lift {17.f, 0.025f};
    auto afterwards = std::min(0.4f * gap, 0.26f);
    auto before = std::min(0.6f * gap, 0.34f);

    if (next != nullptr)
    {
        auto waiting = hover(*next, gap);

        if (left < before)
            lift = strikeDown(waiting, windUp(*next, gap), left, before);
        else if (last != nullptr && since < afterwards)
            lift = rebound(waiting, since, afterwards);
        else
            lift = waiting;
    }
    else if (last != nullptr && since < afterwards)
        lift = rebound(lift, since, afterwards);

    if (side == Side::Left)
    {
        auto under = rightAcross(playing, t);
        lift.hand *= 1.f - 0.75f * under;
        lift.tip *= 1.f - 0.3f * under;
    }

    // Over what stands between two drums.
    lift.hand += 0.22f * distance * 4.f * way * (1.f - way);

    auto ease = smooth((since - 0.4f) / 0.6f) * smooth((left - 0.4f) / 0.6f);
    place = mixed(place, resting, ease);
    lift.tip = mixed(lift.tip, 4.f, ease);
    lift.hand = mixed(lift.hand, 0.f, ease);

    auto raised = 0.f;

    for (const auto& raise: playing.how.raises)
        if (raise.side == side)
            raised = std::max(raised, during(raise.from, raise.to, t, 0.2f));

    auto along = place.rotation * Vec3 {0.f, 0.f, 1.f};
    auto axis = normalize(cross(along, up));
    place.rotation = Quat::fromAxisAngle(axis, radians(lift.tip)) * place.rotation;
    place.translation = place.translation + up * lift.hand;

    if (raised > 0.f)
        place = mixed(place, playing.raisedOf(side), raised);

    return {place, 0.32f * lift.tip * (1.f - raised), smooth(lift.tip / 26.f)};
}

// Where the hands would go through each other, the one that is off the drum goes
// over the other.
void keepApart(std::array<HeldStick, 2>& sticks)
{
    constexpr auto room = 0.17f;
    auto middleOf = [](const HeldStick& stick)
    { return stick.place.translation - stick.place.rotation * Vec3 {0.f, 0.f, 0.05f}; };
    auto apart = length(middleOf(sticks[0]) - middleOf(sticks[1]));
    auto rise = 0.15f * smooth((room - apart) / room * 1.6f);
    auto isLeftOver = smooth(0.5f + 0.5f * (sticks[0].freedom - sticks[1].freedom) / 0.6f);
    auto& left = sticks[0];
    auto& right = sticks[1];
    left.place.translation =
        left.place.translation + up * (rise * isLeftOver * left.freedom);
    right.place.translation =
        right.place.translation + up * (rise * (1.f - isLeftOver) * right.freedom);
}

// The stick's end pushes the last fingers open as it rocks: they tell the rock.
constexpr auto openingPerRock = 0.7f;

HandPose handAround(const HandSkeleton& skeleton, float rock)
{
    auto hand = stickHand(skeleton);
    hand.finger(Finger::Middle).curl[0] -= 0.5f * openingPerRock * rock;
    hand.finger(Finger::Ring).curl[0] -= openingPerRock * rock;
    hand.finger(Finger::Little).curl[0] -= openingPerRock * rock;
    return hand;
}

float rockOf(const HandSkeleton& skeleton, const HandPose& hand)
{
    auto closed = stickHand(skeleton).finger(Finger::Ring).curl[0];
    return (closed - hand.finger(Finger::Ring).curl[0]) / openingPerRock;
}

// -------------------------------------------------------------------- the legs

// 1 when the beater is on the head, and how high the heel is, 0 to 1.
struct Press
{
    float board = 0.f;
    float heel = 0.f;
};

Press pressAt(const std::vector<SongOnset>& kicks, double t)
{
    auto [last, next] =
        neighbours(kicks, t, [](const SongOnset& kick) { return kick.time; });
    auto since = last != nullptr ? between(last->time, t) : 100.f;
    auto left = next != nullptr ? between(t, next->time) : 100.f;
    auto gap = since + left;
    auto press = Press {};

    if (auto length = std::min(0.24f, 0.55f * gap); since < length)
        press.board = 0.5f + 0.5f * std::cos(pi * since / length);

    if (auto length = std::min(0.1f, 0.45f * gap); left < length)
        press.board = std::max(press.board, 1.f - std::sin(0.5f * pi * left / length));

    // Up before the kick and down with it.
    auto windUp = std::min(0.3f, 0.75f * gap);

    if (left < windUp)
        press.heel = smooth((windUp - left) / (0.6f * windUp))
                     * smooth(left / (0.35f * windUp));

    press.heel *= std::clamp(gap / 0.3f, 0.35f, 1.f);
    return press;
}

// 1 while the left foot is on the kick pedal, which it goes to for a run.
float leftOnKick(const std::vector<SongOnset>& kicks, double t)
{
    auto [last, next] =
        neighbours(kicks, t, [](const SongOnset& kick) { return kick.time; });

    if (last != nullptr && next != nullptr && next->time - last->time < 1.1)
        return 1.f;

    auto after = last != nullptr ? smooth(1.f - (between(last->time, t) - 0.15f) / 0.35f)
                                 : 0.f;
    auto before =
        next != nullptr ? smooth(1.f - (between(t, next->time) - 0.15f) / 0.35f) : 0.f;
    return std::max(after, before);
}

// The foot's ball on a footboard as it is now, in the kit's space, and how far
// the board's toe end is up.
struct OnBoard
{
    Vec3 ball;
    float slope = 0.f;
};

OnBoard onBoard(const StagePose& stage,
                const Props::BodyAnchor& anchor,
                NodeHandle board)
{
    const auto& local = stage.rest(anchor.node).translation;
    auto hinge = anchor.point - stage.rest(board).rotation * local;
    auto turn = stage.getPose().locals[board.index].rotation;
    auto ahead = turn * Vec3 {0.f, 0.f, 1.f};
    return {hinge + turn * local, std::asin(std::clamp(ahead.y, -1.f, 1.f)) * 180.f / pi};
}

void putFoot(const FigureParts& player,
             FigurePose& pose,
             const TRS& kitPlace,
             Side side,
             const OnBoard& where,
             float heel)
{
    const auto& skeleton = player.body.skeleton;
    auto joints = placementsOf(skeleton, pose.body);
    auto foot = combined(
        pose.place, joints[Characters::indexOf(on(side, Joint::LeftFoot))]);
    auto ball = localIn(
        foot, pointsOf(player, pose).soles[side == Side::Left ? 0 : 1].translation);
    ball.y = 0.f;

    auto position = localIn(pose.place, pointIn(kitPlace, where.ball));
    auto turn = turnY(signOf(side) * 9.f) * turnX(heel - where.slope);
    placeFoot(skeleton,
              pose.body,
              side,
              {.position = position - turn * ball,
               .rotation = turn,
               .kneeHint = Vec3 {1.35f * position.x, 1.1f, 0.6f}});
}

void playPedals(const FigureParts& player,
                FigurePose& pose,
                const Playing& playing,
                double t,
                StagePose& stage)
{
    const auto& kit = playing.kit;
    auto right = pressAt(playing.score.rightKicks, t);
    auto left = pressAt(playing.score.leftKicks, t);
    auto onKick = leftOnKick(playing.score.leftKicks, t);
    auto open = std::max(playing.hatOpenAt(t) * (1.f - onKick), 0.12f * onKick);

    poseKickPedal(stage, kit.rightPedal, right.board);
    poseKickPedal(stage, kit.leftPedal, left.board);
    poseHiHat(stage, kit.hiHat, open);

    putFoot(player,
            pose,
            playing.kitPlace,
            Side::Right,
            onBoard(stage, kit.rightFoot, kit.rightPedal.footboard),
            3.f + 20.f * right.heel);

    auto hat = onBoard(stage, kit.leftFootOnHiHat, kit.hiHat.footboard);
    auto kick = onBoard(stage, kit.leftFootOnKick, kit.leftPedal.footboard);
    auto ball = mixed(hat.ball, kick.ball, onKick)
                + up * (0.05f * 4.f * onKick * (1.f - onKick));
    putFoot(player,
            pose,
            playing.kitPlace,
            Side::Left,
            {ball, mixed(hat.slope, kick.slope, onKick)},
            3.f + onKick * 20.f * left.heel);
}

// -------------------------------------------------------------------- the body

// The middle of what he plays around a moment, weighed with `usual`.
Vec3 middleOfStrokes(const Playing& playing,
                     double t,
                     float reach,
                     const Vec3& usual,
                     float usualWeight)
{
    auto sum = usual * usualWeight;
    auto weights = usualWeight;

    for (auto side: sides)
        for (const auto& stroke: playing.score.hand(side))
        {
            auto away = std::abs(between(t, stroke.time)) / reach;

            if (away >= 1.f)
                continue;

            auto weight = smooth(1.f - away) * stroke.strength;
            sum += playing.targetOf(side, stroke).point * weight;
            weights += weight;
        }

    return sum / weights;
}

// 1 on an accent, 0 between two.
float nodAt(const std::vector<double>& accents, double t)
{
    auto [last, next] = neighbours(accents, t, [](double time) { return time; });
    auto since = last != nullptr ? between(*last, t) : 100.f;
    auto left = next != nullptr ? between(t, *next) : 100.f;
    auto gap = since + left;
    auto length = std::min(0.5f * gap, 0.34f);
    return std::max(smooth(1.f - since / length), smooth(1.f - left / length));
}

// 1 as long as he plays.
float busyAt(const Playing& playing, double t)
{
    auto away = 100.f;

    for (auto side: sides)
        for (const auto& stroke: playing.score.hand(side))
            away = std::min(away, std::abs(between(t, stroke.time)));

    for (const auto& kick: playing.score.rightKicks)
        away = std::min(away, std::abs(between(t, kick.time)));

    return smooth((2.f - away) / 1.2f);
}

float blinking(double t)
{
    constexpr auto every = 3.3;
    auto number = std::floor(t / every);
    auto wobble = std::sin(number * 78.233) * 43758.5453;
    wobble -= std::floor(wobble);
    return blinkAt(t - (number + 0.75 * wobble) * every);
}

// How far the shoulders have to come along, level, for a hand that is too far
// for the arm. In the figure's own space; it sets in softly.
Vec3 missingReach(const FigurePose& pose, Side side, const TRS& stick)
{
    constexpr auto enough = 0.57f;
    constexpr auto softness = 0.025f;
    auto to = localIn(pose.place, stick.translation)
              - Vec3 {signOf(side) * 0.19f, 1.05f, 0.07f};
    auto far = length(to);
    auto missing = softness * std::log1p(std::exp((far - enough) / softness));
    return Vec3 {to.x, 0.f, to.z} * (missing / far);
}

void moveBody(const FigureParts& player,
              FigurePose& pose,
              const Playing& playing,
              const std::vector<double>& accents,
              const std::array<HeldStick, 2>& sticks,
              double t)
{
    const auto& how = playing.how;
    auto lively = how.liveliness;
    auto busy = busyAt(playing, t);
    auto nod = nodAt(accents, t) * busy * lively;
    auto breath = static_cast<float>(std::sin(1.5 * t));
    auto usual = pointIn(playing.kitPlace, Vec3 {0.f, 0.80f, 0.85f});

    if (how.loneCymbal)
        usual = playing.targetOf(Side::Right, {}).point;

    auto middle = localIn(pose.place, middleOfStrokes(playing, t, 0.55f, usual, 0.5f));

    if (how.loneCymbal)
        leanTorso(pose.body, 0.7f * breath + 1.f * nod);
    else
    {
        auto far = std::hypot(middle.x, middle.z) - 0.72f;
        auto missing = Vec3 {};

        for (auto side: sides)
            missing += missingReach(pose, side, sticks[side == Side::Left ? 0 : 1].place);

        auto degreesPerMetre = 175.f * how.reachLean;
        auto towards = lively * how.reachLean;
        leanTorso(pose.body,
                  0.7f * breath + lively * (2.f * busy + 4.f * nod)
                      + towards * 14.f * far + degreesPerMetre * missing.z,
                  towards * 9.f * middle.x + degreesPerMetre * missing.x,
                  lively * 34.f * middle.x);
    }

    auto expressionNow = blend(pose.face, expression(Expression::Concentration), 0.25f * busy);

    for (const auto& face: how.faces.empty() ? filmFaces() : how.faces)
        expressionNow = blend(expressionNow,
                              expression(face.expression),
                              face.amount * during(face.from, face.to, t, 0.15f));

    pose.face = expressionNow;

    auto seen = middleOfStrokes(playing, t, 0.9f, usual, 1.6f);

    for (const auto& look: how.looks)
        seen = mixed(seen, look.point, during(look.from, look.to, t, 0.3f));

    lookAt(player, pose, seen, {.chest = 0.08f, .head = 0.75f});
    auto lids = FacePose {};
    lids.lids[0] = lids.lids[1] = blinking(t);
    pose.face = added(pose.face, lids);

    // Up a little between the beats, and down on them.
    pose.body[Joint::Neck] = pose.body[Joint::Neck] * turnX(6.f * nod - 2.f * busy * lively);
    pose.body[Joint::Head] = pose.body[Joint::Head] * turnX(8.f * nod - 3.f * busy * lively);
}

void swingCymbals(const Playing& playing, double t, StagePose& stage)
{
    const auto& kit = playing.kit;

    if (playing.how.loneCymbal)
    {
        auto place = *playing.how.loneCymbal;
        place.rotation = place.rotation * playing.swingOf(Cymbal::Ride, t);
        stage.place(kit[Cymbal::Ride].cymbal, place);
        return;
    }

    for (int i = 0; i < Props::cymbalCount; ++i)
    {
        auto cymbal = static_cast<Cymbal>(i);
        stage.turn(kit[cymbal].cymbal, playing.swingOf(cymbal, t));
    }
}
} // namespace

const std::vector<DrumPassage>& filmDrumming()
{
    using enum DrumVoice;
    constexpr auto groove = DrumStyle::Groove;
    constexpr auto roll = DrumStyle::Roll;

    static const auto passages = std::vector<DrumPassage> {
        // 010 and 014: from the snare across the toms.
        {16.55, 17.60, roll, HiHat, {Snare, RackTom1, RackTom2, FloorTom}},
        {22.20, 23.30, roll, HiHat, {Snare, RackTom1, RackTom2, FloorTom}, 1.2f},
        // 018, 019: the right arm pumps on the hi-hat.
        {25.30, 28.00, groove, HiHat, {}, 1.1f},
        // 022, 023: the foot alone on the hi-hat.
        {28.80, 32.44, groove, Ride, {}, 0.7f},
        // 033: the left hand on the snare's rim, the right one on the cymbals.
        {40.80, 42.20, groove, Ride, {}, 1.f, 2, true},
        // 044, 046: the snare, hands in turn.
        {53.75, 54.95, roll, HiHat, {Snare}},
        {55.85, 58.25, roll, HiHat, {Snare}},
        // 048, 052 to 054: from the hi-hat to the snare and back.
        {58.90, 61.60, groove, HiHat, {}, 1.2f, 2, false, true},
        {65.30, 70.80, groove, HiHat, {}, 1.2f, 2, false, true},
        // 058, 062, 065.
        {73.15, 74.05, roll, HiHat, {Snare, RackTom1, Snare}},
        {78.90, 79.75, roll, HiHat, {RackTom1, Snare, RackTom2, FloorTom}, 1.1f},
        {83.10, 84.55, roll, HiHat, {Snare}},
        // 067, 069: arms crossing, then a fill away to the right.
        {85.35, 86.55, roll, HiHat, {RackTom1, Snare, FloorTom, Snare}, 1.1f},
        {88.55, 89.20, roll, HiHat, {RackTom1, RackTom2, FloorTom}, 1.1f},
        // 071 to 075.
        {89.90, 91.90, groove, Ride},
        {97.05, 98.75, groove, Ride, {}, 1.1f},
        {98.75, 99.50, roll, HiHat, {Snare, RackTom1, RackTom2}, 1.1f},
        // 082 to 086: one long fill.
        {104.25,
         107.95,
         roll,
         HiHat,
         {FloorTom, Snare, RackTom2, FloorTom, RackTom1, Snare, FloorTom, RackTom2, Snare}},
        // 089, 093.
        {112.40, 113.50, roll, HiHat, {Snare, RackTom1, RackTom2, FloorTom}},
        {118.30, 119.20, roll, HiHat, {Snare}},
        // 102 to 107.
        {132.00, 136.65, roll, HiHat, {FloorTom}},
        // 112.
        {141.70, 142.55, roll, HiHat, {FloorTom, Snare, RackTom1, RackTom2}, 1.2f},
        // 115, 116: the right hand at the far cymbals.
        {145.40, 149.70, groove, Ride, {}, 1.2f},
        // 119.
        {152.65, 153.70, roll, HiHat, {Snare, FloorTom, Snare}, 1.2f},
        // 121, 122: from the far cymbal to the snare and back.
        {156.00, 159.30, groove, Ride, {}, 1.35f, 2, false, true},
        // 125, 126, 129.
        {162.30, 165.10, groove, FloorTom, {}, 1.2f, 2, false, true},
        {168.30, 169.90, groove, FloorTom, {}, 1.1f}};
    return passages;
}

DrumScore drumScore(const DrumsPlaying& how)
{
    return Composer {how}.score;
}

FigurePose seatAtDrums(const FigureParts& player,
                       const Props::DrumKitParts& kit,
                       const TRS& kitPlace)
{
    auto ahead = kitPlace.rotation * Vec3 {0.f, 0.f, 1.f};
    auto foot = [&](const Props::BodyAnchor& anchor)
    { return FootPlace {.position = pointIn(kitPlace, anchor.point), .heelUp = -5.f}; };

    return seatAt(player,
                  {.seat = pointIn(kitPlace, kit.seat.point),
                   .facing = std::atan2(ahead.x, ahead.z) * 180.f / pi,
                   .lean = 9.f,
                   .floorHeight = kitPlace.translation.y,
                   .leftFoot = foot(kit.leftFootOnHiHat),
                   .rightFoot = foot(kit.rightFoot)});
}

FigurePose playDrums(const FigureParts& player,
                     const Props::DrumKitParts& kit,
                     const TRS& kitPlace,
                     const FigurePose& seated,
                     double filmTime,
                     const DrumsPlaying& how,
                     StagePose& pose)
{
    auto composer = Composer {how};
    auto playing = Playing {kit, kitPlace, seated, how, composer.score, pose};
    auto played = seated;

    auto sticks = std::array {stickAt(playing, Side::Left, filmTime),
                              stickAt(playing, Side::Right, filmTime)};
    keepApart(sticks);

    moveBody(player, played, playing, composer.accents, sticks, filmTime);

    if (how.feet && !how.loneCymbal)
        playPedals(player, played, playing, filmTime, pose);

    if (how.hands)
    {
        for (auto side: sides)
        {
            const auto& skeleton = player.hand(side).skeleton;
            const auto& stick = sticks[side == Side::Left ? 0 : 1];
            played.hand(side) = handAround(skeleton, stick.rock);
            holdAt(player,
                   played,
                   side,
                   stick.place,
                   stickInHand(skeleton, stick.rock),
                   {.elbowRaise = 14.f});
        }

        swingCymbals(playing, filmTime, pose);
    }

    return played;
}

TRS drumStickIn(const FigureParts& player, const FigurePose& played, Side side)
{
    const auto& skeleton = player.hand(side).skeleton;
    auto rock = rockOf(skeleton, played.hand(side));
    return heldIn(player, played, side, stickInHand(skeleton, rock));
}

void placeDrumSticks(StagePose& pose,
                     const FigureParts& player,
                     const FigurePose& played,
                     const Props::DrumStickPair& sticks)
{
    pose.place(sticks.right.root, drumStickIn(player, played, Side::Right));
    pose.place(sticks.left.root, drumStickIn(player, played, Side::Left));
}

Vec3 strokePoint(const Props::DrumKitParts& kit,
                 const TRS& kitPlace,
                 const FigurePose& seated,
                 Side side,
                 const DrumStroke& stroke,
                 const DrumsPlaying& how,
                 const StagePose& pose)
{
    auto score = drumScore(how);
    auto target =
        Playing {kit, kitPlace, seated, how, score, pose}.targetOf(side, stroke);
    return target.point + target.normal * tipRadius;
}
} // namespace Avenger::Performance
