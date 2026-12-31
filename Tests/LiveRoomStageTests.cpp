#include "Film/Core/Take.h"
#include "Film/Kit/Shapes/MeshOps.h"
#include "Film/Stages/LiveRoomCast.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <set>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto everyUse = std::array {LiveRoomUse::Drums,
                                      LiveRoomUse::Guitar,
                                      LiveRoomUse::Vocal,
                                      LiveRoomUse::VocalBacklit};

const BuiltStage& builtStage()
{
    return *findStage(liveRoomStageId);
}

StageFrame frameWith(const Blocking& blocking)
{
    return builtStage().frameAt(10.0, blocking);
}

Vec3 placeOf(const StageFrame& frame, NodeHandle node)
{
    return transformPoint(frame.pose.worldMatrixOf(node.index), Vec3 {});
}

// Hidden things are far below the floor.
bool isShown(const StageFrame& frame, NodeHandle node)
{
    return placeOf(frame, node).y > -1.f;
}

bool isBelow(const EACPModels::Model& model, int node, int ancestor)
{
    while (node >= 0 && node != ancestor)
        node = model.nodes[node].parent;

    return node == ancestor;
}

std::array<NodeHandle, 4> lightSets()
{
    const auto& lights = liveRoomStage().room.lights;
    return {lights.drums, lights.guitar, lights.vocal, lights.vocalBacklit};
}

std::array<MicrophoneRig, 8> rigs()
{
    const auto& all = liveRoomStage().microphones;
    return {all.silverSlung,
            all.silverUpright,
            all.silverHanging,
            all.silverEndOn,
            all.darkUpright,
            all.darkTilted,
            all.darkLevel,
            all.pencil};
}

auto liveStageBuilds = test("LiveRoomStage/buildsAndRegisters") = []
{
    auto before = std::chrono::steady_clock::now();
    const auto* stage = findStage("live-room");
    auto seconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - before).count();
    check(stage != nullptr);
    check(!stage->getModel().meshes.empty());

    auto drawn = 0;
    auto stored = 0;

    for (const auto& node: stage->getModel().nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: stage->getModel().meshes[node.meshIndex].primitives)
                drawn += Shapes::triangleCount(primitive);

    for (const auto& mesh: stage->getModel().meshes)
        for (const auto& primitive: mesh.primitives)
            stored += Shapes::triangleCount(primitive);

    std::cout << "live-room: " << drawn << " triangles, " << stored << " stored, "
              << stage->getModel().meshes.size() << " meshes, "
              << stage->getModel().images.size() << " images, built in " << seconds
              << " s\n";

    // Of which 800,000 are the three people, all their outfits counted.
    check(drawn < 3'400'000);
};

auto liveHandlesAreValid = test("LiveRoomStage/allHandlesAreValid") = []
{
    const auto& stage = liveRoomStage();
    const auto& held = stage.held;

    for (auto node: {stage.room.root,
                     stage.drums,
                     stage.drumKit.root,
                     stage.drumKit.snareMicrophoneStand,
                     stage.amplifierCorner,
                     stage.amplifier.root,
                     stage.amplifierMicrophone,
                     stage.musicStand.root,
                     stage.musicStand.rest,
                     stage.banner,
                     stage.picture,
                     stage.singerLight,
                     held.guitarHold,
                     held.guitar.root,
                     held.strap,
                     held.pick,
                     held.rightStickHold,
                     held.leftStickHold,
                     held.sticks.right.root,
                     held.sticks.left.root})
        check(node.isValid());

    for (auto set: lightSets())
        check(set.isValid());

    for (const auto& tablet: stage.tablets)
        check(tablet.root.isValid());

    for (const auto& rig: rigs())
    {
        check(rig.root.isValid());
        check(rig.parts.microphone.capsule.isValid());
        check(rig.parts.stand.root.isValid());
        check(rig.parts.popFilter.root.isValid());        check(rig.parts.cable.isValid());
    }
};

