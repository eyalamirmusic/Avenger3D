#include "Film/Characters/HandPose.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
using eacp::Maths::dot;
using EACPModels::length;
using EACPModels::normalize;

constexpr auto perDegree = std::numbers::pi_v<float> / 180.f;

// Where the pad of a fingertip is, seen from the middle of the tip.
constexpr auto padDirection = Vec3 {0.f, -0.8f, 0.6f};

// The thumb's nail turns from up to sideways as the thumb opposes the fingers.
constexpr auto thumbTwist = 18.f;
constexpr auto thumbTwistPerOpposition = 0.12f;

constexpr auto digits = std::array {
    Finger::Thumb, Finger::Index, Finger::Middle, Finger::Ring, Finger::Little};

float mix(float a, float b, float amount)
{
    return a + (b - a) * amount;
}

template <size_t N>
std::array<float, N>
    mix(std::array<float, N> a, const std::array<float, N>& b, float amount)
{
    for (size_t i = 0; i < N; ++i)
        a[i] = mix(a[i], b[i], amount);

    return a;
}

Vec3 sided(HandSide side, const Vec3& v)
{
    return side == HandSide::Right ? v : mirroredPlace(v);
}

Quat sided(HandSide side, const Quat& q)
{
    return side == HandSide::Right ? q : Quat {q.x, -q.y, -q.z, q.w};
}

const HandSkeleton::Digit& digitOf(const HandSkeleton& skeleton, Finger finger)
{
    return skeleton.digits[size_t(finger)];
}

// A placement without scale.
struct Frame
{
    Vec3 operator*(const Vec3& point) const { return position + rotation * point; }

    Frame operator*(const Frame& child) const
    {
        return {*this * child.position, rotation * child.rotation};
    }

    Vec3 toLocal(const Vec3& point) const
    {
        return rotation.conjugate() * (point - position);
    }

    Vec3 position;
    Quat rotation;
};

// Everything from here on is a right hand's; only the public functions mirror.
HandRotations rightRotations(const HandPose& pose)
{
    auto result = HandRotations {};
    result.wrist = turnX(pose.wristBend) * turnY(pose.wristTilt);
    result.cup = turnZ(pose.cup);

    const auto& thumb = pose.thumb;
    auto twist = thumbTwist + thumbTwistPerOpposition * thumb.opposition;
    auto saddle = turnZ(-thumb.opposition) * turnY(thumb.spread) * turnZ(-twist)
                  * turnX(thumb.curl[0]);
    result.digits[0] = {saddle, turnX(thumb.curl[1]), turnX(thumb.curl[2])};
    result.web = turnZ(-0.8f * thumb.opposition) * turnY(0.58f * thumb.spread)
                 * turnZ(-0.3f * twist);

    for (size_t i = 0; i < pose.fingers.size(); ++i)
    {
        const auto& finger = pose.fingers[i];
        result.digits[i + 1] = {turnY(finger.spread) * turnX(finger.curl[0]),
                                turnX(finger.curl[1]),
                                turnX(finger.curl[2])};
    }

    return result;
}

bool isOnCup(Finger finger)
{
    return finger == Finger::Ring || finger == Finger::Little;
}

// The space a digit's first joint turns in.
Frame baseOf(const HandSkeleton& skeleton, const HandPose& pose, Finger finger)
{
    auto rotations = rightRotations(pose);
    auto wrist = Frame {{}, rotations.wrist};
    auto origin = digitOf(skeleton, finger).origin;

    if (!isOnCup(finger))
        return wrist * Frame {origin, {}};

    return wrist * Frame {skeleton.cupOrigin, rotations.cup}
           * Frame {origin - skeleton.cupOrigin, {}};
}

Frame partOf(const HandSkeleton& skeleton,
             const HandPose& pose,
             Finger finger,
             int part)
{
    const auto& digit = digitOf(skeleton, finger);
    const auto turns = rightRotations(pose).digits[size_t(finger)];
    auto frame = baseOf(skeleton, pose, finger) * Frame {{}, turns[0]};

    for (int i = 1; i <= part; ++i)
        frame = frame
                * Frame {{0.f, 0.f, digit.lengths[size_t(i - 1)]}, turns[size_t(i)]};

    return frame;
}

