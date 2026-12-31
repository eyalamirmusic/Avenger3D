#include "Film/Characters/Cast.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Performance/Keys.h"

// The two keyboard players at their instruments on a plain floor, playing the
// film's music. Between these film times they do what the footage shows, else
// they play what fits the music:
//
//   28.4 to 30.1 s     hands crossing, seated (shots 021 to 023)
//   84.2 to 86.3 s     a held chord, then hands off (066)
//   100 to 103 s       the left hand on the panel
//   159 to 162 s       standing, laughing, hammering chords (123)
//   169.3 to 172 s     standing, the left fist in the air (130)
//
// and at the workstation runs from 80 to 82 s (063), and on his knees from 160.8
// to 165 s (124).
namespace Avenger
{
namespace
{
using namespace Characters;
using namespace Performance;

constexpr auto seatedKeys = 0.85f;
constexpr auto standingKeys = 0.95f;
constexpr auto workstationKeys = 1.12f;
constexpr auto benchHeight = 0.48f;

void addRoom(StageBuilder& builder)
{
    builder.add("Ground",
                makeFloor(14.f, 12.f),
                builder.material(Materials::studioGrey(builder)));
    builder.spot({.name = "Key", .intensity = 85.f, .size = 0.5f},
                 {1.5f, 3.4f, 2.4f},
                 {0.f, 0.9f, -0.1f},
                 34.f,
                 52.f);
    builder.spot({.name = "Fill", .intensity = 34.f, .size = 0.6f, .castsShadows = false},
                 {-3.f, 2.6f, 1.2f},
                 {0.f, 0.9f, -0.1f},
                 40.f,
                 60.f);
    builder.setEnvironment({}, 0.5f);
}

bool isWithin(double time, double from, double to)
{
    return time >= from && time < to;
}

HandPart chords(float first, float last)
{
    return {.keys = {first, last}, .part = KeysPart::Chords};
}

HandPart strikesAt(float first, float last, std::vector<double> times)
{
    return {.keys = {first, last},
            .part = KeysPart::HeldChords,
            .strikes = std::move(times)};
}

KeysPlaying redPart(double time)
{
    auto how = KeysPlaying {};
    how.left.keys = {14.f, 20.f};
    how.right.keys = {24.f, 33.f};
    how.passages = {
        // The left hand jumps over the right one, and both wander down.
        {.from = 28.2,
         .to = 30.2,
         .left = strikesAt(19.f, 23.f, {28.3}),
         .right = strikesAt(25.f, 29.f, {28.3, 29.0})},
        {.from = 29.1, .to = 29.62, .left = strikesAt(30.f, 34.f, {29.28, 29.42})},
        {.from = 29.35, .to = 30.2, .right = strikesAt(23.f, 27.f, {29.57, 29.85})},
        {.from = 29.62, .to = 30.2, .left = strikesAt(28.f, 32.f, {29.71, 29.99})},
        {.from = 83.9,
         .to = 86.4,
         .left = strikesAt(16.f, 20.f, {84.27}),
         .right = strikesAt(24.f, 29.f, {84.27})}};
    how.handMoments = {
        {.side = Side::Left, .from = 85.22, .to = 86.4, .action = HandAction::Lap},
        {.side = Side::Right, .from = 85.27, .to = 86.4, .action = HandAction::Lap},
        {.side = Side::Left,
         .from = 100.0,
         .to = 103.0,
         .action = HandAction::Control,
         .control = "filter-dial",
         .ease = 0.4},
        {.side = Side::Left, .from = 169.4, .to = 172.0, .action = HandAction::Fist}};

    if (isWithin(time, 158.0, 163.0) || isWithin(time, 168.0, 175.0))
    {
        how.posture = KeysPosture::Standing;
        how.left = chords(23.f, 28.f);
        how.right = chords(30.f, 36.f);
        how.density = 1.5f;
        how.force = 1.3f;
        how.headbang = 0.55f;
        how.bend = 8.f;
        how.bodyMotion = 1.4f;
        // Laughing into the lens, and once over to his left with the hair flying.
        how.bodyMoments = {{.from = 157.0,
                            .to = 164.0,
                            .look = Vec3 {-0.55f, 1.4f, 1.3f},
                            .face = Expression::Laugh},
                           {.from = 159.75,
                            .to = 160.35,
                            .bend = 8.f,
                            .sideways = 14.f,
                            .ease = 0.25},
                           {.from = 168.0, .to = 176.0, .face = Expression::Stare}};
    }

    return how;
}

KeysPlaying workstationPart(double time)
{
    auto how = KeysPlaying {};
    how.left.keys = {16.f, 23.f};
    how.right.keys = {28.f, 38.f};
    how.posture = KeysPosture::Standing;
    how.variation = 1;
    how.passages = {{.from = 79.8,
                     .to = 82.2,
                     .left = HandPart {{20.f, 27.f}, KeysPart::Runs},
                     .right = HandPart {{30.f, 40.f}, KeysPart::Runs}}};
    how.bodyMoments = {
        {.from = 80.2, .to = 82.0, .face = Expression::Smile},
        {.from = 159.0, .to = 166.0, .face = Expression::Smile}};

    if (isWithin(time, 159.0, 166.0))
    {
        how.posture = KeysPosture::Kneeling;
        how.bend = -2.f;
        how.headbang = 0.4f;
    }

    return how;
}

class RedKeyboardPlayer final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        addRoom(builder);
        keyboard = Props::addRedKeyboard(builder, {.keyTopHeight = seatedKeys});
        player = addFigure(builder, castFigure(CastMember::Keys));
        bench = builder.add("Bench",
                            makeBox({0.62f, benchHeight, 0.34f}),
                            builder.material("BenchTop", {0.02f, 0.02f, 0.022f}, 0.5f),
                            at({0.f, 0.5f * benchHeight, -0.56f}));
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        auto how = redPart(filmTime);
        auto isStanding = how.posture == KeysPosture::Standing;
        auto lift = isStanding ? standingKeys - seatedKeys : 0.f;
        auto place = at({0.f, lift, 0.f});
        pose.place(keyboard.root, place);
        auto base = isStanding
                        ? standAt(player, {.position = {0.f, 0.f, -0.47f}, .options = {.stance = 0.34f}})
                        : seatAt(player, {.seat = {0.f, benchHeight, -0.54f}});