auto oneLightSet = test("LiveRoomStage/eachUseSwitchesOneLightSetOn") = []
{
    const auto& stage = liveRoomStage();
    const auto& model = builtStage().getModel();
    auto sets = lightSets();

    for (std::size_t i = 0; i < everyUse.size(); ++i)
    {
        // After another use, as when a take overrules the stage's own pose.
        auto frame = frameWith(
            [&](double, StagePose& pose)
            {
                useLiveRoom(pose, stage, everyUse[(i + 1) % everyUse.size()]);
                useLiveRoom(pose, stage, everyUse[i]);
            });
        auto on = std::array<int, 4> {};

        for (const auto& light: frame.lighting.lights)
            for (std::size_t set = 0; set < sets.size(); ++set)
                if (isBelow(model, light.node, sets[set].index))
                    ++on[set];

        for (std::size_t set = 0; set < sets.size(); ++set)
            check(on[set] == (set == i ? 3 : 0));
    }
};

auto shadowsFit = test("LiveRoomStage/lightsFitTheShadowSlots") = []
{
    const auto& stage = liveRoomStage();

    for (auto use: everyUse)
    {
        auto frame = frameWith(
            [&](double, StagePose& pose)
            {
                useLiveRoom(pose, stage, use);
                lightSinger(pose, stage, {4.6f, 1.5f, -3.4f}, {1.f, 0.f, 0.f});
            });
        auto suns = 0, spots = 0, points = 0;

        for (const auto& [node, light]: frame.lighting.lights)
        {
            if (!light.castsShadows)
                continue;

            suns += light.type == EACPModels::LightType::Directional ? 1 : 0;
            spots += light.type == EACPModels::LightType::Spot ? 1 : 0;
            points += light.type == EACPModels::LightType::Point ? 1 : 0;
        }

        check(suns <= 1);
        check(spots >= 2 && spots <= 4);
        check(points <= 1);
    }
};

auto thingsAreHidden = test("LiveRoomStage/heldAndMovableThingsAreHiddenByDefault") = []
{
    const auto& stage = liveRoomStage();
    auto frame = frameWith({});

    for (auto node: {stage.held.guitar.root,
                     stage.held.strap,
                     stage.held.pick,
                     stage.held.sticks.right.root,
                     stage.held.sticks.left.root,
                     stage.musicStand.root,
                     stage.drumKit.root,
                     stage.amplifier.root})
        check(!isShown(frame, node));

    for (const auto& tablet: stage.tablets)
        check(!isShown(frame, tablet.root));

    for (const auto& rig: rigs())
        check(!isShown(frame, rig.root));
};

auto usesShowWhatTheyNeed = test("LiveRoomStage/usesShowKitAndAmplifier") = []
{
    const auto& stage = liveRoomStage();
    auto shows = [&](LiveRoomUse use, NodeHandle node)
    {
        auto frame = frameWith([&](double, StagePose& pose)
                               { useLiveRoom(pose, stage, use); });
        return isShown(frame, node);
    };

    check(shows(LiveRoomUse::Drums, stage.drumKit.root));
    check(!shows(LiveRoomUse::Guitar, stage.drumKit.root));
    check(!shows(LiveRoomUse::Vocal, stage.drumKit.root));
    check(shows(LiveRoomUse::Guitar, stage.amplifier.root));
    check(shows(LiveRoomUse::Guitar, stage.amplifierMicrophone));
    check(!shows(LiveRoomUse::Drums, stage.amplifierMicrophone));
    check(!shows(LiveRoomUse::VocalBacklit, stage.amplifier.root));
};

