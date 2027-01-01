#include "Film/Performance/FrettingPosture.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

// Least squares over the hand's place and three angles of each finger. Every wish
// is a number that is 0 when it is met and about 1 when it is missed by as much
// as a hand does without a thought, so the constants here say how much that is.
namespace Avenger::Performance
{
using namespace Characters;

namespace
{
constexpr auto fretting =
    std::array {Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};
constexpr auto fingerCount = fretting.size();

// The place (3), the turn (3), then knuckle, middle joint and spread by finger.
constexpr auto placeValues = std::size_t {6};
constexpr auto valueCount = placeValues + 3 * fingerCount;
using Values = std::array<double, valueCount>;

constexpr auto placeUnit = 0.0075f;
constexpr auto turnUnit = 4.f;
constexpr auto curlUnit = 22.f;
constexpr auto spreadUnit = 5.f;

// Bent as much as a hand that hangs, the little finger more. Parallel.
struct Ease
{
    float knuckle, middle, spread;
};

constexpr auto easy = std::array {Ease {34.f, 58.f, 1.f},
                                  Ease {38.f, 58.f, 0.f},
                                  Ease {41.f, 57.f, -1.f},
                                  Ease {43.f, 54.f, -3.f}};

// A finger's last joint follows its middle one, as reachWith() has it.
constexpr auto lastJointAtRest = -14.f;

float lastJoint(float middle)
{
    return std::clamp(lastJointAtRest + 0.6f * middle, 0.f, 80.f);
}

// Knuckle, middle joint, last joint and the middle of the fingertip's ball.
using Joints = std::array<Vec3, 4>;

// As pointOnFinger() has them, which would turn the whole hand anew for each. The
// solver spends most of its time here.
Joints jointsOf(const HandSkeleton& skeleton, const HandPose& pose, Finger which)
{
    const auto& digit = skeleton.digits[static_cast<std::size_t>(which)];
    auto turns = handRotations(HandSide::Right, pose);
    const auto& bends = turns.digits[static_cast<std::size_t>(which)];
    auto isOnCup = which == Finger::Ring || which == Finger::Little;
    auto knuckle = isOnCup ? skeleton.cupOrigin + turns.cup * (digit.origin - skeleton.cupOrigin)
                           : digit.origin;
    auto turn = (isOnCup ? turns.wrist * turns.cup : turns.wrist) * bends[0];
    auto joints = Joints {turns.wrist * knuckle};
    joints[1] = joints[0] + turn * Vec3 {0.f, 0.f, digit.lengths[0]};
    turn = turn * bends[1];
    joints[2] = joints[1] + turn * Vec3 {0.f, 0.f, digit.lengths[1]};
    turn = turn * bends[2];
    joints[3] = joints[2] + turn * Vec3 {0.f, 0.f, digit.lengths[2] - digit.radii[3]};

    if (skeleton.side == HandSide::Left)
        for (auto& joint: joints)
            joint.x = -joint.x;

    return joints;
}

// How deep a ball is in the neck, whose back is round.
float depthInNeck(const Props::Fretboard& neck, const Vec3& centre, float radius)
{
    auto local = centre - neck.origin;
    auto back = neck.backAt(local.x);
    auto middle = 0.5f * (neck.top + back);
    auto corner = local.z < middle ? 0.01f : 0.003f;
    auto y = std::abs(local.y) - neck.halfWidthAt(local.x) + corner;
    auto z = std::abs(local.z - middle) - 0.5f * (neck.top - back) + corner;
    auto outside = std::hypot(std::max(y, 0.f), std::max(z, 0.f))
                   + std::min(std::max(y, z), 0.f) - corner;
    return std::max(radius - outside, 0.f);
}

struct Wishes
{
    void add(float value) { values[count++] = value; }

