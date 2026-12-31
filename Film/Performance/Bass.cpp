#include "Film/Performance/Bass.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace Avenger::Performance
{
namespace
{
using namespace Characters;
using namespace Props;

constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto toDegrees = 180.f / pi;

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

Vec3 mix(const Vec3& from, const Vec3& to, float amount)
{
    return from + (to - from) * amount;
}

float smooth(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float smooth(double from, double to, double value)
{
    return smooth(0.f, 1.f, static_cast<float>((value - from) / (to - from)));
}

float wave(double turns)
{
    return static_cast<float>(std::sin(2.0 * std::numbers::pi * turns));
}

// 0 to 1, always the same for the same number.
float chance(std::uint32_t number, std::uint32_t purpose)
{
    auto x = number * 0x9e3779b9u + purpose * 0x85ebca6bu + 0x3c6ef372u;
    x = (x ^ (x >> 16)) * 0x7feb352du;
    x = (x ^ (x >> 15)) * 0x846ca68bu;
    x ^= x >> 16;
    return static_cast<float>(x & 0xffffffu) / static_cast<float>(0x1000000u);
}

TRS inverseOf(const TRS& placement)
{
    auto back = placement.rotation.conjugate();
    return at((back * placement.translation) * -1.f, back);
}

Vec3 pointIn(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * point;
}

TRS jointOf(const FigureParts& player, const FigurePose& pose, Joint joint)
{
    auto joints = placementsOf(player.body.skeleton, pose.body);
    return combined(pose.place, joints[Characters::indexOf(joint)]);
}

// ---------------------------------------------------------------------------
// Body against bass.

// On the edge of the body's waist that sits on the thigh.
constexpr auto waist = Vec3 {0.02f, -0.127f, 0.012f};

// How far the shirt's front is through the back of the bass, in metres; far
// below 0 when they are not in front of each other.
float bellyThrough(const FigureParts& player, const FigurePose& pose, const TRS& bassPlace)
{
    const auto& skeleton = player.body.skeleton;
    auto joints = placementsOf(skeleton, pose.body);
    auto toBass = inverseOf(bassPlace);
    auto wide = 1.f + 0.11f * skeleton.shape.build;
    auto deepest = -1.f;

    auto placeOf = [&](Joint joint)
    { return combined(pose.place, joints[Characters::indexOf(joint)]); };

    const TRS spine[] = {placeOf(Joint::Pelvis),
                         placeOf(Joint::SpineLow),
                         placeOf(Joint::SpineMid),
                         placeOf(Joint::Chest)};

    for (int part = 0; part < 4; ++part)
        for (int i = 0; i < 4; ++i)
        {
            auto up = static_cast<float>(i) / 4.f;
            const auto& from = spine[part];
            auto middle = part < 3 ? mix(from.translation, spine[part + 1].translation, up)
                                   : pointIn(from, {0.f, 0.1f * up, 0.f});

            for (auto angle: {-50.f, -25.f, 0.f, 25.f, 50.f})
            {
                auto around = angle / toDegrees;
                auto front = Vec3 {0.165f * std::sin(around), 0.f, 0.118f * std::cos(around)};
                auto shirt = middle + from.rotation * (front * (wide * skeleton.scale));
                auto local = pointIn(toBass, shirt);
                auto isBehind = local.x > -0.22f && local.x < 0.27f && local.y > -0.13f
                                && local.y < 0.14f;

                if (isBehind)
                    deepest = std::max(deepest, local.z);
            }
        }

    return deepest;
}

// How far in front of the chest's joint the shirt is, at a place on the chest;
// beside or above the chest it is the joint's own plane. As in Outfit.cpp.
float shirtFront(const Characters::BodySkeleton& skeleton, float x, float y)
{
    struct Row
    {
        float y, halfWidth, halfDepth, z;
    };

    // Up from the joint, for someone 1.75 m tall.
    constexpr auto rows = std::array {Row {-0.12f, 0.163f, 0.113f, 0.002f},
                                      Row {0.f, 0.171f, 0.118f, 0.003f},
                                      Row {0.06f, 0.178f, 0.121f, 0.001f},
                                      Row {0.105f, 0.177f, 0.117f, -0.004f},
                                      Row {0.14f, 0.162f, 0.103f, -0.009f},
                                      Row {0.165f, 0.138f, 0.089f, -0.013f},
                                      Row {0.185f, 0.095f, 0.077f, -0.013f},
                                      Row {0.208f, 0.07f, 0.068f, -0.011f}};
    auto height = std::max(y / skeleton.torsoScale, rows.front().y);

    if (height >= rows.back().y)
        return 0.f;

    auto next = std::size_t {1};

    while (rows[next].y <= height)
        ++next;

    const auto& a = rows[next - 1];
    const auto& b = rows[next];
    auto share = (height - a.y) / (b.y - a.y);
    auto wide = 1.f + 0.11f * skeleton.shape.build;
    auto shoulders = 0.4f + 0.6f * skeleton.shape.shoulderWidth;
    auto across = std::abs(x) / (skeleton.scale * wide * shoulders * mix(a.halfWidth, b.halfWidth, share));

    if (across >= 1.f)
        return 0.f;

    auto deep = std::pow(1.f - std::pow(across, 2.35f), 1.f / 2.35f);
    return skeleton.scale * (mix(a.z, b.z, share) + wide * deep * mix(a.halfDepth, b.halfDepth, share));
}

// On top of the right thigh, at a share of its length from the hip.
Vec3 thighTop(const FigureParts& player, const FigurePose& pose, float along)
{
    const auto& skeleton = player.body.skeleton;
    auto hip = jointOf(player, pose, Joint::RightThigh);
    auto thick = mix(0.093f, 0.074f, std::clamp(along / 0.6f, 0.f, 1.f)) * skeleton.girth;
    auto down = hip.rotation * Vec3 {0.f, -1.f, 0.f};
    auto up = Vec3 {0.f, 1.f, 0.f};
    up = normalize(up - down * dot(up, down));
    return hip.translation + down * (along * skeleton.thigh) + up * thick;
}

Quat facingOf(const FigurePose& pose)
{
    return pose.place.rotation;
}

// The bass in front of a player who stands at attention, relative to his chest.
TRS onStrap(const FigureParts& player, const BassHold& how)
{
    auto pose = standAt(player, {});
    auto hips = jointOf(player, pose, Joint::Pelvis).translation;
    auto turn = turnY(-how.forwards) * turnX(-how.tilt) * turnZ(how.rise);
    auto near = 0.02f;
    auto far = 0.3f;

    for (int i = 0; i < 16; ++i)
    {
        auto middle = 0.5f * (near + far);
        auto place = at(hips + Vec3 {-0.07f, how.height, middle}, turn);
        (bellyThrough(player, pose, place) > 0.002f ? near : far) = middle;
    }

    auto place = at(hips + Vec3 {-0.07f, how.height, far}, turn);
    return combined(inverseOf(jointOf(player, pose, Joint::Chest)), place);
}
} // namespace

TRS holdBass(const FigureParts& player, const FigurePose& pose, const BassHold& how)
{
    if (how.posture == BassPosture::Standing)
        return combined(jointOf(player, pose, Joint::Chest), onStrap(player, how));

    auto turn = facingOf(pose) * turnY(-how.forwards) * turnX(-how.tilt) * turnZ(how.rise);

    auto placeAt = [&](float along)
    { return at(thighTop(player, pose, along) - turn * waist, turn); };

    // As close to the hip as the belly leaves it.
    auto near = 0.05f;
    auto far = 0.75f;

    for (int i = 0; i < 16; ++i)
    {
        auto middle = 0.5f * (near + far);
        (bellyThrough(player, pose, placeAt(middle)) > 0.002f ? near : far) = middle;
    }

    return placeAt(far);
}

BassStrapOptions bassStrapFor(const FigureParts& player,
                              const FigurePose& pose,
                              const TRS& bassPlace,
                              BassStrapStyle style)
{
    auto toBass = inverseOf(bassPlace);
    auto chest = jointOf(player, pose, Joint::Chest);
    auto shoulder = pointsOf(player, pose).shoulderTops[0] + chest.rotation * Vec3 {0.f, 0.008f, 0.f};
    auto back = pointIn(chest, Vec3 {0.f, 0.f, -0.135f} * player.body.skeleton.scale);
    return {.style = style,
            .shoulder = pointIn(toBass, shoulder),
            .middleOfBack = pointIn(toBass, back)};
}

BassStrapOptions bassStrapOver(const FigureParts& player,
                               const FigurePose& pose,
                               const TRS& bassPlace,
                               const BassParts& bass,
                               BassStrapStyle style)
{
    auto strap = bassStrapFor(player, pose, bassPlace, style);
    auto chest = jointOf(player, pose, Joint::Chest);
    auto toChest = combined(inverseOf(chest), bassPlace);
    auto toBass = inverseOf(toChest);
    auto horn = pointIn(toChest, bass.hornButton);
    auto shoulder = pointIn(toChest, strap.shoulder);

    struct Along
    {
        float share;
        Vec3 outwards;
    };

    constexpr auto along = std::array {Along {0.3f, {0.2f, 0.f, 1.f}},
                                       Along {0.55f, {0.1f, 0.15f, 1.f}},
                                       Along {0.8f, {0.f, 0.5f, 0.87f}}};

    auto over = BassStrapChest {.turn = toBass.rotation};

    // Pulled straight, but never through the shirt.
    for (std::size_t i = 0; i < along.size(); ++i)
    {
        auto point = mix(horn, shoulder, along[i].share);
        point.z = std::max(point.z, shirtFront(player.body.skeleton, point.x, point.y) + 0.008f);
        over.front[i] = {pointIn(toBass, point), toBass.rotation * normalize(along[i].outwards)};
    }

    strap.chest = over;
    return strap;
}

BassFit playerBehind(const FigureParts& player, const TRS& bassPlace, const BehindBass& how)
{
    auto neck = bassPlace.rotation * Vec3 {1.f, 0.f, 0.f};
    auto facing = std::atan2(-neck.z, neck.x) * toDegrees + how.turn;
    auto forwards = turnY(facing) * Vec3 {0.f, 0.f, 1.f};
    auto left = turnY(facing) * Vec3 {1.f, 0.f, 0.f};

    auto seatBehind = [&](float distance)
    {
        auto seat = bassPlace.translation + left * how.alongNeck - forwards * distance;
        seat.y = how.posture == BassPosture::Standing ? how.floorHeight : how.seatHeight;
        return seat;
    };

    auto poseBehind = [&](float distance)
    {
        auto seat = seatBehind(distance);

        if (how.posture == BassPosture::Standing)
            return standAt(player, {.position = seat, .facing = facing, .lean = how.lean});

        if (how.posture == BassPosture::CrossLegged)
            return poseAt({seat.x, how.floorHeight, seat.z},
                          facing,
                          sitCrossLegged(player.body.skeleton,
                                         {.seatHeight = how.seatHeight - how.floorHeight,
                                          .lean = how.lean}));

        return seatAt(player,
                      {.seat = seat,
                       .facing = facing,
                       .lean = how.lean,
                       .floorHeight = how.floorHeight});
    };

    auto near = 0.f;
    auto far = 0.5f;

    for (int i = 0; i < 16; ++i)
    {
        auto middle = 0.5f * (near + far);
        (bellyThrough(player, poseBehind(middle), bassPlace) > 0.002f ? near : far) = middle;
    }

    auto fit = BassFit {};
    fit.pose = poseBehind(far);
    fit.seat = seatBehind(far);
    fit.bellyGap = -bellyThrough(player, fit.pose, bassPlace);

    if (how.posture == BassPosture::Standing)
        return fit;

    // The nearest point of the thigh to the waist, up and down.
    auto edge = pointIn(bassPlace, waist);
    auto nearest = 10.f;

    for (int i = 0; i <= 20; ++i)
    {
        auto top = thighTop(player, fit.pose, static_cast<float>(i) / 20.f);
        auto apart = std::hypot(top.x - edge.x, top.z - edge.z);

        if (apart < nearest)
        {
            nearest = apart;
            fit.thighGap = edge.y - top.y;
        }
    }

    return fit;
}

namespace
{
// ---------------------------------------------------------------------------
// Walking.

struct PathPlace
{
    Vec3 position;
    float facing = 0.f;
};

PathPlace mix(const WalkPoint& from, const WalkPoint& to, float amount)
{
    return {mix(from.position, to.position, amount), mix(from.facing, to.facing, amount)};
}

// Through the points with a speed that has no jumps, from rest to rest.
PathPlace placeOnPath(const std::vector<WalkPoint>& path, double time)
{
    if (path.empty())
        return {};

    if (time <= path.front().time)
        return {path.front().position, path.front().facing};

    if (time >= path.back().time)
        return {path.back().position, path.back().facing};

    auto after = std::size_t {1};

    while (path[after].time <= time)
        ++after;

    auto slopeAt = [&](std::size_t i)
    {
        if (i == 0 || i + 1 == path.size())
            return PathPlace {};

        auto span = 1.f / static_cast<float>(path[i + 1].time - path[i - 1].time);
        return PathPlace {(path[i + 1].position - path[i - 1].position) * span,
                          (path[i + 1].facing - path[i - 1].facing) * span};
    };

    const auto& a = path[after - 1];
    const auto& b = path[after];
    auto span = static_cast<float>(b.time - a.time);
    auto u = static_cast<float>(time - a.time) / span;
    auto weight = u * u * (3.f - 2.f * u);
    auto leaving = u * (1.f - u) * (1.f - u) * span;
    auto arriving = u * u * (u - 1.f) * span;
    auto from = slopeAt(after - 1);
    auto to = slopeAt(after);
    auto place = mix(a, b, weight);
    place.position += from.position * leaving + to.position * arriving;
    place.facing += from.facing * leaving + to.facing * arriving;
    return place;
}

// How far he has walked by when.
class WalkedPath
{
public:
    explicit WalkedPath(const std::vector<WalkPoint>& pathToWalk)
        : path(pathToWalk)
    {
        distances.push_back(0.f);

        for (int i = 1; i <= pieces; ++i)
            distances.push_back(distances.back()
                                + length(placeAt(i).position - placeAt(i - 1).position));
    }

    float total() const { return distances.back(); }

    float distanceAt(double time) const
    {
        auto share = std::clamp((time - path.front().time) / duration(), 0.0, 1.0);
        auto place = static_cast<float>(share) * static_cast<float>(pieces);
        auto i = std::min(static_cast<int>(place), pieces - 1);
        return mix(distances[size_t(i)], distances[size_t(i) + 1], place - static_cast<float>(i));
    }

    PathPlace placeAfter(float distance) const
    {
        auto next = std::lower_bound(distances.begin(), distances.end(), distance);

        if (next == distances.begin())
            return placeAt(0);

        if (next == distances.end())
            return placeAt(pieces);

        auto i = static_cast<int>(next - distances.begin());
        auto before = distances[size_t(i) - 1];
        auto part = (distance - before) / std::max(*next - before, 1e-6f);
        auto a = placeAt(i - 1);
        auto b = placeAt(i);
        return {mix(a.position, b.position, part), mix(a.facing, b.facing, part)};
    }

private:
    static constexpr auto pieces = 160;

    double duration() const { return std::max(path.back().time - path.front().time, 1e-3); }

    PathPlace placeAt(int i) const
    {
        return placeOnPath(path, path.front().time + duration() * i / pieces);
    }

    const std::vector<WalkPoint>& path;
    std::vector<float> distances;
};

struct Step
{
    Vec3 ball;
    float facing = 0.f;
};

// Under the ball of the foot, from under the ankle, for the left one.
Vec3 ballFromAnkle(const BodySkeleton& skeleton, Side side)
{
    return Vec3 {-0.006f * signOf(side), 0.f, 0.125f} * skeleton.scale;
}
} // namespace

FigurePose walkWithBass(const FigureParts& player, const BassWalk& walk, double filmTime)
{
    const auto& skeleton = player.body.skeleton;

    if (walk.path.empty())
        return standAt(player, {});

    auto path = WalkedPath {walk.path};
    auto now = placeOnPath(walk.path, filmTime);
    auto steps = std::max(std::round(path.total() / walk.step), 1.f);
    auto step = std::max(path.total() / steps, 1e-4f);

    // Foot n, the left ones being even, lands at phase n and half a step ahead of
    // the body. He starts and ends with one foot just landed.
    auto phase = 1.f + path.distanceAt(filmTime) / step;

    auto landing = [&](int n)
    {
        auto side = n % 2 == 0 ? Side::Left : Side::Right;

        // The first and last of them are beyond the path's ends.
        auto beyond = (static_cast<float>(n) - 0.5f) * step;
        auto place = path.placeAfter(beyond);
        auto outside = beyond < 0.f ? beyond : std::max(beyond - path.total(), 0.f);
        auto ahead = turnY(place.facing);
        auto middle = place.position + ahead * Vec3 {0.f, 0.f, outside};
        auto toesOut = 7.f * signOf(side);
        auto ankle = middle + ahead * Vec3 {signOf(side) * 0.075f, 0.f, -0.05f};
        return Step {ankle + turnY(place.facing + toesOut) * ballFromAnkle(skeleton, side),
                     place.facing + toesOut};
    };

    auto pose = standAt(player, {.position = now.position, .facing = now.facing});
    auto toRoot = inverseOf(pose.place);
    auto isMoving = std::min(smooth(walk.path.front().time, walk.path.front().time + 0.4, filmTime),
                             1.f - smooth(walk.path.back().time - 0.4, walk.path.back().time, filmTime));

    // Lowest with both feet down, highest over the standing foot in between.
    pose.body.pelvis.y -= (0.012f + 0.2f * step * step)
                          + 0.007f * isMoving * (1.f + std::cos(2.f * pi * phase));

    // 1 over the left foot and -1 over the right one; the hip of the foot that
    // lands is ahead, and the chest turns against it.
    auto bearing = std::sin(pi * phase);
    auto landed = std::cos(pi * phase) * isMoving;
    pose.body.pelvis.x += 0.016f * bearing;
    pose.body[Joint::Pelvis] = turnY(-3.5f * landed) * turnZ(1.2f * bearing);
    leanTorso(pose.body, walk.lean, bearing, 4.f * landed);

    for (auto side: {Side::Left, Side::Right})
    {
        // The last of this foot's steps to have landed.
        auto parity = side == Side::Left ? 0 : 1;
        auto n = 2 * static_cast<int>(std::floor((phase - static_cast<float>(parity)) / 2.f)) + parity;
        auto from = landing(n);
        auto to = landing(n + 2);

        // In the air from soon after the other has landed.
        constexpr auto bothDown = 0.22f;
        auto since = phase - static_cast<float>(n);
        auto swing = std::clamp((since - 1.f - bothDown) / (1.f - bothDown), 0.f, 1.f);
        auto rolling = isMoving * smooth(0.6f, 1.f + bothDown, since);
        auto gone = smooth(0.f, 1.f, swing);
        auto size = std::min(step / 0.45f, 1.f);
        auto heel = 30.f * size * rolling * (1.f - smooth(0.05f, 0.6f, swing))
                    - 14.f * size * smooth(0.55f, 0.85f, swing) * (1.f - smooth(0.9f, 1.f, swing));
        auto ball = mix(from.ball, to.ball, gone);
        ball.y += (0.02f + 0.03f * size) * std::pow(std::sin(pi * swing), 2.f);
        auto turn = toRoot.rotation * turnY(mix(from.facing, to.facing, gone)) * turnX(heel);
        placeFoot(skeleton,
                  pose.body,
                  side,
                  {.position = pointIn(toRoot, ball) - turn * ballFromAnkle(skeleton, side),
                   .rotation = turn});
    }

    return pose;
}

// ---------------------------------------------------------------------------
// The music.

namespace
{
constexpr auto closest = 0.1;

// Played on the sixteenths where the band is busy and none of its own onsets
// can be told from the kick.
std::vector<BassNote> noteTimes(const SongMap& song)
{
    auto notes = std::vector<BassNote> {};

    for (const auto& onset: song.onsets(SongBand::Bass))
    {
        auto kick = song.nextOnset(SongBand::Kick, onset.time - 0.03);
        auto isKick = kick && kick->time < onset.time + 0.03 && kick->strength > 0.8f * onset.strength;

        if (!isKick)
            notes.push_back({.time = onset.time, .strength = onset.strength});
    }

    auto own = notes;
    auto isFree = [&](double time)
    {
        auto near = std::lower_bound(own.begin(),
                                     own.end(),
                                     time - 1.1 * closest,
                                     [](const BassNote& note, double value) { return note.time < value; });
        return near == own.end() || near->time > time + 1.1 * closest;
    };

    // The grid has no bounds to ask for: find its start.
    auto start = 0.0;

    while (start < song.getDuration() && !song.sixteenthAt(start))
        start += 0.05;

    if (auto first = song.sixteenthAt(start))
        for (auto n = static_cast<int>(std::ceil(*first));; ++n)
        {
            auto time = song.timeOfSixteenth(n);

            if (!song.sixteenthAt(time))
                break;

            auto activity = song.activity(SongBand::Bass, time, 2.0);
            auto every = activity > 5.5f ? 1 : activity > 2.2f ? 2 : activity > 0.8f ? 4 : 0;
            auto isHeard = song.energy(SongBand::Bass, time) > 0.06f;

            if (every > 0 && n % every == 0 && isHeard && isFree(time))
                notes.push_back({.time = time,
                                 .strength = 0.4f + 0.35f * song.energy(SongBand::Bass, time + 0.03)});
        }

    std::sort(notes.begin(),
              notes.end(),
              [](const BassNote& a, const BassNote& b) { return a.time < b.time; });

    auto spaced = std::vector<BassNote> {};

    for (const auto& note: notes)
        if (spaced.empty() || note.time - spaced.back().time >= closest)
            spaced.push_back(note);
        else if (note.strength > spaced.back().strength
                 && (spaced.size() < 2 || note.time - spaced[spaced.size() - 2].time >= closest))
            spaced.back() = note;

    return spaced;
}

// Roots held and plucked again, with a fifth, a seventh or an octave now and
// then, and a new root on a strong accent.
void addFingering(std::vector<BassNote>& notes)
{
    struct Place
    {
        int strings = 0;
        int stretch = 0;
    };

    constexpr Place places[] = {{0, 0}, {1, 2}, {2, 2}, {1, 0}};
    auto position = 0.f;
    auto root = 1;
    auto since = -10.0;
    auto moves = std::uint32_t {0};

    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        auto& note = notes[i];
        auto index = static_cast<std::uint32_t>(i);
        auto gap = i > 0 ? note.time - notes[i - 1].time : 1.0;
        auto isDue = (note.strength > 0.65f && note.time - since > 1.7 && gap > 0.2)
                     || (note.time - since > 5.5 && gap > 0.13);

        if (isDue)
        {
            // Never the same place twice.
            auto step = 1 + static_cast<int>(2.999f * chance(moves, 1));
            auto third = static_cast<int>(std::lround(3.f * position));
            position = static_cast<float>((third + step) % 4) / 3.f;
            root = chance(moves, 2) < 0.4f ? 0 : 1;
            since = note.time;
            ++moves;
        }

        auto pick = chance(index / 2, 3);
        auto place = note.time - since < 0.5 || pick < 0.62f ? places[0]
                     : pick < 0.76f                           ? places[1]
                     : pick < 0.9f                            ? places[2]
                                                              : places[3];
        note.position = position;
        note.string = root + place.strings;
        note.stretch = place.stretch;
        note.isMiddle = i % 2 == 1;
        note.spare = 0.999f * chance(index, 4);
    }
}

// The sixteenths between, on the string and fret of the note before.
void addSixteenths(const SongMap& song, std::vector<BassNote>& notes)
{
    auto all = std::vector<BassNote> {};

    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        all.push_back(notes[i]);
        auto from = song.sixteenthAt(notes[i].time);

        if (!from || i + 1 == notes.size() || notes[i + 1].time - notes[i].time > 1.5)
            continue;

        for (auto n = static_cast<int>(std::ceil(*from));; ++n)
        {
            auto time = song.timeOfSixteenth(n);

            if (time > notes[i + 1].time - closest || !song.sixteenthAt(time))
                break;

            if (time < all.back().time + closest)
                continue;

            auto note = notes[i];
            note.time = time;
            note.strength *= 0.7f;
            note.spare = 1.f + 0.999f * chance(static_cast<std::uint32_t>(n), 7);
            all.push_back(note);
        }
    }

    for (std::size_t i = 0; i < all.size(); ++i)
        all[i].isMiddleWhenDriving = i % 2 == 1;

    notes = std::move(all);
}
} // namespace