auto rigsFollowTheMouth = test("LiveRoomStage/microphonesStandAtTheGivenDistance") = []
{
    for (const auto& rig: rigs())
        for (auto spot: {MicrophoneSpot {{4.6f, 1.5f, -3.4f}, {1.f, 0.f, 0.f}, 0.14f},
                         MicrophoneSpot {{4.9f, 1.62f, -2.2f}, {0.f, 0.f, -2.f}, 0.1f},
                         MicrophoneSpot {{5.6f, 1.4f, -3.9f}, {-1.f, -0.3f, 0.5f}, 0.2f}})
        {
            auto frame = frameWith([&](double, StagePose& pose)
                                   { placeMicrophone(pose, rig, spot); });
            const auto& parts = rig.parts;
            auto capsule = placeOf(frame, parts.microphone.capsule);
            auto away = spot.distance + parts.microphone.capsuleDepth;
            auto expected = spot.mouth + normalize(spot.facing) * away;
            check(length(capsule - expected) < 2e-3f);

            // Turned towards the lips, but for the one that points its end at
            // them; held by its boom, on the floor.
            auto ahead = transformPoint(frame.pose.worldMatrixOf(parts.microphone.capsule.index),
                                        Vec3 {0.f, 0.f, 0.05f});

            if (parts.capsuleAxis.z < -0.9f)
                check(length(ahead - spot.mouth) < length(capsule - spot.mouth) - 0.04f);

            check(length(placeOf(frame, parts.stand.tip)
                         - placeOf(frame, parts.microphone.root))
                  < 2e-3f);
            check(std::abs(placeOf(frame, parts.stand.root).y) < 1e-3f);
        }
};

auto filterKeepsItsGap = test("LiveRoomStage/popFilterStandsAtTheGivenGap") = []
{
    const auto& rig = liveRoomStage().microphones.silverUpright;
    auto spot = MicrophoneSpot {{4.6f, 1.5f, -3.4f}, {1.f, 0.f, 0.f}, 0.16f};

    for (auto gap: {0.07f, 0.04f})
    {
        spot.filterGap = gap;
        auto frame =
            frameWith([&](double, StagePose& pose) { placeMicrophone(pose, rig, spot); });
        auto gauze = placeOf(frame, rig.parts.popFilter.ring);
        auto expected = spot.mouth + spot.facing * (spot.distance - gap);
        check(length(gauze - expected) < 2e-3f);
    }
};

auto kitStandsWhereTheBibleHasIt =test("LiveRoomStage/snareStandsAtItsAnchor") = []
{
    const auto& stage = liveRoomStage();
    auto frame = frameWith([&](double, StagePose& pose)
                           { useLiveRoom(pose, stage, LiveRoomUse::Drums); });
    auto snare = placeOf(frame, stage.drumKit[Props::Drum::Snare].root);
    auto anchor = stage.room.anchors.drumKit.position;
    check(std::hypot(snare.x - anchor.x, snare.z - anchor.z) < 0.02f);

    const auto& seat = stage.drumKit.seat;
    check(length(placeOf(frame, seat.node) - fromDrumKit(seat.point)) < 1e-3f);
};

// ------------------------------------------------------------------ the people

using Characters::CastMember;
using Characters::FigureParts;
using Characters::Side;

std::array<const FigureParts*, 3> people()
{
    const auto& all = liveRoomStage().performers;
    return {&all.drummer, &all.singer, &all.guitarist};
}

// Nobody but this one, in this outfit and no other.
void checkOnly(const StageFrame& frame, const FigureParts& figure, int outfit)
{
    for (const auto* person: people())
        check(isShown(frame, person->root) == (person == &figure));

    // Parts that two outfits share are in both lists.
    const auto& outfits = figure.body.outfits;
    auto worn = std::set<int> {};

    for (auto node: outfits[outfit])
    {
        worn.insert(node.index);
        check(isShown(frame, node));
    }

    for (const auto& other: outfits)
        for (auto node: other)
            check(isShown(frame, node) == worn.contains(node.index));
}

StageFrame drumsWith(const std::function<void(StagePose&)>& cast)
{
    return frameWith(
        [&](double, StagePose& pose)
        {
            useLiveRoom(pose, liveRoomStage(), LiveRoomUse::Drums);
            cast(pose);
        });
}