Vec3 tipCentre(const HandSkeleton::Digit& digit)
{
    return {0.f, 0.f, digit.lengths[2] - digit.radii[3]};
}

Vec3 rightTip(const HandSkeleton& skeleton,
              const HandPose& pose,
              Finger finger,
              const Vec3& tip)
{
    return partOf(skeleton, pose, finger, 2) * tip;
}

// The finger seen from the side: x along it, y towards its back.
Vec2 turned(const Vec2& v, float degrees)
{
    auto c = std::cos(degrees * perDegree);
    auto s = std::sin(degrees * perDegree);
    return {v.x * c + v.y * s, v.y * c - v.x * s};
}

float curlOf(const Vec2& v)
{
    return -std::atan2(v.y, v.x) / perDegree;
}

float lastJoint(float bias, float middle)
{
    return std::clamp(bias + 0.6f * middle, -12.f, 85.f);
}

HandPose fingerReaching(const HandSkeleton& skeleton,
                        HandPose pose,
                        Finger finger,
                        const Vec3& target,
                        const Vec3& tip)
{
    const auto& digit = digitOf(skeleton, finger);
    auto goal = baseOf(skeleton, pose, finger).toLocal(target);
    auto& result = pose.finger(finger);

    // The spread turns the finger's plane onto the target. Right under the
    // knuckle that has no answer, so it fades out there.
    auto fade = 0.003f * skeleton.scale;
    auto sideways = std::atan(goal.x * goal.z / (goal.z * goal.z + fade * fade));
    result.spread = std::clamp(sideways / perDegree, -32.f, 32.f);
    auto inPlane = turnY(-result.spread) * goal;
    auto flat = Vec2 {inPlane.z, inPlane.y};

    auto bias = result.curl[2] - 0.6f * result.curl[1];
    auto end = Vec2 {tip.z, tip.y};
    auto second = Vec2 {digit.lengths[1], 0.f};
    auto first = Vec2 {digit.lengths[0], 0.f};

    auto reach = [&](float middle)
    { return first + turned(second + turned(end, lastJoint(bias, middle)), middle); };

    // The more the middle joint bends, the nearer the tip is to the knuckle.
    auto wanted = length(flat);
    auto open = 0.f;
    auto closed = 115.f;

    for (int i = 0; i < 22; ++i)
    {
        auto middle = 0.5f * (open + closed);
        (length(reach(middle)) > wanted ? open : closed) = middle;
    }

    auto middle = 0.5f * (open + closed);
    auto knuckle = curlOf(flat) - curlOf(reach(middle));

    if (knuckle < -180.f)
        knuckle += 360.f;

    if (knuckle > 180.f)
        knuckle -= 360.f;

    result.curl = {
        std::clamp(knuckle, -35.f, 95.f), middle, lastJoint(bias, middle)};
    return pose;
}

using ThumbValues = std::array<float, 4>;

constexpr auto thumbLowest = ThumbValues {-20.f, 0.f, -10.f, -20.f};
constexpr auto thumbHighest = ThumbValues {105.f, 62.f, 60.f, 75.f};

ThumbValues valuesOf(const ThumbPose& thumb)
{
    return {thumb.opposition, thumb.spread, thumb.curl[1], thumb.curl[2]};
}

void setValues(ThumbPose& thumb, const ThumbValues& values)
{
    thumb.opposition = values[0];
    thumb.spread = values[1];
    thumb.curl[1] = values[2];
    thumb.curl[2] = values[3];
}

struct SymmetricMatrix
{
    void add(const Vec3& v)
    {
        xx += v.x * v.x;
        yy += v.y * v.y;
        zz += v.z * v.z;
        xy += v.x * v.y;
        xz += v.x * v.z;
        yz += v.y * v.z;
    }

