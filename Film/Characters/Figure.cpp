#include "Film/Characters/Figure.h"

#include "Film/Characters/Nape.h"
#include "Film/Characters/NeckFold.h"
#include "Film/Characters/WristSkin.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
constexpr auto toDegrees = 180.f / std::numbers::pi_v<float>;
constexpr auto sides = std::array {Side::Left, Side::Right};

int indexOf(Side side)
{
    return side == Side::Left ? 0 : 1;
}

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

TRS inverseOf(const TRS& placement)
{
    auto back = placement.rotation.conjugate();
    auto scale = 1.f / placement.scale.x;
    return at((back * placement.translation) * -scale, back, scale);
}

Vec3 pointIn(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * (point * placement.scale);
}

TRS jointOf(const FigureParts& figure, const FigurePose& pose, Joint joint)
{
    auto placements = placementsOf(figure.body.skeleton, pose.body);
    return combined(pose.place, placements[Characters::indexOf(joint)]);
}

TRS wristOf(const FigureParts& figure, const FigurePose& pose, Side side)
{
    return jointOf(figure, pose, on(side, Joint::LeftHand));
}

// The hand's own bend, between the body's wrist and all that it holds.
TRS handOnWrist(const FigurePose& pose, Side side)
{
    auto handSide = side == Side::Left ? HandSide::Left : HandSide::Right;
    return at({}, handRotations(handSide, pose.hand(side)).wrist);
}

// From the ankle, for the left foot, without the figure's scale.
constexpr auto ballOfFoot = Vec3 {-0.006f, 0.f, 0.125f};

void putFoot(const FigureParts& figure,
             FigurePose& pose,
             Side side,
             const FootPlace& foot,
             const std::optional<Vec3>& kneeHint)
{
    const auto& skeleton = figure.body.skeleton;
    auto sign = signOf(side);
    auto turn = turnY(sign * foot.toesOut) * turnX(foot.heelUp);
    auto ball = ballOfFoot * skeleton.scale;
    ball.x *= sign;

    auto target = LegTarget {};
    target.position = pointIn(inverseOf(pose.place), foot.position) - turn * ball;
    target.rotation = turn;
    target.kneeHint = kneeHint;
    placeFoot(skeleton, pose.body, side, target);
}

// Sinks until both legs are long enough.
void bringHipsWithinReach(const FigureParts& figure,
                          FigurePose& pose,
                          const std::optional<FootPlace> (&feet)[2])
{
    const auto& skeleton = figure.body.skeleton;
    auto placements = placementsOf(skeleton, pose.body);
    auto leg = 0.985f * (skeleton.thigh + skeleton.shin);
    auto sink = 0.f;

    for (auto side: sides)
        if (const auto& foot = feet[indexOf(side)])
        {
            auto hip = placements[Characters::indexOf(on(side, Joint::LeftThigh))].translation;
            auto ball = pointIn(inverseOf(pose.place), foot->position);
            auto along = turnY(signOf(side) * foot->toesOut)
                         * Vec3 {0.f, 0.f, ballOfFoot.z * skeleton.scale};
            auto ankle = ball - along + Vec3 {0.f, skeleton.ankleHeight, 0.f};
            auto far = std::hypot(hip.x - ankle.x, hip.z - ankle.z);
            auto tall = std::sqrt(std::max(leg * leg - far * far, 0.09f * leg * leg));
            sink = std::max(sink, hip.y - ankle.y - tall);
        }

    pose.body.pelvis.y -= sink;
}

// What is left of the fingers' direction once the palm has its own; it turns
// steadily to upwards where the palm faces the same way.
Vec3 fingersFor(const FigurePose& pose, const Vec3& palm, const ArmOptions& options)
{
    auto forwards = pose.place.rotation * Vec3 {0.f, 0.f, 1.f};
    auto wanted = options.fingers ? normalize(*options.fingers) : forwards;
    auto alike = smoothStep(0.7f, 0.95f, std::abs(dot(wanted, palm)));

    if (alike > 0.f)
    {
        auto up = pose.place.rotation * Vec3 {0.f, 1.f, 0.f};
        auto other = std::abs(dot(up, palm)) < 0.75f ? up : forwards;
        wanted = wanted * (1.f - alike) + other * alike;
    }

    return normalize(wanted - palm * dot(wanted, palm));
}