    std::array<float, 144> values {};
    std::size_t count = 0;
};

class Balance
{
public:
    Balance(const HandSkeleton& skeletonToUse,
            const Props::Fretboard& neckToUse,
            const std::array<TracedTouch, 4>& touchesToMeet,
            const Vec3& thumbToReach,
            const TRS& usualWrist)
        : skeleton(skeletonToUse)
        , neck(neckToUse)
        , touches(touchesToMeet)
        , thumb(thumbToReach)
        , start {usualWrist, readyToFret()}
    {
    }

    FrettingPosture found()
    {
        // Comfort first, then ever less through the neck and beside the strings:
        // that way it does not get stuck in a contorted hold.
        constexpr auto rounds = 24;

        for (int round = 0; round < rounds; ++round)
        {
            firmness = std::min(0.02f * std::pow(1.4f, static_cast<float>(round)), 1.f);
            step();
        }

        return {wristAt(values), poseAt(values)};
    }

private:
    using Fingers = std::array<Joints, fingerCount>;

    TRS wristAt(const Values& v) const
    {
        auto part = [&](std::size_t i, float unit) { return static_cast<float>(v[i]) * unit; };
        auto turn = turnX(part(3, turnUnit)) * turnY(part(4, turnUnit)) * turnZ(part(5, turnUnit));
        auto result = start.wrist;
        result.rotation = turn * result.rotation;
        result.translation +=
            Vec3 {part(0, placeUnit), part(1, placeUnit), part(2, placeUnit)};
        return result;
    }

    FingerPose fingerAt(const Values& v, std::size_t i) const
    {
        const auto* own = &v[placeValues + 3 * i];
        auto middle = easy[i].middle + static_cast<float>(own[1]) * curlUnit;
        return {{easy[i].knuckle + static_cast<float>(own[0]) * curlUnit,
                 middle,
                 lastJoint(middle)},
                easy[i].spread + static_cast<float>(own[2]) * spreadUnit};
    }

    HandPose poseAt(const Values& v) const
    {
        auto pose = start.pose;

        for (std::size_t i = 0; i < fingerCount; ++i)
            pose.fingers[i] = fingerAt(v, i);

        return pose;
    }

    static Joints placed(const TRS& wrist, Joints finger)
    {
        for (auto& joint: finger)
            joint = wrist.translation + wrist.rotation * joint;

        return finger;
    }

    static Fingers placed(const TRS& wrist, Fingers fingers)
    {
        for (auto& finger: fingers)
            finger = placed(wrist, finger);

        return fingers;
    }

    // Everything the hand would like: about each value, then about the thumb, each
    // finger and each two neighbours.
    Wishes wishesAt(const Values& v, const TRS& wrist, const Fingers& joints) const
    {
        auto wishes = Wishes {};

        for (auto value: v)
            wishes.add(static_cast<float>(value));

        auto root = wrist.translation + wrist.rotation * thumbRoot;
        wishes.add(std::max(eacp::Maths::length(thumb - root) - thumbLength, 0.f) / 0.002f);

        // It starts behind the neck.
        auto behind = neck.origin.z + neck.backAt(root.x - neck.origin.x) - 0.024f;
        wishes.add(std::max(root.z - behind, 0.f) / 0.001f);

        for (auto share: {0.35f, 0.6f, 0.85f})
        {
            auto pad = thumb - Vec3 {0.f, 0.f, 0.012f};
            wishes.add(depthInNeck(neck, root + (pad - root) * share, 0.014f) / 0.0006f);
        }

        for (std::size_t i = 0; i < fingerCount; ++i)
            addFinger(wishes, v, joints, i);

        for (std::size_t i = 0; i + 1 < fingerCount; ++i)
            addNeighbours(wishes, v, joints, i);

        return wishes;
    }

    void addFinger(Wishes& wishes, const Values& v, const Fingers& joints, std::size_t i) const
    {
        touch(wishes, i, joints[i]);
        stayOut(wishes, i, joints[i]);
        bendGently(wishes, fingerAt(v, i));
    }

    void addNeighbours(Wishes& wishes,
                       const Values& v,
                       const Fingers& joints,
                       std::size_t i) const
    {
        stayApart(wishes, i, joints);
        goAlong(wishes, i, fingerAt(v, i), fingerAt(v, i + 1));
    }

