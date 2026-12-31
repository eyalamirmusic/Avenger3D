#include "Film/Takes/Bassist/BassistBehind.h"

#include <algorithm>
#include <utility>

namespace Avenger
{
namespace
{
using namespace Characters;

FigurePose poseBehind(const FigureParts& figure, const TRS& bass, const BassistBehind& how)
{
    auto seat = 0.5f * (how.lowestSeat + how.highestSeat);
    auto fitAt = [&](float height)
    {
        return Performance::playerBehind(figure,
                                         bass,
                                         {.posture = how.posture,
                                          .seatHeight = height,
                                          .floorHeight = how.floorHeight,
                                          .lean = how.lean,
                                          .turn = how.turn,
                                          .alongNeck = how.alongNeck});
    };
    auto fit = fitAt(seat);

    for (int i = 0; i < 8 && how.posture != Performance::BassPosture::Standing; ++i)
    {
        seat = std::clamp(seat + fit.thighGap, how.lowestSeat, how.highestSeat);
        fit = fitAt(seat);
    }

    if (how.raised != 0.f)
        fit = fitAt(seat + how.raised);

    leanTorso(fit.pose.body, 0.f, how.leanLeft, how.twist);
    return fit.pose;
}
} // namespace

FittedBassStrap strapBehind(const BassShot& shot,
                            BassistBehind how,
                            Props::BassStrapStyle style,
                            double filmTime)
{
    auto fit = [shot, how = std::move(how), style, filmTime](const ControlRoomStage& stage, StagePose& scratch)
    {
        // Where on the floor makes no difference to how he holds it.
        auto bass = shot.bassPlacement({});
        const auto& bassist = stage.performers.bassist;
        auto played = Performance::playBass(
            bassist, stage.bass, bass, poseBehind(bassist, bass, how), filmTime, how.playing, scratch);
        return Performance::bassStrapOver(bassist, played, bass, stage.bass, style);
    };

    return FittedBassStrap {std::move(fit)};
}

void showBassist(StagePose& pose, FigurePose& player, const Wearing& wearing)
{
    pose.show(controlRoomStage().performers.bassist.root);
    dress(player,
          CastMember::Bassist,
          wearing.outfit.empty() ? "green-comic" : wearing.outfit,
          wearing.accessories);
}

FigurePose playBehindBass(StagePose& pose, double filmTime, const BassistBehind& how)
{
    const auto& stage = controlRoomStage();
    const auto& figure = stage.performers.bassist;
    auto bass = instrumentPlace(pose, stage, HeldInstrument::Bass);
    auto player = poseBehind(figure, bass, how);
    showBassist(pose, player, how.wearing);
    pose.hide(stage.bench.root);

    auto played =
        Performance::playBass(figure, stage.bass, bass, player, filmTime, how.playing, pose);
    auto& head = played.body[Joint::Head];
    head = head * turnY(how.headLeft) * turnX(how.headDown);

    if (how.strap)
        how.strap->wear(pose, played, bass);

    applyFigurePose(pose, figure, played);
    return played;
}
} // namespace Avenger