BassPart::BassPart(const SongMap& songToFollow)
    : song(&songToFollow)
    , notes(noteTimes(songToFollow))
{
    addFingering(notes);
    addSixteenths(songToFollow, notes);
}

const BassPart& theBassPart()
{
    static const auto part = BassPart {theSong()};
    return part;
}

// ---------------------------------------------------------------------------
// The playing.

namespace
{
const BassPart& partOf(const BassPlaying& how)
{
    return how.part != nullptr ? *how.part : theBassPart();
}

// Where a note is on the instrument, with the take's region and strings.
struct Spot
{
    bool operator==(const Spot&) const = default;

    int string = 1;
    float hand = 1.f;
    int stretch = 0;

    float fret() const { return hand + static_cast<float>(stretch); }

    // Down where the frets are wide the little finger takes two of them.
    bool isWide() const { return hand < 5.f; }

    Finger finger() const
    {
        return stretch == 0 ? Finger::Index : isWide() ? Finger::Little : Finger::Ring;
    }

    // Where a finger lies, index first, from the index finger's fret.
    float fretsTo(int finger) const
    {
        constexpr float wide[] = {0.f, 0.75f, 1.4f, 2.f};
        constexpr float narrow[] = {0.f, 1.f, 2.f, 2.8f};
        return isWide() ? wide[finger] : narrow[finger];
    }
};

Spot spotOf(const BassNote& note, const BassPlaying& how)
{
    auto region = how.frets;

    for (const auto& moment: how.moments)
        if (moment.act == BassAct::Frets && note.time >= moment.from && note.time < moment.to)
            region = moment.frets;

    auto top = std::max(region.high - 2.f, region.low);
    return {.string = std::clamp(note.string, how.lowestString, how.highestString),
            .hand = std::round(mix(region.low, top, note.position)),
            .stretch = note.stretch};
}

bool isPlayed(const BassNote& note, const BassPlaying& how)
{
    for (const auto& moment: how.moments)
        if (moment.act == BassAct::Still && note.time >= moment.from && note.time < moment.to)
            return false;

    return note.spare < how.busy;
}

bool isWithMiddle(const BassNote& note, const BassPlaying& how)
{
    return how.busy > 1.f ? note.isMiddleWhenDriving : note.isMiddle;
}

// The notes around a time that the options leave in.
class NotesAround
{
public:
    NotesAround(const BassPlaying& howToPlay, double timeToUse)
        : how(howToPlay)
        , notes(partOf(howToPlay).getNotes())
        , time(timeToUse)
    {
        auto next = std::upper_bound(notes.begin(),
                                     notes.end(),
                                     time,
                                     [](double value, const BassNote& note) { return value < note.time; });
        middle = static_cast<int>(next - notes.begin());
    }