ArmTarget armTarget(const FigurePose& pose, const TRS& wrist, const ArmOptions& options)
{
    auto toRoot = inverseOf(pose.place);
    auto local = combined(toRoot, wrist);
    auto target = ArmTarget {};
    target.position = local.translation;
    target.rotation = local.rotation;
    target.elbowRaise = options.elbowRaise;
    target.collar = options.collar;

    if (options.elbowHint)
        target.elbowHint = pointIn(toRoot, *options.elbowHint);

    return target;
}

Fingertip placed(const Fingertip& tip, const TRS& wrist)
{
    return {.position = pointIn(wrist, tip.position),
            .normal = wrist.rotation * tip.normal,
            .centre = pointIn(wrist, tip.centre),
            .radius = tip.radius};
}

void addWrist(StageBuilder& builder, const FigureParts& figure, Side side)
{
    auto name = std::string {side == Side::Left ? "Left" : "Right"};
    const auto& hand = side == Side::Left ? figure.left : figure.right;
    const auto& nodes = builder.getModel().nodes;
    auto twist = figure.body.joint(on(side, Joint::LeftForearmTwist));

    for (auto child: nodes[twist.index].children)
        if (nodes[child].name == name + "LowerForearmSkin")
        {
            addWristSkin(builder,
                         name + "Wrist",
                         {.lowerForearm = NodeHandle {child},
                          .palm = hand.root,
                          .wrist = figure.body.skeleton.bindOf(on(side, Joint::LeftHand)),
                          .scale = hand.skeleton.scale});
            return;
        }
}
} // namespace

TRS combined(const TRS& parent, const TRS& child)
{
    auto result = TRS {};
    result.translation = pointIn(parent, child.translation);
    result.rotation = parent.rotation * child.rotation;
    result.scale = parent.scale * child.scale;
    return result;
}

FigureParts addFigure(StageBuilder& builder, const FigureOptions& options)
{
    auto parts = FigureParts {};

    auto body = BodyOptions {};
    body.shape = options.shape;
    body.skin = options.head.skinTone;
    body.skinShine = options.head.skinShine;
    body.wristSize = options.handSize;
    body.hasPlaceholders = false;
    body.placement = options.placement;
    body.parent = options.parent;

    for (int i = 0; i < options.outfits.size(); ++i)
        if (i == 0)
            body.outfit = options.outfits[i];
        else
            body.moreOutfits.add(options.outfits[i]);

    parts.body = addBody(builder, body);
    parts.root = parts.body.root;
    parts.placement = options.placement;

    const auto& skeleton = parts.body.skeleton;
    auto s = skeleton.scale;

    auto head = options.head;
    auto held = skeleton.bindOf(Joint::Neck).translation
                + skeleton.bindOf(Joint::Head).translation;
    head.collar =
        builder.group("Collar", at(held, {}, s), parts.body.joint(Joint::Chest));
    parts.headInNeck = at({}, {}, s);
    parts.head = addHead(builder, head, parts.headInNeck, parts.body.neckTop);
    parts.neckFold = addNeckFold(builder,
                                 {.head = options.head, .skinShine = body.skinShine},
                                 skeleton,
                                 parts.body.joint(Joint::Neck));

    if (options.head.strongNeck)
        parts.nape = addNape(
            builder,
            {.head = options.head, .outfit = body.outfit, .skinShine = body.skinShine},
            skeleton,
            parts.body.joints);

    auto hand = HandOptions {};
    hand.size = 0.19f * s * options.handSize;
    hand.thickness = options.fingerThickness;
    hand.boniness = options.handBoniness;
    hand.veins = options.handVeins;
    hand.tone = options.head.skinTone;
    hand.side = HandSide::Left;
    parts.left = addHand(builder, hand, parts.body.wrists.left);
    hand.side = HandSide::Right;
    parts.right = addHand(builder, hand, parts.body.wrists.right);

    for (auto side: sides)
        addWrist(builder, parts, side);

    const auto& model = builder.getModel();
    auto placeOf = [&](NodeHandle node)
    { return model.nodes[node.index].local.translation; };
    parts.mouth = placeOf(parts.head.mouthAnchor);
    parts.eyes[0] = placeOf(parts.head.eyes[0]);
    parts.eyes[1] = placeOf(parts.head.eyes[1]);
    parts.shoulderTop = placeOf(parts.body.shoulderTops.left);
    return parts;
}