    Vec3 solve(const Vec3& right) const
    {
        auto a = Vec3 {xx, xy, xz};
        auto b = Vec3 {xy, yy, yz};
        auto c = Vec3 {xz, yz, zz};
        auto bc = cross(b, c);
        return (bc * right.x + cross(c, a) * right.y + cross(a, b) * right.z)
               / dot(a, bc);
    }

    float xx = 0.f, yy = 0.f, zz = 0.f, xy = 0.f, xz = 0.f, yz = 0.f;
};

// Damped least squares over the thumb's four free joints, always from the pose
// that was given, so that near targets have near answers.
HandPose thumbReaching(const HandSkeleton& skeleton,
                       HandPose pose,
                       const Vec3& target,
                       const Vec3& tip)
{
    constexpr auto step = 0.5f;
    auto damping = 0.00016f * skeleton.scale;
    auto values = valuesOf(pose.thumb);

    auto tipAt = [&](const ThumbValues& joints)
    {
        setValues(pose.thumb, joints);
        return rightTip(skeleton, pose, Finger::Thumb, tip);
    };

    for (int round = 0; round < 40; ++round)
    {
        auto now = tipAt(values);
        auto error = target - now;

        if (length(error) < 2e-5f)
            break;

        auto slopes = std::array<Vec3, 4> {};
        auto isPinned = std::array<bool, 4> {};

        for (size_t i = 0; i < values.size(); ++i)
        {
            auto moved = values;
            moved[i] += step;
            slopes[i] = (tipAt(moved) - now) / step;
        }

        // Joints pushed against their limits are left out, and the others
        // asked again.
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            auto matrix = SymmetricMatrix {};
            matrix.xx = matrix.yy = matrix.zz = damping * damping;

            for (size_t i = 0; i < values.size(); ++i)
                if (!isPinned[i])
                    matrix.add(slopes[i]);

            auto push = matrix.solve(error);
            auto next = values;
            auto hitLimit = false;

            for (size_t i = 0; i < values.size(); ++i)
            {
                if (isPinned[i])
                    continue;

                auto wanted =
                    values[i] + std::clamp(dot(slopes[i], push), -12.f, 12.f);
                next[i] = std::clamp(wanted, thumbLowest[i], thumbHighest[i]);

                if (next[i] != wanted && next[i] == values[i])
                {
                    isPinned[i] = true;
                    hitLimit = true;
                }
            }

            if (!hitLimit || attempt == 2)
            {
                values = next;
                break;
            }
        }
    }

    setValues(pose.thumb, values);
    return pose;
}

FingerReach rightReach(const HandSkeleton& skeleton,
                       const HandPose& from,
                       Finger finger,
                       const Vec3& target,
                       const Vec3& surfaceNormal = {})
{
    const auto& digit = digitOf(skeleton, finger);
    auto tip = tipCentre(digit);
    auto goal = target;

    if (dot(surfaceNormal, surfaceNormal) > 0.f)
        goal += normalize(surfaceNormal) * digit.radii[3];
    else
        tip += padDirection * digit.radii[3];

    auto result = FingerReach {};
    result.pose = finger == Finger::Thumb
                      ? thumbReaching(skeleton, from, goal, tip)
                      : fingerReaching(skeleton, from, finger, goal, tip);
    result.miss = length(rightTip(skeleton, result.pose, finger, tip) - goal);
    return result;
}

FingerPose curled(float knuckle, float middle, float last, float spread = 0.f)
{
    return {{knuckle, middle, last}, spread};
}

Quat rotationOf(const Vec3& x, const Vec3& y, const Vec3& z)
{
    auto matrix = Mat4 {};
    matrix.setColumn(0, {x.x, x.y, x.z, 0.f});
    matrix.setColumn(1, {y.x, y.y, y.z, 0.f});
    matrix.setColumn(2, {z.x, z.y, z.z, 0.f});
    return Quat::fromMat4(matrix);
}

// Two of the frame's directions: `along` is its +Z, and +Y leans to `up`. Made
// for the hand's own side, so that a left hand's is a proper rotation as well.
TRS frameFor(HandSide side, const Vec3& origin, const Vec3& along, const Vec3& up)
{
    auto z = normalize(sided(side, along));
    auto x = normalize(cross(sided(side, up), z));
    return at(sided(side, origin), rotationOf(x, cross(z, x), z));
}