    template <typename Wanted>
    const BassNote* previous(const Wanted& isWanted) const
    {
        for (int i = middle - 1; i >= 0; --i)
            if (isWanted(notes[size_t(i)]) && isPlayed(notes[size_t(i)], how))
                return &notes[size_t(i)];

        return nullptr;
    }

    template <typename Wanted>
    const BassNote* next(const Wanted& isWanted) const
    {
        for (auto i = size_t(middle); i < notes.size(); ++i)
            if (isWanted(notes[i]) && isPlayed(notes[i], how))
                return &notes[i];

        return nullptr;
    }

    const BassNote* previous() const
    {
        return previous([](const BassNote&) { return true; });
    }

    const BassNote* next() const
    {
        return next([](const BassNote&) { return true; });
    }

private:
    const BassPlaying& how;
    const std::vector<BassNote>& notes;
    double time = 0.0;
    int middle = 0;
};

// 0 long before the next note, 1 just before it, as long as there is time for.
float approach(const BassNote* previous, const BassNote& next, double time, double longest)
{
    constexpr auto ready = 0.012;
    auto gap = previous != nullptr ? next.time - previous->time : longest / 0.8;
    auto lasts = std::min(longest, 0.8 * gap);
    return smooth(next.time - ready - lasts, next.time - ready, time);
}

float amountOf(BassAct act, const BassPlaying& how, double time)
{
    auto most = 0.f;

    for (const auto& moment: how.moments)
        if (moment.act == act)
            most = std::max(most,
                            moment.amount * smooth(moment.from - 0.3, moment.from, time)
                                * (1.f - smooth(moment.to, moment.to + 0.3, time)));

    return most;
}

// ---------------------------------------------------------------------------
// The body.

// How loud the music is over a second and a half, 0 where it has no grid.
float liveliness(const BassPlaying& how, double time)
{
    const auto* song = partOf(how).getSong();

    if (song == nullptr)
        return 0.f;

    constexpr auto samples = 40;
    auto sum = 0.f;

    for (int i = 0; i < samples; ++i)
    {
        auto at = time + 1.6 * (i + 0.5) / samples - 0.8;

        if (song->sixteenthAt(at))
            sum += 0.45f + 0.8f * song->energy(SongBand::Full, at);
    }

    return std::min(sum / samples, 1.f);
}

// 1 on the beat and 0 between, dropping faster than it rises.
float beatAt(const BassPlaying& how, double time)
{
    const auto* song = partOf(how).getSong();
    auto sixteenth = song != nullptr ? song->sixteenthAt(time) : std::nullopt;

    if (!sixteenth)
        return 0.f;

    auto turns = (*sixteenth - how.beat) / 4.0;
    turns += 0.05 * std::sin(2.0 * std::numbers::pi * turns);
    return 0.5f + 0.5f * wave(turns + 0.25);
}

// The torso, without the head and the arms.
void swayBody(FigurePose& pose, double time, const BassPlaying& how)
{
    auto lively = liveliness(how, time);
    auto amount = how.sway * mix(0.35f, 1.f, lively * how.energy) * (how.isOnStrap ? 1.f : 0.55f);
    auto breath = wave(time / 3.7);
    auto side = 0.7f * wave(time / 4.53) + 0.3f * wave(time / 7.1 + 0.2);
    auto twist = 0.6f * wave(time / 6.3 + 0.4) + 0.4f * wave(time / 3.4 + 0.1);
    auto beat = beatAt(how, time) * lively;
    auto bow = amountOf(BassAct::Bow, how, time);
    leanTorso(pose.body,
              0.45f * breath + amount * 0.9f * beat + 7.f * bow,
              3.f * amount * side,
              2.4f * amount * twist);

    // The shoulders rise with the breath.
    for (auto side_: {Side::Left, Side::Right})
    {
        auto& collar = pose.body[on(side_, Joint::LeftCollar)];
        collar = collar * turnZ(signOf(side_) * 0.5f * breath);
    }
}

// Where he looks: mostly at one hand, now and then up.
Vec3 lookingAt(const BassPlaying& how,
               const Vec3& frettingHand,
               const Vec3& pluckingHand,
               const Vec3& ahead,
               double time)
{
    auto wanted = [&](int slot)
    {
        auto pick = chance(static_cast<std::uint32_t>(slot + 1000), 5);

        if (how.look == BassLook::Ahead)
            return pick < 0.75f ? ahead : frettingHand;

        auto usual = how.look == BassLook::FrettingHand ? frettingHand : pluckingHand;
        auto other = how.look == BassLook::FrettingHand ? pluckingHand : frettingHand;
        return pick < 0.72f ? usual : pick < 0.86f ? other : mix(usual, ahead, 0.7f);
    };

    constexpr auto lasts = 2.3;
    auto slot = std::floor(time / lasts);
    auto point = mix(wanted(static_cast<int>(slot) - 1),
                     wanted(static_cast<int>(slot)),
                     smooth(slot * lasts, slot * lasts + 0.45, time));

    // No glances without music.
    auto still = how.look == BassLook::Ahead           ? ahead
                 : how.look == BassLook::PluckingHand ? pluckingHand
                                                      : frettingHand;
    point = mix(still, point, std::min(2.f * liveliness(how, time), 1.f));

    for (const auto& moment: how.moments)
        if (moment.act == BassAct::LookAt)
            point = mix(point,
                        moment.point,
                        smooth(moment.from - 0.3, moment.from, time)
                            * (1.f - smooth(moment.to, moment.to + 0.3, time)));

    return point;
}

void moveHead(const FigureParts& player,
              FigurePose& pose,
              const Vec3& point,
              double time,
              const BassPlaying& how)
{
    lookAt(player, pose, point, {.chest = 0.08f, .head = 0.75f});

    auto lively = liveliness(how, time);
    auto bow = amountOf(BassAct::Bow, how, time);
    auto nod = 7.f * how.nod * how.energy * lively * (beatAt(how, time) - 0.45f) + 5.f * bow;
    auto tilt = 1.8f * how.sway * wave(time / 5.1 + 0.3);
    auto& neck = pose.body[Joint::Neck];
    auto& head = pose.body[Joint::Head];
    neck = neck * turnX(0.45f * nod) * turnZ(tilt);
    head = head * turnX(0.55f * nod);

    auto slot = std::floor(time / 3.3);
    auto starts = 3.3 * slot + 2.6 * chance(static_cast<std::uint32_t>(slot + 1000.0), 6);
    auto shut = FacePose {};
    shut.lids[0] = shut.lids[1] = blinkAt(time - starts);
    auto smiling = std::max(amountOf(BassAct::Smile, how, time), 0.6f * bow);
    pose.face = added(pose.face, expression(Expression::Concentration), 0.3f * (1.f - smiling));
    pose.face = added(pose.face, expression(Expression::Smile), 0.7f * smiling);
    pose.face = added(pose.face, shut);
}

// ---------------------------------------------------------------------------
// The left hand.

// Between strings and frets as well.
BassGeometry::FretPosition onBoard(float string, float fret)
{
    auto low = std::clamp(static_cast<int>(string), 0, bassStrings - 2);
    auto part = string - static_cast<float>(low);
    auto a = BassGeometry::fretPosition(low, fret);
    auto b = BassGeometry::fretPosition(low + 1, fret);
    return {mix(a.string, b.string, part),
            mix(a.board, b.board, part),
            normalize(mix(a.normal, b.normal, part))};
}

// A finger lies just behind its fret: 1 cm, or a third of a narrow space.
float justBehind(float fret)
{
    auto x = BassGeometry::fretX(fret);
    auto space = BassGeometry::fretX(fret - 1.f) - x;
    auto back = std::min(0.34f * space, 0.011f);
    return fret - back / space;
}

struct FrettingState
{
    float hand = 1.f;
    float string = 1.f;
    float press[4] {};

