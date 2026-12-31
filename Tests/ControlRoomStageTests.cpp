#include "Film/Core/Take.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Stages/ControlRoomCast.h"

#include <NanoTest/NanoTest.h>

#include <cmath>
#include <cstdio>
#include <functional>
#include <set>
#include <stdexcept>
#include <string>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
const BuiltStage& builtStage()
{
    return *findStage(controlRoomStageId);
}

void addBelow(const EACPModels::Model& model, int node, std::set<int>& nodes)
{
    nodes.insert(node);

    for (auto child: model.nodes[node].children)
        addBelow(model, child, nodes);
}

std::set<int> nodesBelow(NodeHandle node)
{
    auto nodes = std::set<int> {};
    addBelow(builtStage().getModel(), node.index, nodes);
    return nodes;
}

Vec3 placeOf(NodeHandle node, const Blocking& blocking = {})
{
    return transformPoint(builtStage().poseAt(0.0, blocking).worldMatrixOf(node.index), Vec3 {});
}

// What is hidden is far below the stage.
bool isInSight(NodeHandle node, const Blocking& blocking = {})
{
    return placeOf(node, blocking).y > -100.f;
}

Blocking with(const std::function<void(StagePose&, const ControlRoomStage&)>& change)
{
    return [change](double, StagePose& pose) { change(pose, controlRoomStage()); };
}

constexpr ControlRoomLights allLights[] = {ControlRoomLights::General,
                                           ControlRoomLights::Warm,
                                           ControlRoomLights::Cold,
                                           ControlRoomLights::Window,
                                           ControlRoomLights::Pool,
                                           ControlRoomLights::Dim};

std::set<ControlRoomLights> setsThatAreOn(const StageLighting& lighting)
{
    auto result = std::set<ControlRoomLights> {};

    for (auto set: allLights)
    {
        auto below = nodesBelow(controlRoomStage().lights.of(set));

        for (const auto& light: lighting.lights)
            if (below.contains(light.node))
                result.insert(set);
    }

    return result;
}

constexpr CastMember people[] = {CastMember::Keys, CastMember::Bassist, CastMember::Guitarist, CastMember::SecondMan};

int trianglesBelow(NodeHandle node)
{
    const auto& model = builtStage().getModel();
    auto count = 0;

    for (auto index: nodesBelow(node))
        if (model.nodes[index].meshIndex >= 0)
            for (const auto& primitive: model.meshes[model.nodes[index].meshIndex].primitives)
                count += Shapes::triangleCount(primitive);

    return count;
}

// Clear of the walls, seen from above.
bool isInside(const Vec3& p)
{
    return p.x > 0.f && p.x < 3.6f && p.z < 0.f && p.z > -4.6f;
}
} // namespace

auto stageIsRegistered = test("ControlRoomStage/isRegistered") = []
{
    check(stageIds().contains(controlRoomStageId));
    check(findStage(controlRoomStageId) != nullptr);
};

auto stageHandles = test("ControlRoomStage/handlesAreValid") = []
{
    const auto& s = controlRoomStage();

    for (auto node: {s.room.root, s.room.liveRoomDoor, s.sofa.root, s.piano.root, s.bench.root, s.stool.root,
                     s.officeChair.root, s.keyboard.root, s.keyboard.instrument, s.keyboard.stand, s.amp.root,
                     s.redPedal.root, s.bluePedal.root, s.redBrownGuitar.root, s.redBrownStrap, s.sunburstGuitar.root,
                     s.sunburstStrap, s.bass.root, s.pick, s.dollOnPiano, s.doll.root, s.flightCase,
                     s.flightCaseOnPiano, s.drumHead, s.mediaPlayer, s.room.crate, s.room.cupboardSide, s.pedalCables, s.deskCables, s.lights.backdrop})
        check(node.isValid());

    for (auto node: s.lights.sets)
        check(node.isValid());

    for (auto node: s.bassStraps)
        check(node.isValid());

    for (auto node: s.sofaDressings)
        check(node.isValid());

    check(s.room.lampCover.index >= 0 && s.room.daylight.index >= 0);
    check(!s.room.toy.isValid());
    check(s.dollOnPiano.index != s.doll.root.index);
    check(nodesBelow(s.piano.root).contains(s.dollOnPiano.index));
};