        if (isStanding)
            pose.hide(bench);

        applyFigurePose(
            pose, player, playKeys(player, keyboard, place, base, filmTime, how, pose));
    }

private:
    Props::RedKeyboardParts keyboard;
    FigureParts player;
    NodeHandle bench;
};

class WorkstationPlayer final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        addRoom(builder);
        keyboard = Props::addWorkstation(builder, {.keyTopHeight = workstationKeys});
        player = addFigure(builder, castFigure(CastMember::Jordan));
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        auto how = workstationPart(filmTime);
        auto base = how.posture == KeysPosture::Kneeling
                        ? poseAt({0.f, 0.f, -0.68f}, 0.f, kneel(player.body.skeleton))
                        : standAt(player, {.position = {0.f, 0.f, -0.5f}});
        applyFigurePose(
            pose, player, playKeys(player, keyboard, {}, base, filmTime, how, pose));
    }

private:
    Props::WorkstationParts keyboard;
    FigureParts player;
};

// In the takes' measure: +X to the treble, +Y up from the keys, +Z to the player.
Vec3 overKeys(float x, float y, float z, float height = seatedKeys)
{
    return {-x, height + y, -z};
}

CameraPose wide(double)
{
    return {.eye = {-1.5f, 1.65f, 2.2f}, .target = {0.f, 0.85f, -0.25f}, .fieldOfView = 38.f};
}

// The camera of keys/hands-high-front.
CameraPose handsFront(double)
{
    return {.eye = overKeys(0.48f, 0.431f, -0.033f),
            .target = overKeys(0.117f, -0.069f, 0.145f),
            .roll = -75.3f,
            .fieldOfView = 33.2f};
}

// The camera of keys/hands-top-down, a little wider.
CameraPose handsAbove(double)
{
    return {.eye = overKeys(0.094f, 0.601f, -0.365f),
            .target = overKeys(0.041f, -0.086f, 0.214f),
            .roll = -4.8f,
            .fieldOfView = 19.f};
}

// The camera of keys/treble-end-canted, level.
CameraPose trebleEnd(double)
{
    return {.eye = overKeys(0.88f, 0.42f, 0.05f),
            .target = overKeys(0.02f, 0.06f, 0.16f),
            .fieldOfView = 44.f};
}

// The camera of keys/sofa-front-standing.
CameraPose standingFront(double)
{
    return {.eye = overKeys(0.599f, 0.561f, -0.946f, standingKeys),
            .target = overKeys(0.316f, 0.298f, -0.133f, standingKeys),
            .roll = -13.1f,
            .fieldOfView = 43.4f};
}

CameraPose workstationProfile(double)
{
    return {.eye = {2.1f, 1.62f, 0.1f}, .target = {0.f, 1.18f, -0.2f}, .fieldOfView = 38.f};
}

CameraPose workstationAbove(double)
{
    return {.eye = {0.52f, 1.85f, 0.32f}, .target = {-0.06f, 1.12f, -0.08f}, .fieldOfView = 42.f};
}
} // namespace

AVENGER_STAGE("performance/keys", RedKeyboardPlayer)
AVENGER_STAGE("performance/keys-workstation", WorkstationPlayer)
AVENGER_TAKE("performance/keys-wide", "performance/keys", wide, Look {})
AVENGER_TAKE("performance/keys-hands-front", "performance/keys", handsFront, Look {})
AVENGER_TAKE("performance/keys-hands-above", "performance/keys", handsAbove, Look {})
AVENGER_TAKE("performance/keys-treble-end", "performance/keys", trebleEnd, Look {})
AVENGER_TAKE("performance/keys-standing-front", "performance/keys", standingFront, Look {})
AVENGER_TAKE("performance/keys-workstation-profile",
             "performance/keys-workstation",
             workstationProfile,
             Look {})
AVENGER_TAKE("performance/keys-workstation-above",
             "performance/keys-workstation",
             workstationAbove,
             Look {})
} // namespace Avenger
