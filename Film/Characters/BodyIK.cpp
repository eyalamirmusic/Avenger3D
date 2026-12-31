#include "Film/Characters/BodyIK.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto toDegrees = 180.f / pi;

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

// The value itself up to `start`, then ever slower towards `end`.
float easedLimit(float value, float start, float end)
{
    if (value <= start)
        return value;

    auto room = end - start;
    return start + room * (1.f - std::exp(-(value - start) / room));
}

float easedWithin(float value, float start, float end)
{
    return std::copysign(easedLimit(std::abs(value), start, end), value);
}

Vec3 unitOr(const Vec3& vector, const Vec3& otherwise)
{
    auto size = length(vector);
    return size > 1e-6f ? vector / size : otherwise;
}

Vec3 beside(const Vec3& vector, const Vec3& axis)
{
    return vector - axis * dot(vector, axis);
}

Quat aboutAxis(const Vec3& axis, float radians)
{
    return Quat::fromAxisAngle(axis, radians);
}

// The shortest turn from one direction to another.
Quat turnBetween(const Vec3& from, const Vec3& to)
{
    auto w = 1.f + dot(from, to);

    if (w < 1e-6f)
    {
        auto side = std::abs(from.x) < 0.7f ? Vec3 {1.f, 0.f, 0.f}
                                            : Vec3 {0.f, 1.f, 0.f};
        return aboutAxis(normalize(cross(from, side)), pi);
    }

    auto axis = cross(from, to);
    return normalize(Quat {axis.x, axis.y, axis.z, w});
}

Quat fromAxes(const Vec3& x, const Vec3& y, const Vec3& z)
{
    auto matrix = Mat4 {};

    for (int row = 0; row < 3; ++row)
    {
        matrix.at(0, row) = x[row];
        matrix.at(1, row) = y[row];
        matrix.at(2, row) = z[row];
    }

    return normalize(Quat::fromMat4(matrix));
}

// Which way the middle joint sticks out, over all directions of the limb. It is
// a combed sphere: smooth everywhere but at the crown, straight opposite `limb`,
// so that is put where the limb cannot go.
struct Habit
{
    Vec3 bendFor(const Vec3& direction) const
    {
        return turnBetween(limb, direction)
               * unitOr(beside(bend, limb), {1.f, 0.f, 0.f});
    }

    Vec3 limb, bend;
};

struct LimbSolution
{
    Vec3 upper, middle;

    // From straight, in degrees.
    float bend = 0.f;
};

struct LimbProblem
{
    LimbSolution solve() const
    {
        auto toTarget = end - start;
        auto distance = length(toTarget);
        auto along = unitOr(toTarget, rotation * habit.limb);
        auto whole = upper + lower;
        auto shortest = std::sqrt(upper * upper + lower * lower
                                  - 2.f * upper * lower * std::cos(28.f / toDegrees));

        distance = easedLimit(distance, 0.985f * whole, 0.9995f * whole);
        distance = -easedLimit(-distance, -1.15f * shortest, -shortest);

        auto sideways = rotation * habit.bendFor(rotation.conjugate() * along);
        auto swivel = outwards / toDegrees;

        if (hint)
        {
            auto pull = beside(unitOr(*hint - start, sideways), along);
            auto angle =
                std::atan2(dot(cross(sideways, pull), along), dot(sideways, pull));
            swivel += angle * smoothStep(0.03f, 0.2f, length(pull));
        }

        sideways = aboutAxis(along, swivel) * sideways;

        auto cosine = std::clamp((upper * upper + distance * distance - lower * lower)
                                     / (2.f * upper * distance),
                                 -1.f,
                                 1.f);
        auto sine = std::sqrt(1.f - cosine * cosine);
        auto direction = along * cosine + sideways * sine;
        auto middleCosine =
            std::clamp((upper * upper + lower * lower - distance * distance)
                           / (2.f * upper * lower),
                       -1.f,
                       1.f);

        return {.upper = direction,
                .middle = sideways * cosine - along * sine,
                .bend = 180.f - std::acos(middleCosine) * toDegrees};
    }

    Vec3 start, end;
    float upper = 0.f;
    float lower = 0.f;

    // What the habit's directions are relative to.
    Quat rotation;
    Habit habit;
    std::optional<Vec3> hint;
    float outwards = 0.f;
};