auto oneLightSet = test("ControlRoomStage/useLightsSwitchesExactlyOneSetOn") = []
{
    check(setsThatAreOn(builtStage().frameAt(0.0).lighting) == std::set {ControlRoomLights::General});

    for (auto lights: allLights)
    {
        auto frame = builtStage().frameAt(
            0.0, with([&](StagePose& pose, const ControlRoomStage& stage) { useLights(pose, stage, lights); }));
        check(setsThatAreOn(frame.lighting) == std::set {lights});
    }
};

auto lightsFitShadows = test("ControlRoomStage/lightsFitTheShadowSlots") = []
{
    for (auto lights: allLights)
    {
        auto frame = builtStage().frameAt(
            0.0, with([&](StagePose& pose, const ControlRoomStage& stage) { useLights(pose, stage, lights); }));
        auto spots = 0;
        auto points = 0;
        auto suns = 0;

        for (const auto& light: punctualLights(frame.lighting))
            if (light.castsShadows)
            {
                spots += light.type == EACPModels::LightType::Spot ? 1 : 0;
                points += light.type == EACPModels::LightType::Point ? 1 : 0;
                suns += light.type == EACPModels::LightType::Directional ? 1 : 0;
            }

        // Two spots stay free for a take's own.
        check(spots >= 1 && spots <= 2);
        check(points == 0 && suns == 0);
    }
};

auto handHeldHidden = test("ControlRoomStage/handHeldThingsAreHiddenUntilShown") = []
{
    const auto& s = controlRoomStage();

    for (auto node: {s.redBrownGuitar.root, s.redBrownStrap, s.sunburstGuitar.root, s.sunburstStrap, s.bass.root, s.pick})
        check(!isInSight(node));

    for (auto node: s.bassStraps)
        check(!isInSight(node));

    auto shown = with([](StagePose& pose, const ControlRoomStage& stage) { pose.show(stage.bass.root); });
    check(isInSight(s.bass.root, shown));
    check(!isInSight(s.bassStraps[0], shown));
};

auto partsHideAlone = test("ControlRoomStage/sofaThingsAndTheCrateHideOnTheirOwn") = []
{
    const auto& s = controlRoomStage();
    auto session = [](StagePose& pose, const ControlRoomStage& stage)
    { dressSofa(pose, stage, SofaDressing::GuitarSession); };
    auto dressed = with(session);

    for (auto node: {s.drumHead, s.mediaPlayer, s.flightCase, s.room.crate})
        check(isInSight(node, dressed));

    auto cleared = with(
        [&](StagePose& pose, const ControlRoomStage& stage)
        {
            session(pose, stage);
            pose.hide(stage.drumHead);
            pose.hide(stage.mediaPlayer);
            pose.hide(stage.room.crate);
        });

    for (auto node: {s.drumHead, s.mediaPlayer, s.room.crate})
        check(!isInSight(node, cleared));

    check(isInSight(s.flightCase, cleared));
    check(isInSight(s.room.greenBasket, cleared));
};

auto cupboardSideIsHidden = test("ControlRoomStage/cupboardSideIsHiddenUntilShown") = []
{
    auto side = controlRoomStage().room.cupboardSide;
    check(!isInSight(side));
    check(isInSight(side, with([](StagePose& pose, const ControlRoomStage& stage) { pose.show(stage.room.cupboardSide); })));
};

auto everythingIsInside = test("ControlRoomStage/everythingStandsInsideTheRoom") = []
{
    const auto& s = controlRoomStage();

    for (auto node: {s.sofa.root, s.piano.root, s.bench.root, s.stool.root, s.officeChair.root, s.keyboard.root,
                     s.amp.root, s.redPedal.root, s.bluePedal.root})
        check(isInside(placeOf(node)));

    for (const auto& place: s.places.keyboard)
        check(isInside(place.translation));

    for (const auto& place: s.places.keyboardPlayer)
        check(isInside(place.translation));
};

auto keyboardMoves = test("ControlRoomStage/keyboardStandsAtItsPlacesAndHeights") = []
{
    const auto& s = controlRoomStage();
    const auto* key = s.keyboard.findKey(60);
    check(key != nullptr);

    for (auto place: {KeyboardPlace::Sofa, KeyboardPlace::Piano, KeyboardPlace::Desk})
        for (auto height: {seatedKeyHeight, standingKeyHeight})
        {
            auto blocking = with([&](StagePose& pose, const ControlRoomStage& stage)
                                 { placeKeyboard(pose, stage, place, height); });
            const auto& wanted = s.places.keyboard[static_cast<std::size_t>(place)];
            check(length(placeOf(s.keyboard.root, blocking) - wanted.translation) < 1e-4f);

            auto tip = transformPoint(
                builtStage().poseAt(0.0, blocking).worldMatrixOf(key->node.index), key->fingertipOnKey);
            check(std::abs(tip.y - height) < 0.01f);
        }
};

