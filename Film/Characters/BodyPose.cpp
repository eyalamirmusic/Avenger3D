#include "Film/Characters/BodyPose.h"

#include "Film/Characters/BodyIK.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
constexpr auto firstLeft = static_cast<int>(Joint::LeftCollar);
constexpr auto jointsPerSide = 9;

Joint mirrorOf(Joint joint)
{
    auto index = static_cast<int>(joint);

    if (index < firstLeft)
        return joint;

    auto isLeft = index < firstLeft + jointsPerSide;
    return static_cast<Joint>(isLeft ? index + jointsPerSide : index - jointsPerSide);
}

float sine(float degrees)
{
    return std::sin(degrees * std::numbers::pi_v<float> / 180.f);
}

float cosine(float degrees)
{
    return std::cos(degrees * std::numbers::pi_v<float> / 180.f);
}

void relaxArms(Pose& pose, float forward, float out, float bend)
{
    for (auto side: {Side::Left, Side::Right})
    {
        pose[on(side, Joint::LeftUpperArm)] =
            turnZ(signOf(side) * out) * turnX(-forward);
        pose[on(side, Joint::LeftForearm)] = turnX(-bend);
    }
}
} // namespace

float signOf(Side side)
{
    return side == Side::Left ? 1.f : -1.f;
}

Joint on(Side side, Joint leftJoint)
{
    return side == Side::Left ? leftJoint : mirrorOf(leftJoint);
}

Joint parentOf(Joint joint)
{
    auto index = static_cast<int>(joint);

    if (index >= firstLeft + jointsPerSide)
        return mirrorOf(parentOf(mirrorOf(joint)));

    switch (joint)
    {
        case Joint::LeftCollar:
            return Joint::Chest;
        case Joint::Pelvis:
        case Joint::LeftThigh:
            return Joint::Pelvis;
        default:
            return static_cast<Joint>(index - 1);
    }
}

BodySkeleton makeSkeleton(const BodyShape& shape)
{
    auto skeleton = BodySkeleton {};
    auto s = shape.height / 1.75f;
    auto build = std::clamp(shape.build, -1.f, 1.f);
    auto arms = s * shape.armLength;
    auto legs = s * shape.legLength;

    skeleton.shape = shape;
    skeleton.scale = s;
    skeleton.girth = s * (1.f + 0.13f * build);
    skeleton.upperArm = 0.285f * arms;
    skeleton.forearm = 0.255f * arms;
    skeleton.thigh = 0.44f * legs;
    skeleton.shin = 0.405f * legs;
    skeleton.ankleHeight = 0.085f * s;
    skeleton.seatDrop = 0.098f * skeleton.girth;
    skeleton.kneeRadius = 0.062f * skeleton.girth;

    auto hips = skeleton.thigh + skeleton.shin + skeleton.ankleHeight;
    auto t = (1.52f * s - hips) / 0.59f;
    skeleton.torsoScale = t;

    auto place = [&](Joint joint, const Vec3& offset, const Quat& rotation = {})
    { skeleton.bind[indexOf(joint)] = at(offset, rotation); };

    place(Joint::SpineLow, {0.f, 0.1f * t, 0.f});
    place(Joint::SpineMid, {0.f, 0.11f * t, 0.f});
    place(Joint::Chest, {0.f, 0.12f * t, 0.f});
    place(Joint::Neck, {0.f, 0.19f * t, -0.012f * s});
    place(Joint::Head, {0.f, 0.07f * t, 0.008f * s});

    // A right hand's thumb side is where a left hand's little finger is.
    auto palmsIn = std::array {turnY(90.f) * turnX(90.f), turnY(-90.f) * turnX(90.f)};

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);
        auto wide = s * shape.shoulderWidth * (1.f + 0.05f * build);
        auto put = [&](Joint leftJoint, const Vec3& offset, const Quat& rotation = {})
        { place(on(side, leftJoint), offset, rotation); };

        put(Joint::LeftCollar, {sign * 0.025f * s, 0.12f * t, 0.f});
        put(Joint::LeftUpperArm,
            {sign * (0.177f * wide - 0.025f * s), -0.01f * t, -0.008f * s});
        put(Joint::LeftForearm, {0.f, -skeleton.upperArm, 0.f});
        put(Joint::LeftForearmTwist, {0.f, -0.45f * skeleton.forearm, 0.f});
        put(Joint::LeftHand,
            {0.f, -0.55f * skeleton.forearm, 0.f},
            palmsIn[side == Side::Left ? 0 : 1]);

        put(Joint::LeftThigh,
            {sign * 0.092f * s * shape.hipWidth * (1.f + 0.08f * build), 0.f, 0.f});
        put(Joint::LeftShin, {0.f, -skeleton.thigh, 0.f});
        put(Joint::LeftFoot, {0.f, -skeleton.shin, 0.f});
        put(Joint::LeftToes, {0.f, -0.06f * s, 0.135f * s});
    }

    return skeleton;
}