    // The one each finger is over.
    float frets[4] {1.f, 1.75f, 2.4f, 3.f};
};

FrettingState frettingAt(const BassPlaying& how, double time)
{
    auto around = NotesAround {how, time};
    const auto* before = around.previous();
    const auto* after = around.next();
    auto state = FrettingState {};

    if (before == nullptr && after == nullptr)
    {
        auto spot = Spot {.hand = how.frets.low};
        state.hand = spot.hand;

        for (int i = 0; i < 4; ++i)
            state.frets[i] = spot.hand + spot.fretsTo(i);

        return state;
    }

    auto from = spotOf(before != nullptr ? *before : *after, how);
    auto to = spotOf(after != nullptr ? *after : *before, how);
    auto isNew = after != nullptr && before != nullptr && !(from == to);
    auto moved = isNew ? approach(before, *after, time, 0.13) : 0.f;

    // A shift takes longer the farther it goes.
    auto far = std::abs(BassGeometry::fretX(from.hand) - BassGeometry::fretX(to.hand));
    auto shifted = far > 0.f && after != nullptr
                       ? approach(before, *after, time, 0.14 + 1.6 * far)
                       : 0.f;

    state.hand = mix(from.hand, to.hand, shifted);
    state.string = mix(static_cast<float>(from.string), static_cast<float>(to.string), moved);

    // Held on, until it has rung long enough.
    auto held = before == nullptr
                    ? 0.f
                    : 1.f - 0.6f * smooth(before->time + 1.2, before->time + 2.0, time);
    auto lifted = isNew ? 1.f - 0.75f * std::sin(pi * std::max(moved, shifted)) : 1.f;

    if (before == nullptr)
        held = approach(nullptr, *after, time, 0.2);

    // Comes down again for a note after a rest.
    if (before != nullptr && after != nullptr)
        held = std::max(held, approach(before, *after, time, 0.13));

    for (int i = 0; i < 4; ++i)
    {
        auto finger = static_cast<Finger>(i + 1);
        auto pressing = mix(from.finger() == finger ? 1.f : 0.f,
                            to.finger() == finger ? 1.f : 0.f,
                            moved);

        // The others hover, never quite still.
        auto idle = 0.12f + 0.1f * wave(time / (1.3 + 0.37 * i) + 0.21 * i);
        state.press[i] = std::max(pressing * held * lifted, idle);
        state.frets[i] = mix(from.hand + from.fretsTo(i), to.hand + to.fretsTo(i), shifted);
    }

    return state;
}

// The pad's place: on top of the string, a little down, or above it.
Vec3 frettingPoint(const FrettingState& state, int finger)
{
    auto spot = onBoard(state.string, justBehind(state.frets[finger]));

    // The string at rest is 2 to 5 mm above the wood and cannot be bent down.
    auto height = mix(0.017f, 0.0002f, state.press[finger]);
    return spot.string + spot.normal * height;
}

void placeFrettingHand(const FigureParts& player,
                       FigurePose& pose,
                       const TRS& bassPlace,
                       const FrettingState& state)
{
    const auto& skeleton = player.left.skeleton;
    auto back = BassGeometry::neckBack(state.hand + 1.f);
    auto neck = NeckShape {.width = 2.f * back.halfWidth, .depth = back.thickness, .strings = bassStrings};

    // String 1 is the one by the palm, the G.
    auto string = static_cast<float>(bassStrings) - state.string;
    auto fingers = std::array<FrettingFinger, 4> {};

    for (std::size_t i = 0; i < fingers.size(); ++i)
        fingers[i] = {.string = string, .press = 0.5f};

    pose.left = frettingHand(skeleton, fingers, neck);

    // In the middle of where the fingers want it.
    auto along = 0.f;

    for (int i = 0; i < 4; ++i)
        along += 0.25f
                 * (BassGeometry::fretX(justBehind(state.frets[i]))
                    - frettingReach(skeleton, static_cast<Finger>(i + 1)));

    // A little up the neck for the low strings, so the fingers arch over.
    auto reach = 0.004f * (3.f - state.string);
    auto board = onBoard(2.f, state.hand + 1.f).board;
    auto frame = at({along, reach, board.z}, turnX(90.f));
    holdAt(player,
           pose,
           Side::Left,
           combined(bassPlace, frame),
           neckInHand(skeleton, neck),
           {.elbowRaise = 6.f});

    for (int i = 0; i < 4; ++i)
        bendFingerTo(player,
                     pose,
                     Side::Left,
                     static_cast<Finger>(i + 1),
                     pointIn(bassPlace, frettingPoint(state, i)),
                     bassPlace.rotation * onBoard(state.string, state.hand).normal);
}

// ---------------------------------------------------------------------------
// The right hand.

constexpr auto strikeBefore = 0.04;
constexpr auto strikeAfter = 0.045;

float pluckX(const BassPlaying& how)
{
    return mix(BassGeometry::pickupTop(0).x, BassGeometry::pickupTop(1).x, how.pluckAt);
}

Vec3 stringTop(int string, const BassPlaying& how)
{
    auto point = BassGeometry::stringAt(string, pluckX(how));
    point.z += BassGeometry::stringRadius(string);
    return point;
}

// The fingertip pulls towards the player's face, from the string's far side over
// it and against the next one. These are the pad's lowest points; the ball of
// the fingertip is above them.
Vec3 beforeString(int string, const BassPlaying& how)
{
    return stringTop(string, how) + Vec3 {0.f, -0.0075f, -0.0022f};
}

Vec3 beyondString(int string, const BassPlaying& how)
{
    auto top = stringTop(string, how);
    auto spacing = stringTop(0, how).y - stringTop(1, how).y;
    auto far = string > 0 ? spacing - 0.0072f : 0.0085f;
    return top + Vec3 {0.f, far, -0.0024f};
}

Vec3 strike(const BassNote& note, const BassPlaying& how, double time)
{
    auto string = spotOf(note, how).string;
    auto top = stringTop(string, how);

    if (time <= note.time)
    {
        // Slow while it bends the string, fast at the end.
        auto u = std::clamp(static_cast<float>((time - note.time + strikeBefore) / strikeBefore), 0.f, 1.f);
        auto from = beforeString(string, how);
        auto point = mix(from, top, u * u);
        point.z = mix(from.z, top.z, std::sin(0.5f * pi * u));
        return point;
    }

    auto u = std::clamp(static_cast<float>((time - note.time) / strikeAfter), 0.f, 1.f);
    auto to = beyondString(string, how);
    auto point = mix(top, to, 1.f - (1.f - u) * (1.f - u));
    point.z = mix(top.z, to.z, 1.f - std::cos(0.5f * pi * u));
    return point;
}

Vec3 pluckingPoint(bool isMiddle, const BassPlaying& how, double time)
{
    auto around = NotesAround {how, time};
    auto isMine = [&](const BassNote& note) { return isWithMiddle(note, how) == isMiddle; };
    const auto* before = around.previous(isMine);
    const auto* after = around.next(isMine);

    if (after != nullptr && time > after->time - strikeBefore)
        return strike(*after, how, time);

    auto lying = before != nullptr ? strike(*before, how, time) : beyondString(1, how);

    if (after == nullptr)
        return lying;

    auto free = before != nullptr ? after->time - before->time - strikeBefore - strikeAfter : 1.0;
    auto lasts = std::clamp(free, 0.02, 0.15);
    auto start = after->time - strikeBefore - lasts;
    auto back = smooth(start, start + lasts, time);
    auto to = beforeString(spotOf(*after, how).string, how);
    auto point = mix(lying, to, back);

    // Out from the strings and stretched, farther the harder he plays.
    auto open = std::pow(std::sin(pi * back), 2.f) * how.energy;
    point.z += 0.018f * open;
    point.y -= 0.008f * open;
    return point;
}

// The string that the hand as a whole is over.
float pluckedStringAt(const BassPlaying& how, double time)
{
    auto around = NotesAround {how, time};
    const auto* before = around.previous();
    const auto* after = around.next();

    if (before == nullptr && after == nullptr)
        return 1.f;

    auto from = spotOf(before != nullptr ? *before : *after, how).string;
    auto to = spotOf(after != nullptr ? *after : *before, how).string;
    return mix(static_cast<float>(from),
               static_cast<float>(to),
               after != nullptr ? approach(before, *after, time, 0.3) : 0.f);
}

Vec3 thumbOnString(const BassPlaying& how)
{
    auto point = BassGeometry::stringAt(0, pluckX(how) + 0.03f);
    point.z += BassGeometry::stringRadius(0);
    return point;
}

Vec3 thumbPoint(const BassPlaying& how)
{
    return how.thumb == BassThumb::Pickup ? BassGeometry::thumbRest(1) : thumbOnString(how);
}

void placePluckingHand(const FigureParts& player,
                       FigurePose& pose,
                       const TRS& bassPlace,
                       const BassPlaying& how,
                       double time)
{
    // The hand turns about the thumb, which stays, and the fingers do the work.
    // From these angles both reach all the strings with a natural curl, the
    // wrist arched 15 cm above the body.
    auto across = pluckedStringAt(how, time) - 1.5f;
    pose.right = pluckingHand(0.4f, 0.4f);
    pose.right.thumb.opposition = 60.f;
    pose.right.thumb.spread = mix(44.f, 34.f, how.slant);
    auto palm = mix(Vec3 {0.02f * across, 0.3f - 0.04f * across, -1.f}, {-0.22f, 0.3f, -1.f}, how.slant);
    auto fingers = mix(Vec3 {0.35f - 0.05f * across, -1.f, -0.6f}, {0.2f, -1.f, 0.f}, how.slant);

    auto turned = [&](const Vec3& direction) { return bassPlace.rotation * direction; };
    touchWith(player,
              pose,
              Side::Right,
              Finger::Thumb,
              pointIn(bassPlace, thumbOnString(how)),
              turned(palm),
              {.fingers = turned(fingers), .elbowRaise = how.elbowRaise});

    auto up = turned({0.f, 0.f, 1.f});

    if (how.thumb == BassThumb::Pickup)
        bendFingerTo(player, pose, Side::Right, Finger::Thumb, pointIn(bassPlace, thumbPoint(how)), up);

    // Side by side along the string.
    for (auto isMiddle: {false, true})
        bendFingerTo(player,
                     pose,
                     Side::Right,
                     isMiddle ? Finger::Middle : Finger::Index,
                     pointIn(bassPlace,
                             pluckingPoint(isMiddle, how, time)
                                 + Vec3 {isMiddle ? -0.009f : 0.009f, 0.f, 0.f}),
                     up);

    // The other two go along a little.
    auto follows = pose.right.finger(Finger::Middle).curl[0] - 42.f;

    for (auto finger: {Finger::Ring, Finger::Little})
        pose.right.finger(finger).curl[0] += 0.3f * follows;
}

// ---------------------------------------------------------------------------

void moveStrings(StagePose& pose, const BassParts& bass, const BassPlaying& how, double time)
{
    auto around = NotesAround {how, time};

    for (int string = 0; string < bassStrings; ++string)
    {
        auto isHere = [&](const BassNote& note) { return spotOf(note, how).string == string; };
        auto offset = Vec3 {};

        if (const auto* after = around.next(isHere))
        {
            auto pull = std::clamp(static_cast<float>((time - after->time + strikeBefore) / strikeBefore), 0.f, 1.f);
            offset.y = 0.0022f * after->strength * pull * pull;
        }

        if (const auto* before = around.previous(isHere))
        {
            // Too fast to follow at 25 frames a second: it only shivers.
            auto since = time - before->time;
            auto loud = (0.4f + 0.6f * before->strength) * (0.6f + 0.6f * how.energy);
            auto rings = loud * static_cast<float>(std::exp(-3.2 * since));
            auto cycles = (31.0 + 9.0 * string) * since;
            offset.y += 0.0024f * rings * wave(cycles + 0.25);
            offset.z += 0.0009f * rings * wave(cycles * 1.03);
        }

        if (dot(offset, offset) > 1e-10f)
            pluckString(pose, bass, string, offset);
    }
}
} // namespace