auto sofaIsDressed = test("ControlRoomStage/sofaAndDollChange") = []
{
    const auto& s = controlRoomStage();

    for (std::size_t i = 0; i < s.sofaDressings.size(); ++i)
    {
        auto blocking = with([&](StagePose& pose, const ControlRoomStage& stage)
                             { dressSofa(pose, stage, static_cast<SofaDressing>(i)); });

        for (std::size_t other = 0; other < s.sofaDressings.size(); ++other)
            check(isInSight(s.sofaDressings[other], blocking) == (other == i));
    }

    check(isInSight(s.dollOnPiano) && !isInSight(s.doll.root));
    auto onSofa = with([](StagePose& pose, const ControlRoomStage& stage) { placeDoll(pose, stage, DollPlace::Sofa); });
    check(!isInSight(s.dollOnPiano, onSofa) && isInSight(s.doll.root, onSofa));
};

auto stageTriangles = test("ControlRoomStage/staysUnderItsTriangleBudget") = []
{
    const auto& model = builtStage().getModel();
    auto count = 0;

    for (const auto& node: model.nodes)
        if (node.meshIndex >= 0)
            for (const auto& primitive: model.meshes[node.meshIndex].primitives)
                count += Shapes::triangleCount(primitive);

    std::printf("control-room: %d triangles, %d nodes, %d materials\n",
                count,
                static_cast<int>(model.nodes.size()),
                static_cast<int>(model.materials.size()));

    auto cast = 0;

    for (auto member: people)
    {
        auto person = trianglesBelow(controlRoomStage().performers.of(member).root);
        std::printf("control-room: person %d has %d triangles\n", static_cast<int>(member), person);
        cast += person;
    }

    auto straps = 0;

    for (const auto* set: {&controlRoomStage().performers.seatedStraps, &controlRoomStage().performers.standingStraps})
        for (auto strap: {set->bass[0], set->bass[1], set->bass[2], set->redBrown, set->sunburst})
            straps += trianglesBelow(strap);

    std::printf("control-room: %d triangles in the players' straps\n", straps);
    check(count - cast > 500000 && count - cast < 1900000);
    check(cast < 1100000);
};

auto castIsHidden = test("ControlRoomStage/performersAreThereAndHidden") = []
{
    for (auto member: people)
    {
        check(controlRoomStage().performers.of(member).root.isValid());
        check(!isInSight(controlRoomStage().performers.of(member).root));
    }

    auto isRefused = false;

    try
    {
        controlRoomStage().performers.of(CastMember::Drummer);
    }
    catch (const std::invalid_argument&)
    {
        isRefused = true;
    }

    check(isRefused);
};

auto fittedStrapsAreHidden = test("ControlRoomStage/fittedStrapsAreBuiltAndHidden") = []
{
    const auto& straps = controlRoomStage().performers.fittedBassStraps;
    check(!straps.empty());
    check(straps.size() == FittedBassStrap::allFits().size());

    for (const auto& strap: straps)
    {
        check(strap.node.isValid());
        check(!isInSight(strap.node));
    }
};

auto castIsPlaced = test("ControlRoomStage/placingShowsOneMemberInHisOutfit") = []
{
    const auto& s = controlRoomStage();

    for (auto member: people)
        for (const auto& outfit: outfitsOf(member))
        {
            auto player = FigurePose {};
            auto blocking = with(
                [&](StagePose& pose, const ControlRoomStage& stage)
                {
                    player = seated(pose, stage, member, ControlRoomSeat::Bench, {}, {.outfit = outfit.id});
                    applyFigurePose(pose, stage.performers.of(member), player);
                });

            for (auto other: people)
                check(isInSight(s.performers.of(other).root, blocking) == (other == member));

            check(player.outfit == outfit.index);
            check(player.accessories == accessoryOf(member, outfit.accessories));
        }

    // In this room he plays without headphones, in long trousers.
    auto usual = FigurePose {};
    builtStage().poseAt(0.0, with([&](StagePose& pose, const ControlRoomStage& stage)
                                  { usual = standing(pose, stage, CastMember::Guitarist, standingPlace(ControlRoomZone::SofaFront)); }));
    check(usual.outfit == outfitOf(CastMember::Guitarist, "emblem-long"));
    check(usual.accessories == accessoryOf(CastMember::Guitarist, "none"));
};