TRS localOf(const BodySkeleton& skeleton, const Pose& pose, Joint joint)
{
    auto local = skeleton.bindOf(joint);

    if (joint == Joint::Pelvis)
        local.translation = pose.pelvis;

    local.rotation = local.rotation * pose[joint];
    return local;
}

PerJoint<TRS> placementsOf(const BodySkeleton& skeleton, const Pose& pose)
{
    auto placements = PerJoint<TRS> {};

    // Parents come before their children in the enum.
    for (int i = 0; i < jointCount; ++i)
    {
        auto joint = static_cast<Joint>(i);
        auto local = localOf(skeleton, pose, joint);

        if (joint != Joint::Pelvis)
        {
            const auto& parent = placements[indexOf(parentOf(joint))];
            local.translation =
                parent.translation + parent.rotation * local.translation;
            local.rotation = normalize(parent.rotation * local.rotation);
        }

        placements[indexOf(joint)] = local;
    }

    return placements;
}

Pose restPose(const BodySkeleton& skeleton)
{
    auto pose = Pose {};
    pose.pelvis = {
        0.f, skeleton.thigh + skeleton.shin + skeleton.ankleHeight, 0.f};
    relaxArms(pose, 0.f, 10.f, 12.f);
    return pose;
}

Pose stand(const BodySkeleton& skeleton, const StandOptions& options)
{
    auto pose = restPose(skeleton);
    auto shift = std::clamp(options.weightShift, -1.f, 1.f);
    auto drop = 1.f - cosine(0.5f * options.bendKnees);
    pose.pelvis.x = shift * 0.35f * options.stance;
    pose.pelvis.y -= skeleton.scale * (0.012f + 0.02f * std::abs(shift))
                     + drop * (skeleton.thigh + skeleton.shin);
    pose[Joint::Pelvis] = turnZ(4.f * shift);
    pose[Joint::SpineLow] = turnZ(-3.f * shift);
    pose[Joint::Chest] = turnZ(-3.f * shift);
    relaxArms(pose, 4.f, 9.f, 16.f);

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);
        placeFoot(skeleton,
                  pose,
                  side,
                  {.position = {sign * 0.5f * options.stance, 0.f, 0.f},
                   .rotation = turnY(sign * options.toesOut)});
    }

    return pose;
}

Pose sit(const BodySkeleton& skeleton, const SitOptions& options)
{
    auto pose = Pose {};
    pose.pelvis = {0.f, options.seatHeight + skeleton.seatDrop, 0.f};
    pose[Joint::Pelvis] = turnX(0.4f * options.lean);
    leanTorso(pose, 0.6f * options.lean);
    relaxArms(pose, 22.f, 9.f, 62.f);

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);
        auto knee = 0.5f * sign * options.kneesApart;
        placeFoot(skeleton,
                  pose,
                  side,
                  {.position = {knee, 0.f, options.feetForward},
                   .rotation = turnY(sign * 7.f),
                   .kneeHint = Vec3 {1.1f * knee, options.seatHeight + 0.6f, 0.6f}});
    }

    return pose;
}

Pose kneel(const BodySkeleton& skeleton, const KneelOptions& options)
{
    auto pose = Pose {};
    auto back = 66.f * std::clamp(options.sitBack, 0.f, 1.f);
    auto shinTurn = 87.f;

    pose.pelvis = {0.f,
                   skeleton.kneeRadius + skeleton.thigh * cosine(back),
                   0.12f - skeleton.thigh * sine(back)};
    pose[Joint::Pelvis] = turnX(0.4f * options.lean);
    leanTorso(pose, 0.6f * options.lean);
    relaxArms(pose, 10.f, 8.f, 35.f);

    auto out = std::asin(std::clamp(
        (0.5f * options.kneesApart - skeleton.bindOf(Joint::LeftThigh).translation.x)
            / skeleton.thigh,
        -0.5f,
        0.5f));
    auto spread = out * 180.f / std::numbers::pi_v<float>;

    for (auto side: {Side::Left, Side::Right})
    {
        auto upright = pose[Joint::Pelvis].conjugate();
        pose[on(side, Joint::LeftThigh)] =
            upright * turnZ(signOf(side) * spread) * turnX(-back);
        pose[on(side, Joint::LeftShin)] = turnX(shinTurn + back);
        pose[on(side, Joint::LeftFoot)] = turnX(74.f);
        pose[on(side, Joint::LeftToes)] = turnX(4.f);
    }

    return pose;
}