// The fingerboard in a right hand's wrist space. Its far edge leans away from
// the thumb, as the forearm comes up to the neck from below and behind.
struct Neck
{
    Neck(const HandSkeleton& skeleton, const NeckShape& shapeToUse)
        : shape(shapeToUse)
    {
        constexpr auto lean = -32.f * perDegree;
        normal = {0.f, -std::sin(lean), std::cos(lean)};
        across = {0.f, -std::cos(lean), -std::sin(lean)};
        nearEdge = Vec3 {0.f, -0.028f, 0.094f} * skeleton.scale;
        middle = nearEdge + across * (0.5f * shape.width);
    }

    // `string` 1 is the nearest to the palm.
    Vec3 onString(float string, float along) const
    {
        constexpr auto margin = 0.0045f;
        auto gap = (shape.width - 2.f * margin)
                   / static_cast<float>(std::max(shape.strings - 1, 1));
        return nearEdge + across * (margin + gap * (string - 1.f))
               + Vec3 {along, 0.f, 0.f};
    }

    NeckShape shape;
    Vec3 normal, across, nearEdge, middle;
};

HandPose withThumbBehind(const HandSkeleton& skeleton,
                         const Neck& neck,
                         HandPose pose)
{
    pose.thumb = {.opposition = 80.f, .spread = 38.f, .curl = {0.f, 8.f, 12.f}};
    auto target = neck.middle - neck.normal * neck.shape.depth
                  + Vec3 {0.016f * skeleton.scale, 0.f, 0.f};
    return rightReach(skeleton, pose, Finger::Thumb, target, neck.normal * -1.f)
        .pose;
}

HandPose fretted(const HandSkeleton& skeleton,
                 const Neck& neck,
                 HandPose pose,
                 Finger finger,
                 const FrettingFinger& fret)
{
    auto along = frettingReach(skeleton, finger) + fret.along;
    auto lift = 0.001f + 0.011f * (1.f - fret.press);
    auto target = neck.onString(fret.string, along) + neck.normal * lift;
    return rightReach(skeleton, pose, finger, target, neck.normal).pose;
}

HandPose neckPose()
{
    auto pose = HandPose {};
    pose.cup = 6.f;

    for (auto& finger: pose.fingers)
        finger = curled(30.f, 70.f, 42.f);

    return pose;
}

struct Stick
{
    explicit Stick(const HandSkeleton& skeleton)
        : pivot(Vec3 {0.042f, -0.0285f, 0.092f} * skeleton.scale)
        , along(normalize(Vec3 {0.5f, -0.02f, 0.86f}))
    {
    }

    Vec3 pivot;
    Vec3 along;
};

HandPose tabletFingers()
{
    auto pose = HandPose {};
    pose.fingers = {curled(28.f, 12.f, 5.f, 5.f),
                    curled(28.f, 12.f, 5.f, 1.f),
                    curled(28.f, 12.f, 5.f, -4.f),
                    curled(28.f, 12.f, 5.f, -9.f)};
    pose.thumb = {.opposition = 62.f, .spread = 40.f, .curl = {0.f, 5.f, 5.f}};
    return pose;
}

struct Tablet
{
    explicit Tablet(const HandSkeleton& skeleton)
    {
        const auto& digit = digitOf(skeleton, Finger::Middle);
        auto part = partOf(skeleton, tabletFingers(), Finger::Middle, 1);
        up = part.rotation * Vec3 {0.f, -1.f, 0.f};
        along = part.rotation * Vec3 {0.f, 0.f, 1.f};
        origin = part * Vec3 {0.f, -1.08f * digit.radii[1], 0.f};
    }

    Vec3 origin, up, along;
};
} // namespace