auto hipsOnSeats = test("ControlRoomStage/hipsAreOnTheSeats") = []
{
    const auto& s = controlRoomStage();

    for (auto seat: {ControlRoomSeat::SofaAtCupboards, ControlRoomSeat::SofaMiddle, ControlRoomSeat::SofaAtPiano,
                     ControlRoomSeat::Bench, ControlRoomSeat::Stool, ControlRoomSeat::OfficeChair})
    {
        auto place = TRS {};
        auto player = FigurePose {};
        auto blocking = with(
            [&](StagePose& pose, const ControlRoomStage& stage)
            {
                pose.place(stage.bench.root, stage.places.benchAtSofaFront);
                place = seatPlace(pose, stage, seat);
                player = seated(pose, stage, CastMember::Bassist, seat, {.forward = 0.f});
                applyFigurePose(pose, stage.performers.bassist, player);
            });
        const auto& body = s.performers.bassist.body;
        auto pelvis = placeOf(body.joint(Joint::Pelvis), blocking);
        check(std::hypot(pelvis.x - place.translation.x, pelvis.z - place.translation.z) < 0.002f);
        check(std::abs(pelvis.y - body.skeleton.seatDrop - place.translation.y) < 0.002f);

        auto anchor = seat == ControlRoomSeat::Bench ? s.bench.seat.hips
                      : seat == ControlRoomSeat::Stool ? s.stool.seat.hips
                      : seat == ControlRoomSeat::OfficeChair ? s.officeChair.seat.hips
                                                             : s.sofa.seats[2 - static_cast<std::size_t>(seat)].hips;
        check(length(placeOf(anchor, blocking) - place.translation) < 0.001f);
    }

    // The piano is at the far end, where z is smallest.
    builtStage().poseAt(0.0, with([&](StagePose& pose, const ControlRoomStage& stage)
                                  {
                                      auto atCupboards = seatPlace(pose, stage, ControlRoomSeat::SofaAtCupboards).translation;
                                      auto atPiano = seatPlace(pose, stage, ControlRoomSeat::SofaAtPiano).translation;
                                      check(atCupboards.z > atPiano.z + 1.f);
                                  }));
};

auto keysAreInReach = test("ControlRoomStage/keyboardPlayerReachesTheKeys") = []
{
    for (auto place: {KeyboardPlace::Sofa, KeyboardPlace::Piano, KeyboardPlace::Desk})
        for (auto isSeated: {true, false})
        {
            auto miss = 1.f;
            auto off = 1.f;
            auto below = 0.f;
            builtStage().poseAt(
                0.0,
                with(
                    [&](StagePose& pose, const ControlRoomStage& stage)
                    {
                        auto height = isSeated ? seatedKeyHeight : standingKeyHeight;
                        placeKeyboard(pose, stage, place, height);
                        auto player = atKeyboard(pose, stage, {.isSeated = isSeated});
                        auto wanted = stage.places.keyboard[static_cast<std::size_t>(place)];
                        auto position = stage.keyboard.playerPosition - Vec3 {0.f, 0.f, isSeated ? 0.1f : 0.f};
                        off = length(player.place.translation - (wanted.translation + wanted.rotation * position));
                        below = height - pointsOf(stage.performers.keys, player).lap.translation.y;
                        miss = handsOnKeys(pose, stage, player);
                    }));
            std::printf("fit keys place %d %s: miss %.4f, lap %.3f below the keys\n",
                        static_cast<int>(place), isSeated ? "seated" : "standing", miss, below);
            check(miss < 0.004f);
            check(off < 0.002f);
            check(!isSeated || below > 0.13f);
        }
};

void report(const std::string& name, const InstrumentFit& fit)
{
    std::printf("fit %s: support %.3f strap %.3f seat %.3f left %.4f right %.4f forearm %.3f\n",
                name.c_str(), fit.support, fit.strap, fit.seat, fit.leftHand, fit.rightHand, fit.forearm);
}