auto peopleAreHidden = test("LiveRoomStage/peopleExistAndAreHidden") = []
{
    for (const auto* person: people())
        check(person->root.isValid());

    for (auto use: everyUse)
    {
        auto frame = frameWith([&](double, StagePose& pose)
                               { useLiveRoom(pose, liveRoomStage(), use); });

        for (const auto* person: people())
            check(!isShown(frame, person->root));
    }
};

auto drummerSits = test("LiveRoomStage/drummerSitsAtTheKit") = []
{
    const auto& stage = liveRoomStage();
    const auto& figure = stage.performers.drummer;

    for (const auto& outfit: outfitsOf(CastMember::Drummer))
    {
        auto drummer = Characters::FigurePose {};
        auto frame = drumsWith(
            [&](StagePose& pose)
            { drummer = seatDrummer(pose, stage, {.outfit = outfit.id}); });
        checkOnly(frame, figure, outfit.index);

        auto seat = placeOf(frame, stage.drumKit.seat.node);
        check(length(placeOf(frame, figure.body.seat) - seat) < 0.03f);

        // Each foot's ball on its pedal, each stick's tip where it says.
        auto soles = pointsOf(figure, drummer).soles;
        auto left = placeOf(frame, stage.drumKit.leftFootOnHiHat.node);
        auto right = placeOf(frame, stage.drumKit.rightFoot.node);
        check(length(soles[0].translation - left) < 0.012f);
        check(length(soles[1].translation - right) < 0.012f);

        const auto& sticks = stage.held.sticks;
        check(length(placeOf(frame, sticks.right.tip)
                     - stickTip(stage, drummer, Side::Right))
              < 1e-3f);
        check(length(placeOf(frame, sticks.left.tip) - stickTip(stage, drummer, Side::Left))
              < 1e-3f);

        auto snare = fromDrumKit(stage.drumKit[Props::Drum::Snare].head.point);
        auto over = stickTip(stage, drummer, Side::Right) - snare;
        check(std::hypot(over.x, over.z) < 0.06f);
        check(over.y > 0.02f && over.y < 0.06f);
    }
};

auto drummerReaches = test("LiveRoomStage/drummerReachesTheKit") = []
{
    using Props::Cymbal;
    using Props::Drum;
    const auto& stage = liveRoomStage();
    const auto& kit = stage.drumKit;

    struct Goal
    {
        const char* name;
        Vec3 point;
        bool isLeftToo;
    };

    auto goals = {Goal {"snare", kit[Drum::Snare].head.point, true},
                  Goal {"snare rim", kit[Drum::Snare].rim.point, true},
                  Goal {"tom 1", kit[Drum::RackTom1].head.point, true},
                  Goal {"tom 2", kit[Drum::RackTom2].head.point, true},
                  Goal {"floor tom", kit[Drum::FloorTom].head.point, true},
                  Goal {"hi-hat edge", kit.hiHat.edge.point, true},
                  Goal {"hi-hat bow", kit.hiHat.bow.point, true},
                  Goal {"splash", kit[Cymbal::Splash].edge.point, true},
                  Goal {"crash 1", kit[Cymbal::Crash1].edge.point, true},
                  Goal {"small crash", kit[Cymbal::SmallCrash].edge.point, true},
                  Goal {"effects", kit[Cymbal::Effects].edge.point, true},
                  Goal {"ride edge", kit[Cymbal::Ride].edge.point, false},
                  Goal {"ride bow", kit[Cymbal::Ride].bow.point, false},
                  Goal {"crash 3", kit[Cymbal::Crash3].edge.point, false}};

    for (const auto& goal: goals)
    {
        auto line = std::string {"live-reach: "} + goal.name;

        for (auto side: {Side::Right, Side::Left})
        {
            auto best = 1.f;
            line += side == Side::Right ? "  right" : "  left";

            for (auto amount: {0.f, 0.5f, 1.f})
            {
                auto drummer = drummerAtKit(stage);
                leanTowards(drummer, side, goal.point, amount);
                auto miss = strikeWith(stage, drummer, side, goal.point);
                best = std::min(best, miss);
                line += " " + std::to_string(static_cast<int>(std::lround(miss * 1000.f)));
            }

            if (side == Side::Right || goal.isLeftToo)
                check(best < 0.01f);
        }

        std::cout << line << " mm off, leaning 0, half, all\n";
    }
};

