#pragma once

#include "Film/Core/Take.h"
#include "Film/Performance/Guitar.h"
#include "Film/Stages/ControlRoomCast.h"

#include <cmath>
#include <string_view>

// A camera that was measured against the guitar: frets, tuners and pickups in the
// footage give the camera's place around it, and the sofa's vanishing points how
// both are turned in the room. The guitarist then comes to the guitar.
namespace Avenger
{
struct SeatedGuitarShot
{
    // How the guitar is turned, in degrees: where its neck points about Y (0 is
    // +X), how far the neck rises, and how far the strings face up.
    float yaw = 0.f;
    float rise = 0.f;
    float faceUp = 0.f;

    // From the guitar's origin.
    Vec3 eye;

    // Which way the camera looks: degrees from +Z towards +X, and down.
    float heading = 0.f;
    float down = 0.f;
    float roll = 0.f;
    float fieldOfView = 50.f;

    // How he holds it.
    float forward = 10.f;
    float lean = 14.f;

    // Metres he sits further to his right than with the guitar on his right
    // thigh (about 0.15 puts it between his legs), and lower.
    float aside = 0.f;
    float sunk = 0.f;

    // And further towards where he faces. Only the standing players use it.
    float ahead = 0.f;

    Quat guitarTurn() const { return turnY(yaw) * turnZ(rise) * turnX(-faceUp); }