HandPose blended(const HandPose& from, const HandPose& to, float amount)
{
    auto pose = from;
    pose.thumb.opposition = mix(from.thumb.opposition, to.thumb.opposition, amount);
    pose.thumb.spread = mix(from.thumb.spread, to.thumb.spread, amount);
    pose.thumb.curl = mix(from.thumb.curl, to.thumb.curl, amount);

    for (size_t i = 0; i < pose.fingers.size(); ++i)
    {
        pose.fingers[i].curl =
            mix(from.fingers[i].curl, to.fingers[i].curl, amount);
        pose.fingers[i].spread =
            mix(from.fingers[i].spread, to.fingers[i].spread, amount);
    }

    pose.cup = mix(from.cup, to.cup, amount);
    pose.wristBend = mix(from.wristBend, to.wristBend, amount);
    pose.wristTilt = mix(from.wristTilt, to.wristTilt, amount);
    return pose;
}

Vec3 mirroredPlace(const Vec3& position)
{
    return {-position.x, position.y, position.z};
}

TRS mirroredPlace(const TRS& placement)
{
    auto result = placement;
    result.translation = mirroredPlace(placement.translation);
    result.rotation = sided(HandSide::Left, placement.rotation);
    return result;
}

TRS wristHolding(const TRS& object, const TRS& objectInHand)
{
    auto rotation = object.rotation * objectInHand.rotation.conjugate();
    return at(object.translation - rotation * objectInHand.translation, rotation);
}

HandSkeleton makeHandSkeleton(HandSide side, float size, float thickness)
{
    auto result = HandSkeleton {};
    result.side = side;
    result.scale = size / 0.19f;
    result.cupOrigin = {-0.004f, 0.f, 0.018f};
    result.digits = {{{{0.019f, -0.009f, 0.021f},
                       {0.0445f, 0.0325f, 0.0275f},
                       {0.0148f, 0.0116f, 0.0107f, 0.0088f}},
                      {{0.0270f, 0.f, 0.0860f},
                       {0.0420f, 0.0260f, 0.0240f},
                       {0.0106f, 0.0094f, 0.0083f, 0.0071f}},
                      {{0.0065f, 0.0022f, 0.0885f},
                       {0.0460f, 0.0300f, 0.0250f},
                       {0.0108f, 0.0097f, 0.0085f, 0.0073f}},
                      {{-0.0135f, 0.0008f, 0.0835f},
                       {0.0430f, 0.0280f, 0.0250f},
                       {0.0102f, 0.0091f, 0.0080f, 0.0069f}},
                      {{-0.0315f, -0.0035f, 0.0740f},
                       {0.0340f, 0.0205f, 0.0220f},
                       {0.0091f, 0.0079f, 0.0070f, 0.0061f}}}};

    result.cupOrigin = result.cupOrigin * result.scale;

    for (auto& digit: result.digits)
    {
        digit.origin = digit.origin * result.scale;

        for (auto& each: digit.lengths)
            each *= result.scale;

        for (auto& radius: digit.radii)
            radius *= result.scale * thickness;
    }

    return result;
}

HandRotations handRotations(HandSide side, const HandPose& pose)
{
    auto result = rightRotations(pose);

    for (auto* rotation: {&result.wrist, &result.cup, &result.web})
        *rotation = sided(side, *rotation);

    for (auto& digit: result.digits)
        for (auto& rotation: digit)
            rotation = sided(side, rotation);

    return result;
}

Fingertip
    fingertip(const HandSkeleton& skeleton, const HandPose& pose, Finger finger)
{
    const auto& digit = digitOf(skeleton, finger);
    auto part = partOf(skeleton, pose, finger, 2);
    auto normal = part.rotation * padDirection;
    auto centre = part * tipCentre(digit);
    auto radius = digit.radii[3];

    return {.position = sided(skeleton.side, centre + normal * radius),
            .normal = sided(skeleton.side, normal),
            .centre = sided(skeleton.side, centre),
            .radius = radius};
}

Vec3 pointOnFinger(const HandSkeleton& skeleton,
                   const HandPose& pose,
                   Finger finger,
                   int part,
                   const Vec3& point)
{
    return sided(skeleton.side, partOf(skeleton, pose, finger, part) * point);
}