auto singerStands = test("LiveRoomStage/singerStandsWhereAsked") = []
{
    const auto& stage = liveRoomStage();
    const auto& figure = stage.performers.singer;
    const auto& positions = stage.positions;

    for (const auto& outfit: outfitsOf(CastMember::Vocalist))
        for (const auto& spot: {positions.vocalWindow,
                                positions.vocalWindowNorth,
                                positions.vocalDoor,
                                positions.vocalBanner,
                                positions.vocalFoam,
                                positions.vocalCorner})
        {
            auto singer = PlacedSinger {};
            auto frame = frameWith(
                [&](double, StagePose& pose)
                {
                    singer = standSinger(pose, stage, {.spot = spot, .outfit = outfit.id});
                });
            checkOnly(frame, figure, outfit.index);
            check(length(placeOf(frame, figure.head.mouthAnchor) - singer.mouth) < 2e-3f);
            check(singer.mouth.y > 1.5f && singer.mouth.y < 1.7f);
            check(dot(singer.facing, spot.facing()) > 0.999f);
        }

    std::cout << "live-singer: lips at "
              << singerAt(stage, {.spot = positions.vocalWindow}).mouth.y << " m\n";
};

auto singerAtMicrophone = test("LiveRoomStage/singersMouthAndMicrophoneMeet") = []
{
    const auto& stage = liveRoomStage();
    const auto& figure = stage.performers.singer;
    const auto& spot = stage.positions.vocalWindow;

    for (const auto& rig: rigs())
        for (auto height: {1.38f, 1.45f, 1.52f})
        {
            auto wanted = spot.feet + Vec3 {0.12f, height, 0.03f};
            auto frame = frameWith(
                [&](double, StagePose& pose)
                {
                    auto singer = standSinger(pose, stage, {.spot = spot, .mouth = wanted});
                    bringMicrophone(pose, stage, rig, singer, {.toHisLeft = 25.f, .distance = 0.18f});
                });
            auto mouth = placeOf(frame, figure.head.mouthAnchor);
            const auto& microphone = rig.parts.microphone;
            auto away = length(placeOf(frame, microphone.capsule) - mouth);
            check(length(mouth - wanted) < 3e-3f);
            check(std::abs(away - 0.18f - microphone.capsuleDepth) < 4e-3f);

            for (auto side: {Side::Left, Side::Right})
            {
                auto sole = placeOf(frame,
                                    side == Side::Left ? figure.body.balls.left
                                                       : figure.body.balls.right);
                check(std::abs(sole.y) < 0.02f);
            }
        }
};

auto singerMovesFreely = test("LiveRoomStage/smallMovesKeepClearOfThePopFilter") = []
{
    const auto& stage = liveRoomStage();
    const auto& figure = stage.performers.singer;
    auto calm = singerAt(stage, {.spot = stage.positions.vocalWindow});
    auto filter = MicrophoneForSinger {}.distance - 0.07f;
    auto nearest = 1.f;

    for (auto nod: {-8.f, 0.f, 8.f})
        for (auto turn: {-10.f, 0.f, 10.f})
            for (auto lean: {-1.f, 0.f, 1.5f})
            {
                auto pose = calm.pose;
                leanTorso(pose.body, lean);
                auto& head = pose.body[Characters::Joint::Head];
                head = turnY(turn) * turnX(nod) * head;

                // The nose's tip and the lips when they push forward.
                auto mouth = pointsOf(figure, pose).mouth;

                for (auto point: {Vec3 {0.f, 0.042f, 0.022f}, Vec3 {0.f, 0.f, 0.012f}})
                {
                    auto there = mouth.translation + mouth.rotation * point;
                    nearest = std::min(nearest, filter - dot(there - calm.mouth, calm.facing));
                }
            }

    std::cout << "live-singer: " << nearest << " m left before the pop filter\n";
    check(nearest > 0.01f);
};