// Exact up to `start` degrees, never beyond `end`.
Quat limited(const Quat& turn, float start, float end)
{
    auto positive = turn.w < 0.f ? Quat {-turn.x, -turn.y, -turn.z, -turn.w} : turn;
    auto size = length(positive.xyz());
    auto degrees = 2.f * std::atan2(size, positive.w) * toDegrees;

    if (degrees <= start || size < 1e-6f)
        return positive;

    return aboutAxis(positive.xyz() / size,
                     easedLimit(degrees, start, end) / toDegrees);
}

// Raises or advances the shoulder towards a target that is far or high.
void turnCollar(const BodySkeleton& skeleton,
                Pose& pose,
                Side side,
                const Vec3& wrist,
                float amount)
{
    auto placements = placementsOf(skeleton, pose);
    const auto& chest = placements[indexOf(Joint::Chest)];
    auto shoulder =
        placements[indexOf(on(side, Joint::LeftUpperArm))].translation;
    auto toWrist = chest.rotation.conjugate() * (wrist - shoulder);
    auto direction = unitOr(toWrist, {0.f, -1.f, 0.f});
    auto reach = length(toWrist) / (skeleton.upperArm + skeleton.forearm);

    auto far = smoothStep(0.7f, 1.15f, reach);
    auto high = smoothStep(-0.1f, 1.f, direction.y);
    auto share = amount * std::max(high, far + 0.4f * high * (1.f - far));

    // Shoulders hardly go down.
    if (direction.y < 0.f)
        direction.y *= 0.25f;

    auto outwards = Vec3 {signOf(side), 0.f, 0.f};
    auto axis = cross(outwards, direction);
    auto sine = length(axis);

    if (sine < 1e-6f)
        return;

    auto& collar = pose[on(side, Joint::LeftCollar)];
    collar = aboutAxis(axis / sine, share * sine * 24.f / toDegrees) * collar;
}

Quat worldOf(const BodySkeleton& skeleton, const Pose& pose, Joint joint)
{
    return placementsOf(skeleton, pose)[indexOf(joint)].rotation;
}
} // namespace

Quat handTurn(const Vec3& fingers, const Vec3& palm)
{
    auto z = unitOr(fingers, {0.f, 0.f, 1.f});
    auto y = unitOr(beside(palm * -1.f, z), {0.f, 1.f, 0.f});
    return fromAxes(cross(y, z), y, z);
}

void reachWrist(const BodySkeleton& skeleton,
                Pose& pose,
                Side side,
                const ArmTarget& target)
{
    auto sign = signOf(side);
    auto wrist = target.position;

    if (target.rotation)
        wrist = wrist - *target.rotation * target.grip;

    turnCollar(skeleton, pose, side, wrist, target.collar);

    auto placements = placementsOf(skeleton, pose);
    auto collar = placements[indexOf(on(side, Joint::LeftCollar))].rotation;
    auto problem = LimbProblem {
        .start = placements[indexOf(on(side, Joint::LeftUpperArm))].translation,
        .end = wrist,
        .upper = skeleton.upperArm,
        .lower = skeleton.forearm,
        .rotation = placements[indexOf(Joint::Chest)].rotation,
        .habit = {.limb = normalize(Vec3 {sign * 0.4f, -0.3f, 0.87f}),
                  .bend = {sign * 0.4f, -1.f, 0.f}},
        .hint = target.elbowHint,
        .outwards = sign * target.elbowRaise};
    auto solution = problem.solve();

    // The elbow sticks out at the upper arm's back.
    auto y = solution.upper * -1.f;
    auto z = solution.middle * -1.f;
    auto upperTurn = fromAxes(cross(y, z), y, z);
    pose[on(side, Joint::LeftUpperArm)] = collar.conjugate() * upperTurn;
    pose[on(side, Joint::LeftForearm)] = turnX(-solution.bend);

    if (!target.rotation)
        return;

    // The hand's turn about the forearm goes to the forearm, the rest bends the
    // wrist.
    const auto& bind = skeleton.bindOf(on(side, Joint::LeftHand)).rotation;
    auto forearm = upperTurn * turnX(-solution.bend) * bind;
    auto hand = forearm.conjugate() * *target.rotation;
    auto roll = std::hypot(hand.z, hand.w);
    auto about = roll > 1e-5f ? Quat {0.f, 0.f, hand.z / roll, hand.w / roll} : Quat {};

    if (about.w < 0.f)
        about = {0.f, 0.f, -about.z, -about.w};

    pose[on(side, Joint::LeftForearmTwist)] = bind * about * bind.conjugate();
    pose[on(side, Joint::LeftHand)] = limited(about.conjugate() * hand, 80.f, 95.f);
}