FingerReach reachWith(const HandSkeleton& skeleton,
                      const HandPose& from,
                      Finger finger,
                      const Vec3& target,
                      const Vec3& surfaceNormal)
{
    return rightReach(skeleton,
                      from,
                      finger,
                      sided(skeleton.side, target),
                      sided(skeleton.side, surfaceNormal));
}

HandPose relaxedHand()
{
    auto pose = HandPose {};
    pose.thumb = {.opposition = 34.f, .spread = 27.f, .curl = {0.f, 12.f, 18.f}};
    pose.fingers = {curled(16.f, 26.f, 14.f, 3.f),
                    curled(21.f, 31.f, 17.f, 0.5f),
                    curled(25.f, 35.f, 19.f, -3.f),
                    curled(27.f, 36.f, 20.f, -8.f)};
    pose.cup = 4.f;
    return pose;
}

HandPose flatHand()
{
    auto pose = HandPose {};
    pose.thumb = {.opposition = 9.f, .spread = 42.f, .curl = {0.f, 6.f, 4.f}};
    pose.fingers = {curled(5.f, 4.f, 2.f, 5.f),
                    curled(6.f, 4.f, 2.f, 0.5f),
                    curled(5.f, 4.f, 2.f, -5.f),
                    curled(4.f, 3.f, 2.f, -13.f)};
    return pose;
}

float flatHandHeight(const HandSkeleton& skeleton)
{
    return 0.0235f * skeleton.scale;
}

HandPose fistHand()
{
    auto pose = HandPose {};
    pose.thumb = {.opposition = 80.f, .spread = 40.f, .curl = {0.f, 30.f, 45.f}};
    pose.fingers = {curled(76.f, 101.f, 58.f, 0.f),
                    curled(80.f, 101.f, 60.f, 0.f),
                    curled(83.f, 101.f, 60.f, 1.f),
                    curled(86.f, 98.f, 58.f, 3.f)};
    pose.cup = 7.f;

    // The thumb lies across the outside of the index and middle fingers. That
    // is the same for a hand of any size.
    auto skeleton = makeHandSkeleton();
    const auto& index = digitOf(skeleton, Finger::Index);
    auto part = partOf(skeleton, pose, Finger::Index, 1);
    auto out = part.rotation * Vec3 {0.f, 1.f, 0.f};
    auto target =
        part * Vec3 {-0.007f, 1.02f * index.radii[1], 0.35f * index.lengths[1]};
    return rightReach(skeleton, pose, Finger::Thumb, target, out).pose;
}

HandPose openHand(float amount)
{
    auto wide = HandPose {};
    wide.thumb = {.opposition = 18.f, .spread = 46.f, .curl = {0.f, 0.f, -8.f}};
    wide.fingers = {curled(-8.f, 6.f, 3.f, 13.f),
                    curled(-7.f, 6.f, 3.f, 2.f),
                    curled(-6.f, 8.f, 4.f, -10.f),
                    curled(-6.f, 8.f, 4.f, -25.f)};
    wide.cup = -3.f;
    return blended(relaxedHand(), wide, amount);
}

HandPose pointingHand(float press, Finger finger)
{
    auto pose = HandPose {};
    pose.fingers = {curled(44.f, 92.f, 50.f, 0.f),
                    curled(44.f, 94.f, 52.f, 0.f),
                    curled(47.f, 96.f, 52.f, -1.f),
                    curled(50.f, 94.f, 50.f, -2.f)};
    pose.thumb = {.opposition = 52.f, .spread = 24.f, .curl = {4.f, 26.f, 36.f}};
    pose.cup = 5.f;

    if (finger == Finger::Thumb)
        pose.thumb = {
            .opposition = 25.f + 12.f * press, .spread = 46.f, .curl = {}};
    else
        pose.finger(finger) = curled(20.f + 13.f * press, 24.f, 13.f, 1.f);

    return pose;
}