auto guitaristPlays = test("LiveRoomStage/guitaristHoldsTheGuitar") = []
{
    const auto& stage = liveRoomStage();
    const auto& figure = stage.performers.guitarist;

    for (const auto& outfit: outfitsOf(CastMember::Guitarist))
        for (auto isStanding: {true, false})
        {
            auto player = PlacedGuitarist {};
            auto frame = frameWith(
                [&](double, StagePose& pose)
                {
                    useLiveRoom(pose, stage, LiveRoomUse::Guitar);
                    auto place = GuitaristPlace {.spot = stage.positions.guitarByAmp,
                                                 .outfit = outfit.id};
                    player = isStanding ? standGuitarist(pose, stage, place)
                                        : seatGuitarist(pose, stage, place);
                });
            checkOnly(frame, figure, outfit.index);
            check(isShown(frame, stage.held.guitar.root));
            check(isShown(frame, stage.held.strap) == isStanding);
            check(isShown(frame, stage.room.dressing.foldingChair) == !isStanding);

            std::cout << "live-guitar: " << (isStanding ? "standing" : "seated")
                      << ", pick off by " << player.pickMiss << ", frets by "
                      << player.fretMiss << " m\n";
            check(player.pickMiss < 0.01f);
            check(player.fretMiss < 0.01f);

            // The pick's tip is on the strings.
            const auto& points = stage.held.guitar.pickPoints;
            auto strings = transformPoint(
                frame.pose.worldMatrixOf(stage.held.guitar.root.index),
                (points[2] + points[3]) * 0.5f);
            auto tip = transformPoint(frame.pose.worldMatrixOf(stage.held.pick.index),
                                      Vec3 {0.f, -0.018f, 0.f});
            check(length(tip - strings) < 0.012f);
        }
};

auto guitarStays = test("LiveRoomStage/aPlacedGuitarIsLeftWhereItIs") = []
{
    const auto& stage = liveRoomStage();
    const auto& hold = stage.held.guitarHold;

    for (auto posture: {GuitarPosture::Standing, GuitarPosture::Seated})
        for (auto turned: {0.f, 12.f})
        {
            auto isStanding = posture == GuitarPosture::Standing;
            auto place = at({4.9f, isStanding ? 0.93f : 0.62f, -3.6f},
                            turnY(50.f) * turnX(-turned) * turnZ(isStanding ? 30.f : 16.f));
            auto player = PlacedGuitarist {};
            auto placed = [&](StagePose& pose)
            {
                useLiveRoom(pose, stage, LiveRoomUse::Guitar);
                pose.place(hold, place);
                pose.show(hold);
            };
            auto before = frameWith([&](double, StagePose& pose) { placed(pose); });
            auto after = frameWith(
                [&](double, StagePose& pose)
                {
                    placed(pose);
                    player = guitaristBehind(pose, stage, place, posture);
                });
            checkOnly(after, stage.performers.guitarist, 0);

            for (auto point: {Vec3 {}, Vec3 {0.7f, 0.f, 0.f}, Vec3 {0.f, 0.2f, 0.1f}})
                check(transformPoint(before.pose.worldMatrixOf(hold.index), point)
                      == transformPoint(after.pose.worldMatrixOf(hold.index), point));

            std::cout << "live-behind: off by " << length(player.off) << " m and "
                      << player.turnedOff << " degrees, pick " << player.pickMiss
                      << ", frets " << player.fretMiss << " m\n";
            check(length(player.off) < 0.06f);
            check(player.pickMiss < 0.03f);
            check(player.fretMiss < 0.03f);
        }
};
} // namespace
