#include "Film/Performance/TracedGuitar.h"

#include "Film/Performance/FrettingPosture.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Performance
{
using namespace Characters;
using Props::GuitarParts;

namespace
{
constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto perDegree = pi / 180.f;

float mixed(float a, float b, float amount)
{
    return std::lerp(a, b, amount);
}

Vec3 mixed(const Vec3& a, const Vec3& b, float amount)
{
    return a + (b - a) * amount;
}

float sizeOf(const Vec3& v)
{
    return std::sqrt(eacp::Maths::dot(v, v));
}

Vec3 placedIn(const TRS& place, const Vec3& point)
{
    return place.translation + place.rotation * point;
}

Vec3 takenOutOf(const TRS& place, const Vec3& point)
{
    return place.rotation.conjugate() * (point - place.translation);
}

// The rows on both sides of a time, and the eased way from one to the other.
template <typename Row>
struct Neighbours
{
    template <typename ValueOf>
    float value(const ValueOf& valueOf) const
    {
        return mixed(valueOf(*from), valueOf(*to), share);
    }

    const Row* from = nullptr;
    const Row* to = nullptr;
    float share = 0.f;
};

template <typename Row>
Neighbours<Row> neighboursOf(const std::vector<Row>& rows, double time)
{
    auto after = std::ranges::upper_bound(rows, time, {}, &Row::time);

    if (after == rows.begin())
        return {&rows.front(), &rows.front(), 0.f};

    if (after == rows.end())
        return {&rows.back(), &rows.back(), 0.f};

    auto before = after - 1;
    auto way = static_cast<float>((time - before->time) / (after->time - before->time));
    return {&*before, &*after, way * way * (3.f - 2.f * way)};
}

float hoverOf(FingerTouch touch)
{
    return touch == FingerTouch::Pressed ? 0.f : touch == FingerTouch::Hovering ? 0.005f : 0.01f;
}

struct OnBoard
{
    Vec3 point, normal;
};

// Trace strings count from the high E, the fingerboard's from the low one. Past
// the outer strings it goes on at their spacing.
OnBoard onBoard(const Props::Fretboard& neck, float string, float fret)
{
    auto across = 6.f - string;
    auto low = std::clamp(static_cast<int>(std::floor(across)), 0, 4);
    auto share = across - static_cast<float>(low);
    fret = std::clamp(fret, 1.f, static_cast<float>(neck.frets));
    return {mixed(neck.fretPoint(low, fret), neck.fretPoint(low + 1, fret), share),
            eacp::Maths::normalize(
                mixed(neck.normalAt(low, fret), neck.normalAt(low + 1, fret), share))};
}

// The palm and wrist, in the guitar's space.
struct HandPlace
{
    Vec3 wrist, fingers, palm;
};

// Where a hand is comfortable for these places on the strings. It goes along
// with the index and middle finger and only halfway across the neck; the numbers
// were fitted to the footage's knuckles together with the reach of the fingers.
HandPlace handPlaceAt(const GuitarTrace& trace, const GuitarParts& guitar, double time)
{
    constexpr auto weights = std::array {0.5f, 0.32f, 0.13f, 0.05f};
    auto middle = Vec3 {};

    for (std::size_t i = 0; i < 4; ++i)
        middle += tracedTouch(trace, guitar, time, i).point * weights[i];

    const auto& neck = guitar.fretboard;
    auto along = neighboursOf(trace.holds, time)
                     .value([](const TracedHold& hold) { return hold.alongNeck; });
    auto aside = middle.y - neck.origin.y;
    auto towardsBridge = mixed(27.f, 37.f, along) * perDegree;
    auto up = mixed(13.f, -3.f, along) * perDegree;
    auto roll = mixed(56.f, 28.f, along) * perDegree;

    return {.wrist = {middle.x + mixed(0.071f, 0.073f, along),
                      neck.origin.y + mixed(-0.091f, -0.055f, along) + 0.42f * aside,
                      neck.origin.z + mixed(-0.037f, -0.051f, along) + 0.14f * aside},
            .fingers = {-std::sin(towardsBridge) * std::cos(up),
                        std::sin(up),
                        std::cos(towardsBridge) * std::cos(up)},
            .palm = {0.f, std::cos(roll), -std::sin(roll)}};
}

// The arm is slower than the fingers: its place is the average over a moment.
TRS steadyHandPlace(const GuitarTrace& trace, const GuitarParts& guitar, double time)
{
    constexpr auto finest = 0.015f;
    auto reach = std::max(static_cast<int>(std::lround(trace.palmSteadiness / finest)), 1);
    auto step = static_cast<double>(trace.palmSteadiness) / reach;
    auto sum = HandPlace {};
    auto weights = 0.f;

    for (int i = -reach; i <= reach; ++i)
    {
        auto weight = 1.f + std::cos(pi * static_cast<float>(i) / static_cast<float>(reach + 1));
        auto place = handPlaceAt(trace, guitar, time + step * i);
        sum.wrist += place.wrist * weight;
        sum.fingers += place.fingers * weight;
        sum.palm += place.palm * weight;
        weights += weight;
    }

    return at(sum.wrist / weights, handTurn(sum.fingers, sum.palm));
}

std::array<TracedTouch, 4>
    touchesAt(const GuitarTrace& trace, const GuitarParts& guitar, double time)
{
    auto touches = std::array<TracedTouch, 4> {};

    for (std::size_t i = 0; i < 4; ++i)
        touches[i] = tracedTouch(trace, guitar, time, i);

    return touches;
}

// `over` is how far it shows over the neck's edge, if it does.
Vec3 thumbPlace(const GuitarTrace& trace,
                const Props::Fretboard& neck,
                double time,
                float over)
{
    auto placeOf = [&](const TracedHold& hold)
    {
        auto point = neck.thumbPoint(hold.thumbFret);

        if (hold.thumb == ThumbPlace::OverTheTop)
            point += Vec3 {0.f, neck.halfWidth(hold.thumbFret) + over, -0.002f};

        return point;
    };
    auto holds = neighboursOf(trace.holds, time);
    return mixed(placeOf(*holds.from), placeOf(*holds.to), holds.share);
}

// A finger that presses takes the ones beside it along.
Vec3 pulled(const std::array<TracedTouch, 4>& touches,
            const std::array<Vec3, 4>& relaxed,
            std::size_t finger)
{
    auto sum = Vec3 {};
    auto weights = 0.f;

    for (std::size_t i = 0; i < 4; ++i)
    {
        if (i == finger)
            continue;

        auto away = i > finger ? i - finger : finger - i;
        auto weight = touches[i].press * std::pow(0.4f, static_cast<float>(away - 1));
        sum += (touches[i].point - relaxed[i]) * weight;
        weights += weight;
    }

    return sum / std::max(weights, 1.f);
}

// Where a finger's tip goes from where the relaxed hand has it: all the way to
// its string to press, and else only as far as it takes to be just over the
// strings. Without its ball's radius.
Vec3 tipOnTheWay(const Props::Fretboard& neck, const TracedTouch& touch, Vec3 tip)
{
    constexpr auto lowest = 0.005f;
    constexpr auto highest = 0.013f;
    auto local = tip - neck.origin;
    auto inside = neck.halfWidthAt(local.x) - 0.004f;
    local.y = std::clamp(local.y, -inside, inside);
    auto board = neck.surfaceAt(local.y);
    local.z = std::clamp(local.z, board + lowest, board + highest);
    return mixed(neck.origin + local, touch.point, touch.press);
}

// What is comfortable now can be another hold than a moment ago. The hand goes
// from one to the other: this is the average over the moments around, which are
// always the same ones, so that each comes and goes gently.
FrettingPosture steadyPosture(const HandSkeleton& skeleton,
                              const GuitarTrace& trace,
                              const GuitarParts& guitar,
                              double time)
{
    auto reach = std::clamp(static_cast<double>(trace.palmSteadiness), 0.04, 0.07);
    auto grid = reach / 4.0;
    auto first = static_cast<long>(std::ceil((time - reach) / grid));
    auto last = static_cast<long>(std::floor((time + reach) / grid));
    auto wrist = Vec3 {}, fingers = Vec3 {}, palm = Vec3 {};
    auto pose = HandPose {};
    auto weights = 0.f;

    for (auto n = first; n <= last; ++n)
    {
        auto moment = grid * static_cast<double>(n);
        auto weight = 1.f + std::cos(pi * static_cast<float>((moment - time) / reach));

        if (weight <= 0.f)
            continue;

        auto place = steadyHandPlace(trace, guitar, moment);
        place.translation += trace.palmShift;
        auto found = frettingPosture(skeleton,
                                     guitar.fretboard,
                                     touchesAt(trace, guitar, moment),
                                     thumbPlace(trace, guitar.fretboard, moment, 0.012f),
                                     place);
        weights += weight;
        wrist += found.wrist.translation * weight;
        fingers += found.wrist.rotation * Vec3 {0.f, 0.f, weight};
        palm += found.wrist.rotation * Vec3 {0.f, -weight, 0.f};
        pose = blended(pose, found.pose, weight / weights);
    }

    return {at(wrist / weights, handTurn(fingers, palm)), pose};
}

// Fingers rolled in under the palm, more so towards the little one, the pick
// between the thumb's pad and the side of the index finger.
HandPose looseFist(const HandSkeleton& skeleton)
{
    auto pose = HandPose {};
    pose.fingers = {FingerPose {{58.f, 86.f, 36.f}, 0.f},
                    FingerPose {{60.f, 80.f, 48.f}, 0.f},
                    FingerPose {{61.f, 80.f, 50.f}, 0.f},
                    FingerPose {{59.f, 74.f, 46.f}, 0.f}};
    pose.thumb = {.opposition = 60.f, .spread = 30.f, .curl = {0.f, 8.f, 14.f}};
    pose.cup = 6.f;

    auto radius = skeleton.digits[1].radii[2];
    auto length = skeleton.digits[1].lengths[2];
    auto sign = skeleton.side == HandSide::Right ? 1.f : -1.f;
    auto on = [&](const Vec3& point)
    { return pointOnFinger(skeleton, pose, Finger::Index, 2, point); };
    auto side = on({1.f, 0.f, 0.f}) - on({});
    auto target = on({radius + 0.0008f, 0.f, 0.45f * length});
    return reachWith(skeleton, pose, Finger::Thumb, target, side * sign).pose;
}

// The pick in that fist, with only its tip out: the frame pickInHand() has, in
// wrist space.
TRS pickInFist(const HandSkeleton& skeleton, const HandPose& fist)
{
    constexpr auto hidden = 0.004f;
    auto on = [&](const Vec3& point)
    { return pointOnFinger(skeleton, fist, Finger::Index, 2, point); };
    auto side = eacp::Maths::normalize(on({1.f, 0.f, 0.f}) - on({}));
    auto between =
        on({skeleton.digits[1].radii[2] + 0.0004f, 0.f, 0.45f * skeleton.digits[1].lengths[2]});
    auto down = Vec3 {0.f, -1.f, 0.9f};
    auto tip = eacp::Maths::normalize(down - side * eacp::Maths::dot(down, side));

    // handTurn() has -Y out of the palm and +X across.
    return at(between - tip * hidden, handTurn(tip, eacp::Maths::cross(side, tip)));
}

// PickGrip::LevelHand, the pick's tip in the guitar's space.
TRS pickLevel(const FigureParts& player,
              FigurePose& pose,
              const GuitarParts& guitar,
              const TRS& guitarPlace,
              const Vec3& tip)
{
    constexpr auto pickLength = 0.018f;
    constexpr auto wristToTip = 0.15f;

    // The hand is this much straighter to the strings than a line from where the
    // forearm lies.
    constexpr auto straighter = 0.65f;
    const auto& rest = guitar.forearmRest;
    auto lean = straighter * std::atan2(tip.y - rest.y, tip.x - rest.x);
    auto along = Vec3 {std::cos(lean), std::sin(lean), 0.f};
    auto down = eacp::Maths::normalize(Vec3 {0.f, 0.f, -1.f} + along * 0.12f);
    auto frame = at(tip - down * pickLength, handTurn(down, along * -1.f));

    auto wrist = tip - along * wristToTip + Vec3 {0.f, 0.f, 0.04f};
    auto lying = rest + guitar.forearmNormal * 0.045f;
    auto inHand = pickInHand(player.right.skeleton);
    pose.right = pickHand(player.right.skeleton);
    holdAt(player,
           pose,
           Side::Right,
           combined(guitarPlace, frame),
           inHand,
           {.elbowHint = placedIn(guitarPlace, wrist + (lying - wrist) * 2.6f)});
    return heldIn(player, pose, Side::Right, inHand);
}
} // namespace

float tracedStroke(const GuitarTrace& trace, double time)
{
    constexpr auto longest = 0.07;
    auto after = std::ranges::upper_bound(trace.strokes, time, {}, &TracedStroke::time);
    auto hasBefore = after != trace.strokes.begin();
    auto hasAfter = after != trace.strokes.end();

    // Half of the way between two strokes belongs to each.
    auto reach = longest;

    if (hasBefore && hasAfter)
        reach = std::min(reach, 0.5 * (after->time - (after - 1)->time));

    auto swing = [&](double away)
    { return std::sin(0.5f * pi * static_cast<float>(std::min(away / reach, 1.0))); };

    auto leaving = hasBefore ? swing(time - (after - 1)->time) : 0.f;
    auto coming = hasAfter ? swing(after->time - time) : 0.f;

    if (hasBefore && (after - 1)->isDown)
        leaving = -leaving;

    if (hasAfter && !after->isDown)
        coming = -coming;

    if (!hasBefore || !hasAfter)
        return hasBefore ? leaving : coming;

    auto way = static_cast<float>((time - (after - 1)->time) / (after->time - (after - 1)->time));
    return mixed(leaving, coming, way * way * (3.f - 2.f * way));
}

TracedTouch tracedTouch(const GuitarTrace& trace,
                        const GuitarParts& guitar,
                        double time,
                        std::size_t finger)
{
    auto rows = neighboursOf(trace.frets, time);
    const auto& from = rows.from->fingers[finger];
    const auto& to = rows.to->fingers[finger];
    auto start = onBoard(guitar.fretboard, from.string, from.fret);
    auto end = onBoard(guitar.fretboard, to.string, to.fret);
    auto normal = eacp::Maths::normalize(mixed(start.normal, end.normal, rows.share));

    // On the way to another place it leaves the string, higher when it goes far.
    auto arch = std::min(0.3f * sizeOf(end.point - start.point), 0.008f)
                * std::sin(pi * rows.share);
    auto height = mixed(hoverOf(from.touch), hoverOf(to.touch), rows.share) + arch;
    auto pressOf = [](const TracedFinger& which)
    { return which.touch == FingerTouch::Pressed ? 1.f : 0.f; };

    return {.point = mixed(start.point, end.point, rows.share) + normal * height,
            .normal = normal,
            .press = mixed(pressOf(from), pressOf(to), rows.share)
                     * (1.f - std::min(arch / 0.008f, 1.f))};
}

Vec3 tracedPickTip(const GuitarTrace& trace,
                   const GuitarParts& guitar,
                   double time,
                   float stroke)
{
    auto rows = neighboursOf(trace.picks, time);
    auto across = 6.f - rows.value([](const TracedPick& pick) { return pick.string; });
    auto low = std::clamp(static_cast<int>(std::floor(across)), 0, 4);
    auto index = static_cast<std::size_t>(low);
    auto tip = mixed(guitar.pickPoints[index],
                     guitar.pickPoints[index + 1],
                     across - static_cast<float>(low));
    tip.x += mixed(-0.012f,
                   0.022f,
                   rows.value([](const TracedPick& pick) { return pick.towardsNeck; }));

    // Just into the string, and off it at a stroke's end.
    return tip + Vec3 {0.f, stroke * trace.stroke, -0.001f + 0.002f * std::abs(stroke)};
}

void fretTraced(const FigureParts& player,
                FigurePose& pose,
                const GuitarParts& guitar,
                const TRS& guitarPlace,
                const GuitarTrace& trace,
                double time)
{
    constexpr auto side = Side::Left;
    const auto& skeleton = player.hand(side).skeleton;
    const auto& neck = guitar.fretboard;
    auto posture = steadyPosture(skeleton, trace, guitar, time);
    auto touches = touchesAt(trace, guitar, time);

    // The whole hand helps out where a finger is too short for its string.
    for (int pass = 0; pass < 5; ++pass)
    {
        pose.hand(side) = posture.pose;
        holdAt(player,
               pose,
               side,
               combined(guitarPlace, posture.wrist),
               {},
               {.elbowHint = placedIn(guitarPlace, posture.wrist.translation + trace.elbow)});
        auto held = heldIn(player, pose, side);
        auto wrist = at(takenOutOf(guitarPlace, held.translation),
                        guitarPlace.rotation.conjugate() * held.rotation);

        auto relaxed = std::array<Vec3, 4> {};

        for (std::size_t i = 0; i < 4; ++i)
        {
            auto tip = fingertip(skeleton, posture.pose, static_cast<Finger>(i + 1));
            relaxed[i] = placedIn(wrist, tip.centre) - touches[i].normal * tip.radius;
        }

        for (std::size_t i = 0; i < 4; ++i)
        {
            auto finger = static_cast<Finger>(i + 1);
            const auto& normal = touches[i].normal;
            auto tip = fingertip(skeleton, posture.pose, finger);
            auto along = relaxed[i] + pulled(touches, relaxed, i);
            auto point = tipOnTheWay(neck, touches[i], along);
            auto press = touches[i].press;

            // One that floats does not stretch for its place, nor turn aside.
            const auto& digit = skeleton.digits[i + 1];
            auto knuckle =
                placedIn(wrist, pointOnFinger(skeleton, posture.pose, finger, 0, {}));
            auto way = point - knuckle;
            auto longest = 0.82f * (digit.lengths[0] + digit.lengths[1] + digit.lengths[2]);
            auto missing = std::max(1.f - longest / std::max(sizeOf(way), 1e-4f), 0.f);
            point = point - way * (missing * (1.f - press));

            auto edge = neck.origin.y + 0.003f - neck.halfWidthAt(point.x - neck.origin.x);
            point.y = mixed(std::max(point.y, edge), point.y, press);
            auto depthRaisedBy = [&](float lift)
            {
                bendFingerTo(player,
                             pose,
                             side,
                             finger,
                             placedIn(guitarPlace, point + normal * lift),
                             guitarPlace.rotation * normal);
                auto& spread = pose.hand(side).finger(finger).spread;
                auto easy = posture.pose.finger(finger).spread;

                // One that is curled up hardly moves its tip by turning aside: it
                // would turn far for very little, which the hand does instead.
                auto aside = mixed(5.f, 17.f, press);
                spread = std::clamp(spread, easy - aside, easy + aside);
                return depthInNeck(neck, skeleton, pose.hand(side), finger, wrist);
            };

            // One that floats goes over the neck's edge, not through it: it is
            // raised just as far as that takes.
            constexpr auto allowed = 0.003f;
            auto low = 0.f;
            auto high = 0.018f * (1.f - press);

            if (depthRaisedBy(low) > allowed)
            {
                for (int step = 0; step < 7; ++step)
                {
                    auto lift = 0.5f * (low + high);
                    (depthRaisedBy(lift) > allowed ? low : high) = lift;
                }

                depthRaisedBy(high);
            }

            auto reached = placedIn(wrist, fingertip(skeleton, pose.hand(side), finger).centre);
            auto miss = touches[i].point + normal * tip.radius - reached;
            posture.wrist.translation += miss * (0.6f * press);
        }
    }

    // Fingers that float make room for the ones beside them.
    auto& fingers = pose.hand(side);
    auto apartBy = std::array<float, 4> {};

    for (std::size_t i = 0; i + 1 < 4; ++i)
    {
        constexpr auto give = 0.004f;
        auto one = fingertip(skeleton, fingers, static_cast<Finger>(i + 1));
        auto next = fingertip(skeleton, fingers, static_cast<Finger>(i + 2));
        auto lacking =
            std::max(one.radius + next.radius - give - sizeOf(one.centre - next.centre), 0.f);
        auto free = 1.f - touches[i].press;
        auto nextFree = 1.f - touches[i + 1].press;
        auto share = lacking / std::max(free + nextFree, 1.f);
        apartBy[i] += free * share;
        apartBy[i + 1] -= nextFree * share;
    }

    for (std::size_t i = 0; i < 4; ++i)
        fingers.fingers[i].spread += apartBy[i] / (0.06f * skeleton.scale * perDegree);

    // The thumb goes behind the neck, as far back as its thickness takes.
    auto thumb = thumbPlace(trace, neck, time, 0.029f);
    auto start = pose.hand(side);
    auto held = heldIn(player, pose, side);
    auto wrist = at(takenOutOf(guitarPlace, held.translation),
                    guitarPlace.rotation.conjugate() * held.rotation);
    auto depthPutBackBy = [&](float back)
    {
        pose.hand(side) = start;
        bendFingerTo(player,
                     pose,
                     side,
                     Finger::Thumb,
                     placedIn(guitarPlace, thumb - Vec3 {0.f, 0.f, back}),
                     guitarPlace.rotation * Vec3 {0.f, 0.f, -1.f});
        return depthInNeck(neck, skeleton, pose.hand(side), Finger::Thumb, wrist);
    };

    constexpr auto allowed = 0.003f;
    auto near = 0.f;
    auto far = 0.03f;

    if (depthPutBackBy(near) <= allowed)
        return;

    for (int step = 0; step < 7; ++step)
    {
        auto back = 0.5f * (near + far);
        (depthPutBackBy(back) > allowed ? near : far) = back;
    }

    depthPutBackBy(far);
}

TRS pickTraced(const FigureParts& player,
               FigurePose& pose,
               const GuitarParts& guitar,
               const TRS& guitarPlace,
               const GuitarTrace& trace,
               double time,
               float stroke)
{
    if (trace.grip == PickGrip::LevelHand)
        return pickLevel(
            player, pose, guitar, guitarPlace, tracedPickTip(trace, guitar, time, stroke));

    constexpr auto toTip = Vec3 {0.f, 0.f, 0.018f};

    // Rolled over the thumb, so that the back of the hand and the row of loose
    // fingers face out of the guitar.
    constexpr auto rolledOver = -45.f;
    const auto& skeleton = player.right.skeleton;
    auto fist = looseFist(skeleton);
    auto pickInWrist = pickInFist(skeleton, fist);
    auto open = neighboursOf(trace.picks, time)
                    .value([](const TracedPick& pick) { return pick.open; });
    auto turn = eacp::Maths::slerp(handTurn({0.5f, -0.85f, -0.15f}, {0.35f, 0.2f, -0.9f}),
                                   handTurn({0.05f, -0.98f, -0.15f}, {0.8f, 0.05f, -0.6f}),
                                   open)
                * turnZ(rolledOver);
    auto tip = tracedPickTip(trace, guitar, time, stroke);
    auto wrist = at(tip - turn * placedIn(pickInWrist, toTip), turn);

    // The forearm lies on the guitar's edge.
    auto lying = guitar.forearmRest + guitar.forearmNormal * 0.045f;
    auto hint = wrist.translation + (lying - wrist.translation) * 2.6f;
    pose.right = fist;
    holdAt(player,
           pose,
           Side::Right,
           combined(guitarPlace, wrist),
           {},
           {.elbowHint = placedIn(guitarPlace, hint)});
    return heldIn(player, pose, Side::Right, pickInWrist);
}
} // namespace Avenger::Performance