HandPose keyboardHand(const HandSkeleton& skeleton, const KeyboardGrip& grip)
{
    // Along the keys, from the wrist. The long fingers reach farther in.
    constexpr auto reaches = PerFinger<float> {0.094f, 0.134f, 0.143f, 0.136f, 0.119f};
    constexpr auto places = PerFinger<float> {2.f, 1.f, 0.f, -1.f, -2.f};

    auto pose = HandPose {};
    pose.thumb = {.opposition = 34.f, .spread = 36.f, .curl = {0.f, 8.f, 12.f}};
    pose.fingers = {curled(22.f, 38.f, 24.f),
                    curled(24.f, 40.f, 25.f),
                    curled(24.f, 40.f, 25.f),
                    curled(22.f, 34.f, 20.f)};
    pose.cup = 3.f;

    for (auto finger: digits)
    {
        auto i = size_t(finger);
        auto height = -keyboardHandHeight(skeleton) - grip.pressed[i] * grip.keyTravel;
        auto across = 0.007f * skeleton.scale + places[i] * grip.keySpacing;
        auto target = Vec3 {across, height, reaches[i] * skeleton.scale};
        pose = rightReach(skeleton, pose, finger, target, {0.f, 1.f, 0.f}).pose;
    }

    return pose;
}

float keyboardHandHeight(const HandSkeleton& skeleton)
{
    return 0.046f * skeleton.scale;
}

TRS neckInHand(const HandSkeleton& skeleton, const NeckShape& shape)
{
    auto neck = Neck {skeleton, shape};
    auto y = sided(skeleton.side, neck.normal);
    auto x = sided(skeleton.side, Vec3 {1.f, 0.f, 0.f});
    return at(sided(skeleton.side, neck.middle), rotationOf(x, y, cross(x, y)));
}

float frettingReach(const HandSkeleton& skeleton, Finger finger)
{
    constexpr auto places =
        PerFinger<float> {0.016f, 0.035f, 0.011f, -0.013f, -0.036f};
    return places[size_t(finger)] * skeleton.scale;
}

HandPose frettingHand(const HandSkeleton& skeleton,
                      const std::array<FrettingFinger, 4>& fingers,
                      const NeckShape& shape)
{
    auto neck = Neck {skeleton, shape};
    auto pose = neckPose();

    for (size_t i = 0; i < fingers.size(); ++i)
        pose = fretted(skeleton, neck, pose, digits[i + 1], fingers[i]);

    return withThumbBehind(skeleton, neck, pose);
}

HandPose barreHand(const HandSkeleton& skeleton,
                   const std::array<FrettingFinger, 3>& others,
                   const NeckShape& shape)
{
    auto neck = Neck {skeleton, shape};
    auto pose = neckPose();

    for (size_t i = 0; i < others.size(); ++i)
        pose = fretted(skeleton, neck, pose, digits[i + 2], others[i]);

    // The first part climbs over the edge; the other two lie on the strings.
    const auto& index = digitOf(skeleton, Finger::Index);
    auto lean = std::atan2(-neck.normal.y, neck.normal.z) / perDegree;
    auto start = dot(neck.normal, index.origin - neck.nearEdge);
    auto climb = std::clamp(
        (index.radii[1] + 0.001f - start) / index.lengths[0], -1.f, 1.f);
    auto knuckle = lean + std::acos(climb) / perDegree;
    pose.finger(Finger::Index) = curled(knuckle, 90.f + lean - knuckle, 1.f, 2.f);
    return withThumbBehind(skeleton, neck, pose);
}

HandPose pickHand(const HandSkeleton& skeleton)
{
    auto pose = HandPose {};
    pose.fingers = {curled(42.f, 62.f, 30.f, 2.f),
                    curled(47.f, 62.f, 34.f, 0.f),
                    curled(50.f, 60.f, 34.f, -2.f),
                    curled(50.f, 54.f, 30.f, -6.f)};
    pose.thumb = {.opposition = 70.f, .spread = 30.f, .curl = {0.f, 10.f, 14.f}};
    pose.cup = 4.f;

    const auto& index = digitOf(skeleton, Finger::Index);
    auto part = partOf(skeleton, pose, Finger::Index, 2);
    auto side = part.rotation * Vec3 {1.f, 0.f, 0.f};
    auto target = part * Vec3 {index.radii[2] + 0.0008f, 0.f, 0.35f * index.lengths[2]};
    return rightReach(skeleton, pose, Finger::Thumb, target, side).pose;
}