TRS playedBassPlace(const FigureParts& player,
                    const TRS& bassPlace,
                    const FigurePose& base,
                    double filmTime,
                    const BassPlaying& how)
{
    if (!how.isOnStrap)
        return bassPlace;

    auto swayed = base;
    swayBody(swayed, filmTime, how);
    auto onChest = combined(inverseOf(jointOf(player, base, Joint::Chest)), bassPlace);
    return combined(jointOf(player, swayed, Joint::Chest), onChest);
}

FigurePose playBass(const FigureParts& player,
                    const BassParts& bass,
                    const TRS& bassPlace,
                    const FigurePose& base,
                    double filmTime,
                    const BassPlaying& how,
                    StagePose& pose)
{
    auto played = base;
    swayBody(played, filmTime, how);

    auto place = playedBassPlace(player, bassPlace, base, filmTime, how);

    if (how.isOnStrap)
        pose.place(bass.root, place);

    auto fretting = frettingAt(how, filmTime);
    auto eyes = pointsOf(player, played).eyes;
    auto ahead = (eyes[0] + eyes[1]) * 0.5f + facingOf(played) * Vec3 {0.35f, -0.35f, 1.6f};

    // A steady point: the eyes do not follow every shift.
    auto region = 0.5f * (how.frets.low + how.frets.high);
    auto point = lookingAt(how,
                           pointIn(place, onBoard(2.f, mix(region, fretting.hand, 0.4f)).string),
                           pointIn(place, stringTop(2, how)),
                           ahead,
                           filmTime);
    moveHead(player, played, point, filmTime, how);

    if (how.isFretting)
        placeFrettingHand(player, played, place, fretting);

    if (how.isPlucking)
        placePluckingHand(player, played, place, how, filmTime);

    moveStrings(pose, bass, how, filmTime);
    return played;
}

std::optional<BassTouch> bassTouchAt(double filmTime, const BassPlaying& how)
{
    const auto* note = NotesAround {how, filmTime}.previous();

    if (note == nullptr)
        return {};

    auto spot = spotOf(*note, how);
    auto touch = BassTouch {};
    touch.note = *note;
    auto isMiddle = isWithMiddle(*note, how);
    touch.plucking = isMiddle ? Finger::Middle : Finger::Index;
    touch.pressing = spot.finger();
    touch.plucked = stringTop(spot.string, how) + Vec3 {isMiddle ? -0.009f : 0.009f, 0.f, 0.f};
    auto pressed = onBoard(static_cast<float>(spot.string), justBehind(spot.fret()));
    touch.pressed = pressed.string + pressed.normal * 0.0002f;
    touch.thumb = thumbPoint(how);
    return touch;
}
} // namespace Avenger::Performance