auto playersHoldInstruments = test("ControlRoomStage/playersHoldTheirInstruments") = []
{
    const auto& s = controlRoomStage();

    for (auto instrument: {HeldInstrument::RedBrownGuitar, HeldInstrument::SunburstGuitar, HeldInstrument::Bass})
        for (auto isSeated: {true, false})
        {
            auto member = instrument == HeldInstrument::Bass ? CastMember::Bassist : CastMember::Guitarist;
            auto fit = InstrumentFit {};
            auto blocking = with(
                [&](StagePose& pose, const ControlRoomStage& stage)
                {
                    auto player = isSeated ? seated(pose, stage, member, ControlRoomSeat::SofaMiddle)
                                           : standing(pose, stage, member, standingPlace(ControlRoomZone::SofaFront));
                    fit = giveInstrument(pose, stage, member, player, instrument);
                    applyFigurePose(pose, stage.performers.of(member), player);
                });
            auto root = instrument == HeldInstrument::Bass             ? s.bass.root
                        : instrument == HeldInstrument::RedBrownGuitar ? s.redBrownGuitar.root
                                                                       : s.sunburstGuitar.root;
            check(length(placeOf(root, blocking) - fit.instrument.translation) < 0.001f);
            check(isInSight(s.pick, blocking) == (instrument != HeldInstrument::Bass));
            check(isInSight(s.performers.standingStraps.redBrown, blocking)
                  == (instrument == HeldInstrument::RedBrownGuitar && !isSeated));
            report(std::string {isSeated ? "seated " : "standing "} + std::to_string(static_cast<int>(instrument)), fit);

            // Seated they are shaped at the bench; the sofa is 9 cm lower.
            check(fit.strap < (isSeated ? 0.06f : 0.02f));
            check(fit.leftHand < 0.01f && fit.rightHand < 0.01f);
        }
};

// The bass where the takes have fitted it to the footage.
auto playersGoBehind = test("ControlRoomStage/aFittedInstrumentStaysWhereItIs") = []
{
    const auto& s = controlRoomStage();

    for (const auto& id: takeIds())
    {
        if (!id.starts_with("bassist/") || findTake(id)->stage != controlRoomStageId)
            continue;

        const auto& own = findTake(id)->blocking;
        auto before = builtStage().poseAt(0.0, own).worldMatrixOf(s.bass.root.index);

        for (auto raises: {false, true})
        {
            auto fit = InstrumentFit {};
            auto after =builtStage().poseAt(
                0.0,
                [&](double time, StagePose& pose)
                {
                    own(time, pose);
                    auto behind = seatedBehind(pose, s, CastMember::Bassist, HeldInstrument::Bass, {.raiseSeat = raises});
                    fit = behind.fit;
                    applyFigurePose(pose, s.performers.bassist, behind.player);
                });

            for (auto point: {Vec3 {}, Vec3 {1.f, 0.f, 0.f}, Vec3 {0.f, 1.f, 0.f}})
                check(length(transformPoint(after.worldMatrixOf(s.bass.root.index), point)
                             - transformPoint(before, point)) == 0.f);

            report((raises ? "on a raised bench behind " : "seated behind ") + id, fit);

            // For the overhead shot he has to bend over the bass more.
            check(fit.leftHand < 0.03f && fit.rightHand < 0.01f);
        }
    }

    // A standing one, as he would hold it.
    auto onStrap = InstrumentFit {};
    builtStage().poseAt(0.0, with([&](StagePose& pose, const ControlRoomStage& stage)
                                  {
                                      auto player = standing(pose, stage, CastMember::Guitarist, standingPlace(ControlRoomZone::Entrance));
                                      auto held = giveInstrument(pose, stage, CastMember::Guitarist, player, HeldInstrument::RedBrownGuitar).instrument;
                                      auto behind = standingBehind(pose, stage, CastMember::Guitarist, HeldInstrument::RedBrownGuitar, {.turn = 8.f, .lean = 0.f});
                                      onStrap = behind.fit;
                                      check(length(instrumentPlace(pose, stage, HeldInstrument::RedBrownGuitar).translation - held.translation) == 0.f);
                                      check(length(behind.player.place.translation - player.place.translation) < 0.01f);
                                  }));
    report("standing behind his own guitar", onStrap);
    check(std::abs(onStrap.support) < 0.005f && onStrap.strap < 0.02f);

    // One that can be met exactly.
    auto fit = InstrumentFit {};
    builtStage().poseAt(0.0, with([&](StagePose& pose, const ControlRoomStage& stage)
                                  {
                                      auto place = at(stage.places.benchAtSofaFront.translation + Vec3 {0.2f, 0.63f, 0.1f},
                                                      turnY(80.f) * turnX(-6.f) * turnZ(20.f));
                                      pose.place(stage.bass.root, place);
                                      fit = seatedBehind(pose, stage, CastMember::Bassist, HeldInstrument::Bass, {.bringSeat = true}).fit;
                                  }));
    report("seated behind one within reach", fit);
    check(std::abs(fit.support) < 0.002f && fit.seat < 0.002f);
    check(fit.leftHand < 0.01f && fit.rightHand < 0.01f);
};