Pose sitCrossLegged(const BodySkeleton& skeleton, const CrossLegOptions& options)
{
    auto pose = Pose {};
    auto s = skeleton.scale;
    auto seat = options.seatHeight + skeleton.seatDrop;
    pose.pelvis = {0.f, seat, 0.f};
    pose[Joint::Pelvis] = turnX(0.35f * options.lean);
    leanTorso(pose, 0.65f * options.lean);
    relaxArms(pose, 24.f, 14.f, 58.f);

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);

        // The right shin lies in front of the left.
        auto ahead = side == Side::Right ? 0.37f : 0.25f;
        placeFoot(skeleton,
                  pose,
                  side,
                  {.position = {-0.13f * sign * s, 0.055f * s, ahead * s},
                   .rotation = {},
                   .kneeHint = Vec3 {sign * 1.2f, seat + 0.3f, 0.45f}});
        pose[on(side, Joint::LeftFoot)] = turnX(38.f);
    }

    return pose;
}

Pose lieBack(const BodySkeleton& skeleton, const LieOptions& options)
{
    auto pose = Pose {};
    auto recline = options.recline;
    pose.pelvis = {0.f, options.seatHeight + skeleton.seatDrop, 0.f};
    pose[Joint::Pelvis] = turnX(-0.82f * recline);
    leanTorso(pose, -0.18f * recline);
    pose[Joint::Neck] = turnX(0.18f * recline);
    pose[Joint::Head] = turnX(0.2f * recline);
    relaxArms(pose, 14.f, 14.f, 60.f);

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);

        if (options.feetOnFloor)
            placeFoot(skeleton,
                      pose,
                      side,
                      {.position = {sign * 0.17f, 0.f, 0.56f * skeleton.scale},
                       .rotation = turnY(sign * 12.f),
                       .kneeHint = Vec3 {sign * 0.2f, 2.f, 0.7f}});
        else
        {
            auto reach = 0.97f * (skeleton.thigh + skeleton.shin);
            placeFoot(skeleton,
                      pose,
                      side,
                      {.position = {sign * 0.12f,
                                    options.seatHeight + 0.05f * skeleton.scale,
                                    reach},
                       .rotation = {},
                       .kneeHint = Vec3 {sign * 0.3f, 2.f, 0.4f}});
            pose[on(side, Joint::LeftFoot)] = turnY(sign * 14.f) * turnX(18.f);
        }
    }

    return pose;
}

void leanTorso(Pose& pose, float forward, float left, float twist)
{
    auto bend = [&](Joint joint, float share, float twistShare)
    {
        pose[joint] = pose[joint] * turnX(share * forward) * turnZ(-share * left)
                      * turnY(twistShare * twist);
    };

    bend(Joint::SpineLow, 0.3f, 0.2f);
    bend(Joint::SpineMid, 0.36f, 0.35f);
    bend(Joint::Chest, 0.34f, 0.45f);
}

Pose blend(const Pose& from, const Pose& to, float amount)
{
    auto pose = Pose {};
    pose.pelvis = lerp(from.pelvis, to.pelvis, amount);

    for (std::size_t i = 0; i < pose.turns.size(); ++i)
        pose.turns[i] = slerp(from.turns[i], to.turns[i], amount);

    return pose;
}

Pose mirrored(const Pose& pose)
{
    auto result = Pose {};
    result.pelvis = {-pose.pelvis.x, pose.pelvis.y, pose.pelvis.z};

    for (int i = 0; i < jointCount; ++i)
    {
        auto joint = static_cast<Joint>(i);
        const auto& turn = pose[mirrorOf(joint)];
        result[joint] = {turn.x, -turn.y, -turn.z, turn.w};
    }

    return result;
}
} // namespace Avenger::Characters