TRS pickInHand(const HandSkeleton& skeleton)
{
    auto right = skeleton;
    right.side = HandSide::Right;
    const auto& index = digitOf(right, Finger::Index);
    auto part = partOf(right, pickHand(right), Finger::Index, 2);
    auto side = part.rotation * Vec3 {1.f, 0.f, 0.f};
    auto origin = part * Vec3 {index.radii[2] + 0.0004f, 0.f, 0.35f * index.lengths[2]};

    // Out from under the finger, down to the strings.
    auto down = Vec3 {0.f, -1.f, 0.25f};
    auto along = down - side * dot(down, side);
    return frameFor(skeleton.side, origin, along, cross(along, side));
}

HandPose pluckingHand(float index, float middle)
{
    auto pose = HandPose {};
    auto ready = curled(34.f, 34.f, 14.f);
    auto pulled = curled(50.f, 62.f, 30.f);

    for (auto [finger, amount]:
         {std::pair {Finger::Index, index}, std::pair {Finger::Middle, middle}})
        pose.finger(finger).curl = mix(ready.curl, pulled.curl, amount);

    pose.finger(Finger::Index).spread = 2.f;
    pose.finger(Finger::Ring) = curled(46.f, 62.f, 32.f, -2.f);
    pose.finger(Finger::Little) = curled(46.f, 60.f, 32.f, -5.f);
    pose.thumb = {.opposition = 42.f, .spread = 44.f, .curl = {0.f, 2.f, 6.f}};
    pose.wristBend = 0.f;
    pose.cup = 4.f;
    return pose;
}

HandPose stickHand(const HandSkeleton& skeleton)
{
    auto pose = HandPose {};
    pose.fingers = {curled(44.f, 66.f, 34.f, 3.f),
                    curled(58.f, 74.f, 40.f, 0.f),
                    curled(66.f, 76.f, 42.f, -1.f),
                    curled(70.f, 72.f, 40.f, -2.f)};
    pose.thumb = {.opposition = 48.f, .spread = 26.f, .curl = {0.f, 6.f, 10.f}};
    pose.cup = 5.f;

    auto stick = Stick {skeleton};
    auto side = Vec3 {0.62f, -0.78f, 0.f};
    side = normalize(side - stick.along * dot(side, stick.along));
    auto target = stick.pivot + side * stickRadius;
    return rightReach(skeleton, pose, Finger::Thumb, target, side).pose;
}

TRS stickInHand(const HandSkeleton& skeleton, float rock)
{
    auto stick = Stick {skeleton};
    auto frame = frameFor(skeleton.side, stick.pivot, stick.along, {0.f, 1.f, 0.f});
    frame.rotation = frame.rotation * turnX(-rock);
    return frame;
}

HandPose tabletHand(const HandSkeleton& skeleton, float thickness)
{
    auto tablet = Tablet {skeleton};
    auto pose = tabletFingers();

    // The other fingertips under the same plane.
    for (auto finger: {Finger::Index, Finger::Ring, Finger::Little})
    {
        auto tip = rightTip(
            skeleton, pose, finger, tipCentre(digitOf(skeleton, finger)));
        tip -= tablet.up * dot(tip - tablet.origin, tablet.up);
        tip -= tablet.along * (0.004f * skeleton.scale);
        pose = rightReach(skeleton, pose, finger, tip, tablet.up * -1.f).pose;
    }

    auto target = tablet.origin + tablet.up * thickness
                  + Vec3 {0.022f * skeleton.scale, 0.f, 0.f}
                  - tablet.along * (0.012f * skeleton.scale);
    return rightReach(skeleton, pose, Finger::Thumb, target, tablet.up).pose;
}

TRS tabletInHand(const HandSkeleton& skeleton)
{
    auto tablet = Tablet {skeleton};
    return frameFor(skeleton.side, tablet.origin, tablet.along, tablet.up);
}
} // namespace Avenger::Characters