void applyFigurePose(StagePose& stage, const FigureParts& figure, const FigurePose& pose)
{
    stage.place(figure.root, pose.place);
    applyPose(stage, figure.body, pose.body);
    applyFacePose(stage, figure.head, pose.face);
    applyNeckFold(stage, figure.neckFold, pose.body[Joint::Head], pose.face.jawOpen);

    if (figure.nape.isValid())
        applyNape(stage, figure.nape, pose.body[Joint::Head]);

    applyHandPose(stage, figure.left, pose.left);
    applyHandPose(stage, figure.right, pose.right);
    showOutfit(stage, figure, pose.outfit);
    showAccessories(stage, figure, pose.accessories);
}

void showOutfit(StagePose& stage, const FigureParts& figure, int index)
{
    showOutfit(stage, figure.body, index);
}

void showAccessories(StagePose& stage, const FigureParts& figure, int index)
{
    showAccessories(stage, figure.head, index);
}

FigurePose blend(const FigurePose& from, const FigurePose& to, float amount)
{
    const auto& nearest = amount < 0.5f ? from : to;
    auto result = FigurePose {};
    result.place = at(from.place.translation
                          + (to.place.translation - from.place.translation) * amount,
                      slerp(from.place.rotation, to.place.rotation, amount));
    result.body = blend(from.body, to.body, amount);
    result.face = blend(from.face, to.face, amount);
    result.left = blended(from.left, to.left, amount);
    result.right = blended(from.right, to.right, amount);
    result.outfit = nearest.outfit;
    result.accessories = nearest.accessories;
    return result;
}

FigurePose poseAt(const Vec3& position, float facing, const Pose& body)
{
    auto pose = FigurePose {};
    pose.place = at(position, turnY(facing));
    pose.body = body;
    return pose;
}

FigurePose standAt(const FigureParts& figure, const StandPlace& place)
{
    auto pose = poseAt(place.position,
                       place.facing,
                       stand(figure.body.skeleton, place.options));
    const std::optional<FootPlace> feet[] = {place.leftFoot, place.rightFoot};
    bringHipsWithinReach(figure, pose, feet);

    for (auto side: sides)
        if (const auto& foot = feet[indexOf(side)])
            putFoot(figure, pose, side, *foot, {});
        else if (place.leftFoot || place.rightFoot)
            placeFoot(figure.body.skeleton,
                      pose.body,
                      side,
                      {.position = {signOf(side) * 0.5f * place.options.stance, 0.f, 0.f},
                       .rotation = turnY(signOf(side) * place.options.toesOut)});

    leanTorso(pose.body, place.lean);
    return pose;
}

FigurePose seatAt(const FigureParts& figure, const SeatPlace& place)
{
    auto height = place.seat.y - place.floorHeight;
    auto pose = poseAt({place.seat.x, place.floorHeight, place.seat.z},
                       place.facing,
                       sit(figure.body.skeleton,
                           {.seatHeight = height,
                            .feetForward = place.feetForward,
                            .kneesApart = place.kneesApart,
                            .lean = place.lean}));
    const std::optional<FootPlace> feet[] = {place.leftFoot, place.rightFoot};

    for (auto side: sides)
        if (const auto& foot = feet[indexOf(side)])
        {
            auto across = pointIn(inverseOf(pose.place), foot->position).x;
            putFoot(figure,
                    pose,
                    side,
                    *foot,
                    Vec3 {1.1f * across, height + 0.6f, 0.6f});
        }

    return pose;
}