    // Where in the wishes those of a finger, and of it and the next one, begin.
    static constexpr auto wishesOfFinger = std::size_t {22};
    static constexpr auto wishesOfNeighbours = std::size_t {7};

    static constexpr std::size_t fingerStart(std::size_t i)
    {
        return valueCount + 5 + i * wishesOfFinger;
    }

    static constexpr std::size_t neighboursStart(std::size_t i)
    {
        return fingerStart(fingerCount) + i * wishesOfNeighbours;
    }

    // The wishes when only value `n`, one of finger `i`, is another than in `now`.
    Wishes wishesMoved(const Wishes& now,
                       const Values& v,
                       const Fingers& joints,
                       std::size_t n,
                       std::size_t i) const
    {
        auto wishes = now;
        wishes.values[n] = static_cast<float>(v[n]);
        wishes.count = fingerStart(i);
        addFinger(wishes, v, joints, i);
        auto first = i > 0 ? i - 1 : 0;
        wishes.count = neighboursStart(first);

        for (auto pair = first; pair <= i && pair + 1 < fingerCount; ++pair)
            addNeighbours(wishes, v, joints, pair);

        wishes.count = now.count;
        return wishes;
    }

    // Calls `use` for each wish that value `n` can change.
    template <typename Use>
    static void forWishesOf(std::size_t n, std::size_t count, Use use)
    {
        auto over = [&](std::size_t from, std::size_t to)
        {
            for (auto w = from; w < to; ++w)
                use(w);
        };

        if (n < placeValues)
            return over(0, count);

        auto i = (n - placeValues) / 3;
        over(n, n + 1);
        over(fingerStart(i), fingerStart(i + 1));
        over(neighboursStart(i > 0 ? i - 1 : 0),
             neighboursStart(std::min(i + 1, fingerCount - 1)));
    }

    // The string for a finger that presses, no more than the height over it for
    // one that floats.
    void touch(Wishes& wishes, std::size_t i, const Joints& finger) const
    {
        auto exact = 0.00008f / firmness;
        const auto& where = touches[i];
        auto radius = radiusOf(i, 3);
        auto miss = finger[3] - where.point - where.normal * radius;
        auto height = eacp::Maths::dot(miss, where.normal);
        auto aside = miss - where.normal * height;
        auto between = [&](float loose)
        { return exact * std::pow(loose / exact, 1.f - where.press); };
        wishes.add(height / between(0.002f));
        wishes.add(aside.x / between(0.013f));
        wishes.add(aside.y / between(0.006f));
        wishes.add(aside.z / between(0.006f));

        // Never beside the neck.
        auto local = finger[3] - neck.origin;
        auto inside = neck.halfWidthAt(local.x) - 0.004f;
        wishes.add((1.f - where.press) * std::max(-inside - local.y, 0.f) / 0.0012f);
        wishes.add((1.f - where.press) * std::max(local.y - inside, 0.f) / 0.0012f);

        // Down onto the string, not along it.
        auto rise = eacp::Maths::dot(finger[2] - finger[3], where.normal);
        wishes.add(std::max(0.007f - rise, 0.f) / 0.003f);
    }

    void stayOut(Wishes& wishes, std::size_t i, const Joints& finger) const
    {
        constexpr auto give = 0.0008f;

        for (std::size_t part = 0; part < 3; ++part)
            for (auto share: {0.15f, 0.55f, 0.95f})
            {
                auto centre = finger[part] + (finger[part + 1] - finger[part]) * share;
                auto radius = std::lerp(radiusOf(i, part), radiusOf(i, part + 1), share);
                wishes.add(firmness * std::max(depthInNeck(neck, centre, radius) - give, 0.f)
                           / 0.0007f);
            }
    }