    CameraPose camera(const Vec3& guitar) const
    {
        constexpr auto radians = 3.14159265f / 180.f;
        auto level = std::cos(down * radians);
        auto view = Vec3 {std::sin(heading * radians) * level,
                          -std::sin(down * radians),
                          std::cos(heading * radians) * level};
        return {.eye = guitar + eye,
                .target = guitar + eye + view * 0.6f,
                .roll = roll,
                .fieldOfView = fieldOfView};
    }
};

struct SeatedGuitarist
{
    TRS guitar;
    Characters::FigurePose base;
};

// The guitar on the right thigh of a player whose hips are on `seat`.
inline SeatedGuitarist sitWithGuitar(const Characters::FigureParts& player,
                                     const Props::GuitarParts& guitar,
                                     const SeatedGuitarShot& shot,
                                     const Vec3& seat)
{
    auto hold = Performance::GuitarHold {
        .forward = shot.forward, .seatHeight = seat.y, .lean = shot.lean};
    auto place = at(seat + Vec3 {0.f, 0.16f, 0.f}, shot.guitarTurn());
    auto base = Performance::guitaristAt(player, guitar, place, hold);

    for (int i = 0; i < 6; ++i)
    {
        auto fit = Performance::measureGuitar(player, guitar, place, base, 0.0, {});
        auto off = seat - base.place.translation;
        place.translation += Vec3 {off.x, -fit.lap, off.z};
        base = Performance::guitaristAt(player, guitar, place, hold);
    }

    base.place.translation += base.place.rotation * Vec3 {-shot.aside, -shot.sunk, 0.f};
    return {.guitar = place, .base = base};
}

// On the sofa's end at the cupboards, near its front edge.
inline Vec3 sofaSeatOfGuitarist()
{
    return {0.57f, 0.4f, -2.05f};
}

// The sofa stands this much higher than the set's, which is also how far he
// sinks into it: against the guitar, the footage has its back higher up.
inline constexpr auto sofaRise = 0.05f;

// A stage's strap is shaped to how its players hold the guitar by default, which
// is `usualLine`. Turned about the horn's button it lies on his shoulder in this
// hold.
inline void turnStrapToShoulder(StagePose& pose,
                                NodeHandle strap,
                                const Vec3& horn,
                                const StrapLine& usualLine,
                                const Characters::FigureParts& player,
                                const SeatedGuitarist& seated,
                                bool stretches = false)
{
    auto inGuitar = seated.guitar.rotation.conjugate();
    auto shoulder = Characters::pointsOf(player, seated.base).shoulderTops[0];
    auto size = stretches
                    ? eacp::Maths::length(inGuitar * (shoulder - seated.guitar.translation) - horn)
                          / eacp::Maths::length(usualLine.shoulder - horn)
                    : 1.f;
    auto from = eacp::Maths::normalize(usualLine.shoulder - horn);
    auto to = eacp::Maths::normalize(inGuitar * (shoulder - seated.guitar.translation) - horn);
    auto axis = eacp::Maths::cross(from, to);
    auto sine = eacp::Maths::length(axis);

    if (sine < 0.001f)
        return;

    auto turn = Quat::fromAxisAngle(axis * (1.f / sine),
                                    std::atan2(sine, eacp::Maths::dot(from, to)));

    // And about the line to the shoulder, down his back instead of in the air.
    const auto& skeleton = player.body.skeleton;
    auto joints = Characters::placementsOf(skeleton, seated.base.body);
    auto chest = Characters::combined(
        seated.base.place, joints[static_cast<std::size_t>(Characters::Joint::Chest)]);
    auto behind = chest.translation
                  + chest.rotation * (Vec3 {0.f, 0.04f, -0.135f} * skeleton.scale);
    auto across = [&](const Vec3& line) { return line - to * eacp::Maths::dot(line, to); };
    auto is = across(turn * (usualLine.middleOfBack - horn));
    auto wanted = across(inGuitar * (behind - seated.guitar.translation) - horn);
    auto twist = std::atan2(eacp::Maths::dot(eacp::Maths::cross(is, wanted), to),
                            eacp::Maths::dot(is, wanted));
    turn = Quat::fromAxisAngle(to, twist) * turn;
    pose.place(strap, at(horn - turn * horn * size, turn, size));
}

inline void bringStrapToShoulder(StagePose& pose,
                                 const Characters::FigureParts& player,
                                 const SeatedGuitarist& seated)
{
    const auto& stage = controlRoomStage();
    turnStrapToShoulder(pose,
                        stage.performers.seatedStraps.redBrown,
                        stage.redBrownGuitar.hornButton,
                        strapLineOn(player, HeldInstrument::RedBrownGuitar, true),
                        player,
                        seated);
}

// The deep birch cupboard's side at the sofa's end, right at the counter.
inline void closeCupboardSide(StagePose& pose)
{
    pose.show(controlRoomStage().room.cupboardSide);
}

// The guitar to give to playGuitar() for a hand that picks this many metres
// nearer to the neck than usual.
inline Props::GuitarParts pickedTowardsNeck(Props::GuitarParts guitar, float metres)
{
    for (auto& point: guitar.pickPoints)
        point.x += metres;

    return guitar;
}

inline SeatedGuitarist sitOnSofaWithGuitar(const SeatedGuitarShot& shot,
                                           const Vec3& seat = sofaSeatOfGuitarist())
{
    const auto& stage = controlRoomStage();
    return sitWithGuitar(
        stage.performers.guitarist, stage.redBrownGuitar, shot, seat);
}

// As the shots in shorts (094 to 102) have the sofa: the flight case square
// beside him, the drum head and the media player between them.
inline void dressSofaBesideShorts(StagePose& pose)
{
    const auto& stage = controlRoomStage();
    dressSofa(pose, stage, SofaDressing::GuitarSession);
    pose.shift(stage.sofaDressings[static_cast<std::size_t>(SofaDressing::GuitarSession)],
               {-0.55f, sofaRise, -0.1f});

    pose.place(stage.flightCase, at({0.69f, 0.002f, 0.14f}));
}

// Takes back closeCupboardSide(), which would stand in front of a camera at the
// cupboards' end.
inline void openCupboardSide(StagePose& pose)
{
    pose.hide(controlRoomStage().room.cupboardSide);
}

// Nearer the front edge than in the other shots.
inline Vec3 sofaSeatInShorts()
{
    return sofaSeatOfGuitarist() + Vec3 {0.09f, 0.f, 0.f};
}

inline void hideStrap(StagePose& pose)
{
    pose.hide(controlRoomStage().performers.seatedStraps.redBrown);
}

// The room as it was in the session with the red-brown guitar, and him playing.
inline void playOnSofa(double filmTime,
                       StagePose& pose,
                       const SeatedGuitarist& seated,
                       Performance::GuitarPlaying how,
                       std::string_view outfit = "emblem-long",
                       float towardsNeck = 0.f)
{
    const auto& stage = controlRoomStage();
    const auto& guitar = stage.redBrownGuitar;
    const auto& player = stage.performers.guitarist;
    useLights(pose, stage, ControlRoomLights::General);
    pose.hide(stage.keyboard.root);
    pose.show(guitar.root);
    pose.place(guitar.root, seated.guitar);
    wearStrap(pose, stage, HeldInstrument::RedBrownGuitar, true);
    bringStrapToShoulder(pose, player, seated);
    closeCupboardSide(pose);
    pose.shift(stage.sofa.root, {0.f, sofaRise, 0.f});
    pose.show(stage.pick);
    how.pick = stage.pick;

    auto playing = Performance::playGuitar(
        player,
        pickedTowardsNeck(guitar, towardsNeck),
        seated.guitar,
        seated.base,
        filmTime,
        how,
        pose);
    Characters::dress(playing, Characters::CastMember::Guitarist, outfit, "none");
    pose.show(player.root);
    applyFigurePose(pose, player, playing);
}

// Harder and less colourful than the room's own look, with the camera's noise.
inline Look sofaGuitarLook(float exposure = 1.f, float saturation = 0.85f)
{
    auto look = controlRoomLook(ControlRoomLights::General);
    look.exposure *= exposure;
    look.grade.contrast *= 1.05f;
    look.grade.saturation *= saturation;
    look.vignette = 0.08f;
    look.grain = 0.02f;
    return look;
}
} // namespace Avenger