void lookAt(const FigureParts& figure,
            FigurePose& pose,
            const Vec3& point,
            const LookOptions& options)
{
    aimAtPoint(figure.body.skeleton,
               pose.body,
               pointIn(inverseOf(pose.place), point),
               {.chest = options.chest, .head = options.head});

    auto head = combined(jointOf(figure, pose, Joint::Head), figure.headInNeck);
    auto between = (figure.eyes[0] + figure.eyes[1]) * 0.5f;
    auto to = pointIn(inverseOf(head), point) - between;
    auto far = length(to);

    if (far < 1e-4f)
        return;

    // Not decided to which side once the point is beside the head.
    to = to / far;
    auto ahead = smoothStep(-0.1f, 0.35f, to.z);
    auto deep = std::max(to.z, 0.05f);
    pose.face.gaze = {
        std::clamp(std::atan2(to.x, deep) * toDegrees, -30.f, 30.f) * ahead,
        std::clamp(std::atan2(to.y, std::hypot(to.x, deep)) * toDegrees, -20.f, 20.f)
            * ahead};
}

float touchWith(const FigureParts& figure,
                FigurePose& pose,
                Side side,
                Finger finger,
                const Vec3& point,
                const Vec3& palm,
                const ArmOptions& options)
{
    auto facing = normalize(palm);
    auto turn = handTurn(fingersFor(pose, facing, options), facing);
    auto tip = fingertip(figure.hand(side).skeleton, pose.hand(side), finger);
    auto centre = point - facing * tip.radius;
    auto target = armTarget(pose, at(centre - turn * tip.centre, turn), options);

    // Whatever the wrist cannot turn, the fingertip still gets there.
    target.position = pointIn(inverseOf(pose.place), centre);
    target.grip = tip.centre;
    reachWrist(figure.body.skeleton, pose.body, side, target);
    return length(fingertipOf(figure, pose, side, finger).centre - centre);
}

float bendFingerTo(const FigureParts& figure,
                   FigurePose& pose,
                   Side side,
                   Finger finger,
                   const Vec3& point,
                   const Vec3& normal)
{
    auto wrist = wristOf(figure, pose, side);
    auto toWrist = inverseOf(wrist);
    auto reached = reachWith(figure.hand(side).skeleton,
                             pose.hand(side),
                             finger,
                             pointIn(toWrist, point),
                             toWrist.rotation * normalize(normal));
    pose.hand(side) = reached.pose;
    return reached.miss;
}

float holdAt(const FigureParts& figure,
             FigurePose& pose,
             Side side,
             const TRS& object,
             const TRS& objectInHand,
             const ArmOptions& options)
{
    auto wrist = wristHolding(object, combined(handOnWrist(pose, side), objectInHand));
    reachWrist(figure.body.skeleton, pose.body, side, armTarget(pose, wrist, options));
    return length(heldIn(figure, pose, side, objectInHand).translation
                  - object.translation);
}

TRS heldIn(const FigureParts& figure,
           const FigurePose& pose,
           Side side,
           const TRS& objectInHand)
{
    return combined(combined(wristOf(figure, pose, side), handOnWrist(pose, side)),
                    objectInHand);
}

Fingertip fingertipOf(const FigureParts& figure,
                      const FigurePose& pose,
                      Side side,
                      Finger finger)
{
    return placed(fingertip(figure.hand(side).skeleton, pose.hand(side), finger),
                  wristOf(figure, pose, side));
}

FigurePoints pointsOf(const FigureParts& figure, const FigurePose& pose)
{
    const auto& skeleton = figure.body.skeleton;
    auto joints = placementsOf(skeleton, pose.body);
    auto placeOf = [&](Joint joint)
    { return combined(pose.place, joints[Characters::indexOf(joint)]); };

    auto points = FigurePoints {};
    auto head = combined(placeOf(Joint::Head), figure.headInNeck);
    points.mouth = at(pointIn(head, figure.mouth), head.rotation);
    points.lap =
        combined(placeOf(Joint::Pelvis), lapPlacement(skeleton, pose.body));

    for (auto side: sides)
    {
        auto i = indexOf(side);
        auto sign = signOf(side);
        auto shoulder = figure.shoulderTop;
        shoulder.x *= sign;
        auto ball = ballOfFoot * skeleton.scale;
        ball.x *= sign;
        ball.y = -skeleton.ankleHeight;

        points.eyes[i] = pointIn(head, figure.eyes[i]);
        points.shoulderTops[i] =
            pointIn(placeOf(on(side, Joint::LeftCollar)), shoulder);
        auto foot = placeOf(on(side, Joint::LeftFoot));
        points.soles[i] = at(pointIn(foot, ball), foot.rotation);
    }

    return points;
}
} // namespace Avenger::Characters