    static void bendGently(Wishes& wishes, const FingerPose& finger)
    {
        wishes.add(std::max(5.f - finger.curl[0], 0.f) / 6.f);
        wishes.add(std::max(finger.curl[0] - 58.f, 0.f) / 3.f);
        wishes.add(std::max(20.f - finger.curl[1], 0.f) / 5.f);
        wishes.add(std::max(finger.curl[1] - 85.f, 0.f) / 4.f);
        wishes.add(std::max(std::abs(finger.spread) - 14.f, 0.f) / 3.f);

        // Rolled up further, its tip would be behind its knuckle.
        auto whole = finger.curl[0] + finger.curl[1] + finger.curl[2];
        wishes.add(std::max(whole - 160.f, 0.f) / 6.f);
    }

    // Skin on skin at most, and in their order along the neck.
    void stayApart(Wishes& wishes, std::size_t i, const Fingers& joints) const
    {
        for (std::size_t joint = 1; joint < 4; ++joint)
        {
            auto apart = eacp::Maths::length(joints[i][joint] - joints[i + 1][joint]);
            auto thick = radiusOf(i, joint) + radiusOf(i + 1, joint);
            wishes.add(firmness * std::max(thick - apart, 0.f) / 0.001f);
        }

        auto ahead = joints[i][3].x - joints[i + 1][3].x;
        wishes.add(std::max(0.009f - ahead, 0.f) / 0.003f);
    }

    // A finger that floats is bent like the ones beside it.
    void goAlong(Wishes& wishes,
                 std::size_t i,
                 const FingerPose& one,
                 const FingerPose& other) const
    {
        auto busy = touches[i].press * touches[i + 1].press;
        auto share = 1.f - 0.65f * busy;
        auto more = [&](float a, float b, float usual, float unit)
        { wishes.add(share * (b - a - usual) / unit); };
        more(one.curl[0],
             other.curl[0],
             easy[i + 1].knuckle - easy[i].knuckle,
             9.f);
        more(one.curl[1], other.curl[1], easy[i + 1].middle - easy[i].middle, 10.f);
        more(one.spread, other.spread, easy[i + 1].spread - easy[i].spread, 5.f);
    }

    float radiusOf(std::size_t finger, std::size_t joint) const
    {
        return skeleton.digits[finger + 1].radii[joint];
    }

    // One round of Gauss and Newton, with measured slopes.
    void step()
    {
        constexpr auto nudge = 0.004;
        auto fingers = Fingers {};
        auto pose = poseAt(values);

        for (std::size_t i = 0; i < fingerCount; ++i)
            fingers[i] = jointsOf(skeleton, pose, fretting[i]);

        auto wrist = wristAt(values);
        auto joints = placed(wrist, fingers);
        auto now = wishesAt(values, wrist, joints);
        auto slopes = std::array<Wishes, valueCount> {};

        for (std::size_t n = 0; n < valueCount; ++n)
        {
            auto moved = values;
            moved[n] += nudge;
            auto then = Wishes {};

            if (n < placeValues)
            {
                auto movedWrist = wristAt(moved);
                then =wishesAt(moved, movedWrist, placed(movedWrist, fingers));
            }
            else
            {
                auto i = (n - placeValues) / 3;
                auto movedPose = pose;
                movedPose.fingers[i] = fingerAt(moved, i);
                auto movedJoints = joints;
                movedJoints[i] = placed(wrist, jointsOf(skeleton, movedPose, fretting[i]));
                then = wishesMoved(now, moved, movedJoints, n, i);
            }

            forWishesOf(n,
                        now.count,
                        [&](std::size_t w)
                        {
                            slopes[n].values[w] = (then.values[w] - now.values[w])
                                                  / static_cast<float>(nudge);
                        });
        }

        move(now, slopes);
    }

