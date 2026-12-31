#include "Film/Takes/Bassist/BassistInShot.h"

#include <algorithm>
#include <utility>

namespace Avenger
{
namespace
{
using namespace Characters;

constexpr auto strapStyle = Props::BassStrapStyle::RedStitched;

// How far the bench's screw goes down and up.
constexpr auto lowestTop = -0.06f;
constexpr auto highestTop = 0.08f;

struct Seated
{
    FigurePose player;
    float raised = 0.f;
    float thighGap = 0.f;
};

Seated seatedAtBass(const FigureParts& figure,
                    const TRS& bass,
                    float seatHeight,
                    const BassistInShot& how)
{
    auto result = Seated {.raised = how.seatRaise.value_or(0.f)};

    // The knees stay down, so the thigh rises by less than the seat.
    for (int i = 0; i < 10; ++i)
    {
        auto fit = Performance::playerBehind(figure,
                                             bass,
                                             {.seatHeight = seatHeight + result.raised,
                                              .lean = how.lean,
                                              .turn = how.turn,
                                              .alongNeck = how.alongNeck});
        result.player = fit.pose;
        result.thighGap = fit.thighGap;

        if (how.seatRaise)
            break;

        if (i < 9)
            result.raised = std::clamp(result.raised + 1.2f * fit.thighGap, lowestTop, highestTop);
    }

    auto& body = result.player.body;
    leanTorso(body, 0.f, how.leanLeft, how.twist);
    body[Joint::RightThigh] = body[Joint::RightThigh] * turnX(-how.thighUp);
    body[Joint::RightShin] = body[Joint::RightShin] * turnX(how.thighUp);
    return result;
}

// The strap that the stage has for everyone who sits.
void wearUsualStrap(StagePose& pose, const FigurePose& player, const TRS& bass)
{
    const auto& stage = controlRoomStage();
    const auto& bassist = stage.performers.bassist;
    wearStrap(pose, stage, HeldInstrument::Bass, true, strapStyle);
    auto shoulder = pointsOf(bassist, player).shoulderTops[0];
    bendBassStrap(pose,
                  stage,
                  stage.performers.seatedStraps.bass[static_cast<std::size_t>(strapStyle)],
                  strapLineOn(bassist, HeldInstrument::Bass, true).shoulder,
                  bass.rotation.conjugate() * (shoulder - bass.translation));
}
} // namespace

FittedBassStrap strapInShot(const BassShot& shot, BassistInShot how, double filmTime)
{
    auto fit = [shot, how = std::move(how), filmTime](const ControlRoomStage& stage, StagePose& scratch)
    {
        // Where on the floor makes no difference to how he holds it.
        auto bass = shot.bassPlacement({});
        const auto& bassist = stage.performers.bassist;
        auto benchHeight = scratch.rest(stage.bench.top).translation.y
                           + scratch.rest(stage.bench.seat.hips).translation.y;
        auto seated = seatedAtBass(bassist, bass, benchHeight, how);
        auto played = Performance::playBass(
            bassist, stage.bass, bass, seated.player, filmTime, how.playing, scratch);
        return Performance::bassStrapOver(bassist, played, bass, stage.bass, strapStyle);
    };

    return FittedBassStrap {std::move(fit)};
}

void playBassShot(StagePose& pose, double filmTime, const BassistInShot& how)
{
    const auto& stage = controlRoomStage();
    const auto& bassist = stage.performers.bassist;
    auto bass = instrumentPlace(pose, stage, HeldInstrument::Bass);
    auto bench = seatPlace(pose, stage, ControlRoomSeat::Bench).translation;

    auto [player, raised, thighGap] = seatedAtBass(bassist, bass, bench.y, how);
    pose.shift(stage.bench.top, {0.f, raised, 0.f});

    // Shown and dressed.
    auto dressed =
        seated(pose, stage, CastMember::Bassist, ControlRoomSeat::Bench, {}, how.wearing);
    player.outfit = dressed.outfit;
    player.accessories = dressed.accessories;

    auto played =
        Performance::playBass(bassist, stage.bass, bass, player, filmTime, how.playing, pose);
    auto& head = played.body[Joint::Head];
    head = head * turnY(how.headLeft) * turnX(how.headDown);

    if (how.fittedStrap)
        how.fittedStrap->wear(pose, played, bass);
    else if (how.hasStrap)
        wearUsualStrap(pose, played, bass);

    applyFigurePose(pose, bassist, played);
}
} // namespace Avenger