void placeFoot(const BodySkeleton& skeleton,
               Pose& pose,
               Side side,
               const LegTarget& target)
{
    auto sign = signOf(side);
    auto ankle = target.position;

    if (target.rotation)
        ankle = ankle + *target.rotation * Vec3 {0.f, skeleton.ankleHeight, 0.f};

    auto placements = placementsOf(skeleton, pose);
    auto pelvis = placements[indexOf(Joint::Pelvis)].rotation;
    auto problem = LimbProblem {
        .start = placements[indexOf(on(side, Joint::LeftThigh))].translation,
        .end = ankle,
        .upper = skeleton.thigh,
        .lower = skeleton.shin,
        .rotation = pelvis,
        .habit = {.limb = normalize(Vec3 {sign * 0.1f, -1.f, 0.25f}),
                  .bend = {sign * 0.08f, 0.f, 1.f}},
        .hint = target.kneeHint,
        .outwards = -sign * target.kneeOut};
    auto solution = problem.solve();

    auto y = solution.upper * -1.f;
    auto thigh = fromAxes(cross(y, solution.middle), y, solution.middle);
    pose[on(side, Joint::LeftThigh)] = pelvis.conjugate() * thigh;
    pose[on(side, Joint::LeftShin)] = turnX(solution.bend);

    if (target.rotation)
    {
        auto shin = thigh * turnX(solution.bend);
        pose[on(side, Joint::LeftFoot)] =
            limited(shin.conjugate() * *target.rotation, 65.f, 85.f);
    }
}

void aimAtPoint(const BodySkeleton& skeleton,
                Pose& pose,
                const Vec3& point,
                const AimOptions& options)
{
    struct Angles
    {
        float yaw, pitch;
    };

    // To a point seen from the eyes, about 0.1 m above the neck. Downwards it
    // slows down from `bow` degrees on.
    auto anglesFrom = [&](Joint parent, float bow)
    {
        auto placements = placementsOf(skeleton, pose);
        auto eyes = placements[indexOf(Joint::Head)].translation
                    + placements[indexOf(parent)].rotation
                          * Vec3 {0.f, 0.1f * skeleton.scale, 0.f};
        auto to = worldOf(skeleton, pose, parent).conjugate() * (point - eyes);
        auto yaw = std::atan2(to.x, to.z) * toDegrees;
        auto pitch = std::atan2(-to.y, std::hypot(to.x, to.z)) * toDegrees;
        auto ahead = 1.f - smoothStep(115.f, 175.f, std::abs(yaw));
        auto eased = pitch > 0.f ? easedLimit(pitch, bow, 1.35f * bow)
                                 : easedWithin(pitch, 45.f, 60.f);
        return Angles {easedWithin(yaw, 60.f, 80.f) * ahead, eased * ahead};
    };

    pose[Joint::Neck] = {};
    pose[Joint::Head] = {};

    auto turned = [](const Angles& angles, float share)
    { return turnY(share * angles.yaw) * turnX(share * angles.pitch); };

    if (options.chest > 0.f)
    {
        auto whole = anglesFrom(Joint::Chest, 45.f);
        pose[Joint::SpineMid] =
            pose[Joint::SpineMid] * turned(whole, 0.4f * options.chest);
        pose[Joint::Chest] = pose[Joint::Chest] * turned(whole, 0.6f * options.chest);
    }

    // Together the neck and head bow no further than the chin comes down to the
    // collar, some 35 degrees.
    pose[Joint::Neck] = turned(anglesFrom(Joint::Chest, 34.f), 0.4f * options.head);
    pose[Joint::Head] = turned(anglesFrom(Joint::Neck, 13.f), options.head);
}
} // namespace Avenger::Characters