    void move(const Wishes& now, const std::array<Wishes, valueCount>& slopes)
    {
        constexpr auto damping = 0.05;
        constexpr auto longest = 0.9;
        auto matrix = std::array<Values, valueCount> {};
        auto push = Values {};

        for (std::size_t a = 0; a < valueCount; ++a)
        {
            forWishesOf(a,
                        now.count,
                        [&](std::size_t w)
                        { push[a] -= static_cast<double>(slopes[a].values[w]) * now.values[w]; });

            for (std::size_t b = 0; b <= a; ++b)
            {
                forWishesOf(a,
                            now.count,
                            [&](std::size_t w)
                            {
                                matrix[a][b] += static_cast<double>(slopes[a].values[w])
                                                * slopes[b].values[w];
                            });
                matrix[b][a] = matrix[a][b];
            }

            matrix[a][a] += damping;
        }

        solve(matrix, push);
        auto largest = 0.0;

        for (auto value: push)
            largest = std::max(largest, std::abs(value));

        auto share = largest > longest ? longest / largest : 1.0;

        for (std::size_t a = 0; a < valueCount; ++a)
            values[a] += share * push[a];
    }

    // Symmetric and positive, so no pivots are needed.
    static void solve(std::array<Values, valueCount>& matrix, Values& right)
    {
        for (std::size_t a = 0; a < valueCount; ++a)
            for (std::size_t row = a + 1; row < valueCount; ++row)
            {
                auto factor = matrix[row][a] / matrix[a][a];

                for (std::size_t column = a; column < valueCount; ++column)
                    matrix[row][column] -= factor * matrix[a][column];

                right[row] -= factor * right[a];
            }

        for (auto a = valueCount; a-- > 0;)
        {
            for (std::size_t column = a + 1; column < valueCount; ++column)
                right[a] -= matrix[a][column] * right[column];

            right[a] /= matrix[a][a];
        }
    }

    const HandSkeleton& skeleton;
    const Props::Fretboard& neck;
    const std::array<TracedTouch, 4>& touches;
    Vec3 thumb;
    FrettingPosture start;
    Vec3 thumbRoot = pointOnFinger(skeleton, start.pose, Finger::Thumb, 0, {});

    // Nearly stretched.
    float thumbLength = 0.097f * skeleton.scale;

    // 1 for the full weight of what cannot be otherwise.
    float firmness = 1.f;
    Values values {};
};
} // namespace

HandPose readyToFret()
{
    auto pose = HandPose {};
    pose.cup = 6.f;

    // Bent back at its root, so that it starts out behind the neck: it only
    // looks for its place from here.
    pose.thumb = {.opposition = 100.f, .spread = 58.f, .curl = {-38.f, -4.f, 6.f}};

    for (std::size_t i = 0; i < fingerCount; ++i)
        pose.fingers[i] = {{easy[i].knuckle, easy[i].middle, lastJoint(easy[i].middle)},
                           easy[i].spread};

    return pose;
}

float depthInNeck(const Props::Fretboard& neck,
                  const HandSkeleton& skeleton,
                  const HandPose& pose,
                  Finger finger,
                  const TRS& wrist)
{
    const auto& digit = skeleton.digits[static_cast<std::size_t>(finger)];
    auto joints = jointsOf(skeleton, pose, finger);
    auto deepest = 0.f;

    for (std::size_t part = 0; part < 3; ++part)
        for (auto share: {0.1f, 0.4f, 0.7f, 0.95f})
        {
            // The thumb's root is in the palm's flesh.
            if (finger == Finger::Thumb && part == 0 && share < 0.5f)
                continue;

            auto point = joints[part] + (joints[part + 1] - joints[part]) * share;
            auto radius = std::lerp(digit.radii[part], digit.radii[part + 1], share);
            deepest = std::max(
                deepest,
                depthInNeck(neck, wrist.translation + wrist.rotation * point, radius));
        }

    return deepest;
}

FrettingPosture frettingPosture(const HandSkeleton& skeleton,
                                const Props::Fretboard& neck,
                                const std::array<TracedTouch, 4>& touches,
                                const Vec3& thumb,
                                const TRS& usualWrist)
{
    return Balance {skeleton, neck, touches, thumb, usualWrist}.found();
}
} // namespace Avenger::Performance
